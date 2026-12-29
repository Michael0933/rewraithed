/* uncut_kain3.c and its parts: what the builder of the third Kain fight writes. The rooms and what the fight takes from others are
 * small and the test's own (../common/kain3_rooms.c). kain3_scenes.c plays the scripts. */
#include "../common/kain3_rooms.h"
#include "../common/small_room.h"

#include <math.h>

enum { GROUND = 3199, GLASS = 2, BELLS = 8, WATER = 10, RAYS, POOL = 17, WINDOWS = 6 };

static Drm arena;

static void build(void)
{
    make_kain3_rooms();
    CHECK(build_kain3_rooms());
    drm_free(&arena);
    CHECK(level_load(&arena, kain3_built[BUILT_ARENA], kain3_size[BUILT_ARENA]));
}

/* the faces of a terrain group. `at` gets the corners of face `n` */
static int faces_of(int id, int n, int at[3][3])
{
    long tree = find_tree(&arena, id), leaf;
    int count = 0, i, k;

    CHECK((tree != 0) && ((ptr(&arena, tree + 8) - ptr(&arena, tree + 4)) % LEAF_SIZE == 0));

    for (leaf = ptr(&arena, tree + 4); leaf < ptr(&arena, tree + 8); leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(&arena, leaf + LEAF_COUNT); i++, count++)
        {
            for (k = 0; (k < 3) && (count == n); k++)
            {
                face_corner(&arena, ptr(&arena, leaf + LEAF_FACES) + i * FACE_SIZE, k, at[k]);
            }
        }
    }

    return count;
}

static double from_middle(const int at[3])
{
    return hypot(at[0] - 14720, at[1]);
}

/* 1 if each point of the face looks up */
static int looks_up(int at[3][3])
{
    double n[3];

    corners_normal(at, n);

    return n[2] > 0;
}

/* how far a place is before the pane of a window, on the room's side */
static double before_pane(int window, const int place[3])
{
    int at[3][3], k;
    double n[3], length = 0, inside = 0, far = 0;

    faces_of(GLASS + window, 0, at);
    corners_normal(at, n);

    for (k = 0; k < 3; k++)
    {
        length += n[k] * n[k];
        inside += n[k] * (((k == 0) ? 14720 : (k == 1) ? 0 : at[0][2]) - at[0][k]);
        far += n[k] * (place[k] - at[0][k]);
    }

    return ((inside < 0) ? -far : far) / sqrt(length);
}

static void test_terrain(void)
{
    static const int angle[WINDOWS] = { -45, -90, 35, 90, 140, -145 };
    int at[3][3], i, k, n, lowest, highest, sky;

    scenario = "a hit marks the group by its place in the list";

    for (i = 0; i < g32(&arena, T(&arena) + T_NUMTREES); i++)
    {
        int id = g16(&arena, ptr(&arena, T(&arena) + T_TREES) + i * TREE_SIZE + TREE_ID);

        CHECK((id == i) || ((id == -1) && (i == 1)));
    }

    CHECK(i == POOL + 1);

    scenario = "the panes and the bells are groups of their own, and the frames stay in the wall";

    for (i = 0; i < WINDOWS; i++)
    {
        CHECK(faces_of(GLASS + i, -1, NULL) == PANE_FACES);
        CHECK(g16(&arena, find_tree(&arena, GLASS + i) + TREE_FLAGS) == 0);
    }

    CHECK((faces_of(BELLS, -1, NULL) == BELL_FACES) && (faces_of(BELLS + 1, -1, NULL) == BELL_FACES));
    /* the frames, and the floor outside the dish. Two more faces have no picture: the doorway's group is empty here */
    CHECK(faces_of(0, -1, NULL) == WINDOWS * 2 + 2);

    scenario = "each ray goes from its window to its place on the floor, and is not there before the pane breaks";

    for (i = 0; i < WINDOWS; i++)
    {
        double x = 0, y = 0;

        CHECK((g16(&arena, find_tree(&arena, RAYS + i) + TREE_FLAGS) & 0x43) == 0x43);
        n = faces_of(RAYS + i, -1, NULL);
        lowest = highest = sky = 0;

        for (k = 0; k < n * 3; k++)
        {
            faces_of(RAYS + i, k / 3, at);

            if (at[k % 3][2] < GROUND)
            {
                CHECK(at[k % 3][2] > GROUND - 50);
                x += at[k % 3][0] - 14720;
                y += at[k % 3][1];
                lowest++;
            }

            sky += (before_pane(i, at[k % 3]) < 0);
            highest += (at[k % 3][2] > 5500);
        }

        CHECK((lowest > 0) && (highest > 0));
        CHECK(sky == 6);                        /* the light is in the room, and only the two faces of the sky are behind the opening */
        CHECK(fabs(hypot(x, y) / lowest - 2300) < 60);
        CHECK(fabs(remainder(atan2(y, x) * 180 / 3.14159265 - angle[i], 360)) < 2);
    }

    scenario = "the fountain stands in the floor";
    n = faces_of(POOL, -1, NULL);
    CHECK(n == SLOPE_FACES + POOL_FACES);

    for (i = 0; i < n; i++)
    {
        faces_of(POOL, i, at);

        if (i < SLOPE_FACES)
        {
            CHECK((at[0][2] == GROUND) && (at[1][2] == GROUND) && (at[2][2] == GROUND));        /* the slope is level now */
        }

        for (k = 0; k < 3; k++)
        {
            CHECK((from_middle(at[k]) < 970) && (at[k][2] <= GROUND) && ((i >= SLOPE_FACES) || (from_middle(at[k]) > 830)));
        }
    }

    for (i = 0; i < g32(&arena, T(&arena) + T_NUMFACES); i++)
    {
        CHECK(!(g16(&arena, ptr(&arena, T(&arena) + T_FACES) + i * FACE_SIZE + F_FLAGS) & 2));     /* the cave's tiles have it */
    }

    scenario = "its water";
    n = faces_of(WATER, -1, NULL);
    CHECK(n == 48);

    for (i = 0; i < n; i++)
    {
        faces_of(WATER, i, at);
        CHECK(looks_up(at) && (at[0][2] < GROUND) && (at[0][2] > GROUND - 160));
        CHECK((from_middle(at[0]) < 660) && (from_middle(at[1]) < 660) && (from_middle(at[2]) < 660));
    }

    CHECK(g32(&arena, L_WATER) == -32767);              /* the rest of the room is dry */
}

static void test_pictures(void)
{
    int b, i, used = 0;

    scenario = "the pictures are in the blocks of both rooms that show the arena";

    for (b = 0; b < 2; b++)
    {
        const unsigned short *block = kain3_blocks[b];

        CHECK((block[253 * BLOCK_W + 417] == 0x5001) && (block[253 * BLOCK_W + 433] == 0x5002));
        CHECK((block[190 * BLOCK_W] == 0x1111) && (block[190 * BLOCK_W + 16] == 0x1111));
        CHECK(block[0] == 0x2222);
    }

    /* what a face of the pool shows is one of the nine there */
    for (i = 0; i < ptr(&arena, T(&arena) + T_TEXEND) - ptr(&arena, T(&arena) + T_TEXSTART); i += ENTRY_SIZE)
    {
        Tex x;

        read_tex(arena.body + ptr(&arena, T(&arena) + T_TEXSTART) + i, &x);

        if ((x.clutX == 448) && (x.clutY >= 190) && (x.clutY < 199))
        {
            CHECK((x.y0 >= 190) && (x.y1 <= 253));

            for (b = 0; b < 2; b++)
            {
                const unsigned short *block = kain3_blocks[b];
                int color = (block[x.y0 * BLOCK_W + x.x0] & 15), shown = block[x.clutY * BLOCK_W + x.clutX + color];

                CHECK((shown & 0xF000) == 0x4000);
            }

            used |= 1 << (x.clutY - 190);
        }
    }

    CHECK(used == 0x1FF);
}

static int is_marker(long it)
{
    return (strcmp((char *)arena.body + it, "marker") == 0) || (strcmp((char *)arena.body + it, "campath") == 0) ||
        (strcmp((char *)arena.body + it, "raziel") == 0);
}

static void test_objects(void)
{
    static const struct { const char *name; int count; } object[] =
    {
        { "Kain", 1 }, { "Ariel", 1 }, { "walfire", 2 }, { "msound", 2 }, { "boldasc", 3 }, { "expldc", 6 }, { "ftain", 1 }, { "mealthr", 1 },
        { "portal", 1 }, { "vwraith", 2 }, { "cronhstk", 1 }, { "prthstr", 1 }, { "comblst", 2 }, { "walsoul", 4 }, { "flameb", 0 }
    };
    long list = ptr(&arena, L_INTROS), count = g32(&arena, L_NUMINTROS), i, k;
    int found[COUNT(object)] = { 0 };

    scenario = "the objects";
    CHECK((count == g32(&arena, T(&arena) + T_NUMINTROS)) && (list == ptr(&arena, T(&arena) + T_INTROS)));

    for (i = 0; i < count; i++)
    {
        long it = list + i * INTRO_SIZE, id = g32(&arena, it + I_ID);

        CHECK(arena.body[it] != 0);                     /* no empty place in the list */

        for (k = 0; k < i; k++)
        {
            CHECK(g32(&arena, list + k * INTRO_SIZE + I_ID) != id);
        }

        CHECK((id < 6830) ? ((i < 3) && (strcmp((char *)arena.body + it, "raziel") == 0)) : ((id >= 6900) && (id < 8192)));

        for (k = 0; k < COUNT(object); k++)
        {
            found[k] += (strcmp((char *)arena.body + it, object[k].name) == 0);
        }

        if (!is_marker(it))
        {
            CHECK(has_object(&arena, (char *)arena.body + it));
            CHECK((from_middle((int[3]){ g16(&arena, it + I_PLACE), g16(&arena, it + I_PLACE + 2), 0 }) < 4800));
        }
    }

    for (k = 0; k < COUNT(object); k++)
    {
        CHECK(found[k] == object[k].count);
    }

    /* a save finds the flames by their place in the room, and they burn where the old ones did */
    CHECK((g16(&arena, find_intro(&arena, "walfire", 2) + I_PLACE + 2) == 1380) && (g16(&arena, find_intro(&arena, "walfire", 1) + I_PLACE + 2) == -1390));
    CHECK((g32(&arena, L_SOUNDS) == WINDOWS + 1) && (kain3_sounds == 4));

    scenario = "his places";
    CHECK(g32(&arena, L_PLAN_MARKERS) == 20);

    for (i = 0; i < 20; i++)
    {
        long at = ptr(&arena, L_PLAN_MARKERS + 4) + i * 8;
        const int place[3] = { g16(&arena, at), g16(&arena, at + 2) };
        double way = atan2(place[1], place[0] - 14720) * 180 / 3.14159265;
        static const int ray[WINDOWS] = { -45, -90, 35, 90, 140, -145 };

        CHECK((g16(&arena, at + 6) >= 1) && (g16(&arena, at + 6) <= 20) && (g16(&arena, at + 4) == GROUND));

        for (k = 0; k < i; k++)
        {
            CHECK(g16(&arena, ptr(&arena, L_PLAN_MARKERS + 4) + k * 8 + 6) != g16(&arena, at + 6));
        }

        for (k = 0; k < WINDOWS; k++)       /* on the way to him no ray changes the blade */
        {
            CHECK(fabs(remainder(way - ray[k], 360)) > 18);
        }
    }

    scenario = "the light of the stairs";
    CHECK((g32(&arena, ptr(&arena, 4) + 4) == 2) && (g16(&arena, ptr(&arena, ptr(&arena, 4) + 8)) == 3000));
    CHECK((g16(&arena, ptr(&arena, ptr(&arena, 4) + 8) + 64) == -3000) && (g16(&arena, ptr(&arena, ptr(&arena, 4) + 8) + 66) == 77));
}

/* Without one thing there is no fight, and the Retreat is as it was */
static void test_refusals(void)
{
    static const struct { const char *unit, *what; } row[] =
    {
        { "movie4", ".drm" }, { "movie6", ".drm" }, { "chrono1", ".drm" }, { "cathy55", ".drm" }, { "tompil3", ".drm" }, { "cathy44", ".drm" }, { "aluka6", ".drm" },
        { "aluka6", ".snf" }, { "aluka6", ".smf" }, { "nighta4", ".drm" }, { "nighta4", ".snf" }, { "nighta4", ".smf" }, { "mrlock8", ".drm" }, { "mrlock8", ".crm" },
        { "skinnr13", ".crm" }, { "tower2", ".crm" },
        { "chrono1", "Kain0" }, { "chrono1", "marker11" }, { "chrono1", "marker12" }, { "chrono1", "campath27" }, { "chrono1", "campath42" }, { "chrono1", "vwraith2" },
        { "chrono1", "mealthr1" }, { "chrono1", "portal1" }, { "movie6", "marker1" }, { "movie6", "campath1" }, { "movie4", "marker2" }, { "movie4", "campath1" },
        { "movie4", "campath2" }, { "movie4", "Ariel0" }, { "movie4", "prthstr0" }, { "movie4", "comblst1" }, { "movie4", "-1" }, { "nighta4", "-1" },
        { "cathy55", "walfire1" }, { "tompil3", "boldasc1" }, { "cathy44", "msound0" }, { "aluka6", "expldc1" }, { "mrlock8", "ftain1" },
        { "chrono1", "-1" }, { "aluka6", "event1" }, { "aluka6", "sounds" }, { "retreat3", "flameb0" }, { "retreat3", "flameb1" }, { "retreat3", "piece0" }, { "retreat3", "piece24" }, { "retreat3", "piece25" }, { "retreat3", "+5" }, { "retreat3", "signal" }, { "retreat3", "lights" }, { "retreat6", "+1" },
        { "chrono1", "stops27" }, { "movie4", "stops1" }, { "movie4", "stops2" }, { "movie6", "stops1" }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        char name[64];

        snprintf(name, sizeof(name), "%s %s", row[i].unit, row[i].what);
        scenario = name;
        make_kain3_rooms();
        CHECK(spoil_kain3_room(row[i].unit, row[i].what));
        CHECK(!build_kain3_rooms());
    }

    scenario = "a pool with a side less";
    make_kain3_rooms();
    CHECK(spoil_kain3_room("mrlock8", "side") && !build_kain3_rooms());

    scenario = "a pool with another wall";
    make_kain3_rooms();
    CHECK(spoil_kain3_room("mrlock8", "piece3") && spoil_kain3_room("mrlock8", "piece4") && !build_kain3_rooms());

    scenario = "a hall that has the meeting already";
    make_kain3_rooms();
    CHECK(spoil_kain3_room("retreat7", "+-1") && !build_kain3_rooms());
}

int main(void)
{
    build();
    test_terrain();
    test_pictures();
    test_objects();
    test_refusals();
    drm_free(&arena);
    free_kain3_rooms();
    puts("PASS kain3");

    return 0;
}
