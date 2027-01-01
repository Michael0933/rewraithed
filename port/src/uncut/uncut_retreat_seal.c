/*
 * -uncut: the door for the Reaver between treat11 and treat12. Behind it is the way to the bridge
 * and the Cathedral's Pinnacle. It opens only for the amplified Reaver, which Raziel has after the third Kain fight
 * (uncut_kain3_scene.c). The plain one goes into it, and nothing happens.
 *
 * The door is that of the disc's cathy3, which is not needed there when Zephon comes before Kain
 * (uncut_pillars_way.c). No build has a door at this place, so the place and the stone around the door
 * are this port's.
 *
 *  - The door stands at 45 degrees in cathy3 and straight here. Its arch is wider and higher, so it
 *    gets a lintel and two jambs.
 *  - The floor and the walls end at the door. In one piece they would hide its foot, and the open door
 *    would show through them.
 *  - Who comes from the other side finds it open. An old save can have him there.
 *
 * The leaves and the scene of the stab are in uncut_reaver_door.c.
 * Called from uncut_routes.c, after the third Kain fight: without the fight nothing would open the door.
 */
#include "Libs/SDK.h"

#include "uncut_reaver_door.h"
#include "uncut_routes.h"

enum { TREAT11, TREAT12, RETREAT1, CATHY3, FILES };

/* --- pictures --- */

#define STONE_X         304     /* treat11's wall, 63 texels wide and high */
#define STONE_Y         167
#define STONE_LAST      62
#define IN_BLOCKS       (1 << TREAT11 | 1 << TREAT12)

/* The upper and the lower half of a leaf. The third row is the plain stone of its edges, which is
 * treat11's wall here. */
static const ImageMove moves[] =
{
    { 352, 64, 64, 64, 0, 80, 219, 48, 126, 176, 251, IN_BLOCKS, 1 << CATHY3 },
    { 112, 64, 64, 64, 0, 80, 212, 208, 126, 192, 251, IN_BLOCKS, 1 << CATHY3 },
    { 352, 0, 64, 64, 0, 80, 220, STONE_X, STONE_Y, 304, 255, 0, 1 << CATHY3, 63 }
};

/* From retreat1 the door is a few points at the top of the stairs, and its block has no place for the pictures */
static const SharedImage flat[] =
{
    { TREAT11, 1 << RETREAT1, 48, 126, 16, 64, 176, 251, 16 },
    { TREAT11, 1 << RETREAT1, 208, 126, 16, 64, 192, 251, 16 }
};

/* --- the door --- */

#define LEFT            974     /* the arch, as seen from the stairs */
#define RIGHT           -945
#define FLOOR_Z           6698
#define TOP             7978    /* of the door */
#define FRONT           -4700   /* of the stone. The door is in the middle of it */
#define BACK            -5080
#define LEAF_FRONT      -4735
#define LEAF_BACK       (LEAF_FRONT - REAVER_DOOR_THICK)
#define MIDDLE          14
#define LEAF_WIDTH      780
#define JAMB_LEFT       (MIDDLE + LEAF_WIDTH)
#define JAMB_RIGHT      (MIDDLE - LEAF_WIDTH)

#define FIRST_LEAF      2       /* the terrain groups */
/* TFace.sortPush. In cathy3 the stone beside the leaves has 15, and so have the leaves in front. With that much the
 * next room shows through the jambs of the open door. So the stone has less, and the leaves come nearer to stay
 * before it. The floor has cathy3's value. */
#define FARTHER         7
#define FARTHER_FLOOR   35
#define LEAVES_NEARER   10

static const short all_low[3] = { RIGHT - 1, -5087, FLOOR_Z - 8 }, all_high[3] = { LEFT + 1, -4349, 8621 };    /* the landing */

/* The leaves go to the sides as far as they are wide. Their edges end in the jambs' plane then: behind it they would show through the jambs */
static const ReaverDoor door = { .foot = { MIDDLE, LEAF_FRONT, FLOOR_Z }, .width = LEAF_WIDTH, .group = FIRST_LEAF, .id = 7450, .event = 1, .open = 0 };

/* The landing's faces up to `high` are divided at `y`. 1, or 0. */
static int cut_across(Drm *d, Drm *scratch, const short high[3], short y)
{
    const short line[2][2] = { { RIGHT, y }, { LEFT, y } };

    return cut_tiles(d, scratch, all_low, high, line[0], line[1]);
}

/* The landing's tiles end at the front of the stone, and the strips of the walls behind the jambs go. 1, or 0. */
static int part_landing(Drm *d, Drm *scratch)
{
    static const short left_low[3] = { LEFT - 1, -5087, FLOOR_Z - 8 }, left_high[3] = { LEFT + 1, FRONT, TOP + 3 };
    static const short right_low[3] = { RIGHT - 1, -5087, FLOOR_Z - 8 }, right_high[3] = { RIGHT + 1, FRONT, TOP + 3 };

    return cut_across(d, scratch, all_high, FRONT) && (drop_faces(d, left_low, left_high) > 0) && (drop_faces(d, right_low, right_high) > 0);
}

/* The faces from `first` on show the wall's picture, one for each tile */
static void lay_stone(Drm *d, long first)
{
    static const short origin[3] = { RIGHT, BACK, FLOOR_Z };
    int at[3][3], k, c;

    for (; (first < g32(d, T(d) + T_NUMFACES)) && !d->bad; first++)
    {
        long face = ptr(d, T(d) + T_FACES) + first * FACE_SIZE, entry;
        Tex x;
        int level;              /* the axis that the face looks along */

        for (k = 0; k < 3; k++)
        {
            face_corner(d, face, k, at[k]);
        }

        for (level = 0; (level < 2) && ((at[0][level] != at[1][level]) || (at[0][level] != at[2][level])); level++)
        {
        }

        entry = drawn_entry(d, face, &x);

        for (c = 0; c < 2; c++)
        {
            const int axis = (c == 0) ? (level == 0) : 1 + (level != 2);
            const int tile = ((at[0][axis] + at[1][axis] + at[2][axis]) / 3 - origin[axis]) / TILE * TILE + origin[axis];

            for (k = 0; k < 3; k++)
            {
                int texel = MIN((at[k][axis] - tile) * STONE_LAST / TILE, STONE_LAST);

                d->body[entry + k * 4 + c] = (unsigned char)((c == 0) ? (STONE_X & 63) * 4 + texel : STONE_Y + STONE_LAST - texel);
            }
        }
    }
}

/* The stone around the door: the lintel fills the arch, whose walls lean in more at its back. 1, or 0. */
static int build_frame(Drm *d)
{
    enum { ROW = FLOOR_Z + TILE };
    static const short lintel[][3] =
    {
        { LEFT, -5086, FLOOR_Z },         /* a corner of the room */
        { LEFT, FRONT, TOP }, { 334, FRONT, TOP }, { -305, FRONT, TOP }, { RIGHT, FRONT, TOP },
        { RIGHT, FRONT, 8315 }, { -641, FRONT, 8619 }, { -305, FRONT, 8619 }, { 334, FRONT, 8619 }, { 670, FRONT, 8619 }, { LEFT, FRONT, 8315 },
        { LEFT, BACK, TOP }, { 334, BACK, TOP }, { -305, BACK, TOP }, { RIGHT, BACK, TOP },
        { RIGHT, BACK, 7983 }, { -310, BACK, 8618 }, { 339, BACK, 8618 }, { LEFT, BACK, 7983 }
    };
    static const Quad lintel_quad[] =
    {
        { { 1, 2, 8, 10 }, STONE_X, STONE_Y, 63 }, { { 10, 8, 9, 9 }, STONE_X, STONE_Y, 63 }, { { 2, 3, 7, 8 }, STONE_X, STONE_Y, 63 },
        { { 3, 4, 5, 7 }, STONE_X, STONE_Y, 63 }, { { 7, 5, 6, 6 }, STONE_X, STONE_Y, 63 },
        { { 12, 11, 18, 17 }, STONE_X, STONE_Y, 63 }, { { 13, 12, 17, 16 }, STONE_X, STONE_Y, 63 }, { { 14, 13, 16, 15 }, STONE_X, STONE_Y, 63 },
        { { 11, 12, 2, 1 }, STONE_X, STONE_Y, 63 }, { { 12, 13, 3, 2 }, STONE_X, STONE_Y, 63 }, { { 13, 14, 4, 3 }, STONE_X, STONE_Y, 63 }
    };
    /* each jamb: the wall and the edge in front, then the edge and the wall behind, in three heights */
    static const short jambs[][3] =
    {
        { LEFT, -5086, FLOOR_Z },
        { LEFT, FRONT, FLOOR_Z }, { JAMB_LEFT, FRONT, FLOOR_Z }, { JAMB_LEFT, BACK, FLOOR_Z }, { LEFT, BACK, FLOOR_Z },
        { LEFT, FRONT, ROW }, { JAMB_LEFT, FRONT, ROW }, { JAMB_LEFT, BACK, ROW }, { LEFT, BACK, ROW },
        { LEFT, FRONT, TOP }, { JAMB_LEFT, FRONT, TOP }, { JAMB_LEFT, BACK, TOP }, { LEFT, BACK, TOP },
        { RIGHT, BACK, FLOOR_Z }, { JAMB_RIGHT, BACK, FLOOR_Z }, { JAMB_RIGHT, FRONT, FLOOR_Z }, { RIGHT, FRONT, FLOOR_Z },
        { RIGHT, BACK, ROW }, { JAMB_RIGHT, BACK, ROW }, { JAMB_RIGHT, FRONT, ROW }, { RIGHT, FRONT, ROW },
        { RIGHT, BACK, TOP }, { JAMB_RIGHT, BACK, TOP }, { JAMB_RIGHT, FRONT, TOP }, { RIGHT, FRONT, TOP }
    };
    enum { SIDES = 3, ROWS = 2, JAMBS = 2, JAMB_QUADS = SIDES * ROWS * JAMBS };
    Quad jamb_quad[JAMB_QUADS];
    long faces = g32(d, T(d) + T_NUMFACES), corners = g32(d, T(d) + T_NUMVERTICES);
    int i;

    for (i = 0; i < JAMB_QUADS; i++)
    {
        const int low = 1 + i / (SIDES * ROWS) * 12 + i / SIDES % ROWS * 4 + i % SIDES;
        const Quad side = { { (unsigned char)low, (unsigned char)(low + 1), (unsigned char)(low + 5), (unsigned char)(low + 4) }, STONE_X, STONE_Y, 63 };

        jamb_quad[i] = side;
    }

    if (!add_quads(d, lintel, COUNT(lintel), lintel_quad, COUNT(lintel_quad)) || !add_quads(d, jambs, COUNT(jambs), jamb_quad, JAMB_QUADS))
    {
        return 0;
    }

    lay_stone(d, faces);
    light_new(d, corners, faces);

    return !d->bad;
}

/* The game draws a face behind all that is nearer than its farthest corner. One from the front of the stone to its
 * back would change places with the leaves. As in cathy3, the sides of the passage are divided at both faces of
 * the leaves. The floor under the door is drawn first, then what is beside and behind the leaves. 1, or 0. */
static int divide_passage(Drm *d, Drm *scratch)
{
    static const short passage[3] = { LEFT + 1, FRONT, TOP }, behind[3] = { LEFT + 1, LEAF_FRONT, TOP }, floor[3] = { LEFT + 1, FRONT, FLOOR_Z + 8 };
    long i;

    if (!cut_across(d, scratch, passage, LEAF_FRONT) || !cut_across(d, scratch, passage, LEAF_BACK))
    {
        return 0;
    }

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int under = face_in_box(d, face, all_low, floor);

        if (is_drawn(d, face) && (under || face_in_box(d, face, all_low, behind)))
        {
            d->body[face + FIELD(TFace, sortPush)] = under ? FARTHER_FLOOR : FARTHER;
        }
    }

    return !d->bad;
}

/* 1, or 0 */
static int build_door(Drm *d, Drm *cathedral, Drm *scratch)
{
    return (g32(d, T(d) + T_NUMTREES) == FIRST_LEAF + 1) && (find_tree(d, FIRST_LEAF - 1) != 0) && part_landing(d, scratch) && build_frame(d) &&
        divide_passage(d, scratch) && reaver_door_hang(d, cathedral, &door, -LEAVES_NEARER);
}

/* --- the script --- */

/* The first event of the room */
static void add_script(Stage *s, Drm *cathedral)
{
    stage_event(s, 1);
    WORDS(s, REAVER_NO_SWORD(door), REAVER_NO_LEAVES(door));
    ACTION_IF(s, IS(REAVER_DOOR_OPEN(door), 1), ROOM_LOADED);

    reaver_door_opens(s, cathedral, &door);
    WORDS(s, FREES_RAZIEL);
    ACTION_IF(s, REAVER_DOOR_STABBED(door));

    WORDS(s, BECOMES(REAVER_DOOR_OPEN(door), 1));
    reaver_door_slides(s, cathedral, &door);
    ACTION_IF(s, IS(REAVER_DOOR_OPEN(door), 0), PLAYER, ATTR(ATTR_INUNIT), OBJ(ROOM_THERE), AND);
}

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    Drm *d = &level[TREAT11], *cathedral = &level[CATHY3];
    Stage s;

    /* without the signal the door would be shut again when he comes back */
    if ((ptr(d, L_EVENTS) != 0) || (ptr(d, L_LOADED_SIGNAL) == 0))
    {
        return "treat11 has scripts already, or no signal for its load";
    }

    if (!move_images(room, FILES, moves, COUNT(moves)))
    {
        return "the pictures of cathy3's door are not as expected";
    }

    flat_images(room, flat, COUNT(flat));

    if (!build_door(d, cathedral, &level[TREAT12]))
    {
        return "treat11's arch or cathy3's door is not as expected";
    }

    if (!bank_seed(&sounds[TREAT11], &sounds[CATHY3]) || !reaver_door_sounds(d, cathedral, &door, &sounds[TREAT11], &sounds[CATHY3]))
    {
        return "the sounds of cathy3's door are not as expected";
    }

    stage_open(&s, d, REAVER_DOOR_OBJECTS + REAVER_DOOR_CAMERAS, door.id + REAVER_IDS, 1);
    s.there = hash_unit("treat12");
    reaver_door_objects(&s, cathedral, &door);
    add_script(&s, cathedral);

    return stage_close(&s) ? NULL : "the scene of cathy3's door is not as expected";
}

const Route retreat_seal_route =
{
    {
        { "treat11", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS }, { "treat12", NULL, NULL, READ_LEVEL | NEW_BLOCK }, { "retreat1", NULL, NULL, NEW_BLOCK },
        { "cathy3", NULL, NULL, READ_LEVEL | READ_BLOCK | READ_SOUNDS | MOVE_PICTURES }
    },
    FILES, change_rooms
};
