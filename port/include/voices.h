/* Voices in another language (port/src/voices.c). */
#ifndef REWRAITHED_VOICES_H
#define REWRAITHED_VOICES_H

/* A line starts (VOICEXA.c), with its length on the disc. It returns how long the game
 * plays it: the length of the sound, or less for a voice that -uncut ends early (port_uncut_voice_end). */
int port_voices_line(int voice, int sectors);

/* a movie of the disc starts (main_hooks.c) */
void port_voices_movie(char *name);

/* LANGUAGE_* of the line that plays */
int port_voices_spoken(void);

/* the language of the settings (pc_main.c) */
void port_voices_start(void);

/* Changes to a language (LANGUAGE_*) from the next line on: 0 when it has no files. English needs none. */
int port_voices_use(int language);

/* LANGUAGE_* */
int port_voices(void);

/* 0: there is only English */
int port_voices_found(void);

#endif
