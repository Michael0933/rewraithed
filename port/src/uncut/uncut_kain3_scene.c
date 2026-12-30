/*
 * -uncut: the end of the third Kain fight, at the foot of the stairs to his throne. Ariel comes and asks
 * Raziel to strike her down. Her spirit goes into the Reaver, which then can kill Kain. His soul goes into it
 * too, with three others.
 *
 *  - KAIN3_ARIEL: Kain is beaten. Ariel, and six lines.
 *  - KAIN3_BLOW: the blow on Ariel. It is a vision of the Chronoplast (movie4), with its clips, times and
 *    camera, and the yellow blade that it gives. Then three lines.
 *  - KAIN3_DEATH: Kain's death, the souls as at the end of Zephon, and Raziel's last line. The new blade is
 *    in uncut_reaver.c.
 *
 * No room plays these lines. The other cameras and all places are this port's. Called from uncut_kain3.c.
 */
#define _USE_MATH_DEFINES       /* M_PI, with Visual Studio */
#include <math.h>
#include <string.h>

#include "uncut_kain3.h"

#define GROUND          KAIN3_GROUND
#define KAIN            KAIN3_KAIN
#define MIDDLE          KAIN3_MIDDLE

enum
{
    ARIEL = KAIN3_ACTORS, CLIPS_KAIN = KAIN3_CLIPS_KAIN, CLIPS_RAZIEL, FLASH, BURST, SOUL, SOUNDS = SOUL + 4,
    ARIEL_AT, KAIN_AT, RAZIEL_AT, RAZIEL_FAR, RAZIEL_GUARD, RAZIEL_NEAR, RAZIEL_END
};
#define SOULS           4

#define L_LIGHTS        FIELD(Level, lightList)         /* a LightList */
#define LIGHT_SIZE      SIZE(LightGroup)

/* The places. In the vision Raziel is 678 from Ariel, and here only 480. Kain does not leave his place until he dies */
static const short ariel_at[3] = { 18838, -315, 3200 }, kain_at[3] = { 18080, -570, GROUND };
static const short raziel_at[3] = { 19200, 0, GROUND }, raziel_near[3] = { 18585, -313, GROUND };
static const short raziel_far[3] = { 18900, 1900, GROUND };     /* out of the picture: near the camera his blade draws a veil over it */
static const short blade_at[3] = { 18406, -686, 3839 };         /* in his hand at the end */

/* clips of Raziel's own */
#define STEP            12              /* a step forward on guard */
#define ON_GUARD        55
#define SLOW            1580            /* of 4096 */

/* --- the cameras --- */

/* where the numbers of a key start */
enum
{
    ROOM,                       /* a place in the room */
    BY_KAIN,                    /* so far from Kain toward Raziel, and so far to Kain's left */
    ROUND_ARIEL, ROUND_RAZIEL   /* so far from the actor, and the angle in degrees */
};

typedef struct
{
    short ticks, from, a, b, z;
} Key;

/* A path is longer than its shot, so that the camera still moves at the cut. The last key has 0 ticks */
typedef struct
{
    Key eye[3], target[3];
} Shot;

static void key_of(const Key *k, PathKey *out)
{
    /* the way from Kain to Raziel, and the height is that of the room */
    static const double way[2] = { .8912, .4536 };
    const short *round = (k->from == ROUND_ARIEL) ? ariel_at : raziel_at;

    out->frames = k->ticks;
    out->at[2] = k->z;

    if (k->from == ROOM)
    {
        out->at[0] = k->a;
        out->at[1] = k->b;
    }
    else if (k->from == BY_KAIN)
    {
        out->at[0] = (short)(kain_at[0] + stage_round(k->a * way[0] - k->b * way[1]));
        out->at[1] = (short)(kain_at[1] + stage_round(k->a * way[1] + k->b * way[0]));
    }
    else
    {
        out->at[0] = (short)(round[0] + stage_round(k->a * cos(k->b * M_PI / 180)));
        out->at[1] = (short)(round[1] + stage_round(k->a * sin(k->b * M_PI / 180)));
    }
}

static void show(Stage *s, const Shot *shot)
{
    PathKey eye[3], target[3];
    int i;

    for (i = 0; i < 3; i++)
    {
        key_of(&shot->eye[i], &eye[i]);
        key_of(&shot->target[i], &target[i]);
    }

    stage_shot(s, eye, target);
}

/* A part of a circle round (x, y). The reach, the angle and the height go from the first number to the second one.
 * The target goes from `at` to `to` */
typedef struct
{
    short ticks, x, y, reach[2], angle[2], z[2], at[3], to[3];
} Circle;

#define CIRCLE_KEYS     9

static void show_circle(Stage *s, const Circle *c)
{
    PathKey eye[CIRCLE_KEYS], target[2] = { { c->ticks, { c->at[0], c->at[1], c->at[2] } }, { 0, { c->to[0], c->to[1], c->to[2] } } };
    int i;

    for (i = 0; i < CIRCLE_KEYS; i++)
    {
        double part = i / (CIRCLE_KEYS - 1.0), way = (c->angle[0] + (c->angle[1] - c->angle[0]) * part) * M_PI / 180;
        double reach = c->reach[0] + (c->reach[1] - c->reach[0]) * part;

        eye[i].frames = (short)((i < CIRCLE_KEYS - 1) ? c->ticks / (CIRCLE_KEYS - 1) : 0);
        eye[i].at[0] = (short)(c->x + reach * cos(way));
        eye[i].at[1] = (short)(c->y + reach * sin(way));
        eye[i].at[2] = (short)(c->z[0] + (c->z[1] - c->z[0]) * i / (CIRCLE_KEYS - 1));
    }

    stage_shot(s, eye, target);
}

static const Shot
    /* slowly to Kain, low. Then back from him and up beside the steps, until both are in the picture */
    beaten = { { { 150, BY_KAIN, 900, 520, 3400 }, { 0, BY_KAIN, 570, 330, 3420 } }, { { 150, BY_KAIN, 30, 0, 3540 }, { 0, BY_KAIN, 60, 20, 3590 } } },
    ariel_comes =
    {
        { { 90, BY_KAIN, 600, -230, 3335 }, { 150, ROOM, 18690, 560, 3960 }, { 0, ROOM, 19750, 1130, 4720 } },
        { { 90, BY_KAIN, 60, 20, 3670 }, { 150, ROOM, 18500, -390, 3500 }, { 0, ROOM, 18680, -220, 3360 } }
    },
    /* 410: low beside her and up to her face, sideways behind Raziel, over her shoulder down to him */
    to_her_face = { { { 135, ROUND_ARIEL, 330, 66, 3440 }, { 0, ROUND_ARIEL, 330, 74, 3730 } }, { { 135, ROOM, 18838, -315, 3735 }, { 0, ROOM, 18838, -315, 3735 } } },
    behind_raziel = { { { 135, ROOM, 19330, 1010, 3740 }, { 0, ROOM, 19900, 560, 3700 } }, { { 135, ROOM, 18640, -260, 3560 }, { 0, ROOM, 18480, -400, 3560 } } },
    over_ariel = { { { 115, ROUND_ARIEL, 420, 198, 3990 }, { 0, ROUND_ARIEL, 195, 186, 3890 } }, { { 115, ROOM, 19200, 0, 3530 }, { 0, ROOM, 19200, 0, 3550 } } },
    /* 165, 135, and 261 in two */
    raziel_asks = { { { 120, ROOM, 18330, 330, 3360 }, { 0, ROOM, 18690, 170, 3400 } }, { { 120, ROOM, 19200, 0, 3570 }, { 0, ROOM, 19200, 0, 3630 } } },
    ariel_side = { { { 105, ROOM, 18290, 20, 3560 }, { 0, ROOM, 18550, 250, 3590 } }, { { 105, ROOM, 18720, -420, 3680 }, { 0, ROOM, 18960, -210, 3700 } } },
    all_three = { { { 130, ROOM, 17880, 1650, 4350 }, { 0, ROOM, 18230, 1050, 3750 } }, { { 130, ROOM, 18640, -330, 3420 }, { 0, ROOM, 18680, -330, 3520 } } },
    from_above = { { { 110, ROUND_ARIEL, 345, 70, 4000 }, { 0, ROUND_ARIEL, 275, 52, 3800 } }, { { 110, ROOM, 18838, -315, 3715 }, { 0, ROOM, 18838, -315, 3735 } } },
    /* 355: Kain from below, and past his back to Raziel on guard */
    kain_below = { { { 165, BY_KAIN, 640, 440, 3320 }, { 0, BY_KAIN, 450, 180, 3390 } }, { { 165, BY_KAIN, 40, 20, 3540 }, { 0, BY_KAIN, 70, 30, 3600 } } },
    past_kain = { { { 200, BY_KAIN, -560, 300, 3560 }, { 0, BY_KAIN, -700, 640, 3640 } }, { { 200, BY_KAIN, 900, -60, 3510 }, { 0, BY_KAIN, 700, -40, 3520 } } },
    /* in 422, between the two parts of the circle round Kain */
    raziel_listens = { { { 100, ROUND_RAZIEL, 760, 128, 3400 }, { 0, ROUND_RAZIEL, 640, 142, 3420 } }, { { 100, ROOM, 19200, 0, 3500 }, { 0, ROOM, 19200, 0, 3540 } } },
    /* 181, 216, 73 */
    kain_mocks = { { { 150, BY_KAIN, 230, 760, 3350 }, { 0, BY_KAIN, 430, 480, 3370 } }, { { 150, BY_KAIN, 50, 0, 3550 }, { 0, BY_KAIN, 60, 20, 3590 } } },
    raziel_answers = { { { 145, BY_KAIN, 250, 560, 3420 }, { 0, BY_KAIN, 620, 330, 3390 } }, { { 145, ROOM, 19200, 0, 3500 }, { 0, ROOM, 19200, 0, 3550 } } },
    kain_agrees = { { { 90, BY_KAIN, 660, 30, 3370 }, { 0, BY_KAIN, 480, 90, 3400 } }, { { 90, BY_KAIN, 60, 20, 3580 }, { 0, BY_KAIN, 80, 30, 3610 } } },
    /* Raziel comes nearer, Kain sinks, and the blow has two quick cuts and a slow one */
    comes_nearer = { { { 120, BY_KAIN, -760, 380, 3600 }, { 0, BY_KAIN, -560, 560, 3540 } }, { { 120, BY_KAIN, 800, 0, 3520 }, { 0, BY_KAIN, 520, 0, 3510 } } },
    kain_sinks = { { { 110, BY_KAIN, 900, 760, 3480 }, { 0, BY_KAIN, 760, 620, 3450 } }, { { 110, BY_KAIN, 300, 0, 3520 }, { 0, BY_KAIN, 240, 0, 3500 } } },
    blow_low = { { { 30, BY_KAIN, -330, 760, 3290 }, { 0, BY_KAIN, -270, 700, 3290 } }, { { 30, BY_KAIN, 330, 0, 3560 }, { 0, BY_KAIN, 330, 0, 3570 } } },
    blow_high = { { { 30, BY_KAIN, 1130, 420, 3990 }, { 0, BY_KAIN, 1060, 390, 3930 } }, { { 30, BY_KAIN, 180, 0, 3480 }, { 0, BY_KAIN, 180, 0, 3490 } } },
    blow_falls = { { { 75, BY_KAIN, 180, 1040, 3430 }, { 0, BY_KAIN, 230, 890, 3440 } }, { { 75, BY_KAIN, 110, 0, 3570 }, { 0, BY_KAIN, 220, 0, 3530 } } },
    /* from above the steps, with the souls over the fountain. Then with them to Raziel */
    souls_circle = { { { 120, ROOM, 20300, 250, 4900 }, { 0, ROOM, 21260, 190, 6220 } }, { { 120, ROOM, 17450, -160, 3560 }, { 0, ROOM, 16850, -100, 3560 } } },
    souls_come = { { { 150, ROOM, 13700, -1500, 4500 }, { 0, ROOM, 17300, -850, 3780 } }, { { 150, ROOM, 16000, -300, 3800 }, { 0, ROOM, 18565, -313, 3630 } } },
    /* from him back over the fountain, until he stands before the stairs and the throne */
    last_picture = { { { 260, ROOM, 16300, 180, 3600 }, { 0, ROOM, 13000, 370, 4480 } }, { { 260, ROOM, 18800, -200, 3750 }, { 0, ROOM, 19350, -30, 4130 } } };

static const Circle round_ariel = { 170, 18838, -315, { 430, 380 }, { 128, 82 }, { 3800, 3770 }, { 18838, -315, 3730 }, { 18838, -315, 3730 } };
static const Circle round_kain = { 240, 18140, -540, { 620, 620 }, { -30, 62 }, { 3335, 3365 }, { 18140, -540, 3610 }, { 18140, -540, 3610 } };
static const Circle on_to_all = { 250, 18140, -540, { 700, 950 }, { 76, 152 }, { 3420, 3620 }, { 18140, -540, 3580 }, { 18450, -400, 3560 } };
static const Circle new_blade = { 176, 18585, -313, { 1130, 1130 }, { 235, 185 }, { 3377, 3400 }, { 18585, -313, 3610 }, { 18585, -313, 3610 } };
static const Circle his_line = { 200, 18585, -313, { 1080, 1080 }, { 182, 122 }, { 3400, 3500 }, { 18585, -313, 3610 }, { 18585, -313, 3610 } };

/* --- the souls --- */

/* They leave Kain in one tick, and fly one time round over the fountain on ways of their own. They come to the blade one
 * after the other. The first one is Kain's, and comes last. */
#define SOUL_KEYS       13
static const struct { short way, reach, high, ticks; } flight[SOULS] = { { 1, 420, 700, 240 }, { -1, 1250, 560, 228 }, { 1, 1200, 900, 216 }, { -1, 480, 1000, 204 } };

/* the frame of the last key */
static int arrives(int n)
{
    return flight[n].ticks / (SOUL_KEYS - 1) * (SOUL_KEYS - 1);
}

static void put_soul(Stage *s, int n)
{
    double from = atan2(kain_at[1], kain_at[0] - MIDDLE), start = hypot(kain_at[0] - MIDDLE, kain_at[1]);
    double to = atan2(blade_at[1], blade_at[0] - MIDDLE) + 2 * M_PI * flight[n].way, end = hypot(blade_at[0] - MIDDLE, blade_at[1]);
    PathKey key[SOUL_KEYS];
    int i;

    for (i = 0; i < SOUL_KEYS; i++)
    {
        double t = i / (SOUL_KEYS - 1.0), away = pow(sin(M_PI * t), .55), way = from + (to - from) * t;
        double reach = (start + (end - start) * t) * (1 - away) + flight[n].reach * away;
        double high = (420 * (1 - t) + (blade_at[2] - GROUND) * t) * (1 - away) + flight[n].high * away;

        key[i].frames = (short)((i < SOUL_KEYS - 1) ? flight[n].ticks / (SOUL_KEYS - 1) : 0);
        key[i].at[0] = (short)(MIDDLE + reach * cos(way));
        key[i].at[1] = (short)(reach * sin(way));
        key[i].at[2] = (short)(GROUND + high);
    }

    stage_way(s, SOUL + n, "walsoul", n + 1, key, 0x80);       /* hidden, as each walsoul of the disc */
}

/* --- the scenes --- */

#define ARIEL_DOES(s, clip)     stage_clip(s, ARIEL, ARIEL, clip, 20, ATTR_PLAYLOOP)
#define RAZIEL_DOES(s, clip, blend, how)    stage_clip(s, STAGE_RAZIEL, CLIPS_RAZIEL, clip, blend, how)
#define GUARDS(s, blend)        stage_clip(s, STAGE_RAZIEL, 0, ON_GUARD, blend, ATTR_PLAYLOOP)
#define SOUNDS_START(n)         SOUND(SOUNDS, n, ATTR_START), END
#define LIGHT(n)                PLAYER, ATTR(ATTR_LIGHTGROUP), NUM(n), SET

/* The boulders and the health would stand in the picture */
static void props(Stage *s, int attr)
{
    int i;

    for (i = 0; i < KAIN3_STONES; i++)
    {
        WORDS(s, OBJ(KAIN3_STONE + i), ATTR(attr), END);
    }

    WORDS(s, OBJ(KAIN3_HEALTH), ATTR(attr), END);
}

/* the line goes on until it is spoken */
static void spoken(Stage *s, int more)
{
    SAID(s);
    WAIT(s, more);
}

/* `light` is the light group for faces that look from the throne into the room */
static void ariel_scene(Stage *s, int light)
{
    stage_event(s, KAIN3_ARIEL);
    WORDS(s, HOLDS_RAZIEL, LOOKS_AHEAD, OBJ(KAIN), ATTR(ATTR_STOPCONTROL), END);
    stage_stand(s, KAIN, KAIN_AT);
    KAIN3_WOUNDED(s, 0);
    stage_stand(s, STAGE_RAZIEL, RAZIEL_AT);
    WORDS(s, LIGHT(light), GONE(ARIEL));
    RAZIEL_DOES(s, 1, 0, ATTR_PLAYLOOP);
    props(s, ATTR_HIDE);
    show(s, &beaten);
    WAIT(s, 105);
    show(s, &ariel_comes);
    WAIT(s, 80);
    WORDS(s, EFFECT(FLASH, 11), SOUNDS_START(2), TIMER(10), SHOW(ARIEL));
    stage_stand(s, ARIEL, ARIEL_AT);
    WORDS(s, OBJ(ARIEL), ATTR(ATTR_LIGHTGROUP), NUM(0), SET);      /* in the vision's group, which no room has, she is too dark here */
    stage_clip(s, ARIEL, ARIEL, 6, 0, ATTR_PLAYLOOP);
    WAIT(s, 110);

    /* A line starts some ticks after a cut: a skip starts one frame later, and the line would play on in the game */
    show(s, &to_her_face);
    ARIEL_DOES(s, 2);
    WAIT(s, 8);
    SAY(s, 410);
    WAIT(s, 55);
    ARIEL_DOES(s, 5);
    WAIT(s, 50);
    show(s, &behind_raziel);
    WAIT(s, 10);
    ARIEL_DOES(s, 4);
    WAIT(s, 60);
    ARIEL_DOES(s, 0);
    WAIT(s, 35);
    show(s, &over_ariel);
    WAIT(s, 25);
    ARIEL_DOES(s, 2);
    WAIT(s, 65);
    show_circle(s, &round_ariel);
    WAIT(s, 20);
    ARIEL_DOES(s, 3);
    WAIT(s, 60);
    ARIEL_DOES(s, 0);
    spoken(s, 8);

    show(s, &raziel_asks);
    WAIT(s, 4);
    SAY(s, 165);
    WAIT(s, 70);
    spoken(s, 8);
    show(s, &ariel_side);
    ARIEL_DOES(s, 6);
    WAIT(s, 4);
    SAY(s, 135);
    WAIT(s, 55);
    spoken(s, 8);
    show(s, &all_three);
    ARIEL_DOES(s, 5);
    WAIT(s, 4);
    SAY(s, 261);
    WAIT(s, 60);
    ARIEL_DOES(s, 0);
    WAIT(s, 35);
    stage_stand(s, STAGE_RAZIEL, RAZIEL_FAR);
    show(s, &from_above);
    ARIEL_DOES(s, 4);
    WAIT(s, 50);
    spoken(s, 12);

    stage_stand(s, STAGE_RAZIEL, RAZIEL_AT);
    show(s, &kain_below);
    GUARDS(s, 10);
    WAIT(s, 4);
    SAY(s, 355);
    WAIT(s, 65);
    ARIEL_DOES(s, 0);
    WAIT(s, 70);
    show(s, &past_kain);
    ARIEL_DOES(s, 5);
    WAIT(s, 65);
    ARIEL_DOES(s, 2);
    WAIT(s, 65);
    spoken(s, 8);

    show_circle(s, &round_kain);
    WAIT(s, 12);
    SAY(s, 422);
    WAIT(s, 178);
    show(s, &raziel_listens);
    ARIEL_DOES(s, 5);
    WAIT(s, 75);
    stage_stand(s, STAGE_RAZIEL, RAZIEL_FAR);        /* the circle starts beside his blade, and shows him only at its end */
    show_circle(s, &on_to_all);
    WAIT(s, 70);
    stage_stand(s, STAGE_RAZIEL, RAZIEL_AT);
    ARIEL_DOES(s, 0);
    WAIT(s, 80);
    spoken(s, 14);
    WORDS(s, CALL(EVENT_NO(KAIN3_BLOW)));
    ACTION(s);
}

static int blow_scene(Stage *s, Drm *vision, int light)
{
    /* the vision's camera, with Ariel's place for that of its marker 2 */
    long spot = find_intro(vision, "marker", 2);
    const Turn turn = { { g16(vision, spot + I_PLACE), g16(vision, spot + I_PLACE + 2), 0 }, { ariel_at[0], ariel_at[1], 2552 }, -989, 0 };
    const Setup camera = stage_setup_of(s, vision, 1, 2, &turn);
    const Part part[] =
    {
        { EVENT_ID_INSTANCE, "Ariel", 0, ARIEL, 0 }, { EVENT_ID_INSTANCE, "prthstr", 0, CLIPS_RAZIEL, 0 }, { EVENT_ID_INSTANCE, "comblst", 1, FLASH, 0 },
        { EVENT_ID_INSTANCE, "campath", 1, (short)camera.eye, 0 }, { EVENT_ID_INSTANCE, "campath", 2, (short)camera.target, 0 }
    };
    /* her arms go up sooner than there, or the flash comes first */
    static const short arms_soon[] = { TIMER(14) }, arms_up[] = { TIMER(36) }, flash_sounds[] = { SOUNDS_START(0), SOUNDS_START(2) };
    static const Piece piece[] =
    {
        { NO_OWN, 19, ATTR_SMOOTH, 34, ATTR_PLAY },             /* the camera, and the blow */
        { OWN(arms_soon), 36, ATTR_ANIMATION, 39, ATTR_PLAY },
        { OWN(arms_up), 42, ATTR_STARTEFFECT, 42, ATTR_STARTEFFECT },
        { OWN(flash_sounds), 45, ATTR_ENABLEABILITY, 46, ATTR_ENABLEABILITY },
        { NO_OWN, 48, ATTR_SHAKE, 62, ATTR_TIMER }              /* she is gone, and he looks at the blade */
    };

    if ((spot == 0) || s->d->bad)
    {
        return 0;
    }

    /* the camera starts beside Kain, so he is hidden in this shot */
    stage_event(s, KAIN3_BLOW);
    WORDS(s, GONE(KAIN));
    stage_clip(s, ARIEL, ARIEL, 5, 10, ATTR_PLAYLOOP);
    RAZIEL_DOES(s, 1, 0, ATTR_PLAYLOOP);
    stage_pieces(s, vision, -1, 0, part, COUNT(part), piece, COUNT(piece));

    WORDS(s, SHOW(KAIN), LIGHT(light));
    stage_stand(s, STAGE_RAZIEL, RAZIEL_GUARD);
    GUARDS(s, 0);
    show(s, &kain_mocks);
    WAIT(s, 20);
    SAY(s, 181);
    WAIT(s, 75);
    spoken(s, 8);
    show(s, &raziel_answers);
    WAIT(s, 4);
    SAY(s, 216);
    WAIT(s, 100);
    spoken(s, 8);
    show(s, &kain_agrees);
    WAIT(s, 5);
    SAY(s, 73);
    WAIT(s, 36);
    spoken(s, 14);
    WORDS(s, CALL(EVENT_NO(KAIN3_DEATH)));
    ACTION(s);

    return 1;
}

/* A clip of his own at another speed, which stays for all later ones. Only .SET takes a speed (EVENT.c), and it stops
 * the clip, which has to start again after it */
static void at_speed(Stage *s, int clip, int speed, int blend)
{
    WORDS(s, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(clip), SET, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_FRAME), NUM(0), SET,
        PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_SPEED), NUM(speed), SET, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_SET), END);
    stage_clip(s, STAGE_RAZIEL, 0, clip, blend, ATTR_PLAYLOOP);
}

static void death_scene(Stage *s)
{
    int i, now = 114;

    stage_event(s, KAIN3_DEATH);
    show(s, &comes_nearer);
    WAIT(s, 12);
    at_speed(s, STEP, SLOW, 5);
    WAIT(s, 44);
    at_speed(s, ON_GUARD, 4096, 8);
    WAIT(s, 20);
    stage_stand(s, STAGE_RAZIEL, RAZIEL_NEAR);
    GUARDS(s, 0);
    show(s, &kain_sinks);
    WAIT(s, 20);
    stage_clip(s, KAIN, CLIPS_KAIN, 5, 10, ATTR_PLAYLOOP);
    WAIT(s, 48);

    stage_stand(s, KAIN, KAIN_AT);         /* that clip steps back */
    KAIN3_WOUNDED(s, 1);
    RAZIEL_DOES(s, 0, 12, ATTR_PLAY);
    show(s, &blow_low);
    WAIT(s, 18);
    show(s, &blow_high);
    WAIT(s, 15);
    show(s, &blow_falls);
    WAIT(s, 5);
    WORDS(s, SOUNDS_START(0), SOUNDS_START(2), SHAKES(20, 20));
    stage_clip(s, KAIN, KAIN, 17, 3, ATTR_PLAY);
    WAIT(s, 14);

    /* The souls start inside him, and he is hidden in their fire. His own fade has the sound of his teleport */
    for (i = 0; i < SOULS; i++)
    {
        WORDS(s, OBJ(SOUL + i), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(0), SET, EFFECT(SOUL + i, (i == 0) ? 2 : 4), EFFECT(SOUL + i, (i == 0) ? 3 : 5));
    }

    WAIT(s, 4);

    for (i = 0; i < SOULS; i++)
    {
        WORDS(s, SHOW(SOUL + i));
    }

    WAIT(s, 6);
    KAIN3_WOUNDED(s, 8);
    WAIT(s, 10);

    for (i = 0; i < SOULS; i++)
    {
        WORDS(s, OBJ(SOUL + i), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(arrives(i)), SET);
    }

    WORDS(s, SOUNDS_START(3), SOUNDS_START(1), TIMER(24), GONE(KAIN));
    show(s, &souls_circle);
    WAIT(s, 16);
    RAZIEL_DOES(s, 7, 20, ATTR_PLAY);
    WAIT(s, 74);
    show(s, &souls_come);

    for (i = SOULS - 1; i >= 0; i--)
    {
        WORDS(s, TIMER(arrives(i) - now), GONE(SOUL + i));
        now = arrives(i);

        if (i == 0)
        {
            WORDS(s, EFFECT(BURST, 1), SOUNDS_START(2), SHAKES(16, 20));
        }
        else
        {
            WORDS(s, SOUNDS_START(0), SHAKES(6, 20));
        }
    }

    WORDS(s, PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(9), SET, SOUND(SOUNDS, 1, ATTR_STOP), END, TIMER(6));
    show_circle(s, &new_blade);
    WAIT(s, 40);
    SAY(s, 377);
    WAIT(s, 50);
    show_circle(s, &his_line);
    RAZIEL_DOES(s, 1, 40, ATTR_PLAYLOOP);
    WAIT(s, 135);
    stage_stand(s, STAGE_RAZIEL, RAZIEL_END);
    show(s, &last_picture);
    WAIT(s, 95);
    spoken(s, 50);
    WORDS(s, LIGHT(0), OBJ(KAIN), ATTR(ATTR_DESTROY), NUM(1), SET, BECOMES(FIGHT_STATE, FIGHT_WON));
    props(s, ATTR_UNHIDE);
    WORDS(s, FREES_RAZIEL);
    ACTION(s);
}

/* The room's three lights come from +x, +y and -y, so a face that looks from the throne into the room is dark. One more
 * light group has the first of them from -x: its number, or -1 */
static int arena_light(Drm *d)
{
    long lights = ptr(d, L_LIGHTS), groups = g32(d, lights + FIELD(LightList, numLightGroups)), list;

    if ((lights == 0) || (groups < 1) || (groups > (d->size - ptr(d, lights + FIELD(LightList, lightGroupList))) / LIGHT_SIZE) ||
        ((list = move_to_end(d, lights + FIELD(LightList, lightGroupList), groups * LIGHT_SIZE, (groups + 1) * LIGHT_SIZE)) == 0))
    {
        return -1;
    }

    memcpy(d->body + list + groups * LIGHT_SIZE, d->body + list, LIGHT_SIZE);
    p16(d, list + groups * LIGHT_SIZE, -g16(d, list));
    p32(d, lights + FIELD(LightList, numLightGroups), groups + 1);

    return (int)groups;
}

int kain3_scene(Stage *s, const Kain3Sources *from)
{
    static const char *const name[] = { "Ariel", "cronhstk", "prthstr", "comblst", "walsoul" };
    static const short below[3] = { 18838, -315, 1000 }, flash[3] = { 18838, -315, 3490 }, middle[3] = { MIDDLE, 0, GROUND };
    static const struct { int id; const short *at, *to; } marker[] =
    {
        { ARIEL_AT, ariel_at, raziel_at }, { KAIN_AT, kain_at, raziel_at }, { RAZIEL_AT, raziel_at, ariel_at },
        { RAZIEL_FAR, raziel_far, ariel_at }, { RAZIEL_GUARD, raziel_at, kain_at }, { RAZIEL_NEAR, raziel_near, kain_at }, { RAZIEL_END, raziel_near, middle }
    };
    int light = arena_light(s->d), i;

    for (i = 0; i < COUNT(name); i++)
    {
        add_object_name(s->d, name[i]);
    }

    p32(s->d, stage_put(s, ARIEL, "Ariel", 0, ariel_at, stage_turn(ariel_at, raziel_at)) + I_FLAGS, 0x80);      /* hidden */
    stage_put(s, CLIPS_KAIN, "cronhstk", 0, below, 0);
    stage_put(s, CLIPS_RAZIEL, "prthstr", 0, below, 0);
    stage_put(s, FLASH, "comblst", 1, flash, 0);
    stage_put(s, BURST, "comblst", 2, blade_at, 0);

    for (i = 0; i < SOULS; i++)
    {
        put_soul(s, i);
    }

    for (i = 0; i < COUNT(marker); i++)
    {
        stage_put(s, marker[i].id, "marker", 60 + i, marker[i].at, stage_turn(marker[i].at, marker[i].to));
    }

    if ((light < 0) || !add_sounds(s->d, SOUNDS, raziel_near, from->souls, reward_marker(from->souls), from->bank, from->soulSounds))
    {
        return 0;
    }

    ariel_scene(s, light);

    if (!blow_scene(s, from->vision, light))
    {
        return 0;
    }

    death_scene(s);

    return !s->d->bad;
}
