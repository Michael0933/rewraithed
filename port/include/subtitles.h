/* The text of the voices (port/src/subtitles.c). */
#ifndef REWRAITHED_SUBTITLES_H
#define REWRAITHED_SUBTITLES_H

/* a voice starts (VOICEXA.c) */
void port_subtitles_voice(int voice);

/* before each frame is drawn (cutscene_hooks.c) */
void port_subtitles_draw(void);

/* Finds the texts, and copies them one time while the subtitles are on (pc_main.c, game_options.c). */
void port_subtitles_start(void);

/* 0: no texts, and the player's choice waits for them */
int port_subtitles_found(void);

#endif
