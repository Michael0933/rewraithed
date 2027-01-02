/*
 * -uncut: the ten pictures of the ending (uncut_ending.h), two for each clan. In the first five the vampires hold their heads,
 * because the hymn of the pipes kills them. In the others they go to pieces, and a soul leaves each place.
 *
 *  - Each is a view beside the bridge (uncut_view_room.c), with a floor under its vampires.
 *  - They come PICTURE_LEAD ticks before the picture, so they are in the middle of their move when one sees them.
 *  - The cameras look down from high up, and do not stop at the cut.
 *  - The game hears from Raziel's place, which is far away. So their cries are sounds of the bridge.
 *
 * Called from uncut_ending.c and uncut_ending_bridge.c.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Libs/SDK.h"

#include "uncut_ending.h"
#include "uncut_link.h"
#include "uncut_view_room.h"

enum { MELCHAHIM, ZEPHONIM, RAHABIM, DUMAHIM, TURELIM, CLANS };

/* His row in the table of his clan (MonsterAttributes), in which he holds his head. The cries of the two */
static const struct
{
    const char *object;
    short pain, cry[2];
} clan[CLANS] =
{
    { "skinner", 33, { 419, 422 } },
    { "wallcr", 14, { 0, 0 } },         /* they have no cry of their own */
    { "aluka", 35, { 61, 62 } },
    { "ronin", 24, { 111, 104 } },
    { "morlock", 39, { 83, 81 } }
};

/* in the room's own coordinates */
typedef struct
{
    const char *room, *guests;  /* `guests` lends the vampires that the room does not have. NULL: it has both */
    short clan;
    short light;                /* in percent */
    short eye[2][3], aim[3];
    struct
    {
        const char *from;       /* NULL: the room itself */
        short num;              /* his number there */
        short at[3], turn;
        short cry;              /* the tick of his cry, or 0 */
    } who[2];
} Picture;

static const Picture pictures[ENDING_VIEWS] =
{
    { "skinnr6", NULL, MELCHAHIM, 170, { { -1796, -2173, 1595 }, { -1887, -1642, 1295 } }, { 587, -1491, 95 },
        { { NULL, 2, { 587, -2366, -5 }, 2619, 14 }, { NULL, 3, { 587, -616, -5 }, 4019, 40 } } },
    { "cathy13", NULL, ZEPHONIM, 150, { { 17145, -5069, 20490 }, { 16666, -4823, 20190 } }, { 18044, -2731, 18990 },
        { { NULL, 1, { 18744, -3256, 18890 }, 3225 }, { NULL, 2, { 17344, -2206, 18890 }, 525 } } },
    { "aluka28", NULL, RAHABIM, 190, { { 2657, -2310, 576 }, { 3013, -2363, 276 } }, { 3181, -29, -824 },
        { { NULL, 2, { 3706, -729, -1024 }, 3314, 14 }, { NULL, 1, { 2656, 671, -1024 }, 570, 42 } } },
    { "nightb5", NULL, DUMAHIM, 280, { { -4709, -2025, -1056 }, { -4794, -1670, -1356 } }, { -7221, -1808, -2556 },
        { { NULL, 1, { -7046, -2683, -2656 }, 803, 14 }, { NULL, 2, { -7396, -933, -2656 }, 1342, 42 } } },
    { "lair1", NULL, TURELIM, 140, { { -10559, -6589, 3373 }, { -10929, -6415, 3523 } }, { -12168, -4583, 2163 },
        { { NULL, 1, { -11293, -4583, 1803 }, 3925, 14 }, { NULL, 2, { -13043, -4583, 1923 }, 1151, 40 } } },
    { "out5", NULL, MELCHAHIM, 160, { { 8002, 7822, 1764 }, { 7812, 7326, 1422 } }, { 5720, 8985, -36 },
        { { NULL, 1, { 5545, 8110, -236 }, 548, 18 }, { NULL, 2, { 5895, 9860, -236 }, 1093, 36 } } },
    { "cathy38", NULL, ZEPHONIM, 200, { { -7362, 18387, 6887 }, { -7031, 18135, 6545 } }, { -5329, 19769, 5387 },
        { { NULL, 1, { -6029, 20294, 5287 }, 3298 }, { NULL, 2, { -4629, 19244, 5287 }, 3840 } } },
    { "aluka37", NULL, RAHABIM, 200, { { -7105, 2705, 2960 }, { -6794, 2372, 2782 } }, { -7723, 477, 1660 },
        { { NULL, 2, { -7143, 477, 1360 }, 1637, 14 }, { NULL, 1, { -8593, 477, 1359 }, 2234, 36 } } },
    { "nighta4", "nightb5", DUMAHIM, 200, { { -8425, -12652, 1280 }, { -9029, -12765, 938 } }, { -9144, -10261, -236 },
        { { NULL, 1, { -8269, -10261, -352 }, 3654, 20 }, { "nightb5", 1, { -10019, -10261, -320 }, 953, 40 } } },
    { "lair10", "lair1", TURELIM, 160, { { 11038, -5379, 5440 }, { 10892, -5027, 5122 } }, { 8653, -6173, 3940 },
        { { "lair1", 1, { 8653, -5298, 3840 }, 1402, 14 }, { "lair1", 2, { 8653, -7048, 3840 }, 852, 36 } } }
};

#define VIEW_AT         { 3972, -8118, -5525 }  /* 20000 under the middle of the bridge: one hears nothing from there */
#define RUN_IN          12                      /* ticks of each picture that one does not see */
#define WARNS           1                       /* the tick in which the first one holds his ears. The next one does so SECOND later */
#define SECOND          20
#define BREAKS          32                      /* and the first one is in pieces */
#define SOUL_TICKS      47                      /* from his place out of the picture */
#define EFFECT_GREEN    8                       /* of walsoul */
#define PAIN_TICKS      60
#define DEATH_TICKS     70
#define PAIN_VIEWS      5                       /* the first ones. In the others they go to pieces */

/* UniqueIDs of view `i` */
#define VAMPIRE(i, n)   (ENDING_VIEW_ID + (i) * 6 + (n))
#define SOUL(i, n)      (ENDING_VIEW_ID + (i) * 6 + 2 + (n))
#define CAMERA_OF(i)    (ENDING_VIEW_ID + (i) * 6 + 4)
#define MOST_THINGS     3
#define THING(i, n)     (ENDING_THING_ID + (i) * MOST_THINGS + (n))

static int is_death(int i)
{
    return i >= PAIN_VIEWS;
}

int ending_view_ticks(int i)
{
    return is_death(i) ? DEATH_TICKS : PAIN_TICKS;
}

static ViewPlan plan_of(const Picture *p)
{
    ViewPlan plan = { { { { { 0 } } } }, { p->light }, 1, VIEW_AT, 1, 0.58, 0.44 };       /* also for a picture without the black bars, and when it shakes */
    int k;

    for (k = 0; k < 6; k++)
    {
        plan.way[0].eye[k / 3][k % 3] = p->eye[k / 3][k % 3];
        plan.way[0].aim[k / 3][k % 3] = p->aim[k % 3];
    }

    return plan;
}

const char *ending_view_room(int i, const char **guests)
{
    *guests = pictures[i].guests;

    return pictures[i].room;
}

/* A soul goes from his body up, and out of the picture to its right */
static void add_soul(Stage *s, const ViewPlan *plan, int i, int n)
{
    static const struct { short ticks, high; double out; } leg[] = { { 9, 200, 0 }, { 12, 420, 0 }, { 12, 620, .155 }, { 14, 900, .496 }, { 0, 1300, 1.054 } };
    enum { NUMBER = 51, HIDDEN = 128 };
    const Picture *p = &pictures[i];
    const int right[2] = { p->aim[1] - p->eye[0][1], p->eye[0][0] - p->aim[0] };
    PathKey key[COUNT(leg)];
    int k;

    for (k = 0; k < COUNT(leg); k++)
    {
        const short at[3] =
        {
            (short)(p->who[n].at[0] + stage_round(right[0] * leg[k].out)), (short)(p->who[n].at[1] + stage_round(right[1] * leg[k].out)), (short)(p->who[n].at[2] + leg[k].high)
        };

        key[k].frames = leg[k].ticks;
        view_place(plan, at, key[k].at);
    }

    stage_way(s, SOUL(i, n), "walsoul", NUMBER + n, key, HIDDEN);
}

/* Rooms write the names of objects with large letters too: his intro, or 0 */
static long find_vampire(Drm *room, const char *object, int num)
{
    long i, it = ptr(room, L_INTROS);

    for (i = 0; (i < g32(room, L_NUMINTROS)) && !room->bad; i++, it += INTRO_SIZE)
    {
        if ((_strnicmp((const char *)room->body + it, object, 16) == 0) && (g32(room, it + I_NUMBER) == num))
        {
            return it;
        }
    }

    return 0;
}

/* the fires and gates of the room that one sees: how many. `it` gets their intros */
static int find_things(Drm *room, const ViewPlan *plan, long it[MOST_THINGS])
{
    static const char *const names[] = { "flame", "blaze", "sugate" };
    int things = 0, k;
    long i;

    for (i = 0; (i < g32(room, L_NUMINTROS)) && (things < MOST_THINGS) && !room->bad; i++)
    {
        const long intro = ptr(room, L_INTROS) + i * INTRO_SIZE;
        short at[3];

        intro_place(room, intro, at);

        for (k = 0; k < COUNT(names); k++)
        {
            if ((_strnicmp((const char *)room->body + intro, names[k], strlen(names[k])) == 0) && view_sees(plan, at))
            {
                it[things++] = intro;
            }
        }
    }

    return things;
}

int ending_view(Drm *d, Drm *room, Drm *guests, int i)
{
    enum { NOT_YET = 8 };       /* the intro's flag of an object that is there already: only a script brings it */
    const Picture *p = &pictures[i];
    const ViewPlan plan = plan_of(p);
    long thing[MOST_THINGS];
    char name[16];
    Stage s;
    int n, things;

    ending_room_name(ENDING_ROOMS + i, name, sizeof(name));

    if (!view_room(d, room, name, &plan))
    {
        return 0;
    }

    things = find_things(room, &plan, thing);

    hide_doorway(d, 1, ENDING_BRIDGE, ENDING_DOORWAY + i);
    add_object_name(d, clan[p->clan].object);
    stage_open(&s, d, things + 2 + 2 + (is_death(i) ? 2 : 0), CAMERA_OF(i), 1);

    for (n = 0; n < 2; n++)
    {
        Drm *from = (p->who[n].from != NULL) ? guests : room;
        const long his = find_vampire(from, clan[p->clan].object, p->who[n].num);
        short at[3];
        long it;

        if (his == 0)
        {
            return 0;
        }

        snprintf(name, sizeof(name), "%.15s", (const char *)from->body + his);
        view_place(&plan, p->who[n].at, at);
        it = stage_take(&s, from, name, g32(from, his + I_NUMBER), VAMPIRE(i, n), 41 + n, at, p->who[n].turn);
        set_name16(d, it, clan[p->clan].object);        /* out5 writes it with a large letter */
        p32(d, it + I_FLAGS, g32(d, it + I_FLAGS) | NOT_YET);
    }

    for (n = 0; n < things; n++)
    {
        short at[3];

        snprintf(name, sizeof(name), "%.15s", (const char *)room->body + thing[n]);
        add_object_name(d, name);
        intro_place(room, thing[n], at);
        view_place(&plan, at, at);
        stage_take(&s, room, name, g32(room, thing[n] + I_NUMBER), THING(i, n), 61 + n, at, g16(room, thing[n] + I_TURN));
    }

    if (is_death(i))
    {
        add_object_name(d, "walsoul");
        add_soul(&s, &plan, i, 0);
        add_soul(&s, &plan, i, 1);
    }

    s.soft = 1;
    view_setup(&s, &plan, 0, RUN_IN + ending_view_ticks(i));

    return stage_close(&s) && !room->bad && !guests->bad;
}

/* --- the actions --- */

static void look_there(Stage *s, int i)
{
    char name[16];

    ending_room_name(ENDING_ROOMS + i, name, sizeof(name));
    s->there = hash_unit(name);
}

Setup ending_view_cut(Stage *s, int i)
{
    look_there(s, i);

    return (Setup){ OBJECT_THERE(CAMERA_OF(i)), OBJECT_THERE(CAMERA_OF(i) + 1) };
}

/* The sounds: one marker for two clans, and one for their end */
static const short cry_clan[] = { MELCHAHIM, RAHABIM, DUMAHIM, TURELIM };
enum { SHATTERED = 48 };

void ending_cries(Drm *d, int id, const short at[3])
{
    enum { CRY = 75, BREAK = 60 };      /* volumes */
    static const StageSound shattered[] = { { SHATTERED, 0, BREAK } };
    int i, k;

    for (i = 0; i < COUNT(cry_clan); i += 2)
    {
        StageSound cry[4];

        for (k = 0; k < 4; k++)
        {
            cry[k] = (StageSound){ clan[cry_clan[i + k / 2]].cry[k % 2], 0, CRY };
        }

        stage_sounds(d, id + i / 2, at, cry, 4);
    }

    stage_sounds(d, id + COUNT(cry_clan) / 2, at, shattered, 1);
}

static void cries_out(Stage *s, int of, int n, int cries)
{
    int k;

    for (k = 0; k < COUNT(cry_clan); k++)
    {
        if (cry_clan[k] == of)
        {
            WORDS(s, SOUND(cries + k / 2, k % 2 * 2 + n, ATTR_START), END);
        }
    }
}

/* What vampire `n` of view `i` does in tick `t`. `now` is the clock of the script (stage_until) */
static void add_tick(Stage *s, int *now, int i, int t, int n, int cries)
{
    const Picture *p = &pictures[i];
    const int who = OBJECT_THERE(VAMPIRE(i, n)), soul = OBJECT_THERE(SOUL(i, n));

    if (t == (is_death(i) ? 0 : 1 + 5 * n))
    {
        stage_until(s, now, t);
        WORDS(s, ANIMATION(who, clan[p->clan].pain, ATTR_PLAYLOOP));
    }

    if ((t != 0) && (t == p->who[n].cry))
    {
        stage_until(s, now, t);
        cries_out(s, p->clan, n, cries);
    }

    if (is_death(i) && (t == WARNS + n * SECOND))
    {
        stage_until(s, now, t);
        WORDS(s, DESTROYS(who, ENDING_SHATTERS));
    }

    if (is_death(i) && (t == BREAKS + n * SECOND))
    {
        stage_until(s, now, t);
        WORDS(s, SOUND(cries + COUNT(cry_clan) / 2, 0, ATTR_START), END);
        WORDS(s, ON_PATH(soul, ATTR_FRAME, 0), SHOW(soul), EFFECT(soul, EFFECT_GREEN), ON_PATH(soul, ATTR_PLAYTO, SOUL_TICKS));
    }
}

void ending_view_actions(Stage *s, int cries)
{
    int i, n, t;

    for (i = 0; i < ENDING_VIEWS; i++)
    {
        const int end = RUN_IN + ending_view_ticks(i);
        int now = RUN_IN - PICTURE_LEAD;

        look_there(s, i);

        for (n = 0; n < 2; n++)
        {
            WORDS(s, OBJ(OBJECT_THERE(VAMPIRE(i, n))), ATTR(ATTR_INTRO), NUM(1), SET);
        }

        stage_until(s, &now, now + 2);

        for (n = 0; n < 2; n++)
        {
            WORDS(s, OBJ(OBJECT_THERE(VAMPIRE(i, n))), ATTR(ATTR_STOPCONTROL), END);
        }

        for (t = 0; t < 2 * end; t++)
        {
            add_tick(s, &now, i, t / 2, t % 2, cries);
        }

        stage_until(s, &now, end);

        for (n = 0; n < 2; n++)
        {
            WORDS(s, GONE(OBJECT_THERE(VAMPIRE(i, n) + (is_death(i) ? 2 : 0))));        /* the souls. Who is in pieces is gone */
        }

        ACTION_IF(s, IS(ENDING_PICTURE, i + 1));
    }
}
