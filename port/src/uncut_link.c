/*
 * -uncut: a way between two rooms that their data no longer has. The doorways
 * get their stream portals and signals. Both rooms show the right textures
 * through them.
 *
 * The game draws a room only inside its doorway, and only beside the room that
 * Raziel is in. A part that is seen from elsewhere also goes into the other room.
 *
 * Video memory holds the textures of one room (the .crm of the room that
 * Raziel is in). The rooms next to it are drawn from the same block, so it
 * must have their images where their texture entries look. Rooms that were
 * not converted as neighbours (lost_levels.c) do not have this.
 *
 * Called from the level builders (uncut_*.c), which change copies of the rooms at
 * start-up.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lost_levels.h"
#include "uncut_link.h"
#include "uncut_script.h"

static int normal_index(Drm *d, const double n[3]);
static void set_normal(Drm *d, long index);
static void fit_bounds(Drm *d, long leaf);

/* --- doorways --- */

long signal_face(Drm *d, int num)
{
    long faces = ptr(d, T(d) + T_FACES), signals = ptr(d, T(d) + T_SIGNALS), i;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES) - 1) && !d->bad; i++)
    {
        long f = faces + i * FACE_SIZE;
        long off = g16(d, f + 10) & 0xFFFF;

        if ((g16(d, f + 6) & 0xC0) && (off != 0xFFFF) && (g16(d, signals + off + 4) == num))
        {
            return f;
        }
    }

    return 0;
}

int add_signal(Drm *d, int num, int stream)
{
    long end = ptr(d, 0xD4);

    if (end == 0)
    {
        d->bad = 1;         /* a room with no signal list */
        return 0;
    }

    insert(d, end, stream ? 40 : 12);
    p16(d, end + 4, num);

    if (stream)
    {
        p32(d, end, 1);
        p32(d, end + 8, SIGNAL_STREAM);
        p32(d, end + 12, num);
    }

    p32(d, end + (stream ? 36 : 8), SIGNAL_END);

    return (int)(end - ptr(d, T(d) + T_SIGNALS));
}

/* the portal of doorway `num`, or 0 */
static long find_portal(Drm *d, int num)
{
    long units = ptr(d, T(d) + T_PORTALS), i;

    for (i = 0; (i < g32(d, units)) && !d->bad; i++)
    {
        if (g32(d, units + 4 + i * PORTAL_SIZE + 0x10) == num)
        {
            return units + 4 + i * PORTAL_SIZE;
        }
    }

    return 0;
}

/* the portal gets the number and the shape of the trigger `num` */
static void shape_portal(Drm *d, long portal, int num)
{
    long face = signal_face(d, num), vertices = ptr(d, T(d) + T_VERTICES);
    int low[3] = { 0x7FFF, 0x7FFF, 0x7FFF }, high[3] = { -0x8000, -0x8000, -0x8000 }, i, k;

    p32(d, portal + 0x10, num);

    /* the two triangles at 0x2C and 0x44, three corners of 8 bytes each */
    for (i = 0; i < 6; i++)
    {
        long v = vertices + (g16(d, face + (i / 3) * FACE_SIZE + (i % 3) * 2) & 0xFFFF) * VERTEX_SIZE;

        for (k = 0; k < 3; k++)
        {
            int c = g16(d, v + k * 2);

            p16(d, portal + 0x2C + i * 8 + k * 2, c);
            low[k] = (c < low[k]) ? c : low[k];
            high[k] = (c > high[k]) ? c : high[k];
        }
    }

    for (k = 0; k < 3; k++)
    {
        p16(d, portal + 0x18 + k * 2, low[k]);
        p16(d, portal + 0x20 + k * 2, high[k]);
    }
}

/* a new portal with the shape of the trigger's two faces */
static long add_portal(Drm *d, int num)
{
    long units = ptr(d, T(d) + T_PORTALS), count = g32(d, units), portal = units + 4 + count * PORTAL_SIZE;

    insert(d, portal, PORTAL_SIZE);
    p32(d, units, count + 1);
    shape_portal(d, portal, num);

    return portal;
}

int link_doorway(Drm *d, int num, const char *target, int there)
{
    long face = signal_face(d, num), portal, signal;
    char name[16];
    int off;

    if ((ptr(d, T(d) + T_PORTALS) == 0) || (face == 0) || (g16(d, face + 10) != g16(d, face + FACE_SIZE + 10)))
    {
        return 0;
    }

    snprintf(name, sizeof(name), "%s,%d", target, there);

    if ((portal = find_portal(d, num)) == 0)
    {
        portal = add_portal(d, num);
    }

    set_name16(d, portal, name);
    p32(d, portal + 0x14, hash_unit(target));
    face = signal_face(d, num);
    signal = ptr(d, T(d) + T_SIGNALS) + (g16(d, face + 10) & 0xFFFF);

    if (g32(d, signal + 8) != SIGNAL_STREAM)
    {
        off = add_signal(d, num, 1);
        face = signal_face(d, num);
        p16(d, face + 10, off);
        p16(d, face + FACE_SIZE + 10, off);
        signal = ptr(d, T(d) + T_SIGNALS) + off;
    }

    p32(d, signal + 16, hash_unit(target));
    set_name16(d, signal + 20, name);

    return !d->bad;
}

int close_doorway(Drm *d, int num)
{
    long units = ptr(d, T(d) + T_PORTALS), portal = find_portal(d, num), face, last;

    if ((portal == 0) || (signal_face(d, num) == 0))
    {
        return 0;
    }

    while (((face = signal_face(d, num)) != 0) && !d->bad)
    {
        p16(d, face + 10, -1);
        p16(d, face + FACE_SIZE + 10, -1);
    }

    last = units + 4 + (g32(d, units) - 1) * PORTAL_SIZE;
    memmove(d->body + portal, d->body + portal + PORTAL_SIZE, (size_t)(last - portal));
    memset(d->body + last, 0, PORTAL_SIZE);
    p32(d, units, g32(d, units) - 1);

    return !d->bad;
}

int number_trigger(Drm *d, const short corner[3], int num)
{
    long i;
    int k, off;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES) - 1) && !d->bad; i++)
    {
        long f = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        for (k = 0; (k < 3) && (g16(d, f + 6) & 0xC0) && (g16(d, f + 10) == -1) && (g16(d, f + FACE_SIZE + 10) == -1); k++)
        {
            long v = ptr(d, T(d) + T_VERTICES) + (g16(d, f + k * 2) & 0xFFFF) * VERTEX_SIZE;

            if ((g16(d, v) == corner[0]) && (g16(d, v + 2) == corner[1]) && (g16(d, v + 4) == corner[2]))
            {
                off = add_signal(d, num, 1);
                f = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
                p16(d, f + 10, off);
                p16(d, f + FACE_SIZE + 10, off);

                return !d->bad;
            }
        }
    }

    return 0;
}

int add_trigger(Drm *d, const short corner[4][3], int num)
{
    long leaf = signal_leaf(d), nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES);
    int off, i, k;

    if ((leaf == 0) || (ptr(d, leaf + 8) + g16(d, leaf + 0xC) * FACE_SIZE != ptr(d, T(d) + T_FACES) + nf * FACE_SIZE))
    {
        return 0;
    }

    off = add_signal(d, num, 1);
    grow_terrain(d, 4, 2, 0);

    for (i = 0; i < 12; i++)
    {
        p16(d, ptr(d, T(d) + T_VERTICES) + (nv + i / 3) * VERTEX_SIZE + (i % 3) * 2, corner[i / 3][i % 3]);
    }

    for (i = 0; i < 2; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + (nf + i) * FACE_SIZE;

        for (k = 0; k < 3; k++)
        {
            p16(d, face + k * 2, (int)nv + ((k == 0) ? 0 : k + i));
        }

        p16(d, face + 6, 0x44);
        p16(d, face + 10, off);
        set_normal(d, nf + i);
    }

    leaf = signal_leaf(d);
    p16(d, leaf + 0xC, g16(d, leaf + 0xC) + 2);
    fit_bounds(d, leaf);

    return !d->bad;
}

int turn_portal(Drm *d, int num)
{
    long portal = find_portal(d, num);
    unsigned char corner[8];
    int i;

    /* the first and the last corner of each triangle change places */
    for (i = 0; (i < 2) && (portal != 0); i++)
    {
        unsigned char *first = d->body + portal + 0x2C + i * 0x18;

        memcpy(corner, first, sizeof(corner));
        memcpy(first, first + 0x10, sizeof(corner));
        memcpy(first + 0x10, corner, sizeof(corner));
    }

    return portal != 0;
}

void face_corner(Drm *d, long face, int k, int at[3])
{
    long v = ptr(d, T(d) + T_VERTICES) + (g16(d, face + k * 2) & 0xFFFF) * VERTEX_SIZE;
    int i;

    for (i = 0; i < 3; i++)
    {
        at[i] = g16(d, v + i * 2);
    }
}

void turn_face(Drm *d, long face)
{
    long morph = ptr(d, T(d) + T_MORPHNORMALS);
    int corner = g16(d, face + 2);

    p16(d, face + 2, g16(d, face + 4));
    p16(d, face + 4, corner);
    p16(d, face + 8, -g16(d, face + 8));

    if (morph != 0)
    {
        morph += (face - ptr(d, T(d) + T_FACES)) / FACE_SIZE * 2;
        p16(d, morph, -g16(d, morph));
    }
}

int turn_doorway(Drm *d, int num)
{
    long face = signal_face(d, num), portal = find_portal(d, num);

    if ((face == 0) || (portal == 0))
    {
        return 0;
    }

    turn_face(d, face);
    turn_face(d, face + FACE_SIZE);
    shape_portal(d, portal, num);

    return !d->bad;
}

void corners_normal(int at[3][3], double n[3])
{
    int k;

    for (k = 0; k < 3; k++)
    {
        int a = (k + 1) % 3, b = (k + 2) % 3;

        n[k] = (double)(at[1][a] - at[0][a]) * (at[2][b] - at[0][b]) - (double)(at[1][b] - at[0][b]) * (at[2][a] - at[0][a]);
    }
}

/* the face's normal, from its corners */
static void set_normal(Drm *d, long index)
{
    long face = ptr(d, T(d) + T_FACES) + index * FACE_SIZE;
    int at[3][3], k, normal;
    double n[3];

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at[k]);
    }

    corners_normal(at, n);
    normal = normal_index(d, n);
    p16(d, ptr(d, T(d) + T_FACES) + index * FACE_SIZE + 8, normal);

    if (ptr(d, T(d) + T_MORPHNORMALS) != 0)
    {
        p16(d, ptr(d, T(d) + T_MORPHNORMALS) + index * 2, normal);
    }
}

/* Doorway `num` gets six corners of its own, those of its trigger's two faces, and its portal the same
 * shape. It becomes doorway `to`. 1, or 0 for no such doorway. */
static int shape_doorway(Drm *d, int num, int to, int corner[6][3])
{
    long face = signal_face(d, num), nv = g32(d, T(d) + T_NUMVERTICES), index, signal;
    int i, k;

    if ((face == 0) || (find_portal(d, num) == 0) || (signal_leaf(d) == 0))
    {
        return 0;
    }

    index = (face - ptr(d, T(d) + T_FACES)) / FACE_SIZE;
    signal = ptr(d, T(d) + T_SIGNALS) + (g16(d, face + 10) & 0xFFFF);
    p16(d, signal + 4, to);

    if (g32(d, signal + 8) == SIGNAL_STREAM)
    {
        p32(d, signal + 12, to);
    }

    grow_terrain(d, 6, 0, 0);

    for (i = 0; i < 6; i++)
    {
        p16(d, ptr(d, T(d) + T_FACES) + (index + i / 3) * FACE_SIZE + (i % 3) * 2, (int)nv + i);

        for (k = 0; k < 3; k++)
        {
            p16(d, ptr(d, T(d) + T_VERTICES) + (nv + i) * VERTEX_SIZE + k * 2, corner[i][k]);
        }
    }

    set_normal(d, index);
    set_normal(d, index + 1);
    fit_bounds(d, signal_leaf(d));
    shape_portal(d, find_portal(d, num), to);

    return !d->bad;
}

int fit_doorway(Drm *d, int num, int to, Drm *from, int there, const short shift[3])
{
    long other = signal_face(from, there);
    int corner[6][3], i, k;

    if (other == 0)
    {
        return 0;
    }

    /* the trigger is seen from this side, so its corners go the other way round */
    for (i = 0; i < 6; i++)
    {
        face_corner(from, other + (i / 3) * FACE_SIZE, (3 - i % 3) % 3, corner[i]);

        for (k = 0; k < 3; k++)
        {
            corner[i][k] += shift[k];
        }
    }

    return shape_doorway(d, num, to, corner);
}

int raise_doorway(Drm *d, int num, int top)
{
    long face = signal_face(d, num);
    int corner[6][3], high = -0x8000, i;

    for (i = 0; (i < 6) && (face != 0); i++)
    {
        face_corner(d, face + (i / 3) * FACE_SIZE, i % 3, corner[i]);
        high = (corner[i][2] > high) ? corner[i][2] : high;
    }

    for (i = 0; (i < 6) && (face != 0); i++)
    {
        corner[i][2] = (corner[i][2] == high) ? top : corner[i][2];
    }

    return shape_doorway(d, num, num, corner);
}

int is_drawn(Drm *d, long face)
{
    return !(g16(d, face + 6) & 0xC0) && (g16(d, face + 10) != -1);
}

int normal_z(Drm *d, long face)
{
    int index = g16(d, face + 8), z = g16(d, ptr(d, T(d) + T_NORMALS) + abs(index) * 6 + 4);

    return (index < 0) ? -z : z;
}

#define UPRIGHT         1024    /* the height of a wall's normal is less than this */

static double distance(const int a[3], const int b[3])
{
    double x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];

    return sqrt(x * x + y * y + z * z);
}

/* The corner of the first `faces` faces that is nearest to `at`: its vertex, or -1. `far` gets its distance. */
static long nearest_corner(Drm *d, long faces, const int at[3], double *far)
{
    long i, best = -1;

    *far = 1e9;

    for (i = 0; (i < faces * 3) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + (i / 3) * FACE_SIZE;
        int c[3];
        double r;

        if (!is_drawn(d, face))
        {
            continue;
        }

        face_corner(d, face, (int)(i % 3), c);
        r = distance(c, at);

        if (r < *far)
        {
            *far = r;
            best = g16(d, face + (i % 3) * 2) & 0xFFFF;
        }
    }

    return best;
}

/* 1 for a place in the portal's box, or up to `reach` outside it */
static int near_portal(Drm *d, long portal, const int at[3], int reach)
{
    int k, near = (portal != 0);

    for (k = 0; k < 3; k++)
    {
        near = near && (at[k] >= g16(d, portal + 0x18 + k * 2) - reach) && (at[k] <= g16(d, portal + 0x20 + k * 2) + reach);
    }

    return near;
}

/* Corners of the terrain group at `only` moved by at most `by`, or of all groups for 0. They moved in
 * both realms, or only in the spectral one. Each sphere and box grows by it, and each plane's sides
 * reach that much further across the plane. */
static void loosen(Drm *d, long only, int by, int spectral)
{
    long t, off;
    int k;

    for (t = 0; (t < g32(d, T(d) + T_NUMTREES)) && !d->bad; t++)
    {
        long tree = ptr(d, T(d) + T_TREES) + t * TREE_SIZE, leaves = ptr(d, tree + 4), end = ptr(d, tree + 8);

        if ((only != 0) && (tree != only))
        {
            continue;
        }

        for (off = ptr(d, tree); (off < leaves) && !d->bad; off += NODE_SIZE)
        {
            p16(d, off + 6, g16(d, off + 6) + (spectral ? 0 : by));
            p16(d, off + 0x22, g16(d, off + 0x22) + by);

            for (k = 0; k < (spectral ? 2 : 4); k++)       /* the spectral realm's two come first */
            {
                p16(d, off + 0x24 + k * 2, g16(d, off + 0x24 + k * 2) + ((k & 1) ? -by : by));
            }
        }

        for (off = leaves; (off < end) && !d->bad; off += LEAF_SIZE)
        {
            p16(d, off + 6, g16(d, off + 6) + (spectral ? 0 : by));
            p16(d, off + 0x2E, g16(d, off + 0x2E) + by);

            for (k = spectral ? 6 : 0; k < 12; k++)
            {
                p16(d, off + 0x10 + k * 2, g16(d, off + 0x10 + k * 2) + ((k % 6 < 3) ? -by : by));
            }
        }
    }
}

/* The corners that `moved` marks have new places, at most `by` from the old ones. The
 * normals, the list of the corners that move in the spectral realm and the bounds follow. */
static void settle(Drm *d, const unsigned char *moved, double by)
{
    long nv = g32(d, T(d) + T_NUMVERTICES), i;
    int k, c;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        for (k = 0, c = 0; k < 3; k++)
        {
            long v = g16(d, face + k * 2) & 0xFFFF;

            c |= (v < nv) && moved[v];
        }

        if (c && is_drawn(d, face))
        {
            set_normal(d, i);
        }
    }

    for (i = ptr(d, T(d) + T_MORPHDIFF); (i != 0) && (g16(d, i + 6) >= 0) && !d->bad; i += MORPH_SIZE)
    {
        long v = g16(d, i + 6);

        for (k = 0; (k < 3) && (v < nv) && moved[v]; k++)
        {
            p16(d, i + 8 + k * 2, g16(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + k * 2));
        }
    }

    loosen(d, 0, (int)ceil(by), 0);
}

int fit_corners(Drm *d, const short low[3], const short high[3], Drm *from, const short shift[3], int reach)
{
    long nf = g32(d, T(d) + T_NUMFACES), nv = g32(d, T(d) + T_NUMVERTICES), i;
    unsigned char *moved = (unsigned char *)calloc((size_t)nv + 1, 1);
    double by = 0;
    int k, moves = 0;

    for (i = 0; (i < nf * 3) && (moved != NULL) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + (i / 3) * FACE_SIZE, v = g16(d, face + (i % 3) * 2) & 0xFFFF, to;
        int at[3], on = 1;
        double r;

        face_corner(d, face, (int)(i % 3), at);

        for (k = 0; k < 3; k++)
        {
            on = on && (at[k] >= low[k]) && (at[k] <= high[k]);
            at[k] -= shift[k];
        }

        if (!on || !is_drawn(d, face) || (v >= nv) || moved[v] || ((to = nearest_corner(from, g32(from, T(from) + T_NUMFACES), at, &r)) < 0) || (r > reach))
        {
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            p16(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + k * 2,
                g16(from, ptr(from, T(from) + T_VERTICES) + to * VERTEX_SIZE + k * 2) + shift[k]);
        }

        moved[v] = 1;
        moves++;
        by = (r > by) ? r : by;
    }

    if (moves > 0)
    {
        settle(d, moved, by);
    }

    free(moved);

    return (moves > 0) && !d->bad;
}

int fit_rim(Drm *d, int num, Drm *from, const short shift[3], int reach)
{
    long portal = find_portal(d, num);
    short low[3], high[3];
    int k;

    for (k = 0; k < 3; k++)
    {
        low[k] = (short)(g16(d, portal + 0x18 + k * 2) - RIM_SLACK);
        high[k] = (short)(g16(d, portal + 0x20 + k * 2) + RIM_SLACK);
    }

    return (portal != 0) && fit_corners(d, low, high, from, shift, reach);
}

int close_slit(Drm *d, int reach)
{
    long corners = ptr(d, T(d) + T_VERTICES), nv = g32(d, T(d) + T_NUMVERTICES), i;
    unsigned char *moved = (unsigned char *)calloc((size_t)nv + 1, 1);
    int moves = 0;

    for (i = 0; (i < nv * nv) && (moved != NULL) && !d->bad; i++)
    {
        long v = corners + i / nv * VERTEX_SIZE, to = corners + i % nv * VERTEX_SIZE;
        int far = g16(d, to) - g16(d, v);

        if (!moved[i / nv] && (far > 0) && (far <= reach) && (g32(d, v + 2) == g32(d, to + 2)))
        {
            p16(d, v, g16(d, to));
            moved[i / nv] = 1;
            moves++;
        }
    }

    if (moves > 0)
    {
        settle(d, moved, reach);
    }

    free(moved);

    return moves;
}

void hold_corners(Drm *d, const int low[3], const int high[3])
{
    enum { HELD = 1, MOVES = 2 };
    long normals = ptr(d, T(d) + T_MORPHNORMALS), nv = g32(d, T(d) + T_NUMVERTICES), at, i;
    unsigned char *corner = (unsigned char *)calloc((size_t)nv + 1, 1);
    int k;

    d->bad |= (corner == NULL);

    for (at = ptr(d, T(d) + T_MORPHDIFF); (at != 0) && !d->bad && (g16(d, at + 6) >= 0); at += MORPH_SIZE)
    {
        int held = 1, moves = 0;

        for (k = 0; k < 3; k++)
        {
            held = held && (g16(d, at + 8 + k * 2) >= low[k]) && (g16(d, at + 8 + k * 2) <= high[k]);
        }

        for (k = 0; k < 3; k++)
        {
            p16(d, at + k * 2, held ? 0 : g16(d, at + k * 2));
            moves |= g16(d, at + k * 2);
        }

        if (g16(d, at + 6) < nv)
        {
            corner[g16(d, at + 6)] = (unsigned char)((moves != 0) ? MOVES : HELD);
        }
    }

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && (normals != 0) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int all = 0;

        for (k = 0; k < 3; k++)
        {
            long v = g16(d, face + k * 2) & 0xFFFF;

            all |= (v < nv) ? corner[v] : 0;
        }

        if (all == HELD)
        {
            p16(d, normals + i * 2, g16(d, face + 8));
        }
    }

    free(corner);
}

void hold_rim(Drm *d, int num, int reach)
{
    long portal = find_portal(d, num);
    int low[3], high[3], k;

    for (k = 0; k < 3; k++)
    {
        low[k] = g16(d, portal + 0x18 + k * 2) - reach;
        high[k] = g16(d, portal + 0x20 + k * 2) + reach;
    }

    if (portal != 0)
    {
        hold_corners(d, low, high);
    }
}

/* --- terrain --- */

void grow_terrain(Drm *d, int vertices, int faces, int trees)
{
    long nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES), nt = g32(d, T(d) + T_NUMTREES);

    insert(d, ptr(d, T(d) + T_VERTICES) + nv * VERTEX_SIZE, vertices * VERTEX_SIZE);
    insert(d, ptr(d, T(d) + T_FACES) + nf * FACE_SIZE, faces * FACE_SIZE);
    insert(d, ptr(d, T(d) + T_TREES) + nt * TREE_SIZE, trees * TREE_SIZE);

    if ((vertices > 0) && (ptr(d, T(d) + T_MORPHCOLOR) != 0))
    {
        move_to_end(d, T(d) + T_MORPHCOLOR, nv * 2, (nv + vertices) * 2);
    }

    if ((faces > 0) && (ptr(d, T(d) + T_MORPHNORMALS) != 0))
    {
        move_to_end(d, T(d) + T_MORPHNORMALS, nf * 2, (nf + faces) * 2);
    }

    p32(d, T(d) + T_NUMVERTICES, nv + vertices);
    p32(d, T(d) + T_NUMFACES, nf + faces);
    p32(d, T(d) + T_NUMTREES, nt + trees);
}

long find_tree(Drm *d, int id)
{
    long tree = ptr(d, T(d) + T_TREES), i;

    for (i = 0; (i < g32(d, T(d) + T_NUMTREES)) && !d->bad; i++, tree += TREE_SIZE)
    {
        if (g16(d, tree + 0x1A) == id)
        {
            return tree;
        }
    }

    return 0;
}

int face_in_box(Drm *d, long face, const short low[3], const short high[3])
{
    int k, i, at[3], in = 1;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);

        for (i = 0; i < 3; i++)
        {
            in = in && (at[i] >= low[i]) && (at[i] <= high[i]);
        }
    }

    return in;
}

void drop_face(Drm *d, long leaf, int i)
{
    long faces = ptr(d, T(d) + T_FACES), morph = ptr(d, T(d) + T_MORPHNORMALS), n = g16(d, leaf + 0xC) - 1;
    long face = ptr(d, leaf + 8) + i * FACE_SIZE, last = ptr(d, leaf + 8) + n * FACE_SIZE;

    if ((i > n) || (last + FACE_SIZE > d->size))
    {
        d->bad = 1;
        return;
    }

    memcpy(d->body + face, d->body + last, FACE_SIZE);

    if (morph != 0)
    {
        p16(d, morph + (face - faces) / FACE_SIZE * 2, g16(d, morph + (last - faces) / FACE_SIZE * 2));
    }

    /* The free place shows no picture. The game looks for the water's surface in all
     * places of the list, also the free ones (STREAM_CalculateWaterLevel). */
    p16(d, last + 10, -1);
    p16(d, last + 6, 0);
    p16(d, leaf + 0xC, (int)n);
}

/* The faces of the terrain group at `tree` that are in the box leave it. If `in` is 0, those that are not.
 * With `goes`, only the faces that it chooses. */
static int drop_side(Drm *d, long tree, const short low[3], const short high[3], int in, int (*goes)(Drm *d, long face))
{
    long leaf = ptr(d, tree + 4), end = ptr(d, tree + 8);
    int dropped = 0, i;

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + 0xC) - 1; (i >= 0) && !d->bad; i--)
        {
            long face = ptr(d, leaf + 8) + i * FACE_SIZE;

            if ((face_in_box(d, face, low, high) == in) && ((goes == NULL) || goes(d, face)))
            {
                drop_face(d, leaf, i);
                dropped++;
            }
        }
    }

    return dropped;
}

int drop_faces(Drm *d, const short low[3], const short high[3])
{
    return drop_side(d, ptr(d, T(d) + T_TREES), low, high, 1, NULL);
}

int drop_some(Drm *d, const short low[3], const short high[3], int (*goes)(Drm *d, long face))
{
    return drop_side(d, ptr(d, T(d) + T_TREES), low, high, 1, goes);
}

int drop_group_faces(Drm *d, int id, const short low[3], const short high[3])
{
    long tree = find_tree(d, id);

    return (tree != 0) ? drop_side(d, tree, low, high, 1, NULL) : 0;
}

int list_corners(Drm *d, const short low[3], const short high[3], short (*corner)[3], int most)
{
    int corners = 0, at[3], n, k, order;
    long i;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES) * 3) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i / 3 * FACE_SIZE;

        face_corner(d, face, (int)(i % 3), at);

        for (k = 0; (k < 3) && (at[k] >= low[k]) && (at[k] <= high[k]); k++)
        {
        }

        if ((k < 3) || !is_drawn(d, face))
        {
            continue;
        }

        /* from the end to its place: by z, then y, then x */
        for (n = corners, order = 1; n > 0; n--)
        {
            for (k = 2, order = 0; (k >= 0) && (order == 0); k--)
            {
                order = at[k] - corner[n - 1][k];
            }

            if (order >= 0)
            {
                break;
            }
        }

        if (order == 0)
        {
            continue;
        }

        if (corners == most)
        {
            return 0;
        }

        memmove(corner[n + 1], corner[n], (size_t)(corners++ - n) * sizeof(corner[0]));

        for (k = 0; k < 3; k++)
        {
            corner[n][k] = (short)at[k];
        }
    }

    return d->bad ? 0 : corners;
}

#define TWIN_FAR        2       /* a later room's corners are up to this much away */

static int same_corners(Drm *d, long face, Drm *other, long otherFace)
{
    int a[3], b[3], k, i, same = 1;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, a);
        face_corner(other, otherFace, k, b);

        for (i = 0; i < 3; i++)
        {
            same = same && (abs(a[i] - b[i]) <= TWIN_FAR);
        }
    }

    return same;
}

/* the texture entry of a face that shows one of the pictures at their new places, or 0 */
static long picture_entry(Drm *d, long face, const ImageMove *picture, int pictures)
{
    long entry = ptr(d, T(d) + T_TEXSTART) + (g16(d, face + 10) & 0xFFFF);
    int i;
    Tex x;

    if (!is_drawn(d, face) || (entry + ENTRY_SIZE > d->size))
    {
        return 0;
    }

    read_tex(d->body + entry, &x);

    for (i = 0; i < pictures; i++)
    {
        if ((x.clutX == picture[i].toClutX) && (x.clutY == picture[i].toClutY))
        {
            return entry;
        }
    }

    return 0;
}

int take_pictures(Drm *d, Drm *from, const ImageMove *picture, int pictures, const short low[3], const short high[3])
{
    long faces = g32(d, T(d) + T_NUMFACES), others = g32(from, T(from) + T_NUMFACES), i, k;
    int made = 0;

    for (k = 0; (k < others) && !d->bad && !from->bad; k++)
    {
        long like = ptr(from, T(from) + T_FACES) + k * FACE_SIZE, entry = picture_entry(from, like, picture, pictures);

        for (i = 0; (i < faces) && (entry != 0) && !d->bad; i++)
        {
            long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE, end = ptr(d, T(d) + T_TEXEND);

            if (is_drawn(d, face) && face_in_box(d, face, low, high) && same_corners(d, face, from, like))
            {
                p16(d, face + 10, (int)(end - ptr(d, T(d) + T_TEXSTART)));
                insert(d, end, ENTRY_SIZE);

                if (d->bad || (end - ptr(d, T(d) + T_TEXSTART) + ENTRY_SIZE > 0xFFFF))
                {
                    return made;
                }

                memcpy(d->body + end, from->body + entry, ENTRY_SIZE);
                made++;
            }
        }
    }

    return made;
}

long signal_leaf(Drm *d)
{
    long tree = find_tree(d, -1), leaf = (tree != 0) ? ptr(d, tree) : 0;

    return ((leaf != 0) && (g16(d, leaf + 0xE) & 2)) ? leaf : 0;
}

void put_bounds(Drm *d, long leaf, const int box[6])
{
    int middle[3], r = 0, i, k;
    double square = 0;

    for (k = 0; k < 3; k++)
    {
        middle[k] = (box[k] + box[3 + k]) / 2;
        square += (double)(box[3 + k] - middle[k] + 1) * (box[3 + k] - middle[k] + 1);
    }

    while ((double)r * r < square)
    {
        r++;
    }

    for (i = 0; i < 2; i++)
    {
        for (k = 0; k < 6; k++)
        {
            p16(d, leaf + 0x10 + i * 0x0C + k * 2, box[k]);
        }

        for (k = 0; k < 4; k++)
        {
            p16(d, leaf + i * 0x28 + k * 2, (k < 3) ? middle[k] : r);
        }
    }
}

/* the leaf's bounds grow to hold all its faces */
static void fit_bounds(Drm *d, long leaf)
{
    int box[6], at[3], i, k;

    for (k = 0; k < 6; k++)
    {
        box[k] = g16(d, leaf + 0x10 + k * 2);
    }

    for (i = 0; (i < g16(d, leaf + 0xC) * 3) && !d->bad; i++)
    {
        face_corner(d, ptr(d, leaf + 8) + (i / 3) * FACE_SIZE, i % 3, at);

        for (k = 0; k < 3; k++)
        {
            box[k] = (at[k] < box[k]) ? at[k] : box[k];
            box[3 + k] = (at[k] > box[3 + k]) ? at[k] : box[3 + k];
        }
    }

    put_bounds(d, leaf, box);
}

/* a leaf with the faces from `face` on, and at least with the bounds `box` */
static void put_leaf(Drm *d, long leaf, long face, long faces, const int box[6])
{
    p32(d, leaf + 8, ptr(d, T(d) + T_FACES) + face * FACE_SIZE);
    add_reloc(d, leaf + 8);
    p16(d, leaf + 0xC, (int)faces);
    p16(d, leaf + 0xE, 2);
    put_bounds(d, leaf, box);
}

/* a leaf with the faces from `face` on, which are ready */
static void fill_leaf(Drm *d, long leaf, long face, long faces)
{
    int box[6];

    face_corner(d, ptr(d, T(d) + T_FACES) + face * FACE_SIZE, 0, box);
    memcpy(box + 3, box, 3 * sizeof(int));
    put_leaf(d, leaf, face, faces, box);
    fit_bounds(d, leaf);
}

void put_tree(Drm *d, long index, long face, int faces, const int box[6], int flags, int id)
{
    long leaf = append(d, LEAF_SIZE), tree = ptr(d, T(d) + T_TREES) + index * TREE_SIZE;
    int k;

    put_leaf(d, leaf, face, faces, box);

    for (k = 0; k < 3; k++)
    {
        p32(d, tree + k * 4, leaf + ((k == 2) ? LEAF_SIZE : 0));
        add_reloc(d, tree + k * 4);
    }

    p16(d, tree + 0x12, flags);
    p16(d, tree + 0x1A, id);
}

void add_empty_groups(Drm *d, int after, int n)
{
    long groups = ptr(d, T(d) + T_TREES) + (after + 1) * TREE_SIZE, leaf;
    int i, k;

    insert(d, groups, n * TREE_SIZE);
    leaf = append(d, LEAF_SIZE);
    p16(d, leaf + 0xE, 2);          /* a leaf */

    for (i = 0; i < n * 3; i++)
    {
        k = i % 3;
        p32(d, groups + (i / 3) * TREE_SIZE + k * 4, leaf + ((k == 2) ? LEAF_SIZE : 0));
        add_reloc(d, groups + (i / 3) * TREE_SIZE + k * 4);
        p16(d, groups + (i / 3) * TREE_SIZE + 0x1A, after + i / 3 + 1);
    }

    p32(d, T(d) + T_NUMTREES, g32(d, T(d) + T_NUMTREES) + n);
}

/* The part of a room that copy_part or take_group takes */
typedef struct
{
    Drm *from;
    long tree;                  /* its terrain group in `from` */
    const short *at, *look;
    double back;                /* how far behind the plane a corner can be, in lengths of `look` */
    int shift[3];
    long numVertices, numEntries;       /* those of `from` */
    long *vertex, *entry;       /* the new number of each of them, or -1 */
    long vertices, entries, faces, leaves;
} RoomPart;

#define PLANE_SLACK     10      /* a ring of corners is not exactly flat */

static int in_front(const RoomPart *p, long face)
{
    int at[3], k, i, in = is_drawn(p->from, face);

    for (k = 0; (k < 3) && in; k++)
    {
        double far = 0;

        face_corner(p->from, face, k, at);

        for (i = 0; i < 3; i++)
        {
            far += (double)(at[i] - p->at[i]) * p->look[i];
        }

        in = (far >= -p->back);
    }

    return in;
}

/* `list[i]` gets the next number, if it has none */
static void number(Drm *from, long *list, long count, long i, long *next)
{
    if (i >= count)
    {
        from->bad = 1;
    }
    else if (list[i] < 0)
    {
        list[i] = (*next)++;
    }
}

static long entry_of(Drm *d, long face) { return (g16(d, face + 10) & 0xFFFF) / ENTRY_SIZE; }

/* counts the part, and numbers its vertices and texture entries */
static void count_part(RoomPart *p)
{
    Drm *from = p->from;
    long leaf = ptr(from, p->tree + 4), end = ptr(from, p->tree + 8);
    int i, k;

    for (; (leaf < end) && !from->bad; leaf += LEAF_SIZE)
    {
        long before = p->faces;

        for (i = 0; (i < g16(from, leaf + 0xC)) && !from->bad; i++)
        {
            long face = ptr(from, leaf + 8) + i * FACE_SIZE;

            if (in_front(p, face))
            {
                number(from, p->entry, p->numEntries, entry_of(from, face), &p->entries);

                for (k = 0; k < 3; k++)
                {
                    number(from, p->vertex, p->numVertices, g16(from, face + k * 2) & 0xFFFF, &p->vertices);
                }

                p->faces++;
            }
        }

        p->leaves += (p->faces > before);
    }
}

/* writes the part to `d`, from vertex `nv`, face `nf`, texture entry `ne` and leaf `to` on */
static void write_part(const RoomPart *p, Drm *d, long nv, long nf, long ne, long to)
{
    Drm *from = p->from;
    long leaf = ptr(from, p->tree + 4), end = ptr(from, p->tree + 8);
    long morph = ptr(d, T(d) + T_MORPHCOLOR), other = ptr(from, T(from) + T_MORPHCOLOR), n;
    int i, k;

    for (n = 0; n < p->numVertices; n++)
    {
        long v = nv + p->vertex[n], at = ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE;

        if (p->vertex[n] < 0)
        {
            continue;
        }

        memcpy(d->body + at, from->body + ptr(from, T(from) + T_VERTICES) + n * VERTEX_SIZE, VERTEX_SIZE);

        for (k = 0; k < 3; k++)
        {
            p16(d, at + k * 2, g16(d, at + k * 2) + p->shift[k]);
        }

        if ((morph != 0) && (other != 0))
        {
            p16(d, morph + v * 2, g16(from, other + n * 2));
        }
    }

    for (n = 0; n < p->numEntries; n++)
    {
        if (p->entry[n] >= 0)
        {
            memcpy(d->body + ptr(d, T(d) + T_TEXSTART) + (ne + p->entry[n]) * ENTRY_SIZE,
                from->body + ptr(from, T(from) + T_TEXSTART) + n * ENTRY_SIZE, ENTRY_SIZE);
        }
    }

    for (; leaf < end; leaf += LEAF_SIZE)
    {
        long first = nf;

        for (i = 0; i < g16(from, leaf + 0xC); i++)
        {
            long face = ptr(from, leaf + 8) + i * FACE_SIZE, at = ptr(d, T(d) + T_FACES) + nf * FACE_SIZE;

            if (in_front(p, face))
            {
                for (k = 0; k < 3; k++)
                {
                    p16(d, at + k * 2, (int)(nv + p->vertex[g16(from, face + k * 2) & 0xFFFF]));
                }

                p16(d, at + 6, g16(from, face + 6));
                p16(d, at + 10, (int)((ne + p->entry[entry_of(from, face)]) * ENTRY_SIZE));
                set_normal(d, nf++);
            }
        }

        if (nf > first)
        {
            fill_leaf(d, to, first, nf - first);
            to += LEAF_SIZE;
        }
    }
}

/* The new leaves join a group's tree. `n` new nodes over the old root lead to it
 * and to them. The game goes to both sides of such a node, as its
 * plane divides nothing. The middle stays: the game puts the room around it. */
static void join_leaves(Drm *d, long tree, long n)
{
    long root = ptr(d, tree), old = root + n * NODE_SIZE, leaf = ptr(d, tree + 8) - n * LEAF_SIZE, i;
    int s, k;

    for (i = 0; (i < n) && !d->bad; i++)
    {
        long node = root + i * NODE_SIZE;

        for (s = 0; s < 2; s++)
        {
            long child = 2 * i + 1 + s;

            p32(d, node + 0x14 + s * 4, (child < n) ? root + child * NODE_SIZE : (child == n) ? old : leaf + (child - n - 1) * LEAF_SIZE);
            add_reloc(d, node + 0x14 + s * 4);
        }

        p16(d, node + 0xE, 1);

        for (k = 0; k < 4; k++)
        {
            p16(d, node + 0x24 + k * 2, (k & 1) ? -1 : 1);
        }
    }

    for (s = 0; (s < 2) && !d->bad; s++)        /* the material realm's sphere, then the spectral one's */
    {
        long sphere = old + s * ((g16(d, old + 0xE) & 2) ? 0x28 : 0x1C);
        double r = g16(d, sphere + 6) & 0xFFFF;

        for (i = 0; i < n; i++)
        {
            double square = 0, by;

            for (k = 0; k < 3; k++)
            {
                by = g16(d, leaf + i * LEAF_SIZE + k * 2) - g16(d, sphere + k * 2);
                square += by * by;
            }

            by = sqrt(square) + (g16(d, leaf + i * LEAF_SIZE + 6) & 0xFFFF);
            r = (by > r) ? by : r;
        }

        for (i = 0; i < n; i++)
        {
            memcpy(d->body + root + i * NODE_SIZE + s * 0x1C, d->body + sphere, 6);
            p16(d, root + i * NODE_SIZE + s * 0x1C + 6, (int)ceil(r));
        }
    }
}

/* room for `leaves` more leaves at the end of the group `index`, and for the nodes
 * that lead to them: how many nodes. An empty group gets a tree of its own, as
 * all empty groups have one leaf together. */
static long grow_tree(Drm *d, long index, long leaves)
{
    long tree = ptr(d, T(d) + T_TREES) + index * TREE_SIZE, root, nodes = leaves - 1;

    if ((ptr(d, tree + 4) + LEAF_SIZE == ptr(d, tree + 8)) && (g16(d, ptr(d, tree + 4) + 0xC) == 0))
    {
        append(d, 4);       /* else the end of the list before it is the new root, and moves with it when the tree grows */
        root = append(d, nodes * NODE_SIZE + leaves * LEAF_SIZE);
        p32(d, tree, root);
        p32(d, tree + 4, root + nodes * NODE_SIZE);
        p32(d, tree + 8, root + nodes * NODE_SIZE + leaves * LEAF_SIZE);

        return nodes;
    }

    insert(d, ptr(d, tree + 8), leaves * LEAF_SIZE);
    root = ptr(d, ptr(d, T(d) + T_TREES) + index * TREE_SIZE);
    insert(d, root, leaves * NODE_SIZE);
    p32(d, ptr(d, T(d) + T_TREES) + index * TREE_SIZE, root);

    return leaves;
}

/* the part joins the group `index` of `d`: 1, or 0 */
static int add_part(Drm *d, long index, RoomPart *p)
{
    Drm *from = p->from;
    long ne = (ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART)) / ENTRY_SIZE, tree = ptr(d, T(d) + T_TREES) + index * TREE_SIZE, nodes;
    long nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES);
    int done = 0;

    p->numVertices = g32(from, T(from) + T_NUMVERTICES);
    p->numEntries = (ptr(from, T(from) + T_TEXEND) - ptr(from, T(from) + T_TEXSTART)) / ENTRY_SIZE;

    /* a list with nothing in it has no place of its own, where it could grow */
    if ((p->numVertices < 0) || (p->numEntries < 0) || (ne <= 0) || (ptr(d, tree + 4) >= ptr(d, tree + 8)))
    {
        return 0;
    }

    p->back = PLANE_SLACK * sqrt((double)p->look[0] * p->look[0] + (double)p->look[1] * p->look[1] + (double)p->look[2] * p->look[2]);
    p->vertex = (long *)malloc((size_t)(p->numVertices + 1) * sizeof(long));
    p->entry = (long *)malloc((size_t)(p->numEntries + 1) * sizeof(long));

    if ((p->vertex != NULL) && (p->entry != NULL))
    {
        memset(p->vertex, -1, (size_t)p->numVertices * sizeof(long));
        memset(p->entry, -1, (size_t)p->numEntries * sizeof(long));
        count_part(p);

        if ((p->faces > 0) && !from->bad && (nv + p->vertices <= 0x7FFF) && ((ne + p->entries) * ENTRY_SIZE <= 0xFFFF))
        {
            grow_terrain(d, (int)p->vertices, (int)p->faces, 0);
            insert(d, ptr(d, T(d) + T_TEXEND), p->entries * ENTRY_SIZE);
            nodes = grow_tree(d, index, p->leaves);
            tree = ptr(d, T(d) + T_TREES) + index * TREE_SIZE;

            if (!d->bad)
            {
                write_part(p, d, nv, nf, ne, ptr(d, tree + 8) - p->leaves * LEAF_SIZE);
                join_leaves(d, tree, nodes);
            }

            done = !d->bad && !from->bad;
        }
    }

    free(p->vertex);
    free(p->entry);

    return done;
}

/* The way from the room `from` to its place beside `d`: 1, or 0 for no such
 * doorway. The game puts the lowest corners of the two doorways at one place
 * (STREAM_ConnectStream). */
static int room_shift(Drm *d, int num, Drm *from, int there, int shift[3])
{
    long portal = find_portal(d, num), other = find_portal(from, there);
    int k;

    for (k = 0; k < 3; k++)
    {
        shift[k] = g16(d, portal + 0x18 + k * 2) - g16(from, other + 0x18 + k * 2);
    }

    return (portal != 0) && (other != 0);
}

int copy_part(Drm *d, int num, Drm *from, int there, const short at[3], const short look[3])
{
    RoomPart p = { from, ptr(from, T(from) + T_TREES), at, look };

    return room_shift(d, num, from, there, p.shift) && add_part(d, 0, &p);
}

int take_group(Drm *d, Drm *from, int id, const short at[3], const short look[3], const int shift[3])
{
    long tree = find_tree(d, id), other = find_tree(from, id);
    RoomPart p = { from, other, at, look };

    if ((tree == 0) || (other == 0))
    {
        return 0;
    }

    memcpy(p.shift, shift, sizeof(p.shift));
    p16(d, tree + 0x12, g16(from, other + 0x12));

    return add_part(d, (tree - ptr(d, T(d) + T_TREES)) / TREE_SIZE, &p);
}

/* --- a hole in a floor --- */

#define MOST_CORNERS    (3 + OUTLINE_CORNERS)       /* each cut adds one at most */

/* a part of a floor tile: how much of each corner of the tile is in each of its own */
typedef struct
{
    double of[MOST_CORNERS][3];
    int corners;
} Tile;

/* over 0 when corner `k` is on the left of the line from `a` to `b`: its distance, times the line's length */
static double inside(const Tile *p, int k, const int tile[3][3], const short a[2], const short b[2])
{
    double x = 0, y = 0;
    int i;

    for (i = 0; i < 3; i++)
    {
        x += p->of[k][i] * tile[i][0];
        y += p->of[k][i] * tile[i][1];
    }

    return (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]);
}

/* the part of `p` on one side of the line: inside for a `sign` of 1, outside for -1 */
static Tile cut_piece(const Tile *p, const int tile[3][3], const short a[2], const short b[2], int sign)
{
    Tile out = { { { 0 } }, 0 };
    int k, i;

    for (k = 0; k < p->corners; k++)
    {
        int next = (k + 1) % p->corners;
        double here = inside(p, k, tile, a, b) * sign, there = inside(p, next, tile, a, b) * sign;

        if ((here >= 0) && (out.corners < MOST_CORNERS))
        {
            memcpy(out.of[out.corners++], p->of[k], sizeof(out.of[0]));
        }

        if (((here > 0) != (there > 0)) && (here != 0) && (there != 0) && (out.corners < MOST_CORNERS))
        {
            for (i = 0; i < 3; i++)
            {
                out.of[out.corners][i] = p->of[k][i] + (p->of[next][i] - p->of[k][i]) * here / (here - there);
            }

            out.corners++;
        }
    }

    return out;
}

/* the lists of `scratch`, a room that nobody needs any more, which get the pieces */
typedef struct
{
    Drm *d;
    long vertices, faces;
} Floor;

static int weigh(const double of[3], int a, int b, int c)
{
    return (int)rint(of[0] * a + of[1] * b + of[2] * c);
}

/* The piece of the floor's face `face` joins the lists, as a fan of triangles: 1, or 0 for no room or no picture */
static int add_piece(Floor *f, Drm *room, long face, const int tile[3][3], const Tile *p)
{
    Drm *d = f->d;
    long from = ptr(room, T(room) + T_TEXSTART) + (g16(room, face + 10) & 0xFFFF);
    const unsigned char *entry = room->body + from;
    int light[3][6], k, i, n;

    if ((f->vertices + p->corners > g32(d, T(d) + T_NUMVERTICES)) || (f->faces + p->corners > g32(d, T(d) + T_NUMFACES)) ||
        ((f->faces + p->corners) * ENTRY_SIZE > ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART)) ||
        (g16(room, face + 10) == -1) || (from + ENTRY_SIZE > ptr(room, T(room) + T_TEXEND)))
    {
        return 0;
    }

    for (k = 0; k < 3; k++)
    {
        get_light(room, g16(room, face + k * 2) & 0xFFFF, light[k]);
    }

    for (k = 0; k < p->corners; k++)
    {
        long at = ptr(d, T(d) + T_VERTICES) + (f->vertices + k) * VERTEX_SIZE;
        int own[6];

        /* the byte after the colour tells how it is drawn */
        memcpy(d->body + at, room->body + ptr(room, T(room) + T_VERTICES) + (g16(room, face) & 0xFFFF) * VERTEX_SIZE, VERTEX_SIZE);

        for (i = 0; i < 3; i++)
        {
            p16(d, at + i * 2, weigh(p->of[k], tile[0][i], tile[1][i], tile[2][i]));
        }

        for (i = 0; i < 6; i++)
        {
            own[i] = weigh(p->of[k], light[0][i], light[1][i], light[2][i]);
        }

        put_light(d, f->vertices + k, own);
    }

    for (n = 2; n < p->corners; n++, f->faces++)
    {
        const int corner[3] = { 0, n - 1, n };
        long at = ptr(d, T(d) + T_FACES) + f->faces * FACE_SIZE;
        unsigned char *own = d->body + ptr(d, T(d) + T_TEXSTART) + f->faces * ENTRY_SIZE;

        memcpy(own, entry, ENTRY_SIZE);

        for (k = 0; k < 3; k++)
        {
            p16(d, at + k * 2, (int)(f->vertices + corner[k]));

            for (i = 0; i < 2; i++)
            {
                own[k * 4 + i] = (unsigned char)weigh(p->of[corner[k]], entry[i], entry[4 + i], entry[8 + i]);
            }
        }

        p16(d, at + 6, g16(room, face + 6));
        p16(d, at + 10, (int)(f->faces * ENTRY_SIZE));
    }

    f->vertices += p->corners;

    return !d->bad;
}

int cut_floor(Drm *d, Drm *scratch, const short (*outline)[2], int corners, int height)
{
    static const short all[3] = { 0 };
    static const int box[6] = { 0 }, same[3] = { 0 };
    const short low[3] = { -0x8000, -0x8000, (short)(height - 5) }, high[3] = { 0x7FFF, 0x7FFF, (short)(height + 5) };
    long tree = find_tree(d, 0), leaf = ptr(d, tree + 4), end = ptr(d, tree + 8);
    Floor f = { scratch, 0, 0 };
    int i, k, side, room = (corners <= OUTLINE_CORNERS);

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + 0xC) - 1; (i >= 0) && !d->bad && room; i--)
        {
            long face = ptr(d, leaf + 8) + i * FACE_SIZE;
            Tile in = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, 3 };
            Floor before = f;
            int tile[3][3];

            if (!face_in_box(d, face, low, high))
            {
                continue;
            }

            for (k = 0; k < 3; k++)
            {
                face_corner(d, face, k, tile[k]);
            }

            for (side = 0; (side < corners) && room; side++)
            {
                const short *a = outline[side], *b = outline[(side + 1) % corners];
                Tile out = cut_piece(&in, tile, a, b, -1);

                in = cut_piece(&in, tile, a, b, 1);
                room = (out.corners < 3) || add_piece(&f, d, face, tile, &out);
            }

            if (in.corners < 3)     /* the outline does not touch it */
            {
                f = before;
            }
            else
            {
                drop_face(d, leaf, i);
            }
        }
    }

    if (!room)
    {
        return 0;
    }

    put_tree(scratch, (find_tree(scratch, 0) - ptr(scratch, T(scratch) + T_TREES)) / TREE_SIZE, 0, (int)f.faces, box, g16(d, tree + 0x12), 0);

    return take_group(d, scratch, 0, all, all, same);
}

/* The normal as the lists have it: with x >= 0, and its main axis in the top
 * bits of x. -1 for one that is in the list in the other direction, or 1. */
static int pack_normal(const double n[3], int c[3])
{
    double length = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    int axis = 0, sign, k;

    for (k = 0; k < 3; k++)
    {
        c[k] = (length > 0) ? (int)rint(n[k] / length * 4096) : 0;
        axis = (abs(c[k]) > abs(c[axis])) ? k : axis;
    }

    sign = ((c[0] < 0) || ((c[0] == 0) && ((c[1] < 0) || ((c[1] == 0) && (c[2] < 0))))) ? -1 : 1;

    for (k = 0; k < 3; k++)
    {
        c[k] *= sign;
    }

    c[0] |= axis << 13;

    return sign;
}

/* the index of a normal, which joins the list if it is new. The vector need not have a length of one. */
static int normal_index(Drm *d, const double n[3])
{
    long count = g32(d, T(d) + T_NUMNORMALS), i;
    int c[3], sign = pack_normal(n, c);

    /* index 0 has no other direction */
    for (i = 1; (i < count) && !d->bad; i++)
    {
        long at = ptr(d, T(d) + T_NORMALS) + i * 6;

        if (((g16(d, at) & 0x1FFF) == (c[0] & 0x1FFF)) && (g16(d, at + 2) == c[1]) && (g16(d, at + 4) == c[2]))
        {
            return (int)i * sign;
        }
    }

    /* a list that is the last thing in the body grows where it is */
    i = ptr(d, T(d) + T_NORMALS);

    if (i + ((count * 6 + 3) & ~3L) == d->size)
    {
        append(d, (((count + 1) * 6 + 3) & ~3L) - ((count * 6 + 3) & ~3L));
    }
    else
    {
        i = move_to_end(d, T(d) + T_NORMALS, count * 6, (count + 1) * 6);
    }

    i += count * 6;
    p16(d, i, c[0]);
    p16(d, i + 2, c[1]);
    p16(d, i + 4, c[2]);
    p32(d, T(d) + T_NUMNORMALS, count + 1);

    return (int)count * sign;
}

/* the texture entry of a wall with a corner at `like`: its offset, or -1 */
static long wall_entry(Drm *d, const short like[3])
{
    long i;
    int k;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int at[3];

        for (k = 0; (k < 3) && is_drawn(d, face); k++)
        {
            face_corner(d, face, k, at);

            if ((at[0] == like[0]) && (at[1] == like[1]) && (at[2] == like[2]) && (abs(normal_z(d, face)) < UPRIGHT))
            {
                return g16(d, face + 10) & 0xFFFF;
            }
        }
    }

    return -1;
}

/* the part of a picture that a texture entry shows: the lowest u and v, then the highest */
static void picture_box(const unsigned char *entry, int uv[4])
{
    int k;

    for (k = 0; k < 2; k++)
    {
        uv[k] = MIN(entry[k], MIN(entry[4 + k], entry[8 + k]));
        uv[2 + k] = MAX(entry[k], MAX(entry[4 + k], entry[8 + k]));
    }
}

/* Face `face` and the texture entry at `entry`, which has the picture already, become half
 * `half` of a rectangle. `corner` goes round it from the picture's lower left on. */
static void put_half(Drm *d, long face, long entry, int half, const long corner[4], const int uv[4])
{
    static const int part[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
    long at = ptr(d, T(d) + T_FACES) + face * FACE_SIZE, to = ptr(d, T(d) + T_TEXSTART) + entry;
    int k;

    for (k = 0; (k < 3) && !d->bad; k++)
    {
        int c = part[half][k];

        d->body[to + k * 4] = (unsigned char)uv[((c == 1) || (c == 2)) ? 2 : 0];
        d->body[to + k * 4 + 1] = (unsigned char)uv[(c > 1) ? 1 : 3];
        p16(d, at + k * 2, (int)corner[c]);
    }

    p16(d, at + 10, (int)entry);
    set_normal(d, face);
}

int add_wall(Drm *d, const Wall *wall, const short like[3], int id)
{
    int tiles = wall->columns * wall->rows - wall->openColumns * wall->openRows, uv[4], i, k, c;
    int box[6] = { wall->at[0], wall->at[1], wall->at[2], wall->at[0] + wall->columns * TILE, wall->at[1], wall->at[2] + wall->rows * TILE };
    long nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES), nt = g32(d, T(d) + T_NUMTREES), old = nf;
    long entry = wall_entry(d, like), end = ptr(d, T(d) + T_TEXEND), entries = end - ptr(d, T(d) + T_TEXSTART);
    unsigned char image[ENTRY_SIZE];

    if ((entry < 0) || (entry + ENTRY_SIZE > entries) || (entries + tiles * 2 * ENTRY_SIZE > 0xFFFF))
    {
        return 0;
    }

    memcpy(image, d->body + ptr(d, T(d) + T_TEXSTART) + entry, ENTRY_SIZE);

    picture_box(image, uv);
    grow_terrain(d, tiles * 4, tiles * 2, 1);
    insert(d, ptr(d, T(d) + T_TEXEND), tiles * 2 * ENTRY_SIZE);

    for (i = 0; (i < wall->columns * wall->rows) && !d->bad; i++)
    {
        int x = i % wall->columns, z = i / wall->columns;

        if ((z < wall->openRows) && (abs(2 * x + 1 - wall->columns) < wall->openColumns))
        {
            continue;
        }

        /* the corners from the bottom left on, and left is +x */
        for (c = 0; c < 4; c++)
        {
            int at[3] = { wall->at[0] + (x + ((c == 0) || (c == 3))) * TILE, wall->at[1], wall->at[2] + (z + (c > 1)) * TILE };
            long v = ptr(d, T(d) + T_VERTICES) + (nv + c) * VERTEX_SIZE, from;
            double far;

            if ((from = nearest_corner(d, old, at, &far)) < 0)
            {
                return 0;
            }

            memcpy(d->body + v, d->body + ptr(d, T(d) + T_VERTICES) + from * VERTEX_SIZE, VERTEX_SIZE);

            for (k = 0; k < 3; k++)
            {
                p16(d, v + k * 2, at[k]);
            }

            if (ptr(d, T(d) + T_MORPHCOLOR) != 0)
            {
                p16(d, ptr(d, T(d) + T_MORPHCOLOR) + (nv + c) * 2, g16(d, ptr(d, T(d) + T_MORPHCOLOR) + from * 2));
            }
        }

        for (k = 0; k < 2; k++, nf++, entries += ENTRY_SIZE)
        {
            const long corner[4] = { nv, nv + 1, nv + 2, nv + 3 };

            memcpy(d->body + ptr(d, T(d) + T_TEXSTART) + entries, image, ENTRY_SIZE);
            put_half(d, nf, entries, k, corner, uv);
        }

        nv += 4;
    }

    put_tree(d, nt, old, tiles * 2, box, 0, id);

    return !d->bad;
}

/* --- a prototype's room in the place of the disc's --- */

#define L_DAYLIGHT      0x13C   /* Level.TODLighting and the times' other colours and fogs */
#define DAYLIGHT_SIZE   0x44

/* the unit flags and the colours of the times of day are the disc's */
static void take_daylight(Drm *d, Drm *disc)
{
    if (disc->size < L_DAYLIGHT + DAYLIGHT_SIZE)
    {
        disc->bad = 1;
        return;
    }

    p32(d, L_UNIT_FLAGS, g32(disc, L_UNIT_FLAGS));
    memcpy(d->body + L_DAYLIGHT, disc->body + L_DAYLIGHT, DAYLIGHT_SIZE);
}

/* The room gets the disc's unit number for `name`. Its events wait for its own
 * signals, so they get it too. 1, or 0 for an event that waits for more. */
static int name_unit(Drm *d, const char *name)
{
    long unit = g32(d, L_UNIT_ID);
    int others;

    p32(d, L_UNIT_ID, hash_unit(name));
    move_event_objects(d, EVENT_ID_SIGNAL, unit, hash_unit(name), &others);

    return (others == 0) && !d->bad;
}

/* the first texture entry that shows the quad's picture, or 0 */
static long entry_showing(Drm *d, const Quad *q)
{
    long e, end = ptr(d, T(d) + T_TEXEND);
    Tex t;

    for (e = ptr(d, T(d) + T_TEXSTART); (e < end) && !d->bad; e += ENTRY_SIZE)
    {
        read_tex(d->body + e, &t);

        if ((t.x0 == q->x) && (t.y0 == q->y) && (t.y1 == q->y + ((q->lines != 0) ? q->lines : 64) - 1))
        {
            return e;
        }
    }

    return 0;
}

int add_quads(Drm *d, const short (*corner)[3], int corners, const Quad *quad, int quads)
{
    long nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES), index[QUAD_CORNERS], entries, faces = 0, nodes, tree, v;
    int added = 0, i, k, light[6];

    for (i = 0; i < corners; i++)
    {
        for (v = 0; (v < nv) && (memcmp(d->body + ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE, corner[i], 6) != 0); v++)
        {
        }

        index[i] = (v < nv) ? v : nv + added++;
    }

    for (i = 0; i < quads; i++)
    {
        faces += (quad[i].at[3] != quad[i].at[2]) ? 2 : 1;
    }

    grow_terrain(d, added, (int)faces, 0);
    entries = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART);
    insert(d, ptr(d, T(d) + T_TEXEND), faces * ENTRY_SIZE);

    if ((index[0] >= nv) || (entries + faces * ENTRY_SIZE > 0xFFFF) || (ptr(d, T(d) + T_MORPHCOLOR) == 0) || d->bad)
    {
        return 0;
    }

    for (i = 1; i < corners; i++)
    {
        long to = ptr(d, T(d) + T_VERTICES) + index[i] * VERTEX_SIZE;

        if (index[i] >= nv)
        {
            memcpy(d->body + to, d->body + ptr(d, T(d) + T_VERTICES) + index[i - 1] * VERTEX_SIZE, VERTEX_SIZE);
            memcpy(d->body + to, corner[i], 6);
            get_light(d, index[i - 1], light);
            put_light(d, index[i], light);
        }
    }

    for (i = 0, v = nf; i < quads; i++)
    {
        const Quad *q = &quad[i];
        const long own[4] = { index[q->at[0]], index[q->at[1]], index[q->at[2]], index[q->at[3]] };
        long from = entry_showing(d, q);
        int uv[4];

        if (from == 0)
        {
            return 0;
        }

        picture_box(d->body + from, uv);
        uv[1] += q->skip;

        if (q->flip)
        {
            k = uv[1];
            uv[1] = uv[3];
            uv[3] = k;
        }

        for (k = 0; k < ((q->at[3] != q->at[2]) ? 2 : 1); k++, v++, entries += ENTRY_SIZE)
        {
            memcpy(d->body + ptr(d, T(d) + T_TEXSTART) + entries, d->body + from, ENTRY_SIZE);
            put_half(d, v, entries, k, own, uv);
        }
    }

    nodes = grow_tree(d, 0, 1);
    tree = ptr(d, T(d) + T_TREES);
    fill_leaf(d, ptr(d, tree + 8) - LEAF_SIZE, nf, faces);
    join_leaves(d, tree, nodes);

    return !d->bad;
}

/* --- walls that go on --- */

#define EDGE_SLACK      48      /* one end of a level edge can be so much higher: 39 for two tiles of undrct1 */
#define LEAST_WALL      100     /* a wall under an edge is at least so high */

/* An edge of a drawn face that no other one has. The face is a half of a tile. `end` goes the way that
 * the face goes round, and `low` is its third corner. */
typedef struct
{
    long face;                  /* its number */
    int end[2], low;            /* 0 to 2 */
    int at[2][3];
    int rows;                   /* the tiles that go over it. They are about as high as this one */
    long over[2];               /* the first new corner over each end, in the list of new ones */
} OpenEdge;

static long face_at(Drm *d, long face)
{
    return ptr(d, T(d) + T_FACES) + face * FACE_SIZE;
}

/* the texture entry of the edge's face */
static long entry_at(Drm *d, const OpenEdge *e)
{
    return ptr(d, T(d) + T_TEXSTART) + (g16(d, face_at(d, e->face) + 10) & 0xFFFF);
}

/* the number of the corner at end `k` */
static long end_corner(Drm *d, const OpenEdge *e, int k)
{
    return g16(d, face_at(d, e->face) + e->end[k] * 2) & 0xFFFF;
}

static int is_at(const int a[3], const int b[3])
{
    return (abs(a[0] - b[0]) <= TWIN_FAR) && (abs(a[1] - b[1]) <= TWIN_FAR) && (abs(a[2] - b[2]) <= TWIN_FAR);
}

/* 1 if the face has a corner at both places */
static int has_edge(Drm *d, long face, const int a[3], const int b[3])
{
    int at[3], k, has = 0;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);
        has |= is_at(at, a) | (is_at(at, b) << 1);
    }

    return has == 3;
}

/* The numbers of the drawn faces of the first terrain group with a corner over `low`: a list of malloc, or NULL */
static long *faces_over(Drm *d, int low, int *count)
{
    long tree = ptr(d, T(d) + T_TREES), leaf, *list = (long *)malloc((size_t)(g32(d, T(d) + T_NUMFACES) + 1) * sizeof(long));
    int i, k, at[3];

    *count = 0;

    for (leaf = ptr(d, tree + 4); (list != NULL) && (leaf < ptr(d, tree + 8)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + 0xC)) && !d->bad && (*count < g32(d, T(d) + T_NUMFACES)); i++)
        {
            long face = ptr(d, leaf + 8) + i * FACE_SIZE;
            int over = 0;

            for (k = 0; k < 3; k++)
            {
                face_corner(d, face, k, at);
                over |= (at[2] > low);
            }

            if (over && is_drawn(d, face))
            {
                d->bad |= (ptr(d, T(d) + T_TEXSTART) + (g16(d, face + 10) & 0xFFFF) + ENTRY_SIZE > d->size);
                list[(*count)++] = (face - face_at(d, 0)) / FACE_SIZE;
            }
        }
    }

    return list;
}

/* The open edges over `low` with a wall under them. With `slope` they are those of tiles whose other half is
 * missing. Without it they are the level ones that need more tiles, up to `to`. A list of malloc, or NULL. */
static OpenEdge *open_edges(Drm *d, int low, int to, int slope, int *count)
{
    int faces, i, k, n;
    long *face = faces_over(d, low, &faces);
    OpenEdge *list = (face != NULL) ? (OpenEdge *)malloc((size_t)(faces * 3 + 1) * sizeof(*list)) : NULL;

    *count = 0;

    for (i = 0; (i < faces * 3) && (list != NULL); i++)
    {
        OpenEdge *e = &list[*count];
        int third[3], rise, open, high, middle, step;

        e->face = face[i / 3];
        e->end[0] = i % 3;
        e->end[1] = (i + 1) % 3;
        e->low = (i + 2) % 3;

        for (k = 0; k < 2; k++)
        {
            face_corner(d, face_at(d, e->face), e->end[k], e->at[k]);
        }

        face_corner(d, face_at(d, e->face), e->low, third);
        rise = e->at[1][2] - e->at[0][2];
        high = rise > 0;
        open = (e->at[high][2] > low) && !is_at(e->at[0], e->at[1]);

        if (slope)      /* the third corner is under the higher end, and level with the lower one */
        {
            const int under[3] = { e->at[high][0], e->at[high][1], e->at[!high][2] };

            open = open && (abs(rise) > LEAST_WALL) && is_at(third, under) && !is_at(third, e->at[!high]);
        }
        else
        {
            middle = e->at[0][2] + rise / 2;
            step = middle - third[2];
            open = open && (abs(rise) <= EDGE_SLACK) && (step > LEAST_WALL) && (to > middle);
            e->rows = open ? (to - middle + step / 2) / step : 0;
            open = e->rows > 0;
        }

        for (n = 0; (n < faces) && open; n++)
        {
            open = (face[n] == e->face) || !has_edge(d, face_at(d, face[n]), e->at[0], e->at[1]);
        }

        *count += open;
    }

    free(face);

    return list;
}

/* corner `k` of the entry at `to` gets the place in the picture of corner `at` of the edge's face, moved `times` by `by` */
static void put_uv(Drm *d, const OpenEdge *e, long to, int k, int at, const int by[2], int times)
{
    long uv = entry_at(d, e) + at * 4;

    d->body[to + k * 4] = (unsigned char)(d->body[uv] + by[0] * times);
    d->body[to + k * 4 + 1] = (unsigned char)(d->body[uv + 1] + by[1] * times);
}

/* the way in the picture from the edge down to the third corner, which can be under any place of the edge */
static void way_down(Drm *d, const OpenEdge *e, int by[2])
{
    const unsigned char *uv = d->body + entry_at(d, e);
    double x = e->at[1][0] - e->at[0][0], y = e->at[1][1] - e->at[0][1], along;
    int third[3], i;

    face_corner(d, face_at(d, e->face), e->low, third);
    along = ((third[0] - e->at[0][0]) * x + (third[1] - e->at[0][1]) * y) / (x * x + y * y);

    for (i = 0; i < 2; i++)
    {
        double a = uv[e->end[0] * 4 + i], b = uv[e->end[1] * 4 + i];

        by[i] = (int)rint(uv[e->low * 4 + i] - a - (b - a) * along);
    }
}

static void put_corners(Drm *d, long face, long a, long b, long c, long entry)
{
    long at = face_at(d, face);

    p16(d, at, (int)a);
    p16(d, at + 2, (int)b);
    p16(d, at + 4, (int)c);
    p16(d, at + 10, (int)entry);
    set_normal(d, face);
}

/* corner `to` is over the corner `from` of an edge's face, with its light */
static void put_over(Drm *d, long to, long from, int height)
{
    long list = ptr(d, T(d) + T_VERTICES);
    int light[6];

    memcpy(d->body + list + to * VERTEX_SIZE, d->body + list + from * VERTEX_SIZE, VERTEX_SIZE);
    p16(d, list + to * VERTEX_SIZE + 4, height);
    get_light(d, from, light);
    put_light(d, to, light);
}

/* Room for so many more corners, faces, texture entries and leaves. Returns the number of new nodes, or -1. */
static long grow_walls(Drm *d, long corners, long faces, long entries, long leaves)
{
    long size = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART);

    if ((ptr(d, T(d) + T_MORPHCOLOR) == 0) || (g32(d, T(d) + T_NUMVERTICES) + corners > 0x7FFF) || (size + entries * ENTRY_SIZE > 0xFFFF))
    {
        return -1;
    }

    grow_terrain(d, (int)corners, (int)faces, 0);
    insert(d, ptr(d, T(d) + T_TEXEND), entries * ENTRY_SIZE);

    return d->bad ? -1 : grow_tree(d, 0, leaves);
}

/* A tile with only one half gets the other one, so that its top is level. 1, or 0. */
static int fill_tiles(Drm *d, int low)
{
    long nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES), entry = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART), nodes;
    int count, i;
    OpenEdge *edge = open_edges(d, low, 0, 1, &count);

    if ((edge == NULL) || (count == 0))
    {
        free(edge);
        return edge != NULL;
    }

    nodes = grow_walls(d, count, count, count, 1);

    for (i = 0; (i < count) && (nodes >= 0) && !d->bad; i++, entry += ENTRY_SIZE)
    {
        const OpenEdge *e = &edge[i];
        int high = e->at[1][2] > e->at[0][2], down[2];
        long to = ptr(d, T(d) + T_TEXSTART) + entry;

        put_over(d, nv + i, end_corner(d, e, !high), e->at[high][2]);
        memcpy(d->body + to, d->body + entry_at(d, e), ENTRY_SIZE);
        way_down(d, e, down);
        put_uv(d, e, to, 0, e->end[1], down, 0);
        put_uv(d, e, to, 1, e->end[0], down, 0);
        put_uv(d, e, to, 2, e->end[!high], down, -1);
        put_corners(d, nf + i, end_corner(d, e, 1), end_corner(d, e, 0), nv + i, entry);
    }

    free(edge);

    if (nodes >= 0)
    {
        fill_leaf(d, ptr(d, ptr(d, T(d) + T_TREES) + 8) - LEAF_SIZE, nf, count);
        join_leaves(d, ptr(d, T(d) + T_TREES), nodes);
    }

    return (nodes >= 0) && !d->bad;
}

int raise_walls(Drm *d, int low, int to)
{
    long nv, nf, first, nodes, corners = 0, faces = 0;
    int count = 0, i, k, n, filled = fill_tiles(d, low);
    OpenEdge *edge = filled ? open_edges(d, low, to, 0, &count) : NULL;

    /* two edges that meet have the same corners over their end */
    for (i = 0; i < count * 2; i++)
    {
        OpenEdge *e = &edge[i / 2];

        for (n = 0; (n < i) && !(is_at(edge[n / 2].at[n % 2], e->at[i % 2]) && (edge[n / 2].rows == e->rows)); n++)
        {
        }

        e->over[i % 2] = (n < i) ? edge[n / 2].over[n % 2] : corners;
        corners += (n < i) ? 0 : e->rows;
        faces += (i % 2) * e->rows * 2;
    }

    nv = g32(d, T(d) + T_NUMVERTICES);
    nf = g32(d, T(d) + T_NUMFACES);
    first = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART);
    nodes = (count > 0) ? grow_walls(d, corners, faces, count * 2, count) : -1;

    /* For each edge: its corners, the two halves of a tile that all its rows show, and a leaf with its faces */
    for (i = 0; (i < count) && (nodes >= 0) && !d->bad; i++, first += 2 * ENTRY_SIZE)
    {
        const OpenEdge *e = &edge[i];
        long entry = ptr(d, T(d) + T_TEXSTART) + first, corner[2] = { end_corner(d, e, 0), end_corner(d, e, 1) };
        int down[2];

        way_down(d, e, down);

        /* the tile is end 1, end 0, and over them end 0 and end 1 */
        for (k = 0; k < 2; k++, entry += ENTRY_SIZE)
        {
            memcpy(d->body + entry, d->body + entry_at(d, e), ENTRY_SIZE);
            put_uv(d, e, entry, 0, e->end[1], down, 1);
            put_uv(d, e, entry, 1, e->end[0], down, !k);
            put_uv(d, e, entry, 2, e->end[k], down, 0);
        }

        for (n = 0; n < e->rows; n++)
        {
            const long over[2] = { nv + e->over[0] + n, nv + e->over[1] + n };

            for (k = 0; k < 2; k++)
            {
                put_over(d, over[k], end_corner(d, e, k), e->at[k][2] + (to - e->at[k][2]) * (n + 1) / e->rows);
            }

            put_corners(d, nf + n * 2, corner[1], corner[0], over[0], first);
            put_corners(d, nf + n * 2 + 1, corner[1], over[0], over[1], first + ENTRY_SIZE);
            memcpy(corner, over, sizeof(corner));
        }

        fill_leaf(d, ptr(d, ptr(d, T(d) + T_TREES) + 8) - (count - i) * LEAF_SIZE, nf, e->rows * 2);
        nf += e->rows * 2;
    }

    free(edge);

    if (nodes >= 0)
    {
        join_leaves(d, ptr(d, T(d) + T_TREES), nodes);
    }

    return (nodes >= 0) && !d->bad;
}

/* A new list: that of a prototype has objects that the disc lacks. */
void name_objects(Drm *d, const char *const *object, int objects)
{
    long names = append(d, 4);
    int i;

    p16(d, names, 255);
    p32(d, 0x8C, names);
    add_reloc(d, 0x8C);

    for (i = 0; i < objects; i++)
    {
        add_object_name(d, object[i]);
    }
}

#define MAX_OWN         4       /* objects of the prototype's room */

/* The room's objects are the disc's, then its own, then `more` empty ones: the
 * place of the first empty one, or 0. A marker, which nothing shows, has the
 * place of each object that does not come along. */
static long add_contents(Drm *d, Drm *disc, const Contents *c, int more)
{
    long start = find_intro(d, "raziel", 0), intro = ptr(disc, T(disc) + 0x0C), it;
    int count = (int)g32(disc, T(disc) + 0x08), had = (int)g32(d, T(d) + 0x08), kept = 0, found = 0, markers = 0, i, k;
    unsigned char raziel[INTRO_SIZE], mine[MAX_OWN][INTRO_SIZE];

    if ((start == 0) || (find_intro(disc, "raziel", 0) == 0) || (had - 1 > MAX_OWN) || (count <= 0) || (count > 100) || (count - 1 - c->contents + had - 1 != c->ids))
    {
        return 0;
    }

    for (i = 0; i < had; i++)
    {
        it = ptr(d, T(d) + 0x0C) + i * INTRO_SIZE;

        if ((ptr(d, it + 0x30) != 0) || (ptr(d, it + 0x38) != 0) || (g32(d, it + 0x3C) != 0) || (it + INTRO_SIZE > d->size))
        {
            return 0;
        }

        memcpy((it == start) ? raziel : mine[kept], d->body + it, INTRO_SIZE);
        kept += (it != start);
    }

    it = grow_intros(d, count + kept + more - had);

    for (i = 0; (i < count) && !d->bad && !disc->bad; i++, it += INTRO_SIZE, intro += INTRO_SIZE)
    {
        const Content *content = NULL;
        Turn turn = { { 0, 0, 0 }, { 0, 0, 0 }, 0, 0 };
        short at[3];

        for (k = 0; k < c->contents; k++)
        {
            content = (find_intro(disc, c->content[k].name, c->content[k].num) == intro) ? &c->content[k] : content;
        }

        memset(d->body + it, 0, INTRO_SIZE);

        if (find_intro(disc, "raziel", 0) == intro)     /* the prototype's start, with the disc's number */
        {
            memcpy(d->body + it, raziel, INTRO_SIZE);
            p32(d, it + 0x14, g32(disc, intro + 0x14));
            continue;
        }

        if (content == NULL)
        {
            memcpy(at, raziel + 0x20, sizeof(at));
            put_intro(d, it, "marker", 1, c->firstId + kept + markers++, at);
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            turn.from[k] = g16(disc, intro + 0x20 + k * 2);
            turn.to[k] = turn.from[k] + c->shift[k];
        }

        turn.to[0] = (content->x != 0) ? content->x : turn.to[0];
        turn.to[1] = (content->y != 0) ? content->y : turn.to[1];
        turn.to[2] += content->up;

        if (!copy_intro(d, it, disc, intro, &turn))
        {
            return 0;
        }

        found++;
    }

    for (i = 0; (i < kept) && !d->bad; i++, it += INTRO_SIZE)
    {
        memcpy(d->body + it, mine[i], INTRO_SIZE);
        p32(d, it + 0x14, c->firstId + i);
    }

    name_objects(d, c->object, c->objects);

    return ((found == c->contents) && !d->bad && !disc->bad) ? it : 0;
}

/* the disc's daylight and number of groups: 1, or 0 */
static int fit_place(Drm *d, Drm *disc, int after)
{
    long groups = g32(disc, T(disc) + T_NUMTREES) - g32(d, T(d) + T_NUMTREES);

    if ((groups < 0) || (groups > 16))
    {
        return 0;
    }

    take_daylight(d, disc);
    add_empty_groups(d, after, (int)groups);

    return !d->bad && !disc->bad;
}

long take_place(Drm *d, Drm *disc, const char *name, const Contents *c, int after, int more)
{
    return (name_unit(d, name) && fit_place(d, disc, after)) ? add_contents(d, disc, c, more) : 0;
}

int keep_place(Drm *d, Drm *disc, const char *name, long firstId, const char *const *object, int objects, int after)
{
    static const int own[] = { EVENT_ID_SIGNAL, EVENT_ID_EVENT, EVENT_ID_INSTANCE };
    long unit = g32(d, L_UNIT_ID);
    int moved = 0, others = 0, all = 0, i;

    for (i = 0; i < COUNT(own); i++)
    {
        int n = move_event_objects(d, own[i], unit, hash_unit(name), &others);

        moved += n;
        all = n + others;
    }

    p32(d, L_UNIT_ID, hash_unit(name));
    name_objects(d, object, objects);

    return (moved > 0) && (moved == all) && fit_place(d, disc, after) && renumber_intros(d, firstId);
}

/* --- light --- */

void get_light(Drm *d, long v, int light[6])
{
    long at = ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + 8, morph = ptr(d, T(d) + T_MORPHCOLOR);
    int spectral = g16(d, morph + v * 2), k;

    for (k = 0; k < 6; k++)
    {
        light[k] = (k >= 3) ? (spectral >> ((k - 3) * 5)) & 31 : (at + k < d->size) ? d->body[at + k] : 0;
    }
}

void put_light(Drm *d, long v, const int light[6])
{
    long at = ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + 8, morph = ptr(d, T(d) + T_MORPHCOLOR);
    int spectral = g16(d, morph + v * 2) & 0x8000, material = g16(d, at - 2) & 0x8000, k;

    if (morph == 0)
    {
        d->bad = 1;
        return;
    }

    for (k = 0; k < 6; k++)
    {
        int most = (k < 3) ? 255 : 31, value = (light[k] < 0) ? 0 : (light[k] > most) ? most : light[k];

        if (k >= 3)
        {
            spectral |= value << ((k - 3) * 5);
        }
        else if (at + k < d->size)
        {
            d->body[at + k] = (unsigned char)value;
            material |= (value >> 3) << (k * 5);
        }
    }

    /* TVertex.rgb15: the light that comes back after a shift, and with the time of day */
    p16(d, at - 2, material);
    p16(d, morph + v * 2, spectral);
}

/* the corner that is nearest to `at`. Of those at one place, the one whose light
 * is most like `light`. `far` gets the greatest distance along an axis. */
static long twin_of(Drm *d, const int at[3], const int light[6], int *far)
{
    long corners = ptr(d, T(d) + T_VERTICES), count = g32(d, T(d) + T_NUMVERTICES), best = -1, v;
    int least = 0, k;

    for (v = 0; (v < count) && !d->bad; v++)
    {
        int away = 0, other[6], unlike = 0;

        for (k = 0; k < 3; k++)
        {
            int by = abs(g16(d, corners + v * VERTEX_SIZE + k * 2) - at[k]);

            away = (by > away) ? by : away;
        }

        if ((best >= 0) && (away > *far))
        {
            continue;
        }

        get_light(d, v, other);

        for (k = 0; k < 6; k++)
        {
            unlike += abs(other[k] - light[k]);
        }

        if ((best < 0) || (away < *far) || (unlike < least))
        {
            best = v;
            *far = away;
            least = unlike;
        }
    }

    return best;
}

typedef struct
{
    int at[3], own[6], change[6];
    int twin;                   /* the other room has it too, so `change` is known. In spread_light: it has light */
} Corner;

/* the corners of `d`, and how the light of those that `like` has changes: how many it has */
static long find_twins(Drm *d, Drm *like, const int shift[3], Corner *corner, long count)
{
    long twins = 0, v, other;
    int k, far;

    for (v = 0; (v < count) && !d->bad && !like->bad; v++)
    {
        Corner *c = &corner[v];
        int there[3], light[6];

        for (k = 0; k < 3; k++)
        {
            c->at[k] = g16(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + k * 2);
            there[k] = c->at[k] - shift[k];
        }

        get_light(d, v, c->own);
        far = 0;
        other = twin_of(like, there, c->own, &far);

        if ((other >= 0) && (far <= TWIN_FAR))
        {
            get_light(like, other, light);
            c->twin = 1;
            twins++;

            for (k = 0; k < 6; k++)
            {
                c->change[k] = light[k] - c->own[k];
            }
        }
    }

    return twins;
}

/* the corner itself if it has a twin, or the nearest one that has */
static const Corner *nearest_twin(const Corner *corner, long count, const Corner *c)
{
    const Corner *near = c;
    double least = 0;
    long i;

    for (i = 0; (i < count) && !c->twin; i++)
    {
        double away = distance(corner[i].at, c->at);

        if (corner[i].twin && ((near == c) || (away < least)))
        {
            near = &corner[i];
            least = away;
        }
    }

    return near;
}

int take_light(Drm *d, Drm *like, const int shift[3], int material)
{
    long count = g32(d, T(d) + T_NUMVERTICES), twins, v;
    Corner *corner;
    int k;

    if ((ptr(d, T(d) + T_MORPHCOLOR) == 0) || (ptr(like, T(like) + T_MORPHCOLOR) == 0) || (count <= 0) || (count > 0xFFFF) ||
        ((corner = (Corner *)calloc((size_t)count, sizeof(*corner))) == NULL))
    {
        return 0;
    }

    twins = find_twins(d, like, shift, corner, count);

    for (v = 0; (v < count) && (twins * 2 > count); v++)
    {
        const int *change = nearest_twin(corner, count, &corner[v])->change;
        int light[6];

        for (k = 0; k < 6; k++)
        {
            light[k] = corner[v].own[k] + (((k >= 3) || material) ? change[k] : 0);
        }

        put_light(d, v, light);
    }

    free(corner);

    return (twins * 2 > count) && !d->bad && !like->bad;
}

int join_light(Drm *d, int num, Drm *from, int there, int reach)
{
    long portal = find_portal(d, num), count = g32(d, T(d) + T_NUMVERTICES), v;
    int shift[3], joined = 0, k;

    if ((ptr(d, T(d) + T_MORPHCOLOR) == 0) || (ptr(from, T(from) + T_MORPHCOLOR) == 0) || !room_shift(d, num, from, there, shift))
    {
        return 0;
    }

    for (v = 0; (v < count) && !d->bad && !from->bad; v++)
    {
        int at[3], light[6], near;
        long other;
        double far;

        for (k = 0; k < 3; k++)
        {
            at[k] = g16(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + k * 2);
        }

        near = near_portal(d, portal, at, reach);

        for (k = 0; k < 3; k++)
        {
            at[k] -= shift[k];
        }

        /* the trigger has corners there too, without light */
        other = near ? nearest_corner(from, g32(from, T(from) + T_NUMFACES), at, &far) : -1;

        if ((other >= 0) && (far <= reach))
        {
            get_light(from, other, light);
            put_light(d, v, light);
            joined++;
        }
    }

    return (joined > 0) && !d->bad && !from->bad;
}

/* --- light that a room lacks --- */

#define UNLIT           4       /* of 31, in all three colours: a corner that nobody lit in the spectral realm */

static int is_unlit(const int light[6])
{
    return (light[3] == UNLIT) && (light[4] == UNLIT) && (light[5] == UNLIT);
}

/* 1 for each corner of a drawn face: calloc'd, or NULL */
static unsigned char *drawn_corners(Drm *d)
{
    long count = g32(d, T(d) + T_NUMVERTICES), i;
    unsigned char *drawn = (count > 0) ? (unsigned char *)calloc((size_t)count, 1) : NULL;

    for (i = 0; (drawn != NULL) && (i < g32(d, T(d) + T_NUMFACES) * 3) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + (i / 3) * FACE_SIZE, v = g16(d, face + (i % 3) * 2) & 0xFFFF;

        if (is_drawn(d, face) && (v < count))
        {
            drawn[v] = 1;
        }
    }

    return drawn;
}

/* corner `v` of the list at `corners`: a loop over all of them looks for the list one time */
static void corner_at(Drm *d, long corners, long v, int at[3])
{
    int k;

    for (k = 0; k < 3; k++)
    {
        at[k] = g16(d, corners + v * VERTEX_SIZE + k * 2);
    }
}

/* the light of the corner's twin */
static void lit_there(const Corner *c, int light[6])
{
    int k;

    for (k = 0; k < 6; k++)
    {
        light[k] = c->own[k] + c->change[k];
    }
}

int light_unlit(Drm *d, Drm *like, const int shift[3])
{
    long count = g32(d, T(d) + T_NUMVERTICES), v;
    Corner *corner = (count > 0) ? (Corner *)calloc((size_t)count, sizeof(*corner)) : NULL;
    double ours = 0, theirs = 0;
    int light[6], lit = 0, k;

    if ((corner == NULL) || (ptr(d, T(d) + T_MORPHCOLOR) == 0) || (ptr(like, T(like) + T_MORPHCOLOR) == 0))
    {
        free(corner);
        return 0;
    }

    find_twins(d, like, shift, corner, count);

    for (v = 0; v < count; v++)             /* how much brighter `d` is */
    {
        lit_there(&corner[v], light);

        for (k = 3; (k < 6) && corner[v].twin && !is_unlit(corner[v].own) && !is_unlit(light); k++)
        {
            ours += corner[v].own[k];
            theirs += light[k];
        }
    }

    for (v = 0; (v < count) && (theirs > 0) && !d->bad; v++)
    {
        lit_there(&corner[v], light);

        if (corner[v].twin && is_unlit(corner[v].own) && !is_unlit(light))
        {
            for (k = 0; k < 6; k++)
            {
                light[k] = (k < 3) ? corner[v].own[k] : (int)rint(light[k] * ours / theirs);
            }

            put_light(d, v, light);
            lit++;
        }
    }

    free(corner);

    return (lit > 0) && !d->bad && !like->bad;
}

int spread_light(Drm *d)
{
    unsigned char *drawn = drawn_corners(d);
    long count = g32(d, T(d) + T_NUMVERTICES), corners = ptr(d, T(d) + T_VERTICES), v;
    Corner *corner = (count > 0) ? (Corner *)calloc((size_t)count, sizeof(*corner)) : NULL;
    int light[6], spread = 0;

    for (v = 0; (drawn != NULL) && (corner != NULL) && (ptr(d, T(d) + T_MORPHCOLOR) != 0) && (v < count) && !d->bad; v++)
    {
        corner_at(d, corners, v, corner[v].at);
        get_light(d, v, corner[v].own);
        corner[v].twin = drawn[v] && !is_unlit(corner[v].own);
        spread += drawn[v] && !corner[v].twin;
    }

    for (v = 0; (v < count) && (spread > 0) && !d->bad; v++)
    {
        if (drawn[v] && !corner[v].twin)
        {
            const Corner *near = nearest_twin(corner, count, &corner[v]);

            memcpy(light, corner[v].own, 3 * sizeof(int));
            memcpy(light + 3, near->own + 3, 3 * sizeof(int));
            put_light(d, v, light);
        }
    }

    free(drawn);
    free(corner);

    return (spread > 0) && !d->bad;
}

/* The mean light of the drawn corners up to `reach` from the portal, or of all for a `portal` of 0. 1, or 0 for no light. */
static int mean_light(Drm *d, long portal, int reach, double mean[6])
{
    unsigned char *drawn = drawn_corners(d);
    long corners = ptr(d, T(d) + T_VERTICES), n = 0, v;
    int at[3], light[6], k;

    memset(mean, 0, 6 * sizeof(double));

    for (v = 0; (drawn != NULL) && (ptr(d, T(d) + T_MORPHCOLOR) != 0) && (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        corner_at(d, corners, v, at);

        if (drawn[v] && ((portal == 0) || near_portal(d, portal, at, reach)))
        {
            get_light(d, v, light);
            n++;

            for (k = 0; k < 6; k++)
            {
                mean[k] += light[k];
            }
        }
    }

    for (k = 0; (k < 6) && (n > 0); k++)
    {
        mean[k] /= n;
    }

    free(drawn);

    return (n > 0) && !d->bad;
}

#define DOORWAY_NEAR    700     /* corners up to this far away are at a doorway: for its light, and for the bends that it stops */

int way_end(Drm *d, int num, Drm *beside, int there, WayEnd *end)
{
    long portal = find_portal(d, num), other = find_portal(beside, there);
    int k;

    for (k = 0; k < 3; k++)
    {
        end->at[k] = (g16(d, portal + 0x18 + k * 2) + g16(d, portal + 0x20 + k * 2)) / 2;
    }

    return (portal != 0) && (other != 0) && mean_light(beside, other, DOORWAY_NEAR, end->light);
}

int far_end(Drm *d, const WayEnd *near, Drm *beside, WayEnd *end)
{
    unsigned char *drawn = drawn_corners(d);
    double most = 0;
    long corners = ptr(d, T(d) + T_VERTICES), v;
    int at[3];

    for (v = 0; (drawn != NULL) && (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        corner_at(d, corners, v, at);

        if (drawn[v] && (distance(at, near->at) > most))
        {
            most = distance(at, near->at);
            memcpy(end->at, at, sizeof(at));
        }
    }

    free(drawn);

    return (most > 0) && mean_light(beside, 0, 0, end->light);
}

int light_way(Drm *d, const WayEnd end[2])
{
    double mean[6], room;
    long corners = ptr(d, T(d) + T_VERTICES), v;
    int at[3], light[6], k;

    if (!mean_light(d, 0, 0, mean) || ((room = mean[0] + mean[1] + mean[2]) <= 0))
    {
        return 0;
    }

    for (v = 0; (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        double shade, along;

        corner_at(d, corners, v, at);
        get_light(d, v, light);
        shade = (light[0] + light[1] + light[2]) / room;
        along = distance(at, end[0].at);
        along = (along > 0) ? along / (along + distance(at, end[1].at)) : 0;

        for (k = 0; k < 6; k++)
        {
            light[k] = (int)rint((end[0].light[k] + (end[1].light[k] - end[0].light[k]) * along) * shade);
        }

        put_light(d, v, light);
    }

    return !d->bad;
}

int light_like(Drm *d, Drm *const *lit, int rooms)
{
    double n = 0, x = 0, xx = 0, y[3] = { 0 }, xy[3] = { 0 };
    int light[6], r, k;
    long v;

    for (r = 0; r < rooms; r++)
    {
        unsigned char *drawn = drawn_corners(lit[r]);

        for (v = 0; (drawn != NULL) && (ptr(lit[r], T(lit[r]) + T_MORPHCOLOR) != 0) && (v < g32(lit[r], T(lit[r]) + T_NUMVERTICES)) && !lit[r]->bad; v++)
        {
            if (drawn[v])
            {
                double bright;

                get_light(lit[r], v, light);
                bright = light[0] + light[1] + light[2];
                n++;
                x += bright;
                xx += bright * bright;

                for (k = 0; k < 3; k++)
                {
                    y[k] += light[3 + k];
                    xy[k] += light[3 + k] * bright;
                }
            }
        }

        free(drawn);
    }

    if ((n * xx - x * x <= 0) || (ptr(d, T(d) + T_MORPHCOLOR) == 0))
    {
        return 0;
    }

    for (v = 0; (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        get_light(d, v, light);

        for (k = 0; k < 3; k++)         /* a straight line through the corners of the lit rooms */
        {
            double slope = (n * xy[k] - x * y[k]) / (n * xx - x * x);

            light[3 + k] = (int)rint(y[k] / n + slope * (light[0] + light[1] + light[2] - x / n));
        }

        put_light(d, v, light);
    }

    return !d->bad;
}

/* --- bends --- */

/* 1 for a place that must stay. It is at the edge of a doorway, or the room beside it has it too. */
static int is_held(Drm *d, const int at[3], const Held *held, int doors)
{
    int shift[3], there[3], i, k;
    double far;

    for (i = 0; i < doors; i++)
    {
        const Held *h = &held[i];
        long portal = find_portal(d, h->num);

        if (near_portal(d, portal, at, RIM_SLACK))
        {
            return 1;
        }

        if (near_portal(d, portal, at, DOORWAY_NEAR) && room_shift(d, h->num, h->beside, h->there, shift))
        {
            for (k = 0; k < 3; k++)
            {
                there[k] = at[k] - shift[k];
            }

            if ((nearest_corner(h->beside, g32(h->beside, T(h->beside) + T_NUMFACES), there, &far) >= 0) && (far <= 2 * TWIN_FAR))
            {
                return 1;
            }
        }
    }

    return 0;
}

#define FLOOR_Z         2458    /* the height of a floor's normal is more than this */

enum { FLOOR = 2 };             /* a bit beside that of drawn_corners */

/* `by` gets the move of each corner, from the list of `from`. `corner` tells which can move. How many corners move. */
static int find_bends(Drm *d, Drm *from, const int shift[3], const Held *held, int doors, const unsigned char *corner, int (*by)[3])
{
    static const int none[3] = { 0, 0, 0 };
    long count = g32(d, T(d) + T_NUMVERTICES), corners = ptr(d, T(d) + T_VERTICES), other, v;
    int bends = 0, c, k;

    for (other = ptr(from, T(from) + T_MORPHDIFF); (other != 0) && (g16(from, other + 6) >= 0) && !from->bad && !d->bad; other += MORPH_SIZE)
    {
        int at[3], here[3], move[3], stays = 0;

        for (k = 0; k < 3; k++)
        {
            move[k] = g16(from, other + k * 2);
            at[k] = g16(from, other + 8 + k * 2) + shift[k];
        }

        for (c = 0; (c < 2) && !stays; c++)     /* first: can all corners at that place move? Then they move alike */
        {
            for (v = 0; v < count; v++)
            {
                if (corner[v] == 0)
                {
                    continue;
                }

                corner_at(d, corners, v, here);

                if ((abs(here[0] - at[0]) > TWIN_FAR) || (abs(here[1] - at[1]) > TWIN_FAR) || (abs(here[2] - at[2]) > TWIN_FAR))
                {
                    continue;
                }

                if (c == 0)
                {
                    stays |= (corner[v] & FLOOR) || is_held(d, here, held, doors);
                }
                else if (distance(move, none) > distance(by[v], none))
                {
                    /* where the earlier room has two moves for one place, the longer one is for all */
                    bends += (distance(by[v], none) == 0);
                    memcpy(by[v], move, sizeof(move));
                }
            }
        }
    }

    return bends;
}

/* The room gets its list of the `bends` corners that move and the normals of their faces. The terrain group
 * at `tree` gets wider bounds, or all groups for 0. */
static void write_bends(Drm *d, int (*by)[3], int bends, long tree)
{
    static const int none[3] = { 0, 0, 0 };
    long count = g32(d, T(d) + T_NUMVERTICES), to = append(d, ((bends + 1) * MORPH_SIZE + 3) & ~3L), v, i;
    double most = 0;
    int k, c;

    p32(d, T(d) + T_MORPHDIFF, to);

    for (v = 0; (v < count) && !d->bad; v++)
    {
        double far = distance(by[v], none);
        int at[3];

        if (far > 0)
        {
            corner_at(d, ptr(d, T(d) + T_VERTICES), v, at);
            most = MAX(most, far);
            p16(d, to + 6, (int)v);

            for (k = 0; k < 3; k++)
            {
                p16(d, to + k * 2, by[v][k]);
                p16(d, to + 8 + k * 2, at[k]);
            }

            to += MORPH_SIZE;
        }
    }

    p16(d, to + 6, -1);

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int at[3][3], turned = 0;
        double n[3];

        for (c = 0; c < 3; c++)
        {
            v = g16(d, face + c * 2) & 0xFFFF;
            face_corner(d, face, c, at[c]);

            for (k = 0; (k < 3) && (v < count); k++)
            {
                at[c][k] += by[v][k];
                turned |= by[v][k];
            }
        }

        if (turned)
        {
            corners_normal(at, n);
            k = normal_index(d, n);
            p16(d, ptr(d, T(d) + T_MORPHNORMALS) + i * 2, k);
        }
    }

    loosen(d, tree, (int)ceil(most), 1);
}

/* The move of each corner of the room, as a list for write_bends. `bends`: how many move. NULL for a room without the lists. */
static int (*read_bends(Drm *d, int *bends))[3]
{
    long count = g32(d, T(d) + T_NUMVERTICES), at = ptr(d, T(d) + T_MORPHDIFF), v;
    int (*by)[3] = ((at != 0) && (ptr(d, T(d) + T_MORPHNORMALS) != 0)) ? (int (*)[3])calloc((size_t)MAX(count, 1), sizeof(*by)) : NULL;
    int k;

    for (*bends = 0; (by != NULL) && ((v = g16(d, at + 6)) >= 0) && !d->bad; at += MORPH_SIZE)
    {
        d->bad |= (v >= count);

        for (k = 0; (k < 3) && !d->bad; k++)
        {
            by[v][k] = g16(d, at + k * 2);
        }

        ++*bends;
    }

    return by;
}

int take_bends(Drm *d, Drm *from, const int shift[3], long corners, int floors, const Held *held, int doors)
{
    long count = g32(d, T(d) + T_NUMVERTICES), i;
    unsigned char *corner = drawn_corners(d);
    int old, bends = 0;
    int (*by)[3] = read_bends(d, &old);

    if ((corner != NULL) && (by != NULL))
    {
        for (i = 0; (i < g32(d, T(d) + T_NUMFACES) * 3) && !floors && !d->bad; i++)
        {
            long face = ptr(d, T(d) + T_FACES) + (i / 3) * FACE_SIZE, v = g16(d, face + (i % 3) * 2) & 0xFFFF;

            if (is_drawn(d, face) && (v < count) && (normal_z(d, face) > FLOOR_Z))
            {
                corner[v] |= FLOOR;
            }
        }

        for (i = corners; (corners > 0) && (i < count); i++)
        {
            corner[i] = 0;
        }

        bends = find_bends(d, from, shift, held, doors, corner, by);
        write_bends(d, by, old + bends, 0);
    }

    free(corner);
    free(by);

    return (bends > 0) && !d->bad && !from->bad;
}

int bend_ring(Drm *d, int id, const short centre[2], int reach, int percent)
{
    long tree = find_tree(d, id), count = g32(d, T(d) + T_NUMVERTICES), leaf, i;
    int bends, ring = 0, at[3];
    int (*by)[3] = (tree != 0) ? read_bends(d, &bends) : NULL;

    for (leaf = (by != NULL) ? ptr(d, tree + 4) : 0; (by != NULL) && (leaf < ptr(d, tree + 8)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + 0xC) * 3) && !d->bad; i++)
        {
            long face = ptr(d, leaf + 8) + (i / 3) * FACE_SIZE, v = g16(d, face + (i % 3) * 2) & 0xFFFF;
            int x, y;

            face_corner(d, face, (int)(i % 3), at);
            x = centre[0] - at[0];
            y = centre[1] - at[1];

            if ((v < count) && (hypot(x, y) < reach) && (by[v][0] == 0) && (by[v][1] == 0))
            {
                by[v][0] = x * percent / 100;
                by[v][1] = y * percent / 100;
                ring++;
            }
        }
    }

    if (ring > 0)
    {
        write_bends(d, by, bends + ring, tree);
    }

    free(by);

    return d->bad ? 0 : ring;
}

/* a face of the first terrain group of `d` has the corners of the other room's face, and leaves: 1, or 0 for no such face */
static int drop_twin(Drm *d, Drm *other, long face)
{
    long tree = ptr(d, T(d) + T_TREES), leaf = ptr(d, tree + 4), end = ptr(d, tree + 8);
    int i;

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + 0xC)) && !d->bad; i++)
        {
            if (same_corners(d, ptr(d, leaf + 8) + i * FACE_SIZE, other, face))
            {
                drop_face(d, leaf, i);
                return 1;
            }
        }
    }

    return 0;
}

/* only the upright faces of the first terrain group stay in it */
static void drop_level(Drm *d)
{
    long tree = ptr(d, T(d) + T_TREES), leaf;
    int i;

    for (leaf = ptr(d, tree + 4); (leaf < ptr(d, tree + 8)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + 0xC) - 1; (i >= 0) && !d->bad; i--)
        {
            if (abs(normal_z(d, ptr(d, leaf + 8) + i * FACE_SIZE)) >= UPRIGHT)
            {
                drop_face(d, leaf, i);
            }
        }
    }
}

/* the faces from `first` on get corner `old` in place of `v` */
static void share_corner(Drm *d, long first, long v, long old)
{
    long i;

    for (i = first * 3; (i < g32(d, T(d) + T_NUMFACES) * 3) && !d->bad; i++)
    {
        long at = ptr(d, T(d) + T_FACES) + (i / 3) * FACE_SIZE + (i % 3) * 2;

        if ((g16(d, at) & 0xFFFF) == v)
        {
            p16(d, at, (int)old);
        }
    }
}

/* take_faces, or with `rail` add_rail */
static int take_box(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3], int rail)
{
    static const short all[3] = { 0, 0, 0 };
    long nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES), leaf, i;
    unsigned char *leaves = (unsigned char *)calloc((size_t)nf + 1, 1);     /* 1: this face of `d` goes */
    RoomPart p = { from, ptr(from, T(from) + T_TREES), all, all };
    int light[6], at[3], k, ok;
    double far;

    if ((leaves == NULL) || (ptr(d, T(d) + T_MORPHCOLOR) == 0) || (ptr(from, T(from) + T_MORPHCOLOR) == 0))
    {
        free(leaves);
        return 0;
    }

    /* only what `d` lacks stays in `from`, at its place in `d` */
    for (i = 0; (i < g32(from, T(from) + T_NUMVERTICES) * 3) && !from->bad; i++)
    {
        long to = ptr(from, T(from) + T_VERTICES) + (i / 3) * VERTEX_SIZE + (i % 3) * 2;

        p16(from, to, g16(from, to) + shift[i % 3]);
    }

    drop_side(from, ptr(from, T(from) + T_TREES), low, high, 0, NULL);

    if (rail)
    {
        drop_level(from);
    }

    for (i = 0; (i < nf) && !d->bad && !from->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        leaves[i] = is_drawn(d, face) && face_in_box(d, face, low, high) && !drop_twin(from, d, face) && !rail;
    }

    ok = add_part(d, 0, &p);

    /* The light is that of all old faces, also of those that go. A new corner that is on an
     * old one is exactly there, so no gap shows. One of a railing becomes the old one, so
     * both bend alike. */
    for (i = nv; ok && (i < g32(d, T(d) + T_NUMVERTICES)); i++)
    {
        long to = ptr(d, T(d) + T_VERTICES) + i * VERTEX_SIZE, near;

        for (k = 0; k < 3; k++)
        {
            at[k] = g16(d, to + k * 2);
        }

        near = nearest_corner(d, nf, at, &far);
        ok = (near >= 0) && !d->bad;

        if (ok)
        {
            get_light(d, near, light);
            put_light(d, i, light);
        }

        if (ok && rail && (far <= TWIN_FAR))
        {
            share_corner(d, nf, i, near);
        }
        else if (ok && (far <= TWIN_FAR))
        {
            memcpy(d->body + to, d->body + ptr(d, T(d) + T_VERTICES) + near * VERTEX_SIZE, 6);
        }
    }

    for (leaf = ptr(d, ptr(d, T(d) + T_TREES) + 4); ok && (leaf < ptr(d, ptr(d, T(d) + T_TREES) + 8)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (k = g16(d, leaf + 0xC) - 1; (k >= 0) && !d->bad; k--)
        {
            i = (ptr(d, leaf + 8) - ptr(d, T(d) + T_FACES)) / FACE_SIZE + k;

            if ((i >= 0) && (i < nf) && leaves[i])
            {
                drop_face(d, leaf, k);
            }
        }
    }

    free(leaves);

    return ok && !d->bad;
}

int take_faces(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3])
{
    return take_box(d, from, low, high, shift, 0);
}

int add_rail(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3])
{
    return take_box(d, from, low, high, shift, 1);
}

#define L_COLORS        0x3C    /* Level.backColorR: what is behind the fog, in the two realms */
#define L_SPECTRAL_COLOR 0x40   /* Level.specturalColorR: the second of them */
#define L_FOG           0x44    /* Level.fogFar: far and near of the two realms and of the water */
#define L_HOLD_FOG      0xA4    /* Level.holdFogFar, and near */

void take_sky(Drm *d, Drm *from)
{
    memcpy(d->body + L_SPECTRAL_COLOR, from->body + L_SPECTRAL_COLOR, 4);
}

void take_fog(Drm *d, Drm *from)
{
    take_sky(d, from);
    memcpy(d->body + L_FOG, from->body + L_FOG, 12);
    memcpy(d->body + L_HOLD_FOG, from->body + L_HOLD_FOG, 4);
}

void set_fog(Drm *d, int start, int end)
{
    int i;

    for (i = 0; i < 4; i++)
    {
        long at = (i < 3) ? L_FOG + i * 4 : L_HOLD_FOG;

        p16(d, at, end);
        p16(d, at + 2, start);
    }
}

void take_water(Drm *d, Drm *from)
{
    take_fog(d, from);
    take_daylight(d, from);
    memcpy(d->body + L_COLORS, from->body + L_COLORS, 8);
}

int take_script(Drm *d, Drm *disc, int number)
{
    long from = find_event(disc, number), to = find_event(d, number);
    int n = 0, ok = 0;
    short *w = ((from != 0) && (to != 0)) ? script_words(disc, ptr(disc, ptr(disc, from + E_ACTIONS)), &n) : NULL;

    if ((w != NULL) && objects_fit(w, n, 0))
    {
        set_script(d, to, E_ACTIONS, 0, w, n);
        ok = !d->bad;
    }

    free(w);

    return ok;
}

/* --- a quarter turn, (x, y) -> (-y, x), about the origin --- */

#define SFXMKR_PLACE    0x14    /* _SFXMkr.pos */

static void turn(Drm *d, long off)
{
    int x = g16(d, off), y = g16(d, off + 2);

    p16(d, off, -y);
    p16(d, off + 2, x);
}

static void turn32(Drm *d, long off)
{
    long x = g32(d, off), y = g32(d, off + 4);

    p32(d, off, -y);
    p32(d, off + 4, x);
}

/* a box: min x y z at `lo`, max x y z at `hi` */
static void turn_box(Drm *d, long lo, long hi)
{
    int x0 = g16(d, lo), y0 = g16(d, lo + 2), x1 = g16(d, hi), y1 = g16(d, hi + 2);

    p16(d, lo, -y1);
    p16(d, lo + 2, x0);
    p16(d, hi, -y0);
    p16(d, hi + 2, x1);
}

static void turn_light_list(Drm *d, long list)
{
    long groups, i, r;

    if (list == 0)
    {
        return;
    }

    groups = ptr(d, list + 8);

    for (i = 0; (groups != 0) && (i < g32(d, list + 4)) && !d->bad; i++)
    {
        for (r = 0; r < 3; r++)
        {
            turn(d, groups + i * 0x40 + r * 6);      /* lightMatrix: a light's direction per row */
        }
    }
}

/* The normals have x >= 0 (x & 0x1FFF), and x's top 3 bits have the main axis
 * (0 x, 1 y, 2 z). The other half is reached by a negative index.
 * Turned, x and y swap axes. A normal whose x turns negative is stored the other way
 * round. So the faces that use it take it negated, also in the spectral realm. */
static const char *turn_normals(Drm *d)
{
    long t = T(d), o = ptr(d, t + T_NORMALS), n = g32(d, t + T_NUMNORMALS), i;
    unsigned char *flipped = (unsigned char *)calloc((size_t)(n > 0 ? n : 1), 1);
    long faces = ptr(d, t + T_FACES), morph = ptr(d, t + T_MORPHNORMALS), nf = g32(d, t + T_NUMFACES);

    if ((flipped == NULL) || (o == 0) || (faces == 0))
    {
        free(flipped);
        return "no normals";
    }

    for (i = 1; i < n; i++)
    {
        int sx = g16(d, o + i * 6), x = sx & 0x1FFF, axis = (sx >> 13) & 7;
        int nx = -g16(d, o + i * 6 + 2), ny = x, nz = g16(d, o + i * 6 + 4);

        axis = (axis == 0) ? 1 : ((axis == 1) ? 0 : axis);

        if (nx < 0)
        {
            nx = -nx;
            ny = -ny;
            nz = -nz;
            flipped[i] = 1;
        }

        p16(d, o + i * 6, nx | (axis << 13));
        p16(d, o + i * 6 + 2, ny);
        p16(d, o + i * 6 + 4, nz);
    }

    for (i = 0; i < nf; i++)
    {
        int f = g16(d, faces + i * FACE_SIZE + 8);

        if ((f != 0) && (abs(f) < n) && flipped[abs(f)])
        {
            p16(d, faces + i * FACE_SIZE + 8, -f);
        }

        if (morph != 0)
        {
            f = g16(d, morph + i * 2);

            if ((f != 0) && (abs(f) < n) && flipped[abs(f)])
            {
                p16(d, morph + i * 2, -f);
            }
        }
    }

    free(flipped);

    return NULL;
}

const char *turn_room(Drm *d)
{
    long t = T(d), i, k, o, n;
    const char *odd;

    /* what no room that turns has */
    static const struct { long off; const char *what; } none[] = {
        { 0x10, "spot lights" }, { 0x18, "point lights" }, { 0x20, "spectral spot lights" },
        { 0x28, "spectral point lights" }, { 0x30, "background objects" }, { 0x58, "cameras" },
        { 0x64, "vertex groups" }, { 0x84, "hot spots" }, { L_PLAN_MARKERS, "planning markers" }
    };

    for (i = 0; i < (long)(sizeof(none) / sizeof(none[0])); i++)
    {
        if (g32(d, none[i].off) != 0)
        {
            return none[i].what;
        }
    }

    /* terrain vertices, morph data, normals */
    o = ptr(d, t + T_VERTICES);
    for (i = 0; i < g32(d, t + T_NUMVERTICES); i++)
    {
        turn(d, o + i * VERTEX_SIZE);
    }

    o = ptr(d, t + T_MORPHDIFF);
    while ((o != 0) && (g16(d, o + 6) >= 0) && !d->bad)
    {
        turn(d, o);             /* spectral delta */
        turn(d, o + 8);         /* material position */
        o += MORPH_SIZE;
    }

    if ((odd = turn_normals(d)) != NULL)
    {
        return odd;
    }

    /* intros (position, spectral position, facing) and their paths. A path's turns are in
     * the room's axes, not in the object's (SCRIPT_InstanceSplineSet), so they turn too */
    o = ptr(d, t + 0x0C);
    for (i = 0; i < g32(d, t + 0x08); i++)
    {
        long it = o + i * INTRO_SIZE, ms, rz;

        turn(d, it + 0x20);
        turn(d, it + 0x44);
        rz = (g16(d, it + 0x1C) + 1024) & 4095;
        p16(d, it + 0x1C, (rz >= 2048) ? rz - 4096 : rz);

        if ((ms = ptr(d, it + 0x38)) != 0)
        {
            long spl = ptr(d, ms), keys = (spl != 0) ? ptr(d, spl) : 0;
            long turns = ptr(d, ms + 4), turnKeys = (turns != 0) ? ptr(d, turns) : 0;

            for (k = 0; (keys != 0) && (k < g16(d, spl + 4)); k++)
            {
                turn(d, keys + 0x20 * k + 2);
                turn32(d, keys + 0x20 * k + 8);
                turn32(d, keys + 0x20 * k + 0x14);
            }

            for (k = 0; (turnKeys != 0) && (k < g16(d, turns + 4)) && !d->bad; k++)
            {
                turn(d, turnKeys + ROT_KEY_SIZE * k + 2);
            }
        }
    }

    /* portals: triangles and box */
    o = ptr(d, t + T_PORTALS);
    for (i = 0; (o != 0) && (i < g32(d, o)); i++)
    {
        long p = o + 4 + i * PORTAL_SIZE;

        for (k = 0; k < 3; k++)
        {
            turn(d, p + 0x2C + 8 * k);
            turn(d, p + 0x44 + 8 * k);
        }

        turn_box(d, p + 0x18, p + 0x20);
    }

    /* VM objects (position, and the offsets of moving ones) */
    n = g32(d, 0x08);
    o = ptr(d, 0x0C);
    for (i = 0; (o != 0) && (i < n); i++)
    {
        long vm = o + 0x3C * i, tl;

        turn(d, vm + 0x10);

        if ((g16(d, vm) & 0x8) && ((tl = ptr(d, vm + 0x20)) != 0))
        {
            for (k = 0; (k < g32(d, vm + 0x1C)) && (ptr(d, tl + 4 * k) != 0) && !d->bad; k++)
            {
                long tab = ptr(d, tl + 4 * k), m;

                for (m = 0; (m < g32(d, tab)) && !d->bad; m++)
                {
                    turn(d, tab + 4 + 6 * m);
                }
            }
        }
    }

    /* BSP trees: the offsets, the nodes (spheres and planes) and the leaves (spheres and
     * boxes). A plane (a, b, c) . p = d turns with its normal, and d stays. */
    o = ptr(d, t + T_TREES);
    for (i = 0; i < g32(d, t + T_NUMTREES); i++)
    {
        long tree = o + i * TREE_SIZE;
        long root = ptr(d, tree), leaves = ptr(d, tree + 4), end = ptr(d, tree + 8);

        turn(d, tree + 0x0C);
        turn(d, tree + 0x14);

        for (k = root; (k != 0) && (k < leaves) && !d->bad; k += NODE_SIZE)
        {
            turn(d, k);
            turn(d, k + 8);
            turn(d, k + 0x1C);
        }

        for (k = leaves; (k != 0) && (k < end) && !d->bad; k += LEAF_SIZE)
        {
            turn(d, k);
            turn_box(d, k + 0x10, k + 0x16);
            turn_box(d, k + 0x1C, k + 0x22);
            turn(d, k + 0x28);
        }
    }

    turn_light_list(d, ptr(d, 0x04));
    turn_light_list(d, ptr(d, 0x54));

    for (i = 0; (i < g32(d, L_SOUNDS)) && !d->bad; i++)
    {
        turn(d, ptr(d, L_SOUNDS + 4) + i * SFXMKR_SIZE + SFXMKR_PLACE);
    }

    return NULL;
}

/* --- textures --- */

static unsigned short *block_of(unsigned char *image)
{
    return (unsigned short *)(image + CRM_HEADER);
}

static int page_of(const unsigned char *entry)
{
    return entry[6] | (entry[7] << 8);
}

/* the move that has the image of a texture entry of room `r`, or NULL */
static const ImageMove *find_move(const unsigned char *entry, int r, const ImageMove *move, int moves)
{
    int mode = (page_of(entry) >> 7) & 3, i;
    Tex x;

    read_tex(entry, &x);

    for (i = 0; i < moves; i++, move++)
    {
        if ((mode == move->mode) && ((move->of == 0) || (move->of & (1 << r))) && (x.x0 >= move->x) && (x.x1 <= move->x + (move->w - 1) / (4 >> mode)) &&
            (x.y0 >= move->y) && (x.y1 < move->y + move->h) &&
            ((mode == 2) || ((x.clutX == move->clutX) && (x.clutY == move->clutY))))
        {
            return move;
        }
    }

    return NULL;
}

/* the image's colours: malloc'd, or NULL */
static unsigned short *read_image(const unsigned short *block, const ImageMove *m)
{
    int per = 4 >> m->mode, bits = 4 << m->mode, i;
    const unsigned short *clut = block + m->clutY * BLOCK_W + m->clutX;
    unsigned short *texel = (unsigned short *)malloc((size_t)(m->w * m->h) * sizeof(*texel));

    for (i = 0; (texel != NULL) && (i < m->w * m->h); i++)
    {
        int x = i % m->w, word = block[(m->y + i / m->w) * BLOCK_W + m->x + x / per];

        texel[i] = (unsigned short)((m->mode == 2) ? word : clut[(word >> ((x % per) * bits)) & ((1 << bits) - 1)]);
    }

    return texel;
}

static int new_lines(const ImageMove *m)
{
    return (m->lines != 0) ? m->lines : m->h;
}

/* the entry reads the image at its new place */
static void move_entry(unsigned char *entry, const ImageMove *m)
{
    int page = page_of(entry), clut = ((m->toClutX + BLOCK_W) >> 4) | (m->toClutY << 6), k;
    int u = ((page & 15) * 64 - BLOCK_W - m->x) * (4 >> m->mode) + (m->toX & 63) * 4;

    for (k = 0; k < 3; k++)
    {
        entry[k * 4] = (unsigned char)(entry[k * 4] + u);
        entry[k * 4 + 1] = (unsigned char)(entry[k * 4 + 1] - m->y + m->toY -
            ((entry[k * 4 + 1] - m->y > m->h / 2) ? m->h - new_lines(m) : 0));
    }

    page = (page & 0x60) | ((m->toX + BLOCK_W) >> 6);
    entry[2] = (unsigned char)clut;
    entry[3] = (unsigned char)(clut >> 8);
    entry[6] = (unsigned char)page;
    entry[7] = (unsigned char)(page >> 8);
}

/* the image and its 16 colours, into the block of each room that shows it */
static void write_image(const LinkRoom *room, int rooms, const ImageMove *m, unsigned short *texel)
{
    unsigned short colours[16] = { 0 };
    int gone = m->h - new_lines(m), r, i, k;

    if (gone > 0)
    {
        memmove(texel + (m->h / 2) * m->w, texel + (m->h / 2 + gone) * m->w, (size_t)((m->h - m->h / 2 - gone) * m->w) * sizeof(*texel));
    }

    lost_levels_sixteen_colours(texel, m->w, new_lines(m), colours);

    for (r = 0; r < rooms; r++)
    {
        unsigned short *block = block_of(room[r].image);

        if (!(m->rooms & (1 << r)))
        {
            continue;
        }

        for (i = 0; i < m->w * new_lines(m); i++)
        {
            unsigned short *word = &block[(m->toY + i / m->w) * BLOCK_W + m->toX + (i % m->w) / 4];
            int shift = (i % m->w % 4) * 4;

            for (k = 0; colours[k] != texel[i]; k++)
            {
            }

            *word = (unsigned short)((*word & ~(15 << shift)) | (k << shift));
        }

        memcpy(block + m->toClutY * BLOCK_W + m->toClutX, colours, sizeof(colours));
    }
}

/* the room's texture entries, or those of an object's first model: the first,
 * and the size of one */
static long first_entry(const LinkRoom *room, long *end, int *size)
{
    Drm *d = room->level;
    long list = room->object ? ptr(d, ptr(d, 0x0C)) + 0x30 : T(d) + T_TEXSTART;

    *end = ptr(d, list + 4);
    *size = room->object ? 16 : ENTRY_SIZE;

    return (*end <= d->size) ? ptr(d, list) : 0;
}

int move_images(const LinkRoom *room, int rooms, const ImageMove *move, int moves)
{
    unsigned short **texel = (unsigned short **)calloc((size_t)moves, sizeof(*texel));
    int ok = (texel != NULL), all = 0, r, i, size;

    /* all images first: a new place can be another image's old one */
    for (r = 0; r < rooms; r++)
    {
        long end = 0, o = (room[r].level != NULL) ? first_entry(&room[r], &end, &size) : 0;

        all |= room[r].some;

        for (; ok && (o != 0) && (o + ENTRY_SIZE <= end); o += size)
        {
            unsigned char *entry = room[r].level->body + o;
            const ImageMove *m = find_move(entry, r, move, moves);

            if (m == NULL)
            {
                ok = room[r].some && (room[r].base == NULL);
                continue;
            }

            if (texel[m - move] == NULL)
            {
                texel[m - move] = read_image(block_of(room[r].image), m);
                ok = (texel[m - move] != NULL);
            }

            move_entry(entry, m);
        }
    }

    for (i = 0; ok && all && (i < moves); i++)
    {
        ok = (texel[i] != NULL);
    }

    for (r = 0; ok && (r < rooms); r++)
    {
        if (room[r].base != NULL)
        {
            memcpy(room[r].image + CRM_HEADER, room[r].base + CRM_HEADER, CRM_SIZE - CRM_HEADER);
        }
    }

    for (i = 0; (texel != NULL) && (i < moves); i++)
    {
        if (ok && (texel[i] != NULL))
        {
            write_image(room, rooms, &move[i], texel[i]);
        }

        free(texel[i]);
    }

    free(texel);

    return ok;
}

/* --- moving pictures --- */

/* DrMoveAniTexDestInfo */
#define ANI_TIME        0x1C
#define PICTURE_W       16

/* The lines of a copy. A part that starts inside the picture can end after its
 * last line, unless each place is a multiple of the part's height. */
static int copy_lines(const MovingPicture *p)
{
    return (p->step % p->part == 0) ? PICTURE_LINES : PICTURE_LINES + p->part - 1;
}

static int copy_picture(unsigned char *image, const MovingPicture *p)
{
    unsigned short *block = block_of(image);
    int y, x;

    for (y = 0; y < copy_lines(p); y++)
    {
        for (x = 0; x < PICTURE_W; x++)
        {
            unsigned short *to = &block[(p->toY + y) * BLOCK_W + p->toX + x];

            if (*to != 0)
            {
                return 0;
            }

            *to = block[(p->y + y % PICTURE_LINES) * BLOCK_W + p->x + x];
        }
    }

    return 1;
}

int move_pictures(Drm *d, unsigned char *const *image, int images, const MovingPicture *picture, int pictures)
{
    int parts = 0, n = 0, i, k, f;
    long list;

    for (i = 0; i < pictures; i++)
    {
        parts += PICTURE_LINES / picture[i].part;

        for (k = 0; k < images; k++)
        {
            if (!copy_picture(image[k], &picture[i]))
            {
                return 0;
            }
        }
    }

    if (((list = ptr(d, T(d) + T_ANIMATED)) != 0) && (g32(d, list) != 0))
    {
        return 0;       /* it has moving pictures */
    }

    list = append(d, 4 + parts * 4);
    p32(d, list, parts);
    p32(d, T(d) + T_ANIMATED, list);
    add_reloc(d, T(d) + T_ANIMATED);

    for (i = 0; i < pictures; i++)
    {
        const MovingPicture *p = &picture[i];
        int line, frames = PICTURE_LINES / ((PICTURE_LINES % p->step == 0) ? p->step : 1);

        for (line = 0; line < PICTURE_LINES; line += p->part)
        {
            long to = append(d, ANI_SIZE + frames * FRAME_SIZE);
            const short place[8] = { p->x + BLOCK_W, p->y + line, PICTURE_W, p->part, p->clutX + BLOCK_W, p->clutY, PICTURE_W, 1 };

            for (k = 0; k < 8; k++)
            {
                p16(d, to + k * 2, place[k]);
            }

            p32(d, to + ANI_FRAMES, frames);
            p32(d, to + ANI_TIME, p->time);

            for (f = 0; f < frames; f++)
            {
                p16(d, to + ANI_SIZE + f * FRAME_SIZE, p->toX + BLOCK_W);
                p16(d, to + ANI_SIZE + f * FRAME_SIZE + 2, p->toY + (line + f * p->step) % PICTURE_LINES);
                p16(d, to + ANI_SIZE + f * FRAME_SIZE + 4, place[4]);
                p16(d, to + ANI_SIZE + f * FRAME_SIZE + 6, place[5]);
            }

            n++;
            p32(d, list + n * 4, to);
            add_reloc(d, list + n * 4);
        }
    }

    return !d->bad;
}

void share_images(const LinkRoom *room, const SharedImage *image, int images)
{
    int i, r;

    for (i = 0; i < images; i++, image++)
    {
        const unsigned short *from = block_of(room[image->from].image);

        for (r = 0; (image->rooms >> r) != 0; r++)
        {
            if (image->rooms & (1 << r))
            {
                copy_rect(block_of(room[r].image), image->x, image->y, from, image->x, image->y, image->w, image->h);
                copy_rect(block_of(room[r].image), image->clutX, image->clutY, from, image->clutX, image->clutY, image->colours, 1);
            }
        }
    }
}

int copy_images(Drm *d, const unsigned char *from, unsigned char *to)
{
    const unsigned short *old = (const unsigned short *)(from + CRM_HEADER);
    long o = ptr(d, T(d) + T_TEXSTART), end = ptr(d, T(d) + T_TEXEND);

    for (; o + ENTRY_SIZE <= end; o += ENTRY_SIZE)
    {
        Tex x;

        if (end > d->size)
        {
            return 0;
        }

        read_tex(d->body + o, &x);

        if ((x.x0 < 0) || (x.x1 >= BLOCK_W) || (x.y1 >= BLOCK_H) || (x.clutX < 0) || (x.clutX + x.clutW > BLOCK_W) ||
            (x.clutY >= BLOCK_H))
        {
            return 0;
        }

        copy_rect(block_of(to), x.x0, x.y0, old, x.x0, x.y0, x.x1 - x.x0 + 1, x.y1 - x.y0 + 1);
        copy_rect(block_of(to), x.clutX, x.clutY, old, x.clutX, x.clutY, x.clutW, 1);
    }

    return 1;
}
