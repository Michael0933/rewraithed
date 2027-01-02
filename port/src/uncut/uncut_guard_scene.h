/*
 * -uncut: the scene before the fight with the tomb's guardian is shorter (uncut_guard_scene.c).
 */
#ifndef REWRAITHED_UNCUT_GUARD_SCENE_H
#define REWRAITHED_UNCUT_GUARD_SCENE_H

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

/* The disc's boss2 with the shorter scene: 1, or 0 with no file. `report` tells what it made, or why not. */
int uncut_guard_scene(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

#endif
