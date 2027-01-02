/*
 * -uncut: a view of a room that is far away from a scene. The game loads nothing while a line plays, so the scene has a small copy
 * beside it. That has only the walls that its cameras see, and no doorway that one could pass. uncut_scene_block.c brings in its pictures.
 *
 *  - The game draws the room that has the camera's path (GAMELOOP_GetMainRenderUnit), so the paths are in the view.
 *  - It is brighter than its room, and its fog is farther away. Else the big halls are black.
 *
 * Called from uncut_pipe_views.c and uncut_ending*.c. view_light is also called in play (uncut_ending_play.c).
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_link.h"
#include "uncut_view_room.h"

#define BRIGHTEST       200     /* of a corner's 255 */

void view_place(const ViewPlan *p, const short at[3], short to[3])
{
    int k;

    for (k = 0; k < 3; k++)
    {
        to[k] = (short)(at[k] - p->way[0].eye[0][k] + p->at[k]);
    }
}

/* --- the walls that a camera sees --- */

/* 1 if the face is in the picture at one end of the way. The game shows a near one from behind too, as the organ's pipe beside the
 * camera of cathy38. */
static int is_seen(int at[3][3], const View *v, const ViewPlan *p)
{
    const double half[2] = { p->wide, p->high };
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

int view_sees(const ViewPlan *p, const short at[3])
{
    int corner[3][3], i;

    for (i = 0; i < 9; i++)
    {
        corner[i / 3][i % 3] = at[i % 3];
    }

    for (i = 0; (i < p->ways) && !is_seen(corner, &p->way[i], p); i++)
    {
    }

    return i < p->ways;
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

void view_light(int light[6], int percent)
{
    int k, most = BRIGHTEST;

    for (k = 0; k < 3; k++)
    {
        most = MAX(most, light[k] * percent / 100);
    }

    for (k = 0; k < 3; k++)
    {
        light[k] = MAX(light[k], light[k] * percent / 100 * BRIGHTEST / most);
    }
}

/* The corner `v` of the room at its place in the view, with more light */
static void take_corner(Drm *d, long to, Drm *room, long v, int percent, const ViewPlan *p)
{
    const long from = ptr(room, T(room) + T_VERTICES) + v * VERTEX_SIZE, at = ptr(d, T(d) + T_VERTICES) + to * VERTEX_SIZE;
    short place[3];
    int light[6], k;

    for (k = 0; k < 3; k++)
    {
        place[k] = (short)g16(room, from + k * 2);
    }

    view_place(p, place, place);
    get_light(room, v, light);
    view_light(light, percent);

    if (d->bad || room->bad)
    {
        return;
    }

    memcpy(d->body + at, room->body + from, VERTEX_SIZE);

    for (k = 0; k < 3; k++)
    {
        p16(d, at + k * 2, place[k]);
    }

    put_light(d, to, light);
}

/* What the cameras see: for each face and corner of the room 0, or its number in the view + 1. A corner has the first way that sees it, + 1 */
typedef struct
{
    long *face, *corner;
    short *way;
    long faces, corners;
} Seen;

/* The faces of the terrain groups that the game does not draw get -1 */
static void leave_hidden(Seen *seen, Drm *room)
{
    enum { NOT_DRAWN = 1 };
    const long trees = ptr(room, T(room) + T_TREES), list = ptr(room, T(room) + T_FACES);
    long i, leaf, k;

    for (i = 0; (i < g32(room, T(room) + T_NUMTREES)) && !room->bad; i++)
    {
        const long tree = trees + i * TREE_SIZE;

        if (!(g16(room, tree + TREE_FLAGS) & NOT_DRAWN))
        {
            continue;
        }

        for (leaf = ptr(room, tree + TREE_LEAVES); (leaf < ptr(room, tree + TREE_LEAVES_END)) && !room->bad; leaf += LEAF_SIZE)
        {
            for (k = 0; k < g16(room, leaf + LEAF_COUNT); k++)
            {
                const long face = (ptr(room, leaf + LEAF_FACES) - list) / FACE_SIZE + k;

                if ((face >= 0) && (face < g32(room, T(room) + T_NUMFACES)))
                {
                    seen->face[face] = -1;
                }
            }
        }
    }
}

static void choose_walls(Seen *seen, Drm *room, const ViewPlan *p)
{
    const long nf = g32(room, T(room) + T_NUMFACES), nv = g32(room, T(room) + T_NUMVERTICES), list = ptr(room, T(room) + T_FACES);
    long i;
    int at[3][3], k, w;

    for (i = 0; (i < nf) && !room->bad; i++)
    {
        int way = 0;

        for (k = 0; k < 3; k++)
        {
            face_corner(room, list + i * FACE_SIZE, k, at[k]);
        }

        while ((way < p->ways) && !is_seen(at, &p->way[way], p))
        {
            way++;
        }

        if ((seen->face[i] < 0) || !is_drawn(room, list + i * FACE_SIZE) || (way == p->ways))
        {
            seen->face[i] = 0;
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
            seen->way[v] = (seen->way[v] == 0) ? way + 1 : MIN(seen->way[v], way + 1);
        }
    }
}

/* They become the view's one terrain group, with the texture entries of the room */
static void put_walls(Drm *d, Drm *room, const Seen *seen, const ViewPlan *p)
{
    enum { NORMAL_SIZE = 6 };
    const long nf = g32(room, T(room) + T_NUMFACES), nv = g32(room, T(room) + T_NUMVERTICES), list = ptr(room, T(room) + T_FACES);
    const long normals = p->solid ? g32(room, T(room) + T_NUMNORMALS) : 1;      /* a face without one of its own meets nobody */
    int box[6] = { 0x7FFF, 0x7FFF, 0x7FFF, -0x8000, -0x8000, -0x8000 }, at[3], k, w;
    long i;

    p32(d, T(d) + T_NUMFACES, seen->faces);
    p32(d, T(d) + T_NUMVERTICES, seen->corners);
    p32(d, T(d) + T_NUMNORMALS, normals);
    p32(d, T(d) + T_NUMTREES, 1);
    new_list(d, T(d) + T_FACES, seen->faces * FACE_SIZE);
    new_list(d, T(d) + T_VERTICES, seen->corners * VERTEX_SIZE);
    new_list(d, T(d) + T_MORPHCOLOR, seen->corners * 2);
    new_list(d, T(d) + T_MORPHNORMALS, seen->faces * 2);

    if (p->solid)
    {
        take_list(d, T(d) + T_NORMALS, room, ptr(room, T(room) + T_NORMALS), normals * NORMAL_SIZE);
    }
    else
    {
        new_list(d, T(d) + T_NORMALS, NORMAL_SIZE);
    }

    p16(d, new_list(d, T(d) + T_MORPHDIFF, MORPH_SIZE) + MORPH_CORNER, -1);     /* its end: no corner moves */
    new_list(d, T(d) + T_TREES, TREE_SIZE);
    take_list(d, T(d) + T_TEXSTART, room, ptr(room, T(room) + T_TEXSTART), ptr(room, T(room) + T_TEXEND) - ptr(room, T(room) + T_TEXSTART));
    p32(d, T(d) + T_TEXEND, d->size);
    add_reloc(d, T(d) + T_TEXEND);

    for (i = 0; (i < nv) && !d->bad && !room->bad; i++)
    {
        if (seen->corner[i] != 0)
        {
            take_corner(d, seen->corner[i] - 1, room, i, p->light[seen->way[i] - 1], p);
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

        if (!p->solid)
        {
            p16(d, to + F_NORMAL, 0);
        }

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
static int take_walls(Drm *d, Drm *room, const ViewPlan *p)
{
    const long nf = g32(room, T(room) + T_NUMFACES), nv = g32(room, T(room) + T_NUMVERTICES);
    Seen seen = { (long *)calloc((size_t)nf + 1, sizeof(long)), (long *)calloc((size_t)nv + 1, sizeof(long)), (short *)calloc((size_t)nv + 1, sizeof(short)) };

    if ((seen.face != NULL) && (seen.corner != NULL) && (seen.way != NULL))
    {
        leave_hidden(&seen, room);
        choose_walls(&seen, room, p);

        if ((seen.faces != 0) && !room->bad)
        {
            put_walls(d, room, &seen, p);
        }
    }

    free(seen.face);
    free(seen.corner);
    free(seen.way);

    return (seen.faces != 0) && !d->bad && !room->bad;
}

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

    if (g32(room, lights + FIELD(LightList, numLightGroups)) != 0)      /* the Lost Levels have rooms without one */
    {
        take_list(d, at + FIELD(LightList, lightGroupList), room, ptr(room, lights + FIELD(LightList, lightGroupList)), g32(room, lights + FIELD(LightList, numLightGroups)) * SIZE(LightGroup));
    }
}

Setup view_setup(Stage *s, const ViewPlan *p, int way, int ticks)
{
    PathKey key[2][2] = { { { (short)ticks } }, { { (short)ticks } } };
    int i;

    for (i = 0; i < 2; i++)
    {
        view_place(p, p->way[way].eye[i], key[0][i].at);
        view_place(p, p->way[way].aim[i], key[1][i].at);
    }

    return stage_setup(s, key[0], key[1]);
}

int view_room(Drm *d, Drm *room, const char *name, const ViewPlan *p)
{
    empty_room(d, room, name);

    return !d->bad && take_walls(d, room, p);
}
