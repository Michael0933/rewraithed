/*
 * The hints that the disc does not have, and their option.
 *
 *  - "To imbue", at a forge until it is used. When Raziel is a spirit or hurt, a hint of the disc says what the
 *    button needs. With -uncut each of the six forges has it (uncut_content.c), without it the Fire Forge.
 *    The room's event 1 asks for the same (fit_forge_press). The flame of the Fire Forge works only at full
 *    health (SENSES.c).
 *  - "To sacrifice" and "to possess" are for -uncut. uncut_sacrifice.c starts and stops them.
 *
 * The option "hints" (game_options.c, and the launcher's QoLs) turns off all of these, also the disc's words at a
 * forge. The hints that the disc's scripts show stay.
 *
 * Called from uncut/uncut_possession.c and uncut/uncut_sacrifice.c, and from GAMEPAD_Process (GAMEPAD.c) and
 * EVENT_ProcessHints (EVENT.c) (fixups).
 */
#include "hints.h"
#include "event_variable.h"
#include "language.h"
#include "settings.h"
#include "uncut_content.h"
#include "uncut_possession.h"
#include "uncut_reaver.h"
#include "uncut_sacrifice.h"
#include "Game/EVENT.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MATH3D.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/STREAM.h"
#include "port_options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern MainTracker mainTrackerX;

enum { NEEDS_HEALTH = 11, NEEDS_MATERIAL = 45 };    /* hints of the disc */
#define FIRE_FORGE  21429   /* aluka47, which is the Water Forge with -uncut */
#define NEAR_XY     320     /* the cylinder of February's script */
#define NEAR_Z      640
#define NO_CONTROL  0x10    /* gameFlags: a script has Raziel (STOPCONTROL) */

const Intro *port_hint_marker(const Level *level)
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

/* as a script measures it (EVENT_CompareVector3d). MATH3D_LengthXYZ gives up to 8% less */
int port_hint_at_marker(const Level *level, const Instance *instance)
{
    const Intro *marker = port_hint_marker(level);

    return (marker != NULL) && (POW2(instance->position.x - marker->position.x) + POW2(instance->position.y - marker->position.y) < POW2(NEAR_XY)) &&
        (abs(instance->position.z - marker->position.z) < NEAR_Z);
}

/* the element that the forge of this unit gives, or 0 */
static int forge_reaver(long unit)
{
    return port_has_flag("-uncut") ? port_uncut_forge_reaver(unit) : (unit == FIRE_FORGE) ? REAVER_FIRE : 0;
}

/* The hint for Raziel at a forge that was not used, or HINT_NONE */
static int forge_hint(void)
{
    Instance *player = gameTrackerX.playerInstance;
    const Level *level = STREAM_GetLevelWithID(player->currentStreamUnitID);
    const int reaver = forge_reaver(player->currentStreamUnitID);
    const Event *forge = (reaver != 0) ? port_find_event(level, 1) : NULL;

    if ((forge == NULL) || (forge->eventVariables[PLACE_DONE] != 0) || !(INSTANCE_Query(player, queryRazielAbilities) & ABILITY_REAVER) ||
        ((reaver == REAVER_SPIRIT) && (forge->eventVariables[PLACE_SOUL] == 0)))
    {
        return HINT_NONE;
    }

    /* The flame is there only when the button works on it (SENSES.c) */
    if ((reaver == REAVER_FIRE) && (RAZIEL_QueryEngagedInstance(4) != NULL))
    {
        return HINT_IMBUE;
    }

    if (!port_hint_at_marker(level, player))
    {
        return HINT_NONE;
    }

    if (!port_uncut_in_material())
    {
        return NEEDS_MATERIAL;
    }

    /* The amplified blade is lit at any health, and the flame asks for no more */
    if (!INSTANCE_Query(player, queryPlayerAtMaxHealth) && ((reaver != REAVER_FIRE) || !port_uncut_reaver_amplifies()))
    {
        return NEEDS_HEALTH;
    }

    return (reaver != REAVER_FIRE) ? HINT_IMBUE : HINT_NONE;
}

/* `allowed` is 0 with the option off, in a scene and out of his body: the hint goes at once. A hint that still comes
 * in cannot leave (HINT_StopHint), and a cutscene brings back the hint that it finds. */
static void show_forge_hint(int allowed)
{
    static long ours = HINT_NONE;
    const long wanted = allowed ? forge_hint() : HINT_NONE, now = HINT_GetCurrentHint();

    if (now != ours)
    {
        ours = HINT_NONE;       /* another one took its place, or it has gone */
    }

    if ((now == HINT_NONE) && (wanted != HINT_NONE))
    {
        HINT_StartHint((short)wanted);
        ours = wanted;
    }
    else if ((ours != HINT_NONE) && (ours != wanted))
    {
        if (allowed)
        {
            HINT_StopHint();
        }
        else
        {
            HINT_ResetHint();
        }
    }
}

void port_hint_scene(void)
{
    show_forge_hint(0);
}

void port_hint_frame(void)
{
    if ((mainTrackerX.mainState != 1) || (gameTrackerX.playerInstance == NULL) || (gameTrackerX.gameMode != 0))
    {
        return;
    }

    show_forge_hint(port_settings.hints && !port_uncut_raziel_away() && !(gameTrackerX.gameFlags & NO_CONTROL));

    /* turned off in the pause */
    if (!port_settings.hints && (HINT_GetCurrentHint() >= HINT_SACRIFICE))
    {
        HINT_ResetHint();
    }
}

const char *port_hint_text(const char *text)
{
    static char imbue[128];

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
    case HINT_SACRIFICE:
        return sacrifice[localstr_get_language()];
    case HINT_POSSESS:
        return possess[localstr_get_language()];
    case HINT_IMBUE:
        snprintf(imbue, sizeof(imbue), "[ %s", port_text(TEXT_IMBUE));
        return imbue;
    }

    return text;
}
