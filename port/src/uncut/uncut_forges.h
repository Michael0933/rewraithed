/*
 * -uncut: the Sunlight Forge as forge6, in bonus1's place (uncut_sunlight_forge.c).
 */
#ifndef REWRAITHED_UNCUT_FORGES_H
#define REWRAITHED_UNCUT_FORGES_H

#include "uncut_image.h"   /* UncutReadFile, UncutAddFile */

/* forge6's files and conecte1's changed ones: 1, or 0 with why in `report` (on
 * success, what was made). The Lost Levels' forge6 is read by its game path too
 * (the caller finds it). */
int uncut_sunlight_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

#endif
