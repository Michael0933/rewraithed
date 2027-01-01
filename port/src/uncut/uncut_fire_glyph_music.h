/*
 * -uncut: the Fire Glyph's piece in the files of Kain's music (uncut_fire_glyph_music.c).
 */
#ifndef REWRAITHED_UNCUT_FIRE_GLYPH_MUSIC_H
#define REWRAITHED_UNCUT_FIRE_GLYPH_MUSIC_H

/* the variable of the Underworld's music that says if Raziel has the glyph of the room, as in the Sunlight Glyph's.
 * Kain's music does not use it */
#define GLYPH_SOLVED    110

#ifdef REWRAITHED_UNCUT_MUSIC_H
/* `control` are the control tracks of Kain's two files, material and spectral. They become those of the files with
 * the piece, which are in `file`. Without one of the disc's files that it reads, they stay, and the name of that
 * file comes back. Else NULL. */
const char *uncut_fire_glyph_music(Piece control[2], Out file[2], UncutReadFile read, void *ctx);
#endif

#endif
