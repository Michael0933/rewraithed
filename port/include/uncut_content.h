/*
 * -uncut: the debug menu's "Cut Content" page, what the forges' voices do
 * (port/src/uncut/uncut_content.c), and where a voice ends (port/src/uncut/uncut_guard_scene.c).
 */
#ifndef PORT_UNCUT_CONTENT_H
#define PORT_UNCUT_CONTENT_H

/* one frame of the page (port_uncut_frame) */
void port_cut_content_frame(void);

/* EVENT_DoGameAction (EVENT.c): the line that a script plays, or -1 for none */
long port_uncut_forge_voice(long number);

/* the element (REAVER_*) that the forge in this unit gives, or 0 for a unit without a forge */
int port_uncut_forge_reaver(long unit);

/* The length of a voice that ends before its last words, for the language (LANGUAGE_*) that is heard. `sectors`
 * is the length of its sound, and the answer for each other voice. */
int port_uncut_voice_end(int voice, int language, int sectors);

/* the length of the sound of the voice that plays. `sectors` is the length that it plays */
int port_uncut_voice_whole(int voice, int sectors);

#endif
