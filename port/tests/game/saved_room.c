/*
 * What a save has of a room that -uncut changes (fixups of SAVEINFO.c). An object
 * that is in another room now must be made there, one time. A room that is under
 * water now stays so. A boulder that he broke returns, and nothing else does.
 */
#include "common.h"
#include "Game/INSTANCE.h"
#include "Game/MEMPACK.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "../common/check.h"

#include <string.h>

enum { OLD_ROOM = 21422, ALTAR = 1006, FAR_ROOM = -9234, UPGRADE = 2598, DRY = -32767, FLOODED = 32767 };

void SAVE_Init_psx(GameTracker *gt);
long INSTANCE_Introduced(Intro *intro, short streamUnitID);

GameTracker gameTrackerX;
static GameTracker tracker;
static int uncut;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

/* the time of day does not matter here */
void port_daylight_restore(void)
{
}

char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    static long memory[0x2000];

    (void)memType;
    CHECK(allocSize <= sizeof(memory));

    return (char *)memory;
}

/* a save that has the upgrade, which `room` made. It is in `now`: the room itself, or another one */
static void save_object(int room, int now)
{
    SAVE_Init_psx(&tracker);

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
        { "an object of this room is in the save", ALTAR, ALTAR, ALTAR, 1 }, { "the same in a room with a high number", FAR_ROOM, FAR_ROOM, FAR_ROOM, 1 },
        { "an object of this room was left in another one", ALTAR, OLD_ROOM, ALTAR, 1 },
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

    scenario = "an upgrade that he took in the old room is not here";
    SAVE_Init_psx(&tracker);
    CHECK(SAVE_IsIntroDeadDead(&upgrade) == 0);
    SAVE_SetDeadDeadBit(UPGRADE, 1);
    CHECK(SAVE_IsIntroDeadDead(&upgrade) != 0);
}

/* The room loads again: is the object made (0), or is it there or gone (1)? */
static void test_broken(void)
{
    static const struct { const char *name; char object[16]; int uncut, broken, moved, there; } row[] =
    {
        { "a broken boulder returns", "boldasc", 1, 1, 0, 0 }, { "a broken boulder without -uncut", "boldasc", 0, 1, 0, 1 },
        { "a boulder that he moved is in the save", "boldasc", 1, 0, 1, 1 }, { "a new boulder", "boldasc", 1, 0, 0, 0 },
        { "a broken boulder that returned, and that he moved", "boldasc", 1, 1, 1, 1 }, { "another object that is gone", "urnx", 1, 1, 0, 1 }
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
        SAVE_Init_psx(&tracker);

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

static void test_water(void)
{
    static const struct { const char *name; int flags, now, saved, after; } row[] =
    {
        { "a dry room is under water now", 1, FLOODED, DRY, FLOODED }, { "a room that is still under water", 1, FLOODED, FLOODED, FLOODED },
        { "a room under water is dry without -uncut", 0, DRY, FLOODED, DRY },
        { "a room whose water went away", 0, 500, DRY, DRY }, { "a room whose water is lower", 0, 500, 200, 210 }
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
        SAVE_Init_psx(&tracker);
        saved = SAVE_GetSavedBlock(SAVED_ID_LEVEL, 0);
        saved->areaID = ALTAR;
        saved->waterZ = (short)row[i].saved;
        saved->numberBSPTreesSaved = 0;
        SAVE_UpdateLevelWithSave(&unit);
        CHECK(level.waterZLevel == row[i].after);
    }
}

int main(void)
{
    test_objects();
    test_broken();
    test_water();

    return 0;
}
