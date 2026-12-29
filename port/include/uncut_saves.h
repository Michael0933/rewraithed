#ifndef PORT_UNCUT_SAVES_H
#define PORT_UNCUT_SAVES_H

/* -uncut: saves of its own (port/src/uncut/uncut_saves.c) */

/* the 12 characters that a save's name starts with (mcardx.c) */
const char *port_save_id(const char *id);

/* what the file name of the card in port 1 has after "memcard1" (memcard.c) */
const char *port_uncut_card(const char *folder);

/* a save that began in retail: its Fire Forge is another room (SAVEINFO.c) */
void port_uncut_restore_forge(void);

#endif
