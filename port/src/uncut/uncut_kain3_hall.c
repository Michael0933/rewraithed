/*
 * -uncut: Kain waits for Raziel in the hall retreat7, on its crest. Raziel leaps in from the
 * climb, as in the Chronoplast. They speak five lines that no other room plays. Then Kain
 * vanishes, and the door lifts.
 *
 *  - It happens one time, when Raziel has all five elements that the fight needs. Until then the
 *    hall is empty and the door stays shut.
 *  - Who comes from the other side, or in the spectral realm, starts on the crest without the leap.
 *  - A save can have the door open from before. Then it stays open, and they meet all the same.
 *
 * The Lost Levels have this meeting as a silent vision of the Chronoplast (movie6), in a copy of the
 * hall. Its camera is the first one here. Three others are the Chronoplast's own of the meeting
 * there (chrono1 event -1), turned to the two actors. The rest is this port's.
 *
 * After Kain's death the Elder God speaks one time in the climb (retreat6): "From this summit".
 *
 * Called from uncut_kain3.c.
 */
#include "uncut_kain3.h"
#include "uncut_lair_retreat.h"

enum
{
    KAIN = 6850, KAIN_CLIPS, KAIN_STANDS, RAZIEL_CLIPS, LEAP_CLIPS, RAZIEL_SPOT, KAIN_SPOT, HANGS, LEDGE, CAMERAS
};
#define CLIMB_TOP       6889                    /* in retreat6 */
#define HALL_OBJECTS    (CAMERAS - KAIN + 28)   /* 14 cuts have a camera and a target each */

/* the scenes, and the variables of event 1. The first one is uncut_retreat_door.c's: 1 when the door is open */
enum { TALK = -1, LEAP = -2, CREST = -3, DOOR = -4, END_SCENE = -5 };
#define STATE(v)        VARIABLE(EVENT_NO(1), v)
#define OPEN            0
#define MET             KAIN3_MET
#define THEN            2       /* what comes after the talk */
#define WAITS           3       /* 1: Kain stands on the crest */
enum { NOTHING, TALKED, ENDS, LIFTS };
#define DOOR_ACTION     1       /* of uncut_retreat_door.c: the door lifts */

static const short raziel[3] = { 4657, 2578, 0 }, kain[3] = { 5463, 2678, 0 };
/* he hangs under the hall's edge, and then he stands on it */
static const short hangs[3] = { 1849, 5706, 2048 }, ledge[3] = { 2287, 5267, 2560 };
/* A script compares places in one room only. In retreat6 he hangs at 1,001. Over 1,030 he pulls himself up, and
 * the wall has given him his blade back (SPIDER.c). */
static const short climb_top[3] = { 6403, -7634, 1330 };

/* The abilities of the five elements that hurt him: Sunlight, Water, Stone, Fire and Sound */
#define ALL_ELEMENTS    HAS_ABILITY(12), HAS_ABILITY(13), HAS_ABILITY(14), HAS_ABILITY(15), HAS_ABILITY(17)

#define SUMMIT_LINE     VARIABLE(EVENT_NO(1), 0)   /* of retreat6: 1 when the Elder God has said it */
#define WHOLE_ROOM      30000                   /* a box is in one room only */

#define CIRCLE_KEYS     3       /* the vision goes further round, but there the hall has the door's wall */
#define CIRCLE_HEIGHT   1092
#define PULL            25      /* ticks of his own clip on the ledge */
#define LANDS           13      /* ticks of the clip until he touches the floor */

/* A set-up of the Chronoplast's meeting, from the paths `eye` and `target`. The two stand there at the markers 12 and
 * 11. It keeps its place beside Raziel, or beside Kain. */
static Setup from_chrono(Stage *s, Drm *chrono, int eye, int target, int besideKain)
{
    static const short *const here[2] = { raziel, kain };
    long there[2] = { find_intro(chrono, "marker", 12), find_intro(chrono, "marker", 11) };
    short at[2][3];
    Turn turn = { .far = 0 };
    int k;

    intro_place(chrono, there[0], at[0]);
    intro_place(chrono, there[1], at[1]);

    for (k = 0; k < 3; k++)
    {
        turn.from[k] = at[besideKain][k];
        turn.to[k] = here[besideKain][k];
    }

    turn.angle = stage_turn(raziel, kain) - stage_turn(at[0], at[1]);

    s->d->bad |= (there[0] == 0) || (there[1] == 0);

    return stage_setup_of(s, chrono, eye, target, &turn);
}

#define KAIN_LOOPS(s, host, clip, blend)    stage_clip(s, KAIN, host, clip, blend, ATTR_PLAYLOOP)
#define RAZIEL_LOOPS(s, clip, blend)        stage_clip(s, STAGE_RAZIEL, RAZIEL_CLIPS, clip, blend, ATTR_PLAYLOOP)

/* the vision's camera, at one height */
static void circle(Stage *s, Drm *vision)
{
    static const PathKey target[] = STILL(5019, 2594, 379);
    long spot = find_intro(vision, "marker", 1);
    const Turn turn = { { g16(vision, spot + I_PLACE), g16(vision, spot + I_PLACE + 2), 0 }, { raziel[0], raziel[1], 0 }, -922, 0 };
    PathKey key[PATH_KEYS];
    int i;

    if ((spot == 0) || !stage_keys(vision, 1, &turn, key))
    {
        s->d->bad = 1;
        return;
    }

    for (i = 0; i < CIRCLE_KEYS; i++)
    {
        key[i].at[2] = CIRCLE_HEIGHT;
    }

    key[CIRCLE_KEYS - 1].frames = 0;
    stage_shot(s, key, target);
}

/* 412, 195, 345, 215, 424. All cameras but the circle stay on one side of the line between the two */
static void talk(Stage *s, Drm *chrono, Drm *vision)
{
    static const PathKey beside_eye[] = STILL(4720, 3080, 394), beside_target[] = STILL(5423, 2702, 510);
    static const PathKey high_eye[] = STILL(2700, 4700, 2600), high_target[] = STILL(4650, 3140, 700);
    static const PathKey sinks_eye[] = { { 115, { 2700, 4700, 2600 } }, { 0, { 3200, 4300, 2100 } } };
    static const PathKey sinks_target[] = { { 115, { 4650, 3140, 700 } }, { 0, { 4850, 2950, 500 } } };
    static const PathKey near_eye[] = { { 190, { 4500, 3070, 415 } }, { 0, { 4800, 2945, 440 } } }, near_target[] = STILL(5463, 2678, 450);
    static const PathKey last_eye[] = STILL(3850, 3150, 800), last_target[] = STILL(5463, 2678, 330);
    /* The first one is farther to the side than the Chronoplast's: nearer, the glow of the blade draws bands over the picture */
    const Setup beside = stage_setup(s, beside_eye, beside_target), high = stage_setup(s, high_eye, high_target);
    const Setup over_raziel = from_chrono(s, chrono, 27, 28, 0), on_raziel = from_chrono(s, chrono, 29, 16, 0);
    const Setup past_kain = from_chrono(s, chrono, 43, 42, 1);

    stage_event(s, TALK);
    circle(s, vision);
    WAIT(s, 30);
    RAZIEL_LOOPS(s, 8, 40);
    WAIT(s, 15);
    SAY(s, 412);
    WAIT(s, 165);
    stage_cut(s, beside);
    WAIT(s, 130);
    stage_cut(s, over_raziel);
    KAIN_LOOPS(s, KAIN_CLIPS, 1, 30);
    WAIT(s, 100);
    SAID(s);
    WAIT(s, 8);

    stage_cut(s, on_raziel);
    SAY(s, 195);
    WAIT(s, 90);
    SAID(s);
    WAIT(s, 8);

    stage_cut(s, beside);
    KAIN_LOOPS(s, KAIN_STANDS, 3, 20);
    SAY(s, 345);
    WAIT(s, 150);
    stage_cut(s, high);
    WAIT(s, 70);
    SAID(s);
    WAIT(s, 6);

    stage_cut(s, past_kain);
    SAY(s, 215);
    WAIT(s, 95);
    SAID(s);
    WAIT(s, 8);

    stage_cut(s, over_raziel);
    RAZIEL_LOOPS(s, 1, 40);
    SAY(s, 424);
    WAIT(s, 125);
    stage_shot(s, sinks_eye, sinks_target);
    WAIT(s, 115);
    stage_cut(s, on_raziel);
    WAIT(s, 80);
    RAZIEL_LOOPS(s, 8, 30);
    WAIT(s, 20);
    stage_shot(s, near_eye, near_target);
    WAIT(s, 40);
    stage_clip(s, KAIN, KAIN, 18, 12, ATTR_PLAY);      /* "the final test". The clip ends in a crouch, so it is cut */
    WAIT(s, 58);
    KAIN_LOOPS(s, KAIN_STANDS, 3, 14);
    SAID(s);
    WAIT(s, 15);

    stage_shot(s, last_eye, last_target);
    WAIT(s, 10);
    WORDS(s, PIECE(KAIN, 6));      /* he fades (KAIN_Message) */
    WAIT(s, 60);
    WORDS(s, OBJ(KAIN), ATTR(ATTR_DESTROY), NUM(1), SET);
    RAZIEL_LOOPS(s, 1, 20);
    WORDS(s, BECOMES(STATE(THEN), TALKED));
    ACTION(s);
}

/* He leaps with the clips of the Chronoplast (chrono1 event -1) */
static void leap(Stage *s, Drm *chrono)
{
    static const Part clips[] = { { EVENT_ID_INSTANCE, "cronhstr", 0, LEAP_CLIPS, 0 } };
    static const Piece jumps = { NO_OWN, 242, ATTR_HOSTINSTANCE, 246, ATTR_PLAY }, lands = { NO_OWN, 253, ATTR_HOSTINSTANCE, 257, ATTR_PLAY };
    static const PathKey rises_eye[] = { { 28, { 4373, 3161, 2600 } }, { 42, { 4150, 3390, 2860 } }, { 0, { 3500, 4040, 2800 } } };
    static const PathKey rises_target[] = { { 28, { 1990, 5550, 2520 } }, { 42, { 2060, 5474, 2740 } }, { 0, { 2060, 5474, 2790 } } };
    static const PathKey past_eye[] = { { 30, { 2060, 5760, 3150 } }, { 32, { 2200, 5640, 3110 } }, { 0, { 3060, 4960, 2720 } } };
    static const PathKey past_target[] = { { 30, { 4700, 3100, 1500 } }, { 32, { 4850, 3010, 1330 } }, { 0, { 5463, 2678, 420 } } };
    static const PathKey crouch_eye[] =
    {
        { 12, { 2990, 4560, 2790 } }, { 14, { 2985, 4565, 2770 } }, { 14, { 2960, 4590, 2640 } }, { 0, { 2960, 4590, 2650 } }
    };
    static const PathKey crouch_target[] =
    {
        { 14, { 2287, 5267, 2810 } }, { 16, { 2287, 5267, 2800 } }, { 11, { 2287, 5267, 2770 } }, { 0, { 2287, 5267, 3500 } }
    };
    static const PathKey lands_eye[] =
    {
        { 14, { 5750, 1350, 170 } }, { 20, { 5750, 1350, 170 } }, { 50, { 5740, 1370, 180 } }, { 0, { 5560, 1690, 260 } }
    };
    static const PathKey lands_target[] =
    {
        { 8, { 4850, 2610, 950 } }, { 26, { 4930, 2620, 440 } }, { 50, { 4950, 2620, 420 } }, { 0, { 5000, 2620, 400 } }
    };

    stage_event(s, LEAP);
    WORDS(s, BECOMES(STATE(MET), 1), HOLDS_RAZIEL);

    /* the camera in the hall comes up with him as he pulls himself up. The game took him off the wall in the air.
     * With a floor under him for a moment, out of the picture, he does not fall */
    stage_shot(s, rises_eye, rises_target);
    stage_stand(s, STAGE_RAZIEL, RAZIEL_SPOT);
    WAIT(s, 3);
    stage_stand(s, STAGE_RAZIEL, HANGS);
    stage_clip(s, STAGE_RAZIEL, 0, 8, 0, ATTR_PLAY);
    WAIT(s, PULL);
    RAZIEL_LOOPS(s, 1, 12);
    WAIT(s, 45);

    /* past his shoulder, until Kain is in the middle */
    stage_stand(s, STAGE_RAZIEL, LEDGE);
    stage_shot(s, past_eye, past_target);
    WAIT(s, 60);

    /* the camera sinks with the crouch, and looks up after him. The clip has 23 frames, and the last ones leave the picture */
    stage_shot(s, crouch_eye, crouch_target);
    WAIT(s, 14);
    stage_pieces(s, chrono, -1, 0, clips, 1, &jumps, 1);
    WAIT(s, 27);

    stage_shot(s, lands_eye, lands_target);
    stage_stand(s, STAGE_RAZIEL, RAZIEL_SPOT);
    stage_pieces(s, chrono, -1, 0, clips, 1, &lands, 1);
    WAIT(s, LANDS);
    WORDS(s, SHAKES(10, 12));
    WAIT(s, 34 - LANDS);
    RAZIEL_LOOPS(s, 1, 26);
    WAIT(s, 46);
    WORDS(s, CALL(EVENT_NO(TALK)));
    ACTION(s);
}

/* the other ways in and out of the talk */
static void other_scenes(Stage *s)
{
    static const PathKey eye[] = STILL(3900, 3860, 700), target[] = STILL(7500, 100, 1350);

    stage_event(s, CREST);
    WORDS(s, BECOMES(STATE(MET), 1), HOLDS_RAZIEL, TIMER(1));
    stage_stand(s, STAGE_RAZIEL, RAZIEL_SPOT);
    RAZIEL_LOOPS(s, 1, 0);
    WORDS(s, CALL(EVENT_NO(TALK)));
    ACTION(s);

    stage_event(s, DOOR);
    WORDS(s, PLAYER, ATTR(ATTR_LOOKAT), OBJ(RETREAT_DOOR_ID), ATTR(ATTR_POSITION), SET);
    WAIT(s, 10);
    stage_shot(s, eye, target);
    WAIT(s, 15);
    WORDS(s, BECOMES(STATE(THEN), LIFTS));
    WAIT(s, 120);
    WORDS(s, FREES_RAZIEL);
    ACTION(s);

    stage_event(s, END_SCENE);
    WORDS(s, FREES_RAZIEL);
    ACTION(s);
}

/* event 1, which has the door already */
static void state(Stage *s)
{
    static const short lifts[] = { IF, IS(STATE(OPEN), 0), IS(STATE(THEN), LIFTS), ENDIF };

    stage_event(s, 1);
    stage_when(s, DOOR_ACTION, lifts, COUNT(lifts));

    /* A room can load before Raziel has his abilities. So Kain comes when all five elements are there. He
     * stands on the crest long before anybody sees him, as his birth starts his lightning for a moment */
    WORDS(s, BECOMES(STATE(WAITS), 0));
    ACTION_IF(s, OBJ(ROOM_LOADS), ATTR(ATTR_CROSSED), END);
    WORDS(s, BECOMES(STATE(WAITS), 1), OBJ(KAIN), ATTR(ATTR_INTRO), NUM(1), SET, OBJ(KAIN), ATTR(ATTR_STOPCONTROL), END);
    stage_stand(s, KAIN, KAIN_SPOT);
    WORDS(s, OBJ(KAIN), ATTR(ATTR_USEFLOORLIGHTING), NUM(0), SET);
    KAIN_LOOPS(s, KAIN_STANDS, 3, 0);
    ACTION_IF(s, IS(STATE(MET), 0), IS(STATE(WAITS), 0), ALL_ELEMENTS);

    WORDS(s, CALL(EVENT_NO(CREST)));
    ACTION_IF(s, IS(STATE(MET), 0), IN_MATERIAL, ALL_ELEMENTS, RAZIEL_IN(KAIN_SPOT, 1500, 1500, 300));
    WORDS(s, CALL(EVENT_NO(LEAP)));
    ACTION_IF(s, IS(STATE(MET), 0), IN_MATERIAL, ALL_ELEMENTS, RAZIEL_IN(HANGS, 700, 700, 1000));
    WORDS(s, BECOMES(STATE(THEN), ENDS), CALL(EVENT_NO(DOOR)));
    ACTION_IF(s, IS(STATE(THEN), TALKED), IS(STATE(OPEN), 0));
    WORDS(s, BECOMES(STATE(THEN), ENDS), CALL(EVENT_NO(END_SCENE)));
    ACTION_IF(s, IS(STATE(THEN), TALKED), IS(STATE(OPEN), 1));
}

int kain3_hall(Drm *hall, Drm *climb, Drm *chrono, Drm *vision)
{
    static const char *const host[] = { "cronhstk", "pilhostk", "prthstr", "cronhstr" };
    static const short below[3] = { 5463, 2678, -2000 }, high[3] = { 5463, 2678, 9 };
    Stage s, c;
    int i;

    if ((find_event(hall, 1) == 0) || (find_event(hall, TALK) != 0) || (find_event(climb, 1) != 0))
    {
        return 0;
    }

    add_object_name(hall, "Kain");
    stage_open(&s, hall, HALL_OBJECTS, CAMERAS, 40);
    stage_take(&s, chrono, "Kain", 0, KAIN, 0, high, stage_turn(kain, raziel));

    for (i = 0; i < COUNT(host); i++)
    {
        add_object_name(hall, host[i]);
        stage_put(&s, KAIN_CLIPS + i, host[i], 0, below, 0);
    }

    stage_put(&s, RAZIEL_SPOT, "marker", 40, raziel, stage_turn(raziel, kain));
    stage_put(&s, KAIN_SPOT, "marker", 41, kain, stage_turn(kain, raziel));
    stage_put(&s, HANGS, "marker", 42, hangs, 512);
    stage_put(&s, LEDGE, "marker", 43, ledge, stage_turn(ledge, kain));
    talk(&s, chrono, vision);
    leap(&s, chrono);
    other_scenes(&s);
    state(&s);

    stage_open(&c, climb, 1, 0, 0);
    stage_put(&c, CLIMB_TOP, "marker", 42, climb_top, 0);
    stage_event(&c, 1);
    c.there = hash_unit("retreat7");
    WORDS(&c, CALL(EVENT_THERE(LEAP)));
    ACTION_IF(&c, IS(VARIABLE(EVENT_THERE(1), MET), 0), IN_MATERIAL, ALL_ELEMENTS, RAZIEL_IN(CLIMB_TOP, 700, 700, 300));
    c.there = hash_unit(KAIN3_ARENA);
    WORDS(&c, BECOMES(SUMMIT_LINE, 1), VOICE(451));
    ACTION_IF(&c, IS(SUMMIT_LINE, 0), IS(VARIABLE(EVENT_THERE(KAIN3_FIGHT), 0), FIGHT_WON), RAZIEL_IN(CLIMB_TOP, WHOLE_ROOM, WHOLE_ROOM, WHOLE_ROOM));

    return stage_close(&s) && stage_close(&c);
}
