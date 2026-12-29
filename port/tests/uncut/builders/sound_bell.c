/* uncut_sound_bell.c: the bell of the prototype's room hangs in the later hall, with the
 * pictures and the light of that hall. Raziel can walk up to it. The rooms are the
 * test's own. Only the places that the builder looks for are the game's. */
#include "../../common/check.h"
#include "../common/small_room.h"
#include "uncut_routes.h"

#include <math.h>

#define X0              -3109       /* the bell's axis */
#define Y0              29531
#define HALL_FLOOR      10955
#define STEP_TOP        11117
#define SIDES           8
#define STEP_SIDES      14          /* those of the real step: a corner is where the picture turns round */
#define MOST_PIECES     260

/* --- the prototype's room --- */

/* A ring of faces round the axis. They look to the left of the way from (r0, z0) to (r1, z1), as seen with the axis on the left. */
typedef struct { const char *name; short r0, z0, r1, z1, picture; } Ring;

static const Ring ring[] =
{
    { "the bell's band", 50, 11226, 72, 11443, BELL_BAND }, { "the bell", 72, 11443, 125, 11990, BELL_BRONZE },
    { "the bowl's floor", 295, 11222, 12, 11222, BELL_SLAB }, { "the bowl's inside", 306, 11290, 299, 11111, BELL_STONE },
    { "the bowl's top", 520, 11211, 306, 11290, BELL_STONE }, { "the bowl's side", 507, 11111, 520, 11211, BELL_MOULDING },
    { "the step's top", 700, 11117, 12, 11117, BELL_STONE }, { "the step's side", 720, 11037, 700, 11117, BELL_MOULDING }, { "the slope", 850, 10958, 720, 11037, BELL_STONE },
    { "the ring's top", 340, 12131, 190, 12131, BELL_STONE }, { "the ring's outside", 370, 11950, 340, 12131, BELL_STONE },
    { "the ring's inside", 190, 12131, 140, 11990, BELL_STONE }, { "the ring's lower side", 140, 11990, 370, 11950, BELL_STONE }
};

/* A leg goes from the ring to a knee, and to the wall. The first one ends at a pillar of the hall, and the others in front of niches. */
static const short leg_way[4] = { 78, 55, 31, 149 };
#define LEG_PIECES      8

static Piece4 bell_piece[MOST_PIECES];
static int bell_pieces, bell_faces;

static void place(short at[3], double way, double r, int z)
{
    at[0] = (short)rint(X0 + r * cos(way));
    at[1] = (short)rint(Y0 + r * sin(way));
    at[2] = (short)z;
}

/* a corner of a leg: 0 ring, 1 knee, 2 wall. `side` is -1 or 1, and `up` 0 or 1 */
static void leg_corner(short at[3], int leg, int joint, int side, int up)
{
    static const short r[3] = { 345, 900, 1270 }, low[3] = { 11955, 11600, 10955 }, high[3] = { 12120, 11760, 11625 };
    double way = leg_way[leg] * M_PI / 180;

    place(at, way, r[joint], up ? high[joint] : low[joint]);
    at[0] = (short)(at[0] - rint(side * 75 * sin(way)));
    at[1] = (short)(at[1] + rint(side * 75 * cos(way)));
}

static Piece4 *next_piece(void)
{
    CHECK(bell_pieces < MOST_PIECES);
    bell_piece[bell_pieces] = (Piece4){ { { 0 } }, 0, NULL };

    return &bell_piece[bell_pieces++];
}

static void make_bell(int sides)
{
    /* round a leg, as seen from the ring: the lower side, one side, the upper one, the other */
    static const signed char round[5][2] = { { -1, 0 }, { 1, 0 }, { 1, 1 }, { -1, 1 }, { -1, 0 } };
    const double phase = (sides == STEP_SIDES) ? 0 : 0.5;
    int i, k, n;

    bell_pieces = 0;

    for (i = 0; i < COUNT(ring); i++)
    {
        for (k = 0; k < sides; k++)
        {
            Piece4 *p = next_piece();
            double a = (k + phase) * 2 * M_PI / sides, b = (k + phase + 1) * 2 * M_PI / sides;

            place(p->at[0], a, ring[i].r0, ring[i].z0);
            place(p->at[1], b, ring[i].r0, ring[i].z0);
            place(p->at[2], b, ring[i].r1, ring[i].z1);
            place(p->at[3], a, ring[i].r1, ring[i].z1);
        }
    }

    for (n = 0; n < COUNT(leg_way) * LEG_PIECES; n++)
    {
        Piece4 *p = next_piece();
        int joint = n / 4 % 2, side = n % 4;

        leg_corner(p->at[0], n / LEG_PIECES, joint + 1, round[side][0], round[side][1]);
        leg_corner(p->at[1], n / LEG_PIECES, joint + 1, round[side + 1][0], round[side + 1][1]);
        leg_corner(p->at[2], n / LEG_PIECES, joint, round[side + 1][0], round[side + 1][1]);
        leg_corner(p->at[3], n / LEG_PIECES, joint, round[side][0], round[side][1]);
    }

    bell_faces = bell_pieces * 2;

    /* the old room: its floor, a pillar whose front is as far from the axis as the legs' ends, and the wall over it */
    *next_piece() = (Piece4){ { { X0 - 600, Y0 - 600, 10951 }, { X0 + 600, Y0 - 600, 10951 }, { X0 + 600, Y0 + 600, 10951 }, { X0 - 600, Y0 + 600, 10951 } }, 0, NULL };
    *next_piece() = (Piece4){ { { X0 + 1255, Y0 - 100, 10955 }, { X0 + 1255, Y0 + 100, 10955 }, { X0 + 1255, Y0 + 100, 11595 }, { X0 + 1255, Y0 - 100, 11595 } }, 0, NULL };
    *next_piece() = (Piece4){ { { X0 + 900, Y0 - 100, 11700 }, { X0 + 900, Y0 + 100, 11700 }, { X0 + 900, Y0 + 100, 12500 }, { X0 + 900, Y0 - 100, 12500 } }, 0, NULL };
}

/* --- the hall --- */

#define TILES           4
enum { DISC_PIECE = TILES * TILES, HALL_WALL, DOORWAY, HALL_PIECES };
static Piece4 hall_piece[HALL_PIECES];

static void make_hall(void)
{
    int i;

    for (i = 0; i < TILES * TILES; i++)
    {
        short x = (short)(X0 - 1400 + i % TILES * 700), y = (short)(Y0 - 1400 + i / TILES * 700);

        hall_piece[i] = (Piece4){ { { x, y, HALL_FLOOR }, { x + 700, y, HALL_FLOOR }, { x + 700, y + 700, HALL_FLOOR }, { x, y + 700, HALL_FLOOR } }, 0, NULL };
    }

    hall_piece[DISC_PIECE] = (Piece4){ { { X0 - 500, Y0 - 100, 11035 }, { X0 + 500, Y0 - 100, 11035 }, { X0 + 400, Y0 + 300, 11035 }, { X0 - 400, Y0 + 300, 11035 } }, 0, NULL };
    hall_piece[HALL_WALL] = (Piece4){ { { X0 - 1400, Y0 + 1400, 10955 }, { X0 + 1400, Y0 + 1400, 10955 }, { X0 + 1400, Y0 + 1400, 12500 }, { X0 - 1400, Y0 + 1400, 12500 } }, 0, NULL };
    /* a doorway has no light. This one is beside the step */
    hall_piece[DOORWAY] = (Piece4){ { { X0 - 1000, Y0 - 100, 10960 }, { X0 - 1000, Y0 + 100, 10960 }, { X0 - 1000, Y0 + 100, 11300 }, { X0 - 1000, Y0 - 100, 11300 } }, 80, "cathy43,79" };
}

static Drm hall, room;

/* the pictures at their new places. No two have a column, a line or a colour table together */
static const ImageMove picture[BELL_PICTURES] =
{
    { .w = 64, .h = 64, .toX = 80, .toY = 10, .toClutX = 32, .toClutY = 201 }, { .w = 64, .h = 64, .toX = 112, .toY = 80, .toClutX = 48, .toClutY = 202 },
    { .w = 64, .h = 64, .toX = 144, .toY = 150, .toClutX = 64, .toClutY = 203 }, { .w = 64, .h = 64, .toX = 176, .toY = 20, .toClutX = 80, .toClutY = 204 },
    { .w = 64, .h = 64, .toX = 208, .toY = 90, .toClutX = 96, .toClutY = 205 }
};

static void make_rooms(int sides)
{
    SmallRoom hall_plan = { "cathy44", 0, hall_piece, HALL_PIECES, NULL, 0, 0, 0 }, plan = { "cathy44", 0, bell_piece, 0, NULL, 0, 0, 0 };
    long v, entries;

    make_bell(sides);
    make_hall();
    plan.pieces = bell_pieces;
    drm_free(&hall);
    drm_free(&room);
    small_room(&hall, &hall_plan);
    small_room(&room, &plan);

    /* room for an entry of each face */
    entries = append(&room, bell_pieces * 2 * ENTRY_SIZE);
    p32(&room, T(&room) + T_TEXSTART, entries);
    p32(&room, T(&room) + T_TEXEND, entries + bell_pieces * 2 * ENTRY_SIZE);

    /* the hall is brighter where x is higher, and blue in the spectral realm. The prototype's room is brighter where y is higher */
    point_at(&hall, T(&hall) + T_MORPHCOLOR, append(&hall, HALL_PIECES * 4 * 2));

    for (v = 0; v < HALL_PIECES * 4; v++)
    {
        int bright = (g16(&hall, ptr(&hall, T(&hall) + T_VERTICES) + v * VERTEX_SIZE) > X0);

        put_light(&hall, v, (v / 4 == DOORWAY) ? (const int[6]){ 0 } : (const int[6]){ bright ? 240 : 40, 20, 10, 2, 4, bright ? 30 : 6 });
    }

    for (v = 0; v < bell_pieces * 4; v++)
    {
        long corner = ptr(&room, T(&room) + T_VERTICES) + v * VERTEX_SIZE;

        memset(room.body + corner + 8, (g16(&room, corner + 2) > Y0) ? 120 : 60, 3);
    }
}

/* --- what has joined --- */

static long faces(void) { return g32(&hall, T(&hall) + T_NUMFACES); }
static long face_at(long i) { return ptr(&hall, T(&hall) + T_FACES) + i * FACE_SIZE; }
static double from_axis(const int at[3]) { return hypot(at[0] - X0, at[1] - Y0); }

/* the hall has it in its first group */
static int in_leaf(long face)
{
    long tree = find_tree(&hall, 0), leaf;
    int found = 0;

    for (leaf = ptr(&hall, tree + 4); leaf < ptr(&hall, tree + 8); leaf += LEAF_SIZE)
    {
        found += (face >= ptr(&hall, leaf + 8)) && (face < ptr(&hall, leaf + 8) + g16(&hall, leaf + 0xC) * FACE_SIZE);
    }

    return found;
}

/* All corners and the direction (its length is twice the area). 1 for a face that joined and is not of the two floors that the builder cuts */
static int shape(long i, int at[3][3], double look[3])
{
    int k, floor = 1, top = 1;

    for (k = 0; k < 3; k++)
    {
        corner(&hall, face_at(i), k, at[k]);
        floor = floor && (at[k][2] == HALL_FLOOR);
        top = top && (at[k][2] == STEP_TOP);
    }

    for (k = 0; k < 3; k++)
    {
        int a = (k + 1) % 3, b = (k + 2) % 3;

        look[k] = (double)(at[1][a] - at[0][a]) * (at[2][b] - at[0][b]) - (double)(at[1][b] - at[0][b]) * (at[2][a] - at[0][a]);
    }

    return (i >= HALL_PIECES * 2) && in_leaf(face_at(i)) && !floor && !top;
}

static void test_shape(void)
{
    int at[3][3], other[3][3], joined = 0, k, n;
    double look[3], there[3];
    long i, j;

    scenario = "the bell comes into the hall, and nothing else of the old room";

    for (i = 0; i < faces(); i++)
    {
        joined += shape(i, at, look);
    }

    CHECK(joined == bell_faces - SIDES * 2);        /* without the step's top, which is cut */
    CHECK(g32(&hall, T(&hall) + T_NUMTREES) == 2);  /* a save has a record of each group */

    scenario = "no gap shows: an edge without a neighbour is under a floor, in a wall, in the ring, or at an end of the bell";

    for (i = 0; i < faces() * 3; i++)
    {
        const int *from = at[i % 3], *to = at[(i + 1) % 3];
        int hidden;

        if (!shape(i / 3, at, look))
        {
            continue;
        }

        for (j = 0, n = 0; j < faces() * 3; j++)
        {
            n += shape(j / 3, other, there) && (memcmp(from, other[(j + 1) % 3], sizeof(other[0])) == 0) && (memcmp(to, other[j % 3], sizeof(other[0])) == 0);
        }

        hidden = ((from[2] <= STEP_TOP) && (to[2] <= STEP_TOP) && ((from[2] < STEP_TOP) == (to[2] < STEP_TOP))) || ((from_axis(from) > 1255) && (from_axis(to) > 1255)) ||
            ((from_axis(from) < 370) && (from_axis(to) < 370) && ((from[2] >= 11940) || (from[2] < 11230)));
        CHECK((n == 1) || ((n == 0) && hidden));
    }

    scenario = "a leg ends behind the pillar's front, and those at a niche go on to its back";

    for (i = 0; i < faces(); i++)
    {
        for (k = 0; (k < 3) && shape(i, at, look); k++)
        {
            double r = from_axis(at[k]), way = atan2(at[k][1] - Y0, at[k][0] - X0) * 180 / M_PI;

            for (n = 0; (n < COUNT(leg_way)) && (fabs(way - leg_way[n]) > 9); n++)
            {
            }

            CHECK((r < 1200) || ((n < COUNT(leg_way)) && ((n == 0) ? ((r > 1275) && (r < 1310)) : (r > 1550))));
        }
    }
}

static void test_way_up(void)
{
    int at[3][3], k, steep = 0, slopes = 0;
    double look[3], out = 0, up = 0;
    long i;

    scenario = "he walks up from the floor to the step without a slide";

    for (i = 0; i < faces(); i++)
    {
        if (shape(i, at, look) && (at[0][2] <= STEP_TOP) && (at[1][2] <= STEP_TOP) && (at[2][2] <= STEP_TOP) && (from_axis(at[0]) > 600) && (from_axis(at[0]) < 1200))
        {
            slopes++;
            steep += (look[2] < 0.71 * sqrt(look[0] * look[0] + look[1] * look[1] + look[2] * look[2]));
        }
    }

    CHECK((slopes == SIDES * 4) && (steep == 0));

    scenario = "the bowl is no higher than what he steps up in a frame of a run";

    for (i = 0; i < faces(); i++)
    {
        for (k = 0; (k < 3) && shape(i, at, look); k++)
        {
            double r = from_axis(at[k]);

            up = ((r > 510) && (r < 525)) ? at[k][2] - STEP_TOP : up;
            out = ((r > 300) && (r < 310) && (at[k][2] > 11250)) ? at[k][2] - STEP_TOP : out;
        }
    }

    CHECK((up > 0) && (up + (out - up) * 100 / (520 - 306) < 128));

    scenario = "no slit is between the bowl's floor and its inside, where he would fall";

    for (i = 0, out = 0, up = 0; i < faces(); i++)
    {
        for (k = 0; (k < 3) && shape(i, at, look); k++)
        {
            out = (at[k][2] == 11222) ? fmax(out, from_axis(at[k])) : out;
            up = ((fabs(from_axis(at[k]) - 299) < 2) && (at[k][2] < 11222)) ? at[k][2] : up;       /* the foot of the inside */
        }
    }

    CHECK((up > 11210) && (out > 300) && (out < 306));
}

/* --- the two floors --- */

/* the area of the faces at that height, and how many of them are over (x, y) */
static double floor_area(int z, int x, int y, int *over)
{
    double area = 0;
    long i;

    for (i = 0, *over = 0; i < faces(); i++)
    {
        int at[3][3], k, in = 1;
        double size;

        for (k = 0; k < 3; k++)
        {
            corner(&hall, face_at(i), k, at[k]);
        }

        if (!in_leaf(face_at(i)) || (at[0][2] != z) || (at[1][2] != z) || (at[2][2] != z))
        {
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            const int *a = at[k], *b = at[(k + 1) % 3];

            in = in && ((double)(b[0] - a[0]) * (y - a[1]) - (double)(b[1] - a[1]) * (x - a[0]) >= 0);
        }

        size = ((double)(at[1][0] - at[0][0]) * (at[2][1] - at[0][1]) - (double)(at[1][1] - at[0][1]) * (at[2][0] - at[0][0])) / 2;
        area += size;
        *over += in && (size > 0);      /* a cut through a corner leaves a face without a size */
    }

    return area;
}

static double octagon(double r) { return SIDES / 2.0 * r * r * sin(2 * M_PI / SIDES); }

static void test_floors(void)
{
    int over;
    double left = floor_area(HALL_FLOOR, X0 + 200, Y0 + 90, &over);

    scenario = "the hall's floor ends at the step, and the rest of it is there";
    CHECK(over == 0);
    CHECK((left < 2800.0 * 2800 - octagon(930)) && (left > 2800.0 * 2800 - octagon(980)));
    floor_area(HALL_FLOOR, X0 - 1300, Y0 + 1210, &over);
    CHECK(over == 1);

    scenario = "the hall's low disc is gone";
    CHECK(floor_area(11035, 0, 0, &over) == 0);

    scenario = "the step's top ends at the bowl, so he does not walk on under it";
    left = floor_area(STEP_TOP, X0 + 300, Y0 + 40, &over);
    CHECK(over == 0);
    CHECK((left < octagon(701) - octagon(490)) && (left > octagon(699) - octagon(512)));
    floor_area(STEP_TOP, X0 + 600, Y0 + 40, &over);
    CHECK(over == 1);
}

/* --- pictures and light --- */

static void test_look(void)
{
    int at[3][3], k, n, shown[BELL_PICTURES] = { 0 }, bright = 0, dark = 0, lit = 0, shaded = 0;
    double look[3];
    long i;

    for (i = 0; i < faces(); i++)
    {
        const unsigned char *entry = hall.body + ptr(&hall, T(&hall) + T_TEXSTART) + (g16(&hall, face_at(i) + 10) & 0xFFFF);
        double r, z;
        int is;
        Tex t;

        if (!shape(i, at, look))
        {
            continue;
        }

        scenario = "each part shows its own picture, and nothing beside it";
        read_tex(entry, &t);

        for (n = 0; (n < BELL_PICTURES) && ((t.clutX != picture[n].toClutX) || (t.clutY != picture[n].toClutY)); n++)
        {
        }

        CHECK((n < BELL_PICTURES) && (t.x0 >= picture[n].toX) && (t.x1 < picture[n].toX + 16) && (t.y0 >= picture[n].toY) && (t.y1 < picture[n].toY + 63) && (t.x1 + t.y1 > t.x0 + t.y0));
        shown[n]++;
        r = fmax(fmax(from_axis(at[0]), from_axis(at[1])), from_axis(at[2]));
        z = (at[0][2] + at[1][2] + at[2][2]) / 3.0;
        is = (r < 130) ? ((z < 11443) ? BELL_BAND : BELL_BRONZE) : (z == 11222) ? BELL_SLAB :
            (((r < 530) && (r > 500) && (fabs(look[2]) < 1 + 0.3 * hypot(look[0], look[1])) && (z < 11300)) || ((r < 830) && (z > 11037) && (z < STEP_TOP))) ? BELL_MOULDING : BELL_STONE;
        CHECK(n == is);

        for (k = 0; k < 3; k++)
        {
            int light[6];

            scenario = "it has light in both realms, of the hall's colour, and is never white";
            get_light(&hall, g16(&hall, face_at(i) + k * 2) & 0xFFFF, light);
            CHECK((light[0] > light[1]) && (light[0] >= 40 * 0.7) && (light[0] <= 170) && (light[5] >= light[3]) && (light[5] > 0) && (light[5] <= 21));

            if (at[k][2] == STEP_TOP - 80)
            {
                bright = (at[k][0] > X0 + 600) ? light[0] : bright;
                dark = (at[k][0] < X0 - 600) ? light[0] : dark;
            }


            if ((at[k][2] == 12131) && (from_axis(at[k]) > 300) && (at[k][0] > X0 + 200))
            {
                lit = (at[k][1] > Y0) ? light[0] : lit;
                shaded = (at[k][1] < Y0) ? light[0] : shaded;
            }
        }
    }

    for (n = 0; n < BELL_PICTURES; n++)
    {
        CHECK(shown[n] >= SIDES * 2);
    }

    scenario = "it is brighter where the hall is";
    CHECK((dark > 0) && (bright > dark * 3 / 2));

    scenario = "February's shading shows on it";
    CHECK((shaded > 0) && (lit > shaded * 5 / 4));
}

/* The picture round the axis goes on from face to face: two faces that meet have the same column and row at their common corners. */
static void test_seams(void)
{
    int at[3][3], other[3][3], k, c, seams = 0;
    double look[3], there[3];
    long i, j;

    scenario = "no seam is in the picture of the bell";

    for (i = 0; i < faces(); i++)
    {
        const unsigned char *one = hall.body + ptr(&hall, T(&hall) + T_TEXSTART) + (g16(&hall, face_at(i) + 10) & 0xFFFF);

        if (!shape(i, at, look) || (from_axis(at[0]) > 130))
        {
            continue;
        }

        for (j = 0; j < faces(); j++)
        {
            const unsigned char *two = hall.body + ptr(&hall, T(&hall) + T_TEXSTART) + (g16(&hall, face_at(j) + 10) & 0xFFFF);

            for (k = 0; shape(j, other, there) && (memcmp(one + 2, two + 2, 2) == 0) && (k < 9); k++)
            {
                c = (memcmp(at[k / 3], other[k % 3], sizeof(at[0])) == 0);
                seams += c && ((one[k / 3 * 4] != two[k % 3 * 4]) || (one[k / 3 * 4 + 1] != two[k % 3 * 4 + 1]));
            }
        }
    }

    CHECK(seams == 0);
}

/* The step has as many sides as the picture turns round: each shows it whole. */
static void test_sides(void)
{
    int at[3][3], sides = 0;
    double look[3];
    long i;

    scenario = "each side of the step shows the whole picture";
    make_rooms(STEP_SIDES);
    CHECK(sound_bell(&hall, &room, picture));

    for (i = 0; i < faces(); i++)
    {
        const unsigned char *e = hall.body + ptr(&hall, T(&hall) + T_TEXSTART) + (g16(&hall, face_at(i) + 10) & 0xFFFF);

        if (shape(i, at, look) && (from_axis(at[0]) > 600) && (from_axis(at[0]) < 900) && (fmin(fmin(at[0][2], at[1][2]), at[2][2]) == STEP_TOP - 80))
        {
            sides++;
            CHECK(fmax(fmax(e[0], e[4]), e[8]) - fmin(fmin(e[0], e[4]), e[8]) >= 61);
        }
    }

    CHECK(sides == STEP_SIDES * 2);
}

/* --- rooms that are not as expected --- */

/* the pieces from `first` on are far away */
static void lose(Drm *d, int first, int pieces)
{
    long v = ptr(d, T(d) + T_VERTICES) + first * 4 * VERTEX_SIZE;
    int i;

    for (i = 0; i < pieces * 4; i++)
    {
        p16(d, v + i * VERTEX_SIZE, 20000);
    }
}

static void no_disc(void) { lose(&hall, DISC_PIECE, 1); }
static void no_floor(void) { p16(&hall, find_tree(&hall, 0) + 0x1A, 9); }
static void no_group(void) { p16(&room, find_tree(&room, 0) + 0x1A, 9); }
static void other_pictures(void) { p32(&room, T(&room) + T_TEXSTART, ptr(&room, T(&room) + T_VERTICES)); }
static void few_entries(void) { p32(&room, T(&room) + T_TEXEND, ptr(&room, T(&room) + T_TEXSTART) + 20 * ENTRY_SIZE); }

static void test_refusals(void)
{
    static const struct { const char *name; void (*spoil)(void); } row[] =
    {
        { "a hall without the low disc", no_disc }, { "a hall without its first group", no_floor }, { "an old room without its first group", no_group }, { "an old room with too few pictures", few_entries }, { "an old room whose pictures lie over its shape", other_pictures }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        make_rooms(SIDES);
        row[i].spoil();
        CHECK(!sound_bell(&hall, &room, picture));
    }

    for (i = 0; i <= COUNT(ring); i++)
    {
        scenario = (i < COUNT(ring)) ? ring[i].name : "the legs";        /* it is missing */
        make_rooms(SIDES);
        lose(&room, i * SIDES, (i < COUNT(ring)) ? SIDES : COUNT(leg_way) * LEG_PIECES);
        CHECK(!sound_bell(&hall, &room, picture));
    }

    scenario = "a step with more corners than a hole can have";
    make_rooms(OUTLINE_CORNERS + 1);
    CHECK(!sound_bell(&hall, &room, picture));
}

int main(void)
{
    scenario = "the bell joins the hall";
    make_rooms(SIDES);
    CHECK(sound_bell(&hall, &room, picture) && !hall.bad && !room.bad);
    test_shape();
    test_way_up();
    test_floors();
    test_look();
    test_seams();
    test_sides();
    test_refusals();
    drm_free(&hall);
    drm_free(&room);
    puts("PASS sound bell");

    return 0;
}
