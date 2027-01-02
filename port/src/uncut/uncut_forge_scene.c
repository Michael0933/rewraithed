/*
 * -uncut: what the scenes of the forges have in common. A forge has its scene in event -1, and event 1
 * starts it.
 *
 *  - When Raziel strikes, the second part of the forge's music starts (uncut_forge_music.c).
 *  - Only the first forge speaks (port_uncut_forge_voice). So the last wait has the prototype's time,
 *    and is longer only while the line plays.
 *
 * Called from the forges' builders.
 */
#include "uncut_forges.h"
#include "uncut_script.h"

#define FORGE_VOICE     395     /* as in the Water Forge (lost_levels.c) */
#define FORGE_WAIT      TIMER(FORGE_TIME), GAME, ATTR(ATTR_WAITFORVOICEDONE), END

static const short strikes[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END };
static const short strikes_with_music[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, MUSIC_SOLVED };
static const Edit strike = SWAP(strikes, strikes_with_music);

int time_forge_scene(Drm *d)
{
    static const short any_wait[] = { TIMER(ANY) }, waits_for_line[] = { FORGE_WAIT };
    const Edit scene[] = { strike, SWAP(any_wait, waits_for_line) };

    return edit_script(d, find_event(d, -1), E_ACTIONS, 0, scene, COUNT(scene));
}

int fit_forge_scene(Drm *d, int ability)
{
    static const short wipe[] = { GAME, ATTR(ATTR_SCREENWIPE) }, look[] = { TIMER(50) }, voice[] = { VOICE(FORGE_VOICE), TIMER(50) };
    static const short wait[] = { TIMER(FORGE_TIME) }, end[] = { ENDIF };
    const short give[] = { PLAYER, ATTR(ATTR_ENABLEABILITY), NUM((short)ability), SET };
    const short longer[] = { PLAYER, ATTR(ATTR_ENABLEABILITY), NUM((short)ability), SET, FORGE_WAIT };
    static const short with_reaver[] = { PLAYER, ATTR(ATTR_ABILITY), NUM(3), AND, PLAYER, ATTR(ATTR_MATERIAL), NUM(1), AND, ENDIF };
    const Edit scene[] =
    {
        { wipe, COUNT(wipe), NULL, 0, KEEP }, { look, COUNT(look), NULL, 0, voice, COUNT(voice) },
        strike, { wait, COUNT(wait), NULL, 0, longer, COUNT(longer) }
    };
    const Edit action[] = { { give, COUNT(give), NULL, 0, NULL, 0 } };
    static const Edit condition[] = { { end, COUNT(end), NULL, 0, with_reaver, COUNT(with_reaver) } };
    long plays = find_event(d, -1), start = find_event(d, 1);

    return (plays != 0) && (start != 0) && (d->body[plays + E_NUMACTIONS] == 1) && (d->body[start + E_NUMACTIONS] == 1) &&
        edit_script(d, plays, E_ACTIONS, 0, scene, COUNT(scene)) && edit_script(d, start, E_ACTIONS, 0, action, COUNT(action)) &&
        edit_script(d, start, E_CONDITIONS, 0, condition, COUNT(condition));
}

int fit_forge_press(Drm *d)
{
    const long start = find_event(d, 1);
    const short marker = room_object(d, start, "marker", 1);
    const short near[] = { PLAYER, ATTR(ATTR_POSITION), OBJ(marker), ATTR(ATTR_POSITION), AND };
    const short press[] = { OBJ(marker), ATTR(ATTR_POSITION), ATTR(ATTR_CYLINDER), 320, 640, PLAYER, ATTR(ATTR_POSITION), AND, PLAYER, ATTR(ATTR_FULL_HEALTH), NUM(1), AND };
    const Edit condition = SWAP(near, press);

    return edit_script(d, start, E_CONDITIONS, 0, &condition, 1);
}
