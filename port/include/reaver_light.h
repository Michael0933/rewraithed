/* The light of a Reaver's bolt (port/src/qol.c), and what the colours of the bolts share with it
 * (port/src/uncut/uncut_reaver_bolt.c). */
#ifndef PORT_REAVER_LIGHT_H
#define PORT_REAVER_LIGHT_H

#include "common.h"

/* the number of the Reaver that fired this projectile, or 0 for anything else */
int port_qol_projectile_reaver(const Instance *instance);

/* the largest of the three channels of a colour, at least 1 */
int port_qol_brightest_channel(unsigned long color);

#endif
