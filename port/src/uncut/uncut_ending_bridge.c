/*
 * -uncut: the first part of the original ending (uncut_ending.h), at the bridge before the Pinnacle. The tower shakes, the vampires die in
 * ten pictures (uncut_ending_views.c), and Raziel climbs out of the tower. He leaps onto the roof of the gate, and flies away.
 *
 *  - He climbs over the edge behind the gate, walks into the picture and stops. The camera moves from his last step
 *    on, as at the disc's chrono1. Its way is that of the disc's movie5.
 *  - The leap onto the roof is the one of the disc's retreat7, with the clips of cronhstr. They alone do not go as high, so an
 *    object carries him (uncut_ending_play.c).
 *  - The chord of the Pinnacle's pipes and the rumble of the disc's pillars9 end when he comes out.
 *
 * Called from uncut_ending.c.
 */
#include "Libs/SDK.h"

#include "uncut_cathedral.h"
#include "uncut_ending.h"
#include "uncut_link.h"

/* the ticks at which each shot starts, 30 a second */
enum
{
    TOWER = 0, PICTURES = 130, GATE = PICTURES + 5 * 60 + 5 * 70, COMES_OUT = GATE + 274, LEAP = COMES_OUT + 120, FACE = LEAP + 60, AWAY = FACE + 90,
    BRIDGE_END = AWAY + 150
};

/* ticks of what he does */
enum
{
    CATCHES = GATE + 12, PULLS = GATE + 24, STANDS_UP = GATE + 52, WALKS = GATE + 60, TURNS = GATE + 134,    /* he climbs */
    WALKS_OUT = COMES_OUT - 8,
    LEAPS = LEAP + 5, RISES = LEAPS + 14, FLIES_UP = LEAPS + 24, LANDS = FACE - 18, LOOKS_UP = FACE + 10,
    RUNS = AWAY + 4, OFF_THE_EDGE = RUNS + 46, WINGS = OFF_THE_EDGE + 12, GLIDES = OFF_THE_EDGE + 35, IS_GONE = AWAY + 138
};

/* his own clips, and the two of cronhstr */
enum { STAND = 0, CATCH = 7, PULL_UP = 8, RUN = 12, SPREAD = 16, GLIDE = 18, JUMP = 27, HOST_LEAP = 0, HOST_LAND = 1 };

enum
{
    FAR_AWAY = ENDING_BRIDGE_ID, INSIDE, OUTSIDE, ON_ROOF, HOST,
    EDGE_WAY, LEAP_WAY, FLIGHT_WAY,     /* the objects that carry him */
    CHORD, RUMBLE, CRIES
};

#define MIDDLE_Y        -8950
#define EAST            1024            /* his turn along the bridge, of 4096 */
#define SOUTH           2048            /* to his left */

static const struct { short id, at[3]; } marker[] =
{
    { FAR_AWAY, { 17000, MIDDLE_Y, 7678 } },    /* where nobody sees him while the vampires die */
    { INSIDE, { 760, -8650, 14080 } }, { OUTSIDE, { 2700, MIDDLE_Y, 13990 } }, { ON_ROOF, { 2000, MIDDLE_Y, 17280 } }
};

static const PathKey edge_way[] = { { 5, { -553, -8900, 12983 } }, { 0, { -493, -8900, 13569 } } };
static const PathKey leap_way[] = { { 4, { 2700, MIDDLE_Y, 13990 } }, { 8, { 2700, MIDDLE_Y, 15200 } }, { 6, { 2700, MIDDLE_Y, 16600 } }, { 0, { 2700, MIDDLE_Y, 18300 } } };
static const PathKey flight_way[] =
{
    { 12, { 2000, MIDDLE_Y, 17280 } }, { 34, { 2040, -8730, 17280 } }, { 12, { 2040, -7560, 17280 } }, { 18, { 2040, -7000, 17450 } }, { 24, { 2060, -6000, 17340 } }, { 24, { 2080, -4200, 16930 } },
    { 20, { 2100, -1750, 16280 } }, { 0, { 2130, 600, 15580 } }
};

typedef struct
{
    short at;
    PathKey eye[13], aim[13];
} Shot;

static const Shot shot[] =
{
    { TOWER, { { 130, { 16900, -8780, 7820 } }, { 0, { 16100, -8780, 7795 } } }, { { 130, { 12615, -8855, 10395 } }, { 0, { 11907, -8853, 10518 } } } },
    { GATE,
        { { 127, { 3390, -9280, 14140 } }, { 13, { 3230, -9250, 14140 } }, { 13, { 3187, -9243, 14154 } }, { 13, { 3071, -9225, 14193 } }, { 13, { 2900, -9198, 14250 } },
          { 13, { 2691, -9166, 14320 } }, { 13, { 2465, -9130, 14395 } }, { 13, { 2239, -9094, 14470 } }, { 13, { 2030, -9062, 14540 } }, { 13, { 1859, -9035, 14597 } },
          { 13, { 1743, -9017, 14636 } }, { 17, { 1700, -9010, 14650 } }, { 0, { 1700, -9010, 14650 } } },
        { { 127, { 760, -8880, 14150 } }, { 13, { 760, -8880, 14150 } }, { 13, { 760, -8878, 14157 } }, { 13, { 760, -8873, 14175 } }, { 13, { 760, -8865, 14202 } },
          { 13, { 760, -8855, 14234 } }, { 13, { 760, -8845, 14270 } }, { 13, { 760, -8835, 14306 } }, { 13, { 760, -8825, 14338 } }, { 13, { 760, -8817, 14365 } },
          { 13, { 760, -8812, 14383 } }, { 17, { 760, -8810, 14390 } }, { 0, { 760, -8810, 14390 } } } },
    { COMES_OUT, { { 120, { 3650, -9230, 14400 } }, { 0, { 4250, -9150, 14300 } } }, { { 120, { 1400, -8760, 14400 } }, { 0, { 2500, -8800, 14260 } } } },
    { LEAP,
        { { 18, { 3500, -8350, 14200 } }, { 6, { 3490, -8360, 13850 } }, { 9, { 3490, -8360, 13800 } }, { 27, { 3490, -8360, 13800 } }, { 0, { 3490, -8360, 13800 } } },
        { { 18, { 2700, -8950, 14280 } }, { 6, { 2700, -8950, 14230 } }, { 9, { 2700, -8950, 14300 } }, { 27, { 2700, -8950, 14950 } }, { 0, { 2700, -8950, 15500 } } } },
    { FACE,
        { { 10, { 2215, -8545, 17600 } }, { 30, { 2213, -8547, 17606 } }, { 50, { 2200, -8560, 17735 } }, { 0, { 2195, -8580, 17740 } } },
        { { 10, { 2060, -8950, 17575 } }, { 30, { 2058, -8950, 17582 } }, { 50, { 2012, -8950, 17705 } }, { 0, { 2010, -8950, 17710 } } } },
    { AWAY,
        { { 75, { 1100, -10250, 18450 } }, { 75, { 1150, -10300, 18600 } }, { 0, { 1200, -10150, 18600 } } },
        { { 75, { 2100, -8800, 17450 } }, { 75, { 2150, -6500, 17000 } }, { 0, { 2150, -3000, 16100 } } } }
};

/* the picture of shot `i`, in its tick */
static void cut_to(Stage *s, int *now, int i)
{
    stage_until(s, now, shot[i].at);
    stage_shot(s, shot[i].eye, shot[i].aim);
}

/* he plays a clip of his own, or of cronhstr */
static void plays(Stage *s, int *now, int tick, int clip, int blend, int how)
{
    stage_until(s, now, tick);
    stage_clip(s, STAGE_RAZIEL, 0, clip, blend, how);
}

/* the object takes him along its way, for `ticks` */
static void carried(Stage *s, int *now, int tick, int id, int ticks)
{
    stage_until(s, now, tick);
    WORDS(s, DESTROYS(id, ENDING_CARRIES), ON_PATH(id, ATTR_PLAYTO, ticks));
}

/* The chord of the organ and the rumble, for all that one sees of the tower and the vampires */
static void add_sounds_of_the_tower(Stage *s)
{
    enum { DIES_AWAY = 80, SOFTER = 20 };
    static const StageStart start[] = { { CHORD, 0, 0 }, { CHORD, 1, 0 }, { CHORD, 2, 0 }, { CHORD, 3, 0 }, { RUMBLE, 0, 0 } };
    int k, now = 0;

    stage_keep_sounding(s, &now, PICTURES - 15, start, COUNT(start));
    WORDS(s, SOUND(RUMBLE, 0, ATTR_SET_VOLUME), -35, 25, END);
    stage_until(s, &now, GATE);

    for (k = 0; k < ORGAN_PIPES; k++)
    {
        WORDS(s, SOUND(CHORD, k, ATTR_SET_VOLUME), -SOFTER, COMES_OUT - GATE, END);
    }

    stage_until(s, &now, COMES_OUT);

    for (k = 0; k < ORGAN_PIPES; k++)
    {
        WORDS(s, SOUND(CHORD, k, ATTR_SET_VOLUME), -127, DIES_AWAY, END);
    }

    WORDS(s, SOUND(RUMBLE, 0, ATTR_SET_VOLUME), -127, DIES_AWAY, END);
    stage_until(s, &now, COMES_OUT + DIES_AWAY);

    for (k = 0; k < ORGAN_PIPES; k++)
    {
        WORDS(s, SOUND(CHORD, k, ATTR_STOP), END);
    }

    WORDS(s, SOUND(RUMBLE, 0, ATTR_STOP), END);
    ACTION_IF(s, IS(ENDING_STATE, 1));
}

#define SHAKE_OF(units) ((units) * 100 / 128)   /* SHAKE has the percent of 128 */

static void add_story(Stage *s)
{
    int now = 0, cut = PICTURES, i;

    WORDS(s, BECOMES(ENDING_STATE, 1), BECOMES(ENDING_PICTURE, 0), HOLDS_HIM, RAZIEL_ASKS(ENDING_LEAVES));
    stage_stand(s, STAGE_RAZIEL, FAR_AWAY);
    stage_fog(s, 14000, 30000);
    cut_to(s, &now, 0);
    WORDS(s, SHAKES(PICTURES - 1, SHAKE_OF(16)), TIMER(1), BECOMES(ENDING_STATE, 2));
    now++;

    for (i = 0; i < ENDING_VIEWS; i++)
    {
        stage_until(s, &now, cut - PICTURE_LEAD);
        WORDS(s, BECOMES(ENDING_PICTURE, i + 1), TIMER(1), BECOMES(ENDING_PICTURE, 0));
        now++;
        stage_until(s, &now, cut);
        stage_cut(s, ending_view_cut(s, i));

        if (i == 0)
        {
            WORDS(s, SHAKES(GATE - PICTURES - 1, SHAKE_OF(5)));
        }

        cut += ending_view_ticks(i);
    }

    /* he climbs out of the tower */
    stage_until(s, &now, GATE);
    stage_fog_back(s);
    WORDS(s, RAZIEL_ASKS(ENDING_LAKE_NEARS));
    s->there = hash_unit(ENDING_TOWER);         /* the game ends the fog of a room beside this one where this one's ends */
    WORDS(s, OBJ(ROOM_THERE), ATTR(ATTR_FOGFAR), NUM(30000), SET, OBJ(ROOM_THERE), ATTR(ATTR_FOGNEAR), NUM(14000), SET);
    WORDS(s, SHAKES(COMES_OUT - GATE - 1, SHAKE_OF(4)), DESTROYS(EDGE_WAY, ENDING_CARRIES), RAZIEL_ASKS(ENDING_HANGS), RAZIEL_ASKS(ENDING_COMES));
    cut_to(s, &now, 1);
    plays(s, &now, CATCHES, CATCH, 2, ATTR_PLAY);
    WORDS(s, ON_PATH(EDGE_WAY, ATTR_PLAYTO, 5));
    plays(s, &now, PULLS, PULL_UP, 2, ATTR_PLAY);
    WORDS(s, RAZIEL_ASKS(ENDING_LETS_GO));
    plays(s, &now, STANDS_UP, STAND, 9, ATTR_PLAYLOOP);
    WORDS(s, RAZIEL_ASKS(ENDING_STANDS));
    stage_until(s, &now, WALKS);
    WORDS(s, WALKS_TO(INSIDE));
    stage_until(s, &now, TURNS);
    WORDS(s, PLAYER, ATTR(ATTR_MOVETOROT), OBJ(OUTSIDE), ATTR(ATTR_ROTATION), SET);

    /* and onto the roof of its gate */
    stage_until(s, &now, WALKS_OUT);
    WORDS(s, WALKS_TO(OUTSIDE));
    cut_to(s, &now, 2);
    WORDS(s, SHAKES(60, SHAKE_OF(2)));
    cut_to(s, &now, 3);
    stage_until(s, &now, LEAPS);
    stage_clip(s, STAGE_RAZIEL, HOST, HOST_LEAP, 4, ATTR_PLAY);
    carried(s, &now, RISES, LEAP_WAY, 18);
    plays(s, &now, FLIES_UP, JUMP, 4, ATTR_PLAY);
    stage_until(s, &now, LANDS);
    WORDS(s, RAZIEL_ASKS(ENDING_LETS_GO), RAZIEL_ASKS(ENDING_DARK));        /* the light of the blade would shine through the roof */
    stage_stand(s, STAGE_RAZIEL, ON_ROOF);
    stage_clip(s, STAGE_RAZIEL, HOST, HOST_LAND, 0, ATTR_PLAY);
    cut_to(s, &now, 4);
    WORDS(s, RAZIEL_ASKS(ENDING_LIT));
    plays(s, &now, LOOKS_UP, STAND, 24, ATTR_PLAYLOOP);

    /* he turns to his left, runs, and flies until the night has him */
    stage_until(s, &now, AWAY - 1);
    stage_fog(s, 4500, 8000);
    cut_to(s, &now, 5);
    plays(s, &now, RUNS, RUN, 5, ATTR_PLAYLOOP);
    carried(s, &now, RUNS, FLIGHT_WAY, 144);
    plays(s, &now, OFF_THE_EDGE, JUMP, 3, ATTR_PLAY);
    plays(s, &now, WINGS, SPREAD, 3, ATTR_PLAY);
    plays(s, &now, GLIDES, GLIDE, 5, ATTR_PLAYLOOP);
    stage_until(s, &now, IS_GONE);
    WORDS(s, RAZIEL_ASKS(ENDING_LEAVES));
    stage_until(s, &now, BRIDGE_END - 10);
    WORDS(s, GAME, ATTR(ATTR_SCREENWIPE), 10, -10, END);
    stage_until(s, &now, BRIDGE_END);
    WORDS(s, RAZIEL_ASKS(ENDING_TO_LAKE), TIMER(100));
    ACTION_IF(s, IS(ENDING_STATE, 0), HE_IS_HERE);
}

/* the wind stays, and the chord and the rumble come. 1, or 0 */
static int add_sounds_here(Drm *d, Bank *sounds, const Bank *steamSounds, const Bank *rumbleSounds)
{
    static const StageSound rumble[] = { { ENDING_DEEP, DEEP_PITCH, 55 } };
    StageSound chord[ORGAN_PIPES];
    int k;

    for (k = 0; k < ORGAN_PIPES; k++)
    {
        chord[k] = (StageSound){ ENDING_WHISTLE, organ_note[k], 48 };
    }

    stage_sounds(d, CHORD, marker[0].at, chord, ORGAN_PIPES);
    stage_sounds(d, RUMBLE, marker[0].at, rumble, 1);
    ending_cries(d, CRIES, marker[0].at);

    return bank_add(sounds, steamSounds, ENDING_WHISTLE) && bank_add(sounds, rumbleSounds, ENDING_DEEP);
}

int ending_bridge(Drm *d, Bank *sounds, const Bank *steamSounds, const Bank *rumbleSounds)
{
    Stage s;
    int i;

    for (i = 0; i < ENDING_VIEWS; i++)
    {
        char name[16];

        ending_room_name(ENDING_ROOMS + i, name, sizeof(name));
        hide_doorway(d, ENDING_DOORWAY + i, name, 1);
    }

    add_object_name(d, ENDING_CARRIER);
    add_object_name(d, "cronhstr");
    stage_open(&s, d, COUNT(marker) + 1 + 3 + 2 * COUNT(shot), ENDING_BRIDGE_CAMERA, 100);
    s.soft = 1;

    for (i = 0; i < COUNT(marker); i++)
    {
        stage_put(&s, marker[i].id, "marker", 100 + i, marker[i].at, EAST);
    }

    stage_put(&s, HOST, "cronhstr", 1, (const short[3]){ 1900, MIDDLE_Y, 11000 }, 0);
    stage_way(&s, EDGE_WAY, ENDING_CARRIER, 101, edge_way, 0);
    stage_way(&s, LEAP_WAY, ENDING_CARRIER, 102, leap_way, 0);
    stage_way(&s, FLIGHT_WAY, ENDING_CARRIER, 103, flight_way, 0);
    p16(d, intro_of(d, EDGE_WAY) + I_TURN, EAST);
    p16(d, intro_of(d, LEAP_WAY) + I_TURN, EAST);
    p16(d, intro_of(d, FLIGHT_WAY) + I_TURN, SOUTH);
    stage_event(&s, ENDING_EVENT);
    add_story(&s);
    add_sounds_of_the_tower(&s);
    ending_view_actions(&s, CRIES);

    return stage_close(&s) && add_sounds_here(d, sounds, steamSounds, rumbleSounds);
}
