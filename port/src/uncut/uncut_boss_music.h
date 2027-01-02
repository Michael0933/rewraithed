/*
 * -uncut: the themes of Turel and Dumah, as music files (uncut_boss_music.c).
 */
#ifndef REWRAITHED_UNCUT_BOSS_MUSIC_H
#define REWRAITHED_UNCUT_BOSS_MUSIC_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

/* the variable of the area's music that counts the flags of Turel's scenes. No bank uses it.
 * 1: in his first scene. 2: in his fight. 3: after it */
#define TUREL_COUNT     117

/* Gives `add` the two music files of each boss, made from the disc (readMain) and
 * from May's disc (readMay). Without one of the files that it reads, it returns 0 and gives
 * none, and `report` names that file. */
int uncut_boss_music(UncutReadFile readMain, UncutReadFile readMay, UncutAddFile add, void *ctx,
                     char *report, size_t reportSize);

#endif
