/*
 * -uncut: two rooms of the Smokestack keep what their scripts have done.
 *
 *  - lair4 (event 1): the force opens the double door. The script then hides an invisible
 *    wall in the doorway.
 *  - lair10 (event 3): the amplified force breaks a wall, and the sunlight comes in. The Lost
 *    Levels' script waits for a hit on a marker that nothing can hit. The wall is two terrain
 *    groups at one place: the whole one, and the broken one, which is solid but not drawn. A
 *    bolt meets the broken one first, or the whole one through its hole.
 *
 * The game saves a room's terrain groups only after water or a group moved. These scripts
 * only hide and show groups. But the game saves their variable. So the script makes its
 * changes of the groups again while the variable says that they are done. In a save without
 * these changes the open door stops Raziel, and it is right after a load.
 *
 * Called from uncut_lair_light.c.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_routes.h"
#include "uncut_script.h"

/* One more action for the event: the changes of terrain groups that its last one makes.
 * `groups` is how many there must be. 1, or 0. */
static int keep_groups(Drm *d, long ev, int groups)
{
    const int self = event_object(d, ev, EVENT_ID_EVENT, g16(d, ev), g32(d, L_UNIT_ID), 0);
    const short is_done[] = { IF, VARIABLE(self, 0), NUM(1), AND, ENDIF };
    int n = 0, words = 2 /* after the DO */, from, to, ok;
    short *w = script_words(d, ptr(d, ptr(d, ev + E_ACTIONS) + (d->body[ev + E_NUMACTIONS] - 1) * 4), &n);

    for (from = words; (w != NULL) && (from < n); from = to)
    {
        to = statement_end(w, n, from);

        if ((w[from] == 1) && (g16(d, ptr(d, ptr(d, ev + E_OBJECTS) + w[from + 1] * 4)) == EVENT_ID_TGROUP))
        {
            memmove(w + words, w + from, (size_t)(to - from) * sizeof(*w));
            words += to - from;
            groups--;
        }
    }

    ok = (w != NULL) && (groups == 0);

    if (ok)
    {
        w[words] = DONE;
        add_action(d, ev, is_done, COUNT(is_done), w, words + 1, NULL);
    }

    free(w);

    return ok && !d->bad;
}

/* The script's two conditions, the marker and a debug key, become the two groups of the wall. */
static int break_wall(Drm *d, long ev)
{
    enum { BROKEN = 4, WHOLE };
    static const short marker[] = { OBJ(ANY), ATTR(ATTR_FORCED) }, key[] = { GAME, ATTR(ATTR_KEYPAD) };
    const long unit = g32(d, L_UNIT_ID);
    const short whole[] = { OBJ(event_object(d, ev, EVENT_ID_TGROUP, WHOLE, unit, 0)), ATTR(ATTR_AMPLIFIEDFORCED), NUM(1), AND };
    const short broken[] = { OBJ(event_object(d, ev, EVENT_ID_TGROUP, BROKEN, unit, 0)), ATTR(ATTR_AMPLIFIEDFORCED), NUM(1), AND };
    const Edit first = { marker, COUNT(marker), NULL, 0, whole, COUNT(whole) }, second = { key, COUNT(key), NULL, 0, broken, COUNT(broken) };

    return edit_script(d, ev, E_CONDITIONS, 0, &first, 1) && edit_script(d, ev, E_CONDITIONS, 1, &second, 1);
}

int lair_state(Drm *lair4, Drm *lair10)
{
    const long door = find_event(lair4, 1), wall = find_event(lair10, 3);

    return (door != 0) && (wall != 0) && keep_groups(lair4, door, 1) && keep_groups(lair10, wall, 5) && break_wall(lair10, wall);
}
