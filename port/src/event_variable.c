/*
 * What a script of the game remembers: a variable of an event.
 *
 * Called from achievement_list.c, hints.c, music_change.c, uncut/uncut_kain3_lights.c, uncut/uncut_last_rush.c,
 * uncut/uncut_pipe_blast.c, uncut/uncut_pipe_sound.c and uncut/uncut_sacrifice.c.
 */
#include "common.h"
#include "event_variable.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"

Event *port_find_event(const Level *level, int number)
{
    const EventPointers *events = (level != NULL) ? level->PuzzleInstances : NULL;
    int i;

    for (i = 0; (events != NULL) && (i < events->numPuzzles); i++)
    {
        if (events->eventInstances[i]->eventNumber == number)
        {
            return events->eventInstances[i];
        }
    }

    return NULL;
}

int port_event_variable(long unit, int event, int variable)
{
    const Event *here = port_find_event(STREAM_GetLevelWithID(unit), event);
    SavedBasic *saved;

    /* The room in memory is newer than its record in the save */
    if (here != NULL)
    {
        return here->eventVariables[variable];
    }

    saved = SAVE_GetSavedEvent(unit, event);

    if (saved == NULL)
    {
        return 0;
    }

    return (saved->savedID == SAVED_ID_EVENT) ? ((SavedEvent *)saved)->eventVariables[variable]
                                              : (signed char)((SavedEventSmallVars *)saved)->eventVariables[variable];
}
