/* uncut_last_rush.c: the hunt through the Cathedral, from the valve of the Pinnacle to its organ. The game's own code
 * loads the rooms (STREAM.c), keeps the save (SAVEINFO.c) and brings the dead back (MONAPI.c). */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONSENSE.h"
#include "Game/OBTABLE.h"
#include "Game/PHYSICS.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "uncut_cathedral.h"
#include "uncut_routes.h"
#include "uncut_spirit.h"
#include "../../common/check.h"

#include "../../../src/hasm/hasm_bsp.h"

#include <string.h>

enum { UNIT = 12, CATHY55 = -4744, CATHY56 = -4743, CATHY63 = -4736 };
enum { INTRODUCED = 8, STOPPED = 0x400, DANGER = 8, FORGE = 0x100, GLYPH = 0x200, BATTLE = 0x400 };
enum { FIRST_ID = 7730, OWN = 2, ADDED = 4 };       /* cathy38 has the first four of the list */

int FindObjectName(char *name);
void MONSENSE_InitIRList(MonsterVars *mv, MonsterIR *list, int num);     /* MONSENSE.c */
void SAVE_Init_psx(GameTracker *gt);
void MONAPI_DeleteRegen(MONAPI_Regenerator *regen);

static int uncut = 1, made = 1;
static StreamUnit *unit = &StreamTracker.StreamList[3];
static Level level;
static Terrain terrain;
static BSPTree tree[2];
static Intro intros[OWN + ADDED + 1];
static char names[5][16], music[4], world[16];
static long no_portals;
static InstanceList instances;
static InstancePool pool;
static Instance raziel;
static ObjectTracker objects[48];
ObjectAccess objectAccess[32];

int uncut_way_made(UncutWay way) { return (way == WAY_LAST_RUSH) && made; }
int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
char *MEMPACK_Malloc(unsigned long size, unsigned char type) { static long memory[0x8000]; (void)type; CHECK(size <= sizeof(memory)); return (char *)memory; }
int port_mod_has_file(const char *path) { (void)path; return 0; }
long LOAD_DoesFileExist(char *name) { (void)name; return 0; }
void LOAD_NonBlockingBinaryLoad(char *fileName, void *retFunc, void *retData, void *retData2, void **retPointer, long memType)
{
    (void)fileName, (void)retFunc, (void)retData, (void)retData2, (void)retPointer, (void)memType;
}
void LOAD_SetSearchDirectory(long id) { (void)id; }

/* the rest of the load does not matter here */
void STREAM_NextLoadAsNormal() { }
void LIGHT_CalcDQPTable(Level *unused) { (void)unused; }
void EVENT_LoadEventsForLevel(long id, Level *unused) { (void)id, (void)unused; }
void PLANAPI_InitPlanMkrList(StreamUnit *unused) { (void)unused; }
void EVENT_AddStreamToInstanceList(StreamUnit *unused) { (void)unused; }
void port_pipe_sound_frame(int ticks) { (void)ticks; }
void port_daylight_load(StreamUnit *unused) { (void)unused; }
void port_daylight_restore(void) { }
void port_ending_frame(void) { }
int port_uncut_in_material(void) { return (gameTrackerX.gameData.asmData.MorphType == 0) && (gameTrackerX.gameData.asmData.MorphTime == 1000); }
int *port_daylight_option(void) { static int cycle; return &cycle; }     /* the hunt does not ask for the hour */

/* --- the webs of the rooms, and their blasts (uncut_pipe_blast.c) --- */

static long clear_room, blast_room;     /* their units. 0: none */
static int blast_state = BLAST_PLAYS, blast_frames, rises;

void port_pipe_blast_frame(void) { blast_frames++; }
int port_pipes_clear(long id) { return (clear_room != 0) && (id == clear_room); }
int port_pipe_blast_state(long id) { return ((blast_room != 0) && (id == blast_room)) ? blast_state : NO_BLAST; }
int port_pipe_blast_rises(void) { return rises; }

/* --- the story --- */

/* What the scripts of two rooms remember. The organ and the valve are in one room, in this order */
enum { ORGAN, VALVE, ZEPHON, FACTS };

static const struct { int room, number, variable; } place[FACTS] = { { CATHY56, 3, 0 }, { CATHY56, 4, 0 }, { CATHY55, 4, 4 } };
static const int hunt[FACTS] = { 0, 1, 2 }, quiet[FACTS] = { 1, 1, 2 };       /* before the organ and after it */
static Event event[FACTS];

/* in the rooms, or in the save */
static void set_story(const int value[FACTS], int inMemory)
{
    static struct { long count; Event *event[FACTS]; } events[FACTS];
    static Terrain ground;
    static Level room[FACTS];
    static char no_names[] = { (char)255 };
    int i, k;

    ground.StreamUnits = &no_portals;

    for (i = 0; i < FACTS; i++)
    {
        StreamUnit *there = &StreamTracker.StreamList[4 + i];

        memset(there, 0, sizeof(*there));

        if (!inMemory)
        {
            /* the game has a short record for small numbers */
            if (i & 1)
            {
                SavedEvent *saved = SAVE_GetSavedBlock(SAVED_ID_EVENT, 0);

                saved->areaID = place[i].room;
                saved->eventNumber = (short)place[i].number;
                saved->eventVariables[place[i].variable] = (short)value[i];
            }
            else
            {
                SavedEventSmallVars *saved = SAVE_GetSavedBlock(SAVED_ID_EVENT_SMALL_VARS, 0);

                saved->areaID = place[i].room;
                saved->eventNumber = (char)place[i].number;
                saved->eventVariables[place[i].variable] = (char)value[i];
            }

            continue;
        }

        event[i].eventNumber = (short)place[i].number;
        event[i].eventVariables[place[i].variable] = (short)value[i];
        events[i].count = 0;

        for (k = 0; k < FACTS; k++)
        {
            if (place[k].room == place[i].room)
            {
                events[i].event[events[i].count++] = &event[k];
            }
        }

        room[i].terrain = &ground;
        room[i].objectNameList = no_names;
        room[i].PuzzleInstances = (EventPointers *)&events[i];
        room[i].streamUnitID = there->StreamUnitID = place[i].room;
        there->level = &room[i];
        there->used = 2;
    }
}

/* All objects that the game asked for are in memory */
static void objects_come(void)
{
    int i;

    for (i = 0; i < COUNT(objects); i++)
    {
        if (objects[i].objectStatus == OBJECTTRACKER_LOADING)
        {
            objects[i].objectStatus = OBJECTTRACKER_USED;
        }
    }
}

/* A room as the builder leaves it: its vampires are behind the ends of the two lists */
static void load(const char *name, int flags)
{
    int i;

    memset(&level, 0, sizeof(level));
    memset(objects, 0, sizeof(objects));
    memset(unit, 0, sizeof(*unit));
    memset(intros, 0, sizeof(intros));
    memset(names, 0, sizeof(names));

    for (i = 0; i < OWN + ADDED; i++)
    {
        strcpy(intros[i].name, (i < OWN + 2) ? "wallcr" : "skinner");
        intros[i].UniqueID = (i < OWN) ? 3236 + i * 4 : FIRST_ID + i - OWN;
        intros[i].position.x = (short)(1000 * (i + 1));
        intros[i].rotation.z = (short)(100 * (i + 1));
    }

    strcpy(names[0], "valve");
    strcpy(names[1], "wallcr");
    strcpy(names[2], "skinner");
    names[2][0] = names[3][0] = (char)255;
    strcpy(music, "ca");
    strcpy(world, name);
    terrain = (Terrain){ .numBSPTrees = 2, .BSPTreeArray = tree, .StreamUnits = &no_portals, .numIntros = OWN, .introList = intros };
    level.terrain = &terrain;
    level.numIntros = OWN;
    level.introList = intros;
    level.objectNameList = names;
    level.worldName = world;
    level.dynamicMusicName = music;
    level.unitFlags = (short)flags;
    level.waterZLevel = 1;
    level.streamUnitID = unit->StreamUnitID = (strcmp(name, "cathy63") == 0) ? CATHY63 : UNIT;
    unit->level = &level;
    strcpy(unit->baseAreaName, world);
    STREAM_FinishLoad(unit);
    CHECK(unit->used == 2);
    objects_come();
}

/* Zephon's room: his body and four legs, between two other objects. His pictures load, or not */
static void load_nest(int on)
{
    enum { PARTS = 7, FIRST = 1668, OBJECTS = 4 };
    static const char *const object[PARTS] = { "portal", "walboss", "walbosb", "walbosb", "walbosb", "walbosb", "portal" };
    static const char *const listed[OBJECTS] = { "autoface", "walbosb", "WALBOSS", "portal" };
    static Intro parts[PARTS];
    static char list[OBJECTS + 1][16], nest_name[] = "cathy55";
    int i;

    memset(&level, 0, sizeof(level));
    memset(objects, 0, sizeof(objects));
    memset(unit, 0, sizeof(*unit));
    memset(parts, 0, sizeof(parts));

    for (i = 0; i < PARTS; i++)
    {
        strcpy(parts[i].name, object[i]);
        parts[i].UniqueID = FIRST + i;
    }

    for (i = 0; i < OBJECTS; i++)
    {
        strcpy(list[i], listed[i]);
    }

    list[OBJECTS][0] = (char)255;
    terrain = (Terrain){ .numBSPTrees = 2, .BSPTreeArray = tree, .StreamUnits = &no_portals, .numIntros = PARTS, .introList = parts };
    level.terrain = &terrain;
    level.numIntros = PARTS;
    level.introList = parts;
    level.objectNameList = list;
    level.worldName = nest_name;
    level.waterZLevel = 1;
    level.streamUnitID = unit->StreamUnitID = CATHY55;
    unit->level = &level;
    strcpy(unit->baseAreaName, nest_name);
    STREAM_FinishLoad(unit);

    CHECK((FindObjectName("walboss") == -1) == on);
    CHECK((FindObjectName("walbosb") == -1) == on);
    CHECK((FindObjectName("autoface") >= 0) && (FindObjectName("portal") >= 0));

    for (i = 0; i < PARTS; i++)
    {
        const int gone = on && (i > 0) && (i < PARTS - 1);

        CHECK(!SAVE_IsUniqueIDDeadDead(FIRST + i) == !gone);
        CHECK(!(parts[i].flags & 0x4000));      /* a script that asks for his place gets the same answer as before */
    }
}

/* The room is as the builder left it, or it has the hunt */
static void check_room(int on, int vampires, int theme, int flags)
{
    int k;

    CHECK((level.numIntros == OWN + vampires) && (terrain.numIntros == level.numIntros));
    CHECK(((unsigned char)names[2][0] == 255) == (vampires == 0));
    CHECK((unsigned char)names[3][0] == 255);
    CHECK((vampires == 0) || (strcmp(names[2], "skinner") == 0));
    CHECK(strcmp(music, theme ? "kn" : "ca") == 0);
    CHECK(level.unitFlags == (theme ? ((flags & ~BATTLE) | DANGER) : flags));     /* in a battle's room Kain's theme is that of his fight */

    for (k = 0; k < OWN + ADDED; k++)       /* the room's own two, and the others */
    {
        CHECK(intros[k].flags == ((on && (k < OWN)) ? INTRODUCED : 0));
    }
}

static void check_load(void)
{
    static const struct { const char *scenario, *room; int organ, made, uncut, flags, on, vampires, theme; } row[] =
    {
        { "after the valve", "cathy38", 0, 1, 1, 0, 1, ADDED, 1 }, { "after the organ", "cathy38", 1, 1, 1, 0, 0, 0, 0 },
        { "a prototype's areas", "cathy38", 0, 0, 1, 0, 0, 0, 0 }, { "the game without -uncut", "cathy38", 0, 1, 0, 0, 0, 0, 0 },
        { "another room of the Cathedral", "cathy36", 0, 1, 1, 0, 1, 0, 1 }, { "a room of the list with another's vampires", "cathy40", 0, 1, 1, 0, 1, 0, 1 },
        { "the Sound Forge", "cathy44", 0, 1, 1, FORGE, 1, 0, 0 }, { "a glyph's room", "cathy58", 0, 1, 1, GLYPH, 1, 0, 0 },
        { "Zephon's room", "cathy55", 0, 1, 1, BATTLE, 1, 0, 1 }, { "Zephon's room after the organ", "cathy55", 1, 1, 1, BATTLE, 0, 0, 0 },
        { "a room elsewhere", "city2", 0, 1, 1, 0, 0, 0, 0 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].scenario;
        SAVE_Init_psx(&gameTrackerX);
        set_story(row[i].organ ? quiet : hunt, 1);
        made = row[i].made;
        uncut = row[i].uncut;
        load(row[i].room, row[i].flags);
        check_room(row[i].on, row[i].vampires, row[i].theme, row[i].flags);
    }

    scenario = "all webs of the room are gone: its own two stay away, and nobody hunts him";
    SAVE_Init_psx(&gameTrackerX);
    set_story(hunt, 1);
    made = uncut = 1;
    clear_room = UNIT;
    load("cathy38", 0);
    check_room(1, 0, 1, 0);
    clear_room = UNIT + 1;
    load("cathy38", 0);
    check_room(1, ADDED, 1, 0);
    clear_room = 0;

    /* It is in memory beside the Pinnacle when the valve turns */
    for (i = 0; i < 4; i++)
    {
        static const struct { const char *scenario; int organ, made, uncut, theme; } tunnel[] =
        {
            { "the tunnel before the valve", 0, 1, 1, 1 }, { "the tunnel after the organ", 1, 1, 1, 0 },
            { "the tunnel in a prototype's areas", 0, 0, 1, 0 }, { "the tunnel without -uncut", 0, 1, 0, 0 }
        };
        const int story[FACTS] = { tunnel[i].organ, 0, 2 };

        scenario = tunnel[i].scenario;
        SAVE_Init_psx(&gameTrackerX);
        set_story(story, 1);
        made = tunnel[i].made;
        uncut = tunnel[i].uncut;
        load("cathy63", 0);
        check_room(0, 0, tunnel[i].theme, 0);
    }

    made = uncut = 1;
    scenario = "a new game";
    SAVE_Init_psx(&gameTrackerX);
    memset(&StreamTracker.StreamList[4], 0, FACTS * sizeof(StreamUnit));
    load("cathy38", 0);
    check_room(0, 0, 0, 0);
}

/* Raziel can turn the valve while Zephon lives. Each state of the two and of the organ, with their rooms in memory and in
 * the save. */
static void check_story(void)
{
    enum { STATES = 2 * 2 * 4 };
    static char name[80];
    int i;

    for (i = 0; i < 2 * STATES; i++)
    {
        const int state = i % STATES, inMemory = i / STATES;
        const int value[FACTS] = { [ORGAN] = state & 1, [VALVE] = (state >> 1) & 1, [ZEPHON] = state >> 2 };
        const int on = !value[ORGAN] && value[VALVE] && (value[ZEPHON] >= 2);

        sprintf(name, "%s: organ %d, valve %d, Zephon %d", inMemory ? "rooms" : "save", value[ORGAN], value[VALVE], value[ZEPHON]);
        scenario = name;
        SAVE_Init_psx(&gameTrackerX);
        set_story(value, inMemory);
        load("cathy38", 0);
        check_room(on, on ? ADDED : 0, on, 0);
        load_nest(on);
    }
}

/* Raziel was there, so the save has a record of the body and of each leg. The game uses it before it asks who is dead */
static void check_zephon(void)
{
    int on, id;

    for (on = 0; on < 2; on++)
    {
        scenario = on ? "Zephon's room in the hunt" : "Zephon's room without the hunt";
        SAVE_Init_psx(&gameTrackerX);
        set_story(on ? hunt : quiet, 1);

        for (id = 1668; id <= 1674; id++)
        {
            SavedIntro *saved = SAVE_GetSavedBlock(SAVED_ID_INSTANCE, 0);

            saved->introUniqueID = (short)id;
            saved->birthUnitID = CATHY55;
            saved->streamUnitID = UNIT + 1;         /* so the load itself does not use it */
        }

        load("cathy38", 0);
        CHECK(!SAVE_IsUniqueIDDeadDead(1669));
        load_nest(on);

        for (id = 1668; id <= 1674; id++)
        {
            Intro part = { .UniqueID = id };
            const int gone = on && (id >= 1669) && (id <= 1673);

            CHECK(!SAVE_HasSavedIntro(&part, CATHY55) == gone);
        }
    }
}

/* cathy38's own two have a record when Raziel left them there */
static void check_records(void)
{
    static const struct { const char *scenario; int state, on, stays; } row[] =
    {
        { "his vampires live, without the hunt", MONSTER_STATE_IDLE, 0, 1 }, { "his vampires live", MONSTER_STATE_IDLE, 1, 0 },
        { "his vampires fight", MONSTER_STATE_COMBAT, 1, 0 }, { "their bodies", MONSTER_STATE_DEAD, 1, 1 }, { "a vampire who falls", MONSTER_STATE_GENERALDEATH, 1, 1 }
    };
    int i, k;

    for (i = 0; i < COUNT(row); i++)
    {
        static const int id[] = { 3236, 3240 };

        scenario = row[i].scenario;
        SAVE_Init_psx(&gameTrackerX);
        set_story(row[i].on ? hunt : quiet, 1);

        for (k = 0; k < COUNT(id); k++)
        {
            SavedIntroWithIntro *saved = SAVE_GetSavedBlock(SAVED_ID_INSTANCE_WITH_INTRO, sizeof(MonsterSaveInfo));

            saved->introUniqueID = (short)id[k];
            saved->birthUnitID = UNIT;
            saved->introOffset = (short)((id[k] == 3240) ? 1 : 0);
            ((MonsterSaveInfo *)(saved + 1))->state = row[i].state;
        }

        load("cathy38", 0);

        for (k = 0; k < COUNT(id); k++)
        {
            Intro his = { .UniqueID = id[k] };

            CHECK(!SAVE_HasSavedIntro(&his, UNIT) == !row[i].stays);
        }
    }
}

/* --- the return --- */

enum { NOW = 100000, FORGETS = 5 };      /* the second: seconds (MonsterSubAttributes.forgetTime) */

static int in_picture, behind_wall, wall_not_drawn, wall_without_picture;      /* a bit for each place: 1 << intro */
static Intro *back;
static Position back_at;
static int lives;               /* 1: those who come are in the list of the living */

static void add_living(int id);

static int place_of(int x)
{
    return (x + 500) / 1000 - 1;
}

int hasm_sphere_in_view(const Position *centre, int radius, const CameraCore *camera)
{
    CHECK((radius >= 400) && (camera == &theCamera.core));
    return (in_picture >> place_of(centre->x)) & 1;
}

void PHYSICS_CheckLineInWorldMask(Instance *instance, PCollideInfo *hit)
{
    static TFace face[2] = { { .textoff = 8 }, { .textoff = 0xFFFF } };
    const int bit = 1 << place_of(hit->newPoint->vx);

    CHECK((instance == &raziel) && (hit->collideType == 1) && (hit->newPoint->vz != hit->oldPoint->vz));
    CHECK((hit->oldPoint->vx == theCamera.core.position.x) && (hit->oldPoint->vz == theCamera.core.position.z));
    hit->type = ((behind_wall | wall_not_drawn | wall_without_picture) & bit) ? 3 : 0;
    hit->segment = (wall_not_drawn & bit) != 0;
    hit->prim = &face[(wall_without_picture & bit) != 0];
    hit->inst = (Instance *)&level;
}

Instance *__wrap_INSTANCE_IntroduceInstance(Intro *intro, short streamUnitID)
{
    MONAPI_Regenerator *regen = GlobalSave->regenEntries;

    CHECK((streamUnitID == level.streamUnitID) && ((back == NULL) || lives));
    CHECK((FindObjectName(intro->name) >= 0) && (objects[FindObjectName(intro->name)].objectStatus == OBJECTTRACKER_USED));
    back = intro;
    back_at = intro->position;
    pool.numFreeInstances--;

    /* MON_DefaultInit does this (MONAPI_CheckGenerator) */
    while (regen->introUniqueID != intro->UniqueID)
    {
        regen++;
    }

    MONAPI_DeleteRegen(regen);

    if (lives)
    {
        add_living(intro->UniqueID);
        INSTANCE_Find(intro->UniqueID)->position = intro->position;
    }

    return &raziel;
}

static void check_returns(void)
{
    enum { HIM = OWN, OTHER, THIRD, FOURTH, ALL = 0xF << HIM, HERE = 1 << HIM, NOBODY = -1 };
    static const struct { const char *scenario; long id; int waited, seen, wall, notDrawn, noPicture, realm, morph, free, organ, spectral, place, listed; } row[] =
    {
        { "4.9 seconds, hidden", FIRST_ID, -100, 0, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "5 seconds, hidden", FIRST_ID, 10, 0, 0, 0, 0, 0, 1000, 20, 0, 0, HIM, 0 },
        { "5 seconds, others seen", FIRST_ID, 10, ALL & ~HERE, 0, 0, 0, 0, 1000, 20, 0, 0, HIM, 0 },
        { "5 seconds, seen", FIRST_ID, 10, HERE, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "behind a wall", FIRST_ID, 10, HERE, HERE, 0, 0, 0, 1000, 20, 0, 0, HIM, 0 },
        { "behind a group that is not drawn", FIRST_ID, 10, HERE, 0, HERE, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "behind a face with no picture", FIRST_ID, 10, HERE, 0, 0, HERE, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "seen for 4 seconds", FIRST_ID, 4000, HERE, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "seen for 6 seconds", FIRST_ID, 6000, HERE, 0, 0, 0, 0, 1000, 20, 0, 0, OTHER, 0 },
        { "seen for 6 seconds, and the next place too", FIRST_ID, 6000, HERE | 1 << OTHER, 0, 0, 0, 0, 1000, 20, 0, 0, THIRD, 0 },
        { "seen for 6 seconds, the next place behind a wall", FIRST_ID, 6000, ALL, 1 << FOURTH, 0, 0, 0, 1000, 20, 0, 0, FOURTH, 0 },
        { "all places seen", FIRST_ID, 60000, ALL, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "hidden after a long time", FIRST_ID, 60000, ALL & ~HERE, 0, 0, 0, 0, 1000, 20, 0, 0, HIM, 0 },
        { "Raziel is a spirit", FIRST_ID, 10, 0, 0, 0, 0, 1, 1000, 20, 0, 0, NOBODY, 1 },
        { "the spectral clock is far ahead", FIRST_ID, -100, 0, 0, 0, 0, 1, 1000, 20, 0, NOW, NOBODY, 1 },
        { "the world shifts", FIRST_ID, 10, 0, 0, 0, 0, 0, 500, 20, 0, 0, NOBODY, 1 },
        { "few places for objects", FIRST_ID, 10, 0, 0, 0, 0, 0, 1000, 4, 0, 0, NOBODY, 1 },
        { "the organ has sounded", FIRST_ID, 10, 0, 0, 0, 0, 0, 1000, 20, 1, 0, NOBODY, 0 },
        { "the organ, and he is seen", FIRST_ID, -100, HERE, 0, 0, 0, 0, 1000, 20, 1, 0, NOBODY, 0 },
        { "a vampire of the disc, seen", 3236, 10, 0xFF, 0, 0, 0, 0, 1000, 20, 0, 0, 0, 0 },
        { "a vampire of the disc, 4.9 seconds", 3236, -100, 0, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "a vampire of the disc, after the organ", 3236, 10, 0, 0, 0, 0, 0, 1000, 20, 1, 0, 0, 0 },
        { "a vampire of the disc, by the spectral clock", 3236, -100, 0, 0, 0, 0, 1, 1000, 20, 0, NOW, 0, 0 }
    };
    int i, k;

    for (i = 0; i < COUNT(row); i++)
    {
        MONAPI_Regenerator *regen;

        scenario = row[i].scenario;
        SAVE_Init_psx(&gameTrackerX);
        set_story(hunt, 1);
        load("cathy38", 0);
        event[ORGAN].eventVariables[0] = (short)row[i].organ;
        in_picture = row[i].seen;
        behind_wall = row[i].wall;
        wall_not_drawn = row[i].notDrawn;
        wall_without_picture = row[i].noPicture;
        gameTrackerX.gameData.asmData.MorphType = (short)row[i].realm;
        gameTrackerX.gameData.asmData.MorphTime = (short)row[i].morph;
        gameTrackerX.currentMaterialTime = NOW;
        gameTrackerX.currentSpectralTime = NOW + row[i].spectral;
        pool.numFreeInstances = row[i].free;
        back = NULL;

        /* another one waits behind him in the list */
        GlobalSave->numRegens = 2;
        regen = GlobalSave->regenEntries;
        regen[0] = (MONAPI_Regenerator){ NOW - row[i].waited, (short)row[i].id, UNIT };
        regen[1] = (MONAPI_Regenerator){ NOW * 3, 3240, UNIT };
        MONAPI_ProcessGenerator();

        CHECK((back != NULL) == (row[i].place != NOBODY));
        CHECK((back == NULL) || ((back->UniqueID == row[i].id) && (place_of(back_at.x) == row[i].place) && (back->rotation.z == 100 * (row[i].place + 1))));
        CHECK(GlobalSave->numRegens == 1 + row[i].listed);
        CHECK(regen[row[i].listed].introUniqueID == 3240);

        for (k = 0; k < OWN + ADDED; k++)       /* each place has one vampire */
        {
            const int at = (row[i].place > HIM) ? ((k == HIM) ? row[i].place : (k == row[i].place) ? HIM : k) : k;

            CHECK((intros[k].position.x == 1000 * (at + 1)) && (intros[k].rotation.z == 100 * (at + 1)));
        }
    }

    scenario = "a web burns, or its scene plays: he waits, and is not forgotten";
    SAVE_Init_psx(&gameTrackerX);
    set_story(hunt, 1);
    load("cathy38", 0);
    gameTrackerX.gameData.asmData.MorphType = 0;
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    pool.numFreeInstances = 20;
    in_picture = 0;
    blast_room = clear_room = UNIT;
    back = NULL;
    GlobalSave->numRegens = 1;
    GlobalSave->regenEntries[0] = (MONAPI_Regenerator){ NOW - 10, FIRST_ID, UNIT };

    for (blast_state = BLAST_COMES; blast_state <= BLAST_PLAYS; blast_state++)
    {
        if (blast_state != BLAST_GOES)
        {
            MONAPI_ProcessGenerator();
            CHECK((back == NULL) && (GlobalSave->numRegens == 1));
        }
    }

    blast_state = BLAST_PLAYS;
    blast_room = clear_room = UNIT + 1;
    MONAPI_ProcessGenerator();
    CHECK((back == &intros[HIM]) && (GlobalSave->numRegens == 0));

    scenario = "the last web of the room is gone: the game forgets him, also one who died before";
    load("cathy38", 0);
    blast_room = 0;
    clear_room = UNIT;
    back = NULL;
    GlobalSave->numRegens = 1;
    GlobalSave->regenEntries[0] = (MONAPI_Regenerator){ NOW + 3000, FIRST_ID, UNIT };
    MONAPI_ProcessGenerator();
    CHECK((back == NULL) && (GlobalSave->numRegens == 0));
    clear_room = 0;

    scenario = "his room is gone";
    GlobalSave->numRegens = 1;
    GlobalSave->regenEntries[0] = (MONAPI_Regenerator){ NOW * 3, FIRST_ID, UNIT + 1 };
    back = NULL;
    MONAPI_ProcessGenerator();
    CHECK((back == NULL) && (GlobalSave->numRegens == 0));

    scenario = "a save with him, and a room without him";
    event[ORGAN].eventVariables[0] = 1;
    load("cathy38", 0);
    GlobalSave->numRegens = 1;
    GlobalSave->regenEntries[0] = (MONAPI_Regenerator){ NOW - 10, FIRST_ID, UNIT };
    MONAPI_ProcessGenerator();
    CHECK((back == NULL) && (GlobalSave->numRegens == 1));
    event[ORGAN].eventVariables[0] = 0;
    load("cathy38", 0);

    scenario = "the game without -uncut, seen";
    uncut = 0;
    in_picture = 0xFF;
    GlobalSave->numRegens = 1;
    GlobalSave->regenEntries[0] = (MONAPI_Regenerator){ NOW - 10, FIRST_ID, UNIT };
    MONAPI_ProcessGenerator();
    CHECK(back == &intros[HIM]);
    uncut = 1;
    back = NULL;

    scenario = "a scene";
    GlobalSave->numRegens = 1;
    GlobalSave->regenEntries[0] = (MONAPI_Regenerator){ 1, FIRST_ID, UNIT };
    GlobalSave->flags |= 1;
    MONAPI_ProcessGenerator();
    CHECK((back == NULL) && (GlobalSave->numRegens == 1));
}

/* --- the Pinnacle --- */

/* The scene's four, then two Zephonim, then two of each guest clan */
enum { SCENE_ID = 6648, PLACES = 4, ZEPHONIM = 7755, GUESTS = 7757, GUEST_CLANS = 4, PEAK_INTROS = PLACES + 2 + 2 * GUEST_CLANS, MOST_WAITING = 9 };

static const char *const clan[GUEST_CLANS] = { "skinner", "ronin", "aluka", "morlock" };
static Intro peak[PEAK_INTROS];
static Instance living[PEAK_INTROS + 4];
static Object vampire;
static int posts, posted[COUNT(living)], killed[COUNT(living)];
static unsigned long now;

static void vampire_message(Instance *him, unsigned long message, uintptr_t data)
{
    CHECK((message == 0x40017) && (data == 3));       /* burned, as by ATTR_DESTROY 259 */
    posts++;
    posted[him - living]++;
}

static uintptr_t vampire_query(Instance *him, unsigned long query)
{
    CHECK(query == queryHitState);
    return killed[him - living];
}

/* what he remembers is the game's (MONSENSE.c) */
static struct { MonsterVars vars; MonsterIR memory[5]; } mind[COUNT(living)];

unsigned long MON_GetTime(Instance *him) { (void)him; return gameTrackerX.currentMaterialTime; }
static uintptr_t raziel_query(Instance *he, unsigned long query) { (void)he; return query == queryWhatAmI; }

/* Raziel is his enemy, and the game does not stop him when he is far away */
static int knows(const Instance *him)
{
    const MonsterIR *enemy = ((MonsterVars *)him->extraData)->enemy;
    const int does = (enemy != NULL) && (enemy->instance == &raziel) && ((enemy->mirFlags & 1) != 0);

    CHECK(((him->flags2 & 0x80) != 0) == does);

    return does;
}

static void add_living(int id)
{
    static MonsterAllegiances allegiances = { .enemies = 1 };
    static MonsterSubAttributes attributes = { .allegiances = &allegiances, .forgetTime = FORGETS };
    Instance *him = living;
    MonsterVars *mv;

    while (him->introUniqueID != 0)
    {
        him++;
    }

    CHECK(him < living + COUNT(living));
    memset(him, 0, sizeof(*him));
    mv = &mind[him - living].vars;
    memset(mv, 0, sizeof(mind[0]));
    mv->subAttr = &attributes;
    mv->alertCount = 1;
    MONSENSE_InitIRList(mv, mind[him - living].memory, COUNT(mind[0].memory));
    him->extraData = mv;
    him->currentStreamUnitID = level.streamUnitID;
    him->introUniqueID = id;
    him->object = &vampire;
    him->messageFunc = (void *)vampire_message;
    him->queryFunc = (void *)vampire_query;
    him->position.x = (short)(-1000 * (1 + him - living));
    him->next = instances.first;
    instances.first = him;
}

static int is_living(int id)
{
    return INSTANCE_Find(id) != NULL;
}

/* His body is gone, and the game writes down when he comes back (MONAPI_AddToGenerator) */
static void dies(int id)
{
    Instance *him = INSTANCE_Find(id), **link = &instances.first;

    CHECK(him != NULL);

    while (*link != him)
    {
        link = &(*link)->next;
    }

    *link = him->next;
    him->introUniqueID = 0;
    pool.numFreeInstances++;
    GlobalSave->regenEntries[(int)GlobalSave->numRegens++] = (MONAPI_Regenerator){ now + 5000, (short)id, CATHY56 };
}

static void load_peak(void)
{
    static struct { long count; Event *event[2]; } events = { 2, { &event[ORGAN], &event[VALVE] } };
    static char peak_name[] = "cathy56";
    int i;

    memset(&level, 0, sizeof(level));
    memset(objects, 0, sizeof(objects));
    memset(unit, 0, sizeof(*unit));
    memset(peak, 0, sizeof(peak));
    memset(names, 0, sizeof(names));
    memset(living, 0, sizeof(living));
    instances.first = NULL;

    for (i = 0; i < PEAK_INTROS; i++)
    {
        strcpy(peak[i].name, (i < PLACES + 2) ? "wallcr" : clan[(i - PLACES - 2) / 2]);
        peak[i].UniqueID = (i < PLACES) ? SCENE_ID + i : ZEPHONIM + i - PLACES;
        peak[i].flags = INTRODUCED;
        peak[i].position.x = (short)(1000 * (i + 1));
        peak[i].rotation.z = (short)(100 * (i + 1));
    }

    strcpy(names[0], "wallcr");
    names[1][0] = (char)255;
    strcpy(music, "kn");
    terrain = (Terrain){ .numBSPTrees = 2, .BSPTreeArray = tree, .StreamUnits = &no_portals, .numIntros = PEAK_INTROS, .introList = peak };
    level.terrain = &terrain;
    level.numIntros = PEAK_INTROS;
    level.introList = peak;
    level.objectNameList = names;
    level.worldName = peak_name;
    level.dynamicMusicName = music;
    level.waterZLevel = 1;
    level.PuzzleInstances = (EventPointers *)&events;
    level.streamUnitID = unit->StreamUnitID = CATHY56;
    unit->level = &level;
    strcpy(unit->baseAreaName, peak_name);
    STREAM_FinishLoad(unit);
    CHECK((unit->used == 2) && (level.numIntros == PEAK_INTROS));
    objects_come();
    in_picture = behind_wall = wall_not_drawn = wall_without_picture = 0;
    lives = 1;
    pool.numFreeInstances = 20;
    raziel.currentStreamUnitID = CATHY56;
    gameTrackerX.gameData.asmData.MorphType = 0;
    gameTrackerX.gameData.asmData.MorphTime = 1000;
}

/* a frame at the time `now` + `later`: who comes, or 0. Never more than four, and two of them guests of one clan */
static int comes(int later)
{
    int id = 0, all = 0, guests = 0, clans = 0, i;

    now += later;
    gameTrackerX.currentMaterialTime = now;
    back = NULL;
    MONAPI_ProcessGenerator();
    id = (back != NULL) ? back->UniqueID : 0;

    for (i = 0; i < PEAK_INTROS; i++)
    {
        if (is_living(peak[i].UniqueID))
        {
            all++;

            if (peak[i].UniqueID >= GUESTS)
            {
                guests++;
                clans |= 1 << ((peak[i].UniqueID - GUESTS) / 2);
            }
        }
    }

    CHECK((all <= PLACES) && (guests <= 2) && ((clans & (clans - 1)) == 0));

    return id;
}

static void start_peak(const int story[FACTS])
{
    int i;

    SAVE_Init_psx(&gameTrackerX);
    set_story(story, 1);
    now = NOW;
    gameTrackerX.currentMaterialTime = now;
    load_peak();

    for (i = 0; i < PLACES; i++)
    {
        add_living(SCENE_ID + i);
    }
}

/* Each frame a hunter in Raziel's room learns where he is, and his memory starts again */
static void check_knows(void)
{
    enum { HELD = 4, DYING = 0x4000000, DEAD = 0x40000000, ELSEWHERE = UNIT };
    static const struct { const char *scenario; long id; const int *story; int made, uncut, room, hit, flags, realm, morph, does; } row[] =
    {
        { "a hunter of the Pinnacle", GUESTS, hunt, 1, 1, CATHY56, 0, 0, 0, 1000, 1 }, { "a hunter who followed him", FIRST_ID, hunt, 1, 1, CATHY56, 0, 0, 0, 1000, 1 },
        { "a hunter in another room", FIRST_ID, hunt, 1, 1, ELSEWHERE, 0, 0, 0, 1000, 0 }, { "a vampire of the scene", SCENE_ID, hunt, 1, 1, CATHY56, 0, 0, 0, 1000, 0 },
        { "a vampire of the disc", 3236, hunt, 1, 1, CATHY56, 0, 0, 0, 1000, 0 }, { "a hunter who dies", FIRST_ID, hunt, 1, 1, CATHY56, DYING, 0, 0, 1000, 0 },
        { "a dead hunter", FIRST_ID, hunt, 1, 1, CATHY56, DEAD, 0, 0, 1000, 0 }, { "Raziel possesses him", FIRST_ID, hunt, 1, 1, CATHY56, 0, HELD, 0, 1000, 0 },
        { "Raziel is a spirit", FIRST_ID, hunt, 1, 1, CATHY56, 0, 0, 1, 1000, 0 }, { "the world shifts", FIRST_ID, hunt, 1, 1, CATHY56, 0, 0, 0, 500, 0 },
        { "after the organ", FIRST_ID, quiet, 1, 1, CATHY56, 0, 0, 0, 1000, 0 }, { "a prototype's areas", FIRST_ID, hunt, 0, 1, CATHY56, 0, 0, 0, 1000, 0 },
        { "the game without -uncut", FIRST_ID, hunt, 1, 0, CATHY56, 0, 0, 0, 1000, 0 }
    };
    Instance *him;
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].scenario;
        start_peak(row[i].story);
        memset(living, 0, sizeof(living));
        memset(killed, 0, sizeof(killed));
        instances.first = NULL;
        add_living(row[i].id);
        him = living;
        him->currentStreamUnitID = row[i].room;
        ((MonsterVars *)him->extraData)->mvFlags = row[i].flags;
        killed[0] = row[i].hit;
        gameTrackerX.gameData.asmData.MorphType = (short)row[i].realm;
        gameTrackerX.gameData.asmData.MorphTime = (short)row[i].morph;
        made = row[i].made;
        uncut = row[i].uncut;
        MONAPI_ProcessGenerator();
        CHECK(knows(him) == row[i].does);
        made = uncut = 1;
    }

    scenario = "he never sees Raziel, and does not forget him";
    start_peak(hunt);
    memset(living, 0, sizeof(living));
    killed[0] = 0;
    instances.first = NULL;
    add_living(FIRST_ID);
    him->position = (Position){ 9000, 12000, 0 };
    comes(1000);
    CHECK(((MonsterVars *)him->extraData)->enemy->distance == 15000);       /* further than he sees: with 0 he would fight where he stands */
    ((MonsterVars *)him->extraData)->enemy->mirFlags &= ~0x100;             /* his own code has seen that Raziel is new (MONSENSE_ProcessIRList), */
    ((MonsterVars *)him->extraData)->enemy->distance = 700;                 /* and measures the way itself when he is near */
    comes(1000);
    CHECK(((MonsterVars *)him->extraData)->enemy->distance == 700);

    for (i = 0; i < 4 * FORGETS; i++)
    {
        comes(1000);
        MONSENSE_StartMonsterIRList(him);       /* the game forgets here */
        CHECK(knows(him));
    }

    scenario = "Raziel goes through a doorway: he follows, and then forgets him";
    raziel.currentStreamUnitID = ELSEWHERE;

    for (i = 0; i < FORGETS + 2; i++)
    {
        comes(1000);
        MONSENSE_StartMonsterIRList(him);
        CHECK((((MonsterVars *)him->extraData)->enemy != NULL) == (i < FORGETS));
    }
}

/* A web is gone and the game answers its script. In that frame those who wait are there, also in the picture and before their time.
 * The room's last web is gone too, so nobody comes later */
static void check_blast_returns(void)
{
    enum { WAITING = 4, OTHER_ROOM = UNIT + 1 };
    static Intro theirs = { .name = "wallcr", .UniqueID = FIRST_ID + 4 };
    static Terrain ground = { .StreamUnits = &no_portals };
    static Level other = { .streamUnitID = OTHER_ROOM, .terrain = &ground, .numIntros = 1, .introList = &theirs };
    static const struct { const char *scenario; int free, file, there, left; } row[] =
    {
        { "the blast: all who wait in the room are there", 20, 1, 2, 2 }, { "the blast, with one free place more than the last ones", 5, 1, 1, 3 },
        { "the blast, and only the last places are free", 4, 1, 0, 4 }, { "the blast, and his object is not in memory: he is not forgotten", 20, 0, 0, 4 }
    };
    int i, k;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].scenario;
        SAVE_Init_psx(&gameTrackerX);
        set_story(hunt, 1);
        clear_room = 0;
        load("cathy38", 0);
        StreamTracker.StreamList[7] = (StreamUnit){ .StreamUnitID = OTHER_ROOM, .used = 2, .level = &other };
        memset(living, 0, sizeof(living));
        instances.first = NULL;
        gameTrackerX.gameData.asmData.MorphType = 0;
        gameTrackerX.gameData.asmData.MorphTime = 1000;
        gameTrackerX.currentMaterialTime = NOW;
        in_picture = 0xFF;
        lives = 1;
        pool.numFreeInstances = row[i].free;
        objects[FindObjectName("wallcr")].objectStatus = row[i].file ? OBJECTTRACKER_USED : OBJECTTRACKER_LOADING;
        GlobalSave->numRegens = WAITING;
        GlobalSave->regenEntries[0] = (MONAPI_Regenerator){ NOW + 3000, FIRST_ID, UNIT };
        GlobalSave->regenEntries[1] = (MONAPI_Regenerator){ NOW * 3, 3240, UNIT };      /* a vampire of the disc */
        GlobalSave->regenEntries[2] = (MONAPI_Regenerator){ NOW + 3000, FIRST_ID + 4, OTHER_ROOM };
        GlobalSave->regenEntries[3] = (MONAPI_Regenerator){ NOW - 10, FIRST_ID + 1, UNIT };
        blast_room = clear_room = UNIT;
        blast_state = BLAST_GOES;
        MONAPI_ProcessGenerator();
        CHECK((is_living(FIRST_ID) + is_living(FIRST_ID + 1) == row[i].there) && (GlobalSave->numRegens == row[i].left));
        CHECK(!is_living(3240) && !is_living(FIRST_ID + 4));

        for (k = 0; k < OWN + ADDED; k++)       /* each at his own place */
        {
            CHECK(intros[k].position.x == 1000 * (k + 1));
        }
    }

    blast_state = BLAST_PLAYS;
    blast_room = clear_room = lives = in_picture = 0;
    instances.first = NULL;
    memset(&StreamTracker.StreamList[7], 0, sizeof(StreamUnit));
}

static int waits(int id)
{
    int i, found = 0;

    for (i = 0; i < GlobalSave->numRegens; i++)
    {
        found += (GlobalSave->regenEntries[i].introUniqueID == id) && (GlobalSave->regenEntries[i].streamUnitID == CATHY56);
    }

    return found;
}

static void check_places(void)
{
    int i;

    scenario = "the dead of the scene";
    start_peak(hunt);
    CHECK(GlobalSave->numRegens == 0);

    for (i = 0; i < PLACES; i++)
    {
        const int hunter = ZEPHONIM + i;

        dies(SCENE_ID + i);
        CHECK((comes(4900) == 0) && SAVE_IsUniqueIDDeadDead(SCENE_ID + i) && waits(hunter) && (GlobalSave->numRegens == 1));

        if (i == 2)
        {
            /* the first guest's file is not in memory. The room does not name it */
            CHECK((FindObjectName("skinner") == -1) && (comes(200) == 0));
            CHECK((comes(5000) == 0) && (objects[FindObjectName("skinner")].objectStatus == OBJECTTRACKER_LOADING));
            objects_come();
        }

        CHECK((comes(200) == hunter) && is_living(hunter) && !knows(INSTANCE_Find(hunter)));
        CHECK((comes(10) == 0) && knows(INSTANCE_Find(hunter)));      /* he hunts Raziel at once, wherever he came */
    }

    CHECK((GlobalSave->numRegens == 0) && (FindObjectName("ronin") == -1));

    scenario = "one guest dies, and comes back himself";

    for (i = 0; i < 2; i++)
    {
        dies(GUESTS + i);
        CHECK((comes(5100) == GUESTS + i) && (GlobalSave->numRegens == 0));
    }

    scenario = "a Zephonim dies, and comes back himself";
    dies(ZEPHONIM);
    CHECK(comes(5100) == ZEPHONIM);

    scenario = "both guests die: the next clan";

    for (i = 0; i <= GUEST_CLANS; i++)
    {
        const int old = i % GUEST_CLANS, next = (i + 1) % GUEST_CLANS;

        dies(GUESTS + 2 * old);
        CHECK(comes(1000) == 0);
        dies(GUESTS + 2 * old + 1);
        CHECK((comes(10) == 0) && waits(GUESTS + 2 * next) && waits(GUESTS + 2 * next + 1) && (GlobalSave->numRegens == 2));
        CHECK((comes(4500) == 0) && (FindObjectName((char *)clan[next]) >= 0) && (FindObjectName((char *)clan[old]) == -1) && (FindObjectName("wallcr") >= 0));
        CHECK(comes(1000) == 0);                /* one file for each */
        objects_come();
        comes(10);
        CHECK(is_living(GUESTS + 2 * next) && is_living(GUESTS + 2 * next + 1) && (GlobalSave->numRegens == 0));
    }

    scenario = "the first of the next clan dies before the second one came";
    dies(GUESTS + 2);
    dies(GUESTS + 3);
    CHECK((comes(10) == 0) && waits(GUESTS + 4) && waits(GUESTS + 5));
    comes(5100);
    objects_come();
    in_picture = 1 << place_of(peak[PLACES + 2 + 5].position.x);
    CHECK((comes(10) == GUESTS + 4) && waits(GUESTS + 5));
    dies(GUESTS + 4);
    CHECK((comes(10) == 0) && waits(GUESTS + 6) && waits(GUESTS + 7));
}

/* A place that he sees for long: another place of the hunters, never one of the scene's on the wall */
static void check_hidden_places(void)
{
    enum { HUNTERS = (1 << PEAK_INTROS) - (1 << PLACES), HIDDEN = PLACES + 7 };
    int i;

    scenario = "the camera sees all places of the hunters but one";
    start_peak(hunt);
    in_picture = HUNTERS & ~(1 << HIDDEN);
    dies(SCENE_ID);
    CHECK((comes(5100) == 0) && (comes(4000) == 0) && (comes(2000) == ZEPHONIM) && (place_of(back_at.x) == HIDDEN));
    CHECK((comes(10) == 0) && knows(INSTANCE_Find(ZEPHONIM)));

    scenario = "he still stands there: nobody comes into him";
    dies(SCENE_ID + 1);
    CHECK((comes(5100) == 0) && (comes(60000) == 0));
    INSTANCE_Find(ZEPHONIM)->position.x += 500;
    CHECK((comes(10) == ZEPHONIM + 1) && (place_of(back_at.x) == HIDDEN));

    scenario = "two come in one frame: each at a place of his own";
    start_peak(hunt);
    dies(SCENE_ID);
    dies(SCENE_ID + 1);
    in_picture = HUNTERS & ~(1 << HIDDEN) & ~(1 << (HIDDEN - 3));
    CHECK(comes(40000) != 0);
    CHECK(is_living(ZEPHONIM) && is_living(ZEPHONIM + 1) && (INSTANCE_Find(ZEPHONIM)->position.x != INSTANCE_Find(ZEPHONIM + 1)->position.x));
    CHECK((place_of(INSTANCE_Find(ZEPHONIM)->position.x) == HIDDEN - 3) && (place_of(INSTANCE_Find(ZEPHONIM + 1)->position.x) == HIDDEN));

    scenario = "his own place is hidden, and another one stands there";
    start_peak(hunt);
    dies(SCENE_ID);
    INSTANCE_Find(SCENE_ID + 1)->position = peak[PLACES].position;
    CHECK((comes(5100) == 0) && (comes(4000) == 0) && (comes(2000) == ZEPHONIM) && (place_of(back_at.x) != PLACES));

    start_peak(hunt);
    in_picture = HUNTERS & ~(1 << HIDDEN);
    dies(SCENE_ID);
    CHECK(comes(40000) == ZEPHONIM);

    scenario = "the camera sees all places of the hunters";
    in_picture = HUNTERS;
    dies(SCENE_ID + 1);
    CHECK((comes(5100) == 0) && (comes(60000) == 0));

    for (i = 0; i < PLACES; i++)
    {
        CHECK(peak[i].position.x == 1000 * (i + 1));
    }

    in_picture = 0;
    CHECK(comes(10) == ZEPHONIM + 1);
}

/* He leaves the room, or loads a save. The save has no hunter who lives, and the list of those who wait can be there or not */
static void check_peak_again(void)
{
    static const int alive[FACTS] = { 0, 1, 1 }, no_valve[FACTS] = { 0, 0, 2 };
    static const struct { const char *scenario; const int *story; int dead, waiting, others, place[PLACES]; } row[] =
    {
        { "nobody of the scene is dead", hunt, 0, 0, 0, { 0 } },
        { "two of the scene are dead", hunt, 1 | 4, 0, 0, { ZEPHONIM, 0, GUESTS } },
        { "all four are dead", hunt, 15, 0, 0, { ZEPHONIM, ZEPHONIM + 1, GUESTS, GUESTS + 1 } },
        { "a guest of the third clan waits", hunt, 15, GUESTS + 5, 0, { ZEPHONIM, ZEPHONIM + 1, GUESTS + 4, GUESTS + 5 } },
        { "a Zephonim waits", hunt, 15, ZEPHONIM + 1, 0, { ZEPHONIM, ZEPHONIM + 1, GUESTS, GUESTS + 1 } },
        { "others wait too", hunt, 15, 0, MOST_WAITING - 1, { ZEPHONIM } },
        { "the organ has sounded", quiet, 15, 0, 0, { 0 } }, { "Zephon lives", alive, 15, 0, 0, { 0 } }, { "before the valve", no_valve, 15, 0, 0, { 0 } }
    };
    int i, k, count;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].scenario;
        SAVE_Init_psx(&gameTrackerX);
        set_story(row[i].story, 1);
        now = NOW;
        gameTrackerX.currentMaterialTime = now;

        for (k = 0; k < PLACES; k++)
        {
            SAVE_SetDeadDeadBit(SCENE_ID + k, (row[i].dead >> k) & 1);
        }

        for (k = 0; k < row[i].others; k++)
        {
            GlobalSave->regenEntries[(int)GlobalSave->numRegens++] = (MONAPI_Regenerator){ NOW * 9, 3240, UNIT + 1 };
        }

        if (row[i].waiting != 0)
        {
            GlobalSave->regenEntries[(int)GlobalSave->numRegens++] = (MONAPI_Regenerator){ NOW + 5000, (short)row[i].waiting, CATHY56 };
        }

        load_peak();

        for (k = 0, count = row[i].others; k < PLACES; k++)
        {
            CHECK((row[i].place[k] == 0) || (waits(row[i].place[k]) == 1));
            count += row[i].place[k] != 0;
        }

        CHECK(GlobalSave->numRegens == count);
    }

    scenario = "the bridge and back: a guest and a Zephonim are still there";
    SAVE_Init_psx(&gameTrackerX);
    set_story(hunt, 1);

    for (k = 0; k < PLACES; k++)
    {
        SAVE_SetDeadDeadBit(SCENE_ID + k, 1);
    }

    /* he followed Raziel out of the room, so the game keeps him */
    load_peak();
    GlobalSave->numRegens = 0;
    add_living(ZEPHONIM);
    add_living(GUESTS + 3);
    unit->used = 1;
    STREAM_FinishLoad(unit);
    CHECK(!waits(ZEPHONIM) && waits(ZEPHONIM + 1) && waits(GUESTS + 2) && !waits(GUESTS + 3) && (GlobalSave->numRegens == 2));
}

static void check_organ(void)
{
    static const int id[] = { SCENE_ID, SCENE_ID + 3, FIRST_ID, FIRST_ID + 24, ZEPHONIM, GUESTS + 7, 3236, SCENE_ID - 1, SCENE_ID + PLACES, FIRST_ID - 1, GUESTS + 8 };
    enum { OURS = 6, DYING = 1, DEAD = 3 };
    int i, k;

    for (k = 0; k < 3; k++)
    {
        static const char *const name[] = { "the organ sounds", "a prototype's areas", "the game without -uncut" };

        scenario = name[k];
        uncut = 1;
        start_peak(hunt);
        memset(living, 0, sizeof(living));
        memset(posted, 0, sizeof(posted));
        memset(killed, 0, sizeof(killed));
        instances.first = NULL;
        posts = 0;

        for (i = 0; i < COUNT(id); i++)
        {
            add_living(id[i]);
        }

        killed[DYING] = 0x4000000;
        killed[DEAD] = 0x40000000;
        MONAPI_ProcessGenerator();
        CHECK(posts == 0);

        made = (k != 1);
        uncut = (k != 2);
        event[ORGAN].eventVariables[0] = 1;
        GlobalSave->flags |= 1;             /* also in a scene */

        for (i = 0; i < 3; i++)
        {
            MONAPI_ProcessGenerator();
        }

        for (i = 0; i < COUNT(id); i++)
        {
            CHECK(posted[i] == ((k == 0) && (i < OURS) && (i != DYING) && (i != DEAD)));
        }

        made = uncut = 1;
    }

    scenario = "he burned, and stays dead";
    start_peak(hunt);
    dies(SCENE_ID);
    dies(SCENE_ID + 1);
    comes(10);
    event[ORGAN].eventVariables[0] = 1;
    dies(SCENE_ID + 2);
    CHECK((comes(30000) == 0) && (comes(10) == 0) && (GlobalSave->numRegens == 0));
}

/* --- the souls --- */

static Instance soul[12], blade;
static int drawn[COUNT(soul)], risen[COUNT(soul)], lit;

const Instance *port_uncut_lit_blade(void) { return lit ? &blade : NULL; }

void port_uncut_spirit_draw(Instance *instance)
{
    CHECK((instance >= soul) && (instance < soul + COUNT(soul)));
    drawn[instance - soul]++;
}

void port_uncut_spirit_rise(Instance *instance)
{
    CHECK((instance >= soul) && (instance < soul + COUNT(soul)));
    risen[instance - soul]++;
}

/* Each dead hunter would leave one more soul, until the game has no place for a new object. So the blade gets them, or they rise */
static void check_souls(void)
{
    enum { OURS = 6, NO_DATA = 10, NO_SOUL = 11, STAYS = 0, FLIES, RISES };
    static const int body[COUNT(soul)] = { SCENE_ID, SCENE_ID + 3, FIRST_ID, FIRST_ID + 24, ZEPHONIM, GUESTS + 7, 3236, SCENE_ID - 1, GUESTS + 8, 0, FIRST_ID, FIRST_ID };
    static const struct { const char *scenario; const int *story; int made, uncut, lit, blast, goes; } row[] =
    {
        { "the souls of the hunt", hunt, 1, 1, 1, 0, FLIES }, { "their souls without the lit blade", hunt, 1, 1, 0, 0, RISES },
        { "the souls of a blast", hunt, 1, 1, 1, 1, RISES }, { "the souls of a blast without the blade", hunt, 1, 1, 0, 1, RISES },
        { "their souls after the organ", quiet, 1, 1, 1, 0, FLIES }, { "souls after the organ, without the blade", quiet, 1, 1, 0, 0, RISES },
        { "souls in a prototype's areas", hunt, 0, 1, 1, 0, STAYS }, { "souls without -uncut", hunt, 1, 0, 1, 0, STAYS }
    };
    static MonsterVars vars[COUNT(soul)];
    static Object soul_object;
    int i, k;

    objectAccess[9].object = &soul_object;

    for (k = 0; k < COUNT(row); k++)
    {
        scenario = row[k].scenario;
        start_peak(row[k].story);
        memset(drawn, 0, sizeof(drawn));
        memset(risen, 0, sizeof(risen));
        instances.first = NULL;

        for (i = 0; i < COUNT(soul); i++)
        {
            vars[i] = (MonsterVars){ .soulID = body[i] };
            soul[i] = (Instance){ .introUniqueID = 8192 + i, .object = (i == NO_SOUL) ? &vampire : &soul_object, .extraData = (i == NO_DATA) ? NULL : &vars[i],
                .next = instances.first };
            instances.first = &soul[i];
        }

        made = row[k].made;
        uncut = row[k].uncut;
        lit = row[k].lit;
        rises = row[k].blast;
        blast_frames = 0;
        MONAPI_ProcessGenerator();
        CHECK(blast_frames == uncut);           /* also without the hunt: the web's script waits for the answer */

        for (i = 0; i < COUNT(soul); i++)
        {
            CHECK(drawn[i] == ((row[k].goes == FLIES) && (i < OURS)));
            CHECK(risen[i] == ((row[k].goes == RISES) && (i < OURS)));
        }

        made = uncut = 1;
        rises = 0;
    }
}

int main(void)
{
    raziel.object = calloc(1, sizeof(Object));
    raziel.queryFunc = (void *)raziel_query;
    tree[1].flags = 1;
    theCamera.core.position.x = 30;
    theCamera.core.position.z = 70;
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.instanceList = &instances;
    gameTrackerX.instancePool = &pool;
    gameTrackerX.GlobalObjects = objects;
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    check_load();
    check_story();
    check_zephon();
    check_records();
    check_returns();
    check_blast_returns();
    check_knows();
    check_places();
    check_hidden_places();
    check_peak_again();
    check_organ();
    check_souls();

    puts("PASS last rush");

    return 0;
}
