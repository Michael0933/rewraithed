/*
 * -uncut: light in the Smokestack's spectral realm (uncut_smokestack.c). In the Lost
 * Levels a floor of lair1 and beams of lair4 have none there. They are grey, and the
 * rest of the rooms is blue and green. This file writes into copies of the rooms:
 *
 *  - February has light on most of these faces. The others get that of the nearest one.
 *  - lair10's shafts of daylight are dark there, as in February. So they do not show.
 *  - lair1 has no fog in the Lost Levels, so its far walls appeared at once. It gets that of lair32.
 *
 * lair4, lair10, mrlock10 and mrlock12 have whole stones (uncut_tiles.c).
 * The scripts of lair4 and lair10 change too (uncut_lair_state.c).
 *
 * Called from uncut_routes.c.
 */
#include "uncut_routes.h"
#include "uncut_script.h"

enum { LAIR1, LAIR4, LAIR10, ROOMS, MRLOCK10 = ROOMS * 2, MRLOCK12, FILES };     /* after ROOMS: February's three */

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

    set_fog(&level[LAIR1], 7000, 10000);

    if ((straighten_tiles(&level[LAIR4], NULL) != 37) || (straighten_tiles(&level[LAIR10], NULL) != 63) ||
        (straighten_tiles(&level[MRLOCK10], NULL) != 6) || (straighten_tiles(&level[MRLOCK12], NULL) != 76))
    {
        return "the tiles of lair4, lair10, mrlock10 or mrlock12 are not as expected";
    }

    return lair_state(&level[LAIR4], &level[LAIR10]) ? NULL : "the door of lair4 or the wall of lair10 is not as expected";
}

const Route lair_light_route =
{
    {
        { "lair1", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair4", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair10", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair1", NULL, FEBRUARY_16, READ_LEVEL },
        { "lair4", NULL, FEBRUARY_16, READ_LEVEL },
        { "lair10", NULL, FEBRUARY_16, READ_LEVEL },
        { "mrlock10", NULL, NULL, NEW_LEVEL, "ml" },
        { "mrlock12", NULL, NULL, NEW_LEVEL, "ml" }
    },
    FILES, change_rooms
};
