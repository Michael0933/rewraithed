/*
 * The two doors of the canyon (mrlock2) stay open after the player opened them, with
 * "Load Lost Levels" on or off.
 *
 * A save has the room's event by the room, and the position of each door by the door's
 * unique ID. The room's two versions give the doors different IDs. So a save from one
 * version has the event as done in the other, and the doors as shut. The script opens
 * them one time only, and the player could not go on. Here the event decides.
 *
 * Called from INSTANCE_IntroduceInstance in INSTANCE.c (fixup).
 */
#include "common.h"
#include "Game/SCRIPT.h"
#include "Game/STREAM.h"

#include <string.h>

enum { CANYON = -10926, DOORS_EVENT = 1, OPENED = 1 /* a variable of the event */ };

/* 1 for a door that the event opened. It is then on the last frame of its path. */
int port_canyon_door(Instance *instance)
{
    EventPointers *events;
    int i;

    if ((instance->birthStreamUnitID != CANYON) ||
        ((strcmp(instance->introName, "mrdoora") != 0) && (strcmp(instance->introName, "mrdoorb") != 0)))
    {
        return 0;
    }

    events = STREAM_GetLevelWithID(CANYON)->PuzzleInstances;

    for (i = 0; (events != NULL) && (i < events->numPuzzles); i++)
    {
        Event *event = events->eventInstances[i];

        if ((event->eventNumber == DOORS_EVENT) && (event->eventVariables[OPENED] == 1))
        {
            SCRIPT_InstanceSplineSet(instance, -1, NULL, NULL, NULL);
            return 1;
        }
    }

    return 0;
}
