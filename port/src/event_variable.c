/*
 * What a script of the game remembers: a variable of an event.
 *
 * Called from achievement_list.c, music_change.c and uncut/uncut_last_rush.c.
 */
#include "common.h"
#include "event_variable.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"

int port_event_variable(long unit, int event, int variable)
{
    Level *level = STREAM_GetLevelWithID(unit);
    SavedBasic *saved;
    int i;

    /* The room in memory is newer than its record in the save */
    if ((level != NULL) && (level->PuzzleInstances != NULL))
    {
        for (i = 0; i < level->PuzzleInstances->numPuzzles; i++)
        {
            Event *here = level->PuzzleInstances->eventInstances[i];

            if (here->eventNumber == event)
            {
                return here->eventVariables[variable];
            }
        }
    }

    saved = SAVE_GetSavedEvent(unit, event);

    if (saved == NULL)
    {
        return 0;
    }

    return (saved->savedID == SAVED_ID_EVENT) ? ((SavedEvent *)saved)->eventVariables[variable]
                                              : (signed char)((SavedEventSmallVars *)saved)->eventVariables[variable];
}
