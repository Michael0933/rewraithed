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

#endif
