/*
 * -uncut: the sacrifice at the Spirit Glyph's altar (mrlock8) and at the Spirit Forge (city4).
 *
 * Raziel possesses the room's Skinner, or one of its hunters, and walks it to marker 1. There a
 * hint says that Attack sacrifices it. The press goes to a variable of the room's event 1, and the
 * room's script plays the scene (uncut_spirit_altar.c, uncut_spirit_forge.c). The scene takes
 * Raziel's controls, which gives him back his body (port_uncut_cutscene).
 *
 * No prototype has this. In February the Skinner only had to come to the altar.
 *
 * The dead enemies of a place come back with the room until it was used.
 *
 * In the Priestess' hall (undrct17) another hint tells how to possess an enemy, from her death until he does it
 * there for the first time. The two worshippers at the levers are the way out.
 *
 * Called from uncut_possession.c, and from EVENT_ProcessHints (EVENT.c) and INSTANCE_Introduced
 * (INSTANCE.c) (fixups).
 */
#include "uncut_sacrifice.h"
#include "event_variable.h"
#include "uncut_priestess.h"
#include "uncut_reaver.h"
#include "Game/EVENT.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MATH3D.h"
#include "Game/STREAM.h"
#include "port_options.h"

#include <stdlib.h>
#include <string.h>

extern GameTracker gameTrackerX;

enum { SACRIFICE = 100, POSSESS };     /* hints. The disc has 0 to 53 */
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
    int i;

    for (i = 0; i < (int)(sizeof(places) / sizeof(places[0])); i++)
    {
        Event *event = ((unit == places[i].unit) && (strcmp(enemy, places[i].enemy) == 0)) ? port_find_event(STREAM_GetLevelWithID(unit), 1) : NULL;

        if ((event != NULL) && (event->eventVariables[PLACE_DONE] == 0) && (find_marker(STREAM_GetLevelWithID(unit)) != NULL))
        {
            return event;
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
        if (HINT_GetCurrentHint() != SACRIFICE)
        {
            HINT_StartHint(SACRIFICE);
        }

        return 0;
    }

    /* A hint that still comes in cannot leave (HINT_StopHint), and a cutscene brings back the hint
     * that it finds. So ours is gone at once when Raziel is in his body again. */
    if (HINT_GetCurrentHint() == SACRIFICE)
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

void port_uncut_possession_hint(int possesses)
{
    const int here = gameTrackerX.playerInstance->currentStreamUnitID == PRIESTESS_HALL;
    Event *hall = here ? port_find_event(STREAM_GetLevelWithID(PRIESTESS_HALL), PRIESTESS_GATE_EVENT) : NULL;
    long now = HINT_GetCurrentHint();

    if ((hall != NULL) && possesses)
    {
        hall->eventVariables[PRIESTESS_POSSESSED] = 1;
    }

    /* 1: she is dead, and no upper door is open. A spirit cannot possess the two */
    if ((hall != NULL) && port_uncut_in_material() && (hall->eventVariables[0] == 1) &&
        (hall->eventVariables[PRIESTESS_POSSESSED] == 0))
    {
        if (now == -1)
        {
            HINT_StartHint(POSSESS);
        }
    }
    else if (now == POSSESS)
    {
        HINT_StopHint();
    }
}

const char *port_uncut_hint_text(const char *text)
{
    /* The font has Square at the code of [, Circle at {, L2 at 0x12 and R2 at 0x14. port_button_text (button_icons.c) puts
     * the player's own buttons there. */
    static const char *const sacrifice[language_num_states] =
    {
        [language_english] = "[ to sacrifice", [language_french] = "[ pour sacrifier", [language_german] = "[ zum opfern",
        [language_italian] = "[ per sacrificare", [language_spanish] = "[ para sacrificar"
    };
#define AIM_AND_THROW   "\x12+\x14 + { "
    static const char *const possess[language_num_states] =
    {
        [language_english] = AIM_AND_THROW "to possess", [language_french] = AIM_AND_THROW "pour prendre possession",
        [language_german] = AIM_AND_THROW "um besitz zu ergreifen", [language_italian] = AIM_AND_THROW "per possedere",
        [language_spanish] = AIM_AND_THROW "para poseer"
    };

    switch (HINT_GetCurrentHint())
    {
    case SACRIFICE:
        return sacrifice[localstr_get_language()];
    case POSSESS:
        return possess[localstr_get_language()];
    }

    return text;
}
