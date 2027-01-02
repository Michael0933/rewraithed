/*
 * -uncut: the forges' own music, as a music file (uncut_forge_music.c).
 */
#ifndef REWRAITHED_UNCUT_FORGE_MUSIC_H
#define REWRAITHED_UNCUT_FORGE_MUSIC_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

/* the variable of an area's music that says if its forge was used, as in the Abbey's music */
#define FORGE_SOLVED    116

/* Gives `add` the music files that the forges' rooms name, made from the disc's. Without a
 * file that it reads, it returns 0 and gives none, and `report` names that file. Without uwma or
 * uwsp it returns 1, only the Fire Glyph's piece is not there, and `report` names the file too. */
int uncut_forge_music(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

struct MusicPiece;      /* uncut_music.h */

enum { SPIRIT_FORGE, FIRE_FORGE, SUNLIGHT_FORGE, SOUND_FORGE, STONE_FORGE, FORGES };

/* Gives `add` the two files of a forge's area with the forge's music too. The pieces are their
 * control tracks. `read` gives the Abbey's files. readMay gives those of May's disc, or is NULL. Without it
 * there is no third part, and no second one in the spectral realm. Without one of the files this gives none and returns
 * the name of that file. Else NULL. */
const char *uncut_area_forge_music(int forge, const struct MusicPiece *material, const struct MusicPiece *spectral, UncutReadFile read, UncutReadFile readMay, UncutAddFile add, void *ctx);

#endif
