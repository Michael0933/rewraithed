/*
 * -uncut: the moving water of the Smokestack (uncut_february_water.c).
 */
#ifndef REWRAITHED_UNCUT_FEBRUARY_WATER_H
#define REWRAITHED_UNCUT_FEBRUARY_WATER_H

#include "uncut_image.h"    /* Drm */

/* Copies of the water's pictures go into the texture block `image` of each room that shows mrlock4 or
 * mrlock6: those two, mrlock5, mrlock10, mrlock11 and mrlock13. 1, or 0 for a place that is not blank. */
int february_pictures(unsigned char *image);

/* The water of `d` moves. 1, or 0 for a room that has moving pictures. */
int february_water(Drm *d);

#endif
