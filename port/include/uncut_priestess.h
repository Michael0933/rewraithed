#ifndef PORT_UNCUT_PRIESTESS_H
#define PORT_UNCUT_PRIESTESS_H

#include "common.h"

/* -uncut: the Priestess' fight (port/src/uncut/uncut_priestess.c) */

/* The room's script (uncut_priestess_scene.c) leads her with SETPIECE and reads her
 * answer with SPECIALINFO. The numbers of the orders are those of the February 16, 1999
 * prototype. Each order clears her answers. */
enum
{
    PRIESTESS_SIGNAL = 1,
    PRIESTESS_CAST = 3,
    PRIESTESS_WAKE = 5,
    PRIESTESS_FLEE = 6
};

enum
{
    PRIESTESS_SIGNALLED = 1,
    PRIESTESS_ALONE = 2,        /* the wave is dead */
    PRIESTESS_HURT = 4,
    PRIESTESS_GAVE_UP = 8,
    PRIESTESS_ANSWERS = 0xF,
    /* A scene that holds Raziel where he is follows these. She gives them only while it can. */
    PRIESTESS_CUES = PRIESTESS_SIGNALLED | PRIESTESS_ALONE,
    /* where she is, also after an order: neither is her balcony */
    PRIESTESS_SOUTH = 0x10,
    PRIESTESS_NORTH = 0x20
};

/* Plan markers of a gallery: where she appears (0), and then her way to its door. The last
 * one is the door. */
#define PRIESTESS_PLACE(ledge, place)   ((ledge) + (place))

/* Her sounds (uncut_priestess_object.c has the bank): Kain's barrier, his teleport, and the
 * cries of a village woman */
#define PRIESTESS_HUM_SFX       398
#define PRIESTESS_APPEAR_SFX    405
#define PRIESTESS_VANISH_SFX    406
#define PRIESTESS_HURT_SFX      436
#define PRIESTESS_DEATH_SFX     437

/* The room's new events, and two steps of the fight's variable 0 that the scenes set */
enum
{
    PRIESTESS_FIGHT_EVENT = 4,
    PRIESTESS_TALK_EVENT = -1,
    PRIESTESS_SOUTH_EVENT = -2,
    PRIESTESS_NORTH_EVENT = -3
};

/* The event of the hall's gate. Its variable 0 is 0 until her defeat, then 1 and one more for each open upper door. Her end sets
 * PRIESTESS_DOOR_EXISTS too: a save without it is from before undrct25's door (uncut_under_priestess.c). */
#define PRIESTESS_GATE_EVENT    1
#define PRIESTESS_DOOR_EXISTS   1       /* the variable */

/* The terrain groups of the hall's upper doors */
#define PRIESTESS_NORTH_GROUP   7
#define PRIESTESS_SOUTH_GROUP   8

#define PRIESTESS_CALLED    3       /* her signal for the first wave is over, and a scene still holds Raziel */
#define PRIESTESS_DEFEATED  9

/* The cameras of the fight. The first six are for the cells. The next ones show her when the wave
 * is dead, and then her first spell. The target of each has an ID that is PRIESTESS_SHOTS higher. */
enum
{
    PRIESTESS_STUN_BALCONY = 6, PRIESTESS_STUN_SOUTH, PRIESTESS_STUN_NORTH,
    PRIESTESS_SPELL_GATHERS, PRIESTESS_SPELL_CASTS, PRIESTESS_SPELL_STRIKES, PRIESTESS_SPELL_SERVANT, PRIESTESS_SHOTS
};

/* UniqueIDs of the monsters that the script calls. No save has them. The last one is the
 * worshipper at the switches of the upper doors. */
#define PRIESTESS_PRISONERS 6700
#define PRIESTESS_GUARD     (PRIESTESS_PRISONERS + 11)
#define PRIESTESS_ID        6790    /* hers: a save from before the fight has an older record of her */
#define PRIESTESS_CAMERAS   (PRIESTESS_ID + 1)

/* MonsterTranslateAnim (MONAPI.c): gives the Lost Levels' priests object its
 * function table */
void port_uncut_priestess_bind(Object *object);

/* MON_DamageEffect (MONSTER.c): 1 while she possesses this monster. It shows red
 * dots then. One that a wraith brought back shows blue ones. Raziel cannot take her
 * servant (uncut_possession.c). */
int port_uncut_priestess_servant(Instance *instance);

#endif
