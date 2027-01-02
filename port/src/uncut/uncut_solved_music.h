/*
 * -uncut: the disc's themes of forges and glyph rooms, also after the solving (uncut_solved_music.c).
 */
#ifndef REWRAITHED_UNCUT_SOLVED_MUSIC_H
#define REWRAITHED_UNCUT_SOLVED_MUSIC_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

/* the variables of the areas' music that say if a room's puzzle was solved */
enum { SMOKESTACK_SOLVED = 111, STONE_SOLVED = 112, WATER_SOLVED = 115 };

/* Gives `add` the disc's files of solved_rooms (uncut_music.h) with their part for a solved puzzle. Without one of them it
 * returns 0 and gives the others, and `report` names it. */
int uncut_solved_music(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

#endif
