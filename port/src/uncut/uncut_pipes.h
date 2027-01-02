/*
 * -uncut: the sounding pipes of the Silenced Cathedral while one plays. The builder of their rooms is uncut_cathedral_pipes.c,
 * and the hunt is in uncut_last_rush.c.
 */
#ifndef REWRAITHED_UNCUT_PIPES_H
#define REWRAITHED_UNCUT_PIPES_H

#include "common.h"

/* --- uncut_pipe_blast.c --- */

/* each frame, also without the hunt: the script of a web that burned waits for an answer */
void port_pipe_blast_frame(void);

/* The room had webs, and all are gone. After their last blast nobody hunts Raziel there any more */
int port_pipes_clear(long unit);

/* What the blast of the room does (BLAST_EVENT in uncut_cathedral.h): NO_BLAST, or the later state of its two webs */
int port_pipe_blast_state(long unit);

/* 1 for some seconds after a blast: the souls of its dead rise, also beside the lit Reaver */
int port_pipe_blast_rises(void);

/* The web whose blast the camera shows on one of the hunters, or -1 */
int port_pipe_filmed(void);

/* --- uncut_pipe_sound.c --- */

/* Each frame, before the game processes the sounds of the markers (GAMELOOP_Process): one hears the pipes through the doorways.
 * `ticks`: how often it will process them */
void port_pipe_sound_frame(int ticks);

/* --- for both --- */

/* the room of web `i` (hash_unit), and if the web is gone. `variable` gets its place in the room: 0 or 1 */
long port_pipe_unit(int i, int *variable);
int port_pipe_opened(int i);

#endif
