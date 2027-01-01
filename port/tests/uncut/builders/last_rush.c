/* uncut_last_rush.c: the vampires in the files of the seven rooms with webs, and of the Pinnacle. The rooms are small
 * ones of the test's own. When the hunt is on has its test in uncut/game/last_rush.c. */
#include "../common/small_room.h"
#include "uncut_routes.h"

#include <math.h>

enum { WEB_ROOMS = 7, PINNACLE = WEB_ROOMS, ROOMS, FIRST_ID = 7730, VAMPIRES = 25, OWN_NAMES = 2 };
enum { SCENES_FOUR = 4, SCENE_ID = 6648, HUNTERS = 10, FLOOR = -2872, NOT_YET = 8 };

static const struct { const char *name; int vampires; const char *clans[2]; int each[2]; } room[ROOMS] =
{
    { "cathy38", 4, { "wallcr", "skinner" }, { 2, 2 } }, { "cathy40", 4, { "wallcr", "aluka" }, { 2, 2 } }, { "cathy19", 2, { "morlock" }, { 2 } },
    { "cathy67", 4, { "wallcr", "aluka" }, { 2, 2 } }, { "cathy68", 4, { "wallcr", "ronin" }, { 2, 2 } }, { "cathy69", 4, { "wallcr", "aluka" }, { 2, 2 } },
    { "cathy8", 3, { "wallcr", "morlock" }, { 1, 2 } }, { "cathy56", 0 }
};

static Drm before[ROOMS], after[ROOMS];
static int served, spoiled = -1, gone, silent, scenes_gone, no_list, no_command;

/* cathy38's scenes of the open hatches, one for both of its own two and one for each */
enum { BOTH = -2, FIRST = -3, SECOND = -4, SCENES = 3 };
enum { START = ATTR_START, PITCH = ATTR_SET_PITCH };

#define DIES(o)         OBJ(o), ATTR(ATTR_DESTROY), NUM(259), SET
#define CRIES(o)        OBJ(o), ATTR(ATTR_SOUND), 0, ATTR(START), END
#define CRIES_LOW(o)    OBJ(o), ATTR(ATTR_SOUND), 0, ATTR(PITCH), -100, 1, END
#define ENDS            PLAYER, ATTR(ATTR_STARTCONTROL), END, DONE

/* object 0 is wallcr 1, and object 1 is wallcr 2 */
static const short both[] = { DO, DIES(0), CRIES(0), TIMER(60), DIES(1), CRIES(1), TIMER(1), CRIES_LOW(1), TIMER(59), ENDS };
static const short first[] = { DO, DIES(0), CRIES(0), TIMER(60), ENDS }, second[] = { DO, DIES(1), CRIES(1), TIMER(60), ENDS };

static void add_hatch_scenes(Drm *d)
{
    static const struct { int number; const short *w; int words; } scene[SCENES] = { { BOTH, both, COUNT(both) }, { FIRST, first, COUNT(first) }, { SECOND, second, COUNT(second) } };
    int i;

    for (i = 0; i < SCENES; i++)
    {
        const long ev = add_event(d, scene[i].number);

        CHECK((object_by_id(d, ev, 3240) == 0) && (object_by_id(d, ev, 3236) == 1));
        add_action(d, ev, NULL, 0, scene[i].w, (silent && (i == SCENES - 1)) ? 7 : scene[i].words, NULL);
    }
}

static int place_of(const char *path)
{
    char want[64];
    int i;

    for (i = 0; i < ROOMS; i++)
    {
        snprintf(want, sizeof(want), "\\kain2\\area\\cathy\\bin\\%s.drm", room[i].name);

        if (strcmp(path, want) == 0)
        {
            return i;
        }
    }

    CHECK(!"a file of the way");
    return 0;
}

static unsigned char *give(void *ctx, const char *build, const char *path, long *size)
{
    static const Piece4 piece[] = { { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 0, 100 }, { 0, 0, 100 } }, 0, NULL } };
    int i = place_of(path);
    /* cathy38's two. The other rooms have them too, which does not matter */
    const SmallObject object[] = { { "wallcr", 1, 3240, { 1, 2, 3 }, 0 }, { "wallcr", 2, (gone && (i == 0)) ? 99 : 3236, { 4, 5, 6 }, 0 }, { "valve", 1, 50, { 7, 8, 9 }, 1 } };
    const SmallObject four[] =
    {
        { "wallcr", 1, SCENE_ID, { 1, 2, 9000 }, 0 }, { "wallcr", 2, SCENE_ID + 1, { 4, 5, 9000 }, 0 }, { "valve", 1, 50, { 7, 8, 9 }, 1 },
        { "wallcr", 3, SCENE_ID + 2, { 1, 2, 9000 }, 0 }, { "wallcr", 4, scenes_gone ? 99 : SCENE_ID + 3, { 4, 5, 9000 }, 0 }
    };
    const SmallRoom plan = { room[i].name, 0, piece, COUNT(piece), (i == PINNACLE) ? four : object, (i == PINNACLE) ? COUNT(four) : COUNT(object), 0, 0 };
    long names;
    int k;

    CHECK((ctx == NULL) && (build == NULL));
    drm_free(&before[i]);
    small_room(&before[i], &plan);
    names = append(&before[i], OWN_NAMES * 16 + 4);
    strcpy((char *)before[i].body + names, "valve");
    strcpy((char *)before[i].body + names + 16, (i == 0) ? "wallcr" : "web");
    before[i].body[names + OWN_NAMES * 16] = 255;
    p32(&before[i], offsetof(Level, objectNameList), names);

    if (i == 0)
    {
        add_hatch_scenes(&before[i]);
    }

    /* What the scene's four do is in their own lists, each with another age. The last command has no time: he does not come back */
    for (k = 0; (i == PINNACLE) && (k < SCENES_FOUR); k++)
    {
        const short own[] = { 6, 1, 30 + k, 0, 77, 1, 5, 0, (no_command && (k == 1)) ? 78 : 9, 0, 0, 0 };
        const long it = intro_of(&before[i], SCENE_ID + k);

        if ((it != 0) && !(no_list && (k == 1)))
        {
            put_data(&before[i], it, own, COUNT(own));
        }
    }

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

/* the number of the command `n` in the data at `at`, or -1 */
static long command(Drm *d, long at, int n)
{
    while (g16(d, at) != 0)
    {
        if (g16(d, at) == n)
        {
            CHECK(g16(d, at + 2) == 1);
            return g32(d, at + 4);
        }

        at += 4 + g16(d, at + 2) * 4;
    }

    return -1;
}

static void check_room(int r, int first)
{
    Drm *a = &after[r], *b = &before[r];
    long t = g32(a, 0), own = g32(b, offsetof(Level, numIntros)), list = ptr(a, offsetof(Level, introList)), names = ptr(a, offsetof(Level, objectNameList));
    int each[2] = { 0, 0 }, i, k;

    /* the game sees the room of before */
    CHECK((own == 3) && (g32(a, offsetof(Level, numIntros)) == own) && (g32(a, t + offsetof(Terrain, numIntros)) == own));
    CHECK(ptr(a, t + offsetof(Terrain, introList)) == list);
    CHECK(strcmp((char *)a->body + names, "valve") == 0);
    CHECK(strcmp((char *)a->body + names + 16, (r == 0) ? "wallcr" : "web") == 0);
    CHECK(a->body[names + OWN_NAMES * 16] == 255);

    for (i = 0; i < own; i++)
    {
        CHECK(g32(a, list + i * sizeof(Intro) + offsetof(Intro, UniqueID)) == g32(b, ptr(b, offsetof(Level, introList)) + i * sizeof(Intro) + offsetof(Intro, UniqueID)));
    }

    for (i = 0; i < room[r].vampires; i++)
    {
        const long it = list + (own + i) * (long)sizeof(Intro), data = ptr(a, it + offsetof(Intro, data));
        const char *name = (const char *)a->body + it;

        CHECK(g32(a, it + offsetof(Intro, UniqueID)) == first + i);
        CHECK((g32(a, it + offsetof(Intro, flags)) == 0) && (data != 0));

        for (k = 0; (k < 2) && ((room[r].clans[k] == NULL) || (strcmp(name, room[r].clans[k]) != 0)); k++)
        {
        }

        CHECK(k < 2);
        each[k]++;

        /* an adult who wanders, pursues, and comes back after 20 seconds */
        CHECK((command(a, data, 6) == 1) && (command(a, data, 1) == 2) && (command(a, data, 2) == 11) && (command(a, data, 4) == 6000) && (command(a, data, 9) == 20));

        /* no two start in one another */
        for (k = 0; k < i; k++)
        {
            const long other = list + (own + k) * (long)sizeof(Intro) + offsetof(Intro, position), here = it + offsetof(Intro, position);

            CHECK(abs(g16(a, here) - g16(a, other)) + abs(g16(a, here + 2) - g16(a, other + 2)) > 800);
        }
    }

    CHECK((each[0] == room[r].each[0]) && (each[1] == room[r].each[1]));

    /* nothing after them looks like one more */
    CHECK((list + (own + i + 1) * (long)sizeof(Intro) > a->size) || (g32(a, list + (own + i) * (long)sizeof(Intro) + offsetof(Intro, UniqueID)) != first + i));
}

/* The Pinnacle's hunters are in its list, for the hook to bring one. It does not name the guests' objects, as only one
 * clan is in memory. The game writes down the scene's four when they die. They wait for the scene as before. */
static void check_pinnacle(void)
{
    static const char *const clan[HUNTERS / 2] = { "wallcr", "skinner", "ronin", "aluka", "morlock" };
    Drm *a = &after[PINNACLE], *b = &before[PINNACLE];
    const long t = g32(a, 0), own = g32(b, offsetof(Level, numIntros)), list = ptr(a, offsetof(Level, introList)), names = ptr(a, offsetof(Level, objectNameList));
    int i, k, four = 0;

    CHECK((g32(a, offsetof(Level, numIntros)) == own + HUNTERS) && (g32(a, t + offsetof(Terrain, numIntros)) == own + HUNTERS));
    CHECK((ptr(a, t + offsetof(Terrain, introList)) == list) && (a->body[names + OWN_NAMES * 16] == 255));

    for (i = 0; i < own; i++)
    {
        const long it = list + i * (long)sizeof(Intro), id = g32(a, it + offsetof(Intro, UniqueID));

        CHECK(id == g32(b, ptr(b, offsetof(Level, introList)) + i * (long)sizeof(Intro) + offsetof(Intro, UniqueID)));
        CHECK(g16(a, it + offsetof(Intro, position)) == g16(b, ptr(b, offsetof(Level, introList)) + i * (long)sizeof(Intro) + offsetof(Intro, position)));

        if ((id >= SCENE_ID) && (id < SCENE_ID + SCENES_FOUR))
        {
            const long data = ptr(a, it + offsetof(Intro, data));

            /* he does the same as before, and comes back */
            CHECK((command(a, data, 6) == 30 + id - SCENE_ID) && (command(a, data, 77) == 5) && (command(a, data, 9) == 20));
            four++;
        }
    }

    CHECK(four == SCENES_FOUR);

    for (i = 0; i < HUNTERS; i++)
    {
        const long it = list + (own + i) * (long)sizeof(Intro), data = ptr(a, it + offsetof(Intro, data)), at = it + offsetof(Intro, position);

        CHECK(strcmp((const char *)a->body + it, clan[i / 2]) == 0);
        CHECK((g32(a, it + offsetof(Intro, UniqueID)) == FIRST_ID + VAMPIRES + i) && (g32(a, it + offsetof(Intro, flags)) == NOT_YET));
        CHECK((command(a, data, 6) == 1) && (command(a, data, 1) == 2) && (command(a, data, 2) == 11) && (command(a, data, 9) == 20));

        /* on the floor, and no two in one place */
        CHECK((g16(a, at + 4) >= FLOOR) && (g16(a, at + 4) <= FLOOR + 10));

        for (k = 0; k < i; k++)
        {
            const long other = list + (own + k) * (long)sizeof(Intro) + offsetof(Intro, position);

            CHECK(abs(g16(a, at) - g16(a, other)) + abs(g16(a, at + 2) - g16(a, other + 2)) > 800);
        }
    }
}

/* The monsters find their ways from one of these places to the next, and see no way through a pipe or over the pit */
static void check_way_points(void)
{
    enum { MIDDLE = 1490, PIT = 2550, PIPE = 750, FAR = 6000, NEW = 8 };
    static const int pipe[4][2] = { { 5230, 3724 }, { 5221, -3752 }, { -2247, 3733 }, { -2255, -3744 } };
    Drm *a = &after[PINNACLE];
    const long had = g32(&before[PINNACLE], offsetof(Level, NumberOfPlanMarkers)), list = ptr(a, offsetof(Level, PlanMarkerList)) + had * (long)sizeof(PlanMkr);
    int i, k, step;

    CHECK(g32(a, offsetof(Level, NumberOfPlanMarkers)) == had + NEW);

    for (i = 0; i < NEW; i++)
    {
        const long here = list + i * (long)sizeof(PlanMkr), next = list + (i + 1) % NEW * (long)sizeof(PlanMkr);

        CHECK((g16(a, here + 4) == FLOOR) && (g16(a, here + 6) > 0) && (g16(a, here + 6) < 0x1000));       /* the high bits are for walls and water */

        for (step = 0; step <= 10; step++)
        {
            const double x = g16(a, here) + (g16(a, next) - g16(a, here)) * step / 10.0, y = g16(a, here + 2) + (g16(a, next + 2) - g16(a, here + 2)) * step / 10.0;

            CHECK((hypot(x - MIDDLE, y) > PIT + 300) && (hypot(x - MIDDLE, y) < FAR));

            for (k = 0; k < 4; k++)
            {
                CHECK(hypot(x - pipe[k][0], y - pipe[k][1]) > PIPE + 300);
            }
        }
    }
}

/* The game tries a statement on a vampire who is not there again and again, and Raziel would stand still for good. So
 * each cry is in an event of its own, which the scene does not wait for. */
static void check_cries(void)
{
    static const struct { int number; long who[3]; int kind[3]; } want[SCENES] =
    {
        { BOTH, { 3240, 3236, 3236 }, { START, START, PITCH } }, { FIRST, { 3240 }, { START } }, { SECOND, { 3236 }, { START } }
    };
    Drm *a = &after[0], *b = &before[0];
    int i, k;

    for (i = 0; i < SCENES; i++)
    {
        const long ev = find_event(a, want[i].number);
        short old[128], now[128], cry[16];
        int n = words_of(b, want[i].number, E_ACTIONS, 0, old, COUNT(old)), m = words_of(a, want[i].number, E_ACTIONS, 0, now, COUNT(now)), at = 0, to = 0, cries = 0;

        while (at < n)
        {
            const int end = statement_end(old, n, at);

            if ((old[at] == 1) && (old[at + 3] == ATTR_SOUND))
            {
                const long called = ptr(a, ptr(a, ev + E_OBJECTS) + now[to + 1] * 4);
                const long other = find_event(a, g16(a, called + O_NUMBER));

                CHECK((now[to] == 1) && (now[to + 2] == 2) && (now[to + 3] == ATTR_CALL) && (now[to + 4] == END));
                CHECK((g16(a, called) == EVENT_ID_EVENT) && (g32(a, called + O_UNIT) == g32(a, offsetof(Level, streamUnitID))) && (other != 0));
                CHECK((g16(a, other + E_NUMOBJECTS) == 1) && (a->body[other + E_NUMACTIONS] == 1));
                CHECK(g32(a, ptr(a, ptr(a, other + E_OBJECTS)) + O_ID) == want[i].who[cries]);

                /* DO, the same statement on the event's only object, DONE */
                k = words_of(a, g16(a, called + O_NUMBER), E_ACTIONS, 0, cry, COUNT(cry));
                CHECK((k == end - at + 3) && (cry[0] == 8) && (cry[1] == END) && (cry[3] == 0) && (cry[k - 1] == DONE));
                CHECK((cry[8] == want[i].kind[cries]) && (memcmp(cry + 4, old + at + 2, (size_t)(end - at - 2) * sizeof(short)) == 0));
                cries++;
                to += 5;
            }
            else
            {
                CHECK(memcmp(now + to, old + at, (size_t)(end - at) * sizeof(short)) == 0);
                to += end - at;
            }

            at = end;
        }

        CHECK((to == m) && (cries == ((want[i].number == BOTH) ? 3 : 1)));
    }
}

int main(void)
{
    char report[160];
    int i, id = FIRST_ID;

    scenario = "the rooms with webs";
    CHECK(uncut_way(WAY_LAST_RUSH, give, take, NULL, report, sizeof(report)) && (served == ROOMS) && uncut_way_made(WAY_LAST_RUSH));
    CHECK(strcmp(report, "vampires of all clans hunt Raziel until the organ of the Pinnacle sounds") == 0);

    for (i = 0; i < WEB_ROOMS; i++)
    {
        scenario = room[i].name;
        check_room(i, id);
        id += room[i].vampires;
    }

    scenario = "the Pinnacle";
    check_pinnacle();
    check_way_points();

    CHECK(id == FIRST_ID + VAMPIRES);

    scenario = "the scenes of cathy38's hatches";
    check_cries();

    scenario = "cathy38 without one of its own two";
    served = 0;
    gone = 1;
    CHECK(!uncut_way(WAY_LAST_RUSH, give, take, NULL, report, sizeof(report)) && (served == 0) && !uncut_way_made(WAY_LAST_RUSH));
    CHECK(strcmp(report, "cathy38's vampires are not as expected") == 0);

    scenario = "cathy38 with another scene";
    gone = 0;
    silent = 1;
    CHECK(!uncut_way(WAY_LAST_RUSH, give, take, NULL, report, sizeof(report)) && (served == 0));
    CHECK(strcmp(report, "cathy38's scene of the hatches is not as expected") == 0);

    scenario = "the Pinnacle without one of the scene's four";
    silent = 0;
    scenes_gone = 1;
    CHECK(!uncut_way(WAY_LAST_RUSH, give, take, NULL, report, sizeof(report)) && (served == 0));
    CHECK(strcmp(report, "cathy56's vampires are not as expected") == 0);

    scenario = "the Pinnacle with one of the four who has no list";
    scenes_gone = 0;
    no_list = 1;
    CHECK(!uncut_way(WAY_LAST_RUSH, give, take, NULL, report, sizeof(report)) && (served == 0));
    CHECK(strcmp(report, "cathy56's vampires are not as expected") == 0);

    scenario = "the Pinnacle with one of the four whose list has no such command";
    no_list = 0;
    no_command = 1;
    CHECK(!uncut_way(WAY_LAST_RUSH, give, take, NULL, report, sizeof(report)) && (served == 0));
    CHECK(strcmp(report, "cathy56's vampires are not as expected") == 0);

    scenario = "a room without a list of objects";
    no_command = 0;
    spoiled = WEB_ROOMS - 1;
    CHECK(!uncut_way(WAY_LAST_RUSH, give, take, NULL, report, sizeof(report)) && (served == 0));
    CHECK(strcmp(report, "cathy8 is not as expected") == 0);

    puts("PASS last rush rooms");

    return 0;
}
