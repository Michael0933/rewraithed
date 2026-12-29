/*
 * -uncut: the way from the Smokestack up to Kain's Retreat
 * (uncut_lair_retreat.c).
 */
#ifndef REWRAITHED_UNCUT_LAIR_RETREAT_H
#define REWRAITHED_UNCUT_LAIR_RETREAT_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */
#include "uncut_script.h"   /* Bank */

/* The Lost Levels' lair2, lair32, lair33, retreat6 and retreat7 with the link and its
 * scenes. Also the textures that the Retreat's rooms show of each other. The
 * scenes come from the disc's cathy15 and cathy8, and the sounds of retreat7's door
 * from skinnr14. `read` gives them too. It gives the files to `add` and returns 1,
 * and `report` tells what it made. Otherwise it adds no file and returns 0, and
 * `report` tells why. */
int uncut_lair_retreat(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

/* The door of `d`, retreat7, opens (uncut_retreat_door.c), with the sounds of the disc's
 * skinnr14 (`wall`), which go into the empty bank `sounds`. 1, or 0. */
int retreat_door(Drm *d, Drm *wall, const Bank *wallSounds, Bank *sounds);

#endif
