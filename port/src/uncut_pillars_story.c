/*
 * -uncut: the story when Zephon comes before Kain (uncut_pillars_way.c). The Elder God
 * has his lines for this order. All are on the disc, and the retail game plays only one.
 *
 *  - After Melchiah he sends Raziel to Zephon. After Zephon he sends him to the Pillars,
 *    and after Kain past them.
 *  - Ariel appears after Kain, in both orders. So do her recharger and those of the
 *    Underworld (port_chargers_shown, qol.c).
 *  - A save where Kain died first keeps the retail game's lines.
 *
 * Variable 0 of under1's event 2 is the number of dead bosses. Variable 1 is 1 until he
 * has said the next line. Variable 2 of pillars1's event 3 is Ariel's count. The game's
 * script code (EVENT.c) runs all of it.
 *
 * pillars_story is called from uncut_pillars_way.c, first_order_out5 from
 * uncut_force_altar.c, and first_order_under1 from uncut_kain2.c.
 */
#include "Libs/SDK.h"

#include "uncut_routes.h"
#include "uncut_script.h"

/* his lines, by voice number */
#define TO_PILLARS      432     /* the retail game's, after Melchiah */
#define TO_PILLARS_HINT 392     /* the same, at his place */
#define TO_ZEPHON       427     /* "Your brother Zephon's keep lies far to the east" */
#define TO_ZEPHON_GIFT  406     /* "Seek out Zephon's lair", with Melchiah's soul */
#define BACK_TO_PILLARS 396     /* "Return to the Pillars" */
#define BACK_HINT       384     /* "With Zephon's gift, your way is opened" */
#define PAST_PILLARS    347     /* "The mountains beyond the Pillars" */

#define SAYS(n)         GAME, ATTR(ATTR_VOICEPLAY), NUM(n)
#define WAIT(n)         GAME, ATTR(ATTR_TIMER), (n)

/* cathy55's event 4 has 2 in variable 4 when Zephon is dead */
#define ZEPHON(o)       VARIABLE(o, 4), NUM(2)

static short event_of(Drm *d, long ev, const char *unit, int number)
{
    return (short)event_object(d, ev, EVENT_ID_EVENT, number, hash_unit(unit), 0);
}

/* the scene `number` says the line `with` in the place of `voice`: 1, or 0 */
static int change_line(Drm *d, int number, int voice, int with)
{
    const short from[] = { SAYS(voice) }, to[] = { VOICE(with) };
    const Edit line = { from, COUNT(from), NULL, 0, to, COUNT(to) };
    long ev = find_event(d, number);

    return (ev != 0) && edit_script(d, ev, E_ACTIONS, 0, &line, 1);
}

/* Ariel's count goes up by one in the scenes after Zephon and after Kain. Zephon's does not start it, and
 * Kain's also counts a dead Zephon. 1, or 0 */
static int count_for_ariel(Drm *d, int number, int zephon)
{
    long ev = find_event(d, number);
    const short count = event_of(d, ev, "pillars1", 3), dead = zephon ? 0 : event_of(d, ev, "cathy55", 4);
    const short from[] = { VARIABLE(count, 2), VARIABLE(count, 2), NUM(1), PLUS, SET };
    const short zephons[] = { VARIABLE(count, 2), VARIABLE(count, 2), VARIABLE(count, 2), NUM(1), AT_LEAST, PLUS, SET };
    const short kains[] = { VARIABLE(count, 2), VARIABLE(count, 2), NUM(1), PLUS, ZEPHON(dead), EQUALS, PLUS, SET };
    const Edit edit = { from, COUNT(from), NULL, 0, zephon ? zephons : kains, zephon ? COUNT(zephons) : COUNT(kains) };

    return (ev != 0) && edit_script(d, ev, E_ACTIONS, 0, &edit, 1);
}

/* --- the scenes --- */

/* He speaks as Raziel gets control back, as in April and May */
static int after_melchiah(Drm *d)
{
    static const short from[] = { PLAYER, ATTR(ATTR_STARTCONTROL) }, to[] = { PLAYER, ATTR(ATTR_STARTCONTROL), END, VOICE(TO_ZEPHON) };
    static const Edit speaks = { from, COUNT(from), NULL, 0, to, COUNT(to) };
    long ev = find_event(d, -3);

    return (ev != 0) && edit_script(d, ev, E_ACTIONS, 0, &speaks, 1);
}

/* scene -2 is for a count of 3, on the way out of Zephon's room */
static int after_zephon(Drm *d)
{
    enum { SCENE = -2, NEW_SCENE = -3 };
    long ev = find_event(d, 4);
    const short elder = event_of(d, ev, "under1", 2), zephon = event_of(d, ev, "cathy55", 4);
    const short three[] = { VARIABLE(elder, 0), NUM(3) }, two[] = { VARIABLE(elder, 0), NUM(2), AND, ZEPHON(zephon), AND };
    const Edit count = { three, COUNT(three), NULL, 0, two, COUNT(two) };

    return (ev != 0) && copy_scene(d, SCENE, NEW_SCENE, BACK_TO_PILLARS) && copy_call(d, ev, SCENE, NEW_SCENE, &count, 1);
}

/* pillars9's scene -3 was for a count of 2, at the hall's doorway. Now it is for a count of 3, at the
 * tunnel's. The new line is shorter, so the last looks go. */
static int after_kain(Drm *d)
{
    enum { ACTION = 9, HALL_SIGNAL = 96, TUNNEL_SIGNAL = 17 };
    static const short line[] = { SAYS(TO_ZEPHON) }, new_line[] = { VOICE(PAST_PILLARS) }, second[] = { WAIT(120) }, look[] = { PLAYER, ATTR(ATTR_LOOKAT) };
    static const short end[] = { CAMERA(ATTR_SMOOTH) };
    static const Edit scene[] =
    {
        { line, COUNT(line), NULL, 0, new_line, COUNT(new_line) }, { second, COUNT(second), NULL, 0, KEEP }, { look, COUNT(look), end, COUNT(end), NULL, 0 }
    };
    long ev = find_event(d, 1), speaks = find_event(d, -3), signal = find_object(d, ev, EVENT_ID_SIGNAL, O_NUMBER, HALL_SIGNAL);
    const short elder = event_of(d, ev, "under1", 2);
    const short two[] = { VARIABLE(elder, 0), NUM(2) }, three[] = { VARIABLE(elder, 0), NUM(3), AND };
    const Edit count = { two, COUNT(two), NULL, 0, three, COUNT(three) };

    if ((speaks == 0) || (signal == 0) || (g32(d, signal + O_UNIT) != hash_unit("pillars8")))
    {
        return 0;
    }

    p16(d, signal + O_NUMBER, TUNNEL_SIGNAL);

    return edit_script(d, ev, E_CONDITIONS, ACTION, &count, 1) && edit_script(d, speaks, E_ACTIONS, 0, scene, COUNT(scene));
}

int pillars_story(Drm *skinnr9, Drm *cathy55, Drm *pillars1, Drm *pillars9)
{
    return after_melchiah(skinnr9) && after_zephon(cathy55) && count_for_ariel(cathy55, -4, 1) && count_for_ariel(pillars1, -6, 0) &&
        after_kain(pillars9);
}

int first_order_out5(Drm *d)
{
    return change_line(d, -1, TO_PILLARS, TO_ZEPHON_GIFT);
}

/* under1's scenes -3 and -4 are when Raziel wakes up, for a count of 1 and of 2. -10 and -11 are the hints. */
int first_order_under1(Drm *d)
{
    static const struct { int scene, copy, voice; } copies[] = { { -4, -19, BACK_TO_PILLARS }, { -11, -20, BACK_HINT } };
    static const short hint[] = { SAYS(TO_PILLARS_HINT) }, new_hint[] = { VOICE(TO_ZEPHON) };
    static const short smooth[] = { CAMERA(ATTR_SMOOTH) }, wait[] = { GAME, ATTR(ATTR_WAITFORVOICEDONE), END, CAMERA(ATTR_SMOOTH), NUM(0), SET };
    static const Edit longer[] = { { hint, COUNT(hint), NULL, 0, new_hint, COUNT(new_hint) }, { smooth, COUNT(smooth), NULL, 0, wait, COUNT(wait) } };
    static const short end[] = { ENDIF };
    long ev = find_event(d, 2), hints = find_event(d, -10);
    const short zephon = event_of(d, ev, "cathy55", 4);
    const short dead[] = { ZEPHON(zephon), AND, ENDIF }, alive[] = { ZEPHON(zephon), LESS, ENDIF };
    const Edit if_dead = { end, COUNT(end), NULL, 0, dead, COUNT(dead) }, if_alive = { end, COUNT(end), NULL, 0, alive, COUNT(alive) };
    int i;

    if ((ev == 0) || (hints == 0) || !change_line(d, -3, TO_PILLARS, TO_ZEPHON_GIFT) || !edit_script(d, hints, E_ACTIONS, 0, longer, COUNT(longer)))
    {
        return 0;
    }

    for (i = 0; i < COUNT(copies); i++)
    {
        int scene = copies[i].scene;

        if (!copy_scene(d, scene, copies[i].copy, copies[i].voice) || !copy_call(d, ev, scene, copies[i].copy, &if_dead, 1) ||
            !edit_script(d, ev, E_CONDITIONS, find_call(d, ev, scene), &if_alive, 1))
        {
            return 0;
        }
    }

    return 1;
}
