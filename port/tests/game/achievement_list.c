/*
 * The port's own achievements (achievement_list.c): what unlocks each row, just before and
 * at the goal, and after a load. The save and its events are the game's (SAVEINFO.c,
 * EVENT.c), and so is a monster's death (MONMSG.c, MONSTER.c). What a row needs is in
 * common/achievement_rows.h, not from the list.
 */
#include "common.h"
#include "achievement_list.h"
#include "uncut_possession.h"
#include "uncut_reaver.h"
#include "Game/EVENT.h"
#include "Game/INSTANCE.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/MONSTER/MONSENSE.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/MONSTER/MONTABLE.h"
#include "Game/MONSTER/SLUAGH.h"
#include "Game/SAVEINFO.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "../common/achievement_rows.h"
#include "../common/achievement_start.h"
#include "../common/check.h"

#include <stdarg.h>
#include <string.h>
#include <sys/stat.h>

enum { MATERIAL = 1, SPECTRAL = 2, REAVER = 0x1000, START = 100000 };
enum { SPEAR_HIT, STAKE, SPIKE, FIRE, SUN, WATER, STONE, SOUND, SPIRIT, HIT };
enum { VAMPIRE = 0x2, HUNTER = 0x4008, BROTHER = 0x10002, SLUAGH = 0x802, WRAITH = 0x1002 };      /* MONTABLE.c */
enum { ROOM_ZEPHON = -4744, ROOM_KAIN = 31442, OTHER_ROOM = 1006 };

/* --- the game around the list --- */

void SAVE_Init_psx(GameTracker *gt);

GameTracker gameTrackerX;
ObjectAccess objectAccess[32];
unsigned long debugRazielFlags2;

static Player player;
static unsigned long abilities;
static char notes[600];
static int note_shows;

void *port_ra_raziel(void) { return &player; }
int port_osd_showing(void) { return note_shows; }
void port_daylight_restore(void) { }

void port_osd_note(const char *fmt, ...)
{
    size_t used = strlen(notes);
    va_list args;

    va_start(args, fmt);
    vsnprintf(notes + used, sizeof(notes) - used - 1, fmt, args);
    va_end(args);
    strcat(notes, "\n");
}

char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    static long memory[0x2000];

    (void)memType;
    CHECK(allocSize <= sizeof(memory));

    return (char *)memory;
}

/* the rooms in memory: each has the events 1 to 4 */
enum { ROOMS = 15, EVENTS = 4 };

static struct { Level level; struct { EventPointers list; Event *more[EVENTS - 1]; } events; Event event[EVENTS]; } room[ROOMS];

Level *STREAM_GetLevelWithID(long id)
{
    int i;

    for (i = 0; i < ROOMS; i++)
    {
        if ((room[i].level.streamUnitID == id) && (id != 0))
        {
            return &room[i].level;
        }
    }

    return NULL;
}

static Event *event_of(int unit, int number)
{
    int i, k;

    for (i = 0; (room[i].level.streamUnitID != 0) && (room[i].level.streamUnitID != unit); i++)
    {
    }

    CHECK((i < ROOMS) && (number >= 1) && (number <= EVENTS));

    if (room[i].level.streamUnitID == 0)
    {
        room[i].level.streamUnitID = unit;
        room[i].level.PuzzleInstances = &room[i].events.list;
        room[i].events.list.numPuzzles = EVENTS;

        for (k = 0; k < EVENTS; k++)
        {
            room[i].event[k].eventNumber = (short)(EVENTS - k);
            room[i].events.list.eventInstances[k] = &room[i].event[k];
        }

        EVENT_LoadEventsForLevel(unit, &room[i].level);
    }

    return &room[i].event[EVENTS - number];
}

static void set_variable(const Goal *goal, int value) { event_of(goal->unit, goal->event)->eventVariables[goal->variable] = (short)value; }

/* he leaves all rooms, and the save gets their events */
static void leave_rooms(void)
{
    int i;

    for (i = 0; i < ROOMS; i++)
    {
        if (room[i].level.streamUnitID != 0)
        {
            EVENT_SaveEventsFromLevel(room[i].level.streamUnitID, &room[i].level);
        }
    }

    memset(room, 0, sizeof(room));
}

/* --- Raziel and the monsters --- */

enum { MONSTERS = 12 };

static InstancePool pool;
static InstanceList instances;
static Object object = { .name = "ronin___" };
static MonsterAttributes attributes[MONSTERS];
static MonsterVars vars[MONSTERS];
static MonsterIR enemy;
static Instance *raziel = &pool.instance[0], *possessed, *weapon = &pool.instance[1];

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if (query == queryRazielAbilities)
    {
        CHECK(instance == raziel);
        return abilities;
    }

    return (query != queryWhatAmI) ? 0 : (instance == raziel) ? 0x1 : (instance == weapon) ? 0x20 : ((MonsterAttributes *)instance->data)->whatAmI;
}

int port_uncut_is_possessed(Instance *instance) { return instance == possessed; }
void INSTANCE_Post(Instance *instance, int message, intptr_t data) { (void)instance, (void)message, (void)data; }
Intro *INSTANCE_FindIntro(long unitID, long uniqueID) { (void)unitID, (void)uniqueID; return NULL; }
void FX_BloodCone(Instance *instance, long startSegment, long time) { (void)instance, (void)startSegment, (void)time; }
unsigned long SOUND_Play3dSound(Position *position, int sfx, int pitch, int volume, int distance) { (void)position, (void)sfx, (void)pitch, (void)volume, (void)distance; return 0; }
void COLLIDE_SegmentCollisionOff(Instance *instance, int segment) { (void)instance, (void)segment; }
void FX_StopGlowEffect(FXGlowEffect *glow, int fadeout_time) { (void)glow, (void)fadeout_time; }
static void no_effect(Instance *instance, intptr_t data) { (void)instance, (void)data; }
void *MONTABLE_GetDamageEffectFunc(Instance *instance) { (void)instance; return (void *)no_effect; }
void __wrap_MON_PlayAnim(Instance *instance, enum MonsterAnim anim, int mode) { (void)instance, (void)anim, (void)mode; }
int __wrap_MON_SetUpKnockBack(Instance *instance, Instance *from, evMonsterHitData *data) { (void)instance, (void)from, (void)data; return 0; }

FXGlowEffect *FX_DoInstanceTwoSegmentGlow(Instance *instance, long segment, long segmentEnd, long *color, long numColors, long atuColorCycleRate, long height)
{
    static FXGlowEffect glow;

    (void)instance, (void)segment, (void)segmentEnd, (void)color, (void)numColors, (void)atuColorCycleRate, (void)height;

    return &glow;
}

/* as the game: an enemy that it has stays */
MonsterIR *MONSENSE_SetEnemy(Instance *instance, Instance *newenemy)
{
    static MonsterIR other;
    MonsterVars *mv = (MonsterVars *)instance->extraData;

    if ((mv->enemy == NULL) || (newenemy == raziel))
    {
        other.instance = newenemy;
        mv->enemy = (newenemy == raziel) ? &enemy : &other;
    }

    return mv->enemy;
}

static Instance *add_monster(int n, int what)
{
    static MonsterCombatAttributes combat = { .hitPoints = 3 };
    static MonsterSubAttributes sub = { .combatAttributes = &combat, .fireVuln = 2, .sunVuln = 2, .waterVuln = 2, .soundVuln = 1 };
    Instance *instance = &pool.instance[n + 2];

    enemy.instance = raziel;
    attributes[n] = (MonsterAttributes){ .whatAmI = what };
    vars[n] = (MonsterVars){ .subAttr = &sub, .enemy = &enemy, .pathSlotID = -1, .hitPoints = 0x1000, .held = weapon, .terrainImpaleID = 1,
        .auxFlags = 0x1, .mvFlags = (what & (0x8 | 0x1800)) ? 0x2000 : 0 };     /* a hit kills humans and spirits (HUMAN_Init, SLUAGH_Init) */
    *instance = (Instance){ .object = &object, .data = &attributes[n], .extraData = &vars[n], .currentMainState = MONSTER_STATE_COMBAT, .next = instances.first };
    instances.first = instance;

    return instance;
}

/* the death of a monster as the game does it: the message, and the state's entry after it */
static void kill_monster(Instance *instance, int how, Instance *by)
{
    static evMonsterImpaleData impale;
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    Message message = { 0 };

    impale.weapon = weapon;

    switch (how)
    {
    case SPEAR_HIT: message.ID = 0x1000019; message.Data = (intptr_t)weapon; break;
    case STAKE: message.ID = 0x100000A; message.Data = (intptr_t)&impale; break;
    case SPIKE: message.ID = 0x100001C; message.Data = 1; break;
    case FIRE: message.ID = 0x100000C; message.Data = 0x20; break;
    case SUN: message.ID = 0x100000C; message.Data = 0x40; break;
    case WATER: message.ID = 0x100000C; message.Data = 0x10; break;
    case STONE: message.ID = 0x1000023; message.Data = 0x1000; break;
    case HIT: message.ID = 0x1000000; message.Data = SetMonsterHitData(by, NULL, 0x2000, 0, 0); break;
    default:                                                                    /* the glyphs of -uncut */
        mv->damageType = (how == SOUND) ? 0x200 : 0x800;
        MON_SwitchState(instance, MONSTER_STATE_GENERALDEATH);
    }

    if (message.ID != 0)
    {
        MON_DefaultMessageHandler(instance, &message);
    }
}

static void enter_state(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;

    if (mv->mvFlags & 0x1)
    {
        switch (instance->currentMainState)
        {
        case MONSTER_STATE_MISSILEHIT: MON_MissileHitEntry(instance); break;
        case MONSTER_STATE_IMPALEDEATH: MON_ImpaleDeathEntry(instance); break;
        case MONSTER_STATE_TERRAINIMPALEDEATH: MON_TerrainImpaleDeathEntry(instance); break;
        case MONSTER_STATE_GENERALDEATH:
            if (((MonsterAttributes *)instance->data)->whatAmI & 0x1800)
            {
                SLUAGH_DeathEntry(instance);        /* it sets no cause */
                break;
            }

            MON_GeneralDeathEntry(instance);
            break;
        }

        mv->mvFlags &= ~0x1;
    }
}

/* --- one start of the game --- */

static void frame(void)
{
    gameTrackerX.frameCount++;
    gameTrackerX.currentTime += 33;
    gameTrackerX.currentMaterialTime += 33;
    port_achievement_list_frame();
}

/* a new game, or the start of a load */
static void new_game(void)
{
    SAVE_Init_psx(&gameTrackerX);
    memset(room, 0, sizeof(room));
    memset(&player, 0, sizeof(player));
    abilities = 0;
    player.CurrentPlane = MATERIAL;
    player.GlyphManaBalls = 30;
    instances.first = raziel;
    raziel->next = weapon;
    raziel->currentStreamUnitID = OTHER_ROOM;
    gameTrackerX.playerInstance = raziel;
    gameTrackerX.instanceList = &instances;
    gameTrackerX.instancePool = &pool;
    gameTrackerX.frameCount = 0;
    gameTrackerX.currentTime = START;
}

static int is_unlocked(const char *title)
{
    int i;

    for (i = 0; i < port_achievement_list_rows(); i++)
    {
        AchievementRow r = port_achievement_list_row(i);

        if (strcmp(r.title, title) == 0)
        {
            return r.unlocked;
        }
    }

    return -1;
}

static int unlocked_rows(void)
{
    int i, unlocked = 0;

    for (i = 0; i < port_achievement_list_rows(); i++)
    {
        unlocked += port_achievement_list_row(i).unlocked;
    }

    return unlocked;
}

static const char *file_text(void)
{
    static char text[4096];
    char name[200];
    FILE *f;

    file_name(name, sizeof(name));
    f = fopen(name, "rb");
    memset(text, 0, sizeof(text));

    if (f != NULL)
    {
        CHECK(fread(text, 1, sizeof(text) - 1, f) < sizeof(text) - 1);
        fclose(f);
    }

    return text;
}

static void clear_folder(void)
{
    for (uncut = 0; uncut < 2; uncut++)
    {
        write_file(NULL);
    }

    uncut = 0;
}

static void start(void (*play)(int), int value)
{
    new_game();
    run_start(play, value);
}

/* --- the rows that a save shows --- */

/* all that the row needs, less one step in one of the parts: `short_of` */
static void set_state(const Row *r, int short_of)
{
    int i, n = goals(r), part = 0;

    for (i = 0; i < n; i++)
    {
        Goal goal = goal_of(r, i);
        int missing = (r->need == ONE_GOAL) ? (short_of != -1) : (part++ == short_of);

        set_variable(&goal, goal.least - missing);
    }

    for (i = 0; i < 32; i++)
    {
        if (r->abilities & (1UL << i))
        {
            abilities |= (part++ == short_of) ? 0 : (1UL << i);
        }
    }

    for (i = 0; i < r->health - (short_of != -1); i++)
    {
        SAVE_SetDeadDeadBit(health[COUNT(health) - 1 - i], 1);
    }

    for (i = 0; i < r->energy - (short_of != -1); i++)
    {
        SAVE_SetDeadDeadBit(energy[i], 1);
    }

    GlobalSave->humanOpinionOfRaziel = (short)((r->opinion != 0) ? r->opinion - (short_of != -1) : 0);
}

static void before_and_at(int n)
{
    const Row *r = &row[n];
    int i, parts = ((r->need == ONE_GOAL) ? 0 : goals(r)) + __builtin_popcountl(r->abilities);

    for (i = 0; i < ((parts == 0) ? 1 : parts); i++)
    {
        new_game();
        set_state(r, i);
        frame();
        CHECK(is_unlocked(r->title) == 0);
        leave_rooms();
        frame();
        CHECK(is_unlocked(r->title) == 0);
    }

    set_state(r, -1);
    frame();
    CHECK(is_unlocked(r->title) == 1);
}

static void loaded(int n)
{
    set_state(&row[n], -1);
    leave_rooms();
    frame();
    CHECK(is_unlocked(row[n].title) == 1);
}

/* each one of several is enough */
static void one_of(int n)
{
    int i = n >> 8;
    const Row *r = &row[n & 0xFF];
    Goal goal = goal_of(r, i);

    set_variable(&goal, goal.least);
    abilities = r->abilities;
    frame();
    CHECK(is_unlocked(r->title) == 1);
}

static void stays_unlocked(int n)
{
    CHECK(is_unlocked(row[n].title) == 1);
    frame();
    CHECK(is_unlocked(row[n].title) == 1);
}

static void not_listed(int n) { CHECK(is_unlocked(row[n].title) == -1); }

static void test_rows(void)
{
    int i, k, mode;

    for (i = 0; i < COUNT(row); i++)
    {
        for (mode = 0; mode < 2; mode++)
        {
            scenario = row[i].title;
            clear_folder();
            uncut = mode;

            if (row[i].mode == (uncut ? ONLY_RETAIL : ONLY_UNCUT))
            {
                start(not_listed, i);
                continue;
            }

            start(before_and_at, i);
            start(stays_unlocked, i);
            clear_folder();
            uncut = mode;
            start(loaded, i);

            for (k = 0; (row[i].need == ONE_GOAL) && (k < goals(&row[i])); k++)
            {
                clear_folder();
                uncut = mode;
                start(one_of, i | (k << 8));
            }
        }
    }
}

static const struct { const char *name; int uncut, rows, points, hidden; } list[] =
{
    { "the list of retail", 0, 47, 520, 9 }, { "the list of -uncut", 1, 62, 730, 15 }
};

static void whole_list(int n)
{
    int i, points = 0, hidden = 0;

    CHECK(port_achievement_list_rows() == list[n].rows);

    for (i = 0; i < list[n].rows; i++)
    {
        AchievementRow r = port_achievement_list_row(i);

        CHECK((r.title[0] != '\0') && (r.text[0] != '\0') && !r.unlocked && (r.picture < PICTURE_COUNT));
        CHECK(uncut || (r.picture < PICTURE_REAVER_SUNLIGHT));          /* only -uncut has April's disc */
        points += r.points;
        hidden += r.hidden;
    }

    CHECK((points == list[n].points) && (hidden == list[n].hidden));
}

static void test_list(void)
{
    int i;

    for (i = 0; i < COUNT(list); i++)
    {
        scenario = list[i].name;
        clear_folder();
        uncut = list[i].uncut;
        start(whole_list, i);
    }
}

/* the room in memory is newer than the save */
static void memory_first(int unused)
{
    Goal goal = { 1534, 1, 0, 1 };

    (void)unused;
    set_variable(&goal, 1);
    leave_rooms();
    set_variable(&goal, 0);
    frame();
    CHECK(is_unlocked("Become Manifest") == 0);
}

/* a variable that does not fit in a byte has another record */
static void large_variable(int unused)
{
    Goal goal = { 1534, 1, 0, 1 }, other = { 1534, 1, 1, 1 };

    (void)unused;
    set_variable(&goal, 1);
    set_variable(&other, 1000);
    leave_rooms();
    frame();
    CHECK(is_unlocked("Become Manifest") == 1);
}

/* cathy65 has huba18's piece with -uncut, and an old save can have taken the other one */
static void moved_piece(int piece)
{
    int i;

    for (i = 0; i < COUNT(health); i++)
    {
        SAVE_SetDeadDeadBit((health[i] == 4194) ? piece : health[i], 1);
    }

    frame();
    CHECK(is_unlocked("Augment Your Strength") == 1);
}

static void test_records(void)
{
    clear_folder();
    scenario = "the room in memory is newer than its record";
    start(memory_first, 0);
    scenario = "an event with a large variable";
    start(large_variable, 0);
    uncut = 1;
    scenario = "the moved health piece";
    start(moved_piece, 6453);
    clear_folder();
    uncut = 1;
    scenario = "the health piece that a save from retail has";
    start(moved_piece, 4194);
}

/* --- the file --- */

static void takes_body(int unlocks)
{
    Goal goal = { 1534, 1, 0, 1 };

    set_variable(&goal, 1);
    frame();
    CHECK(is_unlocked("Become Manifest") == unlocks);
}

static void nothing_unlocked(int unused) { (void)unused; frame(); CHECK(unlocked_rows() == 0); }
static void has_two(int unused) { (void)unused; frame(); CHECK((unlocked_rows() == 2) && (is_unlocked("Become Manifest") == 1) && (is_unlocked("End of an Age") == 1)); }

static void test_file(void)
{
    static const struct { const char *name, *before, *after; } text[] =
    {
        { "no file yet", NULL, "flesh\n" }, { "an empty file", "", "flesh\n" }, { "another row", "pillars\n", "pillars\nflesh\n" },
        { "a file with no end of the last line", "pillars", "pillars\nflesh\n" }, { "a file from Windows", "pillars\r\n", "pillars\r\nflesh\n" },
        { "lines that this version does not know", "later_one\n\n  flesh\nfleshes\n", "later_one\n\n  flesh\nfleshes\nflesh\n" },
        { "a damaged file", "\x01\xFF\x7F\n\n\n", "\x01\xFF\x7F\n\n\nflesh\n" }
    };
    char name[200];
    int i;

    for (i = 0; i < COUNT(text); i++)
    {
        scenario = text[i].name;
        clear_folder();

        if (text[i].before != NULL)
        {
            write_file(text[i].before);
        }

        start(takes_body, 1);
        CHECK(strcmp(file_text(), text[i].after) == 0);
        start(takes_body, 1);
        CHECK(strcmp(file_text(), text[i].after) == 0);         /* one time */
    }

    scenario = "rows of the file are unlocked, with each end of a line";
    write_file("flesh\r\npillars");
    start(has_two, 0);

    scenario = "each mode has its file";
    clear_folder();
    start(takes_body, 1);
    uncut = 1;
    start(nothing_unlocked, 0);
    start(takes_body, 1);
    CHECK(strcmp(file_text(), "flesh\n") == 0);

    scenario = "a folder that cannot be written";
    clear_folder();
    CHECK(chmod(folder, 0555) == 0);
    start(takes_body, 1);
    CHECK(chmod(folder, 0755) == 0);

    if (geteuid() != 0)
    {
        scenario = "a file that cannot be read stays as it is";
        write_file("pillars\n");
        file_name(name, sizeof(name));
        CHECK(chmod(name, 0) == 0);
        start(takes_body, 1);
        CHECK(chmod(name, 0644) == 0);
        CHECK(strcmp(file_text(), "pillars\n") == 0);
    }
}

/* --- what stops it --- */

static void cheat(int unused)
{
    (void)unused;
    CHECK(port_achievement_list_off() == NULL);
    port_achievement_list_cheat();
    CHECK(strcmp(port_achievement_list_off(), "a cheat code") == 0);
    takes_body(0);
}

static void test_off(void)
{
    static const struct { const char *name, *option, *value, *reason; } row[] =
    {
        { "Earlier Areas from the command line", "-earlierareas", "1999-04-14", "Earlier Areas" },
        { "a start area from the command line", "-area", "city5", "a chosen start area" },
        { "given glyphs", "-allglyphs", NULL, "given abilities" }, { "the Reaver from the start", "-reaver", NULL, "given abilities" },
        { "open warp gates", "-allwarp", NULL, "open warp gates" }, { "a given Reaver", "-abilities", "0x1000", "given abilities" },
        { "the Spirit Glyph as a given ability", "-abilities", "0x2000000", "given abilities" },
        { "abilities that no row asks for", "-abilities", "0x100037F", NULL }, { "the Reaver as a given ability", "-abilities", "0xC08", "given abilities" },
        { "Possession as a given ability", "-abilities", "0x80", "given abilities" }, { "the debug menu", "-debugmenu", NULL, "the debug menu" },
        { "another option", "-skiplogos", NULL, NULL }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        const char *reason;

        scenario = row[i].name;
        clear_folder();
        option = row[i].option;
        option_value = row[i].value;
        reason = port_achievement_list_off();
        CHECK((row[i].reason == NULL) ? (reason == NULL) : ((reason != NULL) && (strcmp(reason, row[i].reason) == 0)));
        start(takes_body, row[i].reason == NULL);
    }

    option = NULL;
    clear_folder();

    scenario = "Earlier Areas from the launcher";
    strcpy(port_settings.earlierAreas, "lost");
    CHECK(strcmp(port_achievement_list_off(), "Earlier Areas") == 0);
    start(takes_body, 0);
    port_settings.earlierAreas[0] = '\0';

    scenario = "a start area from the launcher";
    strcpy(port_settings.area, "city5");
    CHECK(strcmp(port_achievement_list_off(), "a chosen start area") == 0);
    start(takes_body, 0);
    port_settings.area[0] = '\0';

    scenario = "the debug menu from the launcher";
    port_settings.debugMenu = 1;
    CHECK(strcmp(port_achievement_list_off(), "the debug menu") == 0);
    start(takes_body, 0);
    port_settings.debugMenu = 0;

    scenario = "a cheat code";
    start(cheat, 0);
    scenario = "the next start after a cheat code";
    start(takes_body, 1);
}

/* --- the notices --- */

static void notices(int count)
{
    static const Goal goal[] = { { 1534, 1, 0, 1 }, { 31450, 1, 0, 1 }, { 992, 2, 0, 1 }, { -4791, 2, 0, 1 } };
    int i;

    for (i = 0; i < count; i++)
    {
        set_variable(&goal[i], 1);
    }

    note_shows = 1;             /* RetroAchievements tells something */
    frame();
    CHECK((notes[0] == '\0') && (unlocked_rows() == count));
    note_shows = 0;

    for (i = 0; i < 6; i++)
    {
        frame();
    }

    CHECK(strcmp(notes, (count == 1) ? "Achievement unlocked: Become Manifest\n" :
        (count == 3) ? "Achievement unlocked: Become Manifest\nAchievement unlocked: End of an Age\nAchievement unlocked: Charnel House\n" : "4 achievements unlocked\n") == 0);
}

static void no_notice(int unused) { (void)unused; frame(); frame(); CHECK((unlocked_rows() == 1) && (notes[0] == '\0')); }

static void test_notices(void)
{
    static const struct { const char *name; int count; } row[] = { { "one notice", 1 }, { "three notices, one after the other", 3 }, { "a loaded save has one notice", 4 } };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        clear_folder();
        start(notices, row[i].count);
    }

    scenario = "a row from the file has no notice";
    write_file("flesh\n");
    start(no_notice, 0);
}

/* --- the challenges --- */

/* one monster dies. The state is new in one frame, and it has its cause in the next one */
static void dies(int n, int what, int how, Instance *by)
{
    Instance *instance = add_monster(n, what);
    int unlocked;

    frame();
    unlocked = unlocked_rows();
    kill_monster(instance, how, by);
    CHECK(((MonsterVars *)instance->extraData)->mvFlags & 0x1);
    frame();
    CHECK(unlocked_rows() == unlocked);
    enter_state(instance);
    frame();
    frame();
}

static const struct { const char *name; int uncut, what, how; const char *unlocks; } way[] =
{
    { "a thrown spear", 0, VAMPIRE, SPEAR_HIT, "Immortal Flesh" }, { "a spear in the hand", 0, VAMPIRE, STAKE, "Immortal Flesh" },
    { "a spike of the room", 0, VAMPIRE, SPIKE, "Immortal Flesh" }, { "fire", 0, VAMPIRE, FIRE, "Primordial Flame" }, { "daylight", 0, VAMPIRE, SUN, "Sunlight's Touch" },
    { "water", 0, VAMPIRE, WATER, "Like Acid" }, { "stone", 0, VAMPIRE, STONE, "Reduced to Ruin" },
    { "sound", 1, VAMPIRE, SOUND, "Colossal Instrument" }, { "one of the Spirit Glyph's", 1, VAMPIRE, SPIRIT, NULL },
    { "a hunter burns", 0, HUNTER, FIRE, NULL }, { "a hunter on a spear", 0, HUNTER, STAKE, NULL }, { "a hunter by a hit", 0, HUNTER, HIT, NULL },
    { "a brother in the fire", 0, BROTHER, FIRE, NULL }, { "a sluagh", 0, SLUAGH, HIT, NULL }, { "a wraith", 0, WRAITH, HIT, NULL }
};

static void one_way(int n)
{
    dies(0, way[n].what, way[n].how, raziel);
    CHECK(unlocked_rows() == (way[n].unlocks != NULL));
    CHECK((way[n].unlocks == NULL) || (is_unlocked(way[n].unlocks) == 1));
}

static void corpse(int unused)
{
    Instance *instance = add_monster(0, VAMPIRE);

    (void)unused;
    instance->currentMainState = MONSTER_STATE_IMPALEDEATH;     /* the room loads with it on its spike */
    frame();
    frame();
    instance->currentMainState = MONSTER_STATE_DEAD;
    frame();
    CHECK(unlocked_rows() == 0);
}

static void not_all_ways(int unused) { (void)unused; frame(); CHECK((is_unlocked("Opponents' Weaknesses") == 0) && (unlocked_rows() == 4)); }
static void last_way(int unused) { (void)unused; dies(0, VAMPIRE, WATER, raziel); CHECK((is_unlocked("Opponents' Weaknesses") == 1) && (unlocked_rows() == 6)); }
static void again(int n) { dies(0, way[n].what, way[n].how, raziel); dies(1, way[n].what, way[n].how, raziel); }

static void test_ways(void)
{
    static const char *const four[] =
    {
        "k_fire\nk_sun\nk_water\nk_stone\n", "k_stake\nk_sun\nk_water\nk_stone\n", "k_stake\nk_fire\nk_water\nk_stone\n",
        "k_stake\nk_fire\nk_sun\nk_stone\n", "k_stake\nk_fire\nk_sun\nk_water\n"
    };
    int i;

    for (i = 0; i < COUNT(way); i++)
    {
        scenario = way[i].name;
        clear_folder();
        uncut = way[i].uncut;
        start(one_way, i);
    }

    clear_folder();
    scenario = "a corpse that was there before";
    start(corpse, 0);
    scenario = "the same way two more times";
    write_file("k_fire\n");
    start(again, 3);
    CHECK(strcmp(file_text(), "k_fire\n") == 0);

    for (i = 0; i < COUNT(four); i++)
    {
        scenario = "four of the five ways";
        write_file(four[i]);
        start(not_all_ways, 0);
    }

    scenario = "all five ways, from two starts";
    write_file("k_stake\nk_fire\nk_sun\nk_stone\n");
    start(last_way, 0);
}

/* `kills` of them, `gap` frames after each. `between` comes after the first one */
typedef struct { const char *name; int uncut, how, kills, gap, cast, between, unlocks; } Run;

enum { NOTHING, CAST_AGAIN, REAVER_OUT, SHIFT, NEXT_START, PAUSE };

static const Run glyph_run[] =
{
    { "three by a glyph", 0, FIRE, 3, 1, 1, NOTHING, 1 }, { "two by a glyph", 0, FIRE, 2, 1, 1, NOTHING, 0 }, { "a pause between them", 0, FIRE, 3, 1, 1, PAUSE, 1 }, { "three without a glyph", 0, SUN, 3, 1, 0, NOTHING, 0 },
    { "the third one 7 seconds after the glyph", 0, WATER, 3, 100, 1, NOTHING, 0 }, { "three by two glyphs", 0, SUN, 3, 1, 1, CAST_AGAIN, 0 },
    { "three on spears after a glyph", 0, STAKE, 3, 1, 1, NOTHING, 0 }, { "a load between them", 0, FIRE, 3, 1, 1, NEXT_START, 0 },
    { "three by the Spirit Glyph", 1, SPIRIT, 3, 1, 1, NOTHING, 1 }, { "two by the Spirit Glyph", 1, SPIRIT, 2, 1, 1, NOTHING, 0 },
    { "three by two Spirit Glyphs", 1, SPIRIT, 3, 1, 1, CAST_AGAIN, 0 },
    { "three by the Sound Glyph", 1, SOUND, 3, 1, 1, NOTHING, 1 }, { "two by the Sound Glyph", 1, SOUND, 2, 1, 1, NOTHING, 0 },
    { "three that break as stone after a glyph", 0, STONE, 3, 1, 1, NOTHING, 0 }
};

static const Run blade_run[] =
{
    { "ten with the Reaver", 0, HIT, 10, 1, 0, NOTHING, 1 }, { "nine with the Reaver", 0, HIT, 9, 1, 0, NOTHING, 0 },
    { "the Reaver goes out", 0, HIT, 10, 1, 0, REAVER_OUT, 0 }, { "a visit to the spectral realm", 0, HIT, 10, 1, 0, SHIFT, 0 },
    { "a load between the ten", 0, HIT, 10, 1, 0, NEXT_START, 0 }
};

static void run(const Run *r, int what)
{
    int i, k;

    frame();
    player.GlyphManaBalls -= r->cast * 3;
    frame();

    for (i = 0; i < r->kills; i++)
    {
        dies(i, what, r->how, raziel);

        for (k = 0; k < r->gap; k++)
        {
            frame();
        }

        if (i == 0)
        {
            player.GlyphManaBalls -= (r->between == CAST_AGAIN) ? 3 : 0;
            player.Senses.heldClass = (r->between == REAVER_OUT) ? 0 : player.Senses.heldClass;
            player.CurrentPlane = (r->between == SHIFT) ? SPECTRAL : MATERIAL;
            gameTrackerX.frameCount = (r->between == NEXT_START) ? 0 : gameTrackerX.frameCount;
            gameTrackerX.currentTime += (r->between == PAUSE) ? 60000 : 0;      /* the time of the realms stands still */
            frame();
            player.CurrentPlane = MATERIAL;
            player.Senses.heldClass = (what == HUNTER) ? REAVER : 0;
        }
    }
}

static void glyph_kills(int n)
{
    run(&glyph_run[n], VAMPIRE);
    CHECK(is_unlocked("Petty Sorceries") == glyph_run[n].unlocks);      /* any glyph */
    CHECK(!uncut || (is_unlocked("Your Demise") == ((glyph_run[n].how == SPIRIT) && glyph_run[n].unlocks)));
}

static void blade_kills(int n)
{
    player.Senses.heldClass = REAVER;
    run(&blade_run[n], HUNTER);
    CHECK((is_unlocked("Devourer of Souls") == blade_run[n].unlocks) && (unlocked_rows() == blade_run[n].unlocks));
}

static void other_weapon(int unused) { (void)unused; run(&blade_run[0], HUNTER); CHECK(unlocked_rows() == 0); }

static void test_runs(void)
{
    int i;

    for (i = 0; i < COUNT(glyph_run); i++)
    {
        scenario = glyph_run[i].name;
        clear_folder();
        uncut = glyph_run[i].uncut;
        start(glyph_kills, i);
    }

    for (i = 0; i < COUNT(blade_run); i++)
    {
        scenario = blade_run[i].name;
        clear_folder();
        start(blade_kills, i);
    }
}

/* the hunter's enemy stays Raziel, so only the hit tells who killed him */
static void borrowed_hands(int who)
{
    Instance *monster = add_monster(0, VAMPIRE), *other = add_monster(1, VAMPIRE), *hunter;

    possessed = (who != 2) ? monster : NULL;
    dies(2, HUNTER, HIT, (who == 1) ? other : monster);
    hunter = &pool.instance[4];
    CHECK(((MonsterVars *)hunter->extraData)->enemy->instance == raziel);
    CHECK(is_unlocked("Flesh and Bones") == (who == 0));
}

/* an old hit of the possessed one, and then he burns */
static void burns_later(int unused)
{
    Instance *monster = add_monster(0, VAMPIRE), *hunter = add_monster(1, HUNTER);

    (void)unused;
    possessed = monster;
    frame();
    vars[1].hitPoints = 0x7000;
    kill_monster(hunter, HIT, monster);
    CHECK(hunter->currentMainState == MONSTER_STATE_HIT);
    frame();
    kill_monster(hunter, FIRE, NULL);
    enter_state(hunter);
    frame();
    CHECK(is_unlocked("Flesh and Bones") == 0);
}

static void test_possession(void)
{
    static const char *const name[] = { "the possessed monster kills a hunter", "another monster kills him", "nobody is possessed" };
    int i;

    for (i = 0; i < COUNT(name); i++)
    {
        scenario = name[i];
        clear_folder();
        uncut = 1;
        start(borrowed_hands, i);
    }

    scenario = "he burns after a hit of the possessed one";
    clear_folder();
    uncut = 1;
    start(burns_later, 0);
}

/* --- the brothers --- */

enum { FOUR = 4 };              /* the fifth one is Turel, only with -uncut, and "Did It Trouble You?" is without him */

static const Goal brother[] = { { 21001, 1, 0, 2 }, { ROOM_ZEPHON, 4, 4, 2 }, { 21388, 1, 4, 4 }, { -27820, 2, 1, 1 }, { -10922, 1, 0, 2 } };

enum { WHOLE, LOST_BODY, CAME_AS_SPIRIT, LOST_BEFORE, DEAD_BEFORE, LEFT_ROOM };

static const struct { const char *name; int how, unlocks; } fight[] =
{
    { "a brother's end", WHOLE, 1 }, { "he lost his body in the fight, and has it again", LOST_BODY, 0 }, { "he came in as a spirit", CAME_AS_SPIRIT, 0 },
    { "he lost it before the room", LOST_BEFORE, 1 }, { "the brother was dead before", DEAD_BEFORE, 0 }, { "he left the room, and came back whole", LEFT_ROOM, 1 }
};

static void one_fight(int n)
{
    const Goal *goal = &brother[n >> 8];
    int how = fight[n & 0xFF].how;

    player.CurrentPlane = (how == LOST_BEFORE) ? SPECTRAL : MATERIAL;
    frame();
    player.CurrentPlane = (how == CAME_AS_SPIRIT) ? SPECTRAL : MATERIAL;
    raziel->currentStreamUnitID = goal->unit;
    set_variable(goal, (how == DEAD_BEFORE) ? goal->least : 0);
    frame();
    player.CurrentPlane = ((how == LOST_BODY) || (how == LEFT_ROOM)) ? SPECTRAL : MATERIAL;
    frame();

    if (how == LEFT_ROOM)
    {
        raziel->currentStreamUnitID = OTHER_ROOM;
        frame();
        raziel->currentStreamUnitID = goal->unit;
    }

    player.CurrentPlane = MATERIAL;
    frame();
    set_variable(goal, goal->least);
    frame();
    CHECK(is_unlocked("Fragile Matter") == fight[n & 0xFF].unlocks);
    CHECK(is_unlocked("Did It Trouble You?") == 0);
}

static void no_fight(int unused) { (void)unused; frame(); CHECK((is_unlocked("Fragile Matter") == 1) && (is_unlocked("Did It Trouble You?") == 0)); }

static void last_fight(int n)
{
    raziel->currentStreamUnitID = brother[n].unit;
    set_variable(&brother[n], 0);
    frame();
    set_variable(&brother[n], brother[n].least);
    frame();
    CHECK(is_unlocked("Did It Trouble You?") == (n == 3));
}

/* he sees a living brother, and then goes to the room of a dead one */
static void two_rooms(int unused)
{
    (void)unused;
    set_variable(&brother[1], 0);
    set_variable(&brother[0], brother[0].least);
    raziel->currentStreamUnitID = brother[1].unit;
    frame();
    raziel->currentStreamUnitID = brother[0].unit;
    frame();
    CHECK(is_unlocked("Fragile Matter") == 0);
}

static void order(int kain)
{
    Goal zephon = { ROOM_ZEPHON, 4, 4, 2 }, pillars = { ROOM_KAIN, 1, 4, 2 };

    set_variable(&pillars, kain);
    frame();
    CHECK(is_unlocked("Free Will") == (uncut ? 0 : -1));
    set_variable(&zephon, 2);
    frame();
    CHECK(is_unlocked("Free Will") == (uncut ? (kain < 2) : -1));
    CHECK(uncut || (strstr(file_text(), "u_") == NULL));
}

static void test_brothers(void)
{
    int i, k;

    for (i = 0; i < COUNT(fight); i++)
    {
        for (k = 0; k < COUNT(brother); k++)
        {
            scenario = fight[i].name;
            clear_folder();
            uncut = (k == FOUR);
            start(one_fight, i | (k << 8));
        }
    }

    scenario = "from a living brother to a dead one";
    clear_folder();
    start(two_rooms, 0);

    scenario = "all four, each in a start of its own";
    clear_folder();

    for (k = 0; k < FOUR; k++)
    {
        start(last_fight, k);
    }

    for (i = 0; i < FOUR; i++)
    {
        scenario = "Turel, and all but one of the four";
        clear_folder();
        uncut = 1;

        for (k = 0; k < COUNT(brother); k++)
        {
            if (k != i)
            {
                start(one_fight, k << 8);
            }
        }

        start(no_fight, 0);
    }

    for (uncut = 0; uncut < 2; uncut++)
    {
        for (i = 0; i <= 2; i++)
        {
            int mode = uncut;

            scenario = "Zephon, and Kain before or after";
            clear_folder();
            uncut = mode;
            start(order, i);
        }
    }
}

int main(void)
{
    CHECK(mkdtemp(folder) != NULL);

    test_list();
    test_rows();
    test_records();
    test_file();
    test_off();
    test_notices();
    test_ways();
    test_runs();
    scenario = "ten without the Reaver";
    clear_folder();
    start(other_weapon, 0);
    test_possession();
    test_brothers();

    clear_folder();
    CHECK(rmdir(folder) == 0);

    return 0;
}
