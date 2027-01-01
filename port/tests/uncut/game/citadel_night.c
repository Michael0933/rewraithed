/* uncut_citadel_night.c: who is in the streets of the Human Citadel by day and at night. The game's own
 * code loads the room (STREAM.c), keeps the records of people (SAVEINFO.c) and uses them (INSTANCE.c). */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "uncut_routes.h"
#include "../../common/check.h"

#include <string.h>

enum { UNIT = 12, NOT_SAVED = 0x10000, NOT_LOADED = 0x4000 };
enum { VILLAGER, WALKER, HUNTER, GUARD, OTHER, SCENE_WORSHIPPER, PEOPLE };

void SAVE_Init_psx(GameTracker *gt);
void SAVE_IntroForStreamID(StreamUnit *streamUnit);

/* the data of a monster's intro (MON_ProcessIntro): a command, how many numbers it has, and these */
#define COMMAND(n, numbers) ((n) | (numbers) << 16)
static const long shy[] = { COMMAND(INI_TRIGGERED, 1), 9, COMMAND(3, 1), 77, 0 }, walks[] = { COMMAND(10, 2), 31, 32, COMMAND(14, 1), UNIT, 0 };
static const long shoots[] = { COMMAND(14, 1), UNIT, COMMAND(10, 1), 33, COMMAND(INI_TRIGGERED, 1), 10, 0 }, guards[] = { COMMAND(5, 1), 640, COMMAND(INI_TRIGGERED, 1), 7, 0 };

/* the word of the behaviour after he notices Raziel, or 0 */
static const struct { const char *name; long id; const long *data; int words, triggered, atNight; } person[PEOPLE] =
{
    { "vlgra", 101, shy, COUNT(shy), 1, 11 }, { "vlgrc", 102, walks, COUNT(walks), 0, 0 }, { "Hunter", 103, shoots, COUNT(shoots), 5, 11 },
    { "hunter", 104, guards, COUNT(guards), 3, 7 }, { "sluagh", 105, shy, COUNT(shy), 1, 9 }, { "wrshp", 106, NULL, 0, 0, 0 }
};

static int uncut = 1, made = 1, cycle = 1;
static StreamUnit *unit = &StreamTracker.StreamList[3];
static Level level;
static Terrain terrain;
static BSPTree tree;
static Intro intros[PEOPLE];
static long data[PEOPLE][16];
static long no_portals;
static InstanceList instances;
static Instance raziel;
static ObjectTracker objects[48];

int uncut_way_made(UncutWay way) { CHECK(way == WAY_CITADEL); return made; }
int *port_daylight_option(void) { return &cycle; }
int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
char *MEMPACK_Malloc(unsigned long size, unsigned char type) { static long memory[0x8000]; (void)type; CHECK(size <= sizeof(memory)); return (char *)memory; }
int port_mod_has_file(const char *path) { (void)path; return 0; }
long LOAD_DoesFileExist(char *name) { (void)name; return 0; }
void LOAD_NonBlockingBinaryLoad(char *fileName, void *retFunc, void *retData, void *retData2, void **retPointer, long memType)
{
    (void)fileName, (void)retFunc, (void)retData, (void)retData2, (void)retPointer, (void)memType;      /* it goes on loading */
}
void LOAD_SetSearchDirectory(long id) { (void)id; }

/* the rest of the load does not matter here */
void STREAM_NextLoadAsNormal() { }
void LIGHT_CalcDQPTable(Level *unused) { (void)unused; }
void EVENT_LoadEventsForLevel(long id, Level *unused) { (void)id, (void)unused; }
void PLANAPI_InitPlanMkrList(StreamUnit *unused) { (void)unused; }
void EVENT_AddStreamToInstanceList(StreamUnit *unused) { (void)unused; }
void port_daylight_load(StreamUnit *unused) { (void)unused; }
void port_daylight_restore(void) { }
void port_last_rush_load(StreamUnit *unused) { (void)unused; }
int port_last_rush_forgets(SavedIntroWithIntro *saved, Intro *intro, int *deleted) { (void)saved, (void)intro, (void)deleted; return 0; }

/* The room by day, loaded by the game at this time. `named`: its list has the worshipper. */
static void load(int time, int named)
{
    static char names[2][3][16] = { { "vlgr", "sluagh", { (char)255 } }, { "sluagh", "WRSHP", { (char)255 } } };
    static char world[] = "street1";
    int i;

    memset(&level, 0, sizeof(level));
    memset(objects, 0, sizeof(objects));
    memset(unit, 0, sizeof(*unit));
    memset(intros, 0, sizeof(intros));

    for (i = 0; i < PEOPLE; i++)
    {
        strcpy(intros[i].name, person[i].name);
        intros[i].UniqueID = person[i].id;
        intros[i].flags = 1 << i;
        intros[i].data = (person[i].data != NULL) ? data[i] : NULL;
        memcpy(data[i], person[i].data, (size_t)person[i].words * sizeof(long));
    }

    terrain = (Terrain){ .numBSPTrees = 1, .BSPTreeArray = &tree, .StreamUnits = &no_portals, .numIntros = PEOPLE, .introList = intros };
    level.terrain = &terrain;
    level.numIntros = PEOPLE;
    level.introList = intros;
    level.objectNameList = names[named];
    level.worldName = world;
    level.waterZLevel = 1;
    level.streamUnitID = unit->StreamUnitID = UNIT;
    unit->level = &level;
    strcpy(unit->baseAreaName, world);
    gameTrackerX.timeOfDay = (short)time;
    STREAM_FinishLoad(unit);
    CHECK(unit->used == 2);
}

/* the room has worshippers now, or the disc's people */
static void check_people(int worshippers)
{
    int i, k;

    for (i = 0; i < PEOPLE; i++)
    {
        int here = worshippers && (i < OTHER);

        CHECK(strcmp(intros[i].name, here ? "wrshp" : person[i].name) == 0);
        CHECK(intros[i].UniqueID == person[i].id);
        CHECK((intros[i].flags & (NOT_SAVED | 0x3F)) == ((here ? NOT_SAVED : 0) | 1 << i));

        for (k = 0; k < person[i].words; k++)       /* the path, the rooms and the guard range stay */
        {
            CHECK(data[i][k] == ((here && (k == person[i].triggered) && (k > 0)) ? person[i].atNight : person[i].data[k]));
        }
    }
}

static void check_rooms(void)
{
    static const struct { const char *name; int time, named, made, uncut, cycle, worshippers; } row[] =
    {
        { "noon", 1200, 1, 1, 1, 1, 0 }, { "the last minute of dawn", 659, 1, 1, 1, 1, 0 }, { "the last minute of dusk", 1859, 1, 1, 1, 1, 0 },
        { "the first minute of the night", 1900, 1, 1, 1, 1, 1 }, { "midnight", 0, 1, 1, 1, 1, 1 }, { "the last minute of the night", 600, 1, 1, 1, 1, 1 },
        { "a room that does not load him", 2300, 0, 1, 1, 1, 0 }, { "a prototype's areas", 2300, 1, 0, 1, 1, 0 }, { "the game without -uncut", 2300, 1, 1, 0, 1, 0 },
        { "no day and night cycle", 2300, 1, 1, 1, 0, 0 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        made = row[i].made;
        uncut = row[i].uncut;
        cycle = row[i].cycle;
        load(row[i].time, row[i].named);
        check_people(row[i].worshippers);

        /* the game knows him before it looks who can be there */
        CHECK(!(intros[HUNTER].flags & NOT_LOADED) == row[i].worshippers);
    }

    made = uncut = cycle = 1;
}

/* a record of this person, who was in `state` when Raziel left the room */
static void save(int who, int state)
{
    SavedIntroWithIntro *saved = SAVE_GetSavedBlock(SAVED_ID_INSTANCE_WITH_INTRO, sizeof(MonsterSaveInfo));

    saved->introUniqueID = (short)person[who].id;
    saved->birthUnitID = UNIT;
    saved->introOffset = (short)who;
    ((MonsterSaveInfo *)(saved + 1))->state = state;
}

static void check_records(void)
{
    static const struct { const char *name; int state, dead; } row[] =
    {
        { "a hunter who lives", MONSTER_STATE_IDLE, 0 }, { "a hunter who fights", MONSTER_STATE_COMBAT, 0 }, { "a hunter of stone", MONSTER_STATE_PETRIFIED, 0 },
        { "a hunter's body", MONSTER_STATE_DEAD, 1 }, { "a hunter who falls", MONSTER_STATE_GENERALDEATH, 1 },
        { "a hunter on a spear", MONSTER_STATE_IMPALEDEATH, 1 }, { "a hunter on a spike", MONSTER_STATE_TERRAINIMPALEDEATH, 1 }
    };
    int i;

    for (i = 0; i < 2 * COUNT(row); i++)
    {
        const int night = i % 2, dead = row[i / 2].dead;

        /* a hunter who lives is before the guard in the save, and the worshipper of a scene after him */
        scenario = row[i / 2].name;
        SAVE_Init_psx(&gameTrackerX);
        save(HUNTER, MONSTER_STATE_IDLE);
        save(GUARD, row[i / 2].state);
        save(SCENE_WORSHIPPER, MONSTER_STATE_IDLE);
        load(night ? 2300 : 1200, 1);
        CHECK(!SAVE_HasSavedIntro(&intros[HUNTER], UNIT) == night);
        CHECK(!SAVE_HasSavedIntro(&intros[GUARD], UNIT) == (night && !dead));
        CHECK(SAVE_HasSavedIntro(&intros[SCENE_WORSHIPPER], UNIT));
        CHECK(strcmp(intros[GUARD].name, (night && !dead) ? "wrshp" : "hunter") == 0);
        CHECK(strcmp(intros[HUNTER].name, night ? "wrshp" : person[HUNTER].name) == 0);
    }
}

int main(void)
{
    raziel.object = calloc(1, sizeof(Object));
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.instanceList = &instances;
    gameTrackerX.GlobalObjects = objects;
    SAVE_Init_psx(&gameTrackerX);
    check_rooms();
    check_records();

    puts("PASS citadel night");

    return 0;
}
