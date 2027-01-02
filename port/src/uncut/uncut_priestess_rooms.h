/*
 * -uncut: what the two builders of the Priestess' hall share (undrct17): the numbers of its objects, its cameras and
 * the words of her script.
 */
#ifndef REWRAITHED_UNCUT_PRIESTESS_ROOMS_H
#define REWRAITHED_UNCUT_PRIESTESS_ROOMS_H

#include "uncut_priestess.h"
#include "uncut_stage.h"

/* UniqueIDs. No save has these objects */
enum
{
    WORSHIPPER_1 = PRIESTESS_WORSHIPPER, WORSHIPPER_2,  /* at the levers */
    DOOR_SOUND_ID,                          /* the marker of the doors' sounds */
    HOST_ID, BLAST_ID, REWARD_SOUND_ID,
    HER_SPOT_ID = 6720, HER_HEAD_ID,        /* in the talk */
    GALLERY_ID,                             /* the objects of the two scenes of her end */
    WORSHIPPER_PLACE_ID = 7780,             /* the markers of the entrance */
    CAMERA_ID = 7790
};

/* The objects of a gallery, from GALLERY_ID on: first those of the south one, then those of the north one */
enum
{
    HER_PLACE, FAR_PLACE, FEET_PLACE, CLOSE_PLACE, BLOW_PLACE, EDGE, SOUL, FLASH, GALLERY_OBJECTS
};

#define FIRST_NUMBER    20      /* of each name. The room has marker 1 to 7 and campath 1 to 5 */
#define ENTRANCE_NUMBER 40      /* of the entrance's markers */

#define FIGHT           EVENT_NO(PRIESTESS_FIGHT_EVENT)
#define GATE            EVENT_NO(PRIESTESS_GATE_EVENT)

/* The retail form: without it, his run carries him off the place. It takes one tick at the start of a scene, and two
 * after a timer, because the stop makes a timer of its own. */
#define STOPS_RAZIEL    PLAYER, ATTR(ATTR_STOPCONTROL), END, PLAYER, ATTR(ATTR_SETACTION), NUM(3), SET, TIMER(1)
#define ORDER(n)        PIECE(PRIESTESS_ID, n)
#define HOLDS(o)        OBJ(o), ATTR(ATTR_STOPCONTROL), END
#define FREES(o)        OBJ(o), ATTR(ATTR_STARTCONTROL), END
#define PLAYS(o, row)   ANIMATION(o, row, ATTR_START)
#define REPEATS(o, row) ANIMATION(o, row, ATTR_PLAYLOOP)
#define COMES(o)        OBJ(o), ATTR(ATTR_INTRO), NUM(1), SET
#define WORSHIPPERS_COME \
    DESTROYS(WORSHIPPER_1, 0), DESTROYS(WORSHIPPER_2, 0), COMES(WORSHIPPER_1), COMES(WORSHIPPER_2)

/* The cameras of the short scenes in the fight. A gallery has two of a kind: south, then north */
typedef struct
{
    Setup gate, wide[2][2];                         /* of the first wave, of the second and of the third */
    Setup gathers, casts, servant, barrier;         /* her first spell */
    Setup balconyStun, stun[2];
} PriestessShots;

/* How many objects priestess_story puts on the stage. It makes the cameras of the fight, the talk, and the two scenes
 * of her end with the reward (uncut_priestess_story.c). `bank` gets the reward's sounds. 1, or 0. */
#define STORY_OBJECTS   114
int priestess_story(Stage *s, PriestessShots *shots, Drm *dumah, Bank *bank, const Bank *dumahBank);

#endif
