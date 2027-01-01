/*
 * -uncut: a way between two rooms that their data no longer has. The doorways
 * get their stream portals and signals (uncut_textures.c has the pictures).
 *
 * The game draws a room only inside its doorway, and only beside the room that
 * Raziel is in. A part that is seen from elsewhere also goes into the other room.
 *
 * Called from the level builders (uncut_*.c), which change copies of the rooms at
 * start-up.
 */
#define _USE_MATH_DEFINES       /* M_PI, with Visual Studio */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_link.h"

static int normal_index(Drm *d, const double n[3]);
static void fit_bounds(Drm *d, long leaf);
static void put_leaf(Drm *d, long leaf, long face, long faces, const int box[6]);

/* --- doorways --- */

long signal_face(Drm *d, int num)
{
    long faces = ptr(d, T(d) + T_FACES), signals = ptr(d, T(d) + T_SIGNALS), i;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES) - 1) && !d->bad; i++)
    {
        long f = faces + i * FACE_SIZE;
        long off = g16(d, f + F_ENTRY) & 0xFFFF;

        if ((g16(d, f + F_FLAGS) & 0xC0) && (off != 0xFFFF) && (g16(d, signals + off + SIGNAL_NUMBER) == num))
        {
            return f;
        }
    }

    return 0;
}

int add_signal(Drm *d, int num, int stream)
{
    long end = ptr(d, L_SIGNALS_END);

    if (end == 0)
    {
        d->bad = 1;         /* a room with no signal list */
        return 0;
    }

    insert(d, end, stream ? 40 : 12);
    p16(d, end + SIGNAL_NUMBER, num);

    if (stream)
    {
        p32(d, end, 1);
        p32(d, end + SIGNAL_LIST, SIGNAL_STREAM);
        p32(d, end + SIGNAL_LIST + 4, num);
    }

    p32(d, end + (stream ? 36 : SIGNAL_LIST), SIGNAL_END);

    return (int)(end - ptr(d, T(d) + T_SIGNALS));
}

/* the portal after `portal` in the room's list, or the first one for 0. 0 at the end */
static long next_portal(Drm *d, long portal)
{
    long units = ptr(d, T(d) + T_PORTALS);

    portal = (portal != 0) ? portal + PORTAL_SIZE : units + 4;

    return ((units != 0) && !d->bad && (portal < units + 4 + g32(d, units) * PORTAL_SIZE)) ? portal : 0;
}

/* the portal of doorway `num`, or 0 */
static long find_portal(Drm *d, int num)
{
    long portal = next_portal(d, 0);

    while ((portal != 0) && (g32(d, portal + P_NUMBER) != num))
    {
        portal = next_portal(d, portal);
    }

    return portal;
}

long portal_to(Drm *d, const char *unit)
{
    long portal = next_portal(d, 0);
    size_t length = strlen(unit);

    while ((portal != 0) && ((_strnicmp((const char *)d->body + portal, unit, length) != 0) || (d->body[portal + length] != ',')))
    {
        portal = next_portal(d, portal);
    }

    return portal;
}

/* the portal gets the number and the shape of the trigger `num` */
static void shape_portal(Drm *d, long portal, int num)
{
    long face = signal_face(d, num), vertices = ptr(d, T(d) + T_VERTICES);
    int low[3] = { 0x7FFF, 0x7FFF, 0x7FFF }, high[3] = { -0x8000, -0x8000, -0x8000 }, i, k;

    p32(d, portal + P_NUMBER, num);

    /* the two triangles at 0x2C and 0x44, three corners of 8 bytes each */
    for (i = 0; i < 6; i++)
    {
        long v = vertices + (g16(d, face + (i / 3) * FACE_SIZE + (i % 3) * 2) & 0xFFFF) * VERTEX_SIZE;

        for (k = 0; k < 3; k++)
        {
            int c = g16(d, v + k * 2);

            p16(d, portal + P_FACES + i * 8 + k * 2, c);
            low[k] = (c < low[k]) ? c : low[k];
            high[k] = (c > high[k]) ? c : high[k];
        }
    }

    for (k = 0; k < 3; k++)
    {
        p16(d, portal + P_LOW + k * 2, low[k]);
        p16(d, portal + P_HIGH + k * 2, high[k]);
    }
}

/* a new portal without a shape */
static long add_portal(Drm *d)
{
    long units = ptr(d, T(d) + T_PORTALS), count = g32(d, units), portal = units + 4 + count * PORTAL_SIZE;

    insert(d, portal, PORTAL_SIZE);
    p32(d, units, count + 1);

    return portal;
}

/* a portal and a trigger have the unit that they lead to, and a text with it and the doorway there */
static void set_target(Drm *d, long text, long unit, const char *target, int there)
{
    char name[16];

    snprintf(name, sizeof(name), "%s,%d", target, there);
    set_name16(d, text, name);
    p32(d, unit, hash_unit(target));
}

void hide_doorway(Drm *d, int num, const char *target, int there)
{
    const long portal = add_portal(d);

    p32(d, portal + P_NUMBER, num);
    set_target(d, portal, portal + P_UNIT, target, there);
}

int link_doorway(Drm *d, int num, const char *target, int there)
{
    long face = signal_face(d, num), portal, signal;
    int off;

    if ((ptr(d, T(d) + T_PORTALS) == 0) || (face == 0) || (g16(d, face + F_ENTRY) != g16(d, face + FACE_SIZE + F_ENTRY)))
    {
        return 0;
    }

    if ((portal = find_portal(d, num)) == 0)
    {
        portal = add_portal(d);
        shape_portal(d, portal, num);
    }

    set_target(d, portal, portal + P_UNIT, target, there);
    face = signal_face(d, num);
    signal = ptr(d, T(d) + T_SIGNALS) + (g16(d, face + F_ENTRY) & 0xFFFF);

    if (g32(d, signal + SIGNAL_LIST) != SIGNAL_STREAM)
    {
        off = add_signal(d, num, 1);
        face = signal_face(d, num);
        p16(d, face + F_ENTRY, off);
        p16(d, face + FACE_SIZE + F_ENTRY, off);
        signal = ptr(d, T(d) + T_SIGNALS) + off;
    }

    set_target(d, signal + SIGNAL_LIST + 12, signal + SIGNAL_LIST + 8, target, there);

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
        p16(d, face + F_ENTRY, -1);
        p16(d, face + FACE_SIZE + F_ENTRY, -1);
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

        for (k = 0; (k < 3) && (g16(d, f + F_FLAGS) & 0xC0) && (g16(d, f + F_ENTRY) == -1) && (g16(d, f + FACE_SIZE + F_ENTRY) == -1); k++)
        {
            long v = ptr(d, T(d) + T_VERTICES) + (g16(d, f + k * 2) & 0xFFFF) * VERTEX_SIZE;

            if ((g16(d, v) == corner[0]) && (g16(d, v + 2) == corner[1]) && (g16(d, v + 4) == corner[2]))
            {
                off = add_signal(d, num, 1);
                f = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
                p16(d, f + F_ENTRY, off);
                p16(d, f + FACE_SIZE + F_ENTRY, off);

                return !d->bad;
            }
        }
    }

    return 0;
}

void end_signals(Drm *d)
{
    long leaf = signal_leaf(d), nf = g32(d, T(d) + T_NUMFACES), old, i;
    const int count = (leaf != 0) ? g16(d, leaf + LEAF_COUNT) : 0;

    if (count <= 0)
    {
        return;
    }

    grow_terrain(d, 0, count, 0);
    leaf = signal_leaf(d);
    old = ptr(d, leaf + LEAF_FACES);

    for (i = 0; (i < count) && !d->bad; i++)
    {
        const long from = old + i * FACE_SIZE;

        memcpy(d->body + ptr(d, T(d) + T_FACES) + (nf + i) * FACE_SIZE, d->body + from, FACE_SIZE);
        p16(d, from + F_ENTRY, 0xFFFF);        /* signal_face finds the new one */
        set_normal(d, nf + i);
    }

    p32(d, leaf + LEAF_FACES, ptr(d, T(d) + T_FACES) + nf * FACE_SIZE);
}

/* add_trigger. Without `stream` its signal is for scripts alone. */
static int put_trigger(Drm *d, const short corner[4][3], int num, int stream)
{
    long leaf = signal_leaf(d), nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES);
    int off, i, k;

    if ((leaf == 0) || ((g16(d, leaf + LEAF_COUNT) != 0) && (ptr(d, leaf + LEAF_FACES) + g16(d, leaf + LEAF_COUNT) * FACE_SIZE != ptr(d, T(d) + T_FACES) + nf * FACE_SIZE)))
    {
        return 0;
    }

    off = add_signal(d, num, stream);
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

        p16(d, face + F_FLAGS, 0x44);
        p16(d, face + F_ENTRY, off);
        set_normal(d, nf + i);
    }

    leaf = signal_leaf(d);

    if (g16(d, leaf + LEAF_COUNT) == 0)     /* its box was of no use, and its pointer went past the new faces */
    {
        static const int box[6] = { 0x7FFF, 0x7FFF, 0x7FFF, -0x8000, -0x8000, -0x8000 };

        put_leaf(d, leaf, nf, 0, box);
    }

    p16(d, leaf + LEAF_COUNT, g16(d, leaf + LEAF_COUNT) + 2);
    fit_bounds(d, leaf);

    return !d->bad;
}

int add_trigger(Drm *d, const short corner[4][3], int num)
{
    return put_trigger(d, corner, num, 1);
}

/* 1 if the face has the vertex `v` */
static int has_corner(Drm *d, long face, int v)
{
    return (g16(d, face) == v) || (g16(d, face + 2) == v) || (g16(d, face + 4) == v);
}

int copy_trigger(Drm *d, Drm *from, int num, const int shift[3])
{
    const long face = signal_face(from, num);
    short corner[4][3];
    int alone, other, i, k, at[3];

    /* the corner that only the first face has, and the one that only the second has */
    for (alone = 0; (alone < 2) && has_corner(from, face + FACE_SIZE, g16(from, face + alone * 2)); alone++)
    {
    }

    for (other = 0; (other < 2) && has_corner(from, face, g16(from, face + FACE_SIZE + other * 2)); other++)
    {
    }

    for (i = 0; i < 4; i++)
    {
        face_corner(from, face + ((i == 2) ? FACE_SIZE : 0), (i == 2) ? other : (alone + ((i == 3) ? 2 : i)) % 3, at);

        for (k = 0; k < 3; k++)
        {
            corner[i][k] = (short)(at[k] + shift[k]);
        }
    }

    return (face != 0) && !from->bad && put_trigger(d, corner, num, 0);
}

int turn_portal(Drm *d, int num)
{
    long portal = find_portal(d, num);
    unsigned char corner[8];
    int i;

    /* the first and the last corner of each triangle change places */
    for (i = 0; (i < 2) && (portal != 0); i++)
    {
        unsigned char *first = d->body + portal + P_FACES + i * 0x18;

        memcpy(corner, first, sizeof(corner));
        memcpy(first, first + 0x10, sizeof(corner));
        memcpy(first + 0x10, corner, sizeof(corner));
    }

    return portal != 0;
}

void face_corner(Drm *d, long face, int k, int at[3])
{
    read_place(d, ptr(d, T(d) + T_VERTICES) + (g16(d, face + k * 2) & 0xFFFF) * VERTEX_SIZE, at);
}

void turn_face(Drm *d, long face)
{
    long morph = ptr(d, T(d) + T_MORPHNORMALS);
    int corner = g16(d, face + 2);

    p16(d, face + 2, g16(d, face + 4));
    p16(d, face + 4, corner);
    p16(d, face + F_NORMAL, -g16(d, face + F_NORMAL));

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

void set_normal(Drm *d, long index)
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
    p16(d, ptr(d, T(d) + T_FACES) + index * FACE_SIZE + F_NORMAL, normal);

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
    signal = ptr(d, T(d) + T_SIGNALS) + (g16(d, face + F_ENTRY) & 0xFFFF);
    p16(d, signal + SIGNAL_NUMBER, to);

    if (g32(d, signal + SIGNAL_LIST) == SIGNAL_STREAM)
    {
        p32(d, signal + SIGNAL_LIST + 4, to);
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
    return !(g16(d, face + F_FLAGS) & 0xC0) && (g16(d, face + F_ENTRY) != -1);
}

/* 1 for a drawn face in the box that `goes` chooses (NULL: all) */
static int is_chosen(Drm *d, long face, const short low[3], const short high[3], int (*goes)(Drm *d, long face))
{
    return is_drawn(d, face) && face_in_box(d, face, low, high) && ((goes == NULL) || goes(d, face));
}

int faces_to_group(Drm *d, int index, const short low[3], const short high[3], int (*goes)(Drm *d, long face), int backs)
{
    const int box[6] = { low[0], low[1], low[2], high[0], high[1], high[2] };
    long first = g32(d, T(d) + T_NUMFACES), entry = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART), faces, morph, pictures, i;
    int count = 0, found = 0, k;

    for (i = 0; (i < first) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        count += is_chosen(d, face, low, high, goes);
    }

    grow_terrain(d, 0, count * (1 + backs), index == g32(d, T(d) + T_NUMTREES));
    insert(d, ptr(d, T(d) + T_TEXEND), count * backs * ENTRY_SIZE);
    faces = ptr(d, T(d) + T_FACES);
    morph = ptr(d, T(d) + T_MORPHNORMALS);
    pictures = ptr(d, T(d) + T_TEXSTART);

    for (i = 0; (i < first) && (found < count) && !d->bad; i++)
    {
        long face = faces + i * FACE_SIZE, back = faces + (first + count + found) * FACE_SIZE;
        long picture = pictures + (g16(d, face + F_ENTRY) & 0xFFFF);

        if (!is_chosen(d, face, low, high, goes))
        {
            continue;
        }

        for (k = 0; k <= backs; k++)
        {
            long number = first + k * count + found;

            memcpy(d->body + faces + number * FACE_SIZE, d->body + face, FACE_SIZE);

            if (morph != 0)
            {
                p16(d, morph + number * 2, g16(d, morph + i * 2));
            }
        }

        if (backs)
        {
            turn_face(d, back);

            for (k = 0; k < ENTRY_SIZE; k += 2)     /* the picture turns too: its second and third corner */
            {
                p16(d, pictures + entry + k, g16(d, picture + ((k == 4) ? 8 : (k == 8) ? 4 : k)));
            }

            p16(d, back + F_ENTRY, (int)entry);
            entry += ENTRY_SIZE;
        }

        found++;
    }

    put_tree(d, index, first, count * (1 + backs), box, 0, index);

    /* another number: a face of another group stays there too, or one that is not drawn is lost */
    return (drop_some(d, low, high, goes) == count) ? count : 0;
}

int normal_z(Drm *d, long face)
{
    int index = g16(d, face + F_NORMAL), z = g16(d, ptr(d, T(d) + T_NORMALS) + abs(index) * 6 + 4);

    return (index < 0) ? -z : z;
}

#define UPRIGHT         1024    /* the height of a wall's normal is less than this */

static double distance(const int a[3], const int b[3])
{
    double x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];

    return sqrt(x * x + y * y + z * z);
}

long nearest_corner(Drm *d, long faces, const int at[3], double *far)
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

void light_new(Drm *d, long first, long faces)
{
    long v;
    int at[3], light[6];

    for (v = first; (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        double far;
        long from;

        read_place(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE, at);

        if ((from = nearest_corner(d, faces, at, &far)) >= 0)
        {
            get_light(d, from, light);
            put_light(d, v, light);
        }
    }
}

/* 1 for a place in the portal's box, or up to `reach` outside it */
static int near_portal(Drm *d, long portal, const int at[3], int reach)
{
    int k, near = (portal != 0);

    for (k = 0; k < 3; k++)
    {
        near = near && (at[k] >= g16(d, portal + P_LOW + k * 2) - reach) && (at[k] <= g16(d, portal + P_HIGH + k * 2) + reach);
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
        long tree = ptr(d, T(d) + T_TREES) + t * TREE_SIZE, leaves = ptr(d, tree + TREE_LEAVES), end = ptr(d, tree + TREE_LEAVES_END);

        if ((only != 0) && (tree != only))
        {
            continue;
        }

        for (off = ptr(d, tree); (off < leaves) && !d->bad; off += NODE_SIZE)
        {
            p16(d, off + SPHERE_RADIUS, g16(d, off + SPHERE_RADIUS) + (spectral ? 0 : by));
            p16(d, off + NODE_SPECTRAL + SPHERE_RADIUS, g16(d, off + NODE_SPECTRAL + SPHERE_RADIUS) + by);

            for (k = 0; k < (spectral ? 2 : 4); k++)       /* the spectral realm's two come first */
            {
                p16(d, off + NODE_ERRORS + k * 2, g16(d, off + NODE_ERRORS + k * 2) + ((k & 1) ? -by : by));
            }
        }

        for (off = leaves; (off < end) && !d->bad; off += LEAF_SIZE)
        {
            p16(d, off + SPHERE_RADIUS, g16(d, off + SPHERE_RADIUS) + (spectral ? 0 : by));
            p16(d, off + LEAF_SPECTRAL + SPHERE_RADIUS, g16(d, off + LEAF_SPECTRAL + SPHERE_RADIUS) + by);

            for (k = spectral ? 6 : 0; k < 12; k++)
            {
                p16(d, off + LEAF_BOX + k * 2, g16(d, off + LEAF_BOX + k * 2) + ((k % 6 < 3) ? -by : by));
            }
        }
    }
}

/* The corners that `moved` marks have new places, at most `by` from the old ones. The
 * normals, the list of the corners that move in the spectral realm and the bounds follow. The bounds are
 * those of the terrain group at `tree`, or of all groups for 0. */
static void settle(Drm *d, const unsigned char *moved, double by, long tree)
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

    for (i = ptr(d, T(d) + T_MORPHDIFF); (i != 0) && (g16(d, i + MORPH_CORNER) >= 0) && !d->bad; i += MORPH_SIZE)
    {
        long v = g16(d, i + MORPH_CORNER);

        for (k = 0; (k < 3) && (v < nv) && moved[v]; k++)
        {
            p16(d, i + 8 + k * 2, g16(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + k * 2));
        }
    }

    loosen(d, tree, (int)ceil(by), 0);
}

int pull_ring(Drm *d, const short axis[2], const short near[2], const short far[2], int percent)
{
    long nv = g32(d, T(d) + T_NUMVERTICES), v;
    unsigned char *moved = (unsigned char *)calloc((size_t)nv + 1, 1);
    double by = 0;
    int moves = 0;

    for (v = 0; (v < nv) && (moved != NULL) && !d->bad; v++)
    {
        long corner = ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE;
        int at[3], x, y;
        double r;

        read_place(d, corner, at);
        x = at[0] - axis[0];
        y = at[1] - axis[1];
        r = hypot(x, y);

        if ((r >= near[0]) && (r <= far[0]) && (at[2] >= near[1]) && (at[2] <= far[1]))
        {
            p16(d, corner, axis[0] + (int)rint(x * percent / 100.0));
            p16(d, corner + 2, axis[1] + (int)rint(y * percent / 100.0));
            by = fmax(by, fabs(r - r * percent / 100));
            moved[v] = 1;
            moves++;
        }
    }

    if (moves > 0)
    {
        settle(d, moved, by, 0);
    }

    free(moved);

    return d->bad ? 0 : moves;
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
        settle(d, moved, by, 0);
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
        low[k] = (short)(g16(d, portal + P_LOW + k * 2) - RIM_SLACK);
        high[k] = (short)(g16(d, portal + P_HIGH + k * 2) + RIM_SLACK);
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
        settle(d, moved, reach, 0);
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

    for (at = ptr(d, T(d) + T_MORPHDIFF); (at != 0) && !d->bad && (g16(d, at + MORPH_CORNER) >= 0); at += MORPH_SIZE)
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

        if (g16(d, at + MORPH_CORNER) < nv)
        {
            corner[g16(d, at + MORPH_CORNER)] = (unsigned char)((moves != 0) ? MOVES : HELD);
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
            p16(d, normals + i * 2, g16(d, face + F_NORMAL));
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
        low[k] = g16(d, portal + P_LOW + k * 2) - reach;
        high[k] = g16(d, portal + P_HIGH + k * 2) + reach;
    }

    if (portal != 0)
    {
        hold_corners(d, low, high);
    }
}

/* --- terrain --- */

/* A list of shorts gets `more` at its end, all 0. It can end between two multiples of 4. Its last short
 * moves with what is behind it then, and is put back. */
static void grow_shorts(Drm *d, long field, long count, int more)
{
    long end = ptr(d, field) + count * 2, at = end & ~3L, n = (more * 2L + 3) & ~3L;

    if ((ptr(d, field) == 0) || (more == 0))
    {
        return;
    }

    insert(d, at, n);

    if (!d->bad)
    {
        memcpy(d->body + at, d->body + at + n, (size_t)(end - at));
        memset(d->body + at + n, 0, (size_t)(end - at));
    }
}

void grow_terrain(Drm *d, int vertices, int faces, int trees)
{
    long nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES), nt = g32(d, T(d) + T_NUMTREES);

    insert(d, ptr(d, T(d) + T_VERTICES) + nv * VERTEX_SIZE, vertices * VERTEX_SIZE);
    insert(d, ptr(d, T(d) + T_FACES) + nf * FACE_SIZE, faces * FACE_SIZE);
    insert(d, ptr(d, T(d) + T_TREES) + nt * TREE_SIZE, trees * TREE_SIZE);
    grow_shorts(d, T(d) + T_MORPHCOLOR, nv, vertices);
    grow_shorts(d, T(d) + T_MORPHNORMALS, nf, faces);

    p32(d, T(d) + T_NUMVERTICES, nv + vertices);
    p32(d, T(d) + T_NUMFACES, nf + faces);
    p32(d, T(d) + T_NUMTREES, nt + trees);
}

long find_tree(Drm *d, int id)
{
    long tree = ptr(d, T(d) + T_TREES), i;

    for (i = 0; (i < g32(d, T(d) + T_NUMTREES)) && !d->bad; i++, tree += TREE_SIZE)
    {
        if (g16(d, tree + TREE_ID) == id)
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
    long faces = ptr(d, T(d) + T_FACES), morph = ptr(d, T(d) + T_MORPHNORMALS), n = g16(d, leaf + LEAF_COUNT) - 1;
    long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE, last = ptr(d, leaf + LEAF_FACES) + n * FACE_SIZE;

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
    p16(d, last + F_ENTRY, -1);
    p16(d, last + F_FLAGS, 0);
    p16(d, leaf + LEAF_COUNT, (int)n);
}

/* The faces of the terrain group at `tree` that are in the box leave it. If `in` is 0, those that are not.
 * With `goes`, only the faces that it chooses. */
static int drop_side(Drm *d, long tree, const short low[3], const short high[3], int in, int (*goes)(Drm *d, long face))
{
    long leaf = ptr(d, tree + TREE_LEAVES), end = ptr(d, tree + TREE_LEAVES_END);
    int dropped = 0, i;

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + LEAF_COUNT) - 1; (i >= 0) && !d->bad; i--)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;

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

int list_group_faces(Drm *d, int id, long *face, int most)
{
    const long tree = find_tree(d, id);
    long leaf = (tree != 0) ? ptr(d, tree + TREE_LEAVES) : 0;
    int faces = 0, i;

    for (; (leaf != 0) && (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(d, leaf + LEAF_COUNT); i++)
        {
            if (faces == most)
            {
                return 0;
            }

            face[faces++] = (ptr(d, leaf + LEAF_FACES) - ptr(d, T(d) + T_FACES)) / FACE_SIZE + i;
        }
    }

    return d->bad ? 0 : faces;
}

int clear_group(Drm *d, int id)
{
    long face[GROUP_FACES];
    const int faces = list_group_faces(d, id, face, GROUP_FACES);
    int i, c;

    for (i = 0; (i < faces) && !d->bad; i++)
    {
        const long at = ptr(d, T(d) + T_FACES) + face[i] * FACE_SIZE, entry = g16(d, at + F_ENTRY) & 0xFFFF;
        const long page = ptr(d, T(d) + T_TEXSTART) + entry + TEX_PAGE;

        if (entry == 0xFFFF)
        {
            return 0;
        }

        p16(d, page, g16(d, page) | PAGE_CLEAR);

        for (c = 0; c < 3; c++)     /* a near face is drawn in parts, which take their look from other corners */
        {
            const long code = ptr(d, T(d) + T_VERTICES) + (g16(d, at + c * 2) & 0xFFFF) * VERTEX_SIZE + VERTEX_CODE - 1;

            p16(d, code, g16(d, code) | (CODE_CLEAR << 8));
        }
    }

    return (faces > 0) && !d->bad;
}

int push_faces(Drm *d, int id, const short (*box)[3], int by)
{
    const long tree = find_tree(d, id);
    long leaf = (tree != 0) ? ptr(d, tree + TREE_LEAVES) : 0;
    int pushed = 0, i;

    for (; (leaf != 0) && (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(d, leaf + LEAF_COUNT); i++)
        {
            const long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;

            if (is_drawn(d, face) && ((box == NULL) || face_in_box(d, face, box[0], box[1])) && !d->bad)
            {
                d->body[face + FIELD(TFace, sortPush)] = (unsigned char)by;
                pushed++;
            }
        }
    }

    return pushed;
}

void sort_in_place(Drm *d)
{
    long i;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        const long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        const int flags = g16(d, face + F_FLAGS);

        if ((flags < 0) && is_drawn(d, face))       /* TFace.sortPush is the high byte */
        {
            p16(d, face + F_FLAGS, flags & 0xFF);
        }
    }
}

int light_group(Drm *d, int id, int from, const int to[3])
{
    long face[GROUP_FACES];
    const int faces = list_group_faces(d, id, face, GROUP_FACES);
    int light[6], i, c;

    for (i = 0; (i < faces * 3) && !d->bad; i++)
    {
        const long corner = g16(d, ptr(d, T(d) + T_FACES) + face[i / 3] * FACE_SIZE + i % 3 * 2) & 0xFFFF;

        get_light(d, corner, light);

        if ((from == 0) || ((light[0] == from) && (light[1] == from) && (light[2] == from)))
        {
            for (c = 0; c < 3; c++)
            {
                light[c] = to[c];
            }

            put_light(d, corner, light);
        }
    }

    return (faces > 0) && !d->bad;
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

long drawn_entry(Drm *d, long face, Tex *x)
{
    long entry = ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF);

    if (!is_drawn(d, face) || (entry + ENTRY_SIZE > d->size))
    {
        return 0;
    }

    read_tex(d->body + entry, x);

    return entry;
}

/* the texture entry of a face that shows one of the pictures at their new places, or 0 */
static long picture_entry(Drm *d, long face, const ImageMove *picture, int pictures)
{
    Tex x;
    long entry = drawn_entry(d, face, &x);
    int i;

    for (i = 0; (entry != 0) && (i < pictures); i++)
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
                p16(d, face + F_ENTRY, (int)(end - ptr(d, T(d) + T_TEXSTART)));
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

long own_entry(Drm *d, long i)
{
    long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE, start = ptr(d, T(d) + T_TEXSTART), end = ptr(d, T(d) + T_TEXEND);
    long entry = start + (g16(d, face + F_ENTRY) & 0xFFFF);

    if ((entry + ENTRY_SIZE > end) || (end - start > 0xFFFF))
    {
        d->bad = 1;
        return end;
    }

    p16(d, face + F_ENTRY, (int)(end - start));
    insert(d, end, ENTRY_SIZE);
    memcpy(d->body + end, d->body + entry, d->bad ? 0 : ENTRY_SIZE);

    return end;
}

/* The same, and he can climb the face */
static long climb_entry(Drm *d, long i)
{
    const long entry = own_entry(d, i);

    p16(d, entry + TEX_FLAGS, g16(d, entry + TEX_FLAGS) | CLIMB);

    return entry;
}

int let_climb(Drm *d, const short low[3], const short high[3])
{
    long i;
    int made = 0;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        if (is_drawn(d, face) && face_in_box(d, face, low, high))
        {
            climb_entry(d, i);
            made++;
        }
    }

    return made;
}

void point_entry(Drm *d, long entry, int x, int y, int clutX, int clutY, int texel[3][2])
{
    int c;

    for (c = 0; (c < 3) && !d->bad; c++)
    {
        d->body[entry + c * 4] = (unsigned char)((x & 63) * 4 + texel[c][0]);
        d->body[entry + c * 4 + 1] = (unsigned char)(y + texel[c][1]);
    }

    p16(d, entry + TEX_CLUT, ((clutX + BLOCK_W) >> 4) | (clutY << 6));
    p16(d, entry + TEX_PAGE, (x + BLOCK_W) >> 6);
}

void climb_picture(Drm *d, long i, const ImageMove *picture, int texel[3][2])
{
    point_entry(d, climb_entry(d, i), picture->toX, picture->toY, picture->toClutX, picture->toClutY, texel);
}

long signal_leaf(Drm *d)
{
    long tree = find_tree(d, -1), leaf = (tree != 0) ? ptr(d, tree) : 0;

    return ((leaf != 0) && (g16(d, leaf + LEAF_FLAGS) & 2)) ? leaf : 0;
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
            p16(d, leaf + LEAF_BOX + i * 0x0C + k * 2, box[k]);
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
        box[k] = g16(d, leaf + LEAF_BOX + k * 2);
    }

    for (i = 0; (i < g16(d, leaf + LEAF_COUNT) * 3) && !d->bad; i++)
    {
        face_corner(d, ptr(d, leaf + LEAF_FACES) + (i / 3) * FACE_SIZE, i % 3, at);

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
    p32(d, leaf + LEAF_FACES, ptr(d, T(d) + T_FACES) + face * FACE_SIZE);
    add_reloc(d, leaf + LEAF_FACES);
    p16(d, leaf + LEAF_COUNT, (int)faces);
    p16(d, leaf + LEAF_FLAGS, 2);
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

    p16(d, tree + TREE_FLAGS, flags);
    p16(d, tree + TREE_ID, id);
}

void add_empty_groups(Drm *d, int after, int n)
{
    long groups = ptr(d, T(d) + T_TREES) + (after + 1) * TREE_SIZE, leaf;
    int i, k;

    insert(d, groups, n * TREE_SIZE);
    leaf = append(d, LEAF_SIZE);
    p16(d, leaf + LEAF_FLAGS, 2);          /* a leaf */

    for (i = 0; i < n * 3; i++)
    {
        k = i % 3;
        p32(d, groups + (i / 3) * TREE_SIZE + k * 4, leaf + ((k == 2) ? LEAF_SIZE : 0));
        add_reloc(d, groups + (i / 3) * TREE_SIZE + k * 4);
        p16(d, groups + (i / 3) * TREE_SIZE + TREE_ID, after + i / 3 + 1);
    }

    p32(d, T(d) + T_NUMTREES, g32(d, T(d) + T_NUMTREES) + n);
}

/* The part of a room that copy_part, take_group or take_some takes */
typedef struct
{
    Drm *from;
    long tree;                  /* its terrain group in `from` */
    const short *at, *look;
    int (*goes)(Drm *from, long face);  /* NULL: all */
    double back;                /* how far behind the plane a corner can be, in lengths of `look` */
    int shift[3];
    long numVertices, numEntries;       /* those of `from` */
    long *vertex, *entry;       /* the new number of each of them, or -1 */
    long vertices, entries, faces, leaves;
} RoomPart;

#define PLANE_SLACK     10      /* a ring of corners is not exactly flat */

static int in_front(const RoomPart *p, long face)
{
    int at[3], k, i, in = is_drawn(p->from, face) && ((p->goes == NULL) || p->goes(p->from, face));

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

static long entry_of(Drm *d, long face) { return (g16(d, face + F_ENTRY) & 0xFFFF) / ENTRY_SIZE; }

/* counts the part, and numbers its vertices and texture entries */
static void count_part(RoomPart *p)
{
    Drm *from = p->from;
    long leaf = ptr(from, p->tree + TREE_LEAVES), end = ptr(from, p->tree + TREE_LEAVES_END);
    int i, k;

    for (; (leaf < end) && !from->bad; leaf += LEAF_SIZE)
    {
        long before = p->faces;

        for (i = 0; (i < g16(from, leaf + LEAF_COUNT)) && !from->bad; i++)
        {
            long face = ptr(from, leaf + LEAF_FACES) + i * FACE_SIZE;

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
    long leaf = ptr(from, p->tree + TREE_LEAVES), end = ptr(from, p->tree + TREE_LEAVES_END);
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

        for (i = 0; i < g16(from, leaf + LEAF_COUNT); i++)
        {
            long face = ptr(from, leaf + LEAF_FACES) + i * FACE_SIZE, at = ptr(d, T(d) + T_FACES) + nf * FACE_SIZE;

            if (in_front(p, face))
            {
                for (k = 0; k < 3; k++)
                {
                    p16(d, at + k * 2, (int)(nv + p->vertex[g16(from, face + k * 2) & 0xFFFF]));
                }

                p16(d, at + F_FLAGS, g16(from, face + F_FLAGS));
                p16(d, at + F_ENTRY, (int)((ne + p->entry[entry_of(from, face)]) * ENTRY_SIZE));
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
    long root = ptr(d, tree), old = root + n * NODE_SIZE, leaf = ptr(d, tree + TREE_LEAVES_END) - n * LEAF_SIZE, i;
    int s, k;

    for (i = 0; (i < n) && !d->bad; i++)
    {
        long node = root + i * NODE_SIZE;

        for (s = 0; s < 2; s++)
        {
            long child = 2 * i + 1 + s;

            p32(d, node + NODE_FRONT + s * 4, (child < n) ? root + child * NODE_SIZE : (child == n) ? old : leaf + (child - n - 1) * LEAF_SIZE);
            add_reloc(d, node + NODE_FRONT + s * 4);
        }

        p16(d, node + NODE_FLAGS, 1);

        for (k = 0; k < 4; k++)
        {
            p16(d, node + NODE_ERRORS + k * 2, (k & 1) ? -1 : 1);
        }
    }

    for (s = 0; (s < 2) && !d->bad; s++)        /* the material realm's sphere, then the spectral one's */
    {
        long sphere = old + s * ((g16(d, old + LEAF_FLAGS) & 2) ? LEAF_SPECTRAL : NODE_SPECTRAL);
        double r = g16(d, sphere + SPHERE_RADIUS) & 0xFFFF;

        for (i = 0; i < n; i++)
        {
            double square = 0, by;

            for (k = 0; k < 3; k++)
            {
                by = g16(d, leaf + i * LEAF_SIZE + k * 2) - g16(d, sphere + k * 2);
                square += by * by;
            }

            by = sqrt(square) + (g16(d, leaf + i * LEAF_SIZE + SPHERE_RADIUS) & 0xFFFF);
            r = (by > r) ? by : r;
        }

        for (i = 0; i < n; i++)
        {
            memcpy(d->body + root + i * NODE_SIZE + s * NODE_SPECTRAL, d->body + sphere, 6);
            p16(d, root + i * NODE_SIZE + s * NODE_SPECTRAL + SPHERE_RADIUS, (int)ceil(r));
        }
    }
}

/* room for `leaves` more leaves at the end of the group `index`, and for the nodes
 * that lead to them: how many nodes. An empty group gets a tree of its own, as
 * all empty groups have one leaf together. */
static long grow_tree(Drm *d, long index, long leaves)
{
    long tree = ptr(d, T(d) + T_TREES) + index * TREE_SIZE, root, nodes = leaves - 1, i;

    if ((ptr(d, tree + TREE_LEAVES) + LEAF_SIZE == ptr(d, tree + TREE_LEAVES_END)) && (g16(d, ptr(d, tree + TREE_LEAVES) + LEAF_COUNT) == 0))
    {
        append(d, 4);       /* else the end of the list before it is the new root, and moves with it when the tree grows */
        root = append(d, nodes * NODE_SIZE + leaves * LEAF_SIZE);
        p32(d, tree, root);
        p32(d, tree + TREE_LEAVES, root + nodes * NODE_SIZE);
        p32(d, tree + TREE_LEAVES_END, root + nodes * NODE_SIZE + leaves * LEAF_SIZE);

        return nodes;
    }

    insert(d, ptr(d, tree + TREE_LEAVES_END), leaves * LEAF_SIZE);
    root = ptr(d, ptr(d, T(d) + T_TREES) + index * TREE_SIZE);
    insert(d, root, leaves * NODE_SIZE);
    p32(d, ptr(d, T(d) + T_TREES) + index * TREE_SIZE, root);

    for (tree = ptr(d, T(d) + T_TREES), i = 0; i < g32(d, T(d) + T_NUMTREES); i++, tree += TREE_SIZE)
    {
        if ((ptr(d, tree + TREE_LEAVES_END) == root + leaves * NODE_SIZE) && (ptr(d, tree + TREE_LEAVES) < root))
        {
            p32(d, tree + TREE_LEAVES_END, root);      /* the group before it still ends there */
        }
    }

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
    if ((p->numVertices < 0) || (p->numEntries < 0) || (ne <= 0) || (ptr(d, tree + TREE_LEAVES) >= ptr(d, tree + TREE_LEAVES_END)))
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
                write_part(p, d, nv, nf, ne, ptr(d, tree + TREE_LEAVES_END) - p->leaves * LEAF_SIZE);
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
        shift[k] = g16(d, portal + P_LOW + k * 2) - g16(from, other + P_LOW + k * 2);
    }

    return (portal != 0) && (other != 0);
}

int copy_part(Drm *d, int num, Drm *from, int there, const short at[3], const short look[3])
{
    RoomPart p = { .from = from, .tree = ptr(from, T(from) + T_TREES), .at = at, .look = look };

    return room_shift(d, num, from, there, p.shift) && add_part(d, 0, &p);
}

/* The part of the group `id` joins the group `to` of `d`, with the flags `flags`: 1, or 0 */
static int join_group(Drm *d, int to, RoomPart *p, int id, const int shift[3], int flags)
{
    long tree = find_tree(d, to);

    p->tree = find_tree(p->from, id);

    if ((tree == 0) || (p->tree == 0))
    {
        return 0;
    }

    memcpy(p->shift, shift, sizeof(p->shift));
    p16(d, tree + TREE_FLAGS, flags);

    return add_part(d, (tree - ptr(d, T(d) + T_TREES)) / TREE_SIZE, p);
}

int take_group(Drm *d, Drm *from, int id, const short at[3], const short look[3], const int shift[3])
{
    RoomPart p = { .from = from, .at = at, .look = look };

    return join_group(d, id, &p, id, shift, g16(from, find_tree(from, id) + TREE_FLAGS));
}

int take_some(Drm *d, int to, Drm *from, int id, const int shift[3], int (*goes)(Drm *from, long face))
{
    static const short all[3] = { 0 };
    RoomPart p = { .from = from, .at = all, .look = all, .goes = goes };

    return join_group(d, to, &p, id, shift, g16(d, find_tree(d, to) + TREE_FLAGS));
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
    long from = ptr(room, T(room) + T_TEXSTART) + (g16(room, face + F_ENTRY) & 0xFFFF);
    const unsigned char *entry = room->body + from;
    int light[3][6], k, i, n;

    if ((f->vertices + p->corners > g32(d, T(d) + T_NUMVERTICES)) || (f->faces + p->corners > g32(d, T(d) + T_NUMFACES)) ||
        ((f->faces + p->corners) * ENTRY_SIZE > ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART)) ||
        (g16(room, face + F_ENTRY) == -1) || (from + ENTRY_SIZE > ptr(room, T(room) + T_TEXEND)))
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

    for (n = 2; n < p->corners; n++)
    {
        const int corner[3] = { 0, n - 1, n };
        int c[3][3];
        double size[3];
        long at = ptr(d, T(d) + T_FACES) + f->faces * FACE_SIZE;
        unsigned char *own = d->body + ptr(d, T(d) + T_TEXSTART) + f->faces * ENTRY_SIZE;

        memcpy(own, entry, ENTRY_SIZE);

        for (k = 0; k < 3; k++)
        {
            p16(d, at + k * 2, (int)(f->vertices + corner[k]));
            face_corner(d, at, k, c[k]);

            for (i = 0; i < 2; i++)
            {
                own[k * 4 + i] = (unsigned char)weigh(p->of[corner[k]], entry[i], entry[4 + i], entry[8 + i]);
            }
        }

        p16(d, at + F_FLAGS, g16(room, face + F_FLAGS));
        p16(d, at + F_ENTRY, (int)(f->faces * ENTRY_SIZE));

        /* a cut through a corner leaves one without a size, which the next one replaces */
        corners_normal(c, size);
        f->faces += (size[0] != 0) || (size[1] != 0) || (size[2] != 0);
    }

    f->vertices += p->corners;

    return !d->bad;
}

#define LOOKS           64

int find_outline(Drm *d, const short axis[2], int z, int far, double times, short outline[OUTLINE_CORNERS + 1][2])
{
    int corners = 0, i;

    for (i = 0; (i < LOOKS) && (corners <= OUTLINE_CORNERS); i++)
    {
        const double x = cos(i * 2 * M_PI / LOOKS), y = sin(i * 2 * M_PI / LOOKS);
        long corner = ptr(d, T(d) + T_VERTICES), v;
        short *here = outline[corners];
        double most = 0;

        for (v = 0; v < g32(d, T(d) + T_NUMVERTICES); v++, corner += VERTEX_SIZE)
        {
            int at[3];

            read_place(d, corner, at);
            at[0] -= axis[0];
            at[1] -= axis[1];

            if ((at[2] == z) && (hypot(at[0], at[1]) < far) && (at[0] * x + at[1] * y > most))
            {
                most = at[0] * x + at[1] * y;
                here[0] = (short)(axis[0] + rint(at[0] * times));
                here[1] = (short)(axis[1] + rint(at[1] * times));
            }
        }

        if ((most > 0) && ((corners == 0) || ((memcmp(here, outline[corners - 1], sizeof(outline[0])) != 0) && (memcmp(here, outline[0], sizeof(outline[0])) != 0))))
        {
            corners++;
        }
    }

    return corners;
}

/* the pieces join the first terrain group of `d` */
static int join_pieces(Drm *d, const Floor *f)
{
    static const short all[3] = { 0 };
    static const int box[6] = { 0 }, same[3] = { 0 };
    Drm *from = f->d;

    put_tree(from, (find_tree(from, 0) - ptr(from, T(from) + T_TREES)) / TREE_SIZE, 0, (int)f->faces, box, g16(d, find_tree(d, 0) + TREE_FLAGS), 0);

    return take_group(d, from, 0, all, all, same);
}

int cut_tiles(Drm *d, Drm *scratch, const short low[3], const short high[3], const short a[2], const short b[2])
{
    static const Tile whole = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, 3 };
    long tree = find_tree(d, 0), leaf = ptr(d, tree + TREE_LEAVES), end = ptr(d, tree + TREE_LEAVES_END);
    Floor f = { scratch, 0, 0 };
    int i, k, room = 1;

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + LEAF_COUNT) - 1; (i >= 0) && !d->bad && room; i--)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;
            Tile left, right;
            int tile[3][3];

            for (k = 0; k < 3; k++)
            {
                face_corner(d, face, k, tile[k]);
            }

            left = cut_piece(&whole, tile, a, b, 1);
            right = cut_piece(&whole, tile, a, b, -1);

            /* a face in the plane itself is whole on both sides */
            if (face_in_box(d, face, low, high) && is_drawn(d, face) && (left.corners >= 3) && (right.corners >= 3) &&
                (memcmp(left.of, right.of, sizeof(left.of)) != 0))
            {
                room = add_piece(&f, d, face, tile, &left) && add_piece(&f, d, face, tile, &right);
                drop_face(d, leaf, i);
            }
        }
    }

    return room && (f.faces > 0) && join_pieces(d, &f);
}

/* The floor's parts outside the outline, in place of the floor. With `to`: a copy of those inside, at that height, and the floor stays */
static int divide_floor(Drm *d, Drm *scratch, const short (*outline)[2], int corners, int height, const int *to)
{
    const short low[3] = { -0x8000, -0x8000, (short)(height - 5) }, high[3] = { 0x7FFF, 0x7FFF, (short)(height + 5) };
    long tree = find_tree(d, 0), leaf = ptr(d, tree + TREE_LEAVES), end = ptr(d, tree + TREE_LEAVES_END);
    Floor f = { scratch, 0, 0 };
    int i, k, side, room = (corners > 2) && (corners <= OUTLINE_CORNERS);

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + LEAF_COUNT) - 1; (i >= 0) && !d->bad && room; i--)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;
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
                room = (out.corners < 3) || (to != NULL) || add_piece(&f, d, face, tile, &out);
            }

            if (in.corners < 3)     /* the outline does not touch it */
            {
                f = before;
            }
            else if (to == NULL)
            {
                drop_face(d, leaf, i);
            }
            else
            {
                room = room && add_piece(&f, d, face, tile, &in);

                for (k = (int)before.vertices; k < f.vertices; k++)
                {
                    p16(scratch, ptr(scratch, T(scratch) + T_VERTICES) + k * VERTEX_SIZE + 4, *to);
                }
            }
        }
    }

    return room && join_pieces(d, &f);
}

int cut_floor(Drm *d, Drm *scratch, const short (*outline)[2], int corners, int height)
{
    return divide_floor(d, scratch, outline, corners, height, NULL);
}

int copy_floor(Drm *d, Drm *scratch, const short (*outline)[2], int corners, int height, int to)
{
    return divide_floor(d, scratch, outline, corners, height, &to);
}

int pack_normal(const double n[3], int c[3])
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
                return g16(d, face + F_ENTRY) & 0xFFFF;
            }
        }
    }

    return -1;
}

void picture_box(const unsigned char *entry, int uv[4])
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

    p16(d, at + F_ENTRY, (int)entry);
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

/* --- faces from a list of corners --- */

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

long find_corner(Drm *d, const short place[3])
{
    const long corners = ptr(d, T(d) + T_VERTICES);
    long v;

    for (v = 0; (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        if (memcmp(d->body + corners + v * VERTEX_SIZE, place, sizeof(short) * 3) == 0)
        {
            return v;
        }
    }

    return -1;
}

int add_group_quads(Drm *d, long group, const short (*corner)[3], int corners, const Quad *quad, int quads)
{
    long nv = g32(d, T(d) + T_NUMVERTICES), nf = g32(d, T(d) + T_NUMFACES), index[QUAD_CORNERS], entries, faces = 0, nodes, tree, v;
    int added = 0, i, k, light[6];

    for (i = 0; i < corners; i++)
    {
        v = find_corner(d, corner[i]);
        index[i] = (v >= 0) ? v : nv + added++;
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

    nodes = grow_tree(d, group, 1);
    tree = ptr(d, T(d) + T_TREES) + group * TREE_SIZE;
    fill_leaf(d, ptr(d, tree + TREE_LEAVES_END) - LEAF_SIZE, nf, faces);
    join_leaves(d, tree, nodes);

    return !d->bad;
}

int add_quads(Drm *d, const short (*corner)[3], int corners, const Quad *quad, int quads)
{
    return add_group_quads(d, 0, corner, corners, quad, quads);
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
    return ptr(d, T(d) + T_TEXSTART) + (g16(d, face_at(d, e->face) + F_ENTRY) & 0xFFFF);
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

    for (leaf = ptr(d, tree + TREE_LEAVES); (list != NULL) && (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + LEAF_COUNT)) && !d->bad && (*count < g32(d, T(d) + T_NUMFACES)); i++)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;
            int over = 0;

            for (k = 0; k < 3; k++)
            {
                face_corner(d, face, k, at);
                over |= (at[2] > low);
            }

            if (over && is_drawn(d, face))
            {
                d->bad |= (ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF) + ENTRY_SIZE > d->size);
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
    p16(d, at + F_ENTRY, (int)entry);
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
        fill_leaf(d, ptr(d, ptr(d, T(d) + T_TREES) + TREE_LEAVES_END) - LEAF_SIZE, nf, count);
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

        fill_leaf(d, ptr(d, ptr(d, T(d) + T_TREES) + TREE_LEAVES_END) - (count - i) * LEAF_SIZE, nf, e->rows * 2);
        nf += e->rows * 2;
    }

    free(edge);

    if (nodes >= 0)
    {
        join_leaves(d, ptr(d, T(d) + T_TREES), nodes);
    }

    return (nodes >= 0) && !d->bad;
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

        read_place(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE, c->at);

        for (k = 0; k < 3; k++)
        {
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

        read_place(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE, at);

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
        read_place(d, corners + v * VERTEX_SIZE, corner[v].at);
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
        read_place(d, corners + v * VERTEX_SIZE, at);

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
        end->at[k] = (g16(d, portal + P_LOW + k * 2) + g16(d, portal + P_HIGH + k * 2)) / 2;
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
        read_place(d, corners + v * VERTEX_SIZE, at);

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

        read_place(d, corners + v * VERTEX_SIZE, at);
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

    for (other = ptr(from, T(from) + T_MORPHDIFF); (other != 0) && (g16(from, other + MORPH_CORNER) >= 0) && !from->bad && !d->bad; other += MORPH_SIZE)
    {
        int at[3], here[3], move[3], stays = 0;

        read_place(from, other, move);

        for (k = 0; k < 3; k++)
        {
            at[k] = g16(from, other + MORPH_PLACE + k * 2) + shift[k];
        }

        for (c = 0; (c < 2) && !stays; c++)     /* first: can all corners at that place move? Then they move alike */
        {
            for (v = 0; v < count; v++)
            {
                if (corner[v] == 0)
                {
                    continue;
                }

                read_place(d, corners + v * VERTEX_SIZE, here);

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
            read_place(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE, at);
            most = MAX(most, far);
            p16(d, to + MORPH_CORNER, (int)v);

            for (k = 0; k < 3; k++)
            {
                p16(d, to + k * 2, by[v][k]);
                p16(d, to + 8 + k * 2, at[k]);
            }

            to += MORPH_SIZE;
        }
    }

    p16(d, to + MORPH_CORNER, -1);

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

    for (*bends = 0; (by != NULL) && ((v = g16(d, at + MORPH_CORNER)) >= 0) && !d->bad; at += MORPH_SIZE)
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

    for (leaf = (by != NULL) ? ptr(d, tree + TREE_LEAVES) : 0; (by != NULL) && (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + LEAF_COUNT) * 3) && !d->bad; i++)
        {
            long face = ptr(d, leaf + LEAF_FACES) + (i / 3) * FACE_SIZE, v = g16(d, face + (i % 3) * 2) & 0xFFFF;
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

int move_corners(Drm *d, int id, const CornerMove *move, int moves, int spectral)
{
    const long tree = find_tree(d, id), count = g32(d, T(d) + T_NUMVERTICES);
    unsigned char *moved = (unsigned char *)calloc((size_t)count + 1, 1);
    int bends = 0, found = 0, here, i, k, m, at[3];
    int (*by)[3] = spectral ? read_bends(d, &bends) : NULL;
    double most = 0;
    long leaf;

    d->bad |= (tree == 0) || (moved == NULL) || (spectral && (by == NULL));

    for (m = 0; (m < moves) && !d->bad; m++, found += here)
    {
        here = 0;

        for (leaf = ptr(d, tree + TREE_LEAVES); (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
        {
            for (i = 0; (i < g16(d, leaf + LEAF_COUNT) * 3) && !d->bad; i++)
            {
                const long face = ptr(d, leaf + LEAF_FACES) + (i / 3) * FACE_SIZE, v = g16(d, face + (i % 3) * 2) & 0xFFFF;

                face_corner(d, face, i % 3, at);

                if ((v >= count) || moved[v] || (at[0] != move[m].at[0]) || (at[1] != move[m].at[1]) || (at[2] != move[m].at[2]))
                {
                    continue;
                }

                bends += spectral && (by[v][0] == 0) && (by[v][1] == 0) && (by[v][2] == 0);
                moved[v] = here = 1;

                for (k = 0; k < 3; k++)
                {
                    if (spectral)
                    {
                        by[v][k] = move[m].by[k];
                    }
                    else
                    {
                        p16(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + k * 2, at[k] + move[m].by[k]);
                    }
                }
            }
        }

        most = MAX(most, hypot(hypot(move[m].by[0], move[m].by[1]), move[m].by[2]));
    }

    if (!d->bad && spectral)
    {
        write_bends(d, by, bends, tree);
    }
    else if (!d->bad)
    {
        settle(d, moved, most, tree);
    }

    free(by);
    free(moved);

    return (found == moves) && !d->bad;
}

/* a face of the first terrain group of `d` has the corners of the other room's face, and leaves: 1, or 0 for no such face */
static int drop_twin(Drm *d, Drm *other, long face)
{
    long tree = ptr(d, T(d) + T_TREES), leaf = ptr(d, tree + TREE_LEAVES), end = ptr(d, tree + TREE_LEAVES_END);
    int i;

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + LEAF_COUNT)) && !d->bad; i++)
        {
            if (same_corners(d, ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE, other, face))
            {
                drop_face(d, leaf, i);
                return 1;
            }
        }
    }

    return 0;
}

static int is_upright(Drm *d, long face)
{
    return abs(normal_z(d, face)) < UPRIGHT;
}

/* only the faces of the first terrain group for which `stays` is not 0 stay in it */
static void keep_some(Drm *d, int (*stays)(Drm *d, long face))
{
    long tree = ptr(d, T(d) + T_TREES), leaf;
    int i;

    for (leaf = ptr(d, tree + TREE_LEAVES); (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + LEAF_COUNT) - 1; (i >= 0) && !d->bad; i--)
        {
            if (!stays(d, ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE))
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

/* what take_box makes: a new corner that is on an old one is only at the same place, or is the same corner */
enum { TAKE_FACES, TAKE_SHARED, TAKE_RAIL };

/* take_faces, take_some_faces or add_rail. `goes` chooses the faces, or is NULL for all */
static int take_box(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3], int kind, int (*goes)(Drm *d, long face))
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

    if (goes != NULL)
    {
        keep_some(from, goes);
    }

    for (i = 0; (i < nf) && !d->bad && !from->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        leaves[i] = is_chosen(d, face, low, high, goes) && !drop_twin(from, d, face) && (kind != TAKE_RAIL);
    }

    ok = add_part(d, 0, &p);

    /* The light is that of all old faces, also of those that go. A new corner that is on an
     * old one is exactly there, so no gap shows. A shared one becomes the old
     * one, so both bend alike. */
    for (i = nv; ok && (i < g32(d, T(d) + T_NUMVERTICES)); i++)
    {
        long to = ptr(d, T(d) + T_VERTICES) + i * VERTEX_SIZE, near;

        read_place(d, to, at);

        near = nearest_corner(d, nf, at, &far);
        ok = (near >= 0) && !d->bad;

        if (ok)
        {
            get_light(d, near, light);
            put_light(d, i, light);
        }

        if (ok && (kind != TAKE_FACES) && (far <= TWIN_FAR))
        {
            share_corner(d, nf, i, near);
        }
        else if (ok && (far <= TWIN_FAR))
        {
            memcpy(d->body + to, d->body + ptr(d, T(d) + T_VERTICES) + near * VERTEX_SIZE, 6);
        }
    }

    for (leaf = ptr(d, ptr(d, T(d) + T_TREES) + TREE_LEAVES); ok && (leaf < ptr(d, ptr(d, T(d) + T_TREES) + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (k = g16(d, leaf + LEAF_COUNT) - 1; (k >= 0) && !d->bad; k--)
        {
            i = (ptr(d, leaf + LEAF_FACES) - ptr(d, T(d) + T_FACES)) / FACE_SIZE + k;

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
    return take_box(d, from, low, high, shift, TAKE_FACES, NULL);
}

int take_some_faces(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3], int (*goes)(Drm *d, long face))
{
    return take_box(d, from, low, high, shift, TAKE_SHARED, goes);
}

int add_rail(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3])
{
    return take_box(d, from, low, high, shift, TAKE_RAIL, is_upright);
}

#define L_SPECTRAL_COLOR FIELD(Level, specturalColorR)  /* what is behind the fog in the spectral realm */
#define L_FOG           FIELD(Level, fogFar)            /* far and near of the two realms and of the water */
#define L_HOLD_FOG      FIELD(Level, holdFogFar)        /* and near */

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
