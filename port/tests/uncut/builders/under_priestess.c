/* uncut_under_priestess.c: the way behind the Priestess' hall. The rooms are the test's own. Only the places that the
 * builder looks for are the game's. The game's loader then reads undrct25, and its event code (EVENT.c) runs the script of the
 * new door. The test includes the builder, for its tables. Only the real rooms can show which value of TFace.sortPush is
 * best. Here each face has the right one of them. */
#include "../../../src/uncut/uncut_under_priestess.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"
#define FILES           UNDERCITY_FILES
#define moves           pictures
#include "../common/way_rooms.h"
#define level           image_level     /* a function there, and the rooms here */
#include "../common/level_image.h"
#undef level
#include "../common/room_sounds.h"

/* --- the rooms --- */

enum { CELL_PIECES = 6, GATE_PIECES = 3, DOOR_PIECES = 2, UPPER = 4, STONE_PIECES = 3 };
enum { STONES = COUNT(cell) * CELL_PIECES + GATE_PIECES, GROUND = STONES + STONE_PIECES * COUNT(upper_door), HALL_PIECES = GROUND + COUNT(cell) * DOOR_PIECES + COUNT(upper_door) * UPPER + 1 };
enum { CELL_FLOOR, CELL_LEFT, CELL_RIGHT, CELL_CEILING, CELL_OVER, CELL_DEEP };         /* the pieces of a cell */
enum { OVER_GATE = COUNT(cell) * CELL_PIECES, ABOVE_TORCH, BESIDE_GATE };
#define ARCH_WIDE       500
#define ARCH_HIGH       1170
#define ARCH_NEAR       150     /* the hall's wall is so far before a door */
#define ARCH_FAR        (-450)

static Piece4 hall_piece[HALL_PIECES];

/* `side` to the right of the cell's middle and `out` before its door */
static void put_point(short to[3], const Doorway *w, double side, double out, int z)
{
    const double length = sqrt(w->dx * w->dx + w->dy * w->dy);

    to[0] = (short)lrint(w->x + (w->dx * out - w->dy * side) / length);
    to[1] = (short)lrint(w->y + (w->dy * out + w->dx * side) / length);
    to[2] = (short)z;
}

static void put_piece(Piece4 *p, const Doorway *w, const double at[4][3])
{
    int k;

    for (k = 0; k < 4; k++)
    {
        put_point(p->at[k], w, at[k][0], at[k][1], (int)at[k][2]);
    }
}

#define LEVEL_AT(from, to, z)   { { -ARCH_WIDE, from, z }, { ARCH_WIDE, from, z }, { ARCH_WIDE, to, z }, { -ARCH_WIDE, to, z } }
#define ACROSS(out, low, high)  { { -ARCH_WIDE, out, low }, { ARCH_WIDE, out, low }, { ARCH_WIDE, out, high }, { -ARCH_WIDE, out, high } }
#define ALONG(side)             { { side, ARCH_NEAR, 0 }, { side, ARCH_FAR, 0 }, { side, ARCH_FAR, ARCH_HIGH }, { side, ARCH_NEAR, ARCH_HIGH } }

static void plan_hall(void)
{
    static const double part[CELL_PIECES][4][3] =
    {
        [CELL_FLOOR] = LEVEL_AT(ARCH_NEAR, ARCH_FAR, 0), [CELL_CEILING] = LEVEL_AT(ARCH_NEAR, ARCH_FAR, ARCH_HIGH),
        [CELL_LEFT] = ALONG(-ARCH_WIDE), [CELL_RIGHT] = ALONG(ARCH_WIDE),
        [CELL_OVER] = ACROSS(ARCH_NEAR, ARCH_HIGH, 1800), [CELL_DEEP] = LEVEL_AT(ARCH_FAR, -800, 0)
    };
    static const double leaf[DOOR_PIECES][4][3] = { ACROSS(0, 0, ARCH_HIGH), ACROSS(-220, 0, ARCH_HIGH) };
    static const Piece4 gate[GATE_PIECES + 1] =
    {
        { UPRIGHT(3700, 2769, 3700, 4049, 1280, 1920), 0, NULL }, { UPRIGHT(3700, 4049, 3700, 4689, 640, 1280), 0, NULL }, { UPRIGHT(3700, 4369, 3700, 4689, 0, 640), 0, NULL },
        { UPRIGHT(3723, 2449, 3723, 4369, 1269, 2669), 0, NULL }
    };
    Piece4 *next = hall_piece;
    int i, k, x, z;

    for (i = 0; i < COUNT(cell); i++)
    {
        for (k = 0; k < CELL_PIECES; k++)
        {
            put_piece(next++, &cell[i], part[k]);
        }
    }

    for (k = 0; k < GATE_PIECES; k++)
    {
        *next++ = gate[k];
    }

    /* the wall round each side of the upper doors: over it, beside that, and beside the door */
    for (i = 0; i < COUNT(upper_door); i++)
    {
        const Side *s = &upper_door[i];

        for (k = 0; k < STONE_PIECES; k++, next++)
        {
            for (z = 0; z < 4; z++)
            {
                const int right = (z == 1) || (z == 2), left = (k == 0) ? -s->half : s->half;

                next->at[z][s->along] = (short)(s->middle + (right ? left + ((k == 0) ? 2 * s->half : 300) : left));
                next->at[z][!s->along] = s->at;
                next->at[z][2] = (short)(s->floor + ((k < 2) ? 1280 : 0) + (z > 1) * 640);
            }
        }
    }

    for (i = 0; i < COUNT(cell); i++)
    {
        for (k = 0; k < DOOR_PIECES; k++)
        {
            put_piece(next++, &cell[i], leaf[k]);
        }
    }

    /* the upper doors: two squares by two on each side */
    for (i = 0; i < COUNT(upper_door); i++)
    {
        const Side *s = &upper_door[i];

        for (k = 0; k < UPPER; k++, next++)
        {
            for (z = 0; z < 4; z++)
            {
                x = s->middle + ((k & 1) - 1 + ((z == 1) || (z == 2))) * s->half;
                next->at[z][s->along] = (short)x;
                next->at[z][!s->along] = s->at;
                next->at[z][2] = (short)(s->floor + ((k >> 1) + (z > 1)) * 640);
            }
        }
    }

    *next = gate[GATE_PIECES];
}

/* Two walls beside each other, a floor of two squares by two, and a ceiling. Then the fronts of a high and a low step, a low
 * wall, and a sloped floor. The last piece has a finished picture */
enum { STAIR_WALL, STAIR_FLOOR = STAIR_WALL + 2, STAIR_CEILING = STAIR_FLOOR + 4, HIGH_STEP, LOW_STEP, LOW_WALL, SLOPE, FINISHED, STAIR_PIECES };
#define TILE4(x, y, z)  QUAD(x, y, z, (x) + 640, y, z, (x) + 640, (y) + 640, z, x, (y) + 640, z)
#define STAIR(z) \
    { UPRIGHT(0, 0, 640, 0, z, (z) + 640), 0, NULL }, { UPRIGHT(640, 0, 1280, 0, z, (z) + 640), 0, NULL }, \
    TILE4(0, 0, z), TILE4(640, 0, z), TILE4(0, 640, z), TILE4(640, 640, z), \
    QUAD(0, 640, (z) + 640, 640, 640, (z) + 640, 640, 0, (z) + 640, 0, 0, (z) + 640), \
    { UPRIGHT(5000, 0, 5640, 0, z, (z) + 160), 0, NULL }, { UPRIGHT(5000, 900, 5640, 900, z, (z) + 40), 0, NULL }, \
    { UPRIGHT(5000, 1800, 5640, 1800, z, (z) + 200), 0, NULL }, \
    QUAD(7000, 0, z, 7640, 0, z, 7640, 640, (z) + 100, 7000, 640, (z) + 100), \
    TILE4(3000, 3000, z)
static const Piece4 stairs_piece[] = { STAIR(0) };

/* the same in undrct25, and the arch behind it. The room ends at the doorway */
#define ARCH_LEFT       6295
#define ARCH_RIGHT      7575
#define DOORWAY         2203
#define ARCH_START      1566
enum { ARCH_FLOOR = STAIR_PIECES, ARCH_JAMB, ARCH_CEILING = ARCH_JAMB + 2, LAST_PIECES };
static const Piece4 last_piece[] =
{
    STAIR(3000),
    QUAD(ARCH_LEFT, ARCH_START, 0, ARCH_RIGHT, ARCH_START, 0, ARCH_RIGHT, DOORWAY, 0, ARCH_LEFT, DOORWAY, 0),
    { UPRIGHT(ARCH_LEFT, ARCH_START, ARCH_LEFT, DOORWAY, 0, 1278), 0, NULL }, { UPRIGHT(ARCH_RIGHT, DOORWAY, ARCH_RIGHT, ARCH_START, 0, 1278), 0, NULL },
    QUAD(ARCH_LEFT, DOORWAY, 1278, ARCH_RIGHT, DOORWAY, 1278, ARCH_RIGHT, ARCH_START, 1278, ARCH_LEFT, ARCH_START, 1278)
};
static const SmallObject last_object[] = { { "campath", 2, 839, { 0, 0, 0 }, 1 } };
static const SmallObject donor_object[] = { { "raziel", 0, 564, { 0, 0, 0 }, 0 } };

/* only a place for the pieces */
#define TILES4(y)       FLOOR(0, y, 0), FLOOR(200, y, 0), FLOOR(400, y, 0), FLOOR(600, y, 0)
static const Piece4 scratch_piece[] =
{
    TILES4(0), TILES4(200), TILES4(400), TILES4(600), TILES4(800), TILES4(1000), TILES4(1200), TILES4(1400), TILES4(1600), TILES4(1800)
};

enum { HALL_GROUPS = 10 };
static const SmallRoom plan[FILES] =
{
    [UNDRCT17] = { "undrct17", 0, hall_piece, HALL_PIECES, NULL, 0, HALL_GROUPS, 0 },
    [UNDRCT24] = { "undrct24", 0, stairs_piece, COUNT(stairs_piece), NULL, 0, 2, 0 },
    [UNDRCT25] = { "undrct25", 0, last_piece, COUNT(last_piece), last_object, COUNT(last_object), DOOR_GROUP - 2, 0 },
    [HUBA4] = { "huba4", 0, scratch_piece, 1, donor_object, COUNT(donor_object), 0, 0 },
    [FEB_UNDRCT22] = { "scratch", 0, scratch_piece, COUNT(scratch_piece), NULL, 0, 0, 0 }
};
static Route rooms;             /* only which files are levels */

enum { DOOR_SFX = 61, MARKER_THERE = 77 };

/* the faces of the last pieces become the groups of the hall */
static void group_hall(void)
{
    static const int box[6];
    Drm *d = &level[UNDRCT17];
    int i, first = GROUND;

    p16(d, ptr(d, ptr(d, T(d) + T_TREES)) + LEAF_COUNT, GROUND * 2);

    for (i = 0; i < COUNT(cell); i++, first += DOOR_PIECES)
    {
        put_tree(d, 1 + i, first * 2, DOOR_PIECES * 2, box, 0, 1 + i);
    }

    for (i = 7; i <= 8; i++, first += 2 * UPPER)
    {
        put_tree(d, i, first * 2, 2 * UPPER * 2, box, 0, i);
    }

    put_tree(d, 9, first * 2, 2, box, 0, 9);
}

/* The source pictures: each has one colour of its own */
static void paint_pictures(void)
{
    int i, k;

    for (i = 0; (i < COUNT(pictures)) && (pictures[i].rooms != 0); i++)
    {
        const ImageMove *m = &pictures[i];
        unsigned short *block = (unsigned short *)(room[(m->of == HALL) ? UNDRCT17 : CITY9].image + CRM_HEADER);

        for (k = 0; k < 16 * m->h; k++)
        {
            block[(m->y + k / 16) * BLOCK_W + m->x + k % 16] = (unsigned short)(i * 0x1111);
        }

        block[m->clutY * BLOCK_W + m->clutX + i] = (unsigned short)colour_of(i);
    }

    /* undrct25's block has the Citadel's plaster already */
    copy_rect((unsigned short *)(room[UNDRCT25].image + CRM_HEADER), 32, 64, (unsigned short *)(room[CITY9].image + CRM_HEADER), 32, 64, 16, 64);
    copy_rect((unsigned short *)(room[UNDRCT25].image + CRM_HEADER), 288, 255, (unsigned short *)(room[CITY9].image + CRM_HEADER), 288, 255, 16, 1);
}

static void paint_filler(int file, int pieces)
{
    static const Picture plain = { 112, 0, 64, 63, 0, 112, 255, 0 }, other = { 0, 0, 64, 64, 0, 16, 250, 0 };
    int i;

    for (i = 0; i < pieces; i++)
    {
        put_picture(entry_at(&level[file], i), (i == FINISHED) ? &other : &plain, 63);
    }
}

static void make_rooms(void)
{
    static const long marker[] = { MARKER_THERE };
    static const short starts[] = { DO, SOUND(0, 3, ATTR_START), END, DONE };
    Drm *d = &level[HUBA4];
    int i;

    for (i = 0; i < FILES; i++)
    {
        rooms.file[i].parts = NEW_LEVEL;
    }

    free_sounds();
    plan_hall();
    empty_rooms(&rooms);
    group_hall();
    paint_pictures();
    paint_filler(UNDRCT24, COUNT(stairs_piece));
    paint_filler(UNDRCT25, COUNT(last_piece));
    give_loaded_signal(UNDRCT25);
    give_sounds(HUBA4, marker, 1, DOOR_SFX, 4);
    event_object(d, add_event(d, -1), EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), MARKER_THERE);
    add_action(d, find_event(d, -1), NULL, 0, starts, COUNT(starts), NULL);
}

static const char *build_way(void) { return under_priestess(level, room, sounds, &level[FEB_UNDRCT22]); }

static const char *make_way(void)
{
    make_rooms();

    return build_way();
}

/* --- faces --- */

static long face_at_place(Drm *d, int group, int i)
{
    long face[GROUP_FACES * 4];

    CHECK(i < list_group_faces(d, group, face, COUNT(face)));

    return ptr(d, T(d) + T_FACES) + face[i] * FACE_SIZE;
}

static int faces_of(Drm *d, int group)
{
    long face[GROUP_FACES * 4];

    return list_group_faces(d, group, face, COUNT(face));
}

static void corners_of(Drm *d, long face, int at[3][3])
{
    int k;

    for (k = 0; k < 3; k++)
    {
        corner(d, face, k, at[k]);
    }
}

static double area_of(Drm *d, long face)
{
    int at[3][3];
    double n[3];

    corners_of(d, face, at);
    corners_normal(at, n);

    return sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) / 2;
}

/* the picture (of the table) that the face shows in the block of `file`, or -1 */
static int shown(Drm *d, long face, int file)
{
    const int colour = colour_at(entry_of_face(d, face), (const unsigned short *)(room[file].image + CRM_HEADER), 0, 0);
    int i;

    for (i = 0; (i < COUNT(pictures)) && (colour_of(i) != colour); i++)
    {
    }

    return (i < COUNT(pictures)) ? i : -1;
}

/* --- the hall --- */

static void test_cells(void)
{
    Drm *d = &level[UNDRCT17];
    int c, i, k;

    CHECK(make_way() == NULL);

    for (c = 0; c < COUNT(cell); c++)
    {
        const Doorway *w = &cell[c];
        const double length = sqrt(w->dx * w->dx + w->dy * w->dy);
        double before = 0, behind = 0;
        int push = push_of(d, face_at_place(d, w->group, 0));

        scenario = "a cell's door is drawn earlier than its place says, and all of it alike";
        CHECK((push > 0) && (faces_of(d, w->group) == 2 * DOOR_PIECES));

        for (i = 0; i < faces_of(d, w->group); i++)
        {
            CHECK(push_of(d, face_at_place(d, w->group, i)) == push);
        }

        for (i = 0; i < faces_of(d, 0); i++)
        {
            const long face = face_at_place(d, 0, i);
            double out[3], side, least, most;
            int at[3][3], in = 1;

            corners_of(d, face, at);

            for (k = 0; k < 3; k++)
            {
                out[k] = ((at[k][0] - w->x) * w->dx + (at[k][1] - w->y) * w->dy) / length;
                side = ((at[k][1] - w->y) * w->dx - (at[k][0] - w->x) * w->dy) / length;
                in = in && (fabs(side) < ARCH_WIDE + 2) && (out[k] > -1200) && (out[k] < ARCH_NEAR + 2) && (at[k][2] <= 1800);
            }

            if (!in)
            {
                continue;
            }

            least = MIN(out[0], MIN(out[1], out[2]));
            most = MAX(out[0], MAX(out[1], out[2]));

            if ((least > -2) && (most > 2))
            {
                scenario = "what is before a door keeps its order: it covers the door that goes up behind it";
                CHECK(push_of(d, face) == 0);
                before += area_of(d, face);
            }
            else if (least > ARCH_FAR - 2)
            {
                scenario = "the arch is divided where the door's front is, and what is behind that does not cover the door";
                CHECK((most < 2) && (push_of(d, face) >= push));
                behind += area_of(d, face);
            }
            else
            {
                scenario = "the cell behind the arch keeps its order";
                CHECK(push_of(d, face) == 0);
            }
        }

        scenario = "the divided arch has no hole";         /* corners are whole numbers, which is 0.5 % at 45 degrees. A half of the smallest piece is 75,000 */
        CHECK(fabs(behind - (2 * 2 * ARCH_WIDE + 2 * ARCH_HIGH) * -ARCH_FAR) < 12000);
        CHECK(fabs(before - (2 * 2 * ARCH_WIDE + 2 * ARCH_HIGH) * ARCH_NEAR - 2 * ARCH_WIDE * (1800 - ARCH_HIGH)) < 12000);
    }
}

static void test_gate(void)
{
    Drm *d = &level[UNDRCT17];

    scenario = "the wall over the gate's arch covers the raised gate, which stands just behind it";
    CHECK(make_way() == NULL);
    CHECK((push_of(d, face_of(d, &hall_piece[OVER_GATE], 0)) < 0) && (push_of(d, face_of(d, &hall_piece[ABOVE_TORCH], 1)) < 0));

    scenario = "the gate and the wall beside it keep their order";
    CHECK((push_of(d, face_at_place(d, 9, 0)) == 0) && (push_of(d, face_of(d, &hall_piece[BESIDE_GATE], 0)) == 0));

    scenario = "that wall keeps its corners: the light of the torches is for them";
    CHECK((g16(d, face_of(d, &hall_piece[OVER_GATE], 0)) == OVER_GATE * 4) && (g16(d, face_of(d, &hall_piece[ABOVE_TORCH], 1) + 2) == ABOVE_TORCH * 4 + 2));
}

/* The face of a carved door. `middle` and `half` are along x or y (`along`). `floor` is its lowest place */
static void check_carved(Drm *d, long face, int along, int middle, int half, int floor, int file)
{
    const unsigned char *e = entry_of_face(d, face);
    int at[3][3], k, low, base, top;

    corners_of(d, face, at);
    low = MIN(at[0][2], MIN(at[1][2], at[2][2])) < floor + 640;
    base = floor + (low ? 0 : 640);
    top = (file == UNDRCT17) ? pictures[!low].y : pictures[!low].toY;
    CHECK(shown(d, face, file) == (low ? CARVED_LOW : CARVED_HIGH));

    for (k = 0; k < 3; k++)
    {
        const int away = abs(at[k][along] - middle);

        CHECK((away <= half) && (abs((e[k * 4] & 63) - 63 + away * 63 / half) <= 1));      /* the picture's right edge is at the middle, on both halves */
        CHECK(abs(e[k * 4 + 1] - top - 62 + (at[k][2] - base) * 62 / 640) <= 1);
    }
}

static void test_upper_doors(void)
{
    /* `at`: 40 behind the wall, which is at 1748, 2130, 1780 and 2167 */
    static const struct { int group, along, at, middle, half; } side[] = { { 7, 0, 1788, 4762, 676 }, { 7, 0, 2090, 4979, 640 }, { 8, 1, 1820, -1069, 640 }, { 8, 1, 2127, -864, 688 } };
    Drm *d = &level[UNDRCT17];
    int s, i, found;

    scenario = "both sides of the upper doors show the cells' door, mirrored at the middle";
    CHECK(make_way() == NULL);

    for (s = 0; s < COUNT(side); s++)
    {
        for (i = 0, found = 0; i < faces_of(d, side[s].group); i++)
        {
            const long face = face_at_place(d, side[s].group, i);
            int at[3][3];

            corners_of(d, face, at);

            if (at[0][!side[s].along] == side[s].at)
            {
                /* the hall keeps these two pictures where they are */
                const unsigned char *e = entry_of_face(d, face);
                const int low = MIN(at[0][2], MIN(at[1][2], at[2][2])) == 3200, page = e[6] | (e[7] << 8);

                CHECK(colour_at(e, (const unsigned short *)(room[UNDRCT17].image + CRM_HEADER), 0, 0) == colour_of(low ? CARVED_LOW : CARVED_HIGH));
                CHECK((page & 0x1F) * 64 - BLOCK_W == ((low ? 112 : 96) & ~63));
                check_carved(d, face, side[s].along, side[s].middle, side[s].half, 3200, UNDRCT17);
                found++;
            }
        }

        CHECK(found == 2 * UPPER);
    }

    scenario = "the wall over an upper door covers the door that goes up behind it";

    for (s = 0; s < COUNT(side); s++)
    {
        for (i = 0; i < 2; i++)
        {
            const Piece4 *stone = &hall_piece[STONES + s * STONE_PIECES];

            CHECK(push_of(d, face_of(d, &stone[0], i)) < 0);
            CHECK((push_of(d, face_of(d, &stone[1], i)) == 0) && (push_of(d, face_of(d, &stone[2], i)) == 0));
        }

        for (i = 0; i < faces_of(d, side[s].group); i++)
        {
            CHECK(push_of(d, face_at_place(d, side[s].group, i)) == 0);
        }
    }
}

/* --- the stairs --- */

static void test_stairs(void)
{
    /* `not_in`: nobody sees the ceiling from there, and the block has no place for it */
    static const struct { int file; const Piece4 *piece; int not_in; } stair[] = { { UNDRCT24, stairs_piece, CITY9 }, { UNDRCT25, last_piece, UNDRCT24 } };
    enum { BRICK = CARVED_HIGH + 1, SLAB, SECOND_SLAB, THIRD_SLAB, PLASTER };
    int s, i, k, half;

    CHECK(make_way() == NULL);

    for (s = 0; s < COUNT(stair); s++)
    {
        Drm *d = &level[stair[s].file];
        int seen[COUNT(pictures)] = { 0 };

        for (i = 0; i < STAIR_PIECES; i++)
        {
            for (half = 0; half < 2; half++)
            {
                const long face = face_of(d, &stair[s].piece[i], half);
                const int picture = shown(d, face, stair[s].file);
                const unsigned char *e = entry_of_face(d, face);

                if (i == FINISHED)
                {
                    scenario = "a finished picture stays";
                    CHECK((picture == -1) && (((e[2] | (e[3] << 8)) >> 6) == 250));
                    continue;
                }

                scenario = "the stairs have bricks, slabs and plaster, in the block of each room that shows them";
                CHECK(((i < STAIR_FLOOR) || (i == LOW_WALL)) ? (picture == BRICK) : (i == STAIR_CEILING) ? (picture == PLASTER) : (picture >= SLAB) && (picture <= THIRD_SLAB));
                seen[picture] += (i >= STAIR_FLOOR) && (i < STAIR_CEILING);

                for (k = 0; k < FILES; k++)
                {
                    const int beside = (k == UNDRCT24) || (k == UNDRCT25) || (k == ((stair[s].file == UNDRCT24) ? UNDRCT17 : CITY9));

                    CHECK(!beside || ((picture == PLASTER) && (k == stair[s].not_in)) || (shown(d, face, k) == picture));
                }

                scenario = "the front of a step shows the slab's edge, as high as the step is: 10 of its size to a line";

                for (k = 0; (k < 3) && ((i == HIGH_STEP) || (i == LOW_STEP)); k++)
                {
                    int at[3];

                    corner(d, face, k, at);
                    CHECK(e[k * 4 + 1] == pictures[picture].toY + ((at[2] == stair[s].piece[i].at[2][2]) ? 0 : (i == HIGH_STEP) ? 15 : 3));
                }

                scenario = "a sloped floor shows the whole slab";
                CHECK((i != SLOPE) || (abs(e[0 * 4 + 1] - e[1 * 4 + 1]) > 60) || (abs(e[1 * 4 + 1] - e[2 * 4 + 1]) > 60));

                scenario = "a brick wall is the right way up";

                for (k = 0; (k < 3) && (i < STAIR_FLOOR); k++)
                {
                    int at[3];

                    corner(d, face, k, at);
                    CHECK((e[k * 4 + 1] == pictures[BRICK].toY) == (at[2] == stair[s].piece[i].at[2][2]));
                }
            }
        }

        scenario = "the slabs follow each other: two squares by two show all three, and one of them two times";
        CHECK((seen[SLAB] == 4) && (seen[SECOND_SLAB] == 2) && (seen[THIRD_SLAB] == 2));
    }
}

/* --- the new door --- */

/* 1 if a face of the door stops him. He goes along y at (x, z), and comes from `side` of it */
static int stops(Drm *d, int x, int z, int side)
{
    int i, k, stop = 0;

    for (i = 0; i < faces_of(d, DOOR_GROUP); i++)
    {
        int at[3][3], in = 1;
        double n[3];

        corners_of(d, face_at_place(d, DOOR_GROUP, i), at);
        corners_normal(at, n);

        for (k = 0; k < 3; k++)
        {
            const int *a = at[k], *b = at[(k + 1) % 3];

            in = in && ((double)(b[2] - a[2]) * (x - a[0]) - (double)(b[0] - a[0]) * (z - a[2])) * n[1] >= 0;
        }

        stop |= in && (n[1] * side > 0);
    }

    return stop;
}

static void test_door(void)
{
    Drm *d = &level[UNDRCT25];
    double behind = 0;
    long tree, it;
    int i, k, x, z, push;

    scenario = "the door is a new group at the end, so a save of the older groups still fits";
    CHECK(make_way() == NULL);
    tree = find_tree(d, 4);
    CHECK((g32(d, T(d) + T_NUMTREES) == 5) && (tree == ptr(d, T(d) + T_TREES) + 4 * TREE_SIZE) && (find_tree(d, -1) == ptr(d, T(d) + T_TREES) + 3 * TREE_SIZE));

    scenario = "it shows, it is solid, and its mover is in the room";
    it = find_intro(d, "spldum", 1);
    CHECK((g16(d, tree + TREE_FLAGS) == 0) && (it != 0) && (g32(d, tree + TREE_MOVER) == g32(d, it + I_ID)) && has_object(d, "spldum") && has_object(d, "plswtch"));

    scenario = "it fills the arch from both sides";

    for (x = ARCH_LEFT + 5; x < ARCH_RIGHT; x += 47)
    {
        for (z = 5; z < MIN(1270 - abs(x - 6935) * 0.51, 1110 - (abs(x - 6935) - 316) * 1.5); z += 43)       /* the arch has two slopes on each half */
        {
            CHECK(stops(d, x, z, 1) && stops(d, x, z, -1));
        }
    }

    scenario = "it has the cells' picture on both sides, in the blocks of both rooms beside it";
    CHECK(faces_of(d, DOOR_GROUP) == 16);
    push = push_of(d, face_at_place(d, DOOR_GROUP, 0));

    for (i = 0; i < 16; i++)
    {
        const long face = face_at_place(d, DOOR_GROUP, i);

        check_carved(d, face, 0, 6935, 640, 0, UNDRCT25);
        check_carved(d, face, 0, 6935, 640, 0, CITY9);
        CHECK(push_of(d, face) == push);
    }

    scenario = "in undrct24's block, which has no place for it, the door has one colour and no hole";

    for (i = 0; i < 16; i++)
    {
        const unsigned char *e = entry_of_face(d, face_at_place(d, DOOR_GROUP, i));
        const int clut = e[2] | (e[3] << 8);

        for (k = 0; k < 16; k++)
        {
            CHECK(((const unsigned short *)(room[UNDRCT24].image + CRM_HEADER))[(clut >> 6) * BLOCK_W + (clut & 63) * 16 - BLOCK_W + k] ==
                colour_of(shown(d, face_at_place(d, DOOR_GROUP, i), UNDRCT25)));
        }
    }

    scenario = "the foot of the door has the light of the doorway beside it";

    for (i = 0; i < 2; i++)
    {
        const short x_at = i ? ARCH_RIGHT : ARCH_LEFT;
        int light[2][6];

        get_light(d, find_corner(d, (const short[3]){ x_at, 2163, 0 }), light[0]);
        get_light(d, find_corner(d, (const short[3]){ x_at, DOORWAY, 0 }), light[1]);
        CHECK(memcmp(light[0], light[1], sizeof(light[0])) == 0);
    }

    scenario = "the strip between the door and the doorway is in pieces of its own, which do not cover the door";

    for (i = 0; i < faces_of(d, 0); i++)
    {
        static const short low[3] = { ARCH_LEFT, ARCH_START, 0 }, high[3] = { ARCH_RIGHT, DOORWAY, 1278 };
        const long face = face_at_place(d, 0, i);
        int at[3][3];

        if (face_in_box(d, face, low, high))
        {
            const int least = (corners_of(d, face, at), MIN(at[0][1], MIN(at[1][1], at[2][1]))), most = MAX(at[0][1], MAX(at[1][1], at[2][1]));

            CHECK((most <= 2163) || (least >= 2163));
            CHECK((least >= 2163) ? (push_of(d, face) >= push) : (push_of(d, face) == 0));
            behind += (least >= 2163) ? area_of(d, face) : 0;
        }
    }

    CHECK(fabs(behind - 40 * (2 * 1280 + 2 * 1278)) < 5);
}

/* --- the script, in the game's event code --- */

enum { LAST_UNIT, UNIT_COUNT };
enum { SWITCH_PROP, MOVER_PROP, INSTANCES };

static int added;

static int build(char *report, size_t size) { (void)report; (void)size; return 0; }
static void make_images(void) { }

#define find_intro  find_game_intro
#define find_event  find_game_event
#define SAVED_EVENTS
#include "../common/event_game.h"

static int voice_length(int number) { (void)number; return 1; }

static int pulled;

static uintptr_t answer(Instance *instance, int number)
{
    return ((instance == &props[SWITCH_PROP]) && (number == queryPhysicalStatus)) ? pulled : 0;
}

static SavedEventSmallVars hall_event;

/* undrct17 is not loaded here, so the game looks for its event in the save */
SavedBasic *SAVE_GetSavedEvent(long areaID, long eventNumber)
{
    CHECK((areaID == hash_unit("undrct17")) && (eventNumber == 1));

    return (SavedBasic *)&hall_event;
}

UNUSED_VALUE(void *SAVE_GetSavedBlock(long saveType, long extraSize))

/* he has the hall's variables `state` and `mark` */
static void start(const char *name, int state, int mark)
{
    static const Prop prop[INSTANCES] = { { LAST_UNIT, SWITCH }, { LAST_UNIT, MOVER } };
    unsigned char *built;
    long size;

    CHECK(make_way() == NULL);
    scenario = name;
    built = drm_save(&level[UNDRCT25], &size);
    CHECK(built != NULL);
    load_unit(LAST_UNIT, built, size);
    free(built);
    start_units(prop);
    memset(&hall_event, 0, sizeof(hall_event));
    hall_event.savedID = SAVED_ID_EVENT_SMALL_VARS;
    hall_event.eventVariables[0] = (char)state;
    hall_event.eventVariables[1] = (char)mark;
    answer_of = answer;
    pulled = 0;
}

static int is_open(void) { return find_event(LAST_UNIT, 2)->eventVariables[0]; }

/* 1 if the door is neither drawn nor solid, and 0 if it is both */
static int no_door(void)
{
    const int flags = levels[LAST_UNIT]->terrain->BSPTreeArray[4].flags & 3;

    CHECK((flags == 0) || (flags == 3));

    return flags == 3;
}

static void test_script(void)
{
    start("the door is shut after a load, also when she is dead", 1, 1);
    room_loads(LAST_UNIT);
    run(100);
    CHECK((is_open() == 0) && (no_door() == 0) && (trace[0] == 0));

    scenario = "the switch opens it: he lets go, the camera shows the door, and he goes on";
    pulled = 1;
    run(1);
    CHECK(is_open() == 1);                      /* first: a save in the middle has the open door */
    waited = 0;
    run(300);
    CHECK((no_door() == 1) && (gameTrackerX.gameFlags == 0));
    expect("wait 10\n"
           "post raziel 4000e 1\n"
           "wait 1\n"
           "post raziel 40014 0\n"
           "wait 8\n"
           "camera campath#3 campath#4\n"
           "sound 7602 3 start\n"
           "play spldum#1 to 60\n"
           "wait 60\n"
           "sound 7602 1 start\n"
           "wait 10\n"
           "focus raziel\n"
           "camera restore\n"
           "wait 5\n"
           "post raziel 40010 0\n"
           "post raziel 4000e 0\n");

    scenario = "the switch stays pulled, and nothing happens a second time";
    run(200);
    CHECK((is_open() == 1) && (trace[0] == 0));

    start("an open door is open after a load, without a scene", 1, 1);
    find_event(LAST_UNIT, 2)->eventVariables[0] = 1;
    room_loads(LAST_UNIT);
    run(100);
    CHECK((no_door() == 1) && (trace[0] == 0));

    start("a save from before the door, in which she is dead, finds it open", 1, 0);
    room_loads(LAST_UNIT);
    CHECK((is_open() == 1) && (no_door() == 1));

    start("also with both upper doors open", 3, 0);
    room_loads(LAST_UNIT);
    CHECK((is_open() == 1) && (no_door() == 1));

    start("before her death it is shut", 0, 0);
    room_loads(LAST_UNIT);
    CHECK((is_open() == 0) && (no_door() == 0));
}

#undef find_intro
#undef find_event

static void test_objects(void)
{
    Drm *d = &level[UNDRCT25];
    long keys;
    int i, k;

    scenario = "the room's bank has the sounds of the door";
    CHECK(make_way() == NULL);
    CHECK(bank_has(&sounds[UNDRCT25], DOOR_SFX) && (g32(d, L_SOUNDS) == 1));

    scenario = "the door goes straight up, out of the arch";
    keys = ptr(d, intro_path(d, "spldum", 1));
    CHECK((g16(d, keys + KEY_SIZE + KEY_AT) == g16(d, keys + KEY_AT)) && (g16(d, keys + KEY_SIZE + KEY_AT + 2) == g16(d, keys + KEY_AT + 2)));
    CHECK(g16(d, keys + KEY_SIZE + KEY_AT + 4) - g16(d, keys + KEY_AT + 4) >= 1278);

    scenario = "the room keeps its own path, and no two objects have one name and number or one UniqueID";
    CHECK(find_intro(d, "campath", 2) != 0);

    for (i = 0; i < g32(d, T(d) + T_NUMINTROS); i++)
    {
        for (k = 0; k < i; k++)
        {
            const long a = ptr(d, T(d) + T_INTROS) + i * INTRO_SIZE, b = ptr(d, T(d) + T_INTROS) + k * INTRO_SIZE;

            CHECK((g32(d, a + I_ID) != g32(d, b + I_ID)) && ((g32(d, a + 0x10) != g32(d, b + 0x10)) || (strcmp((char *)d->body + a, (char *)d->body + b) != 0)));
        }
    }
}

/* --- rooms that are not as expected --- */

/* corner `k` of a piece goes to another x (axis 0) or y (1) */
static void put_corner(int file, int piece, int k, int axis, int to)
{
    Drm *d = &level[file];

    p16(d, ptr(d, T(d) + T_VERTICES) + (piece * 4 + k) * VERTEX_SIZE + axis * 2, to);
}

static void put_faces(int group, int faces)
{
    Drm *d = &level[UNDRCT17];

    p16(d, ptr(d, find_tree(d, group) + TREE_LEAVES) + LEAF_COUNT, faces);
}

static void no_filler(int file)
{
    int i;

    for (i = 0; i < plan[file].pieces; i++)
    {
        memcpy(entry_at(&level[file], i), entry_at(&level[file], FINISHED), ENTRY_SIZE);
    }
}

static void less_upper_door(void) { put_faces(8, 14); }
static void no_cell_door(void) { put_faces(3, 0); }
static void long_cell_door(void) { put_faces(3, 30000); }
static void no_gate_wall(void) { int k; for (k = 0; k < 8; k++) { put_corner(UNDRCT17, OVER_GATE, k, 0, 3600); } }     /* and ABOVE_TORCH */
static void short_arch(void) { int k; for (k = 0; k < CELL_PIECES * 4; k++) { put_corner(UNDRCT17, 0, k, 1, 500 + k % 4); } }
/* the arch of the first cell goes 860 behind its door */
static void deep_arch(void)
{
    int piece;

    for (piece = CELL_FLOOR; piece <= CELL_CEILING; piece++)
    {
        const int level_piece = (piece == CELL_FLOOR) || (piece == CELL_CEILING);

        put_corner(UNDRCT17, piece, 2, 1, -800);
        put_corner(UNDRCT17, piece, level_piece ? 3 : 1, 1, -800);
    }
}

static void no_stone(void) { int k; for (k = 0; k < 4; k++) { put_corner(UNDRCT17, STONES, k, 1, 1900); } }
static void no_filler24(void) { no_filler(UNDRCT24); }
static void no_filler25(void) { no_filler(UNDRCT25); }
static void more_groups(void) { static const int box[6]; grow_terrain(&level[UNDRCT25], 0, 0, 1); put_tree(&level[UNDRCT25], 4, 0, 0, box, 0, 4); }
static void other_corner(void) { put_corner(UNDRCT25, ARCH_FLOOR, 0, 0, 6200); put_corner(UNDRCT25, ARCH_FLOOR, 3, 0, 6200); put_corner(UNDRCT25, ARCH_JAMB, 1, 0, 6200); }
static void no_signal(void) { p32(&level[UNDRCT25], L_LOADED_SIGNAL, 0); }
static void no_sound(void) { p32(&level[HUBA4], ptr(&level[HUBA4], L_SOUND_LIST) + SFXMKR_ID, 1); }

static void test_refusals(void)
{
    static const struct { const char *name; void (*change)(void); const char *why; } row[] =
    {
        { "an upper door with one square less", less_upper_door, "doors of undrct17" }, { "a cell without its door", no_cell_door, "doors of undrct17" },
        { "a cell's door that goes past the end of the file", long_cell_door, "doors of undrct17" },
        { "no wall over the gate", no_gate_wall, "doors of undrct17" }, { "a cell's arch that does not go past the door", short_arch, "doors of undrct17" },
        { "an arch that is too deep", deep_arch, "doors of undrct17" }, { "no stone over an upper door", no_stone, "doors of undrct17" },
        { "a finished undrct24", no_filler24, "stairs" }, { "a finished undrct25", no_filler25, "stairs" }, { "one more group in undrct25", more_groups, "arch" },
        { "another corner at the arch", other_corner, "arch" }, { "undrct25 without a signal", no_signal, "arch" }, { "no sound", no_sound, "sounds" }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        const char *why;

        scenario = row[i].name;
        make_rooms();
        row[i].change();
        why = build_way();
        CHECK((why != NULL) && (strstr(why, row[i].why) != NULL));
    }
}

int main(void)
{
    CHECK(make_way() == NULL);
    test_blocks();
    test_cells();
    test_gate();
    test_upper_doors();
    test_stairs();
    test_door();
    test_script();
    test_objects();
    test_refusals();
    free_units();
    free_rooms();
    free_sounds();
    printf("PASS under the Priestess' hall\n");

    return 0;
}
