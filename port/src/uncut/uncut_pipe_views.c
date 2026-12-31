/*
 * -uncut: what the scene of the Pinnacle (uncut_pinnacle_scene.c) shows of the seven rooms with a sounding
 * pipe. The rooms are far away from it, and the game loads nothing while a line plays. So each one has a view, a
 * room of its own beside the Pinnacle (pipes1 to pipes7). It has only the walls that its cameras see, and its webs.
 *
 *  - The game draws the room that has the camera's path (GAMELOOP_GetMainRenderUnit), so the paths are here.
 *  - A view has the texture block of its room, which port_uncut_scene_block brings in (uncut_scene_block.c).
 *  - It is brighter than its room, and its fog is farther away. Else the big halls are black.
 *  - No doorway shows it, and nobody can go there. A save has nothing of it. It is so far under the Pinnacle that
 *    one does not hear the pipes there.
 *
 * Called from uncut_files.c, after the ways of the Cathedral and before the Pinnacle's.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_pipe_views.h"
#include "uncut_routes.h"
#include "uncut_stage.h"

/* a way of the camera, in the room's own coordinates */
typedef struct
{
    short eye[2][3], aim[2][3];
} View;

typedef struct
{
    const char *room;
    short light;                /* in percent, of the wide view. In a pipe it is IN_A_PIPE or more */
    short web, webs;            /* the first web's place in the Cathedral's list, and how many */
    View wide;                  /* the room with its landmark, and the mouth of the pipe */
    View pipe[2];               /* in the pipe, to the web */
} Place;

#define IN_A_PIPE       200
#define BRIGHTEST       200     /* of a corner's 255 */
#define UNDER           20000   /* a view is so far under the Pinnacle's origin */

/* in the order of the scene */
static const Place places[PIPE_ROOMS] =
{
    { "cathy67", 140, 4, 1, { { { 2800, 4100, -400 }, { 2500, 4330, -270 } }, { { -1700, 6100, 1000 }, { -1830, 6230, 1070 } } },
        { { { { -3440, 7990, 1230 }, { -3785, 8823, 1200 } }, { { -4742, 11133, 1300 }, { -4742, 11133, 1350 } } } } },
    { "cathy38", 240, 2, 1, { { { -5900, 21650, 7600 }, { -5700, 21340, 7560 } }, { { -3300, 17600, 7050 }, { -3300, 17600, 7050 } } },
        { { { { -2919, 18453, 7177 }, { -2500, 17500, 7250 } }, { { 397, 13440, 7777 }, { 397, 13440, 7877 } } } } },
    { "cathy40", 240, 3, 1, { { { -1900, -9900, 450 }, { -2260, -9650, 680 } }, { { -6300, -7900, 1900 }, { -6430, -7830, 2060 } } },
        { { { { -6000, -8000, 3700 }, { -6700, -7300, 3750 } }, { { -10380, -3698, 3900 }, { -10380, -3698, 3950 } } } } },
    { "cathy68", 180, 5, 1, { { { 3700, 350, 2450 }, { 4100, 320, 2480 } }, { { 9000, 0, 2750 }, { 9000, 0, 2780 } } },
        { { { { 8000, -200, 2500 }, { 9000, -160, 2600 } }, { { 14256, 44, 3300 }, { 14256, 44, 3400 } } } } },
    { "cathy69", 140, 6, 1, { { { 3700, -4000, 1850 }, { 3340, -4130, 2050 } }, { { -1000, -5900, 3300 }, { -1070, -5970, 3400 } } },
        { { { { -750, -3600, 3500 }, { -1150, -4500, 3500 } }, { { -2904, -8718, 3600 }, { -2904, -8718, 3650 } } } } },
    { "cathy19", 180, 7, 2, { { { 1500, 12700, 7450 }, { 1460, 13090, 7480 } }, { { 1440, 18307, 7450 }, { 1440, 18307, 7510 } } },
        { { { { -428, 18341, 8136 }, { -50, 19000, 8200 } }, { { 2599, 23991, 8736 }, { 2599, 23991, 8836 } } },
          { { { -550, 8450, 7750 }, { -300, 7750, 7900 } }, { { 1067, 4493, 8863 }, { 1200, 4200, 8963 } } } } },
    { "cathy8", 400, 0, 2, { { { -1000, 10000, 17800 }, { -1450, 9700, 17930 } }, { { -8800, 5700, 18900 }, { -8900, 5650, 19100 } } },
        { { { { -5439, 7777, 18800 }, { -6250, 7200, 19000 } }, { { -11989, 3324, 20900 }, { -11989, 3324, 21000 } } },
          { { { -6800, 14250, 19550 }, { -7400, 14950, 19640 } }, { { -11704, 18725, 20200 }, { -11704, 18725, 20293 } } } } }
};

int pipe_room_webs(int room, int *web)
{
    *web = places[room].web;

    return places[room].webs;
}

/* A point of the room, in its view: the first camera's place is `UNDER` the origin of the Pinnacle. So a view fits into 16 bits. */
static void in_view(const Place *p, const short at[3], short to[3])
{
    const short *first = p->wide.eye[0];

    to[0] = (short)(at[0] - first[0]);
    to[1] = (short)(at[1] - first[1]);
    to[2] = (short)(at[2] - first[2] - UNDER);
}

void pipe_view_sound(int web, short at[3])
{
    const Place *p = places;
    int k;

    while ((web < p->web) || (web >= p->web + p->webs))
    {
        p++;
    }

    for (k = 0; k < 3; k++)     /* between the two cameras */
    {
        at[k] = (short)((p->wide.eye[0][k] + p->pipe[web - p->web].eye[0][k]) / 2);
    }

    in_view(p, at, at);
}

void pipe_view_name(int room, char *name, size_t size)
{
    snprintf(name, size, PIPE_VIEW "%d", room + 1);
}

/* --- the walls that a camera sees --- */

/* 1 if the face is in the picture at one end of the way. The game shows a near one from behind too, as the organ's pipe beside the
 * camera of cathy38. */
static int is_seen(int at[3][3], const View *v)
{
    static const double half[2] = { 0.53, 0.32 };      /* of the picture's width and height, one unit away, and a little more */
    int end, i, k;

    for (end = 0; end < 2; end++)
    {
        const short *eye = v->eye[end], *aim = v->aim[end];
        double look[3] = { aim[0] - eye[0], aim[1] - eye[1], aim[2] - eye[2] }, flat = hypot(look[0], look[1]), far = hypot(flat, look[2]);
        double axis[3][3] = { { look[1] / flat, -look[0] / flat, 0 }, { 0 }, { look[0] / far, look[1] / far, look[2] / far } };
        int out[4] = { 0 }, seen = 1;

        for (k = 0; k < 3; k++)
        {
            const int a = (k + 1) % 3, b = (k + 2) % 3;

            axis[1][k] = axis[0][a] * axis[2][b] - axis[0][b] * axis[2][a];
        }

        for (i = 0; i < 3; i++)
        {
            double p[3] = { 0 };

            for (k = 0; k < 9; k++)
            {
                p[k / 3] += (at[i][k % 3] - eye[k % 3]) * axis[k / 3][k % 3];
            }

            for (k = 0; k < 4; k++)
            {
                out[k] += ((k & 1) ? -p[k / 2] : p[k / 2]) > half[k / 2] * p[2];
            }
        }

        for (k = 0; k < 4; k++)
        {
            seen = seen && (out[k] < 3);
        }

        if (seen)
        {
            return 1;
        }
    }

    return 0;
}

/* a new list of the view, for the pointer at `field` */
static long new_list(Drm *d, long field, long bytes)
{
    const long at = append(d, bytes);

    p32(d, field, at);
    add_reloc(d, field);

    return at;
}

/* the same, with `bytes` of the room's list */
static void take_list(Drm *d, long field, Drm *room, long from, long bytes)
{
    const long at = new_list(d, field, bytes);

    if ((from <= 0) || (from + bytes > room->size) || d->bad)
    {
        d->bad = 1;
        return;
    }

    memcpy(d->body + at, room->body + from, (size_t)bytes);
}

/* The corner `v` of the room at its place in the view, with more light */
static void take_corner(Drm *d, long to, Drm *room, long v, int light, const Place *p)
{
    const long from = ptr(room, T(room) + T_VERTICES) + v * VERTEX_SIZE, at = ptr(d, T(d) + T_VERTICES) + to * VERTEX_SIZE;
    short place[3];
    int old[6], most = 1, k;

    get_light(room, v, old);

    for (k = 0; k < 3; k++)
    {
        place[k] = (short)g16(room, from + k * 2);
        most = MAX(most, old[k] * light / 100);
    }

    in_view(p, place, place);

    if (d->bad || room->bad)
    {
        return;
    }

    memcpy(d->body + at, room->body + from, VERTEX_SIZE);

    for (k = 0; k < 3; k++)
    {
        const int lit = old[k] * light / 100;

        p16(d, at + k * 2, place[k]);
        old[k] = MAX(old[k], (most > BRIGHTEST) ? lit * BRIGHTEST / most : lit);
    }

    put_light(d, to, old);
}

/* What the cameras see: for each face and corner of the room 0, or its number in the view + 1. A corner has its light in percent */
typedef struct
{
    long *face, *corner;
    short *light;
    long faces, corners;
} Seen;

static void choose_walls(Seen *seen, Drm *room, const Place *p)
{
    const long nf = g32(room, T(room) + T_NUMFACES), nv = g32(room, T(room) + T_NUMVERTICES), list = ptr(room, T(room) + T_FACES);
    long i;
    int at[3][3], k, w;

    for (i = 0; (i < nf) && !room->bad; i++)
    {
        int wide, pipe = 0;

        for (k = 0; k < 3; k++)
        {
            face_corner(room, list + i * FACE_SIZE, k, at[k]);
        }

        wide = is_seen(at, &p->wide);

        for (w = 0; w < p->webs; w++)
        {
            pipe = pipe || is_seen(at, &p->pipe[w]);
        }

        if (!is_drawn(room, list + i * FACE_SIZE) || (!wide && !pipe))
        {
            continue;
        }

        seen->face[i] = ++seen->faces;

        for (k = 0; k < 3; k++)
        {
            const int v = g16(room, list + i * FACE_SIZE + k * 2) & 0xFFFF;

            if (v >= nv)
            {
                room->bad = 1;
                break;
            }

            seen->corner[v] = (seen->corner[v] != 0) ? seen->corner[v] : ++seen->corners;
            seen->light[v] = wide ? p->light : (seen->light[v] != 0) ? seen->light[v] : MAX(p->light, IN_A_PIPE);
        }
    }
}

/* They become the view's one terrain group, with the texture entries of the room */
static void put_walls(Drm *d, Drm *room, const Seen *seen, const Place *p)
{
    const long nf = g32(room, T(room) + T_NUMFACES), nv = g32(room, T(room) + T_NUMVERTICES), list = ptr(room, T(room) + T_FACES);
    int box[6] = { 0x7FFF, 0x7FFF, 0x7FFF, -0x8000, -0x8000, -0x8000 }, at[3], k, w;
    long i;

    p32(d, T(d) + T_NUMFACES, seen->faces);
    p32(d, T(d) + T_NUMVERTICES, seen->corners);
    p32(d, T(d) + T_NUMNORMALS, 1);             /* nobody meets a wall here */
    p32(d, T(d) + T_NUMTREES, 1);
    new_list(d, T(d) + T_FACES, seen->faces * FACE_SIZE);
    new_list(d, T(d) + T_VERTICES, seen->corners * VERTEX_SIZE);
    new_list(d, T(d) + T_MORPHCOLOR, seen->corners * 2);
    new_list(d, T(d) + T_MORPHNORMALS, seen->faces * 2);
    new_list(d, T(d) + T_NORMALS, 6);
    p16(d, new_list(d, T(d) + T_MORPHDIFF, MORPH_SIZE) + MORPH_CORNER, -1);     /* its end: no corner moves */
    new_list(d, T(d) + T_TREES, TREE_SIZE);
    take_list(d, T(d) + T_TEXSTART, room, ptr(room, T(room) + T_TEXSTART), ptr(room, T(room) + T_TEXEND) - ptr(room, T(room) + T_TEXSTART));
    p32(d, T(d) + T_TEXEND, d->size);
    add_reloc(d, T(d) + T_TEXEND);

    for (i = 0; (i < nv) && !d->bad && !room->bad; i++)
    {
        if (seen->corner[i] != 0)
        {
            take_corner(d, seen->corner[i] - 1, room, i, seen->light[i], p);
        }
    }

    for (i = 0; (i < nf) && !d->bad && !room->bad; i++)
    {
        const long to = ptr(d, T(d) + T_FACES) + (seen->face[i] - 1) * FACE_SIZE;

        if (seen->face[i] == 0)
        {
            continue;
        }

        memcpy(d->body + to, room->body + list + i * FACE_SIZE, FACE_SIZE);
        p16(d, to + F_NORMAL, 0);

        for (k = 0; k < 3; k++)
        {
            p16(d, to + k * 2, (int)seen->corner[g16(room, list + i * FACE_SIZE + k * 2) & 0xFFFF] - 1);
            face_corner(d, to, k, at);

            for (w = 0; w < 3; w++)
            {
                box[w] = MIN(box[w], at[w]);
                box[3 + w] = MAX(box[3 + w], at[w]);
            }
        }
    }

    put_tree(d, 0, 0, (int)seen->faces, box, 0, 0);
}

/* 1, or 0 for no walls */
static int take_walls(Drm *d, Drm *room, const Place *p)
{
    const long nf = g32(room, T(room) + T_NUMFACES), nv = g32(room, T(room) + T_NUMVERTICES);
    Seen seen = { (long *)calloc((size_t)nf + 1, sizeof(long)), (long *)calloc((size_t)nv + 1, sizeof(long)), (short *)calloc((size_t)nv + 1, sizeof(short)) };

    if ((seen.face != NULL) && (seen.corner != NULL) && (seen.light != NULL))
    {
        choose_walls(&seen, room, p);

        if ((seen.faces != 0) && !room->bad)
        {
            put_walls(d, room, &seen, p);
        }
    }

    free(seen.face);
    free(seen.corner);
    free(seen.light);

    return (seen.faces != 0) && !d->bad && !room->bad;
}

/* --- a view --- */

/* An empty room with the values of `room`, and its lights for the web */
static void empty_room(Drm *d, Drm *room, const char *name)
{
    static const long list[] =
    {
        FIELD(Level, numVMObjects), FIELD(Level, numSpotLights), FIELD(Level, numPointLights), FIELD(Level, numSpotSpecturalLights), FIELD(Level, numPointSpecturalLights),
        FIELD(Level, numBGObjects), FIELD(Level, numCameras), FIELD(Level, numVGroups), L_NUMINTROS, FIELD(Level, numHotSpots), FIELD(Level, numberEnemyUnits), L_PLAN_MARKERS, L_SOUNDS
    };
    const long lights = ptr(room, FIELD(Level, lightList)), level = append(d, SIZE(Level));
    long at;
    int i;

    if (d->bad || (room->size < SIZE(Level)))
    {
        d->bad = 1;
        return;
    }

    memcpy(d->body + level, room->body, SIZE(Level));

    for (i = 0; (i < room->count) && (room->relocs[i] < SIZE(Level)); i++)
    {
        p32(d, room->relocs[i], 0);
    }

    for (i = 0; i < COUNT(list); i++)
    {
        p32(d, list[i], 0);
    }

    new_list(d, 0, SIZE(Terrain));
    set_name16(d, new_list(d, L_NAME, 16), name);
    p32(d, L_UNIT_ID, hash_unit(name));
    p32(d, L_UNIT_FLAGS, 0);
    p32(d, L_WATER, NO_WATER);
    new_list(d, L_EVENTS, 4);
    p32(d, new_list(d, L_OBJECTS, 4), 255);         /* the end of the names */
    new_list(d, T(d) + T_PORTALS, 4);
    set_fog(d, 9000, 26000);

    take_list(d, FIELD(Level, lightList), room, lights, SIZE(LightList));
    at = ptr(d, FIELD(Level, lightList));
    take_list(d, at + FIELD(LightList, lightGroupList), room, ptr(room, lights + FIELD(LightList, lightGroupList)), g32(room, lights + FIELD(LightList, numLightGroups)) * SIZE(LightGroup));
}

static void add_view(Stage *s, const Place *p, const View *v, int ticks)
{
    PathKey key[2][2] = { { { (short)ticks } }, { { (short)ticks } } };
    int i;

    for (i = 0; i < 2; i++)
    {
        in_view(p, v->eye[i], key[0][i].at);
        in_view(p, v->aim[i], key[1][i].at);
    }

    stage_setup(s, key[0], key[1]);
}

/* 1, or 0 for a room that is not as expected */
static int make_view(Drm *d, Drm *room, int number)
{
    const Place *p = &places[number];
    char name[16];
    Stage s;
    int i;

    pipe_view_name(number, name, sizeof(name));
    empty_room(d, room, name);

    if (d->bad || !take_walls(d, room, p))
    {
        return 0;
    }

    hide_doorway(d, 1, "cathy56", VIEW_DOORWAY + number);
    add_object_name(d, "WEB");
    stage_open(&s, d, p->webs + 2 * (1 + p->webs), VIEW_CAMERA(number, 0), 1);
    s.soft = 1;

    for (i = 0; i < p->webs; i++)
    {
        const long web = intro_of(room, PIPE_WEB_ID + p->web + i);
        short at[3];

        intro_place(room, web, at);
        in_view(p, at, at);

        if ((web == 0) || (stage_take(&s, room, "WEB", g32(room, web + I_NUMBER), VIEW_WEB_ID + p->web + i, i + 1, at, g16(room, web + I_TURN)) == 0))
        {
            return 0;
        }
    }

    add_view(&s, p, &p->wide, VIEW_TICKS);

    for (i = 0; i < p->webs; i++)
    {
        add_view(&s, p, &p->pipe[i], IN_PIPE_TICKS);
    }

    return stage_close(&s) && !room->bad;
}

static int made;

int pipe_views_made(void)
{
    return made;
}

int uncut_pipe_views(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    unsigned char *file[2][PIPE_ROOMS] = { { NULL } };
    long size[2][PIPE_ROOMS];
    char name[16];
    int i;

    made = uncut_way_made(WAY_CATHEDRAL);

    for (i = 0; made && (i < PIPE_ROOMS); i++)
    {
        Drm room = { NULL }, view = { NULL };
        unsigned char *data = read_unit_file(read, ctx, places[i].room, "drm", &size[0][i]);

        file[1][i] = read_unit_file(read, ctx, places[i].room, "crm", &size[1][i]);
        made = (data != NULL) && (file[1][i] != NULL) && (size[1][i] == CRM_SIZE) && level_load(&room, data, size[0][i]) && make_view(&view, &room, i) &&
            ((file[0][i] = drm_save(&view, &size[0][i])) != NULL);
        free(data);
        drm_free(&room);
        drm_free(&view);
        snprintf(report, reportSize, "%s is missing or not as expected", places[i].room);
    }

    for (i = 0; i < PIPE_ROOMS; i++)
    {
        pipe_view_name(i, name, sizeof(name));

        if (made)
        {
            add_unit_file(add, ctx, name, "drm", file[0][i], size[0][i]);
            add_unit_file(add, ctx, name, "crm", file[1][i], size[1][i]);
        }

        free(file[0][i]);
        free(file[1][i]);
    }

    if (made)
    {
        snprintf(report, reportSize, "%d rooms with a pipe", PIPE_ROOMS);
    }
    else if (!uncut_way_made(WAY_CATHEDRAL))
    {
        snprintf(report, reportSize, "the pipes of the Cathedral are shut");
    }

    return made;
}
