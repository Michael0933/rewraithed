#ifndef PORT_UNCUT_DAYLIGHT_H
#define PORT_UNCUT_DAYLIGHT_H

#include "common.h"

/* -uncut: the time of day (port/src/uncut/uncut_daylight.c) */

/* the world's light (GAMELOOP.c, STREAM.c, port/src/hasm/hasm_vm.c) */
void port_daylight_load(StreamUnit *unit);
void port_daylight_update(void);
void port_daylight_tint(Level *level, long *r, long *g, long *b);
void port_daylight_shift(Level *level);
void port_daylight_vertex(Level *level, TVertex *v);

/* the sun on vampires (MONLIB.c) */
int port_daylight_sun(void);

/* A held fledgling follows Raziel out while the sun does not burn (MON_ValidUnit in MONLIB.c) */
void port_daylight_free(Instance *instance);

/* The people of the Human Citadel at night (port/src/uncut/uncut_citadel_night.c). STREAM.c calls
 * the first before the room's objects load. INSTANCE.c asks the second. It answers 1 and sets
 * `*deleted` for a record that it deleted. */
void port_citadel_load(StreamUnit *unit);
int port_citadel_forgets(SavedIntroWithIntro *saved, Intro *intro, int *deleted);

/* 1 for a room whose rays shine at night too */
int port_daylight_always(const Level *level);

/* the night mixes (RAZIEL.c) */
long port_daylight_music(Level *level);

/* the memory card (SAVEINFO.c, port/src/uncut/uncut_saves.c): the minute of the day is
 * in the save's flags from this bit on */
#define SAVE_MINUTE_SHIFT   4

void port_daylight_save(void);
void port_daylight_restore(void);

#endif
