/*
 * -uncut: the third Kain fight itself, in the arena. Kain's own code fights (kain.c), with the rules of
 * uncut_kain3_rules.c. This file gives him his places, and the scene after each hit.
 *
 *  - He has 20 places, four for each hit that he has had, and goes to the farthest one from Raziel.
 *    They come nearer to the middle, because he charges faster each time.
 *  - A hit shows the two from near, as at the Pillars. After the first four, Kain fades and comes back on
 *    the other side of the room. After the fifth, he stays, and the end scene starts.
 *  - Kain waits before his throne until Raziel comes in. The first time the opening starts the fight, and each later time
 *    a short scene does (uncut_kain3_intro.c).
 *  - The door is shut in the fight. When Raziel dies and comes back, the room loads again: the door is open, and the fight
 *    starts anew. After Kain's death it is over.
 *
 * Kain comes only after the meeting in the hall, and when Raziel has the five elements that hurt him: an old save can have the
 * door open without them. The places are this port's. Called from uncut_kain3.c.
 */
#define _USE_MATH_DEFINES       /* M_PI, with Visual Studio */
#include <math.h>
#include <string.h>

#include "uncut_kain3.h"

#define MIDDLE          KAIN3_MIDDLE
#define ROUNDS          5
#define PLACES          4               /* in each round */
#define GAPS            6

/* the markers */
enum
{
    ROOM_MIDDLE = KAIN3_PLACES,
    COMES_BACK = KAIN3_COMES_BACK,                      /* one in each gap */
    KAIN_AT = COMES_BACK + GAPS,                        /* one for each place of his */
    RAZIEL_AT = KAIN_AT + ROUNDS * PLACES,              /* beside it */
    LOOKS_AFTER = RAZIEL_AT + ROUNDS * PLACES           /* where he sees Kain come back. The last round has none */
};

/* The windows' rays fall 2,300 from the middle, and would change the blade on the way to Kain. So he stands in the
 * gaps between them, at these angles */
static const short gap[GAPS] = { -5, 62, 115, 177, 242, 292 };
static const struct { short reach, in[PLACES]; } round_place[ROUNDS] =
{
    { 3200, { 0, 1, 3, 4 } }, { 3000, { 0, 2, 3, 5 } }, { 2800, { 1, 2, 4, 5 } }, { 2550, { 0, 1, 3, 4 } }, { 2300, { 0, 2, 3, 5 } }
};
/* after a hit in gap k he comes back in this one, 113 to 130 degrees further */
static const short back[GAPS] = { 2, 5, 4, 1, 2, 1 };
#define BACK_REACH      2300

/* For each of his places: where Raziel stands, the camera's first and last place, and the point between the
 * two. Both heads are in the picture, nothing is between, and no ray and no boulder is near. */
static const struct { short raziel[2], from[2], to[2], between[2]; } near_shot[ROUNDS][PLACES] =
{
    {
        { { 18301, -4 }, { 17800, 554 }, { 17848, 449 }, { 18105, -141 } }, { { 16702, 2825 }, { 16611, 2081 }, { 16590, 2195 }, { 16462, 2825 } },
        { { 12004, 167 }, { 11913, 911 }, { 11892, 797 }, { 11764, 167 } }, { { 13698, -2825 }, { 13607, -2081 }, { 13586, -2195 }, { 13458, -2825 } }
    },
    {
        { { 18102, 14 }, { 17601, 572 }, { 17649, 467 }, { 17906, -123 } }, { { 13845, 2994 }, { 14198, 2332 }, { 14115, 2414 }, { 13649, 2857 } },
        { { 12204, 157 }, { 12113, 901 }, { 12092, 787 }, { 11964, 157 } }, { { 16324, -2782 }, { 16233, -2038 }, { 16212, -2152 }, { 16084, -2782 } }
    },
    {
        { { 16515, 2472 }, { 16424, 1728 }, { 16403, 1842 }, { 16275, 2472 } }, { { 13812, 2931 }, { 14370, 2430 }, { 14265, 2478 }, { 13675, 2735 } },
        { { 13744, -2811 }, { 14207, -2221 }, { 14111, -2287 }, { 13575, -2642 } }, { { 16220, -2760 }, { 16389, -2029 }, { 16331, -2130 }, { 15995, -2678 } }
    },
    {
        { { 17653, 53 }, { 17152, 611 }, { 17200, 506 }, { 17457, -84 } }, { { 16368, 2416 }, { 16537, 1685 }, { 16479, 1786 }, { 16143, 2334 } },
        { { 12653, 133 }, { 12562, 877 }, { 12541, 763 }, { 12413, 133 } }, { { 13687, -2703 }, { 14356, -2363 }, { 14241, -2383 }, { 13605, -2478 } }
    },
    {
        { { 17404, 75 }, { 16903, 633 }, { 16951, 528 }, { 17208, -62 } }, { { 13634, 2510 }, { 14371, 2648 }, { 14268, 2597 }, { 13691, 2298 } },
        { { 12903, 120 }, { 12812, 864 }, { 12791, 750 }, { 12663, 120 } }, { { 15785, -2568 }, { 16421, -2171 }, { 16309, -2201 }, { 15683, -2351 } }
    }
};

/* His own code plays the clip 15, 16 or 17 at the hit and fades when it ends, after 17 frames at the least. So the first
 * clip here ends before that, and he fades after the second one. */
static const struct { short clip, ticks; } flinch[ROUNDS - 1][2] =
{
    { { 16, 36 }, { 17, 27 } }, { { 17, 24 }, { 16, 41 } }, { { 16, 36 }, { 17, 27 } }, { { 17, 24 }, { 16, 41 } }
};
#define FADES           34      /* ticks of his fade */
#define ON_GUARD        55      /* Raziel's stance before an enemy */

static void in_gap(int g, int reach, short at[3])
{
    double way = gap[g] * M_PI / 180;

    at[0] = (short)(MIDDLE + stage_round(reach * cos(way)));
    at[1] = (short)stage_round(reach * sin(way));
    at[2] = KAIN3_GROUND;
}

/* The markers of a place, and the condition of its hit: `answer` is what his code says (KAIN_Query) */
#define MOST_WORDS      64
static int put_place(Stage *s, int r, int k, short condition[MOST_WORDS])
{
    const int n = r * PLACES + k, answer = (r < ROUNDS - 1) ? 2 : 1;
    const short raziel[3] = { near_shot[r][k].raziel[0], near_shot[r][k].raziel[1], KAIN3_GROUND };
    const short hit[] =
    {
        IF, IS(FIGHT_STATE, FIGHT_ON), IS(FIGHT_BUSY, 0), IS(FIGHT_ROUND, r), SPECIAL(KAIN3_KAIN, answer),
        IN_BOX(KAIN_AT + n, 900, 900, 640), OBJ(KAIN3_KAIN), ATTR(ATTR_POSITION), AND, ENDIF
    };
    short kain[3];

    in_gap(round_place[r].in[k], round_place[r].reach, kain);
    add_plan_marker(s->d, kain, n + 1);
    stage_put(s, KAIN_AT + n, "marker", 210 + n, kain, stage_turn(kain, raziel));
    stage_put(s, RAZIEL_AT + n, "marker", 230 + n, raziel, stage_turn(raziel, kain));
    memcpy(condition, hit, sizeof(hit));

    return COUNT(hit);
}

/* The near picture of the two. The camera is at the height of the waist and comes slowly nearer. */
static void show_hit(Stage *s, int r, int k)
{
    const short *a = near_shot[r][k].raziel, *b = near_shot[r][k].between, *from = near_shot[r][k].from, *to = near_shot[r][k].to;
    const PathKey eye[] = { { 110, { from[0], from[1], KAIN3_GROUND + 260 } }, { 0, { to[0], to[1], KAIN3_GROUND + 260 } } };
    /* Kain has room for his flinch, and Raziel is at the edge */
    const short x = (short)(1.16 * b[0] - .16 * a[0]), y = (short)(1.16 * b[1] - .16 * a[1]);
    const PathKey target[] = { { 110, { x, y, KAIN3_GROUND + 360 } }, { 0, { x, y, KAIN3_GROUND + 350 } } };

    WORDS(s, OBJ(KAIN3_KAIN), ATTR(ATTR_STOPCONTROL), END, HOLDS_RAZIEL, LOOKS_AHEAD, TIMER(1));
    stage_stand(s, STAGE_RAZIEL, RAZIEL_AT + r * PLACES + k);
    stage_stand(s, KAIN3_KAIN, KAIN_AT + r * PLACES + k);
    stage_clip(s, STAGE_RAZIEL, 0, ON_GUARD, 0, ATTR_PLAYLOOP);
    stage_shot(s, eye, target);
}

/* the hits 1 to 4 */
static void hit(Stage *s, int r, int k)
{
    const int g = round_place[r].in[k], marker = LOOKS_AFTER + r * PLACES + k;
    short at[3], to[3], condition[MOST_WORDS];
    PathKey eye[2] = { { 130 }, { 0 } };
    double x, y, far;
    int words = put_place(s, r, k, condition);

    in_gap(g, round_place[r].reach - 560, at);
    in_gap(back[g], BACK_REACH, to);
    far = hypot(to[0] - at[0], to[1] - at[1]);
    x = (to[0] - at[0]) / far;
    y = (to[1] - at[1]) / far;
    stage_put(s, marker, "marker", 250 + r * PLACES + k, at, stage_turn(at, to));

    /* over his shoulder, and slowly nearer */
    eye[0].at[0] = (short)(at[0] - x * 700 - y * 230);
    eye[0].at[1] = (short)(at[1] - y * 700 + x * 230);
    eye[0].at[2] = KAIN3_GROUND + 400;
    eye[1].at[0] = (short)(at[0] - x * 560 - y * 190);
    eye[1].at[1] = (short)(at[1] - y * 560 + x * 190);
    eye[1].at[2] = KAIN3_GROUND + 430;

    WORDS(s, BECOMES(FIGHT_BUSY, 1));
    show_hit(s, r, k);
    stage_clip(s, KAIN3_KAIN, KAIN3_KAIN, flinch[r][0].clip, 2, ATTR_PLAY);
    WAIT(s, flinch[r][0].ticks);
    stage_clip(s, KAIN3_KAIN, KAIN3_KAIN, flinch[r][1].clip, 3, ATTR_PLAY);
    WAIT(s, flinch[r][1].ticks + FADES);

    stage_stand(s, STAGE_RAZIEL, marker);
    stage_stand(s, KAIN3_KAIN, COMES_BACK + back[g]);
    WORDS(s, PIECE(KAIN3_KAIN, 5));        /* he appears */
    stage_follow(s, stage_path(s, eye), KAIN3_KAIN);
    WAIT(s, 44);
    stage_clip(s, KAIN3_KAIN, 0, 5, 6, ATTR_PLAYLOOP);     /* and stands ready */
    WAIT(s, 46);

    WORDS(s, PLAYER, ATTR(ATTR_SETACTION), NUM(3), SET, PIECE(KAIN3_KAIN, 1), OBJ(KAIN3_KAIN), ATTR(ATTR_STARTCONTROL), END,
        BECOMES(FIGHT_ROUND, r + 1), FREES_RAZIEL, BECOMES(FIGHT_BUSY, 0));
    stage_done(s, condition, words);
}

/* the fifth: he does not fade */
static void last_hit(Stage *s, int k)
{
    short condition[MOST_WORDS];
    int words = put_place(s, ROUNDS - 1, k, condition);

    WORDS(s, BECOMES(FIGHT_STATE, FIGHT_END_SCENE), BECOMES(FIGHT_ROUND, ROUNDS));
    show_hit(s, ROUNDS - 1, k);
    stage_clip(s, KAIN3_KAIN, KAIN3_KAIN, 17, 2, ATTR_PLAY);
    WAIT(s, 24);
    KAIN3_WOUNDED(s, 8);
    WAIT(s, 60);
    WORDS(s, CALL(EVENT_NO(KAIN3_ARIEL)));
    stage_done(s, condition, words);
}

/* He is past the door, or has come back from the other realm in the middle of the room */
#define RAZIEL_COMES    IS(FIGHT_STATE, FIGHT_WAITS), IS(FIGHT_BUSY, 0), IN_MATERIAL, RAZIEL_IN(ROOM_MIDDLE, 5230, 3800, 2000)

/* The variable of the door stays 1 in the fight, though the leaves are shut: he cannot open it before Kain's death */
static void door_scripts(Stage *s, const Kain3Sources *from)
{
    WORDS(s, BECOMES(REAVER_DOOR_OPEN(kain3_door), 1), REAVER_NO_SWORD(kain3_door), REAVER_NO_LEAVES(kain3_door));
    ACTION_IF(s, ROOM_LOADED);

    WORDS(s, KAIN3_NO_SOURCES);
    reaver_door_opens(s, from->cathedral, &kain3_door);
    WORDS(s, KAIN3_HAS_SOURCES, FREES_RAZIEL);
    ACTION_IF(s, REAVER_DOOR_STABBED(kain3_door));
}

int kain3_fight(Stage *s, const Kain3Sources *from)
{
    static const short middle[3] = { MIDDLE, 0, KAIN3_GROUND };
    short at[3];
    int r, k;

    add_object_name(s->d, "Kain");
    in_gap(0, 3000, at);
    stage_take(s, from->chrono, "Kain", 0, KAIN3_KAIN, 0, at, 0);
    stage_put(s, ROOM_MIDDLE, "marker", 199, middle, 0);

    for (k = 0; k < GAPS; k++)
    {
        in_gap(k, BACK_REACH, at);
        stage_put(s, COMES_BACK + k, "marker", 200 + k, at, stage_turn(at, middle));
    }

    stage_event(s, KAIN3_FIGHT);
    WORDS(s, BECOMES(FIGHT_STATE, FIGHT_NEW), BECOMES(FIGHT_BUSY, 0), BECOMES(FIGHT_ROUND, 0));
    ACTION_IF(s, ROOM_LOADED, IS_LESS(FIGHT_STATE, FIGHT_WON));

    WORDS(s, BECOMES(FIGHT_STATE, FIGHT_WAITS), OBJ(KAIN3_KAIN), ATTR(ATTR_INTRO), NUM(1), SET, OBJ(KAIN3_KAIN), ATTR(ATTR_STOPCONTROL), END,
        OBJ(KAIN3_KAIN), ATTR(ATTR_USEFLOORLIGHTING), NUM(0), SET);
    stage_stand(s, KAIN3_KAIN, KAIN3_THRONE);
    KAIN3_STANDS(s, 0);
    ACTION_IF(s, IS(FIGHT_STATE, FIGHT_NEW), IS(VARIABLE(EVENT_THERE(1), KAIN3_MET), 1), KAIN3_ELEMENTS);

    WORDS(s, BECOMES(FIGHT_BUSY, 1), CALL(EVENT_NO(KAIN3_RETURN)));
    ACTION_IF(s, IS(FIGHT_SEEN, 1), RAZIEL_COMES);

    WORDS(s, BECOMES(FIGHT_BUSY, 1), BECOMES(FIGHT_SEEN, 1), CALL(EVENT_NO(KAIN3_OPENING)));
    ACTION_IF(s, IS(FIGHT_SEEN, 0), RAZIEL_COMES);

    for (k = 0; k < PLACES; k++)
    {
        last_hit(s, k);
    }

    door_scripts(s, from);

    for (r = 0; r < ROUNDS - 1; r++)
    {
        stage_event(s, KAIN3_HITS + r);

        for (k = 0; k < PLACES; k++)
        {
            hit(s, r, k);
        }
    }

    return !s->d->bad;
}
