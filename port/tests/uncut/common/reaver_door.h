/* A small cathy3 with the Reaver's door, for the builders that hang it somewhere else (uncut_reaver_door.c). Only the places, the
 * counts and the numbers by which the builder finds a thing are the game's. */
#ifndef REWRAITHED_TEST_REAVER_DOOR_H
#define REWRAITHED_TEST_REAVER_DOOR_H

#include "small_room.h"

#define DOOR_MARKER     1805    /* the UniqueID of the sound marker, which the test gives */

/* The door at 45 degrees. Leaf 0 goes to one side of the seam, leaf 1 to the other one: front, back, lid, sole, and the edge at the seam */
#define DOOR_SEAM_X     10300
#define DOOR_SEAM_Y     -6338
#define DOOR_SOLE       16640
#define ALONG(k)        ((k) ? 560 : -545)      /* no leaf is exactly as wide as the builder makes it */
#define P(k, a, b, h)   { DOOR_SEAM_X + (a) * ALONG(k) + (b) * 225, DOOR_SEAM_Y - (a) * ALONG(k) + (b) * 231, DOOR_SOLE + (h) * 640 }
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
static const Piece4 door_piece[] = { LEAF_0, LEAF_1, { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 100, 0 }, { 0, 100, 0 } }, 0, NULL } };
static const SmallObject door_object[] =
{
    { "srdoor", 1, 910, { 10000, -6000, 16640 }, 0 }, { "comcath", 1, 911, { 10000, -6000, 17000 }, 0 }, { "spldum", 2, 912, { 1, 2, 3 }, 1 }, { "spldum", 3, 913, { 4, 5, 6 }, 1 }
};

/* Statement n of the scene is a wait, but for the two blocks that the builder takes. They have words of the test's own */
static void give_door_scene(Drm *d)
{
    enum { ACTION_WITH_IT = 5 };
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
    long ev = add_event(d, 1), unit = g32(d, L_UNIT_ID);
    int i;

    for (i = 0; i < 4; i++)
    {
        event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 910 + i);
    }

    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, DOOR_MARKER);

    for (i = 0; i <= ACTION_WITH_IT; i++)
    {
        add_action(d, ev, NULL, 0, (i == ACTION_WITH_IT) ? scene : none, (i == ACTION_WITH_IT) ? COUNT(scene) : COUNT(none), NULL);
    }
}

/* The room of door_piece and door_object, with two groups, gets the leaves as groups, their sortPush, and the scene */
static void give_door(Drm *d)
{
    static const int box[6];
    long leaf;
    int i;

    for (i = 0; i < 4 * LEAF_PIECES; i++)
    {
        const int piece = i / 2 % LEAF_PIECES;

        d->body[ptr(d, T(d) + T_FACES) + i * FACE_SIZE + 7] = (piece < BACK_LOW || piece >= EDGE_LOW) ? 15 : (piece < LID) ? 35 : 0;
    }

    for (i = 0; i < 2; i++)
    {
        put_tree(d, 1 + i, i * LEAF_PIECES * 2, LEAF_PIECES * 2, box, 0, 1 + i);
    }

    leaf = ptr(d, ptr(d, T(d) + T_TREES));
    p32(d, leaf + LEAF_FACES, ptr(d, T(d) + T_FACES) + 4 * LEAF_PIECES * FACE_SIZE);
    p16(d, leaf + LEAF_COUNT, 2);
    give_door_scene(d);
}

#endif
