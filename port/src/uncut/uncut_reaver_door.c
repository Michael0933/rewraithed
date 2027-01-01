/*
 * -uncut: the door that opens for the Reaver, at another place than in the disc's cathy3. It is not needed there when
 * Zephon comes before Kain (uncut_pillars_way.c). The scene of the stab has the disc's effect, sounds and times,
 * with cameras of this port.
 *
 * The door stands at 45 degrees in cathy3, and straight at the new places. The room that gets it closes the rest of
 * its arch, and gives the door a place for its three pictures.
 *
 * Called from uncut_retreat_seal.c, and for the arena of the third Kain fight from uncut_kain3_arena.c and uncut_kain3_fight.c.
 */
#include <stdlib.h>

#include "Libs/SDK.h"

#include "uncut_reaver_door.h"

#define LEAF_CORNERS    12
#define SLIDE_TIME      90      /* frames: the scene plays the leaves to this one */
#define LEAF_TURNS      5       /* frames from the open leaf to the key that no script uses */
#define DOOR_SOUNDS     1805    /* cathy3's sound marker */
#define DOOR_SCENE      5       /* the action of cathy3's event 1 */

/* A place at the door: so far to the left of who stands before it, before the front of the leaves, and over the floor */
static void door_at(const ReaverDoor *door, int left, int before, int over, short at[3])
{
    at[0] = (short)(door->foot[0] + (door->turned ? before : left));
    at[1] = (short)(door->foot[1] + (door->turned ? -left : before));
    at[2] = (short)(door->foot[2] + over);
}

/* Leaf `k` of cathy3's door, whose front is at the seam's foot (10300, -6338). 1, or 0. */
static int hang_leaf(Drm *d, Drm *cathedral, const ReaverDoor *door, int k)
{
    static const short low[3] = { 9700, -6900, 16600 }, high[3] = { 11100, -5500, 17950 };
    static const int same_place[3];
    const int outer = (k == 0) ? door->width : -door->width;
    short corner[LEAF_CORNERS][3], side[2][3];
    CornerMove move[LEAF_CORNERS];
    int box[6], i, a;

    if (!take_some(d, door->group + k, cathedral, 1 + k, same_place, NULL) || (list_corners(d, low, high, corner, LEAF_CORNERS) != LEAF_CORNERS))
    {
        return 0;
    }

    for (i = 0; i < LEAF_CORNERS; i++)
    {
        const int x = corner[i][0] - 10300, y = corner[i][1] + 6338;
        short to[3];

        door_at(door, (abs(y - x) < 780) ? 0 : outer, (x + y > 250) ? -REAVER_DOOR_THICK : 0, (corner[i][2] - 16640 + TILE / 2) / TILE * TILE, to);

        for (a = 0; a < 3; a++)
        {
            move[i].at[a] = corner[i][a];
            move[i].by[a] = (short)(to[a] - corner[i][a]);
        }
    }

    if (!move_corners(d, door->group + k, move, LEAF_CORNERS, 0))
    {
        return 0;
    }

    /* move_corners only widens the bounds, by more than they can hold for such a long way */
    door_at(door, 0, 0, 0, side[0]);
    door_at(door, outer, -REAVER_DOOR_THICK, REAVER_DOOR_HIGH, side[1]);

    for (a = 0; a < 3; a++)
    {
        box[a] = MIN(side[0][a], side[1][a]);
        box[3 + a] = MAX(side[0][a], side[1][a]);
    }

    put_bounds(d, ptr(d, find_tree(d, door->group + k) + TREE_LEAVES), box);

    return 1;
}

int reaver_door_hang(Drm *d, Drm *cathedral, const ReaverDoor *door, int push)
{
    long faces = g32(d, T(d) + T_NUMFACES), corners = g32(d, T(d) + T_NUMVERTICES);

    add_empty_groups(d, door->group - 1, 2);

    if (!hang_leaf(d, cathedral, door, 0) || !hang_leaf(d, cathedral, door, 1))
    {
        return 0;
    }

    light_new(d, corners, faces);

    for (; (faces < g32(d, T(d) + T_NUMFACES)) && !d->bad; faces++)
    {
        d->body[ptr(d, T(d) + T_FACES) + faces * FACE_SIZE + FIELD(TFace, sortPush)] += push;
    }

    return !d->bad;
}

int reaver_door_sounds(Drm *d, Drm *cathedral, const ReaverDoor *door, Bank *bank, const Bank *cathedralBank)
{
    short at[3];

    door_at(door, 0, 0, REAVER_DOOR_HIGH / 2, at);

    return add_sounds(d, door->id + REAVER_SOUNDS, at, cathedral, DOOR_SOUNDS, bank, cathedralBank);
}

/* The way of leaf `i`, which moves its terrain group. A group stands where the path of its mover starts, so the path starts with
 * the shut door. */
static void put_way(Stage *s, const ReaverDoor *door, int i)
{
    /* The leaves go as far as they are wide. No script goes to the third key, `over`. A path is a curve through all of its keys
     * (put_path). So the leaves have their full speed at once from REAVER_LEAF_SHUT on. With a slow start Raziel would
     * walk into them. */
    const int shut = door->width / 2, open = shut + door->width, over = shut - door->width / 12, id = door->id + REAVER_LEAF + i;
    const struct { int frames, side; } way[] =
    {
        { SLIDE_TIME, shut }, { door->slams ? LEAF_TURNS : 0, open }, { REAVER_LEAF_SHUT - SLIDE_TIME - LEAF_TURNS, over },
        { REAVER_LEAF_OPEN - REAVER_LEAF_SHUT, shut }, { REAVER_LEAF_SLAMMED - REAVER_LEAF_OPEN, open }, { 0, shut }
    };
    PathKey path[COUNT(way)];
    int k;

    for (k = 0; k < COUNT(way); k++)
    {
        path[k].frames = (short)way[k].frames;
        door_at(door, (i == 0) ? way[k].side : -way[k].side, 0, 0, path[k].at);
    }

    stage_way(s, id, "spldum", i + 1, path, 0);
    p32(s->d, find_tree(s->d, door->group + i) + TREE_MOVER, id);
}

void reaver_door_objects(Stage *s, Drm *cathedral, const ReaverDoor *door)
{
    short at[3];
    int i;

    /* srdoor's path starts at (-34, -36) from its place, and that is 49 in front of the door */
    door_at(door, 0, 49, 3, at);
    at[0] += 34;
    at[1] += 36;
    stage_take(s, cathedral, "srdoor", 1, door->id + REAVER_SWORD, 1, at, door->turned ? 1024 : 2048);
    door_at(door, 0, 2, 414, at);
    stage_take(s, cathedral, "comcath", 1, door->id + REAVER_BLAST, 1, at, 0);

    for (i = 0; i < 2; i++)
    {
        put_way(s, door, i);
        door_at(door, (i == 0) ? 578 : -438, (i == 0) ? -64 : -89, 681, at);
        stage_put(s, door->id + REAVER_LOOK + i, "marker", i + 1, at, 0);
    }

    add_object_name(s->d, "srdoor");
    add_object_name(s->d, "comcath");
    add_object_name(s->d, "spldum");
}

/* one block of the disc's scene: the effect of the stab, or how the door opens */
static void plays(Stage *s, Drm *cathedral, const ReaverDoor *door, const Piece *piece)
{
    const Part part[] =
    {
        { EVENT_ID_INSTANCE, "srdoor", 1, (short)(door->id + REAVER_SWORD) }, { EVENT_ID_INSTANCE, "comcath", 1, (short)(door->id + REAVER_BLAST) },
        { EVENT_ID_INSTANCE, "spldum", 2, (short)(door->id + REAVER_LEAF) }, { EVENT_ID_INSTANCE, "spldum", 3, (short)(door->id + REAVER_LEAF + 1) },
        { EVENT_ID_INSTANCE, NULL, DOOR_SOUNDS, (short)(door->id + REAVER_SOUNDS) }
    };

    stage_pieces(s, cathedral, 1, DOOR_SCENE, part, COUNT(part), piece, 1);
}

/* The camera goes from `eye[0]` to `eye[1]`, and looks at `target`. The places are at the door */
static void shot(Stage *s, const ReaverDoor *door, int ticks, const short eye[2][3], const short target[3])
{
    PathKey from[2] = { { (short)ticks } }, to[2] = { { 1 } };
    int i;

    for (i = 0; i < 2; i++)
    {
        door_at(door, eye[i][0], eye[i][1], eye[i][2], from[i].at);
        door_at(door, target[0], target[1], target[2], to[i].at);
    }

    stage_shot(s, from, to);
}

void reaver_door_opens(Stage *s, Drm *cathedral, const ReaverDoor *door)
{
    static const Piece stab = { NO_OWN, 9, ATTR_UNHIDE, 14, ATTR_STARTEFFECT }, shakes_open = { NO_OWN, 24, ATTR_SHAKE, 31, ATTR_TIMER };
    static const short near_eye[2][3] = { { -714, 2035, 452 }, { -714, 2035, 452 } }, near_target[3] = { 26, 175, 362 };
    static const short front_eye[2][3] = { { 316, 2935, 152 }, { 186, 2435, 282 } }, front_target[3] = { 0, -165, 582 };

    WORDS(s, BECOMES(REAVER_DOOR_OPEN(*door), 1), PLAYER, ATTR(ATTR_STOPCONTROL), END, GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END);
    shot(s, door, 1, near_eye, near_target);
    WAIT(s, 40);
    plays(s, cathedral, door, &stab);
    WORDS(s, LOOKS_AT(door->id + REAVER_LOOK), TIMER(34), LOOKS_AT(door->id + REAVER_LOOK + 1), TIMER(26), LOOKS_AHEAD);
    shot(s, door, 110, front_eye, front_target);
    plays(s, cathedral, door, &shakes_open);
    WORDS(s, REAVER_NO_LEAVES(*door), TIMER(20), GONE(door->id + REAVER_BLAST));
}

void reaver_door_slides(Stage *s, Drm *cathedral, const ReaverDoor *door)
{
    static const Piece slides_open = { NO_OWN, 25, ATTR_SOUND, 30, ATTR_PLAY };

    plays(s, cathedral, door, &slides_open);
    WORDS(s, TIMER(SLIDE_TIME), REAVER_NO_LEAVES(*door));
}
