/* The files with the text of the voices, menus and hints (subtitle_files.c). */
#ifndef REWRAITHED_SUBTITLE_FILES_H
#define REWRAITHED_SUBTITLE_FILES_H

#include <stdio.h>

/* the voices of the disc, VOICE00.XA's first one is 0 */
#define SUBTITLE_VOICES 479

/* the folder of each language (LANGUAGE_*), here and in the Remaster */
extern const char *const subtitle_folders[];

/* The Remaster's text file of each voice, without ".TXT". "" for a voice without one */
extern const char subtitle_names[SUBTITLE_VOICES][9];

/* A copy of the Remaster's files for a language, in "lost\<folder>\<language>". The texts have one, and so
 * have the voices (voice_files.c). `end` is the ending of the name, with its dot. */
void language_copy_path(const char *folder, int language, const char *name, const char *end, char *out, size_t size);

/* copies one file of the folder `from` of the Remaster: 1 when it is there */
int language_copy_file(const char *remaster, const char *from, const char *folder, int language, const char *name, const char *end);

/* marks the copy as complete, after its last file */
int language_copy_complete(const char *folder, int language);

/* 1 when the copy is complete, or the Remaster is in Steam. It reads Steam's files, so it is not for each frame. */
int language_copy_found(const char *folder, int language);

/* The same, and `copy` makes the copy when there is none: 1 when it is complete. */
int language_copy_get(const char *folder, int language, int (*copy)(const char *remaster, int language));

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

/* the whole file, or "" when it is missing: 1 when it is there */
int subtitle_file_load(const char *path, char text[SUBTITLE_FILE_SIZE]);

typedef struct
{
    int from;               /* milliseconds */
    char *text;             /* it stays until the next one */
} SubtitleEntry;

/* Cuts the text of a file into its lines, "[minutes:seconds:thousandths] text": how many.
 * The first line can have no time, and is often the only one. */
int subtitle_file_entries(char *text, SubtitleEntry entries[SUBTITLE_ENTRIES]);

/* Times the texts for a voice of another language. `spoken` has the texts of that voice. `scale` is the
 * length of that voice, divided by the length of the voice that the texts are timed for. */
void subtitle_file_times(SubtitleEntry *entries, int count, const SubtitleEntry *spoken, int spoken_count, double scale);

#endif
