/*
 * -uncut: light in the Smokestack's spectral realm (uncut_smokestack.c). In the Lost
 * Levels a floor of lair1 and beams of lair4 have none there. They are grey, and the
 * rest of the rooms is blue and green. This file writes into copies of the rooms:
 *
 *  - February has light on most of these faces. The others get that of the nearest one.
 *  - lair10's shafts of daylight are dark there, as in February. So they do not show.
 *
 * Called from uncut_routes.c.
 */
#include "uncut_routes.h"
#include "uncut_script.h"

enum { LAIR1, LAIR4, LAIR10, ROOMS, FILES = ROOMS * 2 };        /* then February's three */

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    static const int same[3] = { 0, 0, 0 };
    int i;

    (void)room;
    (void)sounds;

    for (i = 0; i < ROOMS; i++)
    {
        if (!light_unlit(&level[i], &level[ROOMS + i], same) || ((i != LAIR10) && !spread_light(&level[i])))
        {
            return "the light of lair1, lair4 or lair10 is not as expected";
        }
    }

    return NULL;
}

const Route lair_light_route =
{
    {
        { "lair1", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair4", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair10", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair1", NULL, FEBRUARY_16, READ_LEVEL },
        { "lair4", NULL, FEBRUARY_16, READ_LEVEL },
        { "lair10", NULL, FEBRUARY_16, READ_LEVEL }
    },
    FILES, change_rooms
};
