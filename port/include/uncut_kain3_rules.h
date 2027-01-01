#ifndef PORT_UNCUT_KAIN3_RULES_H
#define PORT_UNCUT_KAIN3_RULES_H

#include "common.h"

/* -uncut: the rules of the third Kain fight (port/src/uncut/uncut_kain3_rules.c), for kain.c. Each one
 * is the game's own outside of the arena. */

#define KAIN3_ARENA     "retreat3"      /* Level.worldName */

/* 1 if the blow with the Reaver is a hit (KAIN_Message) */
int port_kain3_counts(const Instance *kain);

/* how long he charges, in frames (KAIN_CombatEntry, KAIN_Combat, KAIN_ChargeUp) */
int port_kain3_charge(const Instance *kain);

/* 1 if he has had all hits (KAIN_HitEntry, KAIN_Hit). `retail` is the game's answer */
int port_kain3_beaten(const Instance *kain, int retail);

/* he comes to a new place (KAIN_Teleport) */
void port_kain3_moves(const Instance *kain);

/* --- the lock of the door to it (port/src/uncut/uncut_kain3_lights.c) --- */

#define KAIN3_HALL      "retreat7"      /* Level.worldName */
#define KAIN3_LIGHTS    6
#define KAIN3_LIGHT_ID  7800            /* the UniqueID of the first one */

/* the hall's events: a light has one of three variables of two events */
enum { KAIN3_LIGHT_EVENT = 2, KAIN3_LOCK_EVENT = 4 };
enum { KAIN3_ON_DOOR, KAIN3_FLIES, KAIN3_IN_BOWL };
#define KAIN3_WIDE      2               /* the variable of KAIN3_LOCK_EVENT that is 1 for the still picture's lens */

/* each frame: the flames of the lights */
void port_kain3_lights(void);

/* the lens of a scripted camera at a cut (CAMERA_SetMode). `retail` is the game's */
int port_kain3_lens(int retail);

#endif
