#ifndef PORT_UNCUT_PRIESTESS_H
#define PORT_UNCUT_PRIESTESS_H

#include "common.h"

/* -uncut: the Priestess' fight (port/src/uncut/uncut_priestess.c) */

/* The room's script (uncut_priestess_scene.c) leads her with SETPIECE and reads her answer with SPECIALINFO. The
 * numbers of the orders are those of the February 16, 1999 prototype. Each order clears her answers. */
enum
{
    PRIESTESS_SIGNAL = 1,
    PRIESTESS_CAST = 3,
    PRIESTESS_WAKE = 5,
    PRIESTESS_FLEE = 6,
    PRIESTESS_PLEAD             /* at the door. This port's own */
};

enum
{
    PRIESTESS_SIGNALLED = 1,
    PRIESTESS_ALONE = 2,        /* the wave is dead */
    PRIESTESS_HURT = 4,
    PRIESTESS_AT_DOOR = 8,
    PRIESTESS_ANSWERS = 0xF,
    /* A scene that holds Raziel where he is follows these. She gives them only while it can. */
    PRIESTESS_CUES = PRIESTESS_SIGNALLED | PRIESTESS_ALONE | PRIESTESS_AT_DOOR,
    /* where she is, also after an order: neither is her balcony */
    PRIESTESS_SOUTH = 0x10,
    PRIESTESS_NORTH = 0x20
};

/* Plan markers of a gallery: where she appears (0), and then her way to its door. The last one is the door. */
#define PRIESTESS_PLACE(ledge, place)   ((ledge) + (place))

/* Her sounds. Her bank (uncut_priestess_object.c) has Kain's barrier and his teleport, and the Water Forge's for her
 * hand sign. Her cries have numbers that no build uses. */
#define PRIESTESS_HUM_SFX       398
#define PRIESTESS_APPEAR_SFX    405
#define PRIESTESS_VANISH_SFX    406
#define PRIESTESS_SIGN_SFX      442

enum
{
    PRIESTESS_CRY_HURT = 480, PRIESTESS_CRY_ALONE, PRIESTESS_CRY_RUNS, PRIESTESS_CRY_KNOCKS, PRIESTESS_CRY_KNOCKS_AGAIN,
    PRIESTESS_CRY_NO, PRIESTESS_CRY_PLEASE, PRIESTESS_CRY_DIES
};

/* The room's new events */
enum
{
    PRIESTESS_FIGHT_EVENT = 4,
    PRIESTESS_TALK_EVENT = -1,
    PRIESTESS_SOUTH_EVENT = -2,
    PRIESTESS_NORTH_EVENT = -3
};

#define PRIESTESS_WAVE          1       /* the fight's variable with the waves so far */
#define PRIESTESS_ENTRANCE_EVENT 3      /* of the Lost Levels. Its variable 0 is 1 from the shutting gate on */
#define PRIESTESS_HALL          -29835  /* the room's streamUnitID */

/* The event of the hall's gate. Its variable 0 is 0 until her defeat, then 1 and one more for each open upper door.
 * Her end sets PRIESTESS_DOOR_EXISTS too: a save without it is from before undrct25's door (uncut_under_priestess.c).
 * PRIESTESS_POSSESSED is 1 after Raziel has possessed an enemy in the hall (uncut_sacrifice.c). */
#define PRIESTESS_GATE_EVENT    1
#define PRIESTESS_DOOR_EXISTS   1       /* the variables */
#define PRIESTESS_POSSESSED     2

/* The terrain groups of the hall's upper doors */
#define PRIESTESS_NORTH_GROUP   7
#define PRIESTESS_SOUTH_GROUP   8

/* the steps of the fight's variable 0 that the scenes set */
#define PRIESTESS_CALLED    3       /* her signal for the first wave is over, and a scene still holds Raziel */
#define PRIESTESS_DEFEATED  9
#define PRIESTESS_DIES      11      /* until the end of the reward */

/* UniqueIDs of the monsters that the script calls. No save has them. The last two are the worshippers at the levers. */
#define PRIESTESS_PRISONERS     6700
#define PRIESTESS_WORSHIPPER    (PRIESTESS_PRISONERS + 11)      /* the first of the two */
#define PRIESTESS_WORSHIPPERS   2
#define PRIESTESS_ID            6790    /* hers: a save from before the fight has an older record of her */

/* MonsterTranslateAnim (MONAPI.c): gives the Lost Levels' priests object its function table */
void port_uncut_priestess_bind(Object *object);

/* RazielQuery (RAZIEL.c): 1 in her hall, and 0 without -uncut or for NULL */
int port_uncut_in_priestess_hall(const Instance *instance);

/* MON_DamageEffect (MONSTER.c): 1 while she possesses this monster. It shows red dots then. One that a wraith brought
 * back shows blue ones. Raziel cannot take her servant (uncut_possession.c). */
int port_uncut_priestess_servant(Instance *instance);

#endif
