/*
 * -uncut: the three scenes of the Priestess' fight in undrct17, and the cameras of the short
 * ones. The room's script calls them (uncut_priestess_scene.c), and the game's script code
 * runs them (EVENT.c).
 *
 *  - The talk, one time after her entrance. The retail disc has the four lines (PRIUCT01,
 *    RAZUCT01, PRIUCT02, RAZUCT02), and no scene. At its end she signals.
 *  - Her end, at the door of the gallery where Raziel caught her: the last three lines and
 *    his blow. The two galleries have the same scene. Only the places turn.
 *  - Her soul gives him Possession. This is Dumah's scene (nighta4 event -1) with one
 *    soul. The scene and its sounds come from the player's disc. The Elder God's line
 *    is the retail disc's, and no scene plays it there.
 *
 * Called from priestess_fight.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_priestess.h"
#include "uncut_routes.h"
#include "uncut_script.h"

/* The room's new intros in their order, with one UniqueID each. The first ID is behind
 * that of the doors' sound marker. */
#define FIRST_ID        (PRIESTESS_GUARD + 2)
#define TALK_SHOTS      8
#define END_SHOTS       8
#define WIDE_SHOTS      5       /* the first shot that shows both, from their side */
#define SIDES           2

/* of one gallery */
enum
{
    HER_PLACE, RAZIEL_PLACE, BLOW_PLACE, EDGE, SOUL, FLASH, END_CAMERA, ORBIT_CAMERA = END_CAMERA + 2 * END_SHOTS, DASH_CAMERA, PAN_CAMERA, FRONT_CAMERA,
    EDGE_TARGET, SIDE_INTROS
};

enum { HOST_ID = FIRST_ID, BLAST_ID, SOUND_ID, HER_SPOT_ID, HER_HEAD_ID, TALK_ID, SIDE_ID = TALK_ID + 2 * TALK_SHOTS, ALL_IDS = SIDE_ID + SIDES * SIDE_INTROS };

/* the numbers of the new intros of one name. The room has marker#1 to 7 and campath#1 to 5. */
#define FIRST_NUMBER    20

#define FALLS           262     /* DESTROY: the death from a hit */
#define POSSESSION      7       /* the bit of ABILITY_POSSESSION */

typedef struct
{
    short camera[3], target[3];
} Shot;

#define SHOT(first, count, n)   CAMERA_PATH((first) + (n)), CAMERA_TARGET((first) + (count) + (n)), CAMERA_START
#define PLAYS(o, n)             OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(n), SET, OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END
#define REPEATS(o, n)           OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(n), SET, OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAYLOOP), END
#define PUT(p, m)               p, ATTR(ATTR_SETPOSITION), OBJ(m), ATTR(ATTR_POSITION), SET, p, ATTR(ATTR_SETROTATION), OBJ(m), ATTR(ATTR_ROTATION), SET
/* the retail form: without it, his run carries him off the place */
#define STOPS                   PLAYER, ATTR(ATTR_STOPCONTROL), END, PLAYER, ATTR(ATTR_SETACTION), NUM(3), SET, TIMER(1)

/* --- the talk --- */

static const short her_spot[3] = { -2917, 3396, 3200 }, her_head[3] = { -2917, 3396, 3700 };

static const Shot talk_shot[TALK_SHOTS] =
{
    { { 1000, 3640, 120 }, { -2900, 3330, 3000 } },     /* over his shoulder, up to her */
    { { -2150, 3000, 3420 }, { -2917, 3396, 3560 } },
    { { -2150, 3780, 3330 }, { -2917, 3396, 3600 } },
    { { -3450, 3000, 4050 }, { -1000, 3330, 1700 } },   /* over hers, down to him */
    { { -2350, 3700, 3650 }, { -2917, 3396, 3640 } },
    { { 3500, 4200, 150 }, { -2917, 3500, 1944 } },     /* the hall */
    { { -120, 3100, 420 }, { 482, 3396, 400 } },
    { { -2050, 3900, 3500 }, { -2917, 3396, 3650 } }    /* she points */
};

enum { TALK_HER, TALK_SPOT, TALK_HEAD, TALK_RAZIEL, TALK_FIGHT, TALK_CAMERA, TALK_OBJECTS = TALK_CAMERA + 2 * TALK_SHOTS };
#define TALK(n)         SHOT(TALK_CAMERA, TALK_SHOTS, n)

static const short talk[] =
{
    DO,
    STOPS,
    PUT(PLAYER, TALK_RAZIEL),
    OBJ(TALK_HER), ATTR(ATTR_STOPCONTROL), END,
    PUT(OBJ(TALK_HER), TALK_SPOT),
    PLAYER, ATTR(ATTR_LOOKAT), OBJ(TALK_HEAD), ATTR(ATTR_POSITION), SET,
    TALK(0), TIMER(20), VOICE(314), TIMER(45),
    TALK(1), PLAYS(TALK_HER, 6), TIMER(64),
    TALK(2), PLAYS(TALK_HER, 2), TIMER(26), PLAYS(TALK_HER, 3), TIMER(80),
    TALK(3), REPEATS(TALK_HER, 0), TIMER(8), VOICE(227), TIMER(118),
    TALK(4), TIMER(6), VOICE(297), TIMER(36), PLAYS(TALK_HER, 6), TIMER(56),
    TALK(5), TIMER(100),
    TALK(6), TIMER(6), VOICE(259), TIMER(150),
    TALK(7), OBJ(TALK_HER), ATTR(ATTR_STARTCONTROL), END, OBJ(TALK_HER), ATTR(ATTR_SETPIECE), NUM(PRIESTESS_SIGNAL), SET, TIMER(38),
    PLAYER, ATTR(ATTR_STOPLOOKAT), END,
    VARIABLE(TALK_FIGHT, 0), NUM(PRIESTESS_CALLED), SET,        /* the scene of the first cell follows, with no control between */
    DONE
};

/* --- the cameras of the fight (PRIESTESS_SHOTS) --- */

/* Each cell from in front, and not far: the game draws a door that is up over the wall otherwise */
static const Shot fight_shot[PRIESTESS_SHOTS] =
{
    { { 1300, 3000, 650 }, { 498, -300, 420 } },
    { { 0, 3900, 560 }, { 3385, 544, 420 } },
    { { 0, 2900, 560 }, { 3410, 6281, 420 } },
    { { 1300, 3800, 650 }, { 498, 7100, 420 } },
    { { 1050, 2900, 560 }, { -2342, 6236, 420 } },
    { { 1050, 3900, 560 }, { -2342, 589, 420 } },
    { { -1950, 3150, 3620 }, { -2917, 3396, 3470 } },   /* her: on her balcony, in the south and in the north */
    { { 1250, 1000, 3620 }, { 850, 0, 3470 } },
    { { 1250, 5800, 3620 }, { 850, 6800, 3470 } },
    { { -2150, 3000, 3420 }, { -2917, 3396, 3560 } },   /* her first spell: she gathers, and casts */
    { { -2200, 2900, 3750 }, { -2900, 3380, 3560 } },
    { { -1350, 1650, 520 }, { -2342, 589, 420 } },      /* the bolt flies into the cell, and her servant shows red dots */
    { { -1800, 1150, 560 }, { -2342, 589, 300 } }
};

/* --- her end, and the reward --- */

/* Each table is for a gallery west of the hall, and the places turn from there. Those of
 * the end are from her. She looks at the door, to the west, and Raziel is behind her. */
static const short raziel_place[3] = { 710, 0, 0 }, blow_place[3] = { 570, 0, 0 };
#define LOOKS_WEST      3072
#define LOOKS_EAST      1024

static const Shot end_shot[END_SHOTS] =
{
    { { 1370, 413, 450 }, { 0, 3, 280 } },
    { { 470, -437, 440 }, { 0, 3, 360 } },
    { { 220, -287, 360 }, { 710, 3, 360 } },            /* Raziel */
    { { 560, -260, 400 }, { 0, 3, 400 } },              /* on his left: the Reaver is in his right hand */
    { { 170, -137, 400 }, { 710, 3, 390 } },            /* Raziel, nearer */
    { { 370, -1087, 520 }, { 350, 3, 280 } },           /* both: the blow */
    { { 920, -1287, 650 }, { 320, 3, 250 } },
    { { 1170, -1137, 550 }, { 270, 0, 360 } }           /* her soul leaves */
};

/* The other cameras of the reward are from Raziel at the edge, and the orbit's from the middle of the hall */
static const PathKey orbit_camera[] = STILL(2600, 804, 500);
static const PathKey dash_camera[] = { { 150, { 2550, -300, 700 } }, { 0, { 1200, -150, 360 } } };
static const PathKey pan_camera[] = { { 200, { 1000, 1000, 360 } }, { 200, { 1300, 0, 360 } }, { 0, { 1000, -1000, 360 } } };
/* They look lower than the game's own focus, because he kneels for most of the time */
static const PathKey edge_target[] = STILL(0, 0, 280);
static const PathKey front_camera[] = { { 120, { 1200, 160, 550 } }, { 0, { 1000, 80, 480 } } };

#define SOUL_KEYS       15
#define ORBIT_END       204     /* the frame of the last circle key */
#define DASH_END        254
#define SOUL_HEIGHT     339     /* over Raziel, as in nighta4 */
#define FLASH_HEIGHT    54
#define OVER_BODY       150

static const short hall[3] = { 482, 3396, 3200 };

typedef struct
{
    int event;
    short her[3], edge[3];      /* where she dies, and where Raziel gets her soul */
    int doorTurn, hallTurn, circleTurn;     /* quarters, from the tables */
    int wideSide;               /* -1: a wall is there, and the wide shots are from the other side */
    short out[3];               /* on the soul's way into the hall */
} Side;

static const Side side[SIDES] =
{
    { PRIESTESS_SOUTH_EVENT, { 1600, -940, 3200 }, { 850, 60, 3200 }, 2, 1, 1, -1, { 1200, -600, 3850 } },
    { PRIESTESS_NORTH_EVENT, { 4850, 2330, 3200 }, { 850, 6740, 3200 }, 1, 3, 2, 1, { 4600, 2700, 3850 } }
};

/* the objects of a gallery's event: its intros, in the order of the enum above, and then these */
enum { HER = SIDE_INTROS, HOST, BLAST, SOUNDS, FIGHT, GATE, GUARD, SIDE_OBJECTS };
#define END_SHOT(n)     SHOT(END_CAMERA, END_SHOTS, n)

static const short her_end[] =
{
    DO,
    STOPS,
    PUT(PLAYER, RAZIEL_PLACE),
    OBJ(HER), ATTR(ATTR_STOPCONTROL), END,
    PUT(OBJ(HER), HER_PLACE),
    GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END,
    REPEATS(HER, 11), END_SHOT(0), TIMER(15), VOICE(331), TIMER(66),
    END_SHOT(1), PLAYS(HER, 12), TIMER(96),
    END_SHOT(2), REPEATS(HER, 13), TIMER(82),
    END_SHOT(3), TIMER(8), VOICE(335), TIMER(100),
    END_SHOT(2), TIMER(68),
    END_SHOT(3), PLAYS(HER, 14), TIMER(86),
    END_SHOT(4), REPEATS(HER, 13), TIMER(4), VOICE(176), TIMER(84),
    END_SHOT(5), PUT(PLAYER, BLOW_PLACE), PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(90), SET, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END,
    TIMER(1), OBJ(HER), ATTR(ATTR_DESTROY), NUM(FALLS), SET, TIMER(24),
    PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(0), SET, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_INTERPFRAMES), NUM(10), SET,
    PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAYLOOP), END, TIMER(3),
    END_SHOT(6), TIMER(50),
    END_SHOT(7)
};

/* the objects of nighta4's scene. It has four souls, and the last one's part is the soul here. */
static const Part dumah_parts[] =
{
    { EVENT_ID_INSTANCE, "walsoul", 4, SOUL, 0 }, { EVENT_ID_INSTANCE, "comblst", 1, BLAST, 0 },
    { EVENT_ID_INSTANCE, "comblst", 2, FLASH, 0 }, { EVENT_ID_INSTANCE, "boshost", 0, HOST, 0 },
    { EVENT_ID_INSTANCE, "campath", 36, ORBIT_CAMERA, 0 }, { EVENT_ID_INSTANCE, "campath", 38, DASH_CAMERA, 0 },
    { EVENT_ID_INSTANCE, NULL, 0, SOUNDS, 0 }
};

static const short soul_circles[] =
{
    OBJ(SOUL), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(0), SET,
    OBJ(SOUL), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(ORBIT_END), SET
};
static const short to_edge[] = { TIMER(60), PUT(PLAYER, EDGE) };
static const short watch_soul[] = { CAMERA(ATTR_SETFOCUS), OBJ(SOUL), SET };
static const short wait_circles[] = { TIMER(ORBIT_END - 100) };
static const short soul_dashes[] = { OBJ(SOUL), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(DASH_END), SET };
/* The focus goes back to him for the end of the scene */
static const short watch_raziel[] = { CAMERA(ATTR_SETFOCUS), PLAYER, SET, CAMERA_TARGET(EDGE_TARGET) };
static const short elder_voice[] =
{
    VOICE(434),
    TIMER(100),
    CAMERA_PATH(PAN_CAMERA), CAMERA_TARGET(EDGE_TARGET), CAMERA_START,
    GAME, ATTR(ATTR_WAITFORVOICEDONE), END,
    CAMERA_PATH(FRONT_CAMERA), CAMERA_TARGET(EDGE_TARGET), CAMERA_START
};
static const short gift[] =
{
    TIMER(110),
    PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(POSSESSION), SET,
    VARIABLE(FIGHT, 0), NUM(PRIESTESS_DEFEATED), SET,
    VARIABLE(GATE, 0), NUM(1), SET,
    OBJ(GUARD), ATTR(ATTR_INTRO), NUM(1), SET,
    CAMERA(ATTR_SMOOTH), NUM(0), SET,
    CAMERA(ATTR_RESTOREMODE), END,
    GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END,
    PLAYER, ATTR(ATTR_STARTCONTROL), END,
    DONE
};

/* The statements of nighta4's event -1 are as in the scene after the second Kain fight (uncut_kain2.c) */
static const Piece end_scene[] =
{
    { OWN(her_end), 145, ATTR_PAD_SHOCK, 149, ATTR_STARTEFFECT },
    { OWN(soul_circles), 151, ATTR_SOUND, 152, ATTR_SOUND },
    { OWN(to_edge), 182, ATTR_SMOOTH, 183, ATTR_SPLINE0 },
    { OWN(watch_soul), 185, ATTR_MODE, 188, ATTR_SOUND },
    { OWN(wait_circles), 190, ATTR_STARTEFFECT, 195, ATTR_STARTEFFECT },
    { OWN(soul_dashes), 200, ATTR_HOSTINSTANCE, 206, ATTR_SPLINE0 },
    { OWN(watch_raziel), 208, ATTR_MODE, 214, ATTR_TIMER },
    { NO_OWN, 218, ATTR_HIDE, 239, ATTR_TIMER },
    { OWN(elder_voice), 243, ATTR_ANIMATION, 252, ATTR_PLAYLOOP },
    { OWN(gift), 0, 0, 0, 0 }
};

/* --- the builder --- */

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

/* the next free intro */
typedef struct
{
    Drm *d;
    long it;
} Intros;

static void add_place(Intros *to, const char *name, long id, const short at[3], int rotation)
{
    put_intro(to->d, to->it, name, FIRST_NUMBER + (int)(id - FIRST_ID), id, at);
    p16(to->d, to->it + 0x1C, rotation);
    to->it += INTRO_SIZE;
}

/* a path of a table, turned */
static void add_path(Intros *to, const char *name, long id, long flags, const short from[3], const PathKey *key, int count, int quarters)
{
    static const short zero[3] = { 0, 0, 0 };
    PathKey turned[SOUL_KEYS];
    int i;

    for (i = 0; i < count; i++)
    {
        turned[i].frames = key[i].frames;
        turn(turned[i].at, from, key[i].at, quarters);
    }

    put_path(to->d, to->it, name, FIRST_NUMBER + (int)(id - FIRST_ID), id, zero, turned, count);
    p32(to->d, to->it + 0x2C, flags);
    to->it += INTRO_SIZE;
}

#define PATH_FLAG       0x10000     /* each campath of the disc has it */
#define HIDDEN          0x80        /* and each walsoul this one */

static void add_shots(Intros *to, long id, const short from[3], const Shot *shot, int shots, int quarters, int wideSide)
{
    int i;

    for (i = 0; i < 2 * shots; i++)
    {
        const short *at = (i < shots) ? shot[i].camera : shot[i - shots].target;
        const short y = (short)((i % shots < WIDE_SHOTS) ? at[1] : at[1] * wideSide);
        const PathKey still[] = STILL(at[0], y, at[2]);

        add_path(to, "campath", id + i, PATH_FLAG, from, still, COUNT(still), quarters);
    }
}

/* The shape of nighta4's walsoul#1: out of the body, two circles over the hall, then 50
 * frames to Raziel. The circles start where the soul comes into the hall. */
static void add_soul(Intros *to, long id, const Side *s)
{
    static const short zero[3] = { 0, 0, 0 };
    static const short circle[6][2] = { { -1400, 0 }, { -700, 1212 }, { 700, 1212 }, { 1400, 0 }, { 700, -1212 }, { -700, -1212 } };
    PathKey key[SOUL_KEYS];
    int i;

    for (i = 0; i < SOUL_KEYS; i++)
    {
        const short over[3] = { circle[(i + 4) % 6][0], circle[(i + 4) % 6][1], (short)(900 + 45 * (i - 2)) };

        key[i].frames = (i < 2) ? 25 : (i == SOUL_KEYS - 1) ? 0 : (i == SOUL_KEYS - 2) ? 50 : 14;
        turn(key[i].at, hall, over, s->circleTurn);
    }

    memcpy(key[0].at, s->her, sizeof(s->her));
    key[0].at[2] += OVER_BODY;
    memcpy(key[1].at, s->out, sizeof(s->out));
    memcpy(key[SOUL_KEYS - 1].at, s->edge, sizeof(s->edge));
    key[SOUL_KEYS - 1].at[2] += SOUL_HEIGHT;
    add_path(to, "walsoul", id, HIDDEN, zero, key, SOUL_KEYS, 0);
}

static int add_talk(Drm *d)
{
    long unit = g32(d, L_UNIT_ID), ev = add_event(d, PRIESTESS_TALK_EVENT), raziel = find_intro(d, "marker", 1);
    int index[TALK_OBJECTS], i;

    if (raziel == 0)
    {
        return 0;
    }

    index[TALK_HER] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, PRIESTESS_ID);
    index[TALK_SPOT] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, HER_SPOT_ID);
    index[TALK_HEAD] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, HER_HEAD_ID);
    index[TALK_RAZIEL] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, g32(d, raziel + 0x14));
    index[TALK_FIGHT] = event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_FIGHT_EVENT, unit, 0);

    for (i = 0; i < 2 * TALK_SHOTS; i++)
    {
        index[TALK_CAMERA + i] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, TALK_ID + i);
    }

    add_action(d, ev, NULL, 0, talk, COUNT(talk), index);

    return !d->bad;
}

static int add_end(Drm *d, Drm *dumah, const Side *s, long id)
{
    long unit = g32(d, L_UNIT_ID), ev = add_event(d, s->event);
    int index[SIDE_OBJECTS], n = 0, i, added;
    short *w;

    for (i = 0; i < SIDE_INTROS; i++)
    {
        index[i] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, id + i);
    }

    index[HER] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, PRIESTESS_ID);
    index[HOST] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, HOST_ID);
    index[BLAST] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, BLAST_ID);
    index[SOUNDS] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, SOUND_ID);
    index[FIGHT] = event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_FIGHT_EVENT, unit, 0);
    index[GATE] = event_object(d, ev, EVENT_ID_EVENT, 1, unit, 0);
    index[GUARD] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, PRIESTESS_GUARD);

    w = disc_words(dumah, -1, E_ACTIONS, 0, dumah_parts, COUNT(dumah_parts), index, &n);
    added = add_pieces(d, ev, w, n, end_scene, COUNT(end_scene), index);
    free(w);

    return added;
}

int priestess_story(Drm *d, Drm *dumah, Bank *bank, const Bank *dumahBank)
{
    static const short zero[3] = { 0, 0, 0 }, middle[3] = { 482, 3396, 4600 };
    long count = g32(d, T(d) + 0x08);
    Intros to = { d, grow_intros(d, ALL_IDS - FIRST_ID - 1 + 2 * PRIESTESS_SHOTS) + count * INTRO_SIZE };
    int i;

    if (d->bad || !add_sounds(d, SOUND_ID, middle, dumah, reward_marker(dumah), bank, dumahBank))
    {
        return 0;
    }

    add_object_name(d, "walsoul");
    add_object_name(d, "comblst");
    add_object_name(d, "boshost");

    add_place(&to, "boshost", HOST_ID, middle, 0);
    add_place(&to, "comblst", BLAST_ID, middle, 0);         /* the ring goes out from the circles' middle, as in nighta4 */
    add_place(&to, "marker", HER_SPOT_ID, her_spot, LOOKS_EAST);
    add_place(&to, "marker", HER_HEAD_ID, her_head, 0);
    add_shots(&to, TALK_ID, zero, talk_shot, TALK_SHOTS, 0, 1);

    for (i = 0; i < SIDES; i++)
    {
        const Side *s = &side[i];
        const long id = SIDE_ID + i * SIDE_INTROS;
        const short flash[3] = { s->edge[0], s->edge[1], (short)(s->edge[2] + FLASH_HEIGHT) };
        short at[3];

        /* in the order of the enum */
        add_place(&to, "marker", id + HER_PLACE, s->her, (LOOKS_WEST + s->doorTurn * 1024) & 0xFFF);
        turn(at, s->her, raziel_place, s->doorTurn);
        add_place(&to, "marker", id + RAZIEL_PLACE, at, (LOOKS_WEST + s->doorTurn * 1024) & 0xFFF);
        turn(at, s->her, blow_place, s->doorTurn);
        add_place(&to, "marker", id + BLOW_PLACE, at, (LOOKS_WEST + s->doorTurn * 1024) & 0xFFF);
        add_place(&to, "marker", id + EDGE, s->edge, (LOOKS_EAST + s->hallTurn * 1024) & 0xFFF);
        add_soul(&to, id + SOUL, s);
        add_place(&to, "comblst", id + FLASH, flash, 0);
        add_shots(&to, id + END_CAMERA, s->her, end_shot, END_SHOTS, s->doorTurn, s->wideSide);
        add_path(&to, "campath", id + ORBIT_CAMERA, PATH_FLAG, hall, orbit_camera, COUNT(orbit_camera), s->hallTurn);
        add_path(&to, "campath", id + DASH_CAMERA, PATH_FLAG, s->edge, dash_camera, COUNT(dash_camera), s->hallTurn);
        add_path(&to, "campath", id + PAN_CAMERA, PATH_FLAG, s->edge, pan_camera, COUNT(pan_camera), s->hallTurn);
        add_path(&to, "campath", id + FRONT_CAMERA, PATH_FLAG, s->edge, front_camera, COUNT(front_camera), s->hallTurn);
        add_path(&to, "campath", id + EDGE_TARGET, PATH_FLAG, s->edge, edge_target, COUNT(edge_target), 0);

        if (d->bad || !add_end(d, dumah, s, id))
        {
            return 0;
        }
    }

    add_shots(&to, PRIESTESS_CAMERAS, zero, fight_shot, PRIESTESS_SHOTS, 0, 1);

    return add_talk(d);
}
