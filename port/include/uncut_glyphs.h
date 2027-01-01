/*
 * -uncut: the balance of the glyphs, and the Sunlight Glyph that blinds
 * (port/src/uncut/uncut_glyphs.c). Without -uncut each answer is the game's own.
 */
#ifndef PORT_UNCUT_GLYPHS_H
#define PORT_UNCUT_GLYPHS_H

#include "common.h"

/* what a glyph costs and how far it reaches (GLYPH.c), and the energy of its
 * pickup (SENSES.c) */
int port_uncut_glyph_cost(const char *costs, int glyph);
int port_uncut_glyph_range(const short *ranges, int glyph);
int port_uncut_glyph_energy(unsigned long ability, int energy);

/* the maximum of a loaded save (RAZIEL.c) */
int port_uncut_glyph_energy_max(unsigned long abilities, int most);

/* At start-up: the energy of the disc's pickups, for port_uncut_glyph_energy_max.
 * `read` gives a file as malloc'd data, or NULL. 0: a pickup is missing. */
int port_uncut_glyph_pickups(unsigned char *(*read)(void *ctx, const char *path, long *size), void *ctx);

/* the messages of the Stone and the Sunlight Glyph to the enemies near Raziel */
#define MSG_STONE 0x80002
#define MSG_SUNLIGHT 0x80006

/* 1 for a skinner under the ground, or on its way there. A stun would leave it out of Raziel's reach:
 * invisible, or cut off at the ground (halvePlane). */
int port_uncut_underground(const Instance *instance);

/* what Sunlight does to an enemy (MONMSG.c), also after a fall (MONSTER.c) */
int port_uncut_sunlight(const Instance *instance, long message);
int port_uncut_lands_blind(const MonsterVars *mv);

#endif
