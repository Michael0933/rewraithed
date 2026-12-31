/*
 * -uncut: the Elder God says what comes next after the Priestess, Turel and the third Kain fight.
 * Ariel is gone after the second Kain. All lines are on the disc, and the retail game plays none of them.
 *
 *  - Each fight has a scene on the way out, as the retail game has after its bosses. Raziel stands and
 *    looks around, and the camera is still. After Kain the scene ends on the way to the Pinnacle.
 *  - At his place, in under1, he says the same line as a hint on each visit. The first time it is a briefing, if Raziel
 *    did not hear the line on the way out.
 *  - After Rahab he names both brothers who are left, Dumah and Turel.
 *
 * Each boss has a flag of its own. It is right in each order of the fights and in an old save. The counters of
 * under1 stay at the second Kain. The game's script code (EVENT.c) runs all of it.
 *
 * Called from the files that make the rooms: uncut_undercity.c (city9), uncut_lair_light.c (lair11),
 * uncut_lair_retreat.c (retreat1), uncut_kain2.c (under1 and aluka44) and uncut_pillars_story.c (pillars1).
 */
#include "uncut_kain3.h"        /* the stage, and the state of the fight */
#include "uncut_priestess.h"
#include "uncut_routes.h"

/* His lines, by voice number */
#define THROUGH_TUREL   354     /* "Kain has withdrawn to his mountain retreat" */
#define UP_SMOKESTACK   256     /* "This smokestack will permit your ascent to the summit" */
#define TO_PINNACLE     451     /* "From this summit, the pinnacle is within your reach" */
#define TO_DUMAH        376     /* the retail game's, after Rahab */
#define TO_DUMAH_HINT   449     /* the same, at his place */
#define TO_BROTHERS     423     /* the two for Dumah and Turel */
#define TO_BROTHERS_HINT 425

/* --- which bosses are dead --- */

/* Variable 0 of the event is the state of the fight. The Priestess' goes over PRIESTESS_DEFEATED for a moment while she lives.
 * Turel's goes on when the doors of his arena open. */
static const struct
{
    const char *unit;
    short event, value, compare;
} boss[STORY_BOSSES] = { { "undrct17", PRIESTESS_FIGHT_EVENT, PRIESTESS_DEFEATED, EQUALS }, { "mrlock6", 1, 2, AT_LEAST }, { KAIN3_ARENA, KAIN3_FIGHT, FIGHT_WON, EQUALS } };

/* a condition: `o` is the event of boss `b` */
#define IS_DEAD(o, b)   VARIABLE(o, 0), NUM(boss[b].value), boss[b].compare, END

/* --- the scenes on the way out --- */

#define LOOKS           4
#define BEFORE_LINE     15      /* ticks from the cut to the line. A skipped scene would play a line that starts with the cut */
#define AFTER_LINE      20
#define FIRST_NUMBER    40      /* of the markers and the campaths, over those of the rooms */

/* "But take heed": from Raziel along the hall of retreat1, to the doorway and the stairs of treat11 */
static const PathKey way_eye[] = { { 70, { -4900, 250, 800 } }, { 90, { -4650, -1500, 1050 } }, { 110, { -3000, -5000, 1000 } }, { 0, { -2350, -6000, 900 } } };
static const PathKey way_target[] = { { 70, { -4100, -1700, 450 } }, { 90, { -1700, -7300, 750 } }, { 110, { -500, -8000, 1100 } }, { 0, { 100, -8350, 1450 } } };

static const struct
{
    int event;                  /* free in the room. Variable 0: he has said the line. Variable 1: the Priestess is dead */
    int id;                     /* UniqueIDs: where Raziel stands, his looks, then the paths */
    short stand[3], faces[3], box[2];
    PathKey eye[2], target[2];
    /* The ticks before each look, and the place. AlgorithmicNeck (ALGOCTRL.c) turns his head only to a place under
     * 3,200 away. For one that is farther, the place is on the line to it. */
    struct { short wait, at[3]; } look[LOOKS];
    short voice;
    const PathKey *last_eye, *last_target;      /* the picture that comes with the last look, or NULL */
} scene[STORY_BOSSES] =
{
    /* city9, at the arch from undrct25 */
    {
        4, 7540, { 8700, -1750, -642 }, { 9500, -700, -642 }, { 1050, 830 }, STILL(9950, -750, 60), STILL(8700, -1750, -362),
        { { 90, { 9749, -1701, 78 } }, { 100, { 8469, -726, 78 } } }, THROUGH_TUREL
    },
    /* lair11, behind the big door. He looks up to the opening of the Smokestack */
    {
        1, 7545, { -13150, 7650, 5113 }, { -11900, 7000, 5113 }, { 950, 2350 }, STILL(-11700, 7250, 5250), STILL(-13150, 7650, 5463),
        { { 50, { -11440, 7200, 7185 } } }, UP_SMOKESTACK
    },
    /* retreat1, at the doorway from retreat2. His last look is to the doorway of treat11 */
    {
        1, 7550, { -4250, -1150, -79 }, { -4100, -2000, -79 }, { 1250, 1900 }, STILL(-3750, -2650, 540), STILL(-4250, -1150, 200),
        { { 120, { -3341, -1675, 641 } }, { 110, { -4925, -1954, 641 } }, { 100, { -3341, -1675, 641 } }, { 80, { -2900, -3715, 300 } } },
        TO_PINNACLE, way_eye, way_target
    }
};

int story_line(Drm *d, StoryBoss b)
{
    const int stand = scene[b].id, said = EVENT_NO(scene[b].event);
    int looks, i;
    Stage s;

    for (looks = 0; (looks < LOOKS) && (scene[b].look[looks].wait != 0); looks++)
    {
    }

    /* a marker for his place and for each look, and two paths for each picture */
    stage_open(&s, d, 1 + looks + ((scene[b].last_eye != NULL) ? 4 : 2), stand + 1 + looks, FIRST_NUMBER);
    stage_put(&s, stand, "marker", FIRST_NUMBER, scene[b].stand, stage_turn(scene[b].stand, scene[b].faces));
    stage_event(&s, scene[b].event);

    /* for an old save: a later fight has made the line wrong */
    for (i = b + 1; i < STORY_BOSSES; i++)
    {
        s.there = hash_unit(boss[i].unit);
        WORDS(&s, BECOMES(VARIABLE(said, 0), 1));
        ACTION_IF(&s, IS(VARIABLE(said, 0), 0), IS_DEAD(EVENT_THERE(boss[i].event), i));
    }

    /* Kain needs what Raziel gets from her. In an old save Turel can be dead before her, and then the line waits. A
     * condition of the stage knows one other room, so this has a variable. */
    s.there = hash_unit(boss[AFTER_PRIESTESS].unit);
    WORDS(&s, BECOMES(VARIABLE(said, 1), 1));
    ACTION_IF(&s, IS_DEAD(EVENT_THERE(boss[AFTER_PRIESTESS].event), AFTER_PRIESTESS));

    s.there = hash_unit("under1");
    WORDS(&s, BECOMES(VARIABLE(EVENT_THERE(2), 2), b + 1));      /* the briefing is not needed any more (add_steps) */
    WORDS(&s, BECOMES(VARIABLE(said, 0), 1), HOLDS_RAZIEL, GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END);
    stage_stand(&s, STAGE_RAZIEL, stand);
    stage_shot(&s, scene[b].eye, scene[b].target);
    WAIT(&s, BEFORE_LINE);
    SAY(&s, scene[b].voice);

    for (i = 0; i < looks; i++)
    {
        stage_put(&s, stand + 1 + i, "marker", FIRST_NUMBER + 1 + i, scene[b].look[i].at, 0);
        WAIT(&s, scene[b].look[i].wait);

        if ((i == looks - 1) && (scene[b].last_eye != NULL))
        {
            stage_shot(&s, scene[b].last_eye, scene[b].last_target);
        }

        WORDS(&s, LOOKS_AT(stand + 1 + i));
    }

    SAID(&s);
    WORDS(&s, TIMER(AFTER_LINE), GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, FREES_RAZIEL);
    s.there = hash_unit(boss[b].unit);
    ACTION_IF(&s, IS(VARIABLE(said, 0), 0), IS(VARIABLE(said, 1), 1), IS_DEAD(EVENT_THERE(boss[b].event), b),
        RAZIEL_IN(stand, scene[b].box[0], scene[b].box[1], 900));

    return stage_close(&s);
}

/* --- at his place --- */

#define MOST_LOOKS      4       /* in a hint */

static const short look[] = { PLAYER, ATTR(ATTR_LOOKAT) }, wait[] = { GAME, ATTR(ATTR_TIMER) }, ahead[] = { PLAYER, ATTR(ATTR_STOPLOOKAT) };
static const short until_said[] = { GAME, ATTR(ATTR_WAITFORVOICEDONE), END };
#define NEXT_LOOK       { look, COUNT(look), NULL, 0, KEEP }

/* The briefing waits for the end of its line, not for a fixed time. The lines are 5 to 22 seconds long. */
static int briefing_waits(Drm *d, int number)
{
    static const Edit edit[] = { NEXT_LOOK, SWAP(wait, until_said) };

    return edit_script(d, find_event(d, number), E_ACTIONS, 0, edit, COUNT(edit));
}

/* The same for a hint. It keeps its first `looks` looks: a short line has no time for all of them. */
static int hint_waits(Drm *d, int number, int looks)
{
    static const Edit edit[] = { NEXT_LOOK, NEXT_LOOK, NEXT_LOOK, NEXT_LOOK, SWAP_TO(wait, ahead, until_said) };

    return edit_script(d, find_event(d, number), E_ACTIONS, 0, &edit[MOST_LOOKS - looks], looks + 1);
}

/* conditions, for a list `flag` of the bosses' events */
#define DEAD(b)         IS_DEAD(flag[b], b)
#define LIVES(b)        VARIABLE(flag[b], 0), NUM(boss[b].value), LESS

/* The briefing and the hint of each step. `ev` is the event with the counters, and `flag` has the bosses' events in it.
 * Variable 2 of `ev` is the last step that he has said, here or on the way out (story_line). No script of the disc uses
 * it. It changes 30 ticks after the start of the briefing. Then Raziel is not at the place of the hint. Two scenes at
 * one time stop the game. */
static int add_steps(Drm *d, long ev, const short flag[STORY_BOSSES])
{
    enum { BRIEFING = -17, HINT = -18, NEW_SCENES = -21 };      /* the first two are the second Kain's */
    static const struct { short voice, looks; } step[STORY_BOSSES] = { { THROUGH_TUREL, 2 }, { UP_SMOKESTACK, 1 }, { TO_PINNACLE, MOST_LOOKS } };
    static const short end[] = { ENDIF };
    const short elder = unit_event(d, ev, "under1", 2);
    const short lives[] = { VARIABLE(flag[AFTER_PRIESTESS], 0), NUM(boss[AFTER_PRIESTESS].value), NOT_EQUAL, ENDIF };
    const short after_priestess[] = { DEAD(AFTER_PRIESTESS), LIVES(AFTER_TUREL), LIVES(AFTER_KAIN3), ENDIF };
    const short after_turel[] = { DEAD(AFTER_PRIESTESS), DEAD(AFTER_TUREL), LIVES(AFTER_KAIN3), ENDIF };
    const short after_kain[] = { DEAD(AFTER_PRIESTESS), DEAD(AFTER_KAIN3), ENDIF };
    const Edit if_lives = SWAP(end, lives), if_state[STORY_BOSSES] = { SWAP(end, after_priestess), SWAP(end, after_turel), SWAP(end, after_kain) };
    const short waits[] = { VARIABLE(elder, 1) }, hint_shown[] = { VARIABLE(elder, 3) };
    int i;

    for (i = 0; i < STORY_BOSSES; i++)
    {
        const int briefing = NEW_SCENES - i * 2, hint = briefing - 1;
        const short is_new[] = { VARIABLE(elder, 2), NUM(i + 1), LESS };
        const short is_known[] = { VARIABLE(elder, 2), NUM(i + 1), AT_LEAST, END, VARIABLE(elder, 3), NUM(0), AND };
        const short says[] = { VARIABLE(elder, 1), NUM(0), SET, TIMER(30), VARIABLE(elder, 2), NUM(i + 1), SET };
        const Edit brief_if[] = { SWAP(waits, is_new), if_state[i] }, hint_if[] = { SWAP(hint_shown, is_known), if_state[i] };
        const Edit brief_do = SWAP(waits, says);

        if (!copy_scene(d, BRIEFING, briefing, step[i].voice) || !briefing_waits(d, briefing) ||
            !copy_scene(d, HINT, hint, step[i].voice) || !hint_waits(d, hint, step[i].looks) ||
            !copy_call(d, ev, HINT, hint, hint_if, COUNT(hint_if)) || !copy_call(d, ev, BRIEFING, briefing, brief_if, COUNT(brief_if)) ||
            !edit_script(d, ev, E_ACTIONS, find_call(d, ev, briefing), &brief_do, 1))
        {
            return 0;
        }
    }

    return edit_script(d, ev, E_CONDITIONS, find_call(d, ev, BRIEFING), &if_lives, 1) &&
        edit_script(d, ev, E_CONDITIONS, find_call(d, ev, HINT), &if_lives, 1);
}

int story_lines_under1(Drm *d)
{
    enum { RAHAB_BRIEFING = -6, RAHAB_HINT = -15 };
    long ev = find_event(d, 2);
    short flag[STORY_BOSSES];
    int i;

    for (i = 0; i < STORY_BOSSES; i++)
    {
        flag[i] = unit_event(d, ev, boss[i].unit, boss[i].event);
    }

    return (ev != 0) && change_line(d, RAHAB_BRIEFING, TO_DUMAH, TO_BROTHERS) && briefing_waits(d, RAHAB_BRIEFING) &&
        change_line(d, RAHAB_HINT, TO_DUMAH_HINT, TO_BROTHERS_HINT) && hint_waits(d, RAHAB_HINT, MOST_LOOKS) && add_steps(d, ev, flag);
}

/* --- the other rooms --- */

/* The scene on the top of the ramp after Rahab. The disc's waits for the end of its line */
int story_line_aluka44(Drm *d)
{
    return change_line(d, -2, TO_DUMAH, TO_BROTHERS);
}

/* Ariel's two scenes at the rechargers of the Pillars ask only for her own count. The Elder God's count is 6 after the
 * second Kain. */
int ariel_leaves(Drm *pillars1)
{
    static const short scenes[] = { -13, -14 }, end[] = { ENDIF };
    long ev = find_event(pillars1, 3);
    const short elder = unit_event(pillars1, ev, "under1", 2), before[] = { VARIABLE(elder, 0), NUM(6), LESS, ENDIF };
    const Edit if_before = SWAP(end, before);
    int i, done = 1;

    for (i = 0; done && (i < COUNT(scenes)); i++)
    {
        const int call = find_call(pillars1, ev, scenes[i]);

        done = (call >= 0) && edit_script(pillars1, ev, E_CONDITIONS, call, &if_before, 1);
    }

    return done;
}
