#ifndef PORT_UNCUT_POSSESSION_H
#define PORT_UNCUT_POSSESSION_H

#include "common.h"

/* -uncut: Raziel's possession ability (port/src/uncut/uncut_possession.c) */

/* The debug menus of both February 1999 prototypes have it (POSSESS), and no room gives
 * it. Here the Priestess' soul does (uncut_priestess_story.c). */
#define ABILITY_POSSESSION 0x80

#define CMD_FEED        0x0040  /* a game command (GAMEPAD's translation of the pad): Circle */

#define CMD_AIM         0x0C00  /* L2 + R2 */

#define MAGIC_MONSTER   0xACE00065  /* MonsterAttributes.magicnum */

#define STAYS_AWAKE     0x80    /* flags2: also far from the camera (INSTANCE_DeactivateFarInstances) */

#define SOUL_BLUE       0x802020    /* blue, green, red: the shield and the bolt's ring */

/* The living monster with this introUniqueID, or NULL */
Instance *port_uncut_living_monster(long id);

/* The monster that Raziel aims at, or NULL */
Instance *port_uncut_aimed_monster(void);

/* The bolt arrives: Raziel leaves his body for `monster` */
void port_uncut_possess(Instance *monster);

/* 1 for the monster that he controls */
int port_uncut_is_possessed(Instance *instance);

/* 1 while Raziel is out of his body */
int port_uncut_raziel_away(void);

/* GAMEPAD_Process (GAMEPAD.c), after it reads the pad */
void port_uncut_frame(GameTracker *gameTracker);

/* RazielPost (RAZIEL.c): a cutscene takes Raziel (1), or gives him back to the player (0) */
void port_uncut_cutscene(int on);

/* MON_IdleMessageHandler (MONMSG.c): 1 when the message was a command for the monster that he
 * controls */
int port_uncut_monster_message(Instance *instance, Message *message);

/* MON_Projectile (MONSTER.c): that monster fires straight ahead */
void port_uncut_fire_missile(Instance *instance, MonsterMissile *missileDef);

/* His bolt (port/src/uncut/uncut_possession_bolt.c) */

enum
{
    BOLT_NONE,
    BOLT_HELD,
    BOLT_THROWN,    /* until it leaves his hand */
    BOLT_FLIES,     /* to the monster */
    BOLT_MISSES
};

/* One frame of the bolt, and what it does. `before`: the buttons of the last frame, also of one in the
 * pause. Raziel has no controls while it is thrown and flies. */
int port_uncut_bolt_frame(long held, long before);

/* The bolt goes out */
void port_uncut_bolt_drop(void);

/* ProcessHealth (HEALTH.c): Raziel's pose with the bolt and out of his body,
 * where nothing hurts him */
void port_uncut_raziel_body(Player *player, RazielData *data);

#endif
