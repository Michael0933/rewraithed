/*
 * -uncut: the files that its builders make at start-up (uncut_files.c). Each function
 * does nothing without -uncut.
 */
#ifndef REWRAITHED_UNCUT_FILES_H
#define REWRAITHED_UNCUT_FILES_H

/* before all other files: the rooms that change, and the fights of Kain, Turel and the
 * Priestess */
void port_uncut_files_first(void);

/* right before the Lost Levels' own files: the rooms that change in them, and their music */
void port_uncut_files_lost(void);

/* after the mods folder, whose files come first: the Spirit Glyph's icon, the bosses'
 * music, and the objects that get something from the April disc */
void port_uncut_files_last(void);

#endif
