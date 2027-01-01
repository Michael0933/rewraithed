/* uncut_canyon_balcony.c: the wall in the balcony's doorway, the strip of rock that Raziel
 * can climb, and the Turelim. The rooms are invented, with the places of the canyon's corners. */
#include "../common/small_room.h"
#include "../common/image_moves.h"
#include "uncut_routes.h"

#include <math.h>
#include <stdlib.h>

/* The two sides of the doorway are in three rows, and a wall has the stone's picture. The rock is
 * in nine rows of two columns, with the snow at its foot and more rock beside it. */
enum { SIDES, STONE_WALL = SIDES + 6, ROCK, SNOW = ROCK + 18, BESIDE, PIECES };

static const short row[4][3] = { { 3966, 7893, 2561 }, { 3883, 7846, 3201 }, { 3792, 7799, 3841 }, { 3716, 7750, 4481 } };
static const short right_x[4] = { -2749, -2848, -2925, -2999 };
static const short height[10] = { 1281, 641, 1, -638, -1278, -1918, -2558, -3198, -3838, -4316 };

static const Picture stone = { 384, 126, 64, 63, 0, 0, 1, 0 }, rock = { 64, 0, 64, 64, 0, 16, 3, 0 };
static const ImageMove ribs = { 0, 0, 64, 64, 0, 0, 0, 240, 64, 432, 64, 0, 0, 63 };

static void upright(Piece4 *p, int x, int y, int x2, int y2, int z, int z2)
{
    const Piece4 made = { { { (short)x, (short)y, (short)z }, { (short)x2, (short)y2, (short)z }, { (short)x2, (short)y2, (short)z2 }, { (short)x, (short)y, (short)z2 } }, 0, NULL };

    *p = made;
}

static void make_canyon(Drm *d)
{
    static const Piece4 snow = { { { -1640, -17000, -4316 }, { -1310, -17000, -4316 }, { -1310, -16000, -4316 }, { -1640, -16000, -4316 } }, 0, NULL };
    static const SmallObject object[] = { { "raziel", 0, 1, { 0 }, 0 }, { "", 0, 0, { 0 }, 0 } };
    Piece4 piece[PIECES];
    const SmallRoom plan = { "mrlock2", 0, piece, PIECES, object, COUNT(object), 0, 0 };
    int i, k;

    for (i = 0; i < 3; i++)
    {
        upright(&piece[SIDES + i * 2], -5000, -7900, -row[i][0], -row[i][1], row[i][2], row[i + 1][2]);
        upright(&piece[SIDES + i * 2 + 1], right_x[i], -row[i][1], -2000, -7900, row[i][2], row[i + 1][2]);

        for (k = 0; k < 2; k++)         /* the upper corner at the doorway */
        {
            short *at = piece[SIDES + i * 2 + k].at[(k == 0) ? 2 : 3];

            at[0] = (k == 0) ? -row[i + 1][0] : right_x[i + 1];
            at[1] = -row[i + 1][1];
        }
    }

    upright(&piece[STONE_WALL], -7000, -8000, -6360, -8000, 2561, 3201);

    for (i = 0; i < 9; i++)
    {
        upright(&piece[ROCK + i * 2], -1439, -15926, -1439, -16566, height[i + 1], height[i]);
        upright(&piece[ROCK + i * 2 + 1], -1439, -16538, -1439, -17206, height[i + 1], height[i]);
    }

    piece[SNOW] = snow;
    upright(&piece[BESIDE], -1439, -15286, -1439, -15926, -638, 1);
    small_room(d, &plan);
    point_at(d, T(d) + T_MORPHCOLOR, append(d, PIECES * 4 * 2));

    for (i = 0; i < PIECES; i++)
    {
        put_picture(d->body + ptr(d, T(d) + T_TEXSTART) + i * ENTRY_SIZE, (i <= STONE_WALL) ? &stone : &rock, (i <= STONE_WALL) ? 63 : 64);
    }

    for (i = 0; i < PIECES * 4; i++)
    {
        const int light[6] = { 40 + i, 50, 60, 7, 8, 9 };

        put_light(d, i, light);
    }
}

static const unsigned char *entry_of(Drm *d, long face)
{
    return d->body + ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF);
}

static long face_at(Drm *d, long i)
{
    return ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
}

static void test_wall(void)
{
    double area = 0, want = 0;
    Drm d;
    long i;
    int k, c;

    scenario = "a wall fills the doorway, and it is seen from the canyon";
    make_canyon(&d);
    CHECK(canyon_balcony(&d, &ribs) && !d.bad);
    CHECK(g32(&d, T(&d) + T_NUMFACES) == PIECES * 2 + 12);

    for (i = PIECES * 2; i < g32(&d, T(&d) + T_NUMFACES); i++)
    {
        int at[3][3];
        double n[3];
        Tex x;

        for (k = 0; k < 3; k++)
        {
            face_corner(&d, face_at(&d, i), k, at[k]);
            c = (at[k][2] - 2561) / 640;
            CHECK((c >= 0) && (c <= 3) && (at[k][2] == row[c][2]) && (at[k][1] == -row[c][1]) && (at[k][0] >= -row[c][0]) && (at[k][0] <= right_x[c]));
        }

        corners_normal(at, n);
        CHECK(n[1] < 0);
        area += fabs(n[1]) / 2;
        read_tex(entry_of(&d, face_at(&d, i)), &x);
        CHECK((x.x0 == stone.x) && (x.y0 == stone.y) && (x.y1 == stone.y + 62) && (x.clutX == stone.clutX) && (x.clutY == stone.clutY));
        CHECK(!(g16(&d, (long)(entry_of(&d, face_at(&d, i)) - d.body) + 10) & CLIMB));
    }

    for (i = 0; i < 3; i++)
    {
        want += (right_x[i] + row[i][0] + right_x[i + 1] + row[i + 1][0]) / 2.0 * 640;
    }

    CHECK(fabs(area - want) < 1);

    scenario = "the wall's own corners are lit as those beside them";
    CHECK(g32(&d, T(&d) + T_NUMVERTICES) == PIECES * 4 + 4);     /* one in the middle of each row */

    for (i = 0; i < 4; i++)
    {
        int light[6], beside[6], at[3], like = (i == 0) ? 1 : (int)(i - 1) * 8 + 2;      /* the left side's corner in this row */

        get_light(&d, PIECES * 4 + i, light);
        get_light(&d, like, beside);
        CHECK(memcmp(light, beside, sizeof(light)) == 0);

        for (k = 0; k < 3; k++)
        {
            at[k] = g16(&d, ptr(&d, T(&d) + T_VERTICES) + (PIECES * 4 + i) * VERTEX_SIZE + k * 2);
        }

        CHECK((abs(at[0] - (right_x[i] - row[i][0]) / 2) <= 1) && (at[2] == row[i][2]));
    }

    drm_free(&d);
}

static void test_strip(void)
{
    Drm d;
    long i;
    int k;

    scenario = "he can climb the rock from the snow to the ledge, and only there";
    make_canyon(&d);
    CHECK(canyon_balcony(&d, &ribs));

    for (i = 0; i < PIECES * 2; i++)
    {
        const unsigned char *e = entry_of(&d, face_at(&d, i));
        int climbs = (e[10] | (e[11] << 8)) & CLIMB, piece = (int)(i / 2), line = (piece - ROCK) / 2;
        Tex x;

        CHECK((climbs != 0) == ((piece >= ROCK) && (piece < SNOW)));

        if (!climbs)
        {
            continue;
        }

        read_tex(e, &x);
        CHECK((x.x0 == ribs.toX) && (x.x1 == ribs.toX + 15) && (x.clutX == ribs.toClutX) && (x.clutY == ribs.toClutY));

        for (k = 0; k < 3; k++)         /* the picture's rock is outside, and a row has one picture */
        {
            int at[3];

            face_corner(&d, face_at(&d, i), k, at);
            CHECK(e[k * 4] - (ribs.toX & 63) * 4 == (((at[1] == -15926) || (at[1] == -17206)) ? 0 : 63));
            CHECK(e[k * 4 + 1] - ribs.toY == ((at[2] == height[line]) ? 0 : (line == 8) ? 46 : 62));
        }
    }

    drm_free(&d);
}

static void test_guard(void)
{
    static const short want[] = { 9, 0, 1, 1, 3, 0, 2, 1, 3, 0, 10, 2, 7, 0, 8, 0, 14, 1, -10926, -1, 0, 0 };
    Drm d;
    long it, list;
    int i;

    scenario = "a Turelim walks on the balcony, and comes back after his death";
    make_canyon(&d);
    balcony_guard(&d, ptr(&d, T(&d) + T_INTROS) + INTRO_SIZE);
    it = find_intro(&d, "morlock", 1);
    CHECK((it != 0) && !d.bad && (g32(&d, it + I_ID) == 6537) && (g16(&d, it + I_PLACE + 4) == 2561));
    CHECK(memcmp(d.body + ptr(&d, it + I_DATA), want, sizeof(want)) == 0);

    list = ptr(&d, L_PLAN_MARKERS + 4);
    CHECK(g32(&d, L_PLAN_MARKERS) == 2);

    for (i = 0; i < 2; i++)     /* on the floor, away from its edge, and at most 8000 from Raziel at the end of the climb */
    {
        int x = g16(&d, list + i * 8), y = g16(&d, list + i * 8 + 2);

        CHECK((g16(&d, list + i * 8 + 6) == 7 + i) && (g16(&d, list + i * 8 + 4) == 2561));
        CHECK((x > -5200) && (x < -1500) && (y > -9200) && (y < -8650));
        CHECK(((y + 16370) * 30 + abs(x + 930) * 12 + 1223 * 9) / 32 < 7950);       /* MATH3D_LengthXYZ, with a rest for his turn */
    }

    drm_free(&d);
}

/* --- other rooms --- */

static void other_rock(Drm *d) { p16(d, ptr(d, T(d) + T_VERTICES) + ROCK * 4 * VERTEX_SIZE, -2000); }
static void no_stone(Drm *d) { memset(d->body + ptr(d, T(d) + T_TEXSTART), 0, (STONE_WALL + 1) * ENTRY_SIZE); }
static void no_light(Drm *d) { cut_pointer(d, T(d) + T_MORPHCOLOR); }
static void no_entry(Drm *d) { p16(d, face_at(d, ROCK * 2) + F_ENTRY, 0xFFF0); }
static void long_list(Drm *d) { insert(d, ptr(d, T(d) + T_TEXEND), 0x10000 - (PIECES + 20) * ENTRY_SIZE); }
static void other_doorway(Drm *d) { p16(d, ptr(d, T(d) + T_VERTICES) + 1 * VERTEX_SIZE, -4000); }

static void test_refusals(void)
{
    static const struct { const char *what; void (*spoil)(Drm *d); } other[] =
    {
        { "rock of another shape", other_rock }, { "no picture of the stone", no_stone }, { "no light for the spectral realm", no_light },
        { "a doorway somewhere else", other_doorway }, { "a face with a picture that is not in the list", no_entry },
        { "no room for more pictures in the list", long_list }
    };
    Drm d;
    int i;

    for (i = 0; i < COUNT(other); i++)
    {
        scenario = other[i].what;
        make_canyon(&d);
        other[i].spoil(&d);
        CHECK(!canyon_balcony(&d, &ribs));
        drm_free(&d);
    }
}

int main(void)
{
    test_wall();
    test_strip();
    test_guard();
    test_refusals();

    puts("PASS canyon balcony");

    return 0;
}
