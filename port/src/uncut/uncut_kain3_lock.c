/*
 * -uncut: the door of the hall retreat7 is a lock for the six elemental Reavers. Six lights burn round its
 * emblem, in the order of the pause menu, clockwise from Sunlight at one o'clock. A light whose Reaver Raziel has flies
 * to its bowl in one of the niches, and burns there for good. After the sixth the door lifts.
 *
 *  - The first time they fly after Kain has vanished (uncut_kain3_hall.c). Later the scene starts when Raziel comes
 *    into the hall with a new Reaver.
 *  - One light: the camera goes with it. Two or more: a still picture from above, with a wider lens.
 *  - A save can have the door open from before. Then all six are in their bowls.
 *
 * No build of the game has this. The sounds are of the disc's pillars1 and nighta4.
 *
 * Called from uncut_kain3.c. uncut_kain3_lights.c has the flames and the lens.
 */
#define _USE_MATH_DEFINES       /* M_PI, with Visual Studio */
#include <math.h>
#include <string.h>

#include "uncut_kain3.h"
#include "uncut_lair_retreat.h"

#define LIGHTS          KAIN3_LIGHTS

/* UniqueIDs */
enum { LIGHT = KAIN3_LIGHT_ID, BOWL_SOUND = LIGHT + LIGHTS, LOOSE_SOUND = BOWL_SOUND + LIGHTS, FLIGHT_SOUND, HALL_MIDDLE, CAMERAS };
#define PATHS           16              /* 8 cuts have a camera and a target each */

/* the scenes. Of the last ones there is one for each light */
enum { SHOW_NONE = -10, SHOW_SOME = -11, SHOW_ONE = -20 };
#define STATE(i)        VARIABLE(EVENT_NO(KAIN3_LIGHT_EVENT + (i) / 3), (i) % 3)
#define PHASE           KAIN3_LOCK_PHASE
#define FLYING          VARIABLE(EVENT_NO(KAIN3_LOCK_EVENT), 1)     /* ONE + i for each light i that goes. So under TWO it is one */
#define WIDE            VARIABLE(EVENT_NO(KAIN3_LOCK_EVENT), KAIN3_WIDE)
enum { REST, COUNTS = KAIN3_LOCK_COUNTS, CHOOSES, PLAYS, LOOSE, FLIES, LANDED, ENDS };
#define ONE             16
#define TWO             (2 * ONE)
#define IS_NEW(i)       HAS_ABILITY(KAIN3_SUNLIGHT + (i)), IS(STATE(i), KAIN3_ON_DOOR)
#define ALL_LIGHTS(is)  is(0), is(1), is(2), is(3), is(4), is(5)
#define NOT_FLYING(i)   STATE(i), NUM(KAIN3_FLIES), NOT_EQUAL
#define IN_BOWL(i)      IS(STATE(i), KAIN3_IN_BOWL)

#define LEAVES          42              /* ticks from the first step until a light leaves the door */
#define WAY_KEYS        9
static const PathKey way[LIGHTS][WAY_KEYS] =
{
    {
        { 22, { 7603, -60, 1504 } }, { 20, { 7596, -46, 1495 } }, { 13, { 7518, 25, 1504 } }, { 13, { 6627, 229, 1788 } },
        { 14, { 5709, -159, 1781 } }, { 13, { 4897, -719, 1612 } }, { 13, { 4168, -1333, 1307 } }, { 18, { 3536, -1934, 820 } },
        { 0, { 3536, -1934, 330 } }
    },
    {
        { 22, { 7515, -148, 1287 } }, { 20, { 7511, -131, 1287 } }, { 16, { 7430, -63, 1287 } }, { 16, { 6357, 419, 1594 } },
        { 15, { 5137, 572, 1664 } }, { 16, { 3907, 545, 1587 } }, { 16, { 2715, 347, 1348 } }, { 18, { 1726, -124, 820 } },
        { 0, { 1726, -124, 330 } }
    },
    {
        { 22, { 7603, -60, 1070 } }, { 20, { 7596, -46, 1079 } }, { 19, { 7518, 25, 1070 } }, { 20, { 6361, 926, 1414 } },
        { 19, { 5114, 1774, 1530 } }, { 20, { 3854, 2611, 1513 } }, { 19, { 2611, 3454, 1340 } }, { 18, { 1500, 4316, 820 } },
        { 0, { 1500, 4316, 330 } }
    },
    {
        { 22, { 7780, 117, 1070 } }, { 20, { 7766, 124, 1079 } }, { 19, { 7695, 202, 1070 } }, { 20, { 6781, 1344, 1414 } },
        { 19, { 5911, 2570, 1530 } }, { 20, { 5050, 3808, 1513 } }, { 19, { 4184, 5030, 1339 } }, { 18, { 3310, 6126, 820 } },
        { 0, { 3310, 6126, 330 } }
    },
    {
        { 22, { 7868, 205, 1287 } }, { 20, { 7851, 209, 1287 } }, { 16, { 7783, 290, 1287 } }, { 15, { 7291, 1340, 1592 } },
        { 16, { 7114, 2538, 1664 } }, { 15, { 7116, 3750, 1588 } }, { 16, { 7293, 4925, 1347 } }, { 18, { 7752, 5899, 820 } },
        { 0, { 7752, 5899, 330 } }
    },
    {
        { 22, { 7780, 117, 1504 } }, { 20, { 7766, 124, 1495 } }, { 13, { 7695, 202, 1504 } }, { 13, { 7478, 1085, 1516 } },
        { 14, { 7830, 1952, 1368 } }, { 13, { 8349, 2723, 1166 } }, { 13, { 8938, 3431, 927 } }, { 18, { 9562, 4089, 640 } },
        { 0, { 9562, 4089, 330 } }
    }
};
#define LANDS_AT(i)     way[i][WAY_KEYS - 1].at

/* The sound markers, and which of their sounds: stone breaks (pillars1), something rushes by, and the flames start (nighta4) */
#define LOOSE_SOUNDS    4943
#define FLIGHT_SOUNDS   4371
#define BURN_SOUNDS     4335

/* The camera for one light. It has a key each 16 ticks, and goes to a place from which it sees the door and the bowl. It looks a
 * little before the light. The last place of each row is for the rest of the time. */
#define KEY_TICKS       16
#define EYES            7
#define LOOKS           12
static const short eye_of[LIGHTS][EYES][3] =
{
    {
        { 7013, 1091, 1424 }, { 7066, 1258, 1474 }, { 7267, 1886, 1662 }, { 7549, 2768, 1927 }, { 7840, 3679, 2200 }, { 8068, 4392, 2414 },
        { 8160, 4680, 2500 }
    },
    {
        { 7021, 1087, 1432 }, { 7079, 1255, 1487 }, { 7296, 1883, 1691 }, { 7600, 2767, 1978 }, { 7915, 3678, 2275 }, { 8161, 4392, 2506 },
        { 8260, 4680, 2600 }
    },
    {
        { 7021, 1087, 1432 }, { 7079, 1255, 1487 }, { 7296, 1883, 1691 }, { 7600, 2767, 1978 }, { 7915, 3678, 2275 }, { 8161, 4392, 2506 },
        { 8260, 4680, 2600 }
    },
    {
        { 6544, 604, 1452 }, { 6424, 552, 1500 }, { 5972, 355, 1684 }, { 5336, 79, 1942 }, { 4680, -207, 2208 }, { 4167, -430, 2416 },
        { 3960, -520, 2500 }
    },
    {
        { 6544, 604, 1452 }, { 6424, 552, 1500 }, { 5972, 355, 1684 }, { 5336, 79, 1942 }, { 4680, -207, 2208 }, { 4167, -430, 2416 },
        { 3960, -520, 2500 }
    },
    {
        { 6543, 601, 1448 }, { 6432, 549, 1492 }, { 6016, 353, 1659 }, { 5429, 77, 1893 }, { 4824, -207, 2134 }, { 4351, -430, 2324 },
        { 4160, -520, 2400 }
    }
};
static const short look_of[LIGHTS][LOOKS][3] =
{
    {
        { 8520, -1484, 1113 }, { 8480, -1366, 1133 }, { 8117, -971, 1319 }, { 7717, -204, 1556 }, { 7078, 794, 1890 }, { 6707, 1742, 2062 },
        { 6598, 2157, 2061 }, { 6505, 2242, 1938 }, { 6491, 2283, 1815 }, { 6491, 2291, 1790 }, { 6491, 2292, 1786 }, { 6491, 2292, 1785 }
    },
    {
        { 8517, -1492, 1101 }, { 8477, -1375, 1123 }, { 8091, -964, 1179 }, { 7622, -164, 1336 }, { 7019, 872, 1707 }, { 6482, 1959, 1992 },
        { 6185, 2573, 2096 }, { 5980, 2804, 2068 }, { 5916, 2917, 1971 }, { 5918, 2952, 1874 }, { 5919, 2958, 1858 }, { 5919, 2958, 1855 }
    },
    {
        { 8517, -1492, 1101 }, { 8477, -1375, 1123 }, { 8100, -934, 1045 }, { 7714, -95, 1086 }, { 7130, 907, 1435 }, { 6536, 1988, 1742 },
        { 5970, 2876, 1892 }, { 5592, 3479, 1938 }, { 5417, 3987, 1941 }, { 5367, 4389, 1860 }, { 5390, 4505, 1746 }, { 5395, 4523, 1723 }
    },
    {
        { 9117, -893, 1077 }, { 9036, -867, 1094 }, { 8756, -523, 992 }, { 8174, 10, 970 }, { 7410, 620, 1277 }, { 6527, 1228, 1589 },
        { 5698, 1813, 1766 }, { 4886, 2257, 1844 }, { 4189, 2403, 1863 }, { 3799, 2390, 1788 }, { 3698, 2352, 1674 }, { 3683, 2344, 1651 }
    },
    {
        { 9117, -893, 1077 }, { 9036, -867, 1094 }, { 8785, -532, 1139 }, { 8256, 89, 1252 }, { 7468, 723, 1600 }, { 6535, 1334, 1883 },
        { 5828, 1771, 1985 }, { 5562, 1957, 1954 }, { 5467, 1990, 1847 }, { 5440, 1979, 1749 }, { 5436, 1977, 1733 }, { 5435, 1976, 1730 }
    },
    {
        { 9120, -891, 1081 }, { 9047, -868, 1096 }, { 8848, -552, 1260 }, { 8397, 7, 1458 }, { 7645, 648, 1573 }, { 6808, 1170, 1687 },
        { 6461, 1281, 1722 }, { 6396, 1350, 1689 }, { 6369, 1359, 1634 }, { 6367, 1362, 1632 }, { 6366, 1362, 1632 }, { 6366, 1362, 1632 }
    }
};
#define BEFORE          14              /* ticks that the picture stands before the light comes loose, */
#define AFTER           70              /* and the most after it has landed */

/* the door, slowly nearer */
static const PathKey door_eye[] = { { 130, { 6916, 795, 1245 } }, { 0, { 7143, 526, 1275 } } }, door_look[] = STILL(7687, -61, 1285);

/* --- the bowls --- */

#define RINGS           10
#define SIDES           10
static const struct { short reach, height; } ring[RINGS] =
{
    { 150, 0 }, { 150, 40 }, { 85, 90 }, { 70, 200 }, { 120, 270 }, { 215, 330 }, { 225, 390 }, { 190, 390 }, { 130, 320 }, { 5, 300 }
};
static const short hall_middle[3] = { 5560, 2480, 60 };
#define STONE           112, 63, 63     /* the picture of the hall's floor in its block, and its lines */

/* A bowl joins the room's own terrain group: a save has a record of fixed size for the others. 1, or 0 */
static int add_bowl(Drm *d, const short at[3])
{
    const long first = g32(d, T(d) + T_NUMVERTICES), faces = g32(d, T(d) + T_NUMFACES);
    const double front = atan2(hall_middle[1] - at[1], hall_middle[0] - at[0]);
    const short box[2][3] = { { (short)(at[0] - 230), (short)(at[1] - 230), 0 }, { (short)(at[0] + 230), (short)(at[1] + 230), 390 } };
    short corner[1 + RINGS * SIDES][3];
    Quad quad[(RINGS - 1) * SIDES] = { 0 };
    int i, k;

    for (k = 0; k < 3; k++)
    {
        corner[0][k] = (short)g16(d, ptr(d, T(d) + T_VERTICES) + k * 2);        /* add_quads starts at a corner that the room has */
    }

    for (i = 0; i < RINGS * SIDES; i++)
    {
        const double way = front + 2 * M_PI * (i % SIDES) / SIDES;

        corner[1 + i][0] = (short)stage_round(at[0] + ring[i / SIDES].reach * cos(way));
        corner[1 + i][1] = (short)stage_round(at[1] + ring[i / SIDES].reach * sin(way));
        corner[1 + i][2] = ring[i / SIDES].height;
    }

    for (i = 0; i < COUNT(quad); i++)
    {
        const int a = 1 + i, b = 1 + i / SIDES * SIDES + (i + 1) % SIDES;
        const Quad q = { { (unsigned char)a, (unsigned char)b, (unsigned char)(b + SIDES), (unsigned char)(a + SIDES) }, STONE };

        quad[i] = q;
    }

    if (!add_quads(d, corner, COUNT(corner), quad, COUNT(quad)) || (g32(d, T(d) + T_NUMVERTICES) != first + RINGS * SIDES))
    {
        return 0;
    }

    light_new(d, first, faces);

    for (i = 0; i < RINGS * SIDES; i++)         /* brighter on the side of the hall. The spectral light is that of the niche */
    {
        int light[6];

        get_light(d, first + i, light);

        for (k = 0; k < 3; k++)
        {
            light[k] = stage_round(44 + 22 * cos(2 * M_PI * (i % SIDES) / SIDES));
        }

        put_light(d, first + i, light);
    }

    /* else the floor and the wall of the niche cover it */
    return push_faces(d, 0, box, -3) >= 2 * COUNT(quad);
}

/* --- the scripts --- */

static int way_ticks(int i)
{
    int ticks = 0, k;

    for (k = 0; k < WAY_KEYS; k++)
    {
        ticks += way[i][k].frames;
    }

    return ticks;
}

/* a light's own part of the scripts */
static void add_light(Stage *s, int i)
{
    const int ticks = way_ticks(i);

    stage_event(s, KAIN3_LIGHT_EVENT + i / 3);

    /* The object would go along its path by itself. A save in the middle of a flight has the light on the door again */
    WORDS(s, BECOMES(STATE(i), KAIN3_ON_DOOR), OBJ(LIGHT + i), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(0), SET);
    ACTION_IF(s, ROOM_LOADED, IS_LESS(STATE(i), KAIN3_IN_BOWL));
    WORDS(s, OBJ(LIGHT + i), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(ticks), SET);
    ACTION_IF(s, ROOM_LOADED, IN_BOWL(i));

    WORDS(s, BECOMES(STATE(i), KAIN3_FLIES), TIMER(1 + i * 5), SOUND(LOOSE_SOUND, 0, ATTR_START), END,
        OBJ(LIGHT + i), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(ticks), SET, TIMER(LEAVES), SOUND(FLIGHT_SOUND, 1, ATTR_START), END,
        TIMER(ticks - LEAVES), BECOMES(STATE(i), KAIN3_IN_BOWL), SOUND(BOWL_SOUND + i, 2, ATTR_START), END);
    ACTION_IF(s, IS(PHASE, LOOSE), IS_NEW(i));
}

/* `places` of `at`, a key each 16 ticks, and then the last one until `ticks` are over */
static int put_keys(Stage *s, const short (*at)[3], int places, int ticks)
{
    PathKey key[PATH_KEYS + 1];
    int n;

    for (n = 0; ; n++)
    {
        memcpy(key[n].at, at[MIN(n, places - 1)], sizeof(key[n].at));
        key[n].frames = (short)((ticks < KEY_TICKS * 3 / 2) ? ticks : KEY_TICKS);

        if (ticks == 0)
        {
            return stage_path(s, key);
        }

        ticks -= key[n].frames;
    }
}

static void show_one(Stage *s, int i)
{
    const int ticks = BEFORE + way_ticks(i) + AFTER;
    Setup follows;

    follows.eye = put_keys(s, eye_of[i], EYES, ticks);
    follows.target = put_keys(s, look_of[i], LOOKS, ticks);

    stage_event(s, SHOW_ONE - i);
    WORDS(s, LOOKS_AT(RETREAT_DOOR_ID));
    stage_cut(s, follows);
    WORDS(s, TIMER(BEFORE - 1), BECOMES(PHASE, LOOSE), TIMER(2), BECOMES(PHASE, FLIES));
    ACTION(s);
}

static void other_scenes(Stage *s)
{
    static const PathKey high_eye[] = STILL(900, 2200, 5000), high_look[] = STILL(3764, 2343, 960);
    const Setup door = stage_setup(s, door_eye, door_look);

    stage_event(s, SHOW_NONE);
    WORDS(s, LOOKS_AT(RETREAT_DOOR_ID));
    stage_cut(s, door);
    WORDS(s, TIMER(118), BECOMES(PHASE, ENDS));
    ACTION(s);

    /* The lens makes the game's sum for the hall's fog run over, and then all far things are one colour. Nothing is so far away that
     * it needs fog here */
    stage_event(s, SHOW_SOME);
    WORDS(s, LOOKS_AT(RETREAT_DOOR_ID));
    stage_cut(s, door);
    WORDS(s, TIMER(24), BECOMES(PHASE, LOOSE), TIMER(32), BECOMES(WIDE, 1));
    stage_fog(s, 13000, 20000);
    stage_shot(s, high_eye, high_look);
    WORDS(s, BECOMES(PHASE, FLIES));
    ACTION(s);
}

static void add_lock(Stage *s)
{
    Drm *d = s->d;
    int i;

    stage_event(s, KAIN3_LOCK_EVENT);
    WORDS(s, BECOMES(PHASE, REST), BECOMES(WIDE, 0));
    ACTION_IF(s, ROOM_LOADED);

    /* Saves: one with the door open from before, one from the middle of the meeting or of a flight, and one from the moment
     * before the door lifts */
    for (i = 0; i < LIGHTS; i++)
    {
        WORDS(s, BECOMES(STATE(i), KAIN3_IN_BOWL));
    }

    ACTION_IF(s, ROOM_LOADED, IS(KAIN3_HALL_OPEN, 1));
    WORDS(s, BECOMES(KAIN3_HALL_THEN, KAIN3_TALK_OVER));
    ACTION_IF(s, ROOM_LOADED, IS(VARIABLE(EVENT_NO(1), KAIN3_MET), 1));
    WORDS(s, BECOMES(KAIN3_HALL_THEN, KAIN3_DOOR_LIFTS));
    ACTION_IF(s, ROOM_LOADED, IS(KAIN3_HALL_OPEN, 0), ALL_LIGHTS(IN_BOWL));

    /* from a count to the scene for it, all in one tick */
    WORDS(s, BECOMES(FLYING, 0), BECOMES(PHASE, CHOOSES));
    ACTION_IF(s, IS(PHASE, COUNTS));

    for (i = 0; i < LIGHTS; i++)
    {
        WORDS(s, FLYING, FLYING, NUM(ONE + i), PLUS, SET);
        ACTION_IF(s, IS(PHASE, CHOOSES), IS_NEW(i));
    }

    WORDS(s, BECOMES(PHASE, PLAYS), CALL(EVENT_NO(SHOW_NONE)));
    ACTION_IF(s, IS(PHASE, CHOOSES), IS(FLYING, 0));

    for (i = 0; i < LIGHTS; i++)
    {
        WORDS(s, BECOMES(PHASE, PLAYS), CALL(EVENT_NO(SHOW_ONE - i)));
        ACTION_IF(s, IS(PHASE, CHOOSES), IS(FLYING, ONE + i));
    }

    WORDS(s, BECOMES(PHASE, PLAYS), CALL(EVENT_NO(SHOW_SOME)));
    ACTION_IF(s, IS(PHASE, CHOOSES), FLYING, NUM(TWO), AT_LEAST, END);

    WORDS(s, BECOMES(PHASE, LANDED), TIMER(30), BECOMES(WIDE, 0));
    stage_fog_back(s);
    WORDS(s, BECOMES(PHASE, ENDS));
    ACTION_IF(s, IS(PHASE, FLIES), ALL_LIGHTS(NOT_FLYING));
    WORDS(s, BECOMES(PHASE, REST), CALL(EVENT_NO(KAIN3_HALL_DOOR)));
    ACTION_IF(s, IS(PHASE, ENDS), ALL_LIGHTS(IN_BOWL));
    WORDS(s, BECOMES(PHASE, REST), CALL(EVENT_NO(KAIN3_HALL_END)));
    ACTION_IF(s, IS(PHASE, ENDS));

    /* He comes back with a new Reaver. The box is low, so that nothing starts while he falls or climbs */
    for (i = 0; i < LIGHTS; i++)
    {
        WORDS(s, BECOMES(PHASE, COUNTS), HOLDS_RAZIEL);
        ACTION_IF(s, IS(KAIN3_HALL_THEN, KAIN3_TALK_OVER), IS(PHASE, REST), IN_MATERIAL, IS_NEW(i), RAZIEL_IN(HALL_MIDDLE, 3700, 3700, 260));
    }
}

int kain3_lock(Drm *hall, const Kain3Sources *from, Bank *bank)
{
    static const short before_door[3] = { 7647, 73, 1287 };
    int i, made = 1;
    Stage s;

    add_object_name(hall, "flament");
    stage_open(&s, hall, LIGHTS + 1 + PATHS, CAMERAS, 100);
    stage_put(&s, HALL_MIDDLE, "marker", 60, hall_middle, 0);
    add_lock(&s);        /* before the lights: its first actions say where they are in an old save */
    s.soft = 1;

    for (i = 0; i < LIGHTS; i++)
    {
        made = made && add_bowl(hall, LANDS_AT(i)) && add_sounds(hall, BOWL_SOUND + i, LANDS_AT(i), from->souls, BURN_SOUNDS, bank, from->soulSounds);
        stage_way(&s, LIGHT + i, "flament", 80 + i, way[i], 0);
        add_light(&s, i);
        show_one(&s, i);
    }

    other_scenes(&s);

    return made && add_sounds(hall, LOOSE_SOUND, before_door, from->pillars1, LOOSE_SOUNDS, bank, from->pillars1Sounds) &&
        add_sounds(hall, FLIGHT_SOUND, before_door, from->souls, FLIGHT_SOUNDS, bank, from->soulSounds) && stage_close(&s);
}
