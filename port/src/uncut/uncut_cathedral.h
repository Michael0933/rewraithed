/*
 * -uncut: the webs in the sounding pipes of the Silenced Cathedral (uncut_cathedral_pipes.c), for the
 * lock of the Pinnacle (uncut_pinnacle_pipes.c).
 */
#ifndef REWRAITHED_UNCUT_CATHEDRAL_H
#define REWRAITHED_UNCUT_CATHEDRAL_H

#define CATHEDRAL_WEBS  9
#define CATHEDRAL_EVENT 9       /* of the seven rooms with a web, and of the one with the reed */

/* The room of web `i`. `variable` gets the one of the room's event CATHEDRAL_EVENT that is 1 when the web is gone. */
const char *cathedral_web(int i, int *variable);

#endif
