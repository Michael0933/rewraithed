/*
 * -uncut: Kain waits for Raziel in the hall retreat7, on its crest. Raziel leaps in from the
 * climb, as in the Chronoplast. Kain laughs and vanishes. Then the lights of the door's lock fly
 * (uncut_kain3_lock.c).
 *
 *  - It happens one time.
 *  - Who comes from the other side, or in the spectral realm, starts on the crest without the leap.
 *  - A save can have the door open from before. Then it stays open, and they meet all the same.
 *
 * The leap's clips are the Chronoplast's (chrono1 event -1). The cameras are this port's.
 *
 * Called from uncut_kain3.c.
 */
#include "uncut_kain3.h"
#include "uncut_lair_retreat.h"
#include "uncut_link.h"

enum
{
    KAIN = 6850, KAIN_STANDS, RAZIEL_CLIPS, LEAP_CLIPS, RAZIEL_SPOT, KAIN_SPOT, HANGS, LEDGE, CAMERAS
};
#define CLIMB_TOP       6889                    /* in retreat6 */
#define HALL_OBJECTS    (CAMERAS - KAIN + 14)   /* 7 cuts have a camera and a target each */

enum { TALK = -1, LEAP = -2, CREST = -3 };      /* the other scenes are KAIN3_HALL_DOOR and KAIN3_HALL_END */
#define MET             VARIABLE(EVENT_NO(1), KAIN3_MET)
#define WAITS           VARIABLE(EVENT_NO(1), 3)        /* 1: Kain stands on the crest */
#define DOOR_ACTION     1       /* of uncut_retreat_door.c: the door lifts */
#define LAUGH           343

static const short raziel[3] = { 4657, 2578, 0 }, kain[3] = { 5463, 2678, 0 };
/* he hangs under the hall's edge, and then he stands on it */
static const short hangs[3] = { 1849, 5706, 2048 }, ledge[3] = { 2287, 5267, 2560 };
/* A script compares places in one room only. In retreat6 he hangs at 1,001. Over 1,030 he pulls himself up, and
 * the wall has given him his blade back (SPIDER.c). */
static const short climb_top[3] = { 6403, -7634, 1330 };

#define PULL            25      /* ticks of his own clip on the ledge */
#define LANDS           13      /* ticks of the clip until he touches the floor */

#define KAIN_LOOPS(s, host, clip, blend)    stage_clip(s, KAIN, host, clip, blend, ATTR_PLAYLOOP)
#define RAZIEL_LOOPS(s, clip, blend)        stage_clip(s, STAGE_RAZIEL, RAZIEL_CLIPS, clip, blend, ATTR_PLAYLOOP)

/* He laughs, spreads his arms, and is gone. Both cameras stay on one side of the line between the two */
static void talk(Stage *s)
{
    static const PathKey near_eye[] = { { 90, { 4720, 2950, 420 } }, { 0, { 4830, 2905, 430 } } }, near_target[] = STILL(5463, 2678, 465);
    static const PathKey last_eye[] = { { 120, { 3750, 3230, 820 } }, { 0, { 3900, 3130, 760 } } }, last_target[] = STILL(5463, 2678, 330);

    stage_event(s, TALK);
    stage_shot(s, near_eye, near_target);
    WAIT(s, 8);
    SAY(s, LAUGH);
    WAIT(s, 56);
    stage_shot(s, last_eye, last_target);
    stage_clip(s, KAIN, KAIN, 18, 12, ATTR_PLAY);
    WAIT(s, 38);
    WORDS(s, PIECE(KAIN, 6));      /* he fades (KAIN_Message) */
    WAIT(s, 42);
    WORDS(s, OBJ(KAIN), ATTR(ATTR_DESTROY), NUM(1), SET, BECOMES(KAIN3_HALL_THEN, KAIN3_TALKED));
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
    WORDS(s, BECOMES(MET, 1), HOLDS_RAZIEL);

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
    WORDS(s, BECOMES(MET, 1), HOLDS_RAZIEL, TIMER(1));
    stage_stand(s, STAGE_RAZIEL, RAZIEL_SPOT);
    RAZIEL_LOOPS(s, 1, 0);
    WORDS(s, CALL(EVENT_NO(TALK)));
    ACTION(s);

    stage_event(s, KAIN3_HALL_DOOR);
    WORDS(s, LOOKS_AT(RETREAT_DOOR_ID));
    stage_shot(s, eye, target);         /* at once: the picture before it can have a lens that the hall's fog does not fit */
    WAIT(s, 25);
    WORDS(s, BECOMES(KAIN3_HALL_THEN, KAIN3_DOOR_LIFTS));
    WAIT(s, 120);
    WORDS(s, FREES_RAZIEL);
    ACTION(s);

    stage_event(s, KAIN3_HALL_END);
    WORDS(s, FREES_RAZIEL);
    ACTION(s);
}

/* event 1, which has the door already */
static void state(Stage *s)
{
    static const short lifts[] = { IF, IS(KAIN3_HALL_OPEN, 0), IS(KAIN3_HALL_THEN, KAIN3_DOOR_LIFTS), ENDIF };

    stage_event(s, 1);
    stage_when(s, DOOR_ACTION, lifts, COUNT(lifts));

    /* He stands on the crest long before anybody sees him, as his birth starts his lightning for a moment */
    WORDS(s, BECOMES(WAITS, 0));
    ACTION_IF(s, ROOM_LOADED);
    WORDS(s, BECOMES(WAITS, 1), OBJ(KAIN), ATTR(ATTR_INTRO), NUM(1), SET, OBJ(KAIN), ATTR(ATTR_STOPCONTROL), END);
    stage_stand(s, KAIN, KAIN_SPOT);
    WORDS(s, OBJ(KAIN), ATTR(ATTR_USEFLOORLIGHTING), NUM(0), SET);
    KAIN_LOOPS(s, KAIN_STANDS, 3, 0);
    ACTION_IF(s, IS(MET, 0), IS(WAITS, 0));

    WORDS(s, CALL(EVENT_NO(CREST)));
    ACTION_IF(s, IS(MET, 0), IN_MATERIAL, RAZIEL_IN(KAIN_SPOT, 1500, 1500, 300));
    WORDS(s, CALL(EVENT_NO(LEAP)));
    ACTION_IF(s, IS(MET, 0), IN_MATERIAL, RAZIEL_IN(HANGS, 700, 700, 1000));
    WORDS(s, BECOMES(KAIN3_HALL_THEN, KAIN3_TALK_OVER), BECOMES(KAIN3_LOCK_PHASE, KAIN3_LOCK_COUNTS));
    ACTION_IF(s, IS(KAIN3_HALL_THEN, KAIN3_TALKED), IS(KAIN3_HALL_OPEN, 0));
    WORDS(s, BECOMES(KAIN3_HALL_THEN, KAIN3_TALK_OVER), CALL(EVENT_NO(KAIN3_HALL_END)));
    ACTION_IF(s, IS(KAIN3_HALL_THEN, KAIN3_TALKED), IS(KAIN3_HALL_OPEN, 1));
}

int kain3_hall(Drm *hall, Drm *climb, Drm *chrono)
{
    static const char *const host[] = { "pilhostk", "prthstr", "cronhstr" };
    static const short below[3] = { 5463, 2678, -2000 }, high[3] = { 5463, 2678, 9 };
    const long doorway = portal_to(climb, KAIN3_HALL);
    Stage s, c;
    int i;

    if ((find_event(hall, 1) == 0) || (find_event(hall, TALK) != 0) || (find_event(climb, 1) != 0) || (doorway == 0))
    {
        return 0;
    }

    add_object_name(hall, "Kain");
    stage_open(&s, hall, HALL_OBJECTS, CAMERAS, 40);
    stage_take(&s, chrono, "Kain", 0, KAIN, 0, high, stage_turn(kain, raziel));

    for (i = 0; i < COUNT(host); i++)
    {
        add_object_name(hall, host[i]);
        stage_put(&s, KAIN_STANDS + i, host[i], 0, below, 0);
    }

    stage_put(&s, RAZIEL_SPOT, "marker", 40, raziel, stage_turn(raziel, kain));
    stage_put(&s, KAIN_SPOT, "marker", 41, kain, stage_turn(kain, raziel));
    stage_put(&s, HANGS, "marker", 42, hangs, 512);
    stage_put(&s, LEDGE, "marker", 43, ledge, stage_turn(ledge, kain));
    talk(&s);
    leap(&s, chrono);
    other_scenes(&s);
    state(&s);

    stage_open(&c, climb, 1, 0, 0);
    stage_put(&c, CLIMB_TOP, "marker", 42, climb_top, 0);
    stage_event(&c, 1);
    c.there = hash_unit(KAIN3_HALL);
    /* The scene takes him over the doorway. So its signal comes from here: else the game would not know that he is in the hall, and
     * would not load the rooms behind it */
    WORDS(&c, CALL(SIGNAL_NO((int)g32(climb, doorway + P_NUMBER))), CALL(EVENT_THERE(LEAP)));
    ACTION_IF(&c, IS(VARIABLE(EVENT_THERE(1), KAIN3_MET), 0), IN_MATERIAL, RAZIEL_IN(CLIMB_TOP, 700, 700, 300));

    return stage_close(&s) && stage_close(&c);
}
