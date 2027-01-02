/*
 * -uncut: the big sounding pipes of the Silenced Cathedral, and the webs in them. April's Cathedral
 * has them in seven rooms. The retail game has the two of cathy8, with no web, and walls in the others.
 *
 *  - The retail room stays. Only the pipe is April's: its mouth, the tunnel, and the shaft that ends it.
 *    The retail rooms have nearly all of its pictures.
 *  - cathy19 and cathy65 are a ring round the great fans. The retail game has its north half only. April's
 *    south half has the second pipe of cathy19.
 *  - cathy68's pipe is behind a gate that Raziel passes in the spectral realm, and a hand torch is in a
 *    corridor beside it. The wall before cathy67's pipe has loose bricks, which the Force breaks.
 *  - cathy13, the block puzzle on the way, has no pipe. It has two hand torches, as in April: in the
 *    retail game he finds no weapon there. Each one is in a holder on the wall, both from the retail game's cathy69.
 *  - A lit torch or the Fire Reaver burns a web (SENSES.c). April's scripts wait for an event that the
 *    game does not send.
 *  - The pipes are silent until the valve of the Pinnacle starts them. From then on they sound: a pipe with a web
 *    chokes, and a clear one has its note.
 *  - When the nine webs are gone and the valve runs, the organ of the Pinnacle sounds, and one hears it here. This is the
 *    first shot of the ending (uncut_ending.h).
 *  - In a pipe the camera tilts, as in April.
 *
 * The last room of the way, the Cathedral's Pinnacle, asks if all webs are gone (uncut_pinnacle_pipes.c). The organ kills
 * the vampires that hunt Raziel (uncut_last_rush.c).
 * Called from uncut_routes.c.
 */
#include <math.h>
#include <string.h>

#include "Libs/SDK.h"

#include "uncut_cathedral.h"
#include "uncut_ending.h"
#include "uncut_routes.h"
#include "uncut_stage.h"

/* the files of the way, in the order of its list */
enum
{
    CATHY8, CATHY38, CATHY40, CATHY67, CATHY68, CATHY69, CATHY19, CATHY65,
    CATHY70, CATHY15, CATHY49,  /* they show cathy68's gate, */
    CATHY21, CATHY24, CATHY33,  /* and these the ring */
    APRIL_CATHY8, APRIL_CATHY38, APRIL_CATHY40, APRIL_CATHY67, APRIL_CATHY68, APRIL_CATHY69, APRIL_CATHY19,
    SOUTH_CATHY19,              /* April's cathy19 again, as take_some_faces changes it */
    APRIL_CATHY65,
    WEB, SCBRICK,               /* April's objects */
    CATHY13,                    /* the block puzzle, */
    CATHY12, CATHY18,           /* the rooms beside it, */
    TORCH_CATHY69,              /* and the disc's cathy69 again, for its torch and the holder */
    PILLARS9,                   /* for a rumble */
    CATHEDRAL_FILES
};

/* --- textures ---
 * share_pictures finds those that the retail rooms have. The rest: */

#define RING_FLOOR(room, x, y, clutY, toX, toY, toClutX, toClutY)  { x, y, 64, 64, 0, 384, clutY, toX, toY, toClutX, toClutY, 0, room }
#define APRIL_VAULT     ((1 << APRIL_CATHY19) | (1 << SOUTH_CATHY19))
#define APRIL_RING      (APRIL_VAULT | (1 << APRIL_CATHY65))
#define APRIL_HALLS     ((1 << APRIL_CATHY67) | (1 << APRIL_CATHY68) | (1 << APRIL_CATHY69))
#define HALLS           ((1 << CATHY67) | (1 << CATHY68) | (1 << CATHY69) | (1 << CATHY70) | (1 << CATHY15) | (1 << CATHY49))
#define BLOCK_PUZZLE    ((1 << CATHY13) | (1 << CATHY12) | (1 << CATHY18))
#define RING            ((1 << CATHY19) | (1 << CATHY65) | (1 << CATHY21) | (1 << CATHY24))

static const ImageMove moves[] =
{
    /* the retail game's floor of the ring in place of April's */
    RING_FLOOR(APRIL_RING, 272, 128, 135, 336, 64, 432, 247),
    RING_FLOOR(APRIL_RING, 272, 64, 136, 16, 128, 432, 242),
    RING_FLOOR(APRIL_RING, 272, 0, 137, 48, 0, 416, 216),
    RING_FLOOR(APRIL_RING, 432, 128, 138, 80, 0, 80, 195),
    RING_FLOOR(APRIL_RING, 432, 64, 139, 16, 192, 432, 241),
    RING_FLOOR(APRIL_RING, 432, 0, 140, 48, 64, 416, 215),
    RING_FLOOR(APRIL_RING, 496, 192, 141, 448, 128, 432, 250),
    RING_FLOOR(APRIL_RING, 496, 128, 142, 336, 0, 432, 248),
    /* the retail game's plaster in place of April's, in the three halls */
    { 112, 0, 64, 64, 0, 384, 132, 176, 128, 416, 201, 0, APRIL_HALLS },
    /* the bricks and the frame of cathy19's pipes, at places that nothing shows in the rooms beside them */
    { 0, 0, 64, 64, 0, 384, 232, 0, 0, 80, 244, RING, APRIL_VAULT },
    { 304, 192, 64, 64, 0, 384, 233, 320, 192, 80, 245, RING, APRIL_VAULT },
    { 400, 192, 64, 64, 0, 384, 235, 368, 64, 80, 246, RING, APRIL_VAULT },
    { 400, 128, 64, 64, 0, 384, 236, 368, 128, 80, 247, RING, APRIL_VAULT },
    { 64, 64, 64, 64, 0, 384, 237, 368, 192, 80, 248, RING, APRIL_VAULT },
    { 176, 0, 64, 64, 0, 384, 238, 384, 0, 80, 249, RING, APRIL_VAULT },
    /* cathy68's gate, which the rooms beside it show */
    { 400, 192, 64, 64, 0, 336, 255, 112, 192, 432, 133, HALLS, 1 << APRIL_CATHY68 },
    { 320, 0, 64, 64, 0, 336, 254, 192, 128, 432, 134, HALLS, 1 << APRIL_CATHY68 },
    { 320, 64, 64, 64, 0, 336, 253, 336, 0, 432, 135, HALLS, 1 << APRIL_CATHY68 },
    { 320, 128, 64, 64, 0, 96, 231, 336, 64, 432, 136, HALLS, 1 << APRIL_CATHY68 },
    /* the holder of cathy69's torch, and the plate under it */
    { 160, 0, 64, 64, 0, 432, 230, 256, 0, 432, 204, BLOCK_PUZZLE, 1 << TORCH_CATHY69 },
    { 176, 0, 64, 64, 0, 416, 224, 240, 0, 432, 202, BLOCK_PUZZLE, 1 << TORCH_CATHY69 },
    { 336, 128, 64, 64, 0, 432, 246, 240, 64, 432, 203, BLOCK_PUZZLE, 1 << TORCH_CATHY69 }
};

/* cathy33 is over the ring. Its block has no place for them, so there they show in one colour */
#define PLAIN(x, y, clutY)  { CATHY19, 1 << CATHY33, x, y, 16, 64, 80, clutY, 16 }
static const SharedImage plain[] =
{
    PLAIN(0, 0, 244), PLAIN(320, 192, 245), PLAIN(368, 64, 246), PLAIN(368, 128, 247), PLAIN(368, 192, 248), PLAIN(384, 0, 249)
};

/* --- April's walls --- */

#define RING_MIDDLE     12800   /* in y, of cathy19 and cathy65 */

/* cathy40: what is in the plane of the wall with the mouth, or behind it */
static int behind_nest(Drm *d, long face)
{
    static const double look[2] = { 0.737, -0.676 };
    enum { AT = -20, SLACK = 40 };
    int at[3], k, behind = 1;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);
        behind = behind && (at[0] * look[0] + at[1] * look[1] < AT + SLACK);
    }

    return behind;
}

/* cathy67: the round wall and what is behind it, up to the glass wall. The pipes along the wall and the door beside the mouth are nearer to the middle. */
static int behind_ring(Drm *d, long face)
{
    static const short lowest[3] = { -0x8000, -0x8000, -0x8000 }, glass[3] = { -3890, 4945, 0x7FFF };
    enum { WALL = 6270 };
    int at[3], k, behind = 1;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);
        behind = behind && (hypot(at[0], at[1]) >= WALL);
    }

    return behind && !face_in_box(d, face, lowest, glass);
}

/* cathy19: the fans' room is in the middle of the ring. April has it in another terrain group. */
static int outside_fans(Drm *d, long face)
{
    enum { MIDDLE_X = -2118, ROOM = 2700 };
    int at[3], k, inside = 1;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);
        inside = inside && (hypot(at[0] - MIDDLE_X, at[1] - RING_MIDDLE) < ROOM);
    }

    return !inside;
}

/* cathy65: the floor round the middle is the retail game's */
static int not_floor(Drm *d, long face)
{
    static const short low[3] = { -0x8000, -0x8000, -0x8000 }, high[3] = { -9515, 0x7FFF, 6465 };

    return !face_in_box(d, face, low, high);
}

typedef struct
{
    short room, april;
    int shift[3];               /* from April's place to this one */
    short low[3], high[3];
    int (*goes)(Drm *d, long face);
    short touch[2];             /* April's triggers in the mouth: into the pipe, and out of it */
    short like;                 /* 1: the light of the north half, on the other side of the ring */
} PipeWall;

/* A pipe comes before the ring that has its light */
static const PipeWall walls[] =
{
    { CATHY38, APRIL_CATHY38, { 0, 0, 0 }, { -4230, 11080, 5280 }, { 2450, 18590, 14460 }, NULL, { 315, 314 } },
    { CATHY40, APRIL_CATHY40, { -2708, -27403, -9598 }, { -12450, -8680, 640 }, { -2490, -1830, 9760 }, behind_nest, { 313, 312 } },
    { CATHY67, APRIL_CATHY67, { 0, 0, 0 }, { -6640, 4090, -1790 }, { -300, 14620, 7460 }, behind_ring, { 307, 306 } },
    { CATHY68, APRIL_CATHY68, { 0, 0, 0 }, { 7840, -1510, 130 }, { 16350, 7850, 9380 }, NULL, { 303, 302 } },
    { CATHY69, APRIL_CATHY69, { -14711, -27, -1554 }, { -5900, -12870, 1360 }, { -1080, -5320, 10020 }, NULL, { 301, 300 } },
    { CATHY19, APRIL_CATHY19, { 0, 0, 0 }, { -1760, 17910, 6675 }, { 4370, 26000, 15210 }, NULL, { 308, 309 } },
    { CATHY19, SOUTH_CATHY19, { 0, 0, 0 }, { -2620, -400, 6130 }, { 4370, 11070, 15210 }, outside_fans, { 311, 310 }, 1 },
    { CATHY65, APRIL_CATHY65, { 0, 0, 0 }, { -12100, 5600, 4700 }, { -1600, 12150, 10600 }, not_floor, { 0 }, 1 }
};

/* The new corners from `first` on have the light of the retail wall that is nearest. A pipe gets darker from its mouth on, as in
 * April. Its mouth is where the two builds have the same corner. */
#define LEAST           0.4     /* of the light at the mouth */
static int darken_pipe(Drm *d, Drm *april, long first, long faces)
{
    const long corners = ptr(d, T(d) + T_VERTICES), last = g32(d, T(d) + T_NUMVERTICES);
    double mouth = 0, far, share;
    int at[3], light[6], theirs[6], rim = 0, pass, k;
    long v;

    for (pass = 0; pass < 2; pass++)
    {
        for (v = first; (v < last) && !d->bad; v++)
        {
            read_place(d, corners + v * VERTEX_SIZE, at);
            get_light(april, nearest_corner(april, g32(april, T(april) + T_NUMFACES), at, &far), theirs);
            share = theirs[0] + theirs[1] + theirs[2];

            if (pass == 0)
            {
                nearest_corner(d, faces, at, &far);
                mouth += (far == 0) ? share : 0;
                rim += (far == 0);
                continue;
            }

            share = LEAST + (1 - LEAST) * MIN(share * rim / mouth, 1);
            get_light(d, v, light);

            for (k = 0; k < 3; k++)         /* not in the spectral realm: the fog there is lighter than a dark pipe */
            {
                light[k] = stage_round(light[k] * share);
            }

            put_light(d, v, light);
        }

        if (mouth <= 0)
        {
            return 0;
        }
    }

    return !d->bad && !april->bad;
}

/* The corners in the box have the light of the ring's north half, also the old ones: it was dark where the retail wall was */
static int light_ring(Drm *d, const short low[3], const short high[3], long faces)
{
    long v;

    for (v = 0; (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        int at[3], light[6], k, in = 1;
        double far;

        read_place(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE, at);

        for (k = 0; k < 3; k++)
        {
            in = in && (at[k] >= low[k]) && (at[k] <= high[k]);
        }

        at[1] = 2 * RING_MIDDLE - at[1];

        if (in)
        {
            get_light(d, nearest_corner(d, faces, at, &far), light);
            put_light(d, v, light);
        }
    }

    return !d->bad;
}

static int copy_touches(Drm *level, const PipeWall *w)
{
    Drm *d = &level[w->room], *april = &level[w->april];

    return (w->touch[0] == 0) || (copy_trigger(d, april, w->touch[0], w->shift) && copy_trigger(d, april, w->touch[1], w->shift));
}

/* The south half goes on from cathy19 into cathy65. 1, or 0. */
static int join_ring(Drm *level)
{
    enum { SOUTH = 200, THERE = 203 };    /* cathy19's doorways, and cathy65's. */
    static const int same_place[3];
    Drm *a = &level[CATHY19], *b = &level[CATHY65];

    return copy_trigger(a, &level[SOUTH_CATHY19], SOUTH, same_place) && copy_trigger(b, &level[APRIL_CATHY65], THERE, same_place) &&
        link_doorway(a, SOUTH, "cathy65", THERE) && link_doorway(b, THERE, "cathy19", SOUTH);
}

static int open_wall(Drm *level, const PipeWall *w)
{
    Drm *d = &level[w->room], *april = &level[w->april];
    const long first = g32(d, T(d) + T_NUMVERTICES), faces = g32(d, T(d) + T_NUMFACES);

    return take_some_faces(d, april, w->low, w->high, w->shift, w->goes) &&
        (w->like ? light_ring(d, w->low, w->high, faces) : darken_pipe(d, april, first, faces));
}

/* Corners that go to their place for April's walls. 1, or 0. */
static int fit_walls(Drm *level)
{
    /* April has a crack over the mouth in cathy69 */
    static const CornerMove crack = { { -2285, -5944, 4190 }, { 0, 24, 11 } };
    enum { ROWS = 9, FLOOR = -1781 };
    CornerMove end[ROWS];
    int i;

    /* April's alcove in cathy67 reaches 220 past the glass wall that the retail game has beside it. Its end goes to the
     * glass, and with it the old wall on the other side. */
    for (i = 0; i < ROWS; i++)
    {
        end[i] = (CornerMove){ { -3895, 4939, (short)(FLOOR + i * 640 - (i > 2)) }, { 177, 131, 0 } };
    }

    return move_corners(&level[CATHY69], 0, &crack, 1, 0) && move_corners(&level[CATHY67], 0, end, ROWS, 0);
}

/* --- the webs --- */

enum { BRICK_ID = PIPE_WEB_ID + CATHEDRAL_WEBS, TORCH_ID, SOUND_ID, BLOCK_TORCH_ID = 7661, CHORD_ID = 7765 };       /* UniqueIDs */

typedef struct
{
    short room, april, num;     /* the web's number there */
    short wall;                 /* its place in walls[], or -1: the pipe is the retail game's */
    short note;
    short stand[3];             /* where Raziel stands in the ending, before the web */
    short way[3][3];            /* and the camera's way out of the pipe */
} Web;

/* The webs of one room are beside each other. The notes are C, D, E, F, G, A and the C over them. The second pipes of cathy8 and
 * cathy19 are an octave lower. */
static const Web webs[CATHEDRAL_WEBS] =
{
    { CATHY8, APRIL_CATHY8, 1, -1, 120, { -10000, 4667, 19173 }, { { -8426, 5731, 19633 }, { -7348, 6458, 19273 }, { -5608, 7634, 19123 } } },
    { CATHY8, APRIL_CATHY8, 2, -1, -452, { -9900, 17142, 19141 }, { { -8471, 15890, 19601 }, { -7494, 15032, 19241 }, { -5537, 14271, 19091 } } },
    { CATHY38, APRIL_CATHY38, 1, 0, -116, { -850, 15330, 6930 }, { { -2420, 16830, 7330 }, { -3700, 18270, 7480 }, { -5150, 20750, 7620 } } },
    { CATHY40, APRIL_CATHY40, 1, 1, -5, { -8665, -5377, 2348 }, { { -7307, -6706, 2808 }, { -5949, -8035, 2798 }, { -4448, -9504, 3048 } } },
    { CATHY67, APRIL_CATHY67, 1, 2, -344, { -4295, 10493, 66 }, { { -3740, 8676, 526 }, { -3360, 7432, 866 }, { -1506, 6446, 1116 } } },
    { CATHY68, APRIL_CATHY68, 1, 3, 337, { 11858, -49, 1841 }, { { 9959, -123, 2301 }, { 9000, -160, 2600 }, { 8000, -200, 2500 } } },
    { CATHY69, APRIL_CATHY69, 1, 4, -260, { -3143, -8434, 2454 }, { { -2285, -6739, 2914 }, { -1697, -5580, 2904 }, { -164, -4144, 2754 } } },
    { CATHY19, APRIL_CATHY19, 1, 5, -167, { 1474, 21871, 7802 }, { { 583, 20193, 8262 }, { 415, 18810, 8602 }, { 125, 16730, 8452 } } },
    { CATHY19, APRIL_CATHY19, 2, 6, -595, { 1461, 4041, 7685 }, { { 646, 5757, 8145 }, { 89, 6932, 8135 }, { -812, 8829, 8385 } } }
};

/* the event's variables */
#define BURNED(web)     VARIABLE(EVENT_NO(CATHEDRAL_EVENT), (web))      /* the first or the second web of the room */
#define BRICKS_GONE     VARIABLE(EVENT_NO(CATHEDRAL_EVENT), 2)
#define HEARD(web)      VARIABLE(EVENT_NO(CATHEDRAL_EVENT), 3 + (web))  /* what its pipe does, in this visit only */

#define ORGAN_EVENT     10      /* of the seven rooms */
#define WEBS_GONE       VARIABLE(EVENT_NO(ORGAN_EVENT), 0)      /* in the whole Cathedral, after the last fire here */
#define LAST_WEB        VARIABLE(EVENT_NO(ORGAN_EVENT), 1)      /* the room's web that burned last, in this visit */

static int is_second(int i)
{
    return (i > 0) && (webs[i - 1].room == webs[i].room);
}

const char *cathedral_web(int i, int *variable)
{
    *variable = is_second(i);

    return cathedral_route.file[webs[i].room].name;
}

void cathedral_count(Stage *s, int event, int variable)
{
    int i, web;

    WORDS(s, BECOMES(VARIABLE(EVENT_NO(event), variable), 0));

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        s->there = hash_unit(cathedral_web(i, &web));
        WORDS(s, VARIABLE(EVENT_NO(event), variable), VARIABLE(EVENT_NO(event), variable), VARIABLE(EVENT_THERE(CATHEDRAL_EVENT), web), PLUS, SET);
    }
}

int cathedral_note(int i)
{
    return webs[i].note;
}

const short organ_note[ORGAN_PIPES] = { -452, -344, -167, 120 };       /* A, C, E, A */

typedef struct
{
    int pitch, volume;
} PipeSound;

/* a marker with four forms of the steam of cathy38's pipes: 1, or 0 */
static int add_steam(Drm *d, long id, const short at[3], const PipeSound state[PIPE_SOUNDS], Drm *cathy38, Bank *bank, const Bank *cathy38Bank)
{
    enum { STEAM = 3250, HEADER = 4 };      /* cathy38's marker, with one sound */
    long old, data;
    int i;

    if (!add_sounds(d, id, at, cathy38, STEAM, bank, cathy38Bank))
    {
        return 0;
    }

    data = append(d, HEADER + PIPE_SOUNDS * EVENT_SOUND_SIZE);
    old = last_sounds(d) - HEADER;

    if (d->bad)
    {
        return 0;
    }

    memcpy(d->body + data, d->body + old, HEADER);
    d->body[data + 2] = PIPE_SOUNDS;

    for (i = 0; i < PIPE_SOUNDS; i++)
    {
        const long record = data + HEADER + i * EVENT_SOUND_SIZE;

        memcpy(d->body + record, d->body + old + HEADER, EVENT_SOUND_SIZE);
        p16(d, record + FIELD(ObjectEventSound, pitch), state[i].pitch);
        d->body[record + FIELD(ObjectEventSound, maxVolume)] = (unsigned char)state[i].volume;
    }

    p32(d, ptr(d, L_SOUND_LIST) + (g32(d, L_SOUNDS) - 1) * SFXMKR_SIZE, data);

    return !d->bad;
}

int add_pipe_sounds(Drm *d, long id, const short at[3], int note, Drm *cathy38, Bank *bank, const Bank *cathy38Bank)
{
    enum { FLAMES = 46 };                               /* the crackle of burning monsters */
    const int wavers = (1024 + note) / 2 - 1024;        /* 1024 is the sample's own pitch */
    const PipeSound state[PIPE_SOUNDS] = { { note, 90 }, { wavers, 62 }, { wavers + 10, 62 }, { -300, 85 } };

    if (!add_steam(d, id, at, state, cathy38, bank, cathy38Bank))
    {
        return 0;
    }

    p16(d, last_sounds(d) + WEB_BURNS * EVENT_SOUND_SIZE + SIZE(ObjectEventSound), FLAMES);

    return !d->bad;
}

/* The web is gone for ever */
static void add_web(Stage *s, int i)
{
    const int web = PIPE_WEB_ID + i, sound = SOUND_ID + i, var = is_second(i);

    s->there = hash_unit("cathy56");
    WORDS(s, BECOMES(HEARD(var), SILENT));
    ACTION_IF(s, ROOM_LOADED);
    WORDS(s, GONE(web));
    ACTION_IF(s, ROOM_LOADED, IS(BURNED(var), 1));
    WORDS(s, BECOMES(BURNED(var), 1), SOUND(sound, WEB_BURNS, ATTR_START), END, TIMER(BURN_TIME), GONE(web), SOUND(sound, WEB_BURNS, ATTR_STOP), END);
    WORDS(s, BECOMES(LAST_WEB, var));
    cathedral_count(s, ORGAN_EVENT, 0);
    ACTION_IF(s, ANSWERS(web, ATTR_INTERACTED), IS(BURNED(var), 0));
    s->there = hash_unit("cathy56");
    WORDS(s, BECOMES(HEARD(var), CHOKES), PIPE_CHOKES(sound));
    ACTION_IF(s, IS(PIPES_STARTED, 1), IS(BURNED(var), 0), IS(HEARD(var), SILENT));
    WORDS(s, BECOMES(HEARD(var), CLEAR), PIPE_CLEARS(sound));
    ACTION_IF(s, IS(PIPES_STARTED, 1), IS(BURNED(var), 1), IS_LESS(HEARD(var), CLEAR));
}

/* The camera goes out of the pipe. It looks at the web first, then at him, and then at the mouth of the pipe */
static void look_back(Stage *s, const Web *w, const short web[3])
{
    enum { HEAD = 420, CHEST = 270, IN_PIPE = 65, OUT_OF_IT = 85 };
    const PathKey eye[] =
    {
        { IN_PIPE, { w->way[0][0], w->way[0][1], w->way[0][2] } }, { OUT_OF_IT, { w->way[1][0], w->way[1][1], w->way[1][2] } }, { 0, { w->way[2][0], w->way[2][1], w->way[2][2] } }
    };
    const PathKey aim[] =
    {
        { IN_PIPE, { web[0], web[1], (short)(w->stand[2] + HEAD) } }, { OUT_OF_IT, { w->stand[0], w->stand[1], (short)(w->stand[2] + HEAD) } },
        { 0, { w->way[0][0], w->way[0][1], (short)(w->stand[2] + CHEST) } }
    };

    stage_shot(s, eye, aim);
}

/* The organ of the Pinnacle, from the pipe with web `i`. It sounds after the last fire, or when an older save comes here with no web left.
 * The camera goes back out of the pipe, and the ending starts. Without the ending's rooms he goes on here.
 * The hunters burn at the first note, and their cries take the voices: so each sound starts again. */
static void add_organ(Stage *s, int i)
{
    enum { NOTE_TICKS = 34, FIRST_NOTE = 8, SHOT_END = 150, JUMPS = 10 };
    static const struct { short tick, ticks, strength; } shake[] = { { 40, 29, 4 }, { 70, 34, 7 }, { 105, 44, 12 } };
    const int first = is_second(i) ? i - 1 : i, chord = CHORD_ID + first, rumble = ENDING_RUMBLE_ID + first, stands = ENDING_PIPE_ID + 3 * i;
    const Web *w = &webs[i];
    StageStart start[ORGAN_PIPES + 1];
    short web[3];
    int now = 0, k;

    for (k = 0; k < ORGAN_PIPES; k++)
    {
        start[k] = (StageStart){ chord, k, FIRST_NOTE + k * NOTE_TICKS };
    }

    start[k] = (StageStart){ rumble, 0, 0 };
    intro_place(s->d, intro_of(s->d, PIPE_WEB_ID + i), web);
    stage_event(s, ORGAN_EVENT);

    if (!is_second(i))
    {
        WORDS(s, BECOMES(LAST_WEB, 0));
        cathedral_count(s, ORGAN_EVENT, 0);
        ACTION_IF(s, ROOM_LOADED);
    }

    s->there = hash_unit("cathy56");
    WORDS(s, BECOMES(ORGAN_SOUNDED, 1), HOLDS_RAZIEL, TIMER(1));
    stage_stand(s, STAGE_RAZIEL, stands);
    look_back(s, w, web);
    stage_fog(s, 9000, 26000);
    WORDS(s, RAZIEL_ASKS(ENDING_NEARS), RAZIEL_ASKS(ENDING_LIGHTS));

    for (k = 0; k < COUNT(shake); k++)
    {
        stage_keep_sounding(s, &now, shake[k].tick, start, COUNT(start));
        WORDS(s, SHAKES(shake[k].ticks, shake[k].strength));
    }

    stage_keep_sounding(s, &now, SHOT_END, start, COUNT(start));
    WORDS(s, BECOMES(ENDING_PLAYED, 1), RAZIEL_ASKS(ENDING_TO_BRIDGE), TIMER(JUMPS));

    for (k = 0; k < ORGAN_PIPES; k++)
    {
        WORDS(s, SOUND(chord, k, ATTR_STOP), END);
    }

    stage_fog_back(s);
    WORDS(s, SOUND(rumble, 0, ATTR_STOP), END, FREES_RAZIEL);
    ACTION_IF(s, ENDING_STARTS(WEBS_GONE), IS(LAST_WEB, is_second(i)));
}

/* April's tilt of the camera in a pipe. This port leaves out April's mode statements: the way in saves no mode, so the
 * way out would take the mode of an older scene. */
static void add_camera(Stage *s, const short touch[2])
{
    enum { TILT = -20 };

    WORDS(s, CAMERA(ATTR_TILT), NUM(TILT), SET);
    ACTION_IF(s, ANSWERS(SIGNAL_NO(touch[0]), ATTR_CROSSED));
    WORDS(s, CAMERA(ATTR_TILT), NUM(0), SET);
    ACTION_IF(s, ANSWERS(SIGNAL_NO(touch[1]), ATTR_CROSSED));
}

/* 1, or 0 */
static int fill_pipe(Drm *level, Bank *sounds, int i)
{
    const Web *w = &webs[i];
    const int *shift = (w->wall >= 0) ? walls[w->wall].shift : NULL;
    const ObjectCopy web = { "WEB", w->num, 0, PIPE_WEB_ID + i };
    Drm *d = &level[w->room];
    Bank *bank = &sounds[w->room];
    short at[3];
    Stage s;

    if (!copy_objects(d, &level[w->april], &web, 1, shift))
    {
        return 0;
    }

    intro_place(d, intro_of(d, PIPE_WEB_ID + i), at);

    if (!add_pipe_sounds(d, SOUND_ID + i, at, w->note, &level[CATHY38], bank, &sounds[CATHY38]))
    {
        return 0;
    }

    if (!is_second(i))
    {
        static const StageSound rumble = { ENDING_DEEP, DEEP_PITCH, 53 };
        StageSound chord[ORGAN_PIPES];
        int k;

        for (k = 0; k < ORGAN_PIPES; k++)
        {
            chord[k] = (StageSound){ ENDING_WHISTLE, organ_note[k], 56 };
        }

        stage_sounds(d, CHORD_ID + i, at, chord, ORGAN_PIPES);
        stage_sounds(d, ENDING_RUMBLE_ID + i, at, &rumble, 1);

        if (!bank_add(bank, &sounds[PILLARS9], ENDING_DEEP))
        {
            return 0;
        }

        add_object_name(d, "WEB");         /* as April's rooms have it */
    }

    stage_open(&s, d, 3, ENDING_PIPE_ID + 3 * i + 1, 900 + 2 * i);
    s.soft = 1;
    stage_put(&s, ENDING_PIPE_ID + 3 * i, "marker", 900 + i, w->stand, stage_turn(w->stand, at));
    stage_event(&s, CATHEDRAL_EVENT);
    add_web(&s, i);

    if (w->wall >= 0)
    {
        add_camera(&s, walls[w->wall].touch);
    }

    add_organ(&s, i);

    return stage_close(&s);
}

/* cathy67's loose bricks, and the torch behind cathy68's gate. 1, or 0. */
static int add_things(Drm *level)
{
    static const ObjectCopy brick = { "scbrick", 1, 0, BRICK_ID }, torch = { "hndtrch", 0, 0, TORCH_ID };
    static const short force[] = { ATTR_FORCED, ATTR_AMPLIFIEDFORCED };     /* before the Force Glyph, and after it */
    enum { TO_PIECES = 5 };
    Drm *d = &level[CATHY67];
    Stage s;
    int i;

    if (!copy_objects(d, &level[APRIL_CATHY67], &brick, 1, NULL) || !copy_objects(&level[CATHY68], &level[APRIL_CATHY68], &torch, 1, NULL))
    {
        return 0;
    }

    add_object_name(d, "scbrick");
    add_object_name(&level[CATHY68], "hndtrch");
    stage_open(&s, d, 0, 0, 0);
    stage_event(&s, CATHEDRAL_EVENT);
    WORDS(&s, GONE(BRICK_ID));
    ACTION_IF(&s, ROOM_LOADED, IS(BRICKS_GONE, 1));

    for (i = 0; i < COUNT(force); i++)
    {
        WORDS(&s, BECOMES(BRICKS_GONE, 1), OBJ(BRICK_ID), ATTR(ATTR_DESTROY), NUM(TO_PIECES), SET);
        ACTION_IF(&s, ANSWERS(BRICK_ID, force[i]));
    }

    return stage_close(&s) && !level[CATHY68].bad;
}

/* cathy69 hides the plate as a terrain group. In cathy13 each face is hidden: an old save has no record for a new group. */
static int hide_plate(Drm *d, long face)
{
    enum { NOT_DRAWN = 4 };

    p16(d, face + F_FLAGS, g16(d, face + F_FLAGS) | NOT_DRAWN);

    return 1;
}

/* The block puzzle's two torches, each in a holder on the wall: both are cathy69's. 1, or 0. */
static int hold_torches(Drm *d, Drm *cathy69)
{
    static const ObjectCopy torches[] =
    {
        { "hndtrch", 0, 1, BLOCK_TORCH_ID, { 18825, -1963, 19097 } }, { "hndtrch", 0, 2, BLOCK_TORCH_ID + 1, { 18825, -3934, 19097 } }
    };
    enum { PLATE = 3, HOLDER = 5 };     /* terrain groups. Without the plate under it a torch falls to the floor */
    short from[3];
    int shift[3], i, k;

    if (!copy_objects(d, cathy69, torches, COUNT(torches), NULL))
    {
        return 0;
    }

    add_object_name(d, "hndtrch");
    intro_place(cathy69, find_intro(cathy69, "hndtrch", 0), from);

    for (i = 0; i < COUNT(torches); i++)
    {
        for (k = 0; k < 3; k++)
        {
            shift[k] = torches[i].at[k] - from[k];
        }

        if (!take_some(d, 0, cathy69, HOLDER, shift, NULL) || !take_some(d, 0, cathy69, PLATE, shift, hide_plate))
        {
            return 0;
        }
    }

    return !d->bad;
}

/* --- all of it --- */

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    /* a corner of cathy65's floor goes to its place in April, where the south half starts */
    static const CornerMove floor = { { -8330, 11259, 6140 }, { -103, 154, 0 } };
    int i;

    for (i = 0; i < COUNT(walls); i++)
    {
        share_pictures(&room[walls[i].april], &room[walls[i].room]);
    }

    if (!move_images(room, CATHEDRAL_FILES, moves, COUNT(moves)))
    {
        return "the textures are not as expected";
    }

    flat_images(room, plain, COUNT(plain));

    /* before the walls: the signals' faces must be the last ones */
    for (i = 0; i < COUNT(walls); i++)
    {
        if (!copy_touches(level, &walls[i]))
        {
            return "April's triggers in the pipes are not as expected";
        }
    }

    if (!join_ring(level))
    {
        return "the doorway between cathy19 and cathy65 is not as expected";
    }

    if (!move_corners(&level[CATHY65], 0, &floor, 1, 0))
    {
        return "the floor of cathy65 is not as expected";
    }

    for (i = 0; i < COUNT(walls); i++)
    {
        if (!open_wall(level, &walls[i]))
        {
            return "the wall in front of a pipe is not as expected";
        }
    }

    if (!fit_walls(level))
    {
        return "the walls round a pipe are not as expected";
    }

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        if (!fill_pipe(level, sounds, i))
        {
            return "a web, or the sounds of cathy38, are not as expected";
        }
    }

    if (!add_things(level))
    {
        return "April's bricks or torch are not as expected";
    }

    return hold_torches(&level[CATHY13], &level[TORCH_CATHY69]) ? NULL : "the torches of cathy13 or their holder are not as expected";
}

#define PIPE_ROOM       NEW_LEVEL | READ_BLOCK | READ_SOUNDS | NEW_SOUNDS
#define APRIL_ROOM      READ_LEVEL | READ_BLOCK | MOVE_PICTURES

const Route cathedral_route =
{
    {
        { "cathy8", NULL, NULL, PIPE_ROOM },
        { "cathy38", NULL, NULL, PIPE_ROOM },
        { "cathy40", NULL, NULL, PIPE_ROOM },
        { "cathy67", NULL, NULL, PIPE_ROOM | NEW_BLOCK },
        { "cathy68", NULL, NULL, PIPE_ROOM | NEW_BLOCK },
        { "cathy69", NULL, NULL, PIPE_ROOM | NEW_BLOCK },
        { "cathy19", NULL, NULL, PIPE_ROOM | NEW_BLOCK },
        { "cathy65", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "cathy70", NULL, NULL, NEW_BLOCK },
        { "cathy15", NULL, NULL, NEW_BLOCK },
        { "cathy49", NULL, NULL, NEW_BLOCK },
        { "cathy21", NULL, NULL, NEW_BLOCK },
        { "cathy24", NULL, NULL, NEW_BLOCK },
        { "cathy33", NULL, NULL, NEW_BLOCK },
        { "cathy8", NULL, APRIL, APRIL_ROOM },
        { "cathy38", NULL, APRIL, APRIL_ROOM },
        { "cathy40", NULL, APRIL, APRIL_ROOM },
        { "cathy67", NULL, APRIL, APRIL_ROOM },
        { "cathy68", NULL, APRIL, APRIL_ROOM },
        { "cathy69", NULL, APRIL, APRIL_ROOM },
        { "cathy19", NULL, APRIL, APRIL_ROOM },
        { "cathy19", NULL, APRIL, APRIL_ROOM },
        { "cathy65", NULL, APRIL, APRIL_ROOM },
        { "web", "web", APRIL, NEW_LEVEL | NEW_BLOCK },
        { "scbrick", "scbrick", APRIL, NEW_LEVEL | NEW_BLOCK },
        { "cathy13", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "cathy12", NULL, NULL, NEW_BLOCK },
        { "cathy18", NULL, NULL, NEW_BLOCK },
        { "cathy69", NULL, NULL, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
        { "pillars9", NULL, NULL, READ_SOUNDS }
    },
    CATHEDRAL_FILES, change_rooms
};
