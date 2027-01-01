/*
 * -uncut: the Priestess' piece in the music files of her area (uncut_priestess_music.c).
 */
#ifndef REWRAITHED_UNCUT_PRIESTESS_MUSIC_H
#define REWRAITHED_UNCUT_PRIESTESS_MUSIC_H

/* the variable of the area's music that is 1 while the piece plays. No bank of the discs uses it */
#define PRIESTESS_MUSIC 102

#ifdef REWRAITHED_UNCUT_MUSIC_H
/* `control` are the control tracks of the area's two files, material and spectral. They become those of the files with
 * the piece, which are in `file`. The caller has checked the files that it reads (plma and plsp). */
void uncut_priestess_music(Piece control[2], Out file[2], UncutReadFile read, void *ctx);
#endif

#endif
