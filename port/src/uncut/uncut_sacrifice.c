/*
 * -uncut: the sacrifice at the Spirit Glyph's altar (mrlock8) and at the Spirit Forge (city4).
 *
 * Raziel possesses the room's Skinner, or one of its hunters, and walks it to marker 1. There a
 * hint says that Attack sacrifices it. The press goes to a variable of the room's event 1, and the
 * room's script plays the scene (uncut_morlock_caves.c, uncut_spirit_forge.c). The scene takes
 * Raziel's controls, which gives him back his body (port_uncut_cutscene).
 *
 * No prototype has this. In February the Skinner only had to come to the altar.
 *
 * The dead enemies of a place come back with the room until it was used.
 *
 * Called from uncut_possession.c, and from EVENT_ProcessHints (EVENT.c) and INSTANCE_Introduced
 * (INSTANCE.c) (fixups).
 */
#include "uncut_sacrifice.h"
#include "Game/EVENT.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MATH3D.h"
#include "Game/STREAM.h"
#include "port_options.h"

#include <stdlib.h>
#include <string.h>

#define HINT        100     /* the disc has 0 to 53 */
#define NEAR_XY     320     /* the cylinder of February's script */
#define NEAR_Z      640

static const struct
{
    long unit;
    const char *enemy;
} places[] = { { -10920, "skinner" }, { 3408, "hunter" } };

/* marker 1 of the room. The disc's own city4, which is there without the Spirit Forge, has none */
static const Intro *find_marker(const Level *level)
{
    const Intro *intro = level->terrain->introList;
    int i;

    for (i = 0; i < level->terrain->numIntros; i++, intro++)
    {
        if ((intro->intronum == 1) && (strcmp(intro->name, "marker") == 0))
        {
            return intro;
        }
    }

    return NULL;
}

static int at_marker(const Level *level, const Instance *monster)
{
    const Intro *marker = find_marker(level);

    return (MATH3D_LengthXYZ(monster->position.x - marker->position.x, monster->position.y - marker->position.y, 0) < NEAR_XY) &&
        (abs(monster->position.z - marker->position.z) < NEAR_Z);
}

/* event 1 of the room, when it is a place for this enemy that was not used yet, or NULL */
static Event *open_place(long unit, const char *enemy)
{
    Level *level = STREAM_GetLevelWithID(unit);
    EventPointers *events = (level != NULL) ? level->PuzzleInstances : NULL;
    int i, k;

    for (i = 0; (events != NULL) && (i < (int)(sizeof(places) / sizeof(places[0]))); i++)
    {
        for (k = 0; (unit == places[i].unit) && (strcmp(enemy, places[i].enemy) == 0) && (k < events->numPuzzles); k++)
        {
            Event *event = events->eventInstances[k];

            if ((event->eventNumber == 1) && (event->eventVariables[PLACE_DONE] == 0) && (find_marker(level) != NULL))
            {
                return event;
            }
        }
    }

    return NULL;
}

int port_uncut_victim_returns(const Intro *intro, long unit)
{
    return port_has_flag("-uncut") && (open_place(unit, intro->name) != NULL);
}

int port_uncut_sacrifice(Instance *monster, int pressed)
{
    long unit = (monster != NULL) ? monster->currentStreamUnitID : 0;
    Event *place = ((monster != NULL) && (monster->birthStreamUnitID == unit)) ? open_place(unit, monster->introName) : NULL;

    if ((place != NULL) && ((place->eventVariables[PLACE_VICTIM] != 0) || !at_marker(STREAM_GetLevelWithID(unit), monster)))
    {
        place = NULL;
    }

    if ((place != NULL) && !pressed)
    {
        if (HINT_GetCurrentHint() != HINT)
        {
            HINT_StartHint(HINT);
        }

        return 0;
    }

    /* A hint that still comes in cannot leave (HINT_StopHint), and a cutscene brings back the hint
     * that it finds. So ours is gone at once when Raziel is in his body again. */
    if (HINT_GetCurrentHint() == HINT)
    {
        if ((monster == NULL) || (place != NULL))
        {
            HINT_ResetHint();
        }
        else
        {
            HINT_StopHint();
        }
    }

    if (place != NULL)
    {
        place->eventVariables[PLACE_VICTIM] = VICTIM(monster->introNum);
    }

    return place != NULL;
}

const char *port_uncut_hint_text(const char *text)
{
    /* the font has the Square button at the code of [ */
    static const char *const sacrifice[language_num_states] =
    {
        [language_english] = "[ to sacrifice", [language_french] = "[ pour sacrifier", [language_german] = "[ zum opfern",
        [language_italian] = "[ per sacrificare", [language_spanish] = "[ para sacrificar"
    };

    return (HINT_GetCurrentHint() == HINT) ? sacrifice[localstr_get_language()] : text;
}
