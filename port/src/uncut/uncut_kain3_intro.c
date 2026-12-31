/*
 * -uncut: the start of the third Kain fight. The door opens for Raziel and slams behind him.
 *
 *  - KAIN3_OPENING, the first time: Kain comes down from his throne, and they talk. The lines are those of the hall
 *    (uncut_kain3_hall.c), with another first one.
 *  - KAIN3_RETURN, each time that he comes back: one line.
 *
 * At the end Kain fades, and the fight is on. In the opening the door slams as in the first Kain fight, whose scene is read from
 * the disc (pillars1 event -5). Most cameras are like those of the second one (chrono1). Kain's own clips have no seat, so
 * he stands before his throne. The places are this port's.
 *
 * Called from uncut_kain3.c.
 */
#include "uncut_kain3.h"

#define GROUND          KAIN3_GROUND

/* the markers */
enum { DOORSTEP = KAIN3_THRONE + 1, STOPS, LOOKS_UP, TALKS_RAZIEL, COMES_KAIN, TALKS_KAIN, RETURNS_KAIN };

static const short throne[3] = { 22150, 0, 4472 }, foot[3] = { 19480, 0, GROUND };          /* the foot of its steps */
static const short doorstep[3] = { 8905, 0, GROUND }, stops[3] = { 10982, 0, GROUND };      /* he walks from one to the other, 2,077 */
static const short looks_up[3] = { 13200, 150, 4900 };      /* near and high: only his head turns to it */
static const short talks_raziel[3] = { 13000, 1450, GROUND }, talks_kain[3] = { 16900, 1450, GROUND }, comes_kain[3] = { 18300, 1000, GROUND };
static const short returns_kain[3] = { 13500, -1300, GROUND };

/* --- the cameras --- */

/* The camera goes from `eye[0]` to `eye[1]`, and what it looks at from `target[0]` to `target[1]`. The paths are longer than
 * the shot, so that the camera still moves at the cut */
typedef struct
{
    short ticks, eye[2][3], target[2][3];
} Pan;

#define UP(z)           (GROUND + (z))
static const Pan
    walks_in = { 310, { { 12609, 510, UP(59) }, { 12609, 510, UP(59) } }, { { 10333, -497, UP(600) }, { 10333, -497, UP(600) } } },
    looks = { 80, { { 11470, 330, UP(720) }, { 11530, 355, UP(690) } }, { { 11150, 130, UP(470) }, { 11150, 130, UP(470) } } },
    at_throne = { 95, { { 18900, -560, 4650 }, { 19300, -430, 4680 } }, { { 22150, -60, 5080 }, { 22150, -40, 5060 } } },
    behind_raziel = { 115, { { 12050, 1840, UP(580) }, { 12380, 1720, UP(540) } }, { { 16800, 1500, UP(380) }, { 16800, 1480, UP(380) } } },
    kain_low = { 160, { { 15750, 2080, UP(230) }, { 16000, 1920, UP(260) } }, { { 16850, 1470, UP(470) }, { 16860, 1470, UP(490) } } },
    both_high = { 120, { { 11650, 2650, UP(1450) }, { 11520, 2790, UP(960) } }, { { 14500, 1450, UP(130) }, { 14900, 1450, UP(200) } } },
    raziel_at_door = { 130, { { 14350, 1900, UP(560) }, { 13950, 1830, UP(480) } }, { { 12900, 1430, UP(430) }, { 12950, 1440, UP(450) } } },
    past_kain = { 225, { { 18450, 1980, UP(660) }, { 18000, 1900, UP(620) } }, { { 13400, 1650, UP(280) }, { 13400, 1650, UP(280) } } },
    kain_talks = { 95, { { 16250, 2350, UP(280) }, { 16370, 2150, UP(310) } }, { { 16870, 1470, UP(480) }, { 16870, 1470, UP(500) } } },
    raziel_listens = { 85, { { 13650, 2350, UP(260) }, { 13560, 2160, UP(290) } }, { { 13000, 1450, UP(430) }, { 13000, 1450, UP(450) } } },
    kain_asks = { 105, { { 15700, 1700, UP(420) }, { 16100, 1620, UP(430) } }, { { 16900, 1450, UP(480) }, { 16900, 1450, UP(510) } } },
    back_and_up = { 100, { { 11900, 1850, UP(800) }, { 11450, 2050, UP(1000) } }, { { 15000, 1500, UP(230) }, { 14600, 1500, UP(230) } } },
    /* he comes back */
    walks_in_again = { 125, { { 12600, -950, UP(950) }, { 12250, -680, UP(640) } }, { { 9900, 0, UP(300) }, { 10400, 0, UP(330) } } },
    past_raziel = { 175, { { 10420, 560, UP(640) }, { 11950, -170, UP(400) } }, { { 13300, -1210, UP(330) }, { 13500, -1300, UP(450) } } };

static void pan(Stage *s, const Pan *p)
{
    const PathKey eye[] = { { p->ticks, { p->eye[0][0], p->eye[0][1], p->eye[0][2] } }, { 0, { p->eye[1][0], p->eye[1][1], p->eye[1][2] } } };
    const PathKey target[] = { { p->ticks, { p->target[0][0], p->target[0][1], p->target[0][2] } }, { 0, { p->target[1][0], p->target[1][1], p->target[1][2] } } };

    stage_shot(s, eye, target);
}

/* From above the foot of the steps, and down with him. From below one sees only their dark fronts */
static void down_the_steps(Stage *s)
{
    static const PathKey eye[] = { { 195, { 18300, 1000, UP(900) } }, { 0, { 17900, 850, UP(280) } } };
    static const PathKey target[] = { { 65, { 21680, 0, 4700 } }, { 70, { 20640, 0, 4210 } }, { 60, { 19520, 0, UP(420) } }, { 0, { 19480, 0, UP(390) } } };

    stage_shot(s, eye, target);
}

/* --- the scenes --- */

#define KAIN_WALKS(s, blend)            stage_clip(s, KAIN3_KAIN, KAIN3_CLIPS_KAIN, 2, blend, ATTR_PLAYLOOP)
#define RAZIEL_LOOPS(s, clip, blend)    stage_clip(s, STAGE_RAZIEL, KAIN3_CLIPS_RAZIEL, clip, blend, ATTR_PLAYLOOP)

/* pillars2's sounds of its door: 0 a leaf moves, 1 it stops, 3 it opens */
#define DOOR_SOUND(n, how)      SOUND(KAIN3_SLAM, n, how), END
#define LEAF_GOES(i, from, to) \
    REAVER_LEAF_AT(kain3_door, i, from), REAVER_LEAF_WAY(kain3_door, i), ATTR(ATTR_PLAYTO), NUM(to), SET
#define LEAVES_GO(from, to)     LEAF_GOES(0, from, to), LEAF_GOES(1, from, to)
#define SLAMS                   LEAVES_GO(REAVER_LEAF_OPEN, REAVER_LEAF_SLAMMED)

/* The door slams with the statements and times of the first Kain fight, whose door has other paths */
static void slams_as_there(Stage *s, Drm *pillars)
{
    static const short walks_on[] = { TIMER(125) };
    const short slams[] = { SLAMS };
    const Part part[] = { { EVENT_ID_INSTANCE, NULL, SLAM_SOUNDS, KAIN3_SLAM, hash_unit("pillars2") } };
    const Piece piece[] =
    {
        { NO_OWN, 22, ATTR_TIMER, 23, ATTR_SOUND }, { OWN(walks_on), 30, ATTR_SOUND, 31, ATTR_TIMER },
        { OWN(slams), 38, ATTR_TIMER, 40, ATTR_SOUND }, { NO_OWN, 42, ATTR_CAMERA, 42, ATTR_CAMERA }
    };

    stage_pieces(s, pillars, -5, 0, part, COUNT(part), piece, COUNT(piece));
}

/* The door opens, and he comes in */
static void comes_in(Stage *s, int kain)
{
    WORDS(s, REAVER_LEAVES(kain3_door), LEAVES_GO(REAVER_LEAF_SHUT, REAVER_LEAF_OPEN), DOOR_SOUND(3, ATTR_START),
        HOLDS_RAZIEL, LOOKS_AHEAD, KAIN3_NO_SOURCES);
    stage_stand(s, KAIN3_KAIN, kain);
    KAIN3_STANDS(s, 0);
    stage_stand(s, STAGE_RAZIEL, DOORSTEP);
    WORDS(s, PLAYER, ATTR(ATTR_MOVETOPOS), OBJ(STOPS), ATTR(ATTR_POSITION), SET);
}

/* Kain fades, and is at the place where he starts to fight `later` ticks before Raziel has his control */
static void fight_starts(Stage *s, int fades, int later)
{
    WORDS(s, PIECE(KAIN3_KAIN, 6), TIMER(fades));
    stage_stand(s, KAIN3_KAIN, KAIN3_COMES_BACK);

    if (later != 0)
    {
        WAIT(s, later);
    }

    WORDS(s, PIECE(KAIN3_KAIN, 5), PIECE(KAIN3_KAIN, 1), OBJ(KAIN3_KAIN), ATTR(ATTR_STARTCONTROL), END, KAIN3_HAS_SOURCES, FREES_RAZIEL,
        BECOMES(FIGHT_BUSY, 0), BECOMES(FIGHT_STATE, FIGHT_ON));
}

/* A line starts some ticks after a cut: a skip starts one frame later, and the line would play on in the game */
static void opening(Stage *s, Drm *pillars)
{
    stage_event(s, KAIN3_OPENING);
    comes_in(s, KAIN3_THRONE);
    pan(s, &walks_in);
    slams_as_there(s, pillars);
    WAIT(s, 65);
    SAY(s, 393);
    WAIT(s, 45);
    pan(s, &looks);
    WORDS(s, LOOKS_AT(LOOKS_UP), TIMER(70));
    pan(s, &at_throne);
    WAIT(s, 55);
    KAIN_WALKS(s, 12);
    WAIT(s, 30);
    down_the_steps(s);
    WAIT(s, 137);
    KAIN3_STANDS(s, 15);
    WAIT(s, 40);
    SAID(s);
    WORDS(s, TIMER(6), LOOKS_AHEAD, PLAYER, ATTR(ATTR_SETACTION), NUM(3), SET);

    /* Kain comes the last steps */
    stage_stand(s, STAGE_RAZIEL, TALKS_RAZIEL);
    RAZIEL_LOOPS(s, 1, 0);
    stage_stand(s, KAIN3_KAIN, COMES_KAIN);
    KAIN_WALKS(s, 0);
    pan(s, &behind_raziel);
    WAIT(s, 4);
    SAY(s, 195);
    WAIT(s, 86);
    KAIN3_STANDS(s, 15);
    SAID(s);
    WAIT(s, 6);
    stage_stand(s, KAIN3_KAIN, TALKS_KAIN);
    KAIN3_STANDS(s, 0);
    pan(s, &kain_low);
    WAIT(s, 4);
    SAY(s, 345);
    WAIT(s, 146);
    pan(s, &both_high);
    WAIT(s, 90);
    SAID(s);
    WAIT(s, 6);
    pan(s, &raziel_at_door);
    WAIT(s, 4);
    SAY(s, 215);
    WAIT(s, 95);
    SAID(s);
    WAIT(s, 8);

    pan(s, &past_kain);
    WAIT(s, 4);
    SAY(s, 424);
    WAIT(s, 211);
    pan(s, &kain_talks);
    WAIT(s, 85);
    pan(s, &raziel_listens);
    WAIT(s, 35);
    RAZIEL_LOOPS(s, 8, 25);     /* he lifts the blade */
    WAIT(s, 40);
    pan(s, &kain_asks);
    WAIT(s, 70);
    SAID(s);
    WAIT(s, 8);
    pan(s, &back_and_up);
    WAIT(s, 20);
    fight_starts(s, 45, 15);
    ACTION(s);
}

static void comes_back(Stage *s)
{
    stage_event(s, KAIN3_RETURN);
    comes_in(s, RETURNS_KAIN);
    pan(s, &walks_in_again);
    WORDS(s, TIMER(50), DOOR_SOUND(1, ATTR_START), TIMER(48), DOOR_SOUND(0, ATTR_START), SLAMS, TIMER(8),
        DOOR_SOUND(0, ATTR_STOP), DOOR_SOUND(1, ATTR_START), SHAKES(5, 15), TIMER(9));
    pan(s, &past_raziel);
    WAIT(s, 18);
    SAY(s, 223);
    WAIT(s, 112);
    SAID(s);
    WAIT(s, 6);
    fight_starts(s, 30, 0);
    ACTION(s);
}

int kain3_intro(Stage *s, const Kain3Sources *from)
{
    static const StageMarker marker[] =
    {
        { KAIN3_THRONE, throne, foot }, { DOORSTEP, doorstep, stops }, { STOPS, stops, foot }, { LOOKS_UP, looks_up, stops }, { TALKS_RAZIEL, talks_raziel, talks_kain },
        { COMES_KAIN, comes_kain, talks_kain }, { TALKS_KAIN, talks_kain, talks_raziel }, { RETURNS_KAIN, returns_kain, stops }
    };

    stage_markers(s, 300, marker, COUNT(marker));
    opening(s, from->pillars1);
    comes_back(s);

    return !s->d->bad;
}
