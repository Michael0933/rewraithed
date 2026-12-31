/*
 * -uncut: a finished way behind the Priestess' hall (undrct17). Two spiral stairs (undrct24, undrct25) lead from the
 * hall's upper doors to an arch in the Human Citadel (city9). The Lost Levels have one filler picture there, and the
 * arch has no door in any build. So the looks and the door are this port's own.
 *
 *  - The two upper doors show the carved door of the cells. They lift behind the stone over them.
 *  - The stairs have the bricks, slabs and plaster of the Citadel. The front of a step is the edge of a slab.
 *  - The arch has a carved door too. A switch inside opens it for good, and a scene shows how it lifts. From the
 *    Citadel it is shut until then, so nobody comes in behind the Priestess.
 *  - A save in which she was dead before the door existed finds it open. He could have been on its other side.
 *  - The hall's gate and the doors of its cells do not show through the stone over them while they move. The game
 *    draws a face behind all that is nearer than its farthest corner (TFace.sortPush moves that place).
 *
 * The scene has the sounds of retail's huba4, as the hall's doors have them.
 * Called from uncut_undercity.c, after all other changes of these rooms.
 */
#include <math.h>
#include <stdlib.h>

#include "Libs/SDK.h"

#include "uncut_priestess.h"
#include "uncut_routes.h"
#include "uncut_squares.h"
#include "uncut_stage.h"

/* --- the pictures --- */

#define HALL            (1 << UNDRCT17)
#define STAIRS          (1 << UNDRCT24)
#define LAST_STAIRS     (1 << UNDRCT25)
#define CITADEL         (1 << CITY9)
#define NEAR_BOTH       (HALL | STAIRS | LAST_STAIRS | CITADEL)

enum { CARVED_LOW, CARVED_HIGH, HALL_LOW = 8, HALL_HIGH };       /* rows of pictures[]. The last two are where the hall has them */

/* The carved door is the hall's. The rest is the Citadel's, whose pictures have moved already. The hall's pictures and the
 * Priestess' own leave four places that are free in all blocks. So each stairs has a place of its own for the ceilings.
 * That of undrct25 is where its block has the Citadel's picture already. */
static const ImageMove pictures[] =
{
    { 112, 126, 64, 63, 0, 432, 254, 352, 128, 80, 201, LAST_STAIRS | CITADEL, HALL },
    { 96, 126, 64, 63, 0, 416, 254, 112, 127, 96, 201, LAST_STAIRS | CITADEL, HALL },
    { 144, 64, 64, 64, 0, 208, 254, 480, 157, 416, 209, NEAR_BOTH, CITADEL },           /* the bricks */
    { 128, 64, 64, 64, 0, 272, 254, 192, 158, 432, 246, NEAR_BOTH, CITADEL },           /* three slabs */
    { 128, 128, 64, 64, 0, 256, 254, 448, 157, 256, 252, NEAR_BOTH, CITADEL },
    { 112, 191, 64, 64, 0, 304, 254, 112, 0, 272, 252, NEAR_BOTH, CITADEL, 63 },
    { 32, 64, 64, 64, 0, 288, 255, 464, 157, 288, 252, HALL | STAIRS | LAST_STAIRS, CITADEL },      /* the plaster */
    { 32, 64, 64, 64, 0, 288, 255, 32, 64, 288, 255, 0, LAST_STAIRS },
    [HALL_LOW] = { 112, 126, 64, 63, 0, 432, 254, 112, 126, 432, 254, 0, HALL },
    [HALL_HIGH] = { 96, 126, 64, 63, 0, 416, 254, 96, 126, 416, 254, 0, HALL }
};
/* Nobody sees the door or the ceiling of undrct25 from undrct24, whose block has no place for them */
static const SharedImage flat[] =
{
    { UNDRCT25, STAIRS, 352, 128, 16, 63, 80, 201, 16 }, { UNDRCT25, STAIRS, 112, 127, 16, 63, 96, 201, 16 }
};
static const short filler[2] = { 112, 255 };            /* its colour table, in both stairs */

#define CITADEL_LOOK(plaster) \
    { RISER, CITADEL, 1, 1, { { 128, 64 } } }, \
    { WALL, CITADEL, 1, 1, { { 144, 64 } } }, \
    { FLOOR, CITADEL, 2, 2, { { 128, 64 }, { 128, 128 }, { 112, 191 }, { 128, 64 } } }, \
    { CEILING, plaster, 1, 1, { { 32, 64 } } }
static const SquareSet stairs[] = { CITADEL_LOOK(CITADEL) }, last_stairs[] = { CITADEL_LOOK(LAST_STAIRS) };

/* --- the carved doors --- */

#define DOOR_X          6935    /* the arch's middle, in undrct25 */
#define DOOR_Y          2163    /* 40 inside the doorway */
#define DOOR_GROUP      4       /* its terrain group: the next free one */
#define DOOR_SQUARES    2       /* in its width, and in its height */
#define SIDE_FACES      (DOOR_SQUARES * DOOR_SQUARES * 2)
#define LAST_COLUMN     63      /* of a picture of the door */
#define LAST_LINE       62

#define EVEN            5       /* a side is not flat: its corners are up to so far from its place */

/* One side of a door: a wall along the axis `along`. On the other axis it is at `at` */
typedef struct
{
    short group, along, at, middle, half, floor;
} Side;

/* each door has two sides: the one with the lower place, then the other one */
static const Side upper_door[] =
{
    { PRIESTESS_NORTH_GROUP, 0, 1748, 4762, 676, 3200 }, { PRIESTESS_NORTH_GROUP, 0, 2130, 4979, 640, 3200 },
    { PRIESTESS_SOUTH_GROUP, 1, 1780, -1069, 640, 3200 }, { PRIESTESS_SOUTH_GROUP, 1, 2167, -864, 688, 3200 }
};
static const Side arch_door = { DOOR_GROUP, 0, DOOR_Y, DOOR_X, TILE, 0 };

/* The side shows two pictures, one over the other: the rows `low` and `low` + 1 of the table. The right half is the mirror
 * of the left one. Returns how many faces. */
static int carve(Drm *d, const Side *side, int low)
{
    long face[GROUP_FACES];
    const int faces = list_group_faces(d, side->group, face, GROUP_FACES);
    int i, k, carved = 0;

    for (i = 0; (i < faces) && !d->bad; i++)
    {
        int at[3][3], texel[3][2], on = 1, high;
        const ImageMove *m;

        for (k = 0; k < 3; k++)
        {
            face_corner(d, ptr(d, T(d) + T_FACES) + face[i] * FACE_SIZE, k, at[k]);
            on = on && (abs(at[k][!side->along] - side->at) <= EVEN);
        }

        if (!on)
        {
            continue;
        }

        high = at[0][2] + at[1][2] + at[2][2] >= 3 * (side->floor + TILE);
        m = &pictures[low + high];

        for (k = 0; k < 3; k++)
        {
            texel[k][0] = LAST_COLUMN - MIN(abs(at[k][side->along] - side->middle) * LAST_COLUMN / side->half, LAST_COLUMN);
            texel[k][1] = LAST_LINE - MAX(at[k][2] - side->floor - high * TILE, 0) * LAST_LINE / TILE;
        }

        point_entry(d, own_entry(d, face[i]), m->toX, m->toY, m->toClutX, m->toClutY, texel);
        carved++;
    }

    return carved;
}

/* --- the order of drawing --- */

#define REACH           900     /* more than half of an arch, and than the way through it */
#define ARCH_TOP        1290    /* over the arches, and under the next tile of the walls */

/* A door in a deep arch: the middle of its front, and the way to the side that sees it */
typedef struct
{
    short group, x, y;
    signed char dx, dy;
} Doorway;

static const Doorway cell[] =
{
    { 1, 502, 60, 0, 1 }, { 2, 2835, 1075, -1, 1 }, { 3, 2816, 5769, -1, -1 },
    { 4, 558, 6716, 0, -1 }, { 5, -1822, 5716, 1, -1 }, { 6, -1791, 1098, 1, 1 }
};
static const Doorway arch = { DOOR_GROUP, DOOR_X, DOOR_Y, 0, -1 };

/* 1 for a face that is behind the door's front, and not farther than `deep` */
static int is_behind(Drm *d, long face, const Doorway *w, int deep)
{
    const double length = hypot(w->dx, w->dy);
    int at[3], k;

    for (k = 0; k < 3; k++)
    {
        double before;

        face_corner(d, face, k, at);
        before = ((at[0] - w->x) * w->dx + (at[1] - w->y) * w->dy) / length;

        if ((before > 1) || (before < -deep))
        {
            return 0;
        }
    }

    return 1;
}

/* As push_faces, for the room's own faces (group 0) that is_behind finds */
static int push_behind(Drm *d, const short (*box)[3], const Doorway *w, int deep, int by)
{
    const long tree = find_tree(d, 0);
    long leaf = ptr(d, tree + TREE_LEAVES);
    int pushed = 0, i;

    for (; (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(d, leaf + LEAF_COUNT); i++)
        {
            const long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;

            if (is_drawn(d, face) && face_in_box(d, face, box[0], box[1]) && is_behind(d, face, w, deep) && !d->bad)
            {
                d->body[face + FIELD(TFace, sortPush)] = (unsigned char)by;
                pushed++;
            }
        }
    }

    return pushed;
}

/* The builder divides the arch at the door's front: in one piece, it has no right value. The game draws the door `own` steps
 * of 16 earlier (TFace.sortPush), and what is behind it, up to `deep`, `behind` steps. The values are the best ones of a
 * calculation for five heights of each door. 1, or 0 for a room without the arch or the door. */
static int order_door(Drm *d, Drm *scratch, const Doorway *w, int deep, int own, int behind)
{
    const short box[2][3] = { { w->x - REACH, w->y - REACH, -20 }, { w->x + REACH, w->y + REACH, ARCH_TOP } };
    const short line[2][2] = { { w->x - w->dy, w->y + w->dx }, { w->x + w->dy, w->y - w->dx } };

    return cut_tiles(d, scratch, box[0], box[1], line[0], line[1]) && (push_behind(d, box, w, deep, behind) > 0) &&
        (push_faces(d, w->group, NULL, own) > 0);
}

/* The raised gate is only 23 behind the wall over its arch, so the game draws that wall later. The gate keeps its value.
 * It stays shut for the whole fight, and then the arch must not cover its edge. The wall stays in one piece. The lists of the
 * torches' light (VMObject) have its corners, and would not have new ones. Known limit: the wall covers a hand of Raziel
 * when he glides at it. A gate that the game draws earlier would not do that, but the arch would cover more of its edge. */
#define WALL_NEARER     10

static int cover_gate(Drm *d)
{
    static const short wall[2][3] = { { 3699, 2128, 600 }, { 3701, 4690, 2900 } };

    return push_faces(d, 0, wall, -WALL_NEARER) > 0;
}

/* An upper door is as thick as the wall, and the stone over it is not nearer. So the door would show in front of the stone
 * when it lifts. Its sides go back, and the stone covers them. */
#define DEEPER          40
#define STONE_NEARER    16      /* with 24 the stone vanishes near the camera */

/* The corners of the side go `by` along the other axis, also those that the rest of the door has in common with it */
static void set_back(Drm *d, const Side *side, int by)
{
    long face[GROUP_FACES];
    const int faces = list_group_faces(d, side->group, face, GROUP_FACES);
    int i;

    for (i = 0; (i < faces * 3) && !d->bad; i++)
    {
        const long corner = g16(d, ptr(d, T(d) + T_FACES) + face[i / 3] * FACE_SIZE + i % 3 * 2) & 0xFFFF;
        const long place = ptr(d, T(d) + T_VERTICES) + corner * VERTEX_SIZE + !side->along * 2;

        if (abs(g16(d, place) - side->at) <= EVEN)
        {
            p16(d, place, g16(d, place) + by);
        }
    }
}

/* 1, or 0 for a hall without the doors or the stone */
static int hang_upper_doors(Drm *d)
{
    int s, i;

    for (s = 0; s < COUNT(upper_door); s++)
    {
        const Side *side = &upper_door[s];
        short over[2][3];       /* the stone: as wide as the door, and up to two squares higher */

        for (i = 0; i < 2; i++)
        {
            const int out = i ? 1 : -1;

            over[i][side->along] = side->middle + out * (side->half + EVEN);
            over[i][!side->along] = side->at + out * EVEN;
            over[i][2] = side->floor + (i + 1) * DOOR_SQUARES * TILE + out;
        }

        if ((carve(d, side, HALL_LOW) != SIDE_FACES) || (push_faces(d, 0, over, -STONE_NEARER) == 0))
        {
            return 0;
        }

        set_back(d, side, (s & 1) ? -DEEPER : DEEPER);      /* the two sides of a door look away from each other */
    }

    return !d->bad;
}

static int order_hall(Drm *d, Drm *scratch)
{
    int i;

    for (i = 0; i < COUNT(cell); i++)
    {
        if (!order_door(d, scratch, &cell[i], 600, 16, 16))
        {
            return 0;
        }
    }

    return cover_gate(d);
}

/* --- the door to city9 --- */

/* The door in the shape of the arch, seen from both sides. 1, or 0 */
static int hang_door(Drm *d, Drm *scratch)
{
    /* the first corner is one of the room's: add_quads takes the first light from it */
    static const short corner[][3] =
    {
        { 6295, 2203, 0 }, { 6295, DOOR_Y, 0 }, { DOOR_X, DOOR_Y, 0 }, { 7575, DOOR_Y, 0 },
        { 6295, DOOR_Y, TILE }, { DOOR_X, DOOR_Y, TILE }, { 7575, DOOR_Y, TILE },
        { 6612, DOOR_Y, 1118 }, { DOOR_X, DOOR_Y, 1278 }, { 7251, DOOR_Y, 1118 }
    };
    /* the brick is only a picture that the room has: carve comes after it */
    static const Quad quad[] =
    {
        { { 1, 2, 5, 4 }, 480, 157 }, { { 2, 3, 6, 5 }, 480, 157 }, { { 4, 5, 8, 7 }, 480, 157 }, { { 5, 6, 9, 8 }, 480, 157 }
    };
    static const short low[3] = { 6290, DOOR_Y - 1, -1 }, high[3] = { 7580, DOOR_Y + 1, ARCH_TOP };
    const long corners = g32(d, T(d) + T_NUMVERTICES), faces = g32(d, T(d) + T_NUMFACES);

    if ((g32(d, T(d) + T_NUMTREES) != DOOR_GROUP) || !add_quads(d, corner, COUNT(corner), quad, COUNT(quad)))
    {
        return 0;
    }

    light_new(d, corners, faces);

    return (faces_to_group(d, DOOR_GROUP, low, high, NULL, 1) == SIDE_FACES) &&
        (carve(d, &arch_door, CARVED_LOW) == 2 * SIDE_FACES) && order_door(d, scratch, &arch, 60, 2, 4);
}

/* --- the scene --- */

enum { SWITCH = 7600, MOVER, SOUNDS, CAMERAS };         /* UniqueIDs */
#define OBJECTS         4       /* the switch, the door's way, and the two paths of the camera */
#define FIRST_PATH      3       /* the room has campath 2 */
#define DOOR_EVENT      2
#define PULL_TICKS      12      /* he lets go of the switch */
#define LIFT_TICKS      60
#define OPEN            VARIABLE(EVENT_NO(DOOR_EVENT), 0)       /* 1: for good */
#define HER_END(n)      VARIABLE(EVENT_THERE(PRIESTESS_GATE_EVENT), n)
/* The door is neither drawn nor solid. A load does not keep how far a door is on its way. */
#define NO_DOOR         OBJ(GROUP_NO(DOOR_GROUP)), ATTR(ATTR_HIDE), NUM(1), SET

static void add_door_scene(Stage *s)
{
    static const short place[3] = { 7532, 1800, 0 };
    static const PathKey lift[] = { { LIFT_TICKS, { DOOR_X, DOOR_Y, 0 } }, { 0, { DOOR_X, DOOR_Y, 2 * TILE } } };
    static const PathKey eye[] = STILL(6384, 0, 200), target[] = STILL(DOOR_X, DOOR_Y, 640);
    Drm *d = s->d;

    stage_put(s, SWITCH, "plswtch", 1, place, 3072);
    stage_way(s, MOVER, "spldum", 1, lift, 0);
    p32(d, find_tree(d, DOOR_GROUP) + TREE_MOVER, MOVER);
    add_object_name(d, "plswtch");
    add_object_name(d, "spldum");
    stage_event(s, DOOR_EVENT);

    /* her end sets both variables now, and only the first one before the door existed */
    WORDS(s, BECOMES(OPEN, 1));
    ACTION_IF(s, ROOM_LOADED, HER_END(0), NUM(1), AT_LEAST, END, IS(HER_END(PRIESTESS_DOOR_EXISTS), 0));

    /* in the same frame, this one sees what the first one set */
    WORDS(s, NO_DOOR);
    ACTION_IF(s, ROOM_LOADED, IS(OPEN, 1));

    WORDS(s, BECOMES(OPEN, 1), TIMER(PULL_TICKS), HOLDS_RAZIEL, TIMER(8));
    stage_shot(s, eye, target);
    WORDS(s, OBJ(MOVER), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(LIFT_TICKS), SET, SOUND(SOUNDS, 3, ATTR_START), END,
          TIMER(LIFT_TICKS), SOUND(SOUNDS, 1, ATTR_START), END, NO_DOOR, TIMER(10), FREES_RAZIEL);
    ACTION_IF(s, OBJ(SWITCH), ATTR(ATTR_SWITCHON), NUM(1), AND, IS(OPEN, 0));
}

/* --- all of it --- */

const char *under_priestess(Drm *level, const LinkRoom *room, Bank *sounds, Drm *scratch)
{
    static const short middle[3] = { DOOR_X, DOOR_Y, 600 };
    Drm *hall = &level[UNDRCT17], *last = &level[UNDRCT25];
    Stage s;

    if (!add_images(room, UNDERCITY_ROOMS, pictures, COUNT(pictures)))
    {
        return "no memory for the pictures of the cells' door and of city9";
    }

    flat_images(room, flat, COUNT(flat));

    if (!hang_upper_doors(hall) || !order_hall(hall, scratch))
    {
        return "the doors of undrct17 are not as expected";
    }

    if (!lay_squares(&level[UNDRCT24], filler, 0, stairs, pictures, COUNT(pictures), NULL) ||
        !lay_squares(last, filler, 0, last_stairs, pictures, COUNT(pictures), NULL))
    {
        return "the stairs of undrct24 or undrct25 are not as expected";
    }

    /* without the signal the door would be shut again when he comes back */
    if ((ptr(last, L_LOADED_SIGNAL) == 0) || !hang_door(last, scratch))
    {
        return "undrct25's arch is not as expected";
    }

    if (!bank_seed(&sounds[UNDRCT25], &sounds[HUBA4]) ||
        !add_sounds(last, SOUNDS, middle, &level[HUBA4], reward_marker(&level[HUBA4]), &sounds[UNDRCT25], &sounds[HUBA4]))
    {
        return "the sounds of huba4's door are not as expected";
    }

    stage_open(&s, last, OBJECTS, CAMERAS, FIRST_PATH);
    s.there = g32(hall, L_UNIT_ID);
    add_door_scene(&s);

    return stage_close(&s) ? NULL : "the scene of undrct25's door is not as expected";
}
