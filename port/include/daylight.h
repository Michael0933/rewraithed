/* The day and night cycle (port/src/daylight.c) */
#ifndef REWRAITHED_DAYLIGHT_H
#define REWRAITHED_DAYLIGHT_H

#include "common.h"

/* The player's choice, 0 or 1. -uncut has its own. port_daylight_update applies a change. */
int *port_daylight_option(void);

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

/* 1 for a room whose rays shine at night too */
int port_daylight_always(const Level *level);

/* the night mixes (RAZIEL.c) */
long port_daylight_music(Level *level);

/* the part of the day for a script (EVENT.c), as GAMELOOP_GetTimeOfDay */
int port_daylight_script(void);

/* The memory card (SAVEINFO.c, port/src/uncut/uncut_saves.c): the minute of the day is in the
 * save's flags from SAVE_MINUTE_SHIFT on. SAVE_NOT_UNCUT is with it in a save without -uncut. */
#define SAVE_MINUTE_SHIFT   4
#define SAVE_NOT_UNCUT      0x8000

void port_daylight_save(void);
void port_daylight_restore(void);

#endif
