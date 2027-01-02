/*
 * -uncut: the scenes of the Priestess' fight in undrct17, and the cameras of the short ones.
 *
 *  - The talk, one time after her entrance. The retail disc has its four lines (PRIUCT01, RAZUCT01, PRIUCT02,
 *    RAZUCT02), and no scene.
 *  - Her end, at the door of the gallery to which she ran. The two galleries have the same scene. Only the places
 *    turn.
 *  - Her soul gives Raziel Possession. This is Dumah's scene with one soul, from the player's disc
 *    (uncut_dumah_reward.h). The retail disc has the Elder God's line too, and no scene plays it there.
 *
 * EVENT.c runs the scenes. The script of the room calls them (uncut_priestess_scene.c).
 *
 * Called from priestess_fight.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_dumah_reward.h"
#include "uncut_priestess_rooms.h"

/* the rows of her clips */
enum { STANDS, OPENS_ARMS = 2, ENDS_ARMS, RAISES_FIST = 6, AT_DOOR = 11, TURNS, FACES_HIM, HOLDS_HEAD };

#define FALLS           262     /* DESTROY: the death from a hit */
#define POSSESSION      7       /* the bit of ABILITY_POSSESSION */
#define BLOW_CLIP       90      /* Raziel's */

/* a camera and what it looks at */
typedef PathKey Shot[2][4];

static Setup set_up(Stage *s, const Shot shot)
{
    return stage_setup(s, shot[0], shot[1]);
}

static int ticks_of(const Shot shot)
{
    return shot[0][0].frames + shot[0][1].frames + shot[0][2].frames;
}

/* --- the talk --- */

static const short her_spot[3] = { -2917, 3396, 3200 }, her_head[3] = { -2917, 3396, 3700 }, hall[3] = { 482, 3396, 3200 };

enum { UP_TO_HER, SHE, HER_ARMS, DOWN_TO_HIM, HER_FIST, THE_HALL, HIS_ANSWER, SHE_POINTS, TALK_SHOTS };

static const Shot talk_shot[TALK_SHOTS] =
{
    [UP_TO_HER] =
    {
        { { 68, { 1450, 3100, 120 } }, { 0, { 1300, 3130, 135 } } },
        { { 68, { -2900, 3440, 2450 } }, { 0, { -2900, 3440, 2570 } } }
    },
    [SHE] =
    {
        { { 66, { -1950, 2900, 3400 } }, { 0, { -2130, 2990, 3430 } } },
        { { 66, { -2917, 3396, 3560 } }, { 0, { -2917, 3396, 3580 } } }
    },
    [HER_ARMS] =
    {
        { { 106, { -2480, 2660, 3300 } }, { 0, { -2370, 2700, 3400 } } },
        { { 106, { -2917, 3396, 3550 } }, { 0, { -2917, 3396, 3590 } } }
    },
    [DOWN_TO_HIM] =
    {
        { { 128, { -3430, 2980, 4080 } }, { 0, { -3330, 3040, 3960 } } },
        { { 128, { -1000, 3330, 1700 } }, { 0, { -800, 3350, 1500 } } }
    },
    [HER_FIST] =
    {
        { { 113, { -2200, 3130, 3660 } }, { 0, { -2360, 3190, 3650 } } },
        { { 113, { -2917, 3396, 3630 } }, { 0, { -2917, 3396, 3650 } } }
    },
    [THE_HALL] =
    {
        { { 100, { 3450, 2300, 140 } }, { 0, { 3200, 2360, 150 } } },
        { { 100, { -2917, 3420, 2020 } }, { 0, { -2917, 3420, 2100 } } }
    },
    [HIS_ANSWER] =
    {
        { { 158, { -250, 2960, 400 } }, { 0, { -60, 3030, 380 } } },
        { { 158, { 482, 3396, 370 } }, { 0, { 482, 3396, 380 } } }
    },
    [SHE_POINTS] =
    {
        { { 50, { -2050, 2600, 3380 } }, { 0, { -2130, 2680, 3410 } } },
        { { 50, { -2960, 3370, 3560 } }, { 0, { -2960, 3370, 3580 } } }
    }
};

/* The shot of the hall is longer than the room's fog, and the wall behind her would be black. With less than about
 * 2,000 between the two values the game draws no monster (measured). */
#define HALL_FOG        9000, 12200

/* cuts to the shot, and waits `ticks` of it */
static void talk_cut(Stage *s, int shot, int ticks)
{
    stage_cut(s, set_up(s, talk_shot[shot]));
    WORDS(s, TIMER(ticks));
}

/* and the rest of it */
static void talk_rest(Stage *s, int shot, int ticks)
{
    WORDS(s, TIMER(ticks_of(talk_shot[shot]) - ticks));
}

static void add_talk(Stage *s)
{
    stage_put(s, HER_SPOT_ID, "marker", FIRST_NUMBER, her_spot, stage_turn(her_spot, hall));
    stage_put(s, HER_HEAD_ID, "marker", FIRST_NUMBER + 1, her_head, 0);
    stage_event(s, PRIESTESS_TALK_EVENT);

    WORDS(s, STOPS_RAZIEL);
    stage_stand(s, STAGE_RAZIEL, (int)object_id(s->d, "marker", 1));
    WORDS(s, HOLDS(PRIESTESS_ID));
    stage_stand(s, PRIESTESS_ID, HER_SPOT_ID);
    WORDS(s, REPEATS(PRIESTESS_ID, STANDS), LOOKS_AT(HER_HEAD_ID));

    talk_cut(s, UP_TO_HER, 20);
    WORDS(s, VOICE(314));
    talk_rest(s, UP_TO_HER, 20);

    WORDS(s, PLAYS(PRIESTESS_ID, RAISES_FIST));
    talk_cut(s, SHE, ticks_of(talk_shot[SHE]));

    WORDS(s, PLAYS(PRIESTESS_ID, OPENS_ARMS));
    talk_cut(s, HER_ARMS, 26);
    WORDS(s, PLAYS(PRIESTESS_ID, ENDS_ARMS));
    talk_rest(s, HER_ARMS, 26);

    WORDS(s, REPEATS(PRIESTESS_ID, STANDS));
    talk_cut(s, DOWN_TO_HIM, 8);
    WORDS(s, VOICE(227));
    talk_rest(s, DOWN_TO_HIM, 8);

    talk_cut(s, HER_FIST, 8);
    WORDS(s, VOICE(297), TIMER(34), PLAYS(PRIESTESS_ID, RAISES_FIST));
    talk_rest(s, HER_FIST, 42);

    stage_fog(s, HALL_FOG);
    talk_cut(s, THE_HALL, 70);
    WORDS(s, REPEATS(PRIESTESS_ID, STANDS));
    talk_rest(s, THE_HALL, 70);
    stage_fog_back(s);

    talk_cut(s, HIS_ANSWER, 6);
    WORDS(s, VOICE(259));
    talk_rest(s, HIS_ANSWER, 6);

    WORDS(s, FREES(PRIESTESS_ID), ORDER(PRIESTESS_SIGNAL));
    talk_cut(s, SHE_POINTS, ticks_of(talk_shot[SHE_POINTS]));
    /* the scene of the first wave follows */
    WORDS(s, PLAYER, ATTR(ATTR_STOPLOOKAT), END, BECOMES(VARIABLE(FIGHT, 0), PRIESTESS_CALLED));
    ACTION(s);
}

/* --- the cameras of the fight --- */

static const Shot first_gate =
{
    { { 56, { -150, 2150, 330 } }, { 72, { 80, 2330, 400 } }, { 0, { 240, 2520, 440 } } },
    { { 56, { -2002, 924, 420 } }, { 72, { -1500, 1500, 380 } }, { 0, { -1000, 1950, 380 } } }
};
static const Shot gathers =
{
    { { 52, { -2250, 2700, 3380 } }, { 0, { -2380, 2790, 3420 } } },
    { { 52, { -2917, 3396, 3560 } }, { 0, { -2917, 3396, 3590 } } }
};
static const Shot casts =
{
    { { 53, { -3560, 3190, 4530 } }, { 0, { -3480, 3200, 4540 } } },
    { { 53, { -1873, 3130, 2113 } }, { 0, { -1840, 3110, 2060 } } }
};
static const Shot servant =
{
    { { 60, { 150, 2650, 420 } }, { 0, { 10, 2610, 430 } } },
    { { 60, { -625, 2306, 400 } }, { 0, { -625, 2306, 420 } } }
};
static const Shot barrier =
{
    { { 60, { -1900, 3050, 3640 } }, { 0, { -2000, 3080, 3620 } } },
    { { 60, { -2917, 3396, 3470 } }, { 0, { -2917, 3396, 3480 } } }
};
static const Shot balcony_stun = { STILL(-1950, 3150, 3620), STILL(-2917, 3396, 3470) };

/* the gates of the second and the third wave, from the other side of the hall, and her stun: south and north */
static const Shot wide_shot[2][2] =
{
    {
        { { { 124, { 1500, 3400, 700 } }, { 0, { 1380, 3400, 660 } } }, { { 124, { 450, 600, 350 } }, { 0, { 300, 800, 340 } } } },
        { { { 124, { 1500, 3327, 700 } }, { 0, { 1380, 3327, 660 } } }, { { 124, { 450, 6127, 350 } }, { 0, { 300, 5927, 340 } } } }
    },
    {
        { { { 124, { 500, 6350, 1000 } }, { 0, { 500, 5900, 900 } } }, { { 124, { 498, 900, 450 } }, { 0, { 498, 900, 350 } } } },
        { { { 124, { 500, 377, 1000 } }, { 0, { 500, 827, 900 } } }, { { 124, { 498, 5827, 450 } }, { 0, { 498, 5827, 350 } } } }
    }
};
static const Shot gallery_stun[2] =
{
    { STILL(1250, 1000, 3620), STILL(850, 0, 3470) }, { STILL(1250, 5800, 3620), STILL(850, 6800, 3470) }
};

static void add_fight_shots(Stage *s, PriestessShots *shots)
{
    int side;

    shots->gate = set_up(s, first_gate);
    shots->gathers = set_up(s, gathers);
    shots->casts = set_up(s, casts);
    shots->servant = set_up(s, servant);
    shots->barrier = set_up(s, barrier);
    shots->balconyStun = set_up(s, balcony_stun);

    for (side = 0; side < 2; side++)
    {
        shots->wide[0][side] = set_up(s, wide_shot[0][side]);
        shots->wide[1][side] = set_up(s, wide_shot[1][side]);
        shots->stun[side] = set_up(s, gallery_stun[side]);
    }
}

/* --- her end --- */

/* The places are from her: the first number away from the door, the second one to the side. The outer side of the
 * gallery is under 0. The cameras are there, as the hall's side has columns. */
enum { KNOCKS, FEET, PLEADS, THE_DOOR, OVER_SHOULDER, HER_FACE, BOTH, HE_LISTENS, HER_ANSWER, HIS_FACE, ONE_BLOW, END_SHOTS };

static const Shot end_shot[END_SHOTS] =
{
    [KNOCKS] =
    {
        { { 100, { 760, -1150, 480 } }, { 0, { 480, -820, 420 } } },
        { { 100, { 50, 0, 300 } }, { 0, { 30, 0, 310 } } }
    },
    /* On his left, or the Reaver covers his feet: add_end turns it. Lower than 85 the game drops pieces of the floor. */
    [FEET] =
    {
        { { 60, { 2730, 330, 85 } }, { 0, { 1960, 330, 85 } } },
        { { 60, { 2210, 30, 85 } }, { 0, { 1425, 58, 85 } } }
    },
    [PLEADS] =
    {
        { { 85, { -70, -680, 340 } }, { 0, { -80, -570, 345 } } },
        { { 85, { 0, 0, 345 } }, { 0, { 0, 0, 355 } } }
    },
    [THE_DOOR] =
    {
        { { 85, { 1330, -980, 480 } }, { 0, { 1260, -950, 470 } } },
        { { 85, { 470, 0, 300 } }, { 0, { 430, 0, 300 } } }
    },
    [OVER_SHOULDER] =
    {
        { { 165, { 1420, -400, 520 } }, { 0, { 1160, -330, 480 } } },
        { { 165, { 0, 0, 310 } }, { 0, { 0, 0, 330 } } }
    },
    [HER_FACE] =
    {
        { { 86, { 400, -520, 390 } }, { 0, { 330, -430, 390 } } },
        { { 86, { 0, 0, 375 } }, { 0, { 0, 0, 385 } } }
    },
    [BOTH] =
    {
        { { 108, { 340, -1230, 430 } }, { 0, { 340, -1090, 420 } } },
        { { 108, { 340, 0, 290 } }, { 0, { 340, 0, 300 } } }
    },
    [HE_LISTENS] =
    {
        { { 64, { 80, -330, 190 } }, { 0, { 140, -320, 200 } } },
        { { 64, { 590, 0, 390 } }, { 0, { 590, 0, 395 } } }
    },
    [HER_ANSWER] =
    {
        { { 82, { 330, -560, 460 } }, { 0, { 280, -470, 440 } } },
        { { 82, { 0, 0, 365 } }, { 0, { 0, 0, 375 } } }
    },
    [HIS_FACE] =
    {
        { { 92, { 60, -230, 400 } }, { 0, { 170, -200, 395 } } },
        { { 92, { 590, 0, 390 } }, { 0, { 590, 0, 395 } } }
    },
    /* it follows her soul into the hall. The last place is each gallery's own (soulGoes) */
    [ONE_BLOW] =
    {
        { { 72, { 850, -1200, 640 } }, { 48, { 820, -1160, 620 } }, { 45, { 700, -1100, 600 } }, { 0, { 560, -940, 640 } } },
        { { 72, { 260, 0, 270 } }, { 48, { 270, 0, 260 } }, { 45, { 420, 300, 620 } }, { 0, { 0, 0, 0 } } }
    }
};

typedef struct
{
    int event;
    short her[3], edge[3];      /* where she dies, and where Raziel gets her soul */
    short intoHall;             /* from the edge */
    short soulGoes[3], out[3];  /* the last look of ONE_BLOW, and a place on the soul's way into the hall */
    int hallTurn, circleTurn;   /* quarters, from the tables of the reward */
} Gallery;

static const Gallery gallery[] =
{
    { PRIESTESS_SOUTH_EVENT, { 1600, -940, 3200 }, { 850, 60, 3200 }, 1000, { 700, 900, 980 }, { 1200, -600, 3850 }, 1, 1 },
    { PRIESTESS_NORTH_EVENT, { 4850, 2330, 3200 }, { 850, 6740, 3200 }, -1000, { 430, 900, 980 }, { 4600, 2700, 3850 }, 3, 2 }
};

/* How far Raziel is from her at each of them. At BLOW_PLACE his hands reach her chest. */
static const short distance[] = { [FAR_PLACE] = 2540, [FEET_PLACE] = 1500, [CLOSE_PLACE] = 560, [BLOW_PLACE] = 400 };

/* a place from her. One gallery is the mirror of the other. */
static void from_her(const Gallery *g, short to[3], const short at[3])
{
    const int north = g->event == PRIESTESS_NORTH_EVENT;

    to[0] = (short)(g->her[0] - (north ? at[1] : at[0]));
    to[1] = (short)(g->her[1] + (north ? at[0] : at[1]));
    to[2] = (short)(g->her[2] + at[2]);
}

static void end_cut(Stage *s, const Gallery *g, int shot)
{
    Shot turned = { { { 0 } } };
    int k, i;

    for (k = 0; k < 2; k++)
    {
        for (i = 0; (i == 0) || (end_shot[shot][k][i - 1].frames != 0); i++)
        {
            const PathKey *key = &end_shot[shot][k][i];
            const int mirror = (shot == FEET) && (g->event == PRIESTESS_NORTH_EVENT);
            const short at[3] = { key->at[0], (short)(mirror ? -key->at[1] : key->at[1]), key->at[2] };

            turned[k][i].frames = key->frames;
            from_her(g, turned[k][i].at, ((shot == ONE_BLOW) && (k == 1) && (key->frames == 0)) ? g->soulGoes : at);
        }
    }

    stage_cut(s, set_up(s, turned));
}

/* --- the reward --- */

/* Its cameras are from Raziel at the edge, and the orbit's from the middle of the hall. Each table is for a gallery
 * west of the hall, and the places turn from there. */
static const PathKey orbit_camera[] = STILL(2600, 804, 500);
static const PathKey dash_camera[] = { { 150, { 2550, -300, 700 } }, { 0, { 1200, -150, 360 } } };
static const PathKey pan_camera[] = { { 200, { 1000, 1000, 360 } }, { 200, { 1300, 0, 360 } }, { 0, { 1000, -1000, 360 } } };
/* They look lower than the game's own focus, because he kneels for most of the time */
static const PathKey edge_target[] = STILL(0, 0, 280);
static const PathKey front_camera[] = { { 120, { 1200, 160, 550 } }, { 0, { 1000, 80, 480 } } };

#define OVER_BODY       150
#define SOUL_WAITS      20      /* it circles, and Raziel starts to walk */
#define TO_EDGE         68      /* of his walk. Then he is put there */

/* a place of a table: `from` it, turned by quarters */
static void turn(short to[3], const short from[3], const short at[3], int quarters)
{
    int x = at[0], y = at[1], i, old;

    for (i = 0; i < quarters; i++)
    {
        old = x;
        x = -y;
        y = old;
    }

    to[0] = (short)(from[0] + x);
    to[1] = (short)(from[1] + y);
    to[2] = (short)(from[2] + at[2]);
}

/* a path of a table, turned */
static int turned_path(Stage *s, const short from[3], const PathKey *key, int quarters)
{
    PathKey turned[4];
    int i;

    for (i = 0; (i == 0) || (key[i - 1].frames != 0); i++)
    {
        turned[i].frames = key[i].frames;
        turn(turned[i].at, from, key[i].at, quarters);
    }

    return stage_path(s, turned);
}

/* The shape of nighta4's walsoul#1: out of the body, two circles over the hall, then 50 frames to Raziel. The circles
 * start where the soul comes into the hall. */
static void add_soul(Stage *s, int id, int num, const Gallery *g)
{
    enum { HIDDEN = 0x80 };         /* Intro.flags, as each walsoul of the disc */
    static const short circle[6][2] = { { -1400, 0 }, { -700, 1212 }, { 700, 1212 }, { 1400, 0 }, { 700, -1212 }, { -700, -1212 } };
    PathKey key[DUMAH_SOUL_KEYS];
    int i;

    for (i = 0; i < DUMAH_SOUL_KEYS; i++)
    {
        const short over[3] = { circle[(i + 4) % 6][0], circle[(i + 4) % 6][1], (short)(900 + 45 * (i - 2)) };

        key[i].frames = (i < 2) ? 25 : (i == DUMAH_SOUL_KEYS - 1) ? 0 : (i == DUMAH_SOUL_KEYS - 2) ? 50 : 14;
        turn(key[i].at, hall, over, g->circleTurn);
    }

    memcpy(key[0].at, g->her, sizeof(g->her));
    key[0].at[2] += OVER_BODY;
    memcpy(key[1].at, g->out, sizeof(g->out));
    memcpy(key[DUMAH_SOUL_KEYS - 1].at, g->edge, sizeof(g->edge));
    key[DUMAH_SOUL_KEYS - 1].at[2] += DUMAH_SOUL_HEIGHT;
    stage_way(s, id, "walsoul", num, key, HIDDEN);
}

/* the objects of the reward that each gallery has for itself */
typedef struct { int soul, flash, orbit, dash; } RewardObjects;

/* a block of Dumah's scene (uncut_dumah_reward.h) */
static void dumah_block(Stage *s, Drm *dumah, const RewardObjects *o, int first, int firstAttr, int last, int lastAttr)
{
    const Part part[] = { DUMAH_PARTS(o->soul, BLAST_ID, o->flash, HOST_ID, o->orbit, o->dash, REWARD_SOUND_ID) };
    const Piece block = { NO_OWN, (short)first, (short)firstAttr, (short)last, (short)lastAttr };

    stage_pieces(s, dumah, -1, 0, part, COUNT(part), &block, 1);
}

static void add_reward(Stage *s, Drm *dumah, const Gallery *g, int id)
{
    const RewardObjects o =
    {
        id + SOUL, id + FLASH, turned_path(s, hall, orbit_camera, g->hallTurn), turned_path(s, g->edge, dash_camera, g->hallTurn)
    };
    const int pan = turned_path(s, g->edge, pan_camera, g->hallTurn), front = turned_path(s, g->edge, front_camera, g->hallTurn);
    const int target = turned_path(s, g->edge, edge_target, 0);

    dumah_block(s, dumah, &o, DUMAH_SOUL_LEAVES);
    WORDS(s, ON_PATH(o.soul, ATTR_FRAME, 0), ON_PATH(o.soul, ATTR_PLAYTO, SOUL_CIRCLES_FRAME));
    dumah_block(s, dumah, &o, DUMAH_SOUL_SOUNDS);
    /* his walk ends with the place, or it would turn him again */
    WORDS(s, TIMER(SOUL_WAITS), WALKS_TO(id + EDGE), TIMER(TO_EDGE - 2), STOPS_RAZIEL);
    stage_stand(s, STAGE_RAZIEL, id + EDGE);
    dumah_block(s, dumah, &o, DUMAH_WIDE_SHOT);
    WORDS(s, CAMERA(ATTR_SETFOCUS), OBJ(o.soul), SET);
    dumah_block(s, dumah, &o, DUMAH_CIRCLES);
    WORDS(s, TIMER(SOUL_CIRCLES_FRAME - 40 - SOUL_WAITS - TO_EDGE));     /* 40 are in the blocks around it */
    dumah_block(s, dumah, &o, DUMAH_CIRCLES_END);
    WORDS(s, ON_PATH(o.soul, ATTR_PLAYTO, SOUL_WAY_FRAMES));
    dumah_block(s, dumah, &o, DUMAH_OPENS_ARMS);
    WORDS(s, CAMERA(ATTR_SETFOCUS), PLAYER, SET, CAMERA_TARGET(target));        /* the focus goes back to him for the end of the scene */
    dumah_block(s, dumah, &o, DUMAH_DASH);
    dumah_block(s, dumah, &o, DUMAH_TAKES_POWER);
    WORDS(s, VOICE(434), TIMER(100), CAMERA_PATH(pan), CAMERA_TARGET(target), CAMERA_START, GAME, ATTR(ATTR_WAITFORVOICEDONE), END,
        CAMERA_PATH(front), CAMERA_TARGET(target), CAMERA_START);
    dumah_block(s, dumah, &o, DUMAH_STANDS);
}

static void add_end(Stage *s, Drm *dumah, const Gallery *g, int id)
{
    s->soft = 1;
    stage_event(s, g->event);
    WORDS(s, STOPS_RAZIEL);
    stage_stand(s, STAGE_RAZIEL, id + FAR_PLACE);
    WORDS(s, HOLDS(PRIESTESS_ID));
    stage_stand(s, PRIESTESS_ID, id + HER_PLACE);
    WORDS(s, GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END);

    /* she beats on the door by herself, with her cries (uncut_priestess.c), and he comes */
    end_cut(s, g, KNOCKS);
    WORDS(s, TIMER(94), WALKS_TO(id + FEET_PLACE), TIMER(6));
    end_cut(s, g, FEET);
    WORDS(s, TIMER(60), ORDER(PRIESTESS_PLEAD));
    end_cut(s, g, PLEADS);
    WORDS(s, TIMER(85), REPEATS(PRIESTESS_ID, AT_DOOR));

    end_cut(s, g, THE_DOOR);
    WORDS(s, TIMER(8), WALKS_TO(id + CLOSE_PLACE), TIMER(77));
    end_cut(s, g, OVER_SHOULDER);
    WORDS(s, TIMER(8), VOICE(331), TIMER(54), PLAYS(PRIESTESS_ID, TURNS), TIMER(50), REPEATS(PRIESTESS_ID, FACES_HIM), TIMER(53));
    end_cut(s, g, HER_FACE);
    WORDS(s, TIMER(86));
    end_cut(s, g, BOTH);
    WORDS(s, TIMER(8), VOICE(335), TIMER(100));
    end_cut(s, g, HE_LISTENS);
    WORDS(s, TIMER(64), REPEATS(PRIESTESS_ID, HOLDS_HEAD));
    end_cut(s, g, HER_ANSWER);
    WORDS(s, TIMER(82));
    end_cut(s, g, HIS_FACE);
    WORDS(s, TIMER(4), VOICE(176), TIMER(88));

    stage_stand(s, STAGE_RAZIEL, id + BLOW_PLACE);
    WORDS(s, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(BLOW_CLIP), SET, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END);
    end_cut(s, g, ONE_BLOW);
    /* she falls as his hands are farthest forward */
    WORDS(s, TIMER(6), DESTROYS(PRIESTESS_ID, FALLS), BECOMES(VARIABLE(FIGHT, 0), PRIESTESS_DIES), TIMER(19));
    stage_clip(s, STAGE_RAZIEL, 0, 0, 10, ATTR_PLAYLOOP);
    WORDS(s, TIMER(52));

    s->soft = 0;        /* the cameras of the reward start at once */
    add_reward(s, dumah, g, id);
    WORDS(s, TIMER(110), PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(POSSESSION), SET, BECOMES(VARIABLE(FIGHT, 0), PRIESTESS_DEFEATED),
        BECOMES(VARIABLE(GATE, 0), 1), BECOMES(VARIABLE(GATE, PRIESTESS_DOOR_EXISTS), 1), WORSHIPPERS_COME);
    WORDS(s, CAMERA(ATTR_SMOOTH), NUM(0), SET, CAMERA(ATTR_RESTOREMODE), END, GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END,
        PLAYER, ATTR(ATTR_STARTCONTROL), END);
    ACTION(s);
}

int priestess_story(Stage *s, PriestessShots *shots, Drm *dumah, Bank *bank, const Bank *dumahBank)
{
    static const short middle[3] = { 482, 3396, 4600 }, door[3] = { -1000, 0, 0 };
    int i, k;

    if (!add_sounds(s->d, REWARD_SOUND_ID, middle, dumah, reward_marker(dumah), bank, dumahBank))
    {
        return 0;
    }

    add_object_name(s->d, "walsoul");
    add_object_name(s->d, "comblst");
    add_object_name(s->d, "boshost");
    stage_put(s, HOST_ID, "boshost", FIRST_NUMBER, middle, 0);
    stage_put(s, BLAST_ID, "comblst", FIRST_NUMBER, middle, 0);         /* the ring goes out from the circles' middle, as in nighta4 */

    s->soft = 1;
    add_fight_shots(s, shots);
    add_talk(s);

    for (i = 0; i < COUNT(gallery); i++)
    {
        const Gallery *g = &gallery[i];
        const int id = GALLERY_ID + i * GALLERY_OBJECTS;
        const short flash[3] = { g->edge[0], g->edge[1], (short)(g->edge[2] + DUMAH_FLASH_HEIGHT) };
        const short out[3] = { g->edge[0], (short)(g->edge[1] + g->intoHall), g->edge[2] };
        short at[3];

        from_her(g, at, door);
        stage_put(s, id + HER_PLACE, "marker", FIRST_NUMBER + 2 + i * GALLERY_OBJECTS, g->her, stage_turn(g->her, at));

        for (k = FAR_PLACE; k <= BLOW_PLACE; k++)
        {
            const short away[3] = { distance[k], 0, 0 };

            from_her(g, at, away);
            stage_put(s, id + k, "marker", FIRST_NUMBER + 2 + i * GALLERY_OBJECTS + k, at, stage_turn(at, g->her));
        }

        stage_put(s, id + EDGE, "marker", FIRST_NUMBER + 2 + i * GALLERY_OBJECTS + EDGE, g->edge, stage_turn(g->edge, out));
        add_soul(s, id + SOUL, FIRST_NUMBER + i, g);
        stage_put(s, id + FLASH, "comblst", FIRST_NUMBER + 1 + i, flash, 0);
        add_end(s, dumah, g, id);
    }

    return !s->d->bad;
}
