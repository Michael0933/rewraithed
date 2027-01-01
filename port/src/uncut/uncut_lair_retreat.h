/*
 * -uncut: the door of Kain's Retreat (uncut_retreat_door.c). uncut_lair_retreat.c has the way up to it.
 */
#ifndef REWRAITHED_UNCUT_LAIR_RETREAT_H
#define REWRAITHED_UNCUT_LAIR_RETREAT_H

#include "uncut_script.h"   /* Drm, Bank */

#define RETREAT_DOOR_ID 6694    /* the UniqueID of the marker in the middle of the door */

/* The door of `d`, retreat7, opens, with the sounds of the disc's skinnr14 (`wall`), which go into the
 * empty bank `sounds`. 1, or 0. */
int retreat_door(Drm *d, Drm *wall, const Bank *wallSounds, Bank *sounds);

#endif
