/* uncut_last_rush.c: the hunt through the Cathedral, from the valve of the Pinnacle to its organ. The game's own code
 * loads the rooms (STREAM.c), keeps the save (SAVEINFO.c) and brings the dead back (MONAPI.c). */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/PHYSICS.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "uncut_routes.h"
#include "../../common/check.h"

#include "../../../src/hasm/hasm_bsp.h"

#include <string.h>

enum { UNIT = 12, CATHY55 = -4744, CATHY56 = -4743 };
enum { INTRODUCED = 8, STOPPED = 0x400, DANGER = 8, FORGE = 0x100, GLYPH = 0x200, BATTLE = 0x400 };
enum { FIRST_ID = 7730, OWN = 2, ADDED = 4 };       /* cathy38 has the first four of the list */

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
void port_daylight_load(StreamUnit *unused) { (void)unused; }
void port_daylight_restore(void) { }
int *port_daylight_option(void) { static int cycle; return &cycle; }     /* the hunt does not ask for the hour */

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
        room[i].PuzzleInstances = (EventPointers *)&events[i];
        room[i].streamUnitID = there->StreamUnitID = place[i].room;
        there->level = &room[i];
        there->used = 2;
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
    level.streamUnitID = unit->StreamUnitID = UNIT;
    unit->level = &level;
    strcpy(unit->baseAreaName, world);
    STREAM_FinishLoad(unit);
    CHECK(unit->used == 2);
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
    int i, id;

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
        load("cathy55", 0);

        for (id = 1669; id <= 1673; id++)
        {
            CHECK(!SAVE_IsUniqueIDDeadDead(id) == !on);
        }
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
            saved->birthUnitID = UNIT;
            saved->streamUnitID = UNIT + 1;         /* so the load itself does not use it */
        }

        load("cathy38", 0);
        CHECK(!SAVE_IsUniqueIDDeadDead(1669));
        load("cathy55", 0);

        for (id = 1668; id <= 1674; id++)
        {
            Intro part = { .UniqueID = id };
            const int gone = on && (id >= 1669) && (id <= 1673);

            CHECK(!SAVE_IsUniqueIDDeadDead(id) == !gone);
            CHECK(!SAVE_HasSavedIntro(&part, UNIT) == gone);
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

enum { NOW = 100000 };

static int in_picture, behind_wall, wall_not_drawn, wall_without_picture;      /* a bit for each place: 1 << intro */
static Intro *back;
static Position back_at;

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

    CHECK((instance == &raziel) && (hit->collideType == 1));
    CHECK((hit->oldPoint->vx == theCamera.core.position.x) && (hit->oldPoint->vz == theCamera.core.position.z));
    hit->type = ((behind_wall | wall_not_drawn | wall_without_picture) & bit) ? 3 : 0;
    hit->segment = (wall_not_drawn & bit) != 0;
    hit->prim = &face[(wall_without_picture & bit) != 0];
    hit->inst = (Instance *)&level;
}

Instance *__wrap_INSTANCE_IntroduceInstance(Intro *intro, short streamUnitID)
{
    MONAPI_Regenerator *regen = GlobalSave->regenEntries;

    CHECK((streamUnitID == UNIT) && (back == NULL));
    back = intro;
    back_at = intro->position;

    /* MON_DefaultInit does this (MONAPI_CheckGenerator) */
    while (regen->introUniqueID != intro->UniqueID)
    {
        regen++;
    }

    MONAPI_DeleteRegen(regen);

    return &raziel;
}

static void check_returns(void)
{
    enum { HIM = OWN, OTHER, THIRD, FOURTH, ALL = 0xF << HIM, HERE = 1 << HIM, NOBODY = -1 };
    static const struct { const char *scenario; long id; int waited, seen, wall, notDrawn, noPicture, realm, morph, free, organ, spectral, place, listed; } row[] =
    {
        { "19.9 seconds, hidden", FIRST_ID, -100, 0, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "20 seconds, hidden", FIRST_ID, 10, 0, 0, 0, 0, 0, 1000, 20, 0, 0, HIM, 0 },
        { "20 seconds, others seen", FIRST_ID, 10, ALL & ~HERE, 0, 0, 0, 0, 1000, 20, 0, 0, HIM, 0 },
        { "20 seconds, seen", FIRST_ID, 10, HERE, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "behind a wall", FIRST_ID, 10, HERE, HERE, 0, 0, 0, 1000, 20, 0, 0, HIM, 0 },
        { "behind a group that is not drawn", FIRST_ID, 10, HERE, 0, HERE, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "behind a face with no picture", FIRST_ID, 10, HERE, 0, 0, HERE, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "seen for 14 seconds", FIRST_ID, 14000, HERE, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "seen for 16 seconds", FIRST_ID, 16000, HERE, 0, 0, 0, 0, 1000, 20, 0, 0, OTHER, 0 },
        { "seen for 16 seconds, and the next place too", FIRST_ID, 16000, HERE | 1 << OTHER, 0, 0, 0, 0, 1000, 20, 0, 0, THIRD, 0 },
        { "seen for 16 seconds, the next place behind a wall", FIRST_ID, 16000, ALL, 1 << FOURTH, 0, 0, 0, 1000, 20, 0, 0, FOURTH, 0 },
        { "all places seen", FIRST_ID, 60000, ALL, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
        { "hidden after a long time", FIRST_ID, 60000, ALL & ~HERE, 0, 0, 0, 0, 1000, 20, 0, 0, HIM, 0 },
        { "Raziel is a spirit", FIRST_ID, 10, 0, 0, 0, 0, 1, 1000, 20, 0, 0, NOBODY, 1 },
        { "the spectral clock is far ahead", FIRST_ID, -100, 0, 0, 0, 0, 1, 1000, 20, 0, NOW, NOBODY, 1 },
        { "the world shifts", FIRST_ID, 10, 0, 0, 0, 0, 0, 500, 20, 0, 0, NOBODY, 1 },
        { "few places for objects", FIRST_ID, 10, 0, 0, 0, 0, 0, 1000, 4, 0, 0, NOBODY, 1 },
        { "the organ has sounded", FIRST_ID, 10, 0, 0, 0, 0, 0, 1000, 20, 1, 0, NOBODY, 0 },
        { "the organ, and he is seen", FIRST_ID, -100, HERE, 0, 0, 0, 0, 1000, 20, 1, 0, NOBODY, 0 },
        { "a vampire of the disc, seen", 3236, 10, 0xFF, 0, 0, 0, 0, 1000, 20, 0, 0, 0, 0 },
        { "a vampire of the disc, 19.9 seconds", 3236, -100, 0, 0, 0, 0, 0, 1000, 20, 0, 0, NOBODY, 1 },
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

int main(void)
{
    raziel.object = calloc(1, sizeof(Object));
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

    puts("PASS last rush");

    return 0;
}
