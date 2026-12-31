/*
 * -uncut: the Reaver's door of the disc's cathy3 at another place (uncut_reaver_door.c). It opens for the
 * amplified Reaver alone.
 */
#ifndef REWRAITHED_UNCUT_REAVER_DOOR_H
#define REWRAITHED_UNCUT_REAVER_DOOR_H

#include "uncut_link.h"
#include "uncut_stage.h"

#define REAVER_DOOR_THICK       324
#define REAVER_DOOR_HIGH        (2 * TILE)

typedef struct
{
    short foot[3];              /* of the seam between the leaves, at their front */
    short turned;               /* who stands before the door looks to -y (0) or to -x (1) */
    short width;                /* of a leaf */
    short group;                /* the terrain group of the leaf to his left. The other leaf has the next one */
    short slams;                /* 1: the leaves can also open and slam (REAVER_LEAF_*) */
    short id;                   /* the first of its UniqueIDs. Nobody can kill what has them */
    short event, open;          /* the variable `open` of this event of the room is 0 while a stab can open the door */
} ReaverDoor;

/* What the UniqueIDs are for. The sounds are no object */
enum { REAVER_SWORD, REAVER_BLAST, REAVER_LEAF, REAVER_LOOK = REAVER_LEAF + 2, REAVER_SOUNDS = REAVER_LOOK + 2, REAVER_IDS };

/* Its objects in the stage, and the paths of reaver_door_opens: two cuts have a camera and a target each */
#define REAVER_DOOR_OBJECTS     REAVER_SOUNDS
#define REAVER_DOOR_CAMERAS     4

/* The frames of a leaf's path for a door that slams. In the frames before them it opens as in the scene of the stab */
enum { REAVER_LEAF_SHUT = 100, REAVER_LEAF_OPEN = 160, REAVER_LEAF_SLAMMED = 170 };

/* The two leaves join the room, which has all groups before them. `push` is added to TFace.sortPush of the leaves.
 * Call it after the last change of the walls. 1, or 0. */
int reaver_door_hang(Drm *d, Drm *cathedral, const ReaverDoor *door, int push);

/* The room's bank gets the sounds. 1, or 0. */
int reaver_door_sounds(Drm *d, Drm *cathedral, const ReaverDoor *door, Bank *bank, const Bank *cathedralBank);

/* What the leaves hang on, the place for the stab, and its effect */
void reaver_door_objects(Stage *s, Drm *cathedral, const ReaverDoor *door);

/* The scene of the stab, up to the open door. The caller gives Raziel back */
void reaver_door_opens(Stage *s, Drm *cathedral, const ReaverDoor *door);

/* The leaves go to the sides with their sounds, and no scene */
void reaver_door_slides(Stage *s, Drm *cathedral, const ReaverDoor *door);

/* --- words, for a ReaverDoor that is no pointer --- */

#define REAVER_DOOR_OPEN(d)     VARIABLE(EVENT_NO((d).event), (d).open)
#define REAVER_LEAF_WAY(d, i)   OBJ((d).id + REAVER_LEAF + (i)), ATTR(ATTR_SPLINE)
#define REAVER_LEAF_AT(d, i, n) REAVER_LEAF_WAY(d, i), ATTR(ATTR_FRAME), NUM(n), SET
#define REAVER_LEAVES(d)        SHOW(GROUP_NO((d).group)), SHOW(GROUP_NO((d).group + 1))

/* The leaves are neither drawn nor solid. A load can add a leaf's way to the place that the save has, in cathy3
 * too, or find it half open. So no script trusts its place. */
#define REAVER_NO_LEAF(d, i)    OBJ(GROUP_NO((d).group + (i))), ATTR(ATTR_HIDE), NUM(1), SET
#define REAVER_NO_LEAVES(d)     REAVER_NO_LEAF(d, 0), REAVER_NO_LEAF(d, 1)

/* srdoor is the place for the stab. In the last frame of its path it is away, so that he cannot stab the door */
#define REAVER_SWORD_AT(d, n)   OBJ((d).id + REAVER_SWORD), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(n), SET
#define REAVER_NO_SWORD(d)      REAVER_SWORD_AT(d, 5)

/* The door is shut, and he can open it */
#define REAVER_DOOR_SHUT(d) \
    BECOMES(REAVER_DOOR_OPEN(d), 0), REAVER_LEAVES(d), REAVER_LEAF_AT(d, 0, 0), REAVER_LEAF_AT(d, 1, 0), REAVER_SWORD_AT(d, 0)

/* A condition: he has stabbed the door with the amplified Reaver. The stab comes first: a script that reads it also
 * forgets it, so one with the plain Reaver does not count later */
#define REAVER_DOOR_STABBED(d)  OBJ((d).id + REAVER_SWORD), ATTR(ATTR_INTERACTED), END, IS(REAVER_DOOR_OPEN(d), 0), HAS_ABILITY(9)    /* ABILITY_AMPLIFIED_REAVER */

#endif
