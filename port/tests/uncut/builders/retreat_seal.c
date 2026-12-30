/* uncut_retreat_seal.c: the Reaver's door between treat11 and treat12, which only the amplified Reaver opens. The
 * rooms are the test's own. Only the places, the counts and the picture table that the builder looks for are the
 * game's. The game's loader then reads the built room, and its event code (EVENT.c) runs the script. The builder is
 * included, for its tables. When the door is built at all is in game/lost_rooms.c. */
#include "../../../src/uncut/uncut_retreat_seal.c"
#include <math.h>
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"
#include "../common/way_rooms.h"
#define level           image_level     /* a function there, and the rooms here */
#include "../common/level_image.h"
#undef level
#include "../common/room_sounds.h"

/* --- the rooms --- */

#define NEAR_END        -4350   /* of the landing's tiles */
#define FAR_END         -5086
#define HIGH            8618

/* The landing: its floor, two rows of wall at each side, the ceiling, and a step that is not on it. The first group for signals
 * and one that nobody draws come with it */
enum { GROUND, LEFT_WALL, RIGHT_WALL = LEFT_WALL + 2, CEILING = RIGHT_WALL + 2, STEP_PIECE };
static const Piece4 landing_piece[] =
{
    QUAD(RIGHT, FAR_END, FLOOR_Z, LEFT, FAR_END, FLOOR_Z, LEFT, NEAR_END, FLOOR_Z, RIGHT, NEAR_END, FLOOR_Z),
    { UPRIGHT(LEFT, NEAR_END, LEFT, FAR_END, FLOOR_Z, 7338), 0, NULL }, { UPRIGHT(LEFT, NEAR_END, LEFT, FAR_END, 7338, TOP), 0, NULL },
    { UPRIGHT(RIGHT, FAR_END, RIGHT, NEAR_END, FLOOR_Z, 7338), 0, NULL }, { UPRIGHT(RIGHT, FAR_END, RIGHT, NEAR_END, 7338, TOP), 0, NULL },
    QUAD(RIGHT, NEAR_END, HIGH, LEFT, NEAR_END, HIGH, LEFT, FAR_END, HIGH, RIGHT, FAR_END, HIGH),
    QUAD(RIGHT, NEAR_END, 6600, LEFT, NEAR_END, 6600, LEFT, -3000, 6600, RIGHT, -3000, 6600),
    { UPRIGHT(LEFT, FAR_END, RIGHT, FAR_END, FLOOR_Z, HIGH), 23, "treat12,24" }
};
static const SmallObject landing_object[] = { { "raziel", 0, 564, { 69, -168, 5223 }, 0 } };

/* The door at 45 degrees. Leaf 0 goes to one side of the seam, leaf 1 to the other one: front, back, lid, sole, and the edge at the seam */
#define SEAM_X          10300
#define SEAM_Y          -6338
#define SOLE            16640
#define ALONG(k)        ((k) ? 560 : -545)      /* no leaf is exactly as wide as the builder makes it */
#define P(k, a, b, h)   { SEAM_X + (a) * ALONG(k) + (b) * 225, SEAM_Y - (a) * ALONG(k) + (b) * 231, SOLE + (h) * 640 }
#define FACE4(...)      { { __VA_ARGS__ }, 0, NULL }
enum { FRONT_LOW, FRONT_HIGH, BACK_LOW, BACK_HIGH, LID, SOLE_PIECE, EDGE_LOW, EDGE_HIGH, LEAF_PIECES };
#define LEAF_0 \
    FACE4(P(0, 1, 0, 0), P(0, 0, 0, 0), P(0, 0, 0, 1), P(0, 1, 0, 1)), FACE4(P(0, 1, 0, 1), P(0, 0, 0, 1), P(0, 0, 0, 2), P(0, 1, 0, 2)), \
    FACE4(P(0, 0, 1, 0), P(0, 1, 1, 0), P(0, 1, 1, 1), P(0, 0, 1, 1)), FACE4(P(0, 0, 1, 1), P(0, 1, 1, 1), P(0, 1, 1, 2), P(0, 0, 1, 2)), \
    FACE4(P(0, 1, 0, 2), P(0, 0, 0, 2), P(0, 0, 1, 2), P(0, 1, 1, 2)), FACE4(P(0, 1, 1, 0), P(0, 0, 1, 0), P(0, 0, 0, 0), P(0, 1, 0, 0)), \
    FACE4(P(0, 0, 0, 0), P(0, 0, 1, 0), P(0, 0, 1, 1), P(0, 0, 0, 1)), FACE4(P(0, 0, 0, 1), P(0, 0, 1, 1), P(0, 0, 1, 2), P(0, 0, 0, 2))
#define LEAF_1 \
    FACE4(P(1, 0, 0, 0), P(1, 1, 0, 0), P(1, 1, 0, 1), P(1, 0, 0, 1)), FACE4(P(1, 0, 0, 1), P(1, 1, 0, 1), P(1, 1, 0, 2), P(1, 0, 0, 2)), \
    FACE4(P(1, 1, 1, 0), P(1, 0, 1, 0), P(1, 0, 1, 1), P(1, 1, 1, 1)), FACE4(P(1, 1, 1, 1), P(1, 0, 1, 1), P(1, 0, 1, 2), P(1, 1, 1, 2)), \
    FACE4(P(1, 0, 0, 2), P(1, 1, 0, 2), P(1, 1, 1, 2), P(1, 0, 1, 2)), FACE4(P(1, 0, 1, 0), P(1, 1, 1, 0), P(1, 1, 0, 0), P(1, 0, 0, 0)), \
    FACE4(P(1, 0, 1, 0), P(1, 0, 0, 0), P(1, 0, 0, 1), P(1, 0, 1, 1)), FACE4(P(1, 0, 1, 1), P(1, 0, 0, 1), P(1, 0, 0, 2), P(1, 0, 1, 2))
static const Piece4 cathedral_piece[] = { LEAF_0, LEAF_1, FLOOR(0, 0, 0) };
static const SmallObject cathedral_object[] =
{
    { "srdoor", 1, 910, { 10000, -6000, 16640 }, 0 }, { "comcath", 1, 911, { 10000, -6000, 17000 }, 0 }, { "spldum", 2, 912, { 1, 2, 3 }, 1 }, { "spldum", 3, 913, { 4, 5, 6 }, 1 }
};

/* treat12 is only a place for the pieces */
#define TILES4(y)       FLOOR(0, y, 0), FLOOR(200, y, 0), FLOOR(400, y, 0), FLOOR(600, y, 0)
static const Piece4 hall_piece[] =
{
    TILES4(0), TILES4(200), TILES4(400), TILES4(600), TILES4(800), TILES4(1000), TILES4(1200), TILES4(1400), TILES4(1600), TILES4(1800),
    TILES4(2000), TILES4(2200), TILES4(2400), TILES4(2600), TILES4(2800), TILES4(3000), TILES4(3200), TILES4(3400), TILES4(3600), TILES4(3800)
};

static const SmallRoom plan[FILES] =
{
    [TREAT11] = { "treat11", 0, landing_piece, COUNT(landing_piece), landing_object, COUNT(landing_object), 1, 0 },
    [TREAT12] = { "treat12", 0, hall_piece, COUNT(hall_piece), NULL, 0, 0, 0 },
    [CATHY3] = { "cathy3", 0, cathedral_piece, COUNT(cathedral_piece), cathedral_object, COUNT(cathedral_object), 2, 0 }
};

enum { STONE_COLOUR = 0x1234, GROUND_COLOUR = 0x2345, DOOR_SFX = 61 };

/* the pieces of treat11 have two pictures: the stone, which the builder looks for, and that of the floor */
static void paint_landing(void)
{
    static const Picture stone = { STONE_X, STONE_Y, 63, 63, 0, 304, 255, 0 }, floor = { 0, 0, 64, 64, 0, 16, 250, 0 };
    unsigned short *block = (unsigned short *)(room[TREAT11].image + CRM_HEADER);
    int i;

    for (i = 0; i <= STEP_PIECE; i++)
    {
        put_picture(entry_at(&level[TREAT11], i), (i == GROUND) ? &floor : &stone, (i == GROUND) ? 64 : 63);
    }

    for (i = 0; i < 16 * 64; i++)
    {
        block[(i / 16) * BLOCK_W + i % 16] = 0x1111;
        block[(STONE_Y + i / 16) * BLOCK_W + STONE_X + i % 16] = 0x2222;
    }

    block[250 * BLOCK_W + 16 + 1] = GROUND_COLOUR;
    block[255 * BLOCK_W + 304 + 2] = STONE_COLOUR;
}

/* Statement n of the scene is a wait, but for the two blocks that the builder takes. They have words of the test's own */
static void give_scene(void)
{
    enum { SWORD_THERE, BLAST_THERE, LEAF_THERE, SOUNDS_THERE = LEAF_THERE + 2, WAITS = 7 };
    static const short none[] = { DO, DONE };
    static const short scene[] =
    {
        DO, TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1),
        OBJ(BLAST_THERE), ATTR(ATTR_UNHIDE), END, TIMER(2), TIMER(3), TIMER(4), TIMER(5), OBJ(BLAST_THERE), ATTR(ATTR_STARTEFFECT), NUM(3), SET,
        TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1), TIMER(1),
        CAMERA(ATTR_SHAKE), 7, 8, END, SOUND(SOUNDS_THERE, 0, ATTR_START), END, SOUND(SOUNDS_THERE, 1, ATTR_START), END, TIMER(WAITS),
        OBJ(LEAF_THERE), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(90), SET, OBJ(LEAF_THERE + 1), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(90), SET,
        OBJ(SWORD_THERE), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAY), NUM(1), SET, TIMER(80), DONE
    };
    static const long door[] = { DOOR_SOUNDS };
    Drm *d = &level[CATHY3];
    long ev = add_event(d, 1), unit = g32(d, L_UNIT_ID);
    int i;

    for (i = 0; i < 4; i++)
    {
        event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 910 + i);
    }

    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, DOOR_SOUNDS);

    for (i = 0; i <= DOOR_SCENE; i++)
    {
        add_action(d, ev, NULL, 0, (i == DOOR_SCENE) ? scene : none, (i == DOOR_SCENE) ? COUNT(scene) : COUNT(none), NULL);
    }

    give_sounds(CATHY3, door, 1, DOOR_SFX, 3);
}

static void make_rooms(void)
{
    static const int box[6];
    Drm *d = &level[CATHY3];
    long leaf;
    int i;

    empty_rooms(&retreat_seal_route);

    for (i = 0; i < FILES; i++)
    {
        free(sounds[i].snf);
        free(sounds[i].smf);
        sounds[i] = (Bank){ 0 };
    }

    paint(CATHY3, 0);

    for (i = 0; i < 4 * LEAF_PIECES; i++)
    {
        const int piece = i / 2 % LEAF_PIECES;

        d->body[ptr(d, T(d) + T_FACES) + i * FACE_SIZE + 7] = (piece < BACK_LOW || piece >= EDGE_LOW) ? 15 : (piece < LID) ? 35 : 0;
    }

    paint_landing();

    for (i = 0; i < 2; i++)
    {
        put_tree(d, 1 + i, i * LEAF_PIECES * 2, LEAF_PIECES * 2, box, 0, 1 + i);
    }

    leaf = ptr(d, ptr(d, T(d) + T_TREES));
    p32(d, leaf + LEAF_FACES, ptr(d, T(d) + T_FACES) + 4 * LEAF_PIECES * FACE_SIZE);
    p16(d, leaf + LEAF_COUNT, 2);
    give_scene();
    give_loaded_signal(TREAT11);
}

static const char *make_way(void)
{
    make_rooms();

    return change_rooms(level, room, sounds);
}

/* --- the door --- */

/* 1 if a face of the room's or of the leaves stops who goes along y from one place to the other. It looks to where he comes from */
static int stopped(Drm *d, int x, int z, int from, int to)
{
    static const int group[] = { 0, FIRST_LEAF, FIRST_LEAF + 1 };
    int g, i, k, stops = 0;

    for (g = 0; g < COUNT(group); g++)
    {
        long tree = find_tree(d, group[g]), leaf = ptr(d, tree + TREE_LEAVES);

        for (; leaf < ptr(d, tree + TREE_LEAVES_END); leaf += LEAF_SIZE)
        {
            for (i = 0; i < g16(d, leaf + LEAF_COUNT); i++)
            {
                int at[3][3], in = 1;
                double n[3], y;

                for (k = 0; k < 3; k++)
                {
                    corner(d, ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE, k, at[k]);
                }

                corners_normal(at, n);

                if (n[1] * (from - to) <= 0)
                {
                    continue;
                }

                for (k = 0; k < 3; k++)
                {
                    const int *a = at[k], *b = at[(k + 1) % 3];

                    in &= ((double)(b[2] - a[2]) * (x - a[0]) - (double)(b[0] - a[0]) * (z - a[2])) * n[1] >= 0;
                }

                y = at[0][1] - (n[0] * (x - at[0][0]) + n[2] * (z - at[0][2])) / n[1];
                stops |= in && (y > MIN(from, to)) && (y < MAX(from, to));
            }
        }
    }

    return stops;
}

static void test_door(void)
{
    static const int file_box[2][6] = { { 14, -5059, 6698, 794, -4735, 7978 }, { -766, -5059, 6698, 14, -4735, 7978 } };
    Drm *d = &level[TREAT11];
    int x, z, i, k;

    scenario = "nobody gets past the shut door, from both sides";
    CHECK(make_way() == NULL);

    for (x = RIGHT + 3; x < LEFT; x += 37)
    {
        for (z = FLOOR_Z + 5; z < TOP; z += 61)
        {
            CHECK(stopped(d, x, z, NEAR_END, FAR_END - 100) && stopped(d, x, z, FAR_END - 100, NEAR_END));
        }
    }

    scenario = "and nobody over it";

    for (z = TOP + 5; z < 8610; z += 31)
    {
        CHECK(stopped(d, 20, z, NEAR_END, FAR_END - 100) && stopped(d, 20, z, FAR_END - 100, NEAR_END));
    }

    CHECK(stopped(d, LEFT - 5, 8300, NEAR_END, FAR_END) && stopped(d, RIGHT + 5, 8300, NEAR_END, FAR_END) && stopped(d, 660, 8600, NEAR_END, FAR_END));

    scenario = "each leaf is a group that shows, stops him, has its mover, and has the bounds of its corners";
    CHECK(g32(d, T(d) + T_NUMTREES) == 5);

    for (i = 0; i < 2; i++)
    {
        long tree = find_tree(d, 2 + i), leaf = ptr(d, tree + TREE_LEAVES), it = find_intro(d, "spldum", i + 1);

        CHECK((tree == ptr(d, T(d) + T_TREES) + (2 + i) * TREE_SIZE) && (g16(d, tree + TREE_FLAGS) == 0) && (g16(d, leaf + LEAF_COUNT) == 2 * LEAF_PIECES));
        CHECK((it != 0) && (g32(d, tree + TREE_MOVER) == g32(d, it + I_ID)));

        for (k = 0; k < 6; k++)
        {
            CHECK(g16(d, leaf + LEAF_BOX + k * 2) == file_box[i][k]);
        }

        for (k = 0; k < 6 * LEAF_PIECES; k++)
        {
            int at[3], light[6];

            corner(d, ptr(d, leaf + LEAF_FACES) + k / 3 * FACE_SIZE, k % 3, at);
            CHECK((at[0] == 14) || (at[0] == ((i == 0) ? 794 : -766)));
            get_light(d, g16(d, ptr(d, leaf + LEAF_FACES) + k / 3 * FACE_SIZE + k % 3 * 2) & 0xFFFF, light);
            CHECK(light[0] < CATHY3 * 10);          /* that of the landing. way_rooms.h gives the rooms their own */
            CHECK(((at[1] == -4735) || (at[1] == -5059)) && ((at[2] == 6698) || (at[2] == 7338) || (at[2] == 7978)));
        }
    }

    scenario = "the way back and the older groups stay";
    CHECK(leads(d, 23, "treat12,24") && (find_tree(d, 1) != 0) && (find_tree(d, -1) == ptr(d, T(d) + T_TREES) + 4 * TREE_SIZE));
}

/* the drawn faces in the box: how many, and their area */
static int area_of(Drm *d, const short low[3], const short high[3], double *area)
{
    long tree = find_tree(d, 0), leaf = ptr(d, tree + TREE_LEAVES);
    int i, k, found = 0, at[3][3];
    double n[3];

    *area = 0;

    for (; leaf < ptr(d, tree + TREE_LEAVES_END); leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(d, leaf + LEAF_COUNT); i++)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;

            if (face_in_box(d, face, low, high))
            {
                for (k = 0; k < 3; k++)
                {
                    corner(d, face, k, at[k]);
                }

                corners_normal(at, n);
                *area += sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) / 2;
                found++;
            }
        }
    }

    return found;
}

static void test_landing(void)
{
    static const short low[3] = { RIGHT, FAR_END, FLOOR_Z }, high[3] = { LEFT, NEAR_END, FLOOR_Z }, middle_low[3] = { RIGHT, FRONT, FLOOR_Z }, middle_high[3] = { LEFT, FRONT, FLOOR_Z };
    static const short wall_low[3] = { LEFT, FAR_END, FLOOR_Z }, wall_high[3] = { LEFT, FRONT, TOP };
    const double wide = LEFT - RIGHT;
    Drm *d = &level[TREAT11];
    double all, near, far;
    long i;
    int k, seen = 0, at[3];

    scenario = "the floor ends at the door and goes on behind it, with no hole";
    CHECK(make_way() == NULL);
    CHECK((area_of(d, low, high, &all) > 2) && (area_of(d, low, middle_high, &far) > 0) && (area_of(d, middle_low, high, &near) > 0));
    CHECK((fabs(all - wide * (NEAR_END - FAR_END)) < 2) && (fabs(near + far - all) < 2));

    scenario = "the picture and the light go on over the cuts";

    for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int half = 0;
        Tex x;

        if ((drawn_entry(d, face, &x) == 0) || (x.clutY != 250) || !face_in_box(d, face, low, high))     /* not a leaf's lower side */
        {
            continue;
        }

        /* the half of the test's tile that has the corner at RIGHT and NEAR_END */
        for (k = 0; k < 3; k++)
        {
            corner(d, face, k, at);
            half += (at[1] - FAR_END) * 1000 / (NEAR_END - FAR_END) - (at[0] - RIGHT) * 1000 / (LEFT - RIGHT);
        }

        for (k = 0; k < 3; k++)
        {
            const unsigned char *e = d->body + drawn_entry(d, face, &x) + k * 4;
            int light[6], end[2][6], c, share;

            corner(d, face, k, at);
            share = (at[1] - FAR_END) * 1000 / (NEAR_END - FAR_END);
            CHECK(abs(e[1] - 63 * (share - ((half > 0) ? (at[0] - RIGHT) * 1000 / (LEFT - RIGHT) : 0)) / 1000) <= 1);      /* as put_picture lays it */
            get_light(d, g16(d, face + k * 2) & 0xFFFF, light);
            get_light(d, find_corner(d, (const short[3]){ (short)at[0], FAR_END, FLOOR_Z }), end[0]);
            get_light(d, find_corner(d, (const short[3]){ (short)at[0], NEAR_END, FLOOR_Z }), end[1]);

            for (c = 0; (c < 3) && ((at[0] == LEFT) || (at[0] == RIGHT)); c++)
            {
                CHECK(abs(light[c] - (end[0][c] + (end[1][c] - end[0][c]) * share / 1000)) <= 1);
            }

            seen += (at[1] == FRONT);
        }
    }

    CHECK(seen >= 4);

    scenario = "no wall is left behind a jamb, and those before the door stay";
    CHECK(area_of(d, wall_low, wall_high, &far) == 0);
    CHECK((area_of(d, (const short[3]){ LEFT, FRONT, FLOOR_Z }, (const short[3]){ LEFT, NEAR_END, TOP }, &near) > 0) && (fabs(near - (NEAR_END - FRONT) * (TOP - FLOOR_Z)) < 2));
}

/* The game draws a face behind all that is nearer than its farthest corner. One from the front of the stone to its back
 * would change places with the leaves. `at`: the corners of a face that is not in one plane across the passage */
static void test_side_of_passage(Drm *d, long face, const int at[3][3], int least, int most)
{
    const unsigned char *e = d->body + g16(d, face + F_ENTRY) + ptr(d, T(d) + T_TEXSTART);
    const int flat = (at[0][2] == at[1][2]) && (at[0][2] == at[2][2]);
    Tex x;
    int k;

    scenario = "each side of the passage is divided where the leaves stand";
    CHECK((least >= -4735) || ((most <= -4735) && (least >= -5059)) || (most <= -5059));

    scenario = "the picture of the stone goes on over the cuts";
    drawn_entry(d, face, &x);
    CHECK((x.clutY == 255) || ((x.clutY == 250) && (at[0][2] == FLOOR_Z)));

    for (k = 0; (k < 3) && (x.clutY == 255); k++)
    {
        CHECK(abs((flat ? 229 - e[k * 4 + 1] : e[k * 4] - 192) - (at[k][1] + 5080) * 62 / 640) <= 1);
    }
}

/* TFace.sortPush: how much later than its place says the game counts a face. All of one kind have the same */
static int push_of(Drm *d, long face) { return (signed char)d->body[face + 7]; }

static void same_push(int *all, int push)
{
    CHECK((*all == -1) || (*all == push));
    *all = push;
}

static void test_order(Drm *d)
{
    static const short stairs[3] = { LEFT, NEAR_END, FLOOR_Z }, near[3] = { RIGHT, FRONT, FLOOR_Z }, low[3] = { RIGHT, FAR_END, FLOOR_Z };
    static const short sill[3] = { LEFT, FRONT, FLOOR_Z }, beside[3] = { LEFT, -4735, TOP }, all[3] = { LEFT, NEAR_END, HIGH + 1 };
    long leaf = ptr(d, find_tree(d, 0) + TREE_LEAVES), end = ptr(d, find_tree(d, 0) + TREE_LEAVES_END), first;
    int i, k, stone = -1, floor = -1, before = 0;

    for (; leaf < end; leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(d, leaf + LEAF_COUNT); i++)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;

            if (!is_drawn(d, face) || !face_in_box(d, face, low, all))
            {
                continue;
            }

            if (face_in_box(d, face, low, sill))
            {
                scenario = "the whole floor under the door is drawn in one step";
                same_push(&floor, push_of(d, face));
            }
            else if (face_in_box(d, face, low, beside))
            {
                scenario = "and so is the stone beside and behind the leaves";
                same_push(&stone, push_of(d, face));
            }
            else
            {
                scenario = "the landing and the front of the stone are as they were";
                CHECK(push_of(d, face) == 0);
                before += face_in_box(d, face, near, stairs);
            }
        }
    }

    CHECK(before > 0);

    scenario = "the floor is drawn first, then the stone, then the front of the leaves";
    CHECK((stone > 0) && (floor > stone));

    for (k = 0; k < 2; k++)
    {
        first = ptr(d, ptr(d, find_tree(d, FIRST_LEAF + k) + TREE_LEAVES) + LEAF_FACES);
        CHECK((push_of(d, first) < stone) && (push_of(d, first) > 0) && (push_of(d, first + 2 * BACK_LOW * FACE_SIZE) > push_of(d, first)));
    }
}

static void test_passage(void)
{
    static const short low[3] = { RIGHT, FAR_END, FLOOR_Z }, high[3] = { LEFT, FRONT, TOP };
    static const struct { const char *name; short low[3], high[3]; int area; } side[] =
    {
        { "the left jamb has no hole", { 794, -5080, 6698 }, { 794, -4700, 7978 }, 380 * 1280 },
        { "the right jamb has no hole", { -766, -5080, 6698 }, { -766, -4700, 7978 }, 380 * 1280 },
        { "the ceiling of the passage has no hole", { RIGHT, -5080, 7978 }, { LEFT, -4700, 7978 }, 380 * (974 + 945) },
        { "the floor of the passage has no hole", { RIGHT, FAR_END, 6698 }, { LEFT, -4700, 6698 }, 386 * (974 + 945) }
    };
    Drm *d = &level[TREAT11];
    long leaf, end;
    double area;
    int i;

    CHECK(make_way() == NULL);

    for (i = 0; i < COUNT(side); i++)
    {
        scenario = side[i].name;
        CHECK((area_of(d, side[i].low, side[i].high, &area) > 0) && (fabs(area - side[i].area) < 2));
    }

    leaf = ptr(d, find_tree(d, 0) + TREE_LEAVES);
    end = ptr(d, find_tree(d, 0) + TREE_LEAVES_END);

    for (; leaf < end; leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(d, leaf + LEAF_COUNT); i++)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;

            int k, at[3][3];

            for (k = 0; k < 3; k++)
            {
                corner(d, face, k, at[k]);
            }

            if (is_drawn(d, face) && face_in_box(d, face, low, high) && ((at[0][1] != at[1][1]) || (at[0][1] != at[2][1])))
            {
                test_side_of_passage(d, face, at, MIN(at[0][1], MIN(at[1][1], at[2][1])), MAX(at[0][1], MAX(at[1][1], at[2][1])));
            }
        }
    }

    test_order(d);
}

static void test_wall_at_the_cut(void)
{
    static const short line[2][2] = { { RIGHT, FRONT }, { LEFT, FRONT } }, low[3] = { -100, FRONT, 7000 }, high[3] = { 100, FRONT, 7200 };
    static const short wall[4][3] = { { 100, FRONT, 7000 }, { -100, FRONT, 7000 }, { -100, FRONT, 7200 }, { 100, FRONT, 7200 } };
    Drm *d;
    double area;
    int i;

    scenario = "a wall that stands where the tiles end is not there two times";
    make_rooms();
    d = &level[TREAT11];

    for (i = 0; i < 4 * 3; i++)
    {
        p16(d, ptr(d, T(d) + T_VERTICES) + (STEP_PIECE * 4 + i / 3) * VERTEX_SIZE + i % 3 * 2, wall[i / 3][i % 3]);
    }

    CHECK(cut_tiles(d, &level[TREAT12], all_low, all_high, line[0], line[1]));
    CHECK((area_of(d, low, high, &area) == 2) && (fabs(area - 200 * 200) < 1));
}

/* the face of a leaf whose lowest corner is at `z`, and which looks to `side` of y */
static const unsigned char *leaf_entry(Drm *d, int leaf, int z, int side)
{
    long first = ptr(d, ptr(d, find_tree(d, FIRST_LEAF + leaf) + TREE_LEAVES) + LEAF_FACES);
    int i, k, at[3][3];
    double n[3];
    Tex x;

    for (i = 0; i < 2 * LEAF_PIECES; i++)
    {
        for (k = 0; k < 3; k++)
        {
            corner(d, first + i * FACE_SIZE, k, at[k]);
        }

        corners_normal(at, n);

        if ((n[1] * side > 0) && (MIN(at[0][2], MIN(at[1][2], at[2][2])) == z))
        {
            return d->body + drawn_entry(d, first + i * FACE_SIZE, &x);
        }
    }

    CHECK(!"no such face");

    return NULL;
}

static void test_pictures(void)
{
    Drm *d = &level[TREAT11];
    const unsigned short *block[FILES];
    int i, k, uv[4], stones = 0;

    scenario = "the leaves show their own pictures in the blocks of both rooms beside the door";
    CHECK(make_way() == NULL);

    for (i = 0; i < FILES; i++)
    {
        block[i] = (const unsigned short *)(room[i].image + CRM_HEADER);
    }

    CHECK((first_clash(moves, COUNT(moves), NULL, 0, TREAT11) == -1) && (first_clash(moves, COUNT(moves), NULL, 0, TREAT12) == -1));

    for (i = 0; i < 2; i++)
    {
        /* the test's cathy3 gives its pieces the rows of the table in turn, and leaf 1 starts with the eighth one */
        const int low = i * LEAF_PIECES % 3, high = (i * LEAF_PIECES + 1) % 3;
        const int colour[2] = { (low == 2) ? STONE_COLOUR : colour_of(low), (high == 2) ? STONE_COLOUR : colour_of(high) };

        for (k = 0; k < 2; k++)
        {
            const unsigned char *e = leaf_entry(d, i, FLOOR_Z + k * 640, 1);

            CHECK(colour_at(e, block[TREAT11], 5, 5) == colour[k]);
            CHECK((colour[k] == STONE_COLOUR) || (colour_at(e, block[TREAT12], 5, 5) == colour[k]));
        }
    }

    scenario = "from retreat1 they have one colour, and no hole";

    for (i = 0; i < COUNT(flat); i++)
    {
        for (k = 0; k < 16; k++)
        {
            CHECK(block[RETREAT1][flat[i].clutY * BLOCK_W + flat[i].clutX + k] == colour_of(i));
        }
    }

    scenario = "the stone round the door shows only the wall's picture, in one scale";

    for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        static const short low[3] = { RIGHT, BACK, FLOOR_Z }, high[3] = { LEFT, FRONT, 8619 };
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int n = normal_z(d, face), own = 1, wide[3] = { 0 }, first[3], c;
        Tex x;

        for (k = 0; k < 3; k++)
        {
            int at[3];

            corner(d, face, k, at);
            own &= (at[1] == BACK) || (at[1] == FRONT);

            for (c = 0; c < 3; c++)
            {
                first[c] = (k == 0) ? at[c] : first[c];
                wide[c] = MAX(wide[c], abs(at[c] - first[c]));
            }
        }

        if (own && is_drawn(d, face) && face_in_box(d, face, low, high) && (n == 0))
        {
            drawn_entry(d, face, &x);
            CHECK((x.x0 >= STONE_X) && (x.y0 >= STONE_Y) && (x.y1 <= STONE_Y + 62) && (x.clutX == 304) && (x.clutY == 255));
            picture_box(d->body + drawn_entry(d, face, &x), uv);
            CHECK(uv[2] - uv[0] <= MAX(wide[0], wide[1]) * 63 / 640 + 2);       /* a jamb has a part of the picture, not all of it */
            stones++;
        }
    }

    CHECK(stones == 30);         /* that look along the passage: 14 of the lintel, and 8 of each jamb. test_passage has the sides */
}

/* --- the script, in the game's event code --- */

enum { STAIRS_UNIT, UNIT_COUNT };
enum { SWORD_PROP, BLAST_PROP, LEAF_PROP, INSTANCES = LEAF_PROP + 2 };

static int added;

static int build(char *report, size_t size) { (void)report; (void)size; return 0; }
static void make_images(void) { }

#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

static int voice_length(int number) { (void)number; return 1; }

static unsigned long abilities;

static uintptr_t answer(Instance *instance, int number)
{
    return ((instance == &raziel) && (number == queryRazielAbilities)) ? abilities : 0;
}

static short *open_now(void) { return &find_event(STAIRS_UNIT, 1)->eventVariables[0]; }

/* he has the plain Reaver, or also the amplified one */
static void start(const char *name, int amplified)
{
    static const Prop prop[INSTANCES] = { { STAIRS_UNIT, SWORD }, { STAIRS_UNIT, BLAST }, { STAIRS_UNIT, LEAF }, { STAIRS_UNIT, LEAF + 1 } };
    unsigned char *built;
    long size;

    CHECK(make_way() == NULL);
    scenario = name;
    built = drm_save(&level[TREAT11], &size);
    CHECK(built != NULL);
    load_unit(STAIRS_UNIT, built, size);
    free(built);
    start_units(prop);
    answer_of = answer;
    abilities = amplified ? 0xEFF : 0xCFF;
}

/* the game marks what he stabs (RAZIEL.c) */
static void he_stabs(void) { props[SWORD_PROP].flags |= 8; }

/* the game does this when it has loaded the room */
static void load_signal(void)
{
    levels[STAIRS_UNIT]->startUnitLoadedSignal->flags = 1;
    run(1);
    levels[STAIRS_UNIT]->startUnitLoadedSignal->flags = 0;
}

/* 1 if the leaves are neither drawn nor solid, 0 if both are, -1 for anything else */
static int no_leaves(void)
{
    const BSPTree *leaf = &levels[STAIRS_UNIT]->terrain->BSPTreeArray[FIRST_LEAF];
    int one = leaf[0].flags & 3, other = leaf[1].flags & 3;

    return (one != other) ? -1 : (one == 3) ? 1 : (one == 0) ? 0 : -1;
}

static void test_script(void)
{
    start("the door stays shut for the plain Reaver, and the game goes on", 0);
    load_signal();
    run(60);
    he_stabs();
    run(200);
    CHECK((*open_now() == 0) && (no_leaves() == 0) && (trace[0] == 0) && (gameTrackerX.gameFlags == 0));

    scenario = "a stab from before the fight does not open the door after it";
    abilities = 0xEFF;
    run(200);
    CHECK((*open_now() == 0) && (trace[0] == 0));

    scenario = "a stab with the amplified Reaver does";
    waited = 0;
    he_stabs();
    run(1);
    CHECK(*open_now() == 1);                    /* first: a save in the middle has the open door */
    run(500);
    CHECK((no_leaves() == 1) && (gameTrackerX.gameFlags == 0));
    expect("post raziel 4000e 1\n"
           "camera campath#1 campath#2\n"
           "wait 54\n"
           "effect comcath#1 3 shown\n"
           "post raziel 4000f\n"
           "wait 34\n"
           "post raziel 4000f\n"
           "wait 26\n"
           "post raziel 40010 0\n"
           "camera campath#3 campath#4\n"
           "shake 7 327\n"
           "sound 7456 0 start\n"
           "sound 7456 1 start\n"
           "wait 7\n"
           "play spldum#1 to 90\n"
           "play spldum#2 to 90\n"
           "wait 100\n"
           "focus raziel\n"
           "camera restore\n"
           "wait 5\n"
           "post raziel 40010 0\n"
           "post raziel 4000e 0\n");

    scenario = "nothing happens a second time";
    he_stabs();
    run(200);
    CHECK((*open_now() == 1) && (trace[0] == 0));

    start("an open door is open after a load, without a scene", 0);
    *open_now() = 1;
    load_signal();
    run(200);
    CHECK((no_leaves() == 1) && (gameTrackerX.gameFlags == 0));
    expect("spline srdoor#1 frame 5\n");

    start("who is behind the shut door finds it open, also with the plain Reaver", 0);
    raziel.currentStreamUnitID = hash_unit("treat12");
    run(1);
    CHECK(*open_now() == 1);
    run(200);
    CHECK((no_leaves() == 1) && (gameTrackerX.gameFlags == 0));
    expect("sound 7456 0 start\n"
           "sound 7456 1 start\n"
           "wait 6\n"
           "play spldum#1 to 90\n"
           "play spldum#2 to 90\n");

    start("in the rooms after that one nobody opens it", 0);
    raziel.currentStreamUnitID = hash_unit("treat13");
    run(200);
    CHECK((*open_now() == 0) && (trace[0] == 0));
}

#undef find_intro
#undef find_event

/* --- what the room loads --- */

static void test_objects(void)
{
    Drm *d = &level[TREAT11];
    int i, k;
    long sword;

    scenario = "the room loads the door's objects, and its bank has their sounds";
    CHECK(make_way() == NULL);
    CHECK(has_object(d, "srdoor") && has_object(d, "comcath") && has_object(d, "spldum"));
    CHECK(bank_has(&sounds[TREAT11], DOOR_SFX) && (g32(d, L_SOUNDS) == 1));

    scenario = "he looks at the door when he stabs";
    sword = find_intro(d, "srdoor", 1);
    CHECK((g16(d, sword + I_TURN) == 2048) && (g16(d, sword + I_PLACE + 2) > LEAF_FRONT));

    scenario = "the leaves go to the sides, out of the opening, and no farther: behind the jambs their edges would show";

    for (i = 0; i < 2; i++)
    {
        long keys = ptr(d, intro_path(d, "spldum", i + 1));
        int from = g16(d, keys + KEY_AT), to = g16(d, keys + KEY_SIZE + KEY_AT);

        CHECK(((i == 0) ? to - from : from - to) == 780);
        CHECK((g16(d, keys + KEY_AT + 2) == g16(d, keys + KEY_SIZE + KEY_AT + 2)) && (g16(d, keys + KEY_AT + 4) == g16(d, keys + KEY_SIZE + KEY_AT + 4)));
    }

    scenario = "no two objects have one UniqueID";

    for (i = 0; i < g32(d, T(d) + T_NUMINTROS); i++)
    {
        for (k = 0; k < i; k++)
        {
            CHECK(g32(d, ptr(d, T(d) + T_INTROS) + i * INTRO_SIZE + I_ID) != g32(d, ptr(d, T(d) + T_INTROS) + k * INTRO_SIZE + I_ID));
        }
    }
}

/* --- rooms that are not as expected --- */

static void has_scripts(void) { add_event(&level[TREAT11], 3); }
static void no_signal(void) { p32(&level[TREAT11], L_LOADED_SIGNAL, 0); }
static void more_groups(void) { static const int box[6]; put_tree(&level[TREAT11], 2, 0, 0, box, 0, 2); grow_terrain(&level[TREAT11], 0, 0, 1); }
static void other_stone(void) { int i; for (i = LEFT_WALL; i <= STEP_PIECE; i++) { memcpy(entry_at(&level[TREAT11], i), entry_at(&level[TREAT11], GROUND), ENTRY_SIZE); } }
static void short_landing(void) { int i; for (i = 0; i <= CEILING; i++) { move_corner(TREAT11, i, 9000); } }
static void other_leaf(void) { move_corner(CATHY3, FRONT_LOW, 10400); }
static void less_door(void) { p16(&level[CATHY3], ptr(&level[CATHY3], find_tree(&level[CATHY3], 2)) + LEAF_COUNT, 4); }
static void other_picture(void) { int i; for (i = 0; i < 2 * LEAF_PIECES; i++) { memcpy(entry_at(&level[CATHY3], i), entry_at(&level[CATHY3], 0), ENTRY_SIZE); } }
static void no_sword(void) { rename_object(CATHY3, "srdoor", 1); }
static void no_blast(void) { rename_object(CATHY3, "comcath", 1); }
static void no_scene(void) { p16(&level[CATHY3], find_event(&level[CATHY3], 1), 9); }
static void no_sound(void) { p32(&level[CATHY3], ptr(&level[CATHY3], L_SOUND_LIST) + SFXMKR_ID, 1); }

static void test_refusals(void)
{
    static const struct { const char *name; void (*change)(void); const char *why; } row[] =
    {
        { "a treat11 with scripts", has_scripts, "scripts already" }, { "a treat11 without a signal", no_signal, "no signal" }, { "one more group", more_groups, "arch" },
        { "another wall picture", other_stone, "arch" }, { "a landing that does not go past the door", short_landing, "arch" }, { "another corner of a leaf", other_leaf, "door" },
        { "a leaf with two pieces", less_door, "door" }, { "another picture of the door", other_picture, "pictures" }, { "no place for the stab", no_sword, "scene" },
        { "no effect", no_blast, "scene" }, { "no scene", no_scene, "scene" }, { "no sound", no_sound, "sounds" }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        const char *why;

        scenario = row[i].name;
        make_rooms();
        row[i].change();
        why = change_rooms(level, room, sounds);
        CHECK((why != NULL) && (strstr(why, row[i].why) != NULL));
    }
}

int main(void)
{
    test_door();
    test_landing();
    test_passage();
    test_wall_at_the_cut();
    test_pictures();
    test_script();
    test_objects();
    test_refusals();
    free_units();
    free_rooms();
    printf("PASS retreat seal\n");

    return 0;
}
