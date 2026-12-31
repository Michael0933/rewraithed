/* The files with the text of the voices, menus and hints (subtitle_files.c). */
#ifndef REWRAITHED_SUBTITLE_FILES_H
#define REWRAITHED_SUBTITLE_FILES_H

#include <stdio.h>

/* the voices of the disc, VOICE00.XA's first one is 0 */
#define SUBTITLE_VOICES 479

/* The Remaster's text file of each voice, without ".TXT". "" for a voice without one */
extern const char subtitle_names[SUBTITLE_VOICES][9];

/* 1 when the texts in this language (LANGUAGE_*) are copied, or the Remaster is in Steam. It reads
 * Steam's files, so it is not for each frame. */
int subtitle_files_found(int language);

/* The same, and it makes the copy when there is none: 1 when all texts are there. */
int subtitle_files_get(int language);

/* the copy from this folder of the Remaster (lost_levels_find_remaster) */
int subtitle_files_copy(const char *remaster, int language);

/* the language that the player's Remaster has in Steam. English when it is another one, or not known */
int subtitle_files_language(void);

/* the copied lines of the menus and hints, or NULL */
FILE *subtitle_file_strings(int language);

enum { SUBTITLE_ENTRIES = 32, SUBTITLE_FILE_SIZE = 2048 };

/* the text of a voice, the player's own file first. 0: it has none */
int subtitle_file_read(int voice, int language, char text[SUBTITLE_FILE_SIZE]);

typedef struct
{
    int from;               /* milliseconds */
    char *text;             /* it stays until the next one */
} SubtitleEntry;

/* Cuts the text of a file into its lines, "[minutes:seconds:thousandths] text": how many.
 * The first line can have no time, and is often the only one. */
int subtitle_file_entries(char *text, SubtitleEntry entries[SUBTITLE_ENTRIES]);

#endif
