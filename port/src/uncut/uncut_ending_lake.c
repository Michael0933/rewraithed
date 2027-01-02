/*
 * -uncut: the Lake of the Dead in the original ending (uncut_ending.h). Raziel glides in, lands on the platform across from
 * the one of his execution, and walks to its edge. The souls of the vampires come over the cliffs and fall into the vortex.
 * The Elder God speaks (voice 459), and the picture is black when his last word ends.
 *
 *  - Raziel stands still from the first soul on.
 *  - A soul takes about 20 of the game's sprites, and a hidden one takes none. So the script shows a soul only while a camera
 *    sees it. It hides the soul when that is out of the picture or deep in the vortex. With more_sprites (uncut_ending_play.c)
 *    there is enough for 25.
 *  - The room is a copy of the disc's cliff1, with a far fog and without its doorways and enemies.
 *
 * Called from uncut_ending.c.
 */
#include <math.h>

#include "Libs/SDK.h"

#include "uncut_ending.h"
#include "uncut_link.h"

/* the ticks at which each shot starts, 30 a second */
enum { GLIDES = 0, TO_THE_EDGE = 150, SOULS_COME = 250, HIS_FACE = 430, VORTEX = 610, FACE_AGAIN = 850, FROM_ABOVE = 920, LAKE_END = 1030 };

#define LINE_STARTS     (SOULS_COME + 2)
#define DONE_WELL       (LINE_STARTS + 672)     /* "You have done well" */
#define LAST_WORD_ENDS  (LINE_STARTS + 777)

/* --- the souls --- */

#define SOULS           38
#define DEGREES         0.01745329

/* The way from the cliffs into the vortex, for a soul at 0 degrees. A place has the ticks to the next one, its distance from the
 * middle, its height, and the degrees round the middle */
static const struct { short ticks, far, z, turn; } way[] =
{
    { 50, 8200, 4300, 0 }, { 50, 6200, 3900, 14 }, { 50, 4600, 3300, 42 }, { 45, 3400, 2400, 90 },
    { 40, 2500, 400, 150 }, { 35, 1900, -2600, 220 }, { 30, 1200, -5600, 300 }, { 0, 250, -8500, 380 }
};
#define WAY_TICKS       300

/* where each one starts, how far its way is from the middle in percent, and how much higher it starts */
static const struct { short degrees, percent, higher; } soul[SOULS] =
{
    { 353, 108, 261 }, { 61, 111, -249 }, { 141, 88, 239 }, { 207, 91, -331 }, { 266, 96, 326 }, { 328, 112, 417 }, { 30, 105, -235 }, { 104, 94, 160 },
    { 162, 102, -335 }, { 236, 103, -27 }, { 300, 103, -343 }, { 15, 90, 390 }, { 70, 103, -264 }, { 141, 102, 97 }, { 207, 93, -207 }, { 279, 110, -337 },
    { 333, 109, 228 }, { 48, 93, 412 }, { 105, 103, 101 }, { 180, 93, 437 }, { 247, 89, 277 }, { 311, 103, 426 }, { 20, 101, 365 }, { 77, 110, -186 },
    { 147, 103, 94 }, { 209, 106, -171 }, { 277, 106, -349 }, { 343, 106, 365 }, { 58, 91, -333 }, { 121, 90, 117 }, { 191, 106, -333 }, { 252, 91, 408 },
    { 326, 94, 232 }, { 24, 94, -286 }, { 88, 108, -230 }, { 169, 100, 226 }, { 228, 97, 343 }, { 288, 111, 103 }
};

/* In tick `at` soul `who` is shown, at `frame` of its way. In tick `gone` it is hidden. In the order of `at` */
static const struct { short at, who, frame, gone; } seen[] =
{
    { 238, 0, 54, 366 }, { 238, 6, 27, 356 }, { 238, 11, 18, 392 }, { 238, 17, 0, 360 }, { 238, 22, 9, 386 }, { 238, 27, 63, 364 }, { 238, 28, 9, 344 },
    { 238, 32, 90, 349 }, { 238, 33, 18, 379 }, { 239, 5, 90, 346 }, { 247, 16, 81, 361 }, { 256, 37, 117, 353 }, { 265, 15, 126, 356 }, { 274, 26, 126, 365 },
    { 283, 21, 99, 390 }, { 292, 20, 144, 372 }, { 301, 10, 108, 403 }, { 310, 4, 135, 395 }, { 316, 9, 153, 391 }, { 325, 36, 162, 392 }, { 334, 14, 171, 395 },
    { 343, 1, 0, 424 }, { 349, 31, 144, 428 }, { 355, 25, 171, 419 }, { 358, 12, 0, 418 }, { 361, 30, 189, 409 }, { 364, 3, 171, 425 }, { 367, 19, 198, 402 },
    { 370, 28, 0, 430 }, { 373, 5, 90, 436 }, { 376, 35, 207, 401 }, { 379, 37, 126, 433 }, { 382, 6, 0, 466 }, { 385, 32, 90, 453 }, { 388, 17, 0, 430 },
    { 391, 16, 81, 461 }, { 394, 26, 126, 451 }, { 397, 0, 54, 474 }, { 400, 27, 72, 468 }, { 403, 15, 126, 460 }, { 406, 33, 0, 513 }, { 412, 22, 0, 525 },
    { 418, 11, 9, 526 }, { 418, 21, 144, 443 }, { 429, 10, 126, 478 }, { 457, 17, 0, 530 }, { 460, 37, 135, 507 }, { 463, 5, 90, 539 }, { 466, 28, 0, 518 },
    { 469, 21, 117, 527 }, { 472, 1, 0, 507 }, { 478, 26, 153, 509 }, { 487, 32, 108, 547 }, { 490, 15, 153, 521 }, { 493, 6, 0, 610 }, { 496, 27, 81, 575 },
    { 502, 16, 99, 570 }, { 505, 10, 135, 549 }, { 508, 12, 0, 548 }, { 520, 0, 72, 601 }, { 532, 23, 0, 564 }, { 535, 1, 0, 610 }, { 538, 37, 153, 570 },
    { 541, 33, 0, 610 }, { 544, 28, 0, 610 }, { 553, 22, 27, 610 }, { 556, 17, 0, 610 }, { 559, 11, 54, 610 }, { 562, 21, 135, 606 }, { 574, 32, 126, 610 },
    { 577, 12, 0, 610 }, { 580, 5, 126, 610 }, { 583, 10, 153, 610 }, { 592, 23, 0, 610 }, { 598, 2, 225, 661 }, { 598, 3, 234, 652 }, { 598, 4, 225, 661 },
    { 598, 7, 234, 652 }, { 598, 8, 225, 661 }, { 598, 9, 234, 652 }, { 598, 14, 234, 652 }, { 598, 16, 225, 661 }, { 598, 18, 225, 661 }, { 598, 19, 225, 661 },
    { 598, 31, 225, 661 }, { 613, 15, 216, 685 }, { 616, 25, 216, 688 }, { 619, 24, 216, 691 }, { 622, 35, 216, 694 }, { 625, 30, 216, 697 }, { 628, 20, 207, 709 },
    { 631, 34, 216, 703 }, { 634, 21, 216, 706 }, { 637, 12, 216, 709 }, { 640, 6, 216, 712 }, { 643, 10, 216, 715 }, { 646, 22, 216, 718 }, { 649, 36, 216, 721 },
    { 652, 32, 216, 724 }, { 658, 33, 216, 730 }, { 664, 28, 216, 736 }, { 667, 26, 216, 739 }, { 670, 37, 225, 733 }, { 673, 17, 216, 745 }, { 676, 1, 225, 739 },
    { 679, 5, 225, 742 }, { 682, 11, 216, 754 }, { 685, 9, 216, 757 }, { 688, 27, 225, 751 }, { 691, 3, 216, 763 }, { 697, 14, 216, 769 }, { 700, 29, 216, 772 },
    { 706, 31, 216, 778 }, { 709, 4, 216, 781 }, { 712, 2, 216, 784 }, { 715, 25, 225, 778 }, { 718, 15, 225, 781 }, { 721, 0, 225, 784 }, { 724, 13, 225, 787 },
    { 727, 24, 225, 790 }, { 730, 16, 225, 793 }, { 733, 23, 225, 796 }, { 736, 8, 225, 799 }, { 742, 21, 225, 805 }, { 745, 10, 225, 808 }, { 748, 12, 225, 811 },
    { 751, 7, 225, 814 }, { 754, 30, 225, 817 }, { 757, 36, 225, 820 }, { 760, 20, 216, 832 }, { 763, 33, 225, 826 }, { 766, 19, 225, 829 }, { 769, 32, 225, 832 },
    { 775, 6, 234, 829 }, { 778, 1, 234, 832 }, { 784, 9, 225, 847 }, { 787, 34, 234, 841 }, { 790, 28, 225, 850 }, { 793, 11, 225, 850 }, { 796, 22, 234, 850 },
    { 799, 18, 234, 850 }, { 802, 14, 225, 850 }, { 805, 29, 225, 850 }, { 808, 25, 234, 850 }, { 811, 31, 225, 850 }, { 814, 4, 225, 850 }, { 817, 2, 225, 850 },
    { 820, 24, 234, 850 }, { 823, 17, 234, 850 }, { 826, 13, 234, 850 }, { 829, 0, 234, 850 }, { 832, 37, 234, 850 }, { 835, 5, 234, 838 }, { 838, 16, 0, 920 },
    { 838, 27, 0, 919 }, { 840, 21, 72, 898 }, { 842, 26, 117, 899 }, { 845, 10, 99, 899 }, { 848, 15, 126, 895 }, { 853, 3, 171, 882 }, { 856, 36, 153, 900 },
    { 859, 20, 144, 906 }, { 865, 5, 0, 920 }, { 868, 32, 18, 920 }, { 874, 9, 144, 1030 }, { 877, 37, 90, 920 }, { 880, 25, 171, 997 }, { 883, 0, 0, 920 },
    { 886, 4, 126, 920 }, { 889, 14, 171, 1006 }, { 908, 1, 216, 980 }, { 908, 2, 207, 989 }, { 908, 3, 207, 989 }, { 908, 8, 207, 989 }, { 908, 11, 198, 998 },
    { 908, 13, 207, 989 }, { 908, 22, 207, 989 }, { 908, 29, 207, 989 }, { 908, 30, 216, 980 }, { 908, 31, 180, 1016 }, { 908, 33, 207, 989 }, { 912, 35, 207, 993 },
    { 916, 6, 207, 997 }, { 920, 28, 198, 1010 }, { 923, 15, 171, 1030 }, { 926, 21, 162, 1030 }, { 929, 36, 180, 1030 }, { 932, 24, 198, 1030 }, { 935, 26, 171, 1030 },
    { 938, 12, 207, 1030 }, { 944, 20, 171, 1030 }, { 947, 5, 171, 1030 }, { 992, 4, 162, 1030 }, { 995, 0, 171, 1030 }, { 998, 27, 162, 1030 }, { 1001, 16, 153, 1030 },
    { 1004, 10, 153, 1030 }, { 1007, 37, 162, 1030 }, { 1010, 19, 189, 1030 }, { 1013, 32, 144, 1030 }, { 1016, 33, 180, 1030 }
};

static void add_soul(Stage *s, int i)
{
    enum { HIDDEN = 128 };
    static const short middle[2] = { 1280, 30 };
    PathKey key[COUNT(way)];
    int k;

    for (k = 0; k < COUNT(way); k++)
    {
        const double a = (soul[i].degrees + way[k].turn) * DEGREES, far = way[k].far * soul[i].percent / 100.0;

        key[k].frames = way[k].ticks;
        key[k].at[0] = (short)(middle[0] + stage_round(far * cos(a)));
        key[k].at[1] = (short)(middle[1] + stage_round(far * sin(a)));
        key[k].at[2] = (short)(way[k].z + MAX(0, way[k].z) * soul[i].higher / way[0].z);
    }

    stage_way(s, ENDING_LAKE_ID + i, "walsoul", 1 + i, key, HIDDEN);
}

/* the souls that come or go from tick `from` to `to`. Each part is an action of its own, so they stay with the cuts */
static void add_part(Stage *s, int part, int from, int to)
{
    enum { GREEN = 8 };         /* an effect of walsoul */
    int now = from, t, i;

    /* One time for the whole scene: each start adds one more effect, and a hidden soul takes no sprites */
    for (i = 0; (part == 1) && (i < SOULS); i++)
    {
        WORDS(s, EFFECT(ENDING_LAKE_ID + i, GREEN));
    }

    for (t = from; t < to; t++)
    {
        for (i = 0; i < COUNT(seen); i++)
        {
            const int id = ENDING_LAKE_ID + seen[i].who;

            if (seen[i].gone == t)
            {
                stage_until(s, &now, t);
                WORDS(s, GONE(id));
            }
        }

        for (i = 0; i < COUNT(seen); i++)
        {
            const int id = ENDING_LAKE_ID + seen[i].who;

            if (seen[i].at == t)
            {
                stage_until(s, &now, t);
                WORDS(s, ON_PATH(id, ATTR_FRAME, seen[i].frame), SHOW(id), ON_PATH(id, ATTR_PLAYTO, WAY_TICKS));
            }
        }
    }

    ACTION_IF(s, IS(ENDING_PICTURE, part));
}

/* --- the scene --- */

enum { LANDS_ID = ENDING_LAKE_ID + SOULS, EDGE_ID, LOOK_1, LOOK_2, LOOK_3, CARRIER_ID };

/* His place at the end of his walk, in the middle of the ledge. What goes with him is written from there: his way, and the cameras
 * that follow him or show his face. Another place also changes what the other cameras see, and so the table `seen` */
#define HIM(x, y, z)    { 1975 + (x), 1265 + (y), z }

static const short edge[3] = HIM(0, 0, 1420);
static const StageMarker marker[] =
{
    { LANDS_ID, (const short[3])HIM(1046, 1138, 1395), edge }, { EDGE_ID, edge, (const short[3])HIM(-1046, -1138, 1420) },
    { LOOK_1, (const short[3])HIM(-1715, -1183, 2700), edge }, { LOOK_2, (const short[3])HIM(-1715, -1083, 2600), edge }, { LOOK_3, (const short[3])HIM(-1115, -783, 1950), edge }
};

/* he glides in over the camera */
static const PathKey glide[] = { { 30, HIM(4935, 5417, 4950) }, { 40, HIM(3435, 3767, 3650) }, { 30, HIM(2035, 2247, 2400) }, { 0, HIM(1046, 1138, 1395) } };
#define GLIDE_TICKS     100

/* the tick of each shot, and the two ends of the camera's way and of what it looks at */
static const struct { short at; PathKey eye[2], aim[2]; } shot[] =
{
    { GLIDES, { { 150, HIM(4685, 5317, 4300) }, { 0, HIM(3885, 4317, 3700) } }, { { 150, HIM(-515, -1083, 1300) }, { 0, HIM(-115, -583, 1000) } } },
    { TO_THE_EDGE, { { 100, HIM(-515, -1283, 1900) }, { 0, HIM(-1015, -1143, 1950) } }, { { 100, HIM(785, 817, 1720) }, { 0, HIM(55, 67, 1700) } } },
    { SOULS_COME, { { 180, { -2036, -2930, 3300 } }, { 0, { -1236, -2230, 4100 } } }, { { 180, { 2564, 1670, 2100 } }, { 0, { 2564, 1670, 2000 } } } },
    { HIS_FACE, { { 180, HIM(-605, -233, 1690) }, { 0, HIM(-335, -603, 1700) } }, { { 180, HIM(-5, 2, 1810) }, { 0, HIM(0, 0, 1830) } } },
    { VORTEX, { { 240, { 1264, 920, 1750 } }, { 0, { 1204, 880, 450 } } }, { { 240, { 1280, 30, -3000 } }, { 0, { 1280, 30, -4500 } } } },
    { FACE_AGAIN, { { 70, HIM(-795, 297, 1925) }, { 0, HIM(-415, 152, 1880) } }, { { 70, HIM(0, 0, 1820) }, { 0, HIM(0, 0, 1845) } } },
    { FROM_ABOVE, { { 110, { 2364, 1870, 4500 } }, { 0, { 2464, 1970, 5400 } } }, { { 110, { 1414, 920, -3000 } }, { 0, { 1414, 920, -3000 } } } }
};

#define PARTS_FROM      2       /* the first shot with souls */
#define PART_LEAD       12      /* a part starts so long before its shot */

static void add_story(Stage *s)
{
    enum { VOICE_LINE = 459, VOICE_WAITS = 4 };     /* a voice starts so many frames late */
    enum { STANDS = 0, LANDS = 3, GLIDE = 18, RISES = 38, WALKS = 8 };     /* his clips, and how long before the cut he sets off */
    enum { FIRST_BANNER = 1347, LAST_BANNER = 1350 };       /* the disc's four, which move in the wind */
    enum { ROLL = 20 };         /* degrees, as in the disc's look into the vortex */
    int now = 0, k;

    /* He is in the air. With SETACTION as in HOLDS_HIM he would be free, and fall */
    WORDS(s, BECOMES(ENDING_STATE, 1), BECOMES(ENDING_PICTURE, 0), PLAYER, ATTR(ATTR_STOPCONTROL), END);
    stage_fog_back(s);          /* beside the bridge it had that one's near fog, which would only go away slowly */

    for (k = FIRST_BANNER; k <= LAST_BANNER; k++)
    {
        WORDS(s, ANIMATION(k, 0, ATTR_PLAYLOOP));
    }

    stage_stand(s, STAGE_RAZIEL, LANDS_ID);
    WORDS(s, ON_PATH(CARRIER_ID, ATTR_FRAME, 0), DESTROYS(CARRIER_ID, ENDING_CARRIES), ON_PATH(CARRIER_ID, ATTR_PLAYTO, GLIDE_TICKS), RAZIEL_ASKS(ENDING_COMES));
    stage_clip(s, STAGE_RAZIEL, 0, GLIDE, 0, ATTR_PLAYLOOP);
    stage_shot(s, shot[0].eye, shot[0].aim);
    WORDS(s, GAME, ATTR(ATTR_SCREENWIPE), 10, 12, END);
    stage_until(s, &now, 98);
    stage_clip(s, STAGE_RAZIEL, 0, LANDS, 3, ATTR_PLAY);
    stage_until(s, &now, GLIDE_TICKS);
    WORDS(s, RAZIEL_ASKS(ENDING_LETS_GO));
    stage_until(s, &now, 107);
    stage_clip(s, STAGE_RAZIEL, 0, RISES, 3, ATTR_PLAY);
    stage_until(s, &now, 113);
    stage_clip(s, STAGE_RAZIEL, 0, STANDS, 10, ATTR_PLAYLOOP);
    stage_until(s, &now, TO_THE_EDGE - WALKS);
    WORDS(s, WALKS_TO(EDGE_ID));

    for (k = 1; k < COUNT(shot); k++)
    {
        if (k >= PARTS_FROM)
        {
            stage_until(s, &now, shot[k].at - PART_LEAD);
            WORDS(s, BECOMES(ENDING_PICTURE, 1 + k - PARTS_FROM), TIMER(1), BECOMES(ENDING_PICTURE, 0));
            now++;
        }

        if (shot[k].at == SOULS_COME)
        {
            stage_until(s, &now, LINE_STARTS - VOICE_WAITS);
            WORDS(s, BECOMES(ENDING_LINE, 1));
        }

        stage_until(s, &now, shot[k].at);
        stage_shot(s, shot[k].eye, shot[k].aim);

        if (shot[k].at == VORTEX)
        {
            WORDS(s, CAMERA(ATTR_ROLL), NUM(ROLL), SET, CAMERA(ATTR_MOVETOROLL), FACE_AGAIN - VORTEX, NUM(-ROLL), SET);
        }
        else if (shot[k].at == FACE_AGAIN)
        {
            WORDS(s, CAMERA(ATTR_ROLL), NUM(0), SET);
        }
        else if (shot[k].at == SOULS_COME)
        {
            stage_until(s, &now, SOULS_COME + 30);
            WORDS(s, LOOKS_AT(LOOK_1));
        }
        else if (shot[k].at == HIS_FACE)
        {
            WORDS(s, LOOKS_AT(LOOK_2));
            stage_until(s, &now, HIS_FACE + 80);
            WORDS(s, LOOKS_AT(LOOK_3));
        }
    }

    stage_until(s, &now, DONE_WELL);
    WORDS(s, GAME, ATTR(ATTR_SCREENWIPE), 10, DONE_WELL - LAST_WORD_ENDS, END);
    stage_until(s, &now, LAKE_END + 15);
    WORDS(s, GAME, ATTR(ATTR_ENDGAMENOW), NUM(1), SET, TIMER(100));       /* the verse, then the credits */
    ACTION_IF(s, IS(ENDING_STATE, 0), HE_IS_HERE);

    /* its own action: a script stands still until its line starts */
    WORDS(s, BECOMES(ENDING_LINE, 2), VOICE(VOICE_LINE));
    ACTION_IF(s, IS(ENDING_LINE, 1));
}

/* The way behind him ends in the dark. Without the next room one would see the sky in its doorway. The rock there is a little behind
 * the doorway and wider, so that no light comes past it. 1, or 0 */
static int darken_doorway(Drm *d)
{
    static const short corner[5][3] =
    {
        { 9071, 9887, 2603 }, { 9070, 9990, 1290 }, { 10390, 8770, 1290 }, { 10390, 8770, 2640 }, { 9070, 9990, 2640 }
    };
    static const Quad rock = { { 1, 2, 3, 4 }, 336, 128 };
    static const int dark[6] = { 30, 30, 30, 3, 3, 3 };
    const long had = g32(d, T(d) + T_NUMVERTICES);
    long v;

    if (!add_quads(d, corner, COUNT(corner), &rock, 1))
    {
        return 0;
    }

    for (v = had; v < g32(d, T(d) + T_NUMVERTICES); v++)
    {
        put_light(d, v, dark);
    }

    return 1;
}

int ending_lake(Drm *d)
{
    Stage s;
    int i;

    if (!darken_doorway(d))
    {
        return 0;
    }

    add_object_name(d, "walsoul");
    stage_open(&s, d, SOULS + COUNT(marker) + 1 + 2 * COUNT(shot), ENDING_LAKE_CAMERA, 200);
    s.soft = 1;

    for (i = 0; i < SOULS; i++)
    {
        add_soul(&s, i);
    }

    stage_markers(&s, 200, marker, COUNT(marker));
    stage_way(&s, CARRIER_ID, ENDING_CARRIER, 99, glide, 0);
    p16(d, intro_of(d, CARRIER_ID) + I_TURN, stage_turn(glide[COUNT(glide) - 1].at, edge));
    stage_event(&s, ENDING_EVENT);
    add_story(&s);

    for (i = PARTS_FROM; i < COUNT(shot); i++)
    {
        add_part(&s, 1 + i - PARTS_FROM, shot[i].at - PART_LEAD, (i + 1 < COUNT(shot)) ? shot[i + 1].at - PART_LEAD : LAKE_END);
    }

    return stage_close(&s);
}
