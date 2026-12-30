/* uncut_lair_doors.c: the doors of three rooms of the Smokestack. The rooms are small ones of the
 * test's own. */
#include "uncut_routes.h"
#include "../../common/check.h"
#include "../common/small_room.h"

#include <math.h>

static long spline_key(Drm *d, const char *name, int num, int k)
{
    return ptr(d, intro_path(d, name, num)) + k * KEY_SIZE;
}

/* --- lair2 --- */

enum { SMALL = 4, LEAVES = 7 };

/* a double door over +x, one that stands at an angle, and three doors with one leaf */
static const SmallObject leaf[LEAVES] =
{
    { "ldoora", 0, 1, { 5000, 1000, 10 }, 1 }, { "ldoorb", 0, 2, { 5000, -1000, 10 }, 1 },
    { "ldoora", 1, 3, { -3600, -2200, 20 }, 1 }, { "ldoorb", 1, 4, { -2400, -3800, 20 }, 1 },
    { "ldoore", 0, 5, { 0, 5800, 30 }, 1 }, { "ldoore", 1, 6, { -5800, 0, 30 }, 1 }, { "ldoore", 2, 7, { 3000, 4000, 30 }, 1 }
};

/* the lair2 room of the test. The paths of the small doors have four keys, as those of small_path go on */
static void make_lair2(Drm *d, const SmallObject *object)
{
    static const Piece4 wall = { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 0, 100 }, { 0, 0, 100 } }, 0, NULL };
    const SmallRoom plan = { "lair2", 0, &wall, 1, object, LEAVES, 0, 0 };
    int i, k, a;

    small_room(d, &plan);

    for (i = SMALL; i < LEAVES; i++)
    {
        const long path = object[i].path ? intro_path(d, object[i].name, object[i].num) : 0, keys = append(d, 4 * KEY_SIZE);

        for (k = 0; (k < 4) && (path != 0); k++)
        {
            for (a = 0; a < 3; a++)
            {
                p16(d, keys + k * KEY_SIZE + KEY_AT + a * 2, object[i].at[a] + ((a == 2) ? k * 300 : 0));
            }

            p16(d, keys + k * KEY_SIZE, 13 + k);
            p32(d, keys + k * KEY_SIZE + KEY_OUT + 8, 77);
            p32(d, keys + k * KEY_SIZE + KEY_IN, 88);
        }

        if (path != 0)
        {
            p32(d, path, keys);
            p16(d, path + SPLINE_COUNT, 4);
        }
    }
}

static void test_pushed_back(void)
{
    static const short by[LEAVES][2] = { { 120, 0 }, { 120, 0 }, { -85, -85 }, { -85, -85 }, { 0, 40 }, { -40, 0 }, { 24, 32 } };
    Drm d;
    int i, k, a;

    scenario = "lair2's doors go away from the middle, and the leaves of a pair stay beside each other";
    make_lair2(&d, leaf);
    CHECK(lair2_doors(&d));

    for (i = 0; i < LEAVES; i++)
    {
        const long it = find_intro(&d, leaf[i].name, leaf[i].num);

        for (a = 0; a < 3; a++)
        {
            const int to = leaf[i].at[a] + ((a < 2) ? by[i][a] : 0);

            CHECK(g16(&d, it + I_PLACE + a * 2) == to);

            for (k = 0; (k < 2) && (i < SMALL); k++)     /* small_path goes 100 on */
            {
                CHECK(g16(&d, spline_key(&d, leaf[i].name, leaf[i].num, k) + KEY_AT + a * 2) == to + k * 100);
            }
        }
    }

    scenario = "a small door goes back, and then up";

    for (i = SMALL; i < LEAVES; i++)
    {
        static const short back[4] = { 40, 440, 440, 700 }, up[4] = { 0, 0, 0, 900 };

        for (k = 0; k < 4; k++)
        {
            const long key = spline_key(&d, leaf[i].name, leaf[i].num, k);
            const int x = g16(&d, key + KEY_AT) - leaf[i].at[0], y = g16(&d, key + KEY_AT + 2) - leaf[i].at[1];

            CHECK((fabs(hypot(x, y) - back[k]) < 1.5) && (abs(x * by[i][1] - y * by[i][0]) < 60) && (x * by[i][0] + y * by[i][1] > 0));
            CHECK((g16(&d, key + KEY_AT + 4) == leaf[i].at[2] + up[k]) && (g16(&d, key) == 13 + k));
            CHECK((g32(&d, key + KEY_OUT + 8) == 0) && (g32(&d, key + KEY_IN) == 0));
        }
    }

    drm_free(&d);

    scenario = "a small door with another path";
    make_lair2(&d, leaf);
    p16(&d, intro_path(&d, "ldoore", 2) + SPLINE_COUNT, 3);
    CHECK(!lair2_doors(&d));
    drm_free(&d);

    for (i = 0; i < LEAVES * 2; i++)
    {
        SmallObject object[LEAVES];

        scenario = "a leaf that is not there, or that has no path";
        memcpy(object, leaf, sizeof(object));
        object[i / 2].num += (i % 2) ? 5 : 0;
        object[i / 2].path = (short)(i % 2);
        make_lair2(&d, object);
        CHECK(!lair2_doors(&d));
        drm_free(&d);
    }
}

/* --- lair4 --- */

#define TURNS           5

/* the leaf's turns: z and w of each key */
static void make_leaf(Drm *d, int keys, const short turn[TURNS][2])
{
    static const Piece4 wall = { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 0, 100 }, { 0, 0, 100 } }, 0, NULL };
    static const SmallObject object = { "lairdr", 0, 1, { 100, 200, 300 }, 1 };
    static const SmallRoom plan = { "lair4", 0, &wall, 1, &object, 1, 0, 0 };
    long turns, list;
    int k;

    small_room(d, &plan);
    turns = ptr(d, ptr(d, find_intro(d, "lairdr", 0) + I_PATH) + 4);
    list = append(d, TURNS * 10);
    p32(d, turns, list);
    p16(d, turns + 4, keys);

    for (k = 0; k < TURNS; k++)
    {
        p16(d, list + k * 10, 7 + k);
        p16(d, list + k * 10 + 6, turn[k][0]);
        p16(d, list + k * 10 + 8, turn[k][1]);
    }
}

static void test_one_side(void)
{
    static const short disc[TURNS][2] = { { 0, -4096 }, { 2500, -3200 }, { -2400, -3300 }, { -2100, -3500 }, { -2450, -3280 } };
    short turn[TURNS][2];
    Drm d;
    long list;
    int k;

    scenario = "lair4's leaf stays outside, where it ends";
    make_leaf(&d, TURNS, disc);
    CHECK(lair4_doors(&d));
    list = ptr(&d, ptr(&d, ptr(&d, find_intro(&d, "lairdr", 0) + I_PATH) + 4));

    for (k = 0; k < TURNS; k++)
    {
        CHECK((g16(&d, list + k * 10) == 7 + k) && (g16(&d, list + k * 10 + 6) == -abs(disc[k][0])) && (g16(&d, list + k * 10 + 8) == disc[k][1]));
    }

    scenario = "a leaf that is right already, or that turns in another way";
    CHECK(!lair4_doors(&d));
    drm_free(&d);
    make_leaf(&d, TURNS - 1, disc);
    CHECK(!lair4_doors(&d));
    drm_free(&d);

    for (k = 1; k < TURNS * 2; k++)
    {
        if (k != TURNS)
        {
            memcpy(turn, disc, sizeof(turn));
            turn[k % TURNS][k / TURNS] = (short)-turn[k % TURNS][k / TURNS];
            make_leaf(&d, TURNS, turn);
            CHECK(!lair4_doors(&d));
            drm_free(&d);
        }
    }

    scenario = "no leaf";
    make_leaf(&d, TURNS, disc);
    p32(&d, find_intro(&d, "lairdr", 0) + I_NUMBER, 3);
    CHECK(!lair4_doors(&d));
    drm_free(&d);
}

/* --- lair9 --- */

enum { DOORS = 3, TILES = 21, WALL_PIECE = DOORS * TILES, MID_KEY = 1, LAST_KEY };

/* the pictures' places are invented. A room has them in the order of EMBLEM_PICTURES */
static const SharedImage emblem[EMBLEM_PICTURES] =
{
    { 0, 0, 0, 0, 16, 63, 16, 250, 16 }, { 0, 0, 16, 0, 16, 63, 32, 250, 16 }, { 0, 0, 80, 63, 16, 63, 48, 250, 16 }, { 0, 0, 96, 63, 16, 63, 64, 250, 16 },
    { 0, 0, 112, 63, 16, 63, 80, 250, 16 }, { 0, 0, 192, 126, 16, 63, 96, 250, 16 }, { 0, 0, 208, 126, 16, 63, 112, 251, 16 }, { 0, 0, 240, 126, 16, 63, 128, 251, 16 }
};

/* the door's angle round the middle, and how far it is turned from that */
static const double angle[DOORS][2] = { { 0.9, 0.07 }, { 2.8, -0.05 }, { 4.9, 0 } };

/* Corner `edge` (0 to 3, from the left as seen from the middle) and `row` (0 to 3) of the door's near or far side */
static void door_corner(int door, int edge, int row, int far, short at[3])
{
    const double out = angle[door][0], face = out + angle[door][1], along = (edge - 1.5) * 640, deep = far ? 80 : -80;

    at[0] = (short)rint(2600 * cos(out) + deep * cos(face) + along * sin(face));
    at[1] = (short)rint(2600 * sin(out) + deep * sin(face) - along * cos(face));
    at[2] = (short)rint(-1718 + row * 639.7);
}

/* tile `n` of a door: nine near ones and nine far ones, a row after the other, then three on the top */
static Piece4 door_tile(int door, int n)
{
    Piece4 p = { { { 0 } }, 0, NULL };
    const int far = n / 9, left = n % 3, row = (n % 9) / 3;
    int c;

    for (c = 0; c < 4; c++)
    {
        const int right = (c == 1) || (c == 2), up = (c >= 2);

        if (far == 2)
        {
            door_corner(door, left + right, 3, up, p.at[c]);
        }
        else
        {
            door_corner(door, left + (far ? !right : right), row + up, far, p.at[c]);
        }
    }

    return p;
}

static void make_chamber(Drm *d)
{
    static Piece4 piece[WALL_PIECE + 1];
    static const SmallObject mover[DOORS] = { { "spldum", 1, 1, { 1, 2, 200 }, 1 }, { "spldum", 2, 2, { 3, 4, 210 }, 1 }, { "spldum", 3, 3, { 5, 6, 220 }, 1 } };
    static const SmallRoom plan = { "lair9", 0, piece, WALL_PIECE + 1, mover, DOORS, DOORS, 0 };
    static const int box[6] = { 0 };
    int i, k;

    for (i = 0; i < WALL_PIECE; i++)
    {
        piece[i] = door_tile(i / TILES, i % TILES);
    }

    piece[WALL_PIECE] = (Piece4){ { { 0, 5000, 0 }, { 100, 5000, 0 }, { 100, 5000, 100 }, { 0, 5000, 100 } }, 0, NULL };
    small_room(d, &plan);
    point_at(d, T(d) + T_MORPHCOLOR, append(d, (WALL_PIECE + 1) * 4 * 2));

    for (i = 0; i < (WALL_PIECE + 1) * 4; i++)       /* 4 of 31 in all colours is no light: only the wall has some */
    {
        put_light(d, i, (int[6]){ 50, 60, 70, 4, (i / 4 == WALL_PIECE) ? 20 : 4, 4 });
    }

    for (i = 0; i < DOORS; i++)
    {
        const long keys = append(d, 3 * KEY_SIZE), path = intro_path(d, "spldum", i + 1);

        put_tree(d, i + 1, i * TILES * 2, TILES * 2, box, 0, i + 1);
        p32(d, path, keys);
        p16(d, path + SPLINE_COUNT, 3);

        for (k = 0; k < 3; k++)
        {
            p16(d, keys + k * KEY_SIZE, 31 + k);
            p16(d, keys + k * KEY_SIZE + KEY_AT + 4, 200 - k * 800);
            p32(d, keys + k * KEY_SIZE + KEY_OUT + 8, -800);
            p32(d, keys + k * KEY_SIZE + KEY_IN + 8, -700);
        }
    }
}

/* The texture entry shows the picture, and corner `c` its texel (u, v) */
static int shows(Drm *d, long face, int c, const SharedImage *picture, int u, int v)
{
    const unsigned char *e = d->body + ptr(d, T(d) + T_TEXSTART) + (g16(d, face + 10) & 0xFFFF);

    return ((e[6] | (e[7] << 8)) == (picture->x + BLOCK_W) / 64) && ((e[2] | (e[3] << 8)) == picture->clutY * 64 + (picture->clutX + BLOCK_W) / 16) &&
        (e[c * 4] == picture->x % 64 * 4 + u * 62) && (e[c * 4 + 1] == picture->y + v * 62);
}

static void test_emblem(void)
{
    static const int half[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } }, number[3][3] = { { 0, 1, 0 }, { 2, 3, 4 }, { 5, 6, 7 } };
    Drm d;
    int i, h, c;

    scenario = "lair9's doors have the emblem on both sides, and the light of the wall";
    make_chamber(&d);
    CHECK(lair9_doors(&d, emblem));

    for (i = 0; i < WALL_PIECE; i++)
    {
        const int n = i % TILES, left = n % 3, row = (n % 9) / 3, far = (n / 9 == 1), top = (n / 9 == 2);

        for (h = 0; h < 2; h++)
        {
            const long face = ptr(&d, T(&d) + T_FACES) + (i * 2 + h) * FACE_SIZE;

            for (c = 0; c < 3; c++)
            {
                const int k = half[h][c], up = (k >= 2), right = far ? ((k == 0) || (k == 3)) : ((k == 1) || (k == 2));
                int light[6];

                CHECK(top ? shows(&d, face, c, &emblem[1], up, right) :
                    shows(&d, face, c, &emblem[number[row][left]], ((row == 0) && (left == 0)) ? right : !right, !up));
                get_light(&d, g16(&d, face + c * 2), light);
                CHECK((light[0] == 50) && (light[4] == 20));
            }
        }
    }

    scenario = "each door sinks under the floor, and leaves the middle key with the whole step";

    for (i = 1; i <= DOORS; i++)
    {
        const long key = spline_key(&d, "spldum", i, 0);
        const int end = 200 + (i - 1) * 10 - 2480;

        CHECK((g16(&d, key + KEY_AT + 4) == 200) && (g16(&d, key + KEY_SIZE + KEY_AT + 4) == -600) && (g16(&d, key + 2 * KEY_SIZE + KEY_AT + 4) == end));
        CHECK((g32(&d, key + KEY_OUT + 8) == -800) && (g32(&d, key + KEY_SIZE + KEY_OUT + 8) == end + 600) && (g32(&d, key + KEY_SIZE + KEY_IN + 8) == -700));
        CHECK((g16(&d, key) == 31) && (g16(&d, key + KEY_SIZE) == 32));
    }

    drm_free(&d);
}

static void test_other_doors(void)
{
    Drm d;
    int i;

    for (i = 0; i < 7; i++)
    {
        static const char *const what[] =
        {
            "no path", "a path with another count of keys", "no such group", "a door with less faces", "a door with more faces", "a door that is wider", "a room with light on its doors"
        };
        long leaves;

        scenario = what[i];
        make_chamber(&d);
        leaves = ptr(&d, find_tree(&d, 2) + TREE_LEAVES);

        switch (i)
        {
        case 0: p32(&d, find_intro(&d, "spldum", 2) + I_NUMBER, 9); break;
        case 1: p16(&d, intro_path(&d, "spldum", 2) + SPLINE_COUNT, 2); break;
        case 2: p16(&d, find_tree(&d, 2) + TREE_ID, 9); break;
        case 3: p16(&d, leaves + LEAF_COUNT, TILES * 2 - 1); break;
        case 4: p16(&d, leaves + LEAF_COUNT, TILES * 2 + 1); break;
        case 5: p16(&d, ptr(&d, T(&d) + T_VERTICES) + TILES * 4 * VERTEX_SIZE, -8000); break;
        case 6:
            for (i = 0; i < WALL_PIECE * 4; i++)
            {
                put_light(&d, i, (int[6]){ 50, 60, 70, 4, 20, 4 });
            }

            i = 6;
            break;
        }

        CHECK(!lair9_doors(&d, emblem));
        drm_free(&d);
    }
}

int main(void)
{
    test_pushed_back();
    test_one_side();
    test_emblem();
    test_other_doors();
    puts("PASS lair doors");

    return 0;
}
