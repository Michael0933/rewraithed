/* uncut_citadel_night.c: the rooms of the Human Citadel load what a worshipper needs. The rooms
 * are small ones of the test's own. Who is there at night has its test in uncut/game/citadel_night.c. */
#include "../common/small_room.h"
#include "uncut_routes.h"

enum { ROOMS = 10, OLD_NAMES = 2 };

static const struct { const char *name, *path; } room[ROOMS] =
{
    { "city2", "\\kain2\\area\\city\\bin\\city2.drm" }, { "city8", "\\kain2\\area\\city\\bin\\city8.drm" }, { "city14", "\\kain2\\area\\city\\bin\\city14.drm" },
    { "city15", "\\kain2\\area\\city\\bin\\city15.drm" }, { "city21", "\\kain2\\area\\city\\bin\\city21.drm" },
    { "cityout3", "\\kain2\\area\\cityout\\bin\\cityout3.drm" }, { "cityout4", "\\kain2\\area\\cityout\\bin\\cityout4.drm" },
    { "cityout5", "\\kain2\\area\\cityout\\bin\\cityout5.drm" }, { "tower1", "\\kain2\\area\\tower\\bin\\tower1.drm" }, { "tower9", "\\kain2\\area\\tower\\bin\\tower9.drm" }
};

static Drm before[ROOMS], after[ROOMS];
static int served, spoiled = -1;

static int place_of(const char *path)
{
    int i;

    for (i = 0; (i < ROOMS) && (strcmp(path, room[i].path) != 0); i++)
    {
    }

    CHECK(i < ROOMS);

    return i;
}

static unsigned char *give(void *ctx, const char *build, const char *path, long *size)
{
    static const Piece4 piece[] = { { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 0, 100 }, { 0, 0, 100 } }, 0, NULL } };
    static const SmallObject object[] = { { "vlgra", 1, 101, { 1, 2, 3 }, 0 }, { "hunter", 1, 102, { 4, 5, 6 }, 1 } };
    int i = place_of(path);
    const SmallRoom plan = { room[i].name, 0, piece, COUNT(piece), object, COUNT(object), 0, 0 };
    long names;

    CHECK((ctx == NULL) && (build == NULL));
    drm_free(&before[i]);
    small_room(&before[i], &plan);
    names = append(&before[i], OLD_NAMES * 16 + 4);
    strcpy((char *)before[i].body + names, "vlgr");
    strcpy((char *)before[i].body + names + 16, (i == 1) ? "Knife" : "human");      /* as in the disc's city8 */
    before[i].body[names + OLD_NAMES * 16] = 255;
    p32(&before[i], offsetof(Level, objectNameList), names);

    if (i == spoiled)
    {
        cut_pointer(&before[i], offsetof(Level, objectNameList));
    }

    return drm_save(&before[i], size);
}

static void take(void *ctx, const char *path, const unsigned char *data, long size)
{
    int i = place_of(path);

    CHECK((ctx == NULL) && (i == served++));
    CHECK(drm_load(&after[i], data, size));
}

int main(void)
{
    static const char *const names[ROOMS][8] = { [0] = { "vlgr", "human", "knife", "stick", "wrshp" }, [1] = { "vlgr", "Knife", "human", "stick", "wrshp" } };
    char report[128];
    int i, k;

    scenario = "the rooms of the Citadel";
    CHECK(uncut_way(WAY_CITADEL, give, take, NULL, report, sizeof(report)) && (served == ROOMS) && uncut_way_made(WAY_CITADEL));
    CHECK(strcmp(report, "worshippers in the Human Citadel at night") == 0);

    for (i = 0; i < ROOMS; i++)
    {
        const char *const *want = names[i == 1];
        long at = ptr(&after[i], offsetof(Level, objectNameList));

        scenario = room[i].name;

        for (k = 0; want[k] != NULL; k++, at += 16)
        {
            CHECK(strcmp((char *)after[i].body + at, want[k]) == 0);
        }

        CHECK(after[i].body[at] == 255);

        /* all else is as it was, and the people are those of the day */
        p32(&after[i], offsetof(Level, objectNameList), g32(&before[i], offsetof(Level, objectNameList)));
        CHECK((after[i].size > before[i].size) && (memcmp(after[i].body, before[i].body, (size_t)before[i].size) == 0));
        CHECK(after[i].count == before[i].count);
    }

    scenario = "a room without a list";
    served = 0;
    spoiled = ROOMS - 1;
    CHECK(!uncut_way(WAY_CITADEL, give, take, NULL, report, sizeof(report)) && (served == 0) && !uncut_way_made(WAY_CITADEL));
    CHECK(strcmp(report, "tower9 is not as expected") == 0);

    puts("PASS citadel night rooms");

    return 0;
}

int port_has_flag(const char *name) { (void)name; CHECK(!"called"); return 0; }
