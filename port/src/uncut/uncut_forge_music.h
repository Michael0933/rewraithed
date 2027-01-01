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
 * file that it reads, it returns 0 and gives none, and `report` names that file. */
int uncut_forge_music(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

struct MusicPiece;      /* uncut_music.h */

/* Gives `add` the two files of Dumah's area with the Stone Forge's music. The pieces are
 * their control tracks. Nothing without the Abbey's files, which `read` gives. */
void uncut_stone_forge_music(const struct MusicPiece *material, const struct MusicPiece *spectral, UncutReadFile read, UncutAddFile add, void *ctx);

#endif
