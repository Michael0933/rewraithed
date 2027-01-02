/*
 * -uncut: the pipes of the Cathedral's Pinnacle (cathy56), which kill the last vampires. No build has
 * an object or a script in the room, so the puzzle is this port's. Its parts are the prototypes' and the
 * disc's:
 *
 *  - A web closes each of the three tunnels that bring the wind into the pit. It is April's object, from
 *    the big pipes of the Cathedral. The amplified Reaver burns it (SENSES.c).
 *  - Where a web is gone, the wind lifts a gliding Raziel out of the pit, up to the ring that he comes from.
 *    It is the disc's, and it is louder with each web (cathy36).
 *  - The valve in the niche is stuck until all three are gone. It starts the pipes (uncut_pinnacle_scene.c). Before that only
 *    a soft wind blows.
 *  - The pipes get their air from the whole Cathedral. While one of the nine webs of its sounding pipes is left
 *    (uncut_cathedral_pipes.c), they choke. With the last one the organ sounds, wherever Raziel is, and the vampires burn
 *    (uncut_last_rush.c). When that was before the valve, it sounds after the valve's scene.
 *  - Then the four big pipes are up. The socket's lid and the pipe's rim are in the room.
 *
 * The room's variables keep all of it. Called from uncut_pinnacle.c.
 */
#include "Libs/SDK.h"

#include "uncut_ending.h"
#include "uncut_pinnacle.h"
#include "uncut_pipe_views.h"

#define WEBS            PIT_TUNNELS
#define CAMERAS         2                   /* the paths of the end */

/* More UniqueIDs. Older saves have records of objects with the numbers 7409 to 7414: four valves, a fire and a torch */
enum
{
    WEB_ID = 7400,
    DRAFT_ID = WEB_ID + WEBS,
    CAMERA_ID = 7415,
    NOTE_ID = 7425,
    WIND_ID = NOTE_ID + PIPES,
    STONE_ID = WIND_ID + WEBS,
    SOFT_WIND_ID = VIEW_SOUND_ID + CATHEDRAL_WEBS,
    FLAMES_ID
};

/* --- the pipes and the round door become groups --- */

#define PIPE_FACES      84
#define DOOR_FACES      16
#define PIPE_LIFT       1920    /* the gap that February 16's pipes have at this place */
#define PIPE_TIME       100     /* frames */

static const short pipe_at[PIPES][2] = { { 5230, 3724 }, { 5221, -3752 }, { -2247, 3733 }, { -2255, -3744 } };

/* The socket's lid and the ceiling round the pipe are flat, and they stay */
static int moves_up(Drm *d, long face)
{
    static const short lid[2][3] = { { -0x8000, -0x8000, -2232 }, { 0x7FFF, 0x7FFF, -2232 } };
    static const short ceiling[2][3] = { { -0x8000, -0x8000, 2233 }, { 0x7FFF, 0x7FFF, 2233 } };

    return !face_in_box(d, face, lid[0], lid[1]) && !face_in_box(d, face, ceiling[0], ceiling[1]);
}

/* The round door. The disc's is two squares in front of the stone ring and behind it. They are three times as large as its hole,
 * so when they sink, one sees their corners on the ring. The new one is a round slab behind the ring, which hides its edge.
 * The room's block has a picture that nothing shows whole: a quarter of a round door, with a sign. */
#define SLAB            820     /* from its middle to its edge. The hole has 757 */
#define SLAB_FRONT      9867
#define SLAB_BACK       9872
#define SLAB_CORNERS    9       /* of one side: three rows from the lowest up, and each from the lowest y */

static int is_slab(Drm *d, long face)
{
    int at[3];

    face_corner(d, face, 0, at);

    return (at[0] == SLAB_FRONT) || (at[0] == SLAB_BACK);
}

/* 1, or 0 */
static int round_door(Drm *d)
{
    enum { PICTURE = 63, CUT = 17 };    /* its lines. The quarter loses its corner outside of the rim, by so many texels */
    static const short front[2][3] = { { 9609, -1250, -3150 }, { 9611, 1105, -660 } }, back[2][3] = { { 9867, -1250, -3150 }, { 9869, 1105, -660 } };
    /* the corners of the quarters, from one that is on the rim and the one in the middle, round to the cut one */
    static const unsigned char quarter[2][4][4] =
    {
        { { 5, 4, 7, 8 }, { 7, 4, 3, 6 }, { 3, 4, 1, 0 }, { 1, 4, 5, 2 } }, { { 3, 4, 7, 6 }, { 7, 4, 5, 8 }, { 5, 4, 1, 2 }, { 1, 4, 3, 0 } }
    };
    short corner[1 + 2 * SLAB_CORNERS][3] = { { 9865, 737, -1785 } };       /* the first one is the ring's, for its light */
    Quad quad[8] = { { { 0 } } };
    long entry;
    int side, i, k;

    for (i = 0; i < 2 * SLAB_CORNERS; i++)
    {
        const int column = i % 3 - 1, row = i % SLAB_CORNERS / 3 - 1, reach = SLAB - ((column * row != 0) ? CUT * SLAB / 64 : 0);

        corner[1 + i][0] = (i < SLAB_CORNERS) ? SLAB_FRONT : SLAB_BACK;
        corner[1 + i][1] = (short)(-8 + column * reach);
        corner[1 + i][2] = (short)(-1916 + row * reach);
    }

    for (i = 0; i < COUNT(quad); i++)
    {
        side = i / 4;
        quad[i].x = 160;
        quad[i].lines = PICTURE;

        for (k = 0; k < 4; k++)
        {
            quad[i].at[k] = (unsigned char)(1 + side * SLAB_CORNERS + quarter[side][i % 4][k]);
        }
    }

    if ((drop_faces(d, front[0], front[1]) != 2) || (drop_faces(d, back[0], back[1]) != 2) || !add_quads(d, corner, COUNT(corner), quad, COUNT(quad)))
    {
        return 0;
    }

    for (entry = ptr(d, T(d) + T_TEXEND) - DOOR_FACES * ENTRY_SIZE; entry < ptr(d, T(d) + T_TEXEND); entry += ENTRY_SIZE)
    {
        static const int place[3] = { 0, TEX_CORNER2, TEX_CORNER3 };
        int box[4];

        picture_box(d->body + entry, box);

        for (k = 0; k < 3; k++)
        {
            unsigned char *texel = d->body + entry + place[k];

            if ((texel[0] == box[0]) && (texel[1] == box[1]))
            {
                texel[0] += CUT;
                texel[1] += CUT;
            }
        }
    }

    return 1;
}

/* 1, or 0 */
static int split_pipes(Drm *d)
{
    static const short door_low[3] = { SLAB_FRONT, -1250, -3150 }, door_high[3] = { SLAB_BACK, 1105, -660 };
    int i;

    for (i = 0; i < PIPES; i++)
    {
        const short low[3] = { pipe_at[i][0] - 645, pipe_at[i][1] - 645, -2254 }, high[3] = { pipe_at[i][0] + 645, pipe_at[i][1] + 645, 2249 };

        if (faces_to_group(d, PIPE_GROUP + i, low, high, moves_up, 0) != PIPE_FACES)
        {
            return 0;
        }
    }

    return (g32(d, T(d) + T_NUMTREES) == DOOR_GROUP) && round_door(d) && (faces_to_group(d, DOOR_GROUP, door_low, door_high, is_slab, 0) == DOOR_FACES);
}

/* --- the objects --- */

/* The tunnels go to the west, north-east and south-east from the middle of the pit */
#define MIDDLE_X        1490
#define PIT_Z           -7992
#define IN_PIT          -5400   /* where one hears the wind */
static const struct
{
    short x, y;                 /* the direction, of 4096 */
    short turn;                 /* of an object that looks along it */
} tunnel[WEBS] = { { -4096, 0, 1024 }, { 2273, 3408, -383 }, { 2273, -3408, -1665 } };

#define WEB_AT          4500    /* from the middle */
#define WEB_Z           -6730
#define DRAFT_AT        1750    /* between the big pipe in the middle and the tunnel's mouth */
#define DUST_AT         1650
#define DUST_Z          -3300

/* the place that is `reach` from the middle on the way to tunnel `i` */
static void on_way(int i, int reach, int z, short at[3])
{
    at[0] = (short)(MIDDLE_X + tunnel[i].x * reach / 4096);
    at[1] = (short)(tunnel[i].y * reach / 4096);
    at[2] = (short)z;
}

#define OBJECTS         (3 * WEBS + CAMERAS)                /* the vampires are copies */

static void add_objects(Stage *s)
{
    /* 800 wide and 10000 high: the fifth of the kinds that the object has (PhysObDraftProperties) */
    static const short wind[] = { 19, 1, 4, 0, 0, 0 };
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
}

/* They hang on the roof and the walls, and none is there before the scene of the valve. 1, or 0. */
static int add_vampires(Drm *d, Drm *disc)
{
    enum { NOT_YET = 8 };       /* the intro's flag of an object that is there already: only a script brings it */
    static const ObjectCopy vampire[VAMPIRES] =
    {
        { "wallcr", 2, 1, VAMPIRE_ID, { MIDDLE_X, -3300, 5362 } }, { "wallcr", 2, 2, VAMPIRE_ID + 1, { 4721, -3230, 600 } },
        { "wallcr", 2, 3, VAMPIRE_ID + 2, { -1551, -3041, 2530 } }, { "wallcr", 2, 4, VAMPIRE_ID + 3, { 4531, -3041, 2527 } }
    };
    static const short turn[VAMPIRES] = { 2048, 2560, 1536, 2560 };
    int i;

    if (!copy_objects(d, disc, vampire, VAMPIRES, NULL))
    {
        return 0;
    }

    for (i = 0; i < VAMPIRES; i++)
    {
        const long it = intro_of(d, vampire[i].id);

        p16(d, it + I_TURN, turn[i]);
        p32(d, it + I_FLAGS, g32(d, it + I_FLAGS) | NOT_YET);
    }

    return 1;
}

/* a sound of the room that has the disc's marker `marker` of another one */
typedef struct
{
    short id, room, marker;
    short at[3];
    short volume, range;        /* 0 and 0: the disc's. With a volume, the range 0 is everywhere */
} RoomSound;

/* 1, or 0 */
static int add_disc_sounds(Drm *level, Bank *sounds, const RoomSound *row, int rows)
{
    Drm *d = &level[CATHY56];
    int i, k;

    for (i = 0; i < rows; i++, row++)
    {
        if (!add_sounds(d, row->id, row->at, &level[row->room], row->marker, &sounds[CATHY56], &sounds[row->room]))
        {
            return 0;
        }

        for (k = 0; (k < 2) && (row->volume != 0); k++)
        {
            const long record = last_sounds(d) + k * EVENT_SOUND_SIZE;

            d->body[record + FIELD(ObjectEventSound, maxVolume)] = (unsigned char)row->volume;
            p16(d, record + FIELD(ObjectEventSound, minVolDistance), row->range);
        }
    }

    return 1;
}

/* The disc has the wind in three strengths, and the steam of the pipes. 1, or 0. */
static int add_room_sounds(Drm *level, Bank *sounds)
{
    enum { STONE = 2312, WIND_1 = 1540, WIND_2, WIND_3 };       /* the disc's markers. uncut_retreat_door.c has the stone too */
    static const RoomSound stone[] =
    {
        { STONE_ID, SKINNR14, STONE, { MIDDLE_X, 0, 0 } }, { DOOR_STONE_ID, SKINNR14, STONE, { 9600, 0, -1916 } }
    };
    static const RoomSound wind[] =
    {
        { WIND_ID, CATHY36, WIND_1, { MIDDLE_X, 0, IN_PIT } }, { WIND_ID + 1, CATHY36, WIND_2, { MIDDLE_X, 0, IN_PIT } }, { WIND_ID + 2, CATHY36, WIND_3, { MIDDLE_X, 0, IN_PIT } },
        { SOFT_WIND_ID, CATHY36, WIND_1, { MIDDLE_X, 0, IN_PIT }, 40, 12000 }, { SCENE_WIND_ID, CATHY36, WIND_1, { MIDDLE_X, 0, IN_PIT }, 53, 0 }
    };
    static const short flames[3] = { MIDDLE_X, 0, IN_PIT };
    Drm *d = &level[CATHY56], *steam = &level[CATHY38];
    Bank *bank = &sounds[CATHY56], *steamBank = &sounds[CATHY38];
    int i;

    p32(d, L_SOUNDS, 0);        /* the room was made in a copy of Zephon's */

    if (!bank_seed(bank, steamBank) || !add_disc_sounds(level, sounds, stone, COUNT(stone)))
    {
        return 0;
    }

    for (i = 0; i < PIPES; i++)
    {
        const short at[3] = { pipe_at[i][0], pipe_at[i][1], -1300 };

        if (!add_pipe_sounds(d, NOTE_ID + i, at, organ_note[i], steam, bank, steamBank))
        {
            return 0;
        }
    }

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        short at[3];

        pipe_view_sound(i, at);

        if (!add_pipe_sounds(d, VIEW_SOUND_ID + i, at, cathedral_note(i), steam, bank, steamBank))
        {
            return 0;
        }
    }

    return add_disc_sounds(level, sounds, wind, COUNT(wind)) && add_pipe_sounds(d, FLAMES_ID, flames, 0, steam, bank, steamBank);
}

/* --- the scripts --- */

enum { WIND = 1, ORGAN, NOTES = 5, AIR_AT = 3 };    /* events, beside PINNACLE_END and PINNACLE_EVENT. Then the variable of AIR */
/* The variables. A save can come between two statements of an action, and it does not keep the rest of the action. So a
 * load sets those of one visit again. */
#define WEB_GONE(i)     VARIABLE(EVENT_NO(WIND), i)
#define STRENGTH        VARIABLE(EVENT_NO(WIND), WEBS)      /* how many webs are gone */
#define UNLOCKED        VARIABLE(EVENT_NO(PINNACLE_END), 1)     /* this one and the next two are for this visit only */
#define HEARD           VARIABLE(EVENT_NO(PINNACLE_END), 2)     /* the wind that blows: 0, SOFT, or the strength + SOFT */
#define AIR             VARIABLE(EVENT_NO(PINNACLE_END), AIR_AT)    /* how many webs of the Cathedral are gone: no web can burn while he is here */
#define PIPE_STATE(i)   VARIABLE(EVENT_NO(NOTES), i)        /* what pipe `i` does, in this visit */
#define PIPE_OPEN(i)    VARIABLE(EVENT_NO(ORGAN), i)        /* 1 in an older save for a pipe that was up */

enum { SOFT = 1 };

#define GETS_STRONGER   STRENGTH, STRENGTH, NUM(1), PLUS, SET
#define WIND_COMES(i)   GONE(WEB_ID + (i)), SHOW(DRAFT_ID + (i)), SHOW(DUST_ID + (i)), GETS_STRONGER

static void add_wind(Stage *s)
{
    int i;

    stage_event(s, WIND);
    WORDS(s, BECOMES(STRENGTH, 0));
    ACTION_IF(s, ROOM_LOADED);

    for (i = 0; i < WEBS; i++)
    {
        WORDS(s, WIND_COMES(i));
        ACTION_IF(s, ROOM_LOADED, IS(WEB_GONE(i), 1));
        WORDS(s, GONE(DRAFT_ID + i), GONE(DUST_ID + i));
        ACTION_IF(s, ROOM_LOADED, IS(WEB_GONE(i), 0));
        WORDS(s, BECOMES(WEB_GONE(i), 1), SOUND(FLAMES_ID, WEB_BURNS, ATTR_START), END, TIMER(BURN_TIME), SOUND(FLAMES_ID, WEB_BURNS, ATTR_STOP), END, WIND_COMES(i));
        ACTION_IF(s, ANSWERS(WEB_ID + i, ATTR_INTERACTED), IS(WEB_GONE(i), 0));

        /* the wind blows with the strength of the webs that are gone, instead of the one before */
        WORDS(s, BECOMES(HEARD, SOFT + 1 + i), BOTH_SOUNDS(SOFT_WIND_ID, ATTR_STOP));

        if (i > 0)
        {
            WORDS(s, BOTH_SOUNDS(WIND_ID + i - 1, ATTR_STOP));
        }

        WORDS(s, BOTH_SOUNDS(WIND_ID + i, ATTR_START));
        ACTION_IF(s, IS(STRENGTH, i + 1), IS_LESS(HEARD, SOFT + 1 + i));
    }

    WORDS(s, BECOMES(HEARD, SOFT), BOTH_SOUNDS(SOFT_WIND_ID, ATTR_START));
    ACTION_IF(s, IS(STRENGTH, 0), IS(HEARD, 0), IS(STARTED, 0));
    WORDS(s, BECOMES(HEARD, SOFT + 1), BOTH_SOUNDS(SOFT_WIND_ID, ATTR_STOP), BOTH_SOUNDS(WIND_ID, ATTR_START));
    ACTION_IF(s, IS(STRENGTH, 0), IS_LESS(HEARD, SOFT + 1), IS(SCENE, SCENE_OVER));
}

/* What each pipe does, from the state of the puzzle */
static void add_notes(Stage *s)
{
    int i;

    stage_event(s, NOTES);

    for (i = 0; i < PIPES; i++)
    {
        const int marker = NOTE_ID + i;

        WORDS(s, BECOMES(PIPE_STATE(i), SILENT));
        ACTION_IF(s, ROOM_LOADED);
        WORDS(s, BECOMES(PIPE_STATE(i), CHOKES), PIPE_CHOKES(marker));
        ACTION_IF(s, SCENE, NUM(VAMPIRES_COME), AT_LEAST, END, IS(PIPE_STATE(i), SILENT), IS_LESS(AIR, CATHEDRAL_WEBS));
        WORDS(s, BECOMES(PIPE_STATE(i), CLEAR), PIPE_CLEARS(marker));
        ACTION_IF(s, IS(SOUNDED, 1), IS_LESS(PIPE_STATE(i), CLEAR));
    }
}

/* The valve is not needed again in a save with an open pipe. Each pipe had a valve of its own */
static void add_old_saves(Stage *s)
{
    int i;

    stage_event(s, ORGAN);

    for (i = 0; i < PIPES; i++)
    {
        WORDS(s, BECOMES(STARTED, 1));
        ACTION_IF(s, ROOM_LOADED, IS(PIPE_OPEN(i), 1));
    }
}

static void lift_pipes(Stage *s, int time)
{
    int i;

    for (i = 0; i < PIPES; i++)
    {
        WORDS(s, MOVES(PIPE_GROUP + i, PIPE_LIFT, time));
    }
}

static void add_ending(Stage *s)
{
    static const PathKey eye[] = STILL(-4900, 0, 900), target[] = STILL(3000, 0, -900);

    stage_event(s, PINNACLE_END);
    WORDS(s, BECOMES(UNLOCKED, 0), BECOMES(HEARD, 0));

    if (uncut_way_made(WAY_CATHEDRAL))
    {
        cathedral_count(s, PINNACLE_END, AIR_AT);
    }
    else
    {
        WORDS(s, BECOMES(AIR, CATHEDRAL_WEBS));         /* nothing is missing */
    }

    ACTION_IF(s, ROOM_LOADED);
    WORDS(s, OBJ(NICHE_VALVE_ID), ATTR(ATTR_DISABLE), END);
    ACTION_IF(s, ROOM_LOADED);
    WORDS(s, BECOMES(UNLOCKED, 1), OBJ(NICHE_VALVE_ID), ATTR(ATTR_ENABLE), END);
    ACTION_IF(s, IS(STRENGTH, WEBS), IS(STARTED, 0), IS(UNLOCKED, 0));
    lift_pipes(s, 1);
    ACTION_IF(s, ROOM_LOADED, IS(SOUNDED, 1));

    s->there = hash_unit("cathy56");
    WORDS(s, HOLDS_ALL);
    stage_shot(s, eye, target);
    WAIT(s, 30);
    WORDS(s, BOTH_SOUNDS(STONE_ID, ATTR_START));
    lift_pipes(s, PIPE_TIME);       /* to their place: in an older save they are there already */
    WAIT(s, PIPE_TIME / 2);
    WORDS(s, SHAKES(90, 10));
    WAIT(s, 40);
    WORDS(s, BECOMES(SOUNDED, 1), RAZIEL_ASKS(ENDING_NEARS));
    WAIT(s, 150);
    WORDS(s, BECOMES(ENDING_PLAYED, 1), RAZIEL_ASKS(ENDING_TO_BRIDGE), TIMER(10), FREES_ALL);       /* without the ending's rooms he goes on here */
    ACTION_IF(s, ENDING_STARTS(AIR), IS(SCENE, SCENE_OVER));
}

const char *pinnacle_pipes(Drm *level, Bank *sounds)
{
    static const char *const names[] = { "dust", "sphincb", "updraft", "valve", "wallcr", "web" };
    Drm *d = &level[CATHY56];
    char name[16];
    Stage s;
    int i;

    if (!split_pipes(d))
    {
        return "the pipes or the round door of cathy56 are not as expected";
    }

    name_objects(d, names, COUNT(names));

    for (i = 0; pipe_views_made() && (i < PIPE_ROOMS); i++)
    {
        pipe_view_name(i, name, sizeof(name));
        hide_doorway(d, VIEW_DOORWAY + i, name, 1);
    }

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
    add_old_saves(&s);
    add_ending(&s);
    add_notes(&s);

    return (stage_close(&s) && pinnacle_scene(d, &level[TREAT14])) ? NULL : "cathy56 has no room for the puzzle";
}
