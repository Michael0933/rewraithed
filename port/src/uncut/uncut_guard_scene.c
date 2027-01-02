/*
 * -uncut: the scene before the fight in the tomb (boss2) ends when Raziel calls the guardian a
 * chained dog. That is in the middle of his line, and the rest of the scene does not come.
 *
 *  - uncut_guard_scene changes a copy of the disc's room. The scene waits for the end of the line, and
 *    the camera goes to Raziel's side during it. Called from uncut_files.c at start-up.
 *  - port_uncut_voice_end ends the line in the pause after these words, in each language. Called from
 *    port_voices_line (voices.c).
 *  - port_uncut_voice_whole gives the length of the whole line, for the times of a dub's texts and to
 *    leave out the texts after the end. Called from subtitles.c.
 *
 * The line is whole when the room is not as expected.
 */
#include <stdio.h>

#include "port_options.h"
#include "settings.h"
#include "uncut_content.h"
#include "uncut_guard_scene.h"
#include "uncut_script.h"

#define INSULT          389     /* Raziel's line */
#define SIDE_VIEW       60      /* ticks from its start to the camera at his side */

static int made;
static int whole;               /* the sectors of the whole line */

/* --- the room --- */

/* The scene keeps the start of each actor for the fight, and loses the pictures and lines after the insult */
static int shorten(Drm *d)
{
    /* His walk in the lost part took the guardian here from marker 17. The fight starts at this distance. */
    static const short guard_place[3] = { 1, 1646, 1280 };
    static const short line[] = { VOICE(INSULT) }, wait[] = { TIMER(170) }, short_wait[] = { TIMER(SIDE_VIEW) };
    static const short rest[] = { TIMER(100) }, until_said[] = { GAME, ATTR(ATTR_WAITFORVOICEDONE), END };
    static const short camera[] = { CAMERA(ATTR_SMOOTH) }, camera_back[] = { CAMERA(ATTR_RESTOREMODE), END };
    static const short answer[] = { TIMER(10) }, raziel_place[] = { PLAYER, ATTR(ATTR_SETPOSITION) }, raziel_turn[] = { PLAYER, ATTR(ATTR_SETROTATION) };
    static const short raziel_stands[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(0), SET }, pause[] = { TIMER(60) };
    const long ev = find_event(d, -1);
    const short guard = room_object(d, ev, "morlock", 1), marker = room_object(d, ev, "marker", 17);
    const short guard_set[] = { OBJ(guard), ATTR(ATTR_SETPOSITION), OBJ(marker), ATTR(ATTR_POSITION), SET };
    const short guard_stands[] = { OBJ(guard), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(11), SET };
    const Edit edit[] =
    {
        { line, COUNT(line), NULL, 0, KEEP }, SWAP(wait, short_wait), SWAP(rest, until_said),
        { guard_set, COUNT(guard_set), NULL, 0, KEEP }, CUT_TO(camera, guard_stands),
        CUT_TO(answer, raziel_place),
        { raziel_turn, COUNT(raziel_turn), NULL, 0, KEEP }, CUT_TO(camera, raziel_stands),
        CUT_TO(pause, camera), { camera_back, COUNT(camera_back), NULL, 0, KEEP }
    };

    return (ev != 0) && edit_script(d, ev, E_ACTIONS, 0, edit, COUNT(edit)) && put_object(d, "marker", 17, guard_place);
}

int uncut_guard_scene(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    made = change_unit(read, add, ctx, "boss2", shorten);
    snprintf(report, reportSize, made ? "ends after the insult" : "the disc's boss2 is not as expected");

    return made;
}

/* --- his line --- */

static int is_cut(int voice)
{
    return port_has_flag("-uncut") && made && (voice == INSULT);
}

int port_uncut_voice_end(int voice, int language, int sectors)
{
    /* the middle of the pause after the insult, in milliseconds */
    static const short insult_end[LANGUAGE_COUNT] =
    {
        [LANGUAGE_ENGLISH] = 6160, [LANGUAGE_FRENCH] = 4095, [LANGUAGE_GERMAN] = 6905, [LANGUAGE_ITALIAN] = 5390, [LANGUAGE_SPANISH] = 5870
    };
    int end;

    if (!is_cut(voice))
    {
        return sectors;
    }

    whole = sectors;
    end = insult_end[language] * 150 / 1000 + 8;       /* the game ends a voice 8 sectors early (VOICEXA_Tick) */

    return MIN(sectors, end);
}

int port_uncut_voice_whole(int voice, int sectors)
{
    return is_cut(voice) ? whole : sectors;
}
