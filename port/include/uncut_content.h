/*
 * -uncut: the debug menu's "Cut Content" page, and what the forges' voices and music do
 * (port/src/uncut/uncut_content.c).
 */
#ifndef PORT_UNCUT_CONTENT_H
#define PORT_UNCUT_CONTENT_H

/* one frame of the page (port_uncut_frame) */
void port_cut_content_frame(void);

/* SOUND_ProcessMusicLoad (SOUND.c): 1 when the music must fade out before the next one loads */
int port_uncut_music_change(const char *from, const char *to);

/* the same function, while the music fades and changes: `state` is musicInfo.state */
void port_uncut_music_wait(int state);

/* EVENT_DoGameAction (EVENT.c): the line that a script plays, or -1 for none */
long port_uncut_forge_voice(long number);

#endif
