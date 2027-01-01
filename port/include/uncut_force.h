#ifndef PORT_UNCUT_FORCE_H
#define PORT_UNCUT_FORCE_H

#include "common.h"

/* -uncut: the plain and the amplified force (port/src/uncut/uncut_force.c) */

#define ABILITY_AMPLIFIED_FORCE 0x100

/* Which of the two Raziel has. Both are 0 without -uncut. */
int port_uncut_force_amplified(void);
int port_uncut_force_plain(void);

/* PhysObGetWeapon (PHYSOBS.c): the damage and the push of a projectile */
PhysObWeaponAttributes *port_uncut_force_weapon(Instance *instance, PhysObWeaponAttributes *weapon);

/* GetPhysObCollisionType (PHYSOBS.c): how fast a hit throws an enemy */
int port_uncut_force_throw(void);

/* MON_DefaultMessageHandler (MONMSG.c) and MON_LaunchMonster (MONLIB.c): marks
 * an enemy that the plain force throws. `speed` is 0 when no projectile threw
 * it. */
void port_uncut_force_mark(Instance *instance, int speed);

/* MON_ImpactEntry (MONSTER.c): the damage of a wall that a thrown enemy hits */
int port_uncut_force_impact(Instance *instance);

/* FX_StartInstanceEffect (FX.c): 0 for the plain projectile, which has no
 * ripples */
int port_uncut_force_ripples(Instance *instance);

/* CollidePhysicalObject (PHYSOBS.c): a projectile does not fly through the bars of this room. A spirit still
 * walks through them. The block behind undrct12's bars is for Raziel to push. */
int port_uncut_force_stops(const Level *level);

/* February's AbsorbPhysOb: a projectile glides to segment `node` of `Force`
 * and shrinks to nothing in `time` (of GameTracker.timeMult) */
void port_uncut_absorb(Instance *instance, int time, Instance *Force, int node);

/* FX_DrawFField (FX.c): how many steps a force field takes in this frame */
int port_uncut_field_ticks(void);

#endif
