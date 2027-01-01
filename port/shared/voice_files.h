/* The files with the voices of a language (voice_files.c). */
#ifndef REWRAITHED_VOICE_FILES_H
#define REWRAITHED_VOICE_FILES_H

#include "subtitle_files.h"

/* in place of a voice: the sound of the intro movie */
#define VOICE_INTRO (-1)

/* 1 when the voices of this language (LANGUAGE_*) are copied, or the Remaster is in Steam. It reads
 * Steam's files, so it is not for each frame. */
int voice_files_found(int language);

/* The same, and it makes the copy when there is none: 1 when all files are there. */
int voice_files_get(int language);

/* the copied sound of a voice, an Ogg Vorbis file: malloc'd, or NULL */
unsigned char *voice_file_sound(int voice, int language, long *size);

/* The copied text of a voice, with the times of this language's own sound. 0: it has none */
int voice_file_text(int voice, int language, char text[SUBTITLE_FILE_SIZE]);

#endif
