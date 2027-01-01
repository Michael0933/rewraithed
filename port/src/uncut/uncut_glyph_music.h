/*
 * -uncut: the tomb's piece at the Sound Glyph, as music files (uncut_glyph_music.c).
 */
#ifndef REWRAITHED_UNCUT_GLYPH_MUSIC_H
#define REWRAITHED_UNCUT_GLYPH_MUSIC_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

/* the variable of the tomb's music that says if Raziel has the Sound Glyph. No bank of the area uses it */
#define TOMB_SOLVED     114

/* Gives `add` the two music files of the tomb's area, made from the disc (readMain) and from
 * May's disc (readMay). Without one of the files that it reads, it returns 0 and gives
 * none, and `report` names that file. */
int uncut_glyph_music(UncutReadFile readMain, UncutReadFile readMay, UncutAddFile add, void *ctx,
                      char *report, size_t reportSize);

#endif
