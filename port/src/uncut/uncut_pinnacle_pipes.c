/*
 * -uncut: the pipes of the Cathedral's Pinnacle (cathy56), which kill the last vampires. No build has
 * an object or a script in the room, so the puzzle is this port's. Its parts are the prototypes' and the
 * disc's:
 *
 *  - A web closes each of the three tunnels that bring the wind into the pit. It is April's object, from
 *    the big pipes of the Cathedral. A lit torch or the Fire Reaver burns it (SENSES.c).
 *  - Where a web is gone, the wind lifts a gliding Raziel out of the pit, up to the ring that he comes from.
 *    It is the disc's, and it is louder with each web (cathy36).
 *  - With all three, the valves at the feet of the four big pipes turn. A pipe lifts off its socket and
 *    sounds. The socket's lid and the pipe's rim are in the room.
 *  - A pipe gets its air from the whole Cathedral. While one of the nine webs of its sounding pipes is left
 *    (uncut_cathedral_pipes.c), a pipe only chokes, and its valve goes back.
 *  - The fourth one makes all of them sound. The vampires in the room die, and the round door sinks.
 *
 * The room's variables keep all of it. Called from uncut_pinnacle.c.
 */
#include "Libs/SDK.h"

#include "uncut_cathedral.h"
#include "uncut_pinnacle.h"
#include "uncut_stage.h"

#define WEBS            3
#define VAMPIRES        4
#define CAMERAS         (4 + 2 * PIPES)     /* paths: two set-ups of the end, and one for each pipe */

/* UniqueIDs. A save has a place for the dead up to 6655. Nobody can kill the others */
enum
{
    VAMPIRE_ID = 6648,
    WEB_ID = 7400,
    DRAFT_ID = WEB_ID + WEBS,
    DUST_ID = DRAFT_ID + WEBS,
    VALVE_ID = DUST_ID + WEBS,
    FIRE_ID = VALVE_ID + PIPES,
    TORCH_ID,
    CAMERA_ID,
    NOTE_ID = CAMERA_ID + CAMERAS,
    WIND_ID = NOTE_ID + PIPES,
    STONE_ID = WIND_ID + WEBS
};

/* --- the pipes and the round door become groups --- */

#define PIPE_FACES      84
#define DOOR_FACES      4
#define PIPE_LIFT       1920    /* the gap that February 16's pipes have at this place */
#define PIPE_TIME       100     /* frames */
#define DOOR_DROP       -2474   /* the door's own height. Over it is the ledge of the arch, so it goes down */
#define DOOR_TIME       120

static const short pipe_at[PIPES][2] = { { 5230, 3724 }, { 5221, -3752 }, { -2247, 3733 }, { -2255, -3744 } };

/* The socket's lid and the ceiling round the pipe are flat, and they stay */
static int moves_up(Drm *d, long face)
{
    static const short lid[2][3] = { { -0x8000, -0x8000, -2232 }, { 0x7FFF, 0x7FFF, -2232 } };
    static const short ceiling[2][3] = { { -0x8000, -0x8000, 2233 }, { 0x7FFF, 0x7FFF, 2233 } };

    return !face_in_box(d, face, lid[0], lid[1]) && !face_in_box(d, face, ceiling[0], ceiling[1]);
}

/* The door is two flat layers, each of two faces. The frame between them has small ones */
static int is_layer(Drm *d, long face)
{
    enum { WIDTH = 2343 };
    int at[3][3], k;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at[k]);
    }

    return MAX(at[0][1], MAX(at[1][1], at[2][1])) - MIN(at[0][1], MIN(at[1][1], at[2][1])) == WIDTH;
}

/* 1, or 0 */
static int split_pipes(Drm *d)
{
    static const short door_low[3] = { 9609, -1250, -3150 }, door_high[3] = { 9869, 1105, -660 };
    int i;

    for (i = 0; i < PIPES; i++)
    {
        const short low[3] = { pipe_at[i][0] - 645, pipe_at[i][1] - 645, -2254 }, high[3] = { pipe_at[i][0] + 645, pipe_at[i][1] + 645, 2249 };

        if (faces_to_group(d, PIPE_GROUP + i, low, high, moves_up, 0) != PIPE_FACES)
        {
            return 0;
        }
    }

    return (g32(d, T(d) + T_NUMTREES) == DOOR_GROUP) && (faces_to_group(d, DOOR_GROUP, door_low, door_high, is_layer, 0) == DOOR_FACES);
}

/* --- the objects --- */

/* The tunnels go to the west, north-east and south-east from the middle of the pit */
#define MIDDLE_X        1490
#define PIT_Z           -7992
#define FLOOR_Z         -2872
static const struct
{
    short x, y;                 /* the direction, of 4096 */
    short turn;                 /* of an object that looks along it */
} tunnel[WEBS] = { { -4096, 0, 1024 }, { 2273, 3408, -383 }, { 2273, -3408, -1665 } };

#define WEB_AT          4500    /* from the middle */
#define WEB_Z           -6730
#define DRAFT_AT        1750    /* between the big pipe in the middle and the tunnel's mouth */
#define DUST_AT         2900
#define DUST_Z          -5400
#define VALVE_AT        900     /* from a pipe's middle: its axle meets the socket, which is narrower up there */

/* the place that is `reach` from the middle on the way to tunnel `i` */
static void on_way(int i, int reach, int z, short at[3])
{
    at[0] = (short)(MIDDLE_X + tunnel[i].x * reach / 4096);
    at[1] = (short)(tunnel[i].y * reach / 4096);
    at[2] = (short)z;
}

/* from a pipe to the middle of the room, along y */
static int inwards(int pipe)
{
    return (pipe_at[pipe][1] > 0) ? -1 : 1;
}

#define OBJECTS         (3 * WEBS + PIPES + 2 + CAMERAS)    /* the vampires are copies */

static void add_objects(Stage *s)
{
    /* 800 wide and 10000 high: the fifth of the kinds that the object has (PhysObDraftProperties) */
    static const short wind[] = { 19, 1, 4, 0, 0, 0 };
    static const short fire[3] = { MIDDLE_X + 1900, 0, PIT_Z }, torch[3] = { MIDDLE_X + 1700, 500, PIT_Z };
    short at[3];
    int i;

    for (i = 0; i < WEBS; i++)
    {
        on_way(i, WEB_AT, WEB_Z, at);
        stage_put(s, WEB_ID + i, "web", i + 1, at, tunnel[i].turn);
        on_way(i, DRAFT_AT, PIT_Z, at);
        put_data(s->d, stage_put(s, DRAFT_ID + i, "updraft", i + 1, at, 0), wind, COUNT(wind));
        on_way(i, DUST_AT, DUST_Z, at);
        stage_put(s, DUST_ID + i, "dust", i + 1, at, 0);
    }

    for (i = 0; i < PIPES; i++)
    {
        const short foot[3] = { pipe_at[i][0], (short)(pipe_at[i][1] + inwards(i) * VALVE_AT), FLOOR_Z };

        stage_put(s, VALVE_ID + i, "valve", i + 1, foot, (inwards(i) < 0) ? 0 : 2048);
    }

    stage_put(s, FIRE_ID, "blaze", 1, fire, 0);
    stage_put(s, TORCH_ID, "hndtrch", 1, torch, 0);
}

/* 1, or 0 */
static int add_vampires(Drm *d, Drm *disc)
{
    static const ObjectCopy vampire[VAMPIRES] =
    {
        { "wallcr", 2, 1, VAMPIRE_ID, { -4300, 1200, FLOOR_Z } }, { "wallcr", 2, 2, VAMPIRE_ID + 1, { 1500, 5600, FLOOR_Z } },
        { "wallcr", 2, 3, VAMPIRE_ID + 2, { 1500, -5400, FLOOR_Z } }, { "wallcr", 2, 4, VAMPIRE_ID + 3, { 7300, 2400, FLOOR_Z } }
    };

    return copy_objects(d, disc, vampire, VAMPIRES, NULL);
}

/* The disc has the wind in three strengths and the steam of three pipes. The fourth pipe has the first one's again, and the
 * script gives it another tone. 1, or 0. */
static int add_room_sounds(Drm *level, Bank *sounds)
{
    static const short steam[PIPES] = { 3250, 3253, 3256, 3250 }, wind[WEBS] = { 1540, 1541, 1542 };
    enum { STONE = 2312 };      /* the stone that uncut_retreat_door.c also has */
    static const short pit[3] = { MIDDLE_X, 0, -5400 }, room[3] = { MIDDLE_X, 0, 0 };
    Drm *d = &level[CATHY56];
    Bank *bank = &sounds[CATHY56];
    int i, added;

    p32(d, L_SOUNDS, 0);        /* the room was made in a copy of Zephon's */
    added = bank_seed(bank, &sounds[CATHY38]) && add_sounds(d, STONE_ID, room, &level[SKINNR14], STONE, bank, &sounds[SKINNR14]);

    for (i = 0; added && (i < PIPES); i++)
    {
        const short at[3] = { pipe_at[i][0], pipe_at[i][1], -1300 };

        added = add_sounds(d, NOTE_ID + i, at, &level[CATHY38], steam[i], bank, &sounds[CATHY38]);
    }

    for (i = 0; added && (i < WEBS); i++)
    {
        added = add_sounds(d, WIND_ID + i, pit, &level[CATHY36], wind[i], bank, &sounds[CATHY36]);
    }

    return added;
}

/* --- the scripts --- */

enum { WIND = 1, ORGAN = 2 };                   /* events, before ENDING */
/* The variables. A save can come between two statements of an action, and it does not keep the rest of the action. So a
 * load sets STRENGTH and MOVING again. */
#define WEB_GONE(i)     VARIABLE(EVENT_NO(WIND), i)
#define STRENGTH        VARIABLE(EVENT_NO(WIND), WEBS)      /* how many webs are gone */
#define WELCOMED        VARIABLE(EVENT_NO(WIND), WEBS + 1)
#define PIPE_OPEN(i)    VARIABLE(EVENT_NO(ORGAN), i)
#define MOVING          VARIABLE(EVENT_NO(ORGAN), PIPES)
#define SOUNDED         VARIABLE(EVENT_NO(ENDING), 0)
#define UNLOCKED        VARIABLE(EVENT_NO(ENDING), 1)       /* this one and the next three are for this visit only */
#define HEARD           VARIABLE(EVENT_NO(ENDING), 2)       /* the strength that the wind blows with */
#define DEADLY          VARIABLE(EVENT_NO(ENDING), 3)
#define AIR             VARIABLE(EVENT_NO(ENDING), 4)       /* how many webs of the Cathedral are gone: no web can burn while he is here */

#define OTHER_TONE      -190    /* of the fourth pipe, which has the first one's sound */
#define CHANNEL_TIME    6       /* frames. A sound has no pitch before it has a channel */
#define VOICE_ARRIVAL   475     /* RAZCAT03: "All that remained was to open each and every sounding pipe." */
#define BURN_TIME       60      /* the frames of the web's clip, and a little more */
#define NOTE_TIME       70      /* after the scene */
#define LOADING_TIME    120
#define CHOKE_WAIT      30      /* the valve turns for 23, and it can go back only after that */
#define CHOKE_TONE      -600    /* the note falls so far */
#define CHOKE_TIME      20
#define BURNED          259     /* the disc's vampires die so when the pipes of cathy38 sound */

#define TONE(pipe)      SOUND(NOTE_ID + (pipe), 0, ATTR_SET_PITCH), ((pipe) == PIPES - 1) ? OTHER_TONE : 0, 0, END      /* at once */
#define BOTH_SOUNDS(o, a)       SOUND(o, 0, a), END, SOUND(o, 1, a), END
#define MOVES(group, by, time)  OBJ(GROUP_NO(group)), ATTR(ATTR_MOVEZ), by, time, END
#define GETS_STRONGER   STRENGTH, STRENGTH, NUM(1), PLUS, SET
#define WIND_COMES(i)   GONE(WEB_ID + (i)), SHOW(DRAFT_ID + (i)), SHOW(DUST_ID + (i)), GETS_STRONGER
#define HOLDS_ALL       HOLDS_RAZIEL, GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END
#define FREES_ALL \
    CAMERA(ATTR_RESTOREMODE), END, GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, \
    PLAYER, ATTR(ATTR_STARTCONTROL), END

static void add_wind(Stage *s)
{
    enum { WAITS = 2 };
    int i;

    stage_event(s, WIND);
    WORDS(s, BECOMES(WELCOMED, 0));
    ACTION_IF(s, ROOM_LOADED, IS(WELCOMED, WAITS));
    WORDS(s, BECOMES(STRENGTH, 0));
    ACTION_IF(s, ROOM_LOADED);

    /* The game loads nothing while a line plays (STREAM_PollLoadQueue), and this one has 56 s. So the
     * sounds and the next rooms come first. */
    WORDS(s, BECOMES(WELCOMED, WAITS), TIMER(LOADING_TIME), BECOMES(WELCOMED, 1), VOICE(VOICE_ARRIVAL));
    ACTION_IF(s, HE_IS_HERE, IS(WELCOMED, 0));

    for (i = 0; i < WEBS; i++)
    {
        const int before = WIND_ID + ((i > 0) ? i - 1 : 0);

        WORDS(s, WIND_COMES(i));
        ACTION_IF(s, ROOM_LOADED, IS(WEB_GONE(i), 1));
        WORDS(s, GONE(DRAFT_ID + i), GONE(DUST_ID + i));
        ACTION_IF(s, ROOM_LOADED, IS(WEB_GONE(i), 0));
        WORDS(s, BECOMES(WEB_GONE(i), 1), TIMER(BURN_TIME), WIND_COMES(i));
        ACTION_IF(s, ANSWERS(WEB_ID + i, ATTR_INTERACTED), IS(WEB_GONE(i), 0));

        /* the wind blows with the strength of the webs that are gone, instead of the one before */
        WORDS(s, BECOMES(HEARD, i + 1), BOTH_SOUNDS(before, ATTR_STOP), BOTH_SOUNDS(WIND_ID + i, ATTR_START));
        ACTION_IF(s, IS(STRENGTH, i + 1), IS_LESS(HEARD, i + 1));
    }
}

static void add_organ(Stage *s)
{
    int i;

    stage_event(s, ORGAN);
    WORDS(s, BECOMES(MOVING, 0));
    ACTION_IF(s, ROOM_LOADED);

    for (i = 0; i < PIPES; i++)
    {
        const short x = pipe_at[i][0], y = pipe_at[i][1];
        /* past the big pipe in the middle, and far enough for the socket and the lifted rim */
        const PathKey eye[] = STILL((short)(x + ((x > MIDDLE_X) ? -4700 : 4700)), (short)(y - inwards(i) * 500), -1900), target[] = STILL(x, y, -1300);

        WORDS(s, MOVES(PIPE_GROUP + i, PIPE_LIFT, 1));
        ACTION_IF(s, ROOM_LOADED, IS(PIPE_OPEN(i), 1));
        /* a save in a choke leaves it on. This comes before ENDING locks the valves: a locked one does not turn */
        WORDS(s, OBJ(VALVE_ID + i), ATTR(ATTR_SWITCHOFF), END);
        ACTION_IF(s, ROOM_LOADED, IS(PIPE_OPEN(i), 0));

        WORDS(s, BECOMES(PIPE_OPEN(i), 1), BECOMES(MOVING, 1), TIMER(20), HOLDS_ALL);
        stage_shot(s, eye, target);
        WAIT(s, 15);
        WORDS(s, BOTH_SOUNDS(STONE_ID, ATTR_START), MOVES(PIPE_GROUP + i, PIPE_LIFT, PIPE_TIME));
        WAIT(s, PIPE_TIME / 2);
        WORDS(s, SOUND(NOTE_ID + i, 0, ATTR_START), END, TIMER(CHANNEL_TIME), TONE(i));
        WAIT(s, PIPE_TIME / 2 + 30 - CHANNEL_TIME);
        WORDS(s, FREES_ALL, TIMER(NOTE_TIME), SOUND(NOTE_ID + i, 0, ATTR_STOP), END, BECOMES(MOVING, 0));
        ACTION_IF(s, ANSWERS(VALVE_ID + i, ATTR_SWITCHTURNINGON), IS(PIPE_OPEN(i), 0), IS(AIR, CATHEDRAL_WEBS));

        WAIT(s, CHOKE_WAIT);
        WORDS(s, SOUND(NOTE_ID + i, 0, ATTR_START), END, TIMER(CHANNEL_TIME), SOUND(NOTE_ID + i, 0, ATTR_SET_PITCH), CHOKE_TONE, CHOKE_TIME, END);
        WAIT(s, CHOKE_TIME);
        WORDS(s, SOUND(NOTE_ID + i, 0, ATTR_STOP), END, OBJ(VALVE_ID + i), ATTR(ATTR_SWITCHOFF), END);
        ACTION_IF(s, ANSWERS(VALVE_ID + i, ATTR_SWITCHTURNINGON), IS(PIPE_OPEN(i), 0), IS_LESS(AIR, CATHEDRAL_WEBS));
    }
}

/* Without the pipes of the Cathedral nothing is missing here */
static void count_air(Stage *s)
{
    int i, variable;

    WORDS(s, BECOMES(AIR, uncut_way_made(WAY_CATHEDRAL) ? 0 : CATHEDRAL_WEBS));

    for (i = 0; uncut_way_made(WAY_CATHEDRAL) && (i < CATHEDRAL_WEBS); i++)
    {
        s->there = hash_unit(cathedral_web(i, &variable));
        WORDS(s, AIR, AIR, VARIABLE(EVENT_THERE(CATHEDRAL_EVENT), variable), PLUS, SET);
    }
}

static void all_notes(Stage *s, int how)
{
    int i;

    for (i = 0; i < PIPES; i++)
    {
        WORDS(s, SOUND(NOTE_ID + i, 0, how), END);
    }
}

static void all_valves(Stage *s, int how)
{
    int i;

    for (i = 0; i < PIPES; i++)
    {
        WORDS(s, OBJ(VALVE_ID + i), ATTR(how), END);
    }
}

static void add_ending(Stage *s)
{
    static const PathKey eye[] = STILL(-4900, 0, 900), target[] = STILL(3000, 0, -900);
    static const PathKey door_eye[] = STILL(6300, -1000, -1500), door_target[] = STILL(9700, 0, -1900);
    int i;

    stage_event(s, ENDING);
    WORDS(s, BECOMES(UNLOCKED, 0), BECOMES(HEARD, 0), BECOMES(DEADLY, 0));
    count_air(s);
    ACTION_IF(s, ROOM_LOADED);
    all_valves(s, ATTR_DISABLE);
    ACTION_IF(s, ROOM_LOADED, IS_LESS(STRENGTH, WEBS));
    WORDS(s, BECOMES(UNLOCKED, 1));
    all_valves(s, ATTR_ENABLE);
    ACTION_IF(s, IS(STRENGTH, WEBS), IS(UNLOCKED, 0));
    WORDS(s, MOVES(DOOR_GROUP, DOOR_DROP, 1));
    ACTION_IF(s, ROOM_LOADED, IS(SOUNDED, 1));

    WORDS(s, BECOMES(SOUNDED, 1), HOLDS_ALL);
    stage_shot(s, eye, target);
    WAIT(s, 30);
    all_notes(s, ATTR_START);
    WORDS(s, SHAKES(90, 10), TIMER(CHANNEL_TIME), TONE(PIPES - 1));
    WAIT(s, 40 - CHANNEL_TIME);
    WORDS(s, BECOMES(DEADLY, 1), TIMER(1), BECOMES(DEADLY, 0));
    WAIT(s, 150);
    stage_shot(s, door_eye, door_target);
    WAIT(s, 20);
    WORDS(s, BOTH_SOUNDS(STONE_ID, ATTR_START), MOVES(DOOR_GROUP, DOOR_DROP, DOOR_TIME));
    WAIT(s, DOOR_TIME + 30);
    all_notes(s, ATTR_STOP);
    WORDS(s, FREES_ALL);
    ACTION_IF(s, HE_IS_HERE, IS(PIPE_OPEN(0), 1), IS(PIPE_OPEN(1), 1), IS(PIPE_OPEN(2), 1), IS(PIPE_OPEN(3), 1), IS(MOVING, 0), IS(SOUNDED, 0));

    /* one action for each: a script waits forever for a vampire who is dead already */
    for (i = 0; i < VAMPIRES; i++)
    {
        WORDS(s, OBJ(VAMPIRE_ID + i), ATTR(ATTR_DESTROY), NUM(BURNED), SET);
        ACTION_IF(s, IS(DEADLY, 1), OBJ(VAMPIRE_ID + i), ATTR(ATTR_DEAD), NUM(0), AND);
    }
}

const char *pinnacle_pipes(Drm *level, Bank *sounds)
{
    static const char *const names[] = { "blaze", "dust", "hndtrch", "sphincb", "updraft", "valve", "wallcr", "web" };
    Drm *d = &level[CATHY56];
    Stage s;

    if (!split_pipes(d))
    {
        return "the pipes or the round door of cathy56 are not as expected";
    }

    name_objects(d, names, COUNT(names));

    if (!add_vampires(d, &level[CATHY38]))
    {
        return "the vampires of cathy38 are not as expected";
    }

    if (!add_room_sounds(level, sounds))
    {
        return "the sounds of cathy36, cathy38 or skinnr14 are not as expected";
    }

    stage_open(&s, d, OBJECTS, CAMERA_ID, 1);
    add_objects(&s);
    add_wind(&s);
    add_organ(&s);
    add_ending(&s);

    return stage_close(&s) ? NULL : "cathy56 has no room for the puzzle";
}
