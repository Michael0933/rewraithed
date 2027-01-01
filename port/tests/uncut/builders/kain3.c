/* uncut_kain3.c and its parts: what the builder of the third Kain fight writes. The rooms and what the fight takes from others are
 * small and the test's own (../common/kain3_rooms.c). kain3_scenes.c plays the scripts. */
#include "../common/kain3_rooms.h"
#include "../common/small_room.h"

#include <math.h>

enum { GROUND = 3199, GLASS = 2, BELLS = 8, WATER = 10, RAYS, POOL = 17, LEAVES, GROUPS = LEAVES + 2, WINDOWS = 6 };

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

/* the area of the first group's drawn faces in the box, and how many they are */
static double area_in(const short low[3], const short high[3], int *count)
{
    int n = faces_of(0, -1, NULL), i, k, at[3][3];
    double area = 0, normal[3];

    *count = 0;

    for (i = 0; i < n; i++)
    {
        int in = 1;

        faces_of(0, i, at);

        for (k = 0; k < 9; k++)
        {
            in &= (at[k / 3][k % 3] >= low[k % 3]) && (at[k / 3][k % 3] <= high[k % 3]);
        }

        if (in)
        {
            corners_normal(at, normal);
            area += sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]) / 2;
            (*count)++;
        }
    }

    return area;
}

static void test_terrain(void)
{
    static const int angle[WINDOWS] = { -45, -90, 35, 90, 140, -145 };
    static const short low[3] = { 10000, -9000, 0 }, high[3] = { 30000, 9000, 9000 };
    int at[3][3], i, k, n, lowest, highest, sky;

    scenario = "a hit marks the group by its place in the list";

    for (i = 0; i < g32(&arena, T(&arena) + T_NUMTREES); i++)
    {
        int id = g16(&arena, ptr(&arena, T(&arena) + T_TREES) + i * TREE_SIZE + TREE_ID);

        CHECK((id == i) || ((id == -1) && (i == 1)));
    }

    CHECK(i == GROUPS);

    scenario = "the panes and the bells are groups of their own, and the frames stay in the wall";

    for (i = 0; i < WINDOWS; i++)
    {
        CHECK(faces_of(GLASS + i, -1, NULL) == PANE_FACES);
        CHECK(g16(&arena, find_tree(&arena, GLASS + i) + TREE_FLAGS) == 0);
    }

    CHECK((faces_of(BELLS, -1, NULL) == BELL_FACES) && (faces_of(BELLS + 1, -1, NULL) == BELL_FACES));
    /* the frames, and the floor outside the dish. Two more faces have no picture: the doorway's group is empty here */
    area_in(low, high, &n);
    CHECK(n == WINDOWS * 2 + 2);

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

/* The door in the passage to retreat5. Who comes in looks to +x, and its front looks into the arena */
static void test_door(void)
{
    static const struct { const char *name; short low[3], high[3]; int area; } part[] =
    {
        { "the front of the stone over the door has no hole", { 9420, -640, 4479 }, { 9420, 640, 4801 }, 1280 * 322 },
        { "nor has its back", { 9096, -640, 4479 }, { 9096, 640, 4801 }, 1280 * 322 },
        { "nor its lower side", { 9096, -640, 4479 }, { 9420, 640, 4479 }, 1280 * 324 },
        { "the wall to the left is whole", { 8920, 640, 3199 }, { 9615, 640, 4801 }, 695 * 1602 },
        { "and the one to the right", { 8920, -640, 3199 }, { 9615, -640, 4801 }, 695 * 1602 },
        { "and the floor", { 8920, -640, 3199 }, { 9615, 640, 3199 }, 695 * 1280 }
    };
    static const short passage_low[3] = { 8900, -700, 3000 }, passage_high[3] = { 9700, 700, 5000 };
    int i, k, n, at[3][3], cut[2] = { 0, 0 };

    for (i = 0; i < COUNT(part); i++)
    {
        scenario = part[i].name;
        CHECK((fabs(area_in(part[i].low, part[i].high, &n) - part[i].area) < 2) && (n > 0));
    }

    scenario = "a wall or a floor ends at both sides of the door, or the game draws it over the leaves";
    n = faces_of(0, -1, NULL);

    for (i = 0; i < n; i++)
    {
        int least, most;

        faces_of(0, i, at);
        least = MIN(at[0][0], MIN(at[1][0], at[2][0]));
        most = MAX(at[0][0], MAX(at[1][0], at[2][0]));

        for (k = 0; (k < 2) && (least >= passage_low[0]) && (most <= passage_high[0]); k++)
        {
            const int x = (k == 0) ? 9096 : 9420;

            CHECK((least >= x) || (most <= x));
            cut[k] += (least == x) || (most == x);
        }
    }

    CHECK((cut[0] > 0) && (cut[1] > 0));

    for (i = 0; i < 2; i++)
    {
        const int outer = (i == 0) ? -640 : 640;
        long tree = find_tree(&arena, LEAVES + i), leaf = ptr(&arena, tree + TREE_LEAVES), it = find_intro(&arena, "spldum", i + 1), keys;
        const int box[6] = { 9096, MIN(outer, 0), GROUND, 9420, MAX(outer, 0), 4479 }, open = outer / 2 * 3;
        static const int frames[6] = { 90, 5, 5, 60, 10, 0 };       /* the third key only gives a speed */

        scenario = "each leaf closes its half of the passage";
        n = faces_of(LEAVES + i, -1, NULL);
        CHECK(n == 16);

        for (k = 0; k < 6; k++)
        {
            CHECK(g16(&arena, leaf + LEAF_BOX + k * 2) == box[k]);
        }

        for (k = 0; k < 3 * n; k++)
        {
            faces_of(LEAVES + i, k / 3, at);
            CHECK(((at[k % 3][0] == 9096) || (at[k % 3][0] == 9420)) && ((at[k % 3][1] == 0) || (at[k % 3][1] == outer)));
            CHECK((at[k % 3][2] == GROUND) || (at[k % 3][2] == 3839) || (at[k % 3][2] == 4479));
        }

        scenario = "it goes behind the wall and back: it opens, is shut again, opens and slams";
        CHECK((it != 0) && (g32(&arena, tree + TREE_MOVER) == g32(&arena, it + I_ID)));
        keys = ptr(&arena, intro_path(&arena, "spldum", i + 1));

        for (k = 0; k < 6; k++)
        {
            CHECK((g16(&arena, keys + k * KEY_SIZE) == frames[k]) && (g16(&arena, keys + k * KEY_SIZE + KEY_AT) == 9420));
            CHECK((g16(&arena, keys + k * KEY_SIZE + KEY_AT + 2) == (((k == 1) || (k == 4)) ? open : (k == 2) ? outer / 2 - outer / 12 : outer / 2)) && (g16(&arena, keys + k * KEY_SIZE + KEY_AT + 4) == GROUND));
        }

        scenario = "it has its full speed at once, or Raziel walks into it";
        CHECK(abs(abs((int)g32(&arena, keys + 3 * KEY_SIZE + KEY_OUT + 4)) - 640) <= 1);

        scenario = "the open leaves are drawn before the walls that hide them";

        for (k = 0; k < n; k++)
        {
            CHECK((signed char)arena.body[ptr(&arena, leaf + LEAF_FACES) + k * FACE_SIZE + FIELD(TFace, sortPush)] >= 12);
        }
    }

    scenario = "he stands before the door in the arena when he stabs it, and looks at it";
    CHECK((g16(&arena, find_intro(&arena, "srdoor", 1) + I_TURN) == 1024) && (g16(&arena, find_intro(&arena, "srdoor", 1) + I_PLACE) > 9420));
}

static void test_pictures(void)
{
    int b, i, used = 0, door = 0, at[3];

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

        if ((x.clutX == 448) && (x.clutY >= 199) && (x.clutY < 202))      /* and of the door one of three */
        {
            for (b = 0; b < 2; b++)
            {
                const unsigned short *block = kain3_blocks[b];

                CHECK(block[x.clutY * BLOCK_W + x.clutX + (block[x.y0 * BLOCK_W + x.x0] & 15)] == 0x6000 + x.clutY - 199);
            }

            door |= 1 << (x.clutY - 199);
            at[x.clutY - 199] = x.y0 * BLOCK_W + x.x0;
        }
    }

    CHECK((used == 0x1FF) && (door == 7));
    CHECK((at[0] != at[1]) && (at[0] != at[2]) && (at[1] != at[2]));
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
        { "portal", 1 }, { "vwraith", 2 }, { "cronhstk", 1 }, { "prthstr", 1 }, { "comblst", 1 }, { "walsoul", 4 }, { "flameb", 0 },
        { "redpil", 1 }, { "redbos", 1 }, { "redstr", 1 }, { "redblst", 3 }, { "srdoor", 1 }, { "comcath", 1 }, { "spldum", 2 }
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
            CHECK((from_middle((int[3]){ g16(&arena, it + I_PLACE), g16(&arena, it + I_PLACE + 2), 0 }) < 5310));
        }
    }

    for (k = 0; k < COUNT(object); k++)
    {
        CHECK(found[k] == object[k].count);
    }

    /* a save finds the flames by their place in the room, and they burn where the old ones did */
    CHECK((g16(&arena, find_intro(&arena, "walfire", 2) + I_PLACE + 2) == 1380) && (g16(&arena, find_intro(&arena, "walfire", 1) + I_PLACE + 2) == -1390));
    CHECK((g32(&arena, L_SOUNDS) == WINDOWS + 6) && (kain3_sounds == 24));

    scenario = "Raziel looks into the room when he comes in, and the two look at each other when they talk";
    CHECK(g16(&arena, find_intro(&arena, "marker", 301) + I_TURN) == 1024);
    CHECK(abs(g16(&arena, find_intro(&arena, "marker", 304) + I_TURN) - g16(&arena, find_intro(&arena, "marker", 306) + I_TURN)) == 2048);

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

/* The six bowls of the hall */
static void test_bowls(void)
{
    static const short middle[6][2] = { { 3536, -1934 }, { 1726, -124 }, { 1500, 4316 }, { 3310, 6126 }, { 7752, 5899 }, { 9562, 4089 } };
    Drm hall = { 0 };
    long v, tree, leaf;
    int i, k, n, faces = 0;

    CHECK(level_load(&hall, kain3_built[BUILT_HALL], kain3_size[BUILT_HALL]));

    scenario = "no new terrain group: the record of an old save has no room for one";
    CHECK(g32(&hall, T(&hall) + T_NUMTREES) == 3);       /* the room, the door and the signals */

    scenario = "each bowl stands on the floor in its niche, and looks outward";

    for (i = 0; i < 6; i++)
    {
        int low = 9999, high = -9999, wide = 0, corners = 0;

        for (v = 0; v < g32(&hall, T(&hall) + T_NUMVERTICES); v++)
        {
            int at[3];

            read_place(&hall, ptr(&hall, T(&hall) + T_VERTICES) + v * VERTEX_SIZE, at);

            if (hypot(at[0] - middle[i][0], at[1] - middle[i][1]) < 300)
            {
                low = MIN(low, at[2]);
                high = MAX(high, at[2]);
                wide = MAX(wide, (int)hypot(at[0] - middle[i][0], at[1] - middle[i][1]));
                corners++;
            }
        }

        CHECK((low == 0) && (high == 390) && (wide >= 224) && (wide <= 226) && (corners == 100));
    }

    tree = find_tree(&hall, 0);

    for (leaf = ptr(&hall, tree + TREE_LEAVES) + LEAF_SIZE; leaf < ptr(&hall, tree + TREE_LEAVES_END); leaf += LEAF_SIZE)
    {
        for (k = 0; k < g16(&hall, leaf + LEAF_COUNT); k++, faces++)
        {
            const long face = ptr(&hall, leaf + LEAF_FACES) + k * FACE_SIZE;
            int at[3][3], light[6];
            double normal[3], out = 0;

            CHECK((signed char)hall.body[face + FIELD(TFace, sortPush)] == -3);

            for (n = 0; n < 3; n++)
            {
                face_corner(&hall, face, n, at[n]);
                get_light(&hall, g16(&hall, face + n * 2) & 0xFFFF, light);
                CHECK((light[0] >= 22) && (light[0] <= 66) && (light[3] + light[4] + light[5] > 0));
            }

            corners_normal(at, normal);

            for (i = 0; i < 6; i++)
            {
                if (hypot(at[0][0] - middle[i][0], at[0][1] - middle[i][1]) < 300)
                {
                    out = normal[0] * (at[0][0] - middle[i][0]) + normal[1] * (at[0][1] - middle[i][1]);
                }
            }

            /* the foot and the outside. The inside looks up */
            CHECK((MAX(at[0][2], MAX(at[1][2], at[2][2])) <= 270) ? (out >= -1) || (normal[2] > 0) : (out > 0) || (normal[2] > 0));
        }
    }

    CHECK(faces == 6 * 9 * 10 * 2);
    drm_free(&hall);
}

/* The copies of four objects. Only their effects differ, and those are the red ones of the disc's particle object */
static void test_red_copies(void)
{
    static const unsigned char red[] = { 2, 3, 5, 25, 57, 108, 181, 198, 230, 239, 252 };
    int n, i, k, glows;

    for (n = 0; n < KAIN3_REDS; n++)
    {
        long size, changed = 0;
        unsigned char *disc = kain3_disc_object(n, &size);
        Drm from, copy;
        long list, clip;

        scenario = "a red copy is as long as the disc's object";
        CHECK((disc != NULL) && (kain3_red_size[n] == size) && drm_load(&from, disc, size) && drm_load(&copy, kain3_red[n], size));

        scenario = "no object starts its effects when it comes into the room";
        CHECK((n == 3) == (g32(&copy, FIELD(Object, oflags2)) == (0x40000 | 0x100)));
        p32(&copy, FIELD(Object, oflags2), g32(&from, FIELD(Object, oflags2)));

        for (clip = 0; clip < ((n < 3) ? 2 : 1); clip++)
        {
            list = (n < 3) ? ptr(&from, ptr(&from, ptr(&from, FIELD(Object, animList)) + clip * 4) + FIELD(G2AnimKeylist, fxList)) : 0;

            scenario = "the sound of a clip stays, and an effect that is not blue";
            CHECK((n == 3) || (memcmp(from.body + list, copy.body + list, 8) == 0));

            for (i = 0, glows = 0; ; i++)
            {
                const long at = (n < 3) ? list + 8 + i * 8 + 4 : ptr(&from, FIELD(Object, effectList)) + i * 4;
                unsigned char *old = from.body + at, *new = copy.body + at;

                if ((n < 3) ? (from.body[at - 3] == 0xFF) : (i == g16(&from, FIELD(Object, numberOfEffects))))
                {
                    break;
                }

                if (old[1] == 99)
                {
                    CHECK(memcmp(old, new, 4) == 0);
                    continue;
                }

                scenario = "each other one is red, or is not there";
                CHECK((new[0] != old[0]) || (new[1] != old[1]));

                for (k = 0; (k < COUNT(red)) && (red[k] != new[1]); k++)
                {
                }

                CHECK((new[0] == 0) || (k < COUNT(red)));
                CHECK((new[3] > 0) && (new[3] < 30));       /* it ends */
                glows += (old[0] == 7) && (new[0] == 7);
                changed++;
                memcpy(new, old, 4);
            }

            scenario = "one glow in each clip: more of them add up to yellow";
            CHECK((n != 0) || (glows == 1));
        }

        scenario = "nothing else of the object changes";
        CHECK((changed > 0) && (memcmp(from.body, copy.body, (size_t)from.size) == 0));
        drm_free(&from);
        drm_free(&copy);
        free(disc);
    }
}

/* Without one thing there is no fight, and the Retreat is as it was */
static void test_refusals(void)
{
    static const struct { const char *unit, *what; } row[] =
    {
        { "movie4", ".drm" }, { "chrono1", ".drm" }, { "cathy55", ".drm" }, { "tompil3", ".drm" }, { "cathy44", ".drm" }, { "aluka6", ".drm" },
        { "aluka6", ".snf" }, { "aluka6", ".smf" }, { "nighta4", ".drm" }, { "nighta4", ".snf" }, { "nighta4", ".smf" }, { "mrlock8", ".drm" }, { "mrlock8", ".crm" },
        { "skinnr13", ".crm" }, { "tower2", ".crm" },
        { "chrono1", "Kain0" }, { "chrono1", "vwraith2" },
        { "chrono1", "mealthr1" }, { "chrono1", "portal1" }, { "movie4", "marker2" }, { "movie4", "campath1" },
        { "movie4", "campath2" }, { "movie4", "Ariel0" }, { "movie4", "prthstr0" }, { "movie4", "comblst1" }, { "movie4", "-1" }, { "nighta4", "-1" },
        { "cathy55", "walfire1" }, { "tompil3", "boldasc1" }, { "cathy44", "msound0" }, { "aluka6", "expldc1" }, { "mrlock8", "ftain1" },
        { "chrono1", "-1" }, { "aluka6", "event1" }, { "aluka6", "sounds" }, { "retreat3", "flameb0" }, { "retreat3", "flameb1" }, { "retreat3", "piece0" }, { "retreat3", "piece24" }, { "retreat3", "piece25" }, { "retreat3", "+5" }, { "retreat3", "signal" }, { "retreat3", "lights" }, { "retreat6", "+1" }, { "retreat6", "doorway" },
        { "movie4", "stops1" }, { "movie4", "stops2" },
        /* the lights of the hall */
        { "retreat7", "stone" }, { "retreat7", ".snf" }, { "retreat7", ".smf" }, { "nighta4", "sound4335" }, { "nighta4", "sound4371" },
        /* the door */
        { "cathy3", ".drm" }, { "cathy3", ".crm" }, { "cathy3", ".snf" }, { "cathy3", ".smf" }, { "cathy3", "srdoor1" }, { "cathy3", "comcath1" }, { "cathy3", "event1" },
        { "cathy3", "sound1805" }, { "cathy3", "leaf" }, { "pillars2", ".drm" }, { "pillars2", ".snf" }, { "pillars2", ".smf" }, { "pillars2", "sound4900" },
        /* Kain's death */
        { "pillars1", ".drm" }, { "pillars1", ".snf" }, { "pillars1", ".smf" }, { "pillars1", "marker57" }, { "pillars1", "campath126" }, { "pillars1", "campath127" },
        { "pillars1", "stops126" }, { "pillars1", "-5" }, { "pillars1", "sound4942" }, { "pillars1", "sound4943" }, { "pillars1", "sound5028" },
        { "pilhost", ".drm" }, { "boshost", ".drm" }, { "prthstr", ".drm" }, { "comblst", ".drm" }, { "comblst", ".crm" },
        { "pilhost", "effect0" }, { "pilhost", "effect3" }, { "pilhost", "effect4" }, { "pilhost", "effect5" }, { "pilhost", "effect6" }, { "pilhost", "effect7" },
        { "pilhost", "effect8" }, { "boshost", "effect0" }, { "boshost", "effect1" }, { "boshost", "effect2" }, { "boshost", "effect3" }, { "prthstr", "effect0" },
        { "comblst", "effect0" }, { "comblst", "effect1" }, { "comblst", "effect2" }, { "comblst", "effect3" }, { "comblst", "effect4" }, { "comblst", "effect5" },
        { "comblst", "effect6" }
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

    scenario = "a doorway with no walls for the door";
    make_kain3_rooms();
    CHECK(spoil_kain3_room("retreat3", "piece30") && spoil_kain3_room("retreat3", "piece31") && spoil_kain3_room("retreat3", "piece32") && !build_kain3_rooms());

    scenario = "a hall that has the meeting already";
    make_kain3_rooms();
    CHECK(spoil_kain3_room("retreat7", "+-1") && !build_kain3_rooms());
}

int main(void)
{
    build();
    test_terrain();
    test_door();
    test_pictures();
    test_objects();
    test_bowls();
    test_red_copies();
    test_refusals();
    drm_free(&arena);
    free_kain3_rooms();
    puts("PASS kain3");

    return 0;
}
