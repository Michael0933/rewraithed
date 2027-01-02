/*
 * The messages that wait while the glyph menu is open.
 *
 * A message to a monster can have a pointer to its data, such as an alarm or a hit. The data of all messages is in one ring
 * of 4096 bytes (STATE.c). The monster reads it in the same frame or in the next one. The open glyph menu stops the
 * monsters, but Raziel's own messages go on. After some seconds they overwrote the data of an alarm that came as the
 * menu opened. When the menu shut, the monster read a wrong address, and the game crashed.
 *
 * So the messages of the open menu have a ring of their own.
 *
 * Called from CIRC_Alloc in STATE.c (fixup), in all modes.
 */
#include "common.h"

extern GameTracker gameTrackerX;

#define MENU_OPEN       0x100000    /* GameTracker.streamFlags */

/* Place for the data of a message, or NULL: then it goes in the game's ring. `size` is a multiple of 4. */
void *port_menu_data(int size)
{
    static int ring[1024];
    static int used;
    static unsigned long opened;    /* the frame in which the menu opened, or 0 */
    int start;

    if (!(gameTrackerX.streamFlags & MENU_OPEN))
    {
        opened = 0;
        return NULL;
    }

    if (opened == 0)
    {
        opened = gameTrackerX.frameCount;
    }

    /* the collisions of this frame come after the menu, and a hit among them waits too */
    if (opened == gameTrackerX.frameCount)
    {
        return NULL;
    }

    start = ((used + size) > (int)sizeof(ring)) ? 0 : used;
    used = start + size;

    return (char *)ring + start;
}
