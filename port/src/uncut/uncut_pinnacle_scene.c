/*
 * -uncut: the scene of the Cathedral's Pinnacle. A valve is in the niche of the big pipe in the middle (cathy56). It
 * starts the pipes, and they choke. Raziel tells of his brother's vampires and of the hymn that this tower was built
 * for. Four of them let go of the roof and the walls, and the round door sinks. The rooms of the Cathedral show
 * which pipes still have a web. Then the vampires attack.
 *
 *  - Each vampire has one place for the whole scene, and an action of his own. A script waits forever for one
 *    who is dead already, and then only that action does.
 *  - The bridge (treat14) and the views of the Cathedral's rooms (uncut_pipe_views.c) have their cameras in their
 *    own files, so the game draws them.
 *  - STARTED is the first statement: a skip or a save at any moment leaves the puzzle right.
 *  - When he comes back, the round door is down, and the living vampires are there.
 *
 * The state of the visit is SCENE (uncut_pinnacle.h). Called from uncut_pinnacle_pipes.c.
 */
#include "Libs/SDK.h"

#include "uncut_pinnacle.h"
#include "uncut_pipe_views.h"

#define SETUPS          13      /* cameras of the scene in cathy56 */

/* UniqueIDs, after those of the sounds */
enum
{
    NICHE_ID = VIEW_SOUND_ID + CATHEDRAL_WEBS + 2, FOOT_ID,     /* where Raziel stands: after the valve, and at the foot of the ramp */
    FALL_ID,                                                    /* where a vampire is in the air */
    POST_ID = FALL_ID + VAMPIRES,                               /* and his place on the floor */
    CAMERA_ID = POST_ID + VAMPIRES,
    BRIDGE_ID = CAMERA_ID + 2 * SETUPS
};

/* the ticks at which each shot starts, 30 a second. The line starts with ROOF, and its last word ends with VIEWS */
enum
{
    VALVE = 0, COLUMN = 105, PIT = 265, BIG_PIPES = 340, ROOF = 440, LANDS = 608, THREE_MORE = 767, TOWER = 872, REAVER = 1064, ONE_PIPE = 1231, ROUND_DOOR = 1366,
    NEAR_TWO = 1466, ALL_FOUR = 1634, VIEWS = 1704, BEHIND_HIM = VIEWS + PIPE_ROOMS * VIEW_TICKS + IN_PIPE_TICKS, SCENE_END = BEHIND_HIM + 60
};

/* --- the vampires --- */

/* rows of the vampire's table (wallcr). The claws and the crouch have a cry */
enum { STANCE = 1, CROUCHES = 45, CLAWS = 46 };

#define FALL_TIME       40      /* from the air to the stance */
#define HALF_AROUND     2184    /* he turns so far in a fall, of 4096 */

typedef struct
{
    short tick, row, ticks;     /* from the start of the scene. Then his stance again */
} Gesture;

typedef struct
{
    short lets_go, falls;       /* ticks of the scene: from the wall, and at the cut into the air over his place */
    short post[2];
    short drift[2];             /* he pushes himself off the wall, and flies on so far */
    short high;
    short turns;                /* 1: he lands with his face to Raziel */
    Gesture gesture[2];
} Vampire;

static const Vampire vampires[VAMPIRES] =
{
    { LANDS - 20, LANDS, { 100, -4300 }, { -14, 126 }, -900, 0, { { LANDS + 77, CLAWS, 46 }, { ALL_FOUR + 12, CLAWS, 46 } } },
    { THREE_MORE + 26, THREE_MORE + 28, { 2880, -4300 }, { -330, 308 }, 900, 1, { { NEAR_TWO + 20, CROUCHES, 60 }, { BEHIND_HIM + 2, CROUCHES, 60 } } },
    { THREE_MORE, THREE_MORE + 2, { 850, -5000 }, { 252, 210 }, 900, 1, { { BEHIND_HIM + 8, CLAWS, 46 } } },
    { THREE_MORE + 50, THREE_MORE + 52, { 2130, -5000 }, { -231, 252 }, 900, 1, { { NEAR_TWO + 98, CROUCHES, 60 } } }
};

static const short foot[3] = { 1490, -2750, -2700 };

/* the clock of an action. Without the views the scene goes on after ALL_FOUR with BEHIND_HIM */
static void until(Stage *s, int *now, int tick)
{
    const int at = (pipe_views_made() || (tick < BEHIND_HIM)) ? tick : tick - (BEHIND_HIM - VIEWS);

    if (at > *now)
    {
        WAIT(s, at - *now);
        *now = at;
    }
}

static void add_vampire(Stage *s, int i)
{
    const Vampire *v = &vampires[i];
    const int who = VAMPIRE_ID + i;
    int now = BIG_PIPES, k;

    /* the first comes 2 ticks after the cut, and the next ones 4 after each other: each can have the game load something */
    until(s, &now, BIG_PIPES + 2 + 4 * i);
    WORDS(s, OBJ(who), ATTR(ATTR_INTRO), NUM(1), SET);
    until(s, &now, v->lets_go);
    WORDS(s, OBJ(who), ATTR(ATTR_STOPCONTROL), END);
    until(s, &now, v->falls);
    stage_stand(s, who, FALL_ID + i);
    until(s, &now, v->falls + ((v->high > 0) ? FALL_TIME : FALL_TIME - 4));       /* the first one falls from a lower place */
    WORDS(s, ANIMATION(who, STANCE, ATTR_PLAYLOOP), TIMER(1), OBJ(who), ATTR(ATTR_MOVETOROT), OBJ(POST_ID + i), ATTR(ATTR_ROTATION), SET);
    now++;

    for (k = 0; (k < COUNT(v->gesture)) && (v->gesture[k].ticks != 0); k++)
    {
        until(s, &now, v->gesture[k].tick);
        WORDS(s, ANIMATION(who, v->gesture[k].row, ATTR_PLAY));

        if (v->gesture[k].tick + v->gesture[k].ticks < SCENE_END)       /* then he fights */
        {
            until(s, &now, v->gesture[k].tick + v->gesture[k].ticks);
            WORDS(s, ANIMATION(who, STANCE, ATTR_PLAYLOOP));
        }
    }

    ACTION_IF(s, IS(SCENE, VAMPIRES_COME));
    /* on his place too: he does not let go of the wall by himself */
    WORDS(s, OBJ(who), ATTR(ATTR_INTRO), NUM(1), SET, TIMER(2), OBJ(who), ATTR(ATTR_STOPCONTROL), END);
    stage_stand(s, who, POST_ID + i);
    WORDS(s, ANIMATION(who, STANCE, ATTR_PLAYLOOP), TIMER(5), OBJ(who), ATTR(ATTR_STARTCONTROL), END);
    ACTION_IF(s, IS(SCENE, COMES_BACK));
}

/* --- the rooms of the Cathedral --- */

#define GONE_BEFORE     VARIABLE(EVENT_NO(PINNACLE_EVENT), 2)   /* how many webs are gone before the first one that is still there */
#define VIEW_SHOWN      VARIABLE(EVENT_NO(PINNACLE_EVENT), 3)   /* the view that comes, + 1, for SHOWN_TIME */
#define SHOWN_TIME      2       /* the first view comes from an action that starts in this frame: with 1, the actions of the sounds do not see it */

/* web `n` in the order of the views: its place in the Cathedral's list, its view, and the way of the camera in its pipe */
static int find_web(int n, int *room, int *way)
{
    int first, webs;

    for (*room = 0; n >= (webs = pipe_room_webs(*room, &first)); (*room)++)
    {
        n -= webs;
    }

    *way = 1 + n;

    return first + n;
}

/* the variable that is 1 when web `web` is gone. The stage's room `there` is the web's */
static int web_variable(Stage *s, int web)
{
    int variable;

    s->there = hash_unit(cathedral_web(web, &variable));

    return variable;
}

static void cut_to_view(Stage *s, int room, int way)
{
    const int eye = OBJECT_THERE(VIEW_CAMERA(room, way));
    char name[16];

    pipe_view_name(room, name, sizeof(name));
    s->there = hash_unit(name);
    stage_cut(s, (Setup){ eye, eye + 1 });
}

/* the view of a room with its sounds, and then its pipe from inside for a `way` that is not 0 */
static void show_view(Stage *s, int room, int way)
{
    int first, webs = pipe_room_webs(room, &first), i, k;

    cut_to_view(s, room, 0);
    WORDS(s, BECOMES(VIEW_SHOWN, room + 1), TIMER(SHOWN_TIME), BECOMES(VIEW_SHOWN, 0));
    WAIT(s, VIEW_TICKS - SHOWN_TIME);

    if (way != 0)
    {
        cut_to_view(s, room, way);
        WAIT(s, IN_PIPE_TICKS);
    }

    for (i = 0; i < webs; i++)
    {
        for (k = PIPE_CLEAR; k <= PIPE_CHOKED_TOO; k++)
        {
            WORDS(s, SOUND(VIEW_SOUND_ID + first + i, k, ATTR_STOP), END);
        }
    }
}

/* The first room that still has a web comes first, and the camera goes into its pipe. Then the others. When all webs are gone,
 * it is the first room of all. */
static void add_views(Stage *s)
{
    int n, i, room, way, first, other, variable;
    char name[16];

    WORDS(s, BECOMES(GONE_BEFORE, 0));

    for (n = CATHEDRAL_WEBS - 1; n >= 0; n--)
    {
        variable = web_variable(s, find_web(n, &room, &way));
        WORDS(s, GONE_BEFORE, GONE_BEFORE, NUM(1), PLUS, VARIABLE(EVENT_THERE(CATHEDRAL_EVENT), variable), TIMES, SET);
    }

    ACTION_IF(s, IS(SCENE, VAMPIRES_COME));

    for (n = 0; n < CATHEDRAL_WEBS; n++)
    {
        const int web = find_web(n, &room, &way);

        pipe_view_name(room, name, sizeof(name));
        s->there = hash_unit(name);
        WORDS(s, GONE(OBJECT_THERE(VIEW_WEB_ID + web)));
        variable = web_variable(s, web);
        ACTION_IF(s, IS(SCENE, VAMPIRES_COME), IS(VARIABLE(EVENT_THERE(CATHEDRAL_EVENT), variable), 1));

        WORDS(s, PIPE_CHOKES(VIEW_SOUND_ID + web));
        ACTION_IF(s, IS(VIEW_SHOWN, room + 1), IS(VARIABLE(EVENT_THERE(CATHEDRAL_EVENT), variable), 0));
        WORDS(s, SOUND(VIEW_SOUND_ID + web, PIPE_CLEAR, ATTR_START), END);
        ACTION_IF(s, IS(VIEW_SHOWN, room + 1), IS(VARIABLE(EVENT_THERE(CATHEDRAL_EVENT), variable), 1));
    }

    for (n = 0; n <= CATHEDRAL_WEBS; n++)
    {
        find_web(n % CATHEDRAL_WEBS, &first, &way);
        show_view(s, first, way);

        for (i = 0, other = 0; i < PIPE_ROOMS - 1; i++, other++)
        {
            other += (other == first);
            show_view(s, other, 0);
        }

        ACTION_IF(s, IS(SCENE, VIEWS_COME), IS(GONE_BEFORE, n));
    }
}

/* --- the scene --- */

#define BECOMES_FOR_A_TICK(state)   BECOMES(SCENE, state), TIMER(1), BECOMES(SCENE, (state) + 1)
#define WALKS_TO(marker)            PLAYER, ATTR(ATTR_MOVETOPOS), OBJ(marker), ATTR(ATTR_POSITION), SET

typedef struct
{
    short tick;
    short soft;                 /* 0: the camera moves at the cut already */
    PathKey eye[3], target[3];
} Shot;

/* The bridge and the views are not here */
static const Shot shots[SETUPS] =
{
    { VALVE, 1, { { 80, { 1800, -2350, -1500 } }, { 0, { 1700, -1800, -1550 } } }, { { 80, { 1490, -250, -1800 } }, { 0, { 1490, -200, -1780 } } } },
    { COLUMN, 1, { { 60, { 3400, -5900, -1700 } }, { 90, { 3350, -5950, -1600 } }, { 0, { 3000, -6300, 100 } } },
        { { 60, { 1490, -700, -3000 } }, { 90, { 1490, -700, -2700 } }, { 0, { 1490, 0, 2900 } } } },
    { PIT, 1, { { 75, { -250, -500, -6500 } }, { 0, { -800, -300, -6560 } } }, { { 75, { -3010, 0, -6500 } }, { 0, { -3010, 0, -6540 } } } },
    { BIG_PIPES, 1, { { 100, { -600, -6500, -1500 } }, { 0, { 700, -6500, -1200 } } }, { { 100, { 5700, -3950, -500 } }, { 0, { 5700, -3950, 300 } } } },
    { ROOF, 1, { { 130, { 1700, -330, -1950 } }, { 0, { 1690, -380, -1910 } } }, { { 130, { 1470, -1100, -1740 } }, { 0, { 870, -3050, 2900 } } } },
    { LANDS, 1, { { 159, { -100, -5700, -2560 } }, { 0, { -60, -5500, -2540 } } }, { { 159, { 900, -2000, -2230 } }, { 0, { 920, -2000, -2230 } } } },
    { THREE_MORE, 1, { { 105, { 3500, -8100, -600 } }, { 0, { 3250, -7900, -750 } } }, { { 105, { 1200, -2700, -2450 } }, { 0, { 1200, -2800, -2450 } } } },
    { REAVER, 0, { { 100, { 1050, -3300, -2550 } }, { 67, { 1150, -3300, -2350 } }, { 0, { 1220, -3220, -2290 } } },
        { { 100, { 1500, -2750, -2450 } }, { 67, { 1490, -2750, -2340 } }, { 0, { 1490, -2750, -2310 } } } },
    { ONE_PIPE, 1, { { 125, { 2900, -6400, -2350 } }, { 0, { 2900, -6400, -1600 } } }, { { 125, { 5221, -3752, -1900 } }, { 0, { 5221, -3752, 2700 } } } },
    { ROUND_DOOR, 1, { { 100, { 6300, -900, -2350 } }, { 0, { 7100, -600, -2250 } } }, { { 100, { 9700, -8, -1900 } }, { 0, { 9700, -8, -2000 } } } },
    { NEAR_TWO, 1, { { 168, { 1650, -3050, -2290 } }, { 0, { 1730, -3210, -2310 } } }, { { 168, { 2500, -4650, -2430 } }, { 0, { 2500, -4650, -2420 } } } },
    { ALL_FOUR, 1, { { 70, { 1380, -7800, -900 } }, { 0, { 1420, -7600, -1000 } } }, STILL(1490, -3500, -2650) },
    { BEHIND_HIM, 1, { { 60, { 1490, -900, -1750 } }, { 0, { 1490, -1100, -1810 } } }, { { 60, { 1490, -4500, -2650 } }, { 0, { 1490, -4500, -2620 } } } }
};

/* along the bridge, and up the tower: in treat14 */
static const PathKey bridge_eye[] = { { 70, { 9300, -8950, 13200 } }, { 122, { 8700, -8950, 13700 } }, { 0, { 8000, -9000, 17000 } } };
static const PathKey bridge_target[] = { { 70, { 177, -8950, 15300 } }, { 122, { 177, -8950, 15600 } }, { 0, { -1000, -9000, 21000 } } };

/* the shot that starts at `tick` */
static void cut_to(Stage *s, int *now, int tick)
{
    const Shot *shot = shots;

    while (shot->tick != tick)
    {
        shot++;
    }

    s->soft = shot->soft;
    until(s, now, tick);
    stage_shot(s, shot->eye, shot->target);
}

static void add_story(Stage *s)
{
    enum { VOICE_LINE = 475, VOICE_WAITS = 4 };     /* RAZCAT03: Raziel about the vampires that follow him. A voice starts so many frames late */
    /* Degrees of the camera, with the vampires before him. The game takes no notice of the 180 that it has in this scene, and goes back to
     * the view from before it */
    enum { BEHIND = 179 };
    int now = 0, i;

    WORDS(s, BECOMES(STARTED, 1), BECOMES(SCENE, SCENE_STARTS));
    cut_to(s, &now, VALVE);
    until(s, &now, 40);                             /* the valve is at its end */
    WORDS(s, HOLDS_ALL, OBJ(NICHE_VALVE_ID), ATTR(ATTR_DISABLE), END, BOTH_SOUNDS(SCENE_WIND_ID, ATTR_START));
    until(s, &now, 62);

    for (i = 0; i < PIT_TUNNELS; i++)
    {
        WORDS(s, SHOW(DUST_ID + i));
    }

    cut_to(s, &now, COLUMN);
    until(s, &now, PIT);
    WORDS(s, WALKS_TO(NICHE_ID));
    cut_to(s, &now, PIT);
    cut_to(s, &now, BIG_PIPES);
    WORDS(s, BECOMES_FOR_A_TICK(VAMPIRES_COME));
    now++;
    until(s, &now, ROOF - VOICE_WAITS);
    WORDS(s, BECOMES(SCENE, LINE_COMES));
    cut_to(s, &now, ROOF);
    cut_to(s, &now, LANDS);
    until(s, &now, LANDS + 136);
    WORDS(s, WALKS_TO(FOOT_ID));
    cut_to(s, &now, THREE_MORE);
    until(s, &now, TOWER);
    s->there = hash_unit("treat14");
    stage_cut(s, (Setup){ OBJECT_THERE(BRIDGE_ID), OBJECT_THERE(BRIDGE_ID + 1) });
    cut_to(s, &now, REAVER);
    cut_to(s, &now, ONE_PIPE);
    until(s, &now, ROUND_DOOR);
    WORDS(s, BOTH_SOUNDS(DOOR_STONE_ID, ATTR_START), MOVES(DOOR_GROUP, DOOR_DROP, DOOR_TIME));
    cut_to(s, &now, ROUND_DOOR);
    cut_to(s, &now, NEAR_TWO);
    cut_to(s, &now, ALL_FOUR);
    until(s, &now, VIEWS);
    WORDS(s, BECOMES_FOR_A_TICK(VIEWS_COME));
    now++;
    cut_to(s, &now, BEHIND_HIM);
    until(s, &now, SCENE_END);
    WORDS(s, BOTH_SOUNDS(SCENE_WIND_ID, ATTR_STOP), BECOMES(SCENE, SCENE_OVER), FREES_ALL, CAMERA(ATTR_ROTATION), NUM(BEHIND), SET);
    ACTION_IF(s, ANSWERS(NICHE_VALVE_ID, ATTR_SWITCHTURNINGON), IS(STARTED, 0));

    /* Its own action: a script stands still until its line starts. The engine can look at a condition two times in a frame, so
     * the state ends here. Else the line comes again after its end. */
    WORDS(s, BECOMES(SCENE, LINE_GOES_ON), VOICE(VOICE_LINE));
    ACTION_IF(s, IS(SCENE, LINE_COMES));
}

/* When he comes back, the room is as after the scene. A save from before the scene can have a puzzle that is half done. */
static void add_return(Stage *s)
{
    int i;

    WORDS(s, BECOMES(SCENE, NO_SCENE), BECOMES(VIEW_SHOWN, 0));
    ACTION_IF(s, ROOM_LOADED);

    for (i = 0; i < PIPES; i++)
    {
        WORDS(s, BECOMES(STARTED, 1));
        ACTION_IF(s, ROOM_LOADED, IS(PIPE_OPEN(i), 1));
    }

    WORDS(s, MOVES(DOOR_GROUP, DOOR_DROP, 1), OBJ(NICHE_VALVE_ID), ATTR(ATTR_DISABLE), END);

    for (i = 0; i < PIT_TUNNELS; i++)
    {
        WORDS(s, SHOW(DUST_ID + i));
    }

    WORDS(s, BECOMES_FOR_A_TICK(COMES_BACK));
    ACTION_IF(s, IS(STARTED, 1), IS(SCENE, NO_SCENE));
}

int pinnacle_scene(Drm *d, Drm *bridge)
{
    static const short valve[3] = { 1490, 10, -2082 }, niche[3] = { 1490, -950, -2200 };
    Stage s;
    int i;

    stage_open(&s, bridge, 2, BRIDGE_ID, 20);
    stage_setup(&s, bridge_eye, bridge_target);

    if (!stage_close(&s))
    {
        return 0;
    }

    stage_open(&s, d, 1 + 2 + 2 * VAMPIRES + 2 * SETUPS, CAMERA_ID, 20);
    stage_put(&s, NICHE_VALVE_ID, "valve", PIPES + 1, valve, 0);
    stage_put(&s, NICHE_ID, "marker", 90, niche, stage_turn(niche, foot));
    stage_put(&s, FOOT_ID, "marker", 91, foot, 0);

    for (i = 0; i < VAMPIRES; i++)
    {
        const Vampire *v = &vampires[i];
        const short post[3] = { v->post[0], v->post[1], FLOOR_Z }, air[3] = { (short)(v->post[0] - v->drift[0]), (short)(v->post[1] - v->drift[1]), v->high };
        const int turn = stage_turn(post, foot);

        stage_put(&s, FALL_ID + i, "marker", 92 + 2 * i, air, (turn + (v->turns ? HALF_AROUND : 0)) & 4095);
        stage_put(&s, POST_ID + i, "marker", 93 + 2 * i, post, turn);
    }

    stage_event(&s, PINNACLE_EVENT);
    add_return(&s);
    add_story(&s);

    for (i = 0; i < VAMPIRES; i++)
    {
        add_vampire(&s, i);
    }

    if (pipe_views_made())
    {
        add_views(&s);
    }

    return stage_close(&s);
}
