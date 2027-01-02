/*
 * The levels of the game's E3 demo, which Soul Reaver 1 & 2 Remastered has as loose
 * files (AREA_E3, OBJECT_E3).
 *
 * The launcher's "Load E3 Demo" converts its 74 rooms (area_convert.h) into the folder
 * "e3" next to the game, with an index as a prototype's maps have. The game serves
 * them in the same way (EarlierAreas=e3 in rewraithed.ini, port/src/mod_files.c). The demo has no scripts.
 */
#ifndef REWRAITHED_E3_LEVELS_H
#define REWRAITHED_E3_LEVELS_H

#include "lost_levels.h"
#include "proto_areas.h"     /* E3_AREAS, and its folder */

#define E3_LEVEL_COUNT  15

/* Where the player can start. Not all rooms are open from the hub */
extern const LostLevel e3_levels[E3_LEVEL_COUNT];

/* 1 if the demo's rooms are converted already, by this version of the conversion */
int e3_levels_ready(void);

/* Converts the demo from the Remaster folder. Returns 1 when done. If not, `report` says what went wrong */
int e3_levels_extract(const char *remaster, LostLevelsProgress progress, void *ctx, char *report, size_t reportSize);

#endif
