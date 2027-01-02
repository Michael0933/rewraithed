/*
 * -uncut: the debug menu's "Cut Content" page, and what the forges' voices do
 * (port/src/uncut/uncut_content.c).
 */
#ifndef PORT_UNCUT_CONTENT_H
#define PORT_UNCUT_CONTENT_H

/* one frame of the page (port_uncut_frame) */
void port_cut_content_frame(void);

/* EVENT_DoGameAction (EVENT.c): the line that a script plays, or -1 for none */
long port_uncut_forge_voice(long number);

/* the element (REAVER_*) that the forge in this unit gives, or 0 for a unit without a forge */
int port_uncut_forge_reaver(long unit);

#endif
