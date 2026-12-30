/*
 * What a save has of a room that is not as it was (fixups of SAVEINFO.c and
 * INSTANCE.c, canyon_doors.c). A save of retail and one of -uncut do not open in the
 * other game (uncut_saves.c), but these cases stay possible. Each table has its rows in
 * this order:
 *
 *  - One mode: the player saves and loads in the same game.
 *  - Moved: a save that began in retail and went on with -uncut, before each had its
 *    own card. An object is in another room now, or a room is under water.
 *  - Unmarked: a save of -uncut without the time of day, which retail still lists.
 *  - Lost Levels: they were on, and now they are off, or the other way around. The
 *    canyon's doors have other IDs then.
 *  - A restored room is missing: its builder made it for the save, and refuses now.
 */
#include "common.h"
#include "Game/INSTANCE.h"
#include "Game/MEMPACK.h"
#include "Game/SAVEINFO.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "../common/check.h"

#include <string.h>

enum { OLD_ROOM = 21422, ALTAR = 1006, FAR_ROOM = -9234, UPGRADE = 2598, DRY = -32767, FLOODED = 32767 };
enum { FIRE_FORGE = 7008, WATER_FORGE = 21429, NOT_DONE = 0, SCENE = 1, DONE = 2 };
enum { CANYON = -10926, DOOR = 31, SHUT = 0, HALF = 14, OPEN = 36, NOT_SAVED = -1, NO_EVENTS = -1 };

void SAVE_Init_psx(GameTracker *gt);
long INSTANCE_Introduced(Intro *intro, short streamUnitID);

GameTracker gameTrackerX;
static int uncut;
static Level canyon;
static ObjectTracker tracker;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

/* the time of day and the sound do not matter here */
void port_daylight_restore(void) { }
void port_daylight_save(void) { }
void SOUND_SetSfxVolume(int newVolume) { (void)newVolume; }
void SOUND_SetMusicVolume(int newVolume) { (void)newVolume; }
void SOUND_SetVoiceVolume(int newVolume) { (void)newVolume; }
int GAMEPAD_DualShockEnabled(void) { return 0; }
void GAMEPAD_DisableDualShock(void) { }
void GAMELOOP_RequestLevelChange(char *name, short number, GameTracker *gameTracker) { (void)name, (void)number, (void)gameTracker; }

char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    static long memory[0x2000];

    (void)memType;
    CHECK(allocSize <= sizeof(memory));

    return (char *)memory;
}

static Level place;      /* the Spirit Glyph's altar, or the Spirit Forge */

Level *STREAM_GetLevelWithID(long id) { return (id == canyon.streamUnitID) ? &canyon : (id == place.streamUnitID) ? &place : NULL; }
ObjectTracker *STREAM_GetObjectTracker(char *name) { (void)name; return &tracker; }

/* the rest of a new object does not matter here */
void port_qol_introduce(Intro *intro, short streamUnitID) { (void)intro, (void)streamUnitID; }
void LIGHT_GetAmbient(ColorType *color, Instance *instance) { (void)color, (void)instance; }
void OBTABLE_GetInstanceCollideFunc(Instance *instance) { (void)instance; }
void OBTABLE_GetInstanceProcessFunc(Instance *instance) { (void)instance; }
void OBTABLE_GetInstanceQueryFunc(Instance *instance) { (void)instance; }
void OBTABLE_GetInstanceMessageFunc(Instance *instance) { (void)instance; }
void OBTABLE_GetInstanceAdditionalCollideFunc(Instance *instance) { (void)instance; }
void OBTABLE_InstanceInit(Instance *instance) { (void)instance; }
void MORPH_SetupInstanceFlags(Instance *instance) { (void)instance; }
void EVENT_AddInstanceToInstanceList(Instance *instance) { (void)instance; }
void LIST_InsertFunc(NodeType *list, NodeType *node) { (void)list, (void)node; }

/* a save that has the upgrade, which `room` made. It is in `now`: the room itself, or another one */
static void save_object(int room, int now)
{
    SAVE_Init_psx(&gameTrackerX);

    if (room == now)
    {
        SavedIntroWithIntro *saved = SAVE_GetSavedBlock(SAVED_ID_INSTANCE_WITH_INTRO, 0);

        saved->introUniqueID = UPGRADE;
        saved->birthUnitID = (short)room;
    }
    else
    {
        SavedIntro *saved = SAVE_GetSavedBlock(SAVED_ID_INSTANCE, 0);

        saved->introUniqueID = UPGRADE;
        saved->birthUnitID = (short)room;
        saved->streamUnitID = (short)now;
    }
}

static void test_objects(void)
{
    static const struct { const char *name; int room, now, asks, saved; } row[] =
    {
        /* one mode */
        { "an object of this room is in the save", ALTAR, ALTAR, ALTAR, 1 }, { "the same in a room with a high number", FAR_ROOM, FAR_ROOM, FAR_ROOM, 1 },
        { "an object of this room was left in another one", ALTAR, OLD_ROOM, ALTAR, 1 },
        /* moved */
        { "the save has it from the room where it was before", OLD_ROOM, OLD_ROOM, ALTAR, 0 }, { "the old room's object is here by chance", OLD_ROOM, ALTAR, ALTAR, 0 }
    };
    Intro upgrade = { .UniqueID = UPGRADE }, other = { .UniqueID = UPGRADE + 1 };
    int i;

    for (i = 0; i < (int)(sizeof(row) / sizeof(row[0])); i++)
    {
        scenario = row[i].name;
        save_object(row[i].room, row[i].now);
        CHECK(SAVE_HasSavedIntro(&upgrade, row[i].asks) == row[i].saved);
        CHECK(SAVE_HasSavedIntro(&other, row[i].asks) == 0);
    }

    scenario = "moved: an upgrade that he took in the old room is not here";
    SAVE_Init_psx(&gameTrackerX);
    CHECK(SAVE_IsIntroDeadDead(&upgrade) == 0);
    SAVE_SetDeadDeadBit(UPGRADE, 1);
    CHECK(SAVE_IsIntroDeadDead(&upgrade) != 0);
}

/* The room loads again: is the object made (0), or is it there or gone (1)? */
static void test_broken(void)
{
    static const struct { const char *name; char object[16]; int uncut, broken, moved, there; } row[] =
    {
        /* one mode */
        { "a broken boulder returns", "boldasc", 1, 1, 0, 0 },
        { "a boulder that he moved is in the save", "boldasc", 1, 0, 1, 1 }, { "a new boulder", "boldasc", 1, 0, 0, 0 },
        { "a broken boulder that returned, and that he moved", "boldasc", 1, 1, 1, 1 }, { "another object that is gone", "urnx", 1, 1, 0, 1 },
        /* unmarked, and in retail's own saves */
        { "a broken boulder without -uncut", "boldasc", 0, 1, 0, 1 }
    };
    InstanceList none = { 0 };
    int i;

    gameTrackerX.instanceList = &none;

    for (i = 0; i < COUNT(row); i++)
    {
        Intro intro = { .UniqueID = UPGRADE };

        scenario = row[i].name;
        strcpy(intro.name, row[i].object);
        uncut = row[i].uncut;
        SAVE_Init_psx(&gameTrackerX);

        if (row[i].moved)
        {
            save_object(ALTAR, ALTAR);
        }

        SAVE_SetDeadDeadBit(UPGRADE, row[i].broken);
        CHECK(INSTANCE_Introduced(&intro, ALTAR) == row[i].there);
        CHECK(((intro.flags & 0x8) != 0) == row[i].there);
        CHECK((SAVE_IsIntroDeadDead(&intro) != 0) == row[i].broken);    /* the save keeps the mark */
    }
}

/* The enemies that the Spirit Glyph's altar and the Spirit Forge need. A save from before the
 * sacrifice can have them dead for good */
static void test_victims(void)
{
    enum { SANCTUARY = -10920, FORGE = 3408 };
    static const struct { const char *name; char object[16]; int unit, uncut, done, there, plain; } row[] =
    {
        /* one mode */
        { "a dead Skinner before the glyph", "skinner", SANCTUARY, 1, 0, 0 }, { "a dead Skinner after the glyph", "skinner", SANCTUARY, 1, 1, 1 },
        { "a dead hunter before the forge", "hunter", FORGE, 1, 0, 0 }, { "a dead hunter after the forge", "hunter", FORGE, 1, 1, 1 },
        { "another enemy of the forge's room", "sluagh", FORGE, 1, 0, 1 }, { "a dead hunter of another room", "hunter", ALTAR, 1, 0, 1 },
        { "a dead hunter of the disc's room, which has no forge", "hunter", FORGE, 1, 0, 1, 1 },
        /* unmarked, and in retail's own saves */
        { "a dead hunter without -uncut", "hunter", FORGE, 0, 0, 1 }
    };
    static Event other = { .eventNumber = 2 }, event;
    static struct { long count; Event *event[2]; } list = { 2, { &other, &event } };
    static Intro markers[] = { { .name = "marker", .intronum = 2 }, { .name = "marker", .intronum = 1 } };
    InstanceList none = { 0 };
    int i;

    gameTrackerX.instanceList = &none;

    for (i = 0; i < COUNT(row); i++)
    {
        Intro intro = { .UniqueID = UPGRADE };
        Terrain terrain = { .introList = markers, .numIntros = row[i].plain ? 1 : 2 };

        scenario = row[i].name;
        strcpy(intro.name, row[i].object);
        uncut = row[i].uncut;
        place = (Level){ .streamUnitID = row[i].unit, .terrain = &terrain, .PuzzleInstances = (EventPointers *)&list };
        event = (Event){ .eventNumber = 1, .eventVariables = { row[i].done, 1, 1 } };
        SAVE_Init_psx(&gameTrackerX);
        SAVE_SetDeadDeadBit(UPGRADE, 1);
        CHECK(INSTANCE_Introduced(&intro, (short)row[i].unit) == row[i].there);
    }

    place = (Level){ 0 };
}

static void test_water(void)
{
    static const struct { const char *name; int flags, now, saved, after; } row[] =
    {
        /* one mode */
        { "a room that is still under water", 1, FLOODED, FLOODED, FLOODED },
        { "a room whose water went away", 0, 500, DRY, DRY }, { "a room whose water is lower", 0, 500, 200, 210 },
        /* moved */
        { "a dry room is under water now", 1, FLOODED, DRY, FLOODED },
        /* unmarked */
        { "a room under water is dry without -uncut", 0, DRY, FLOODED, DRY }
    };
    BSPTree tree = { .globalOffset = { 0, 0, 10 } };
    Terrain terrain = { .BSPTreeArray = &tree, .numBSPTrees = 1 };
    int i;

    for (i = 0; i < (int)(sizeof(row) / sizeof(row[0])); i++)
    {
        Level level = { .terrain = &terrain, .unitFlags = row[i].flags, .waterZLevel = row[i].now };
        StreamUnit unit = { .StreamUnitID = ALTAR, .level = &level };
        SavedLevel *saved;

        scenario = row[i].name;
        SAVE_Init_psx(&gameTrackerX);
        saved = SAVE_GetSavedBlock(SAVED_ID_LEVEL, 0);
        saved->areaID = ALTAR;
        saved->waterZ = (short)row[i].saved;
        saved->numberBSPTreesSaved = 0;
        SAVE_UpdateLevelWithSave(&unit);
        CHECK(level.waterZLevel == row[i].after);
    }
}

/* The record of a terrain group has the group's place in the room's list. A room that had more groups when the
 * game was saved is one that -uncut makes and that is missing now */
static void test_groups(void)
{
    enum { FIRST, DOOR_GROUP, TRIGGERS, GROUPS, BEHIND = GROUPS };
    static const struct { const char *name; int group, moves; } row[] =
    {
        /* one mode */
        { "a group that moved", DOOR_GROUP, 1 },
        /* a restored room is missing */
        { "the triggers' group is at the place of a restored one", TRIGGERS, 0 }, { "the restored group is past the list", BEHIND, 0 },
        { "the room itself is no group that moves", FIRST, 0 }
    };
    int i, k;

    for (i = 0; i < COUNT(row); i++)
    {
        BSPTree tree[GROUPS + 1] = { [DOOR_GROUP] = { .ID = 1, .flags = 0x100 }, [TRIGGERS] = { .ID = -1, .flags = 0x102 }, [BEHIND] = { .ID = 1 } }, old[GROUPS + 1];
        Terrain terrain = { .BSPTreeArray = tree, .numBSPTrees = GROUPS };
        Level level = { .terrain = &terrain };
        StreamUnit unit = { .StreamUnitID = ALTAR, .level = &level };
        ActualSavedLevel *saved;

        scenario = row[i].name;
        memcpy(old, tree, sizeof(old));
        SAVE_Init_psx(&gameTrackerX);
        saved = SAVE_GetSavedBlock(SAVED_ID_LEVEL, 2 * sizeof(SavedBspTree));
        saved->areaID = ALTAR;
        saved->numberBSPTreesSaved = 2;
        saved->bspTreeArray[0] = (SavedBspTree){ { 10, 20, 30 }, 3, (unsigned char)row[i].group };
        saved->bspTreeArray[1] = (SavedBspTree){ { 0, 0, 7 }, 0, DOOR_GROUP };
        SAVE_UpdateLevelWithSave(&unit);

        for (k = 0; k <= GROUPS; k++)
        {
            CHECK((k == DOOR_GROUP) || (memcmp(&tree[k], &old[k], sizeof(old[k])) == 0));
        }

        /* the record after it still counts */
        CHECK((tree[DOOR_GROUP].localOffset.z == 7) && (tree[DOOR_GROUP].globalOffset.z == (row[i].moves ? 37 : 7)) && (tree[DOOR_GROUP].flags == 0x100));
    }
}

/* The game makes the object when the room loads. Its path goes from x 0 to x 360. */
static Instance *introduce(const char *name)
{
    static SplineKey keys[2] = { { .count = OPEN }, { .point = { .x = OPEN * 10 } } };
    static Spline path = { .key = keys, .numkeys = 2 };
    static MultiSpline multi;
    static Intro intro;
    static Model *models[1];
    static Object object = { .name = intro.name, .modelList = models };
    static Instance instance;
    static InstancePool pool;
    static InstanceList list;

    memset(&multi, 0, sizeof(multi));
    memset(&intro, 0, sizeof(intro));
    memset(&instance, 0, sizeof(instance));
    memset(&list, 0, sizeof(list));

    multi.positional = &path;
    strcpy(intro.name, name);
    intro.UniqueID = DOOR;
    intro.multiSpline = &multi;
    tracker.object = &object;
    tracker.objectStatus = OBJECTTRACKER_USED;
    pool.numFreeInstances = 1;
    pool.first_free = &instance;
    list.pool = &pool;
    gameTrackerX.instanceList = &list;

    CHECK(INSTANCE_IntroduceInstance(&intro, (short)canyon.streamUnitID) == &instance);

    return &instance;
}

/* a room whose event 1 has `opened` in variable 1. Another event is first in its list */
static void load_room(int room, int opened)
{
    static struct { EventPointers list; Event *second; } events;
    static Event other = { .eventNumber = 2 }, doors = { .eventNumber = 1 };

    SAVE_Init_psx(&gameTrackerX);
    canyon.streamUnitID = room;
    canyon.PuzzleInstances = (opened == NO_EVENTS) ? NULL : &events.list;

    /* the dial's place is in variable 0, the other event has the opposite */
    doors.eventVariables[0] = other.eventVariables[1] = !opened;
    doors.eventVariables[1] = (short)opened;
    events.list.numPuzzles = 2;
    events.list.eventInstances[0] = &other;
    events.second = &doors;
}

static void test_doors(void)
{
    static const struct { const char *name, *object; int room, opened, saved, frame; } row[] =
    {
        /* one mode */
        { "the doors are shut before the event", "mrdoora", CANYON, 0, NOT_SAVED, SHUT },
        { "a door stays where the save has it before the event", "mrdoora", CANYON, 0, HALF, HALF },
        { "the door that -uncut adds has its own event", "mrdoorc", CANYON, 1, HALF, HALF },
        { "a door with this name in another room", "mrdoora", ALTAR, 1, NOT_SAVED, SHUT },
        { "a canyon without events", "mrdoora", CANYON, NO_EVENTS, NOT_SAVED, SHUT },
        /* Lost Levels */
        { "the first door is open, as its event is done", "mrdoora", CANYON, 1, NOT_SAVED, OPEN },
        { "the second door is open, as its event is done", "mrdoorb", CANYON, 1, NOT_SAVED, OPEN },
        { "the event is done, but he was here with the other IDs and the save has the door as shut", "mrdoorb", CANYON, 1, SHUT, OPEN }
    };
    Instance *door;
    SavedIntroSpline *saved;
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        load_room(row[i].room, row[i].opened);

        if (row[i].saved != NOT_SAVED)
        {
            saved = SAVE_GetSavedBlock(SAVED_ID_INSTANCE_SPLINE, 0);
            saved->introUniqueID = DOOR;
            saved->splineKeyFrame = (short)row[i].saved;
        }

        door = introduce(row[i].object);
        CHECK(INSTANCE_GetSplineFrameNumber(door, door->intro->multiSpline) == row[i].frame);
        CHECK((door->position.x == OPEN * 10) == (row[i].frame == OPEN));
    }

    scenario = "the game saves the open door under its present ID";
    load_room(CANYON, 1);
    door = introduce("mrdoora");
    SAVE_Instance(door, &canyon);
    saved = SAVE_GetIntroSpline(door);
    CHECK((saved != NULL) && (saved->splineKeyFrame == OPEN));
}

static void save_forge(int room, int event, int value)
{
    SavedEventSmallVars *saved;

    if (value != NOT_SAVED)
    {
        saved = SAVE_GetSavedBlock(SAVED_ID_EVENT_SMALL_VARS, 0);
        saved->areaID = (short)room;
        saved->eventNumber = (char)event;
        saved->eventVariables[0] = (char)value;
    }
}

static int forge(int room, int event)
{
    SavedEventSmallVars *saved = (SavedEventSmallVars *)SAVE_GetSavedEvent(room, event);

    return (saved != NULL) ? saved->eventVariables[0] : NOT_SAVED;
}

/* In retail aluka47 is the Fire Forge, and its scene leaves 2. With -uncut that is huba12,
 * and aluka47 is the Water Forge. Its scene leaves 1, and starts only at 0. */
static void test_forges(void)
{
    static const struct { const char *name; int uncut, aluka47, huba12, water, fire; } row[] =
    {
        /* one mode */
        { "the Water Forge is done", 1, SCENE, NOT_SAVED, SCENE, NOT_SAVED }, { "both forges are done", 1, SCENE, DONE, SCENE, DONE },
        { "no forge is done", 1, NOT_SAVED, NOT_SAVED, NOT_SAVED, NOT_SAVED }, { "only the Fire Forge", 1, NOT_SAVED, DONE, NOT_SAVED, DONE },
        { "retail's Fire Forge", 0, DONE, NOT_SAVED, DONE, NOT_SAVED },
        /* moved */
        { "retail's Fire Forge was done", 1, DONE, NOT_SAVED, NOT_SAVED, DONE },
        { "it was done, and again with -uncut", 1, DONE, DONE, NOT_SAVED, DONE },
        { "it was done, and he was in the new one", 1, DONE, NOT_DONE, NOT_SAVED, DONE }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        uncut = row[i].uncut;
        SAVE_Init_psx(&gameTrackerX);
        save_forge(FIRE_FORGE, 1, row[i].huba12);
        save_forge(WATER_FORGE, 2, DONE);
        save_forge(WATER_FORGE, 1, row[i].aluka47);
        save_forge(ALTAR, 1, DONE);
        SAVE_UpdateGlobalSaveTracker();
        GlobalSave->sizeUsedInBlock = (unsigned short)((char *)SAVE_GetSavedBlock(SAVED_ID_LEVEL, 0) - (char *)GlobalSave);
        SAVE_RestoreGame();

        CHECK(forge(WATER_FORGE, 1) == row[i].water);
        CHECK(forge(FIRE_FORGE, 1) == row[i].fire);
        CHECK((forge(WATER_FORGE, 2) == DONE) && (forge(ALTAR, 1) == DONE));

        SAVE_DeleteSavedEvent(FIRE_FORGE, 1);
        CHECK(forge(FIRE_FORGE, 1) == NOT_SAVED);        /* there was one record */
    }
}

int main(void)
{
    test_forges();
    test_objects();
    test_broken();
    test_victims();
    test_water();
    test_groups();
    test_doors();

    return 0;
}
