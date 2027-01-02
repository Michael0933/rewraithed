/*
 * -uncut: the Sunlight Forge as forge6, in bonus1's place.
 *
 * With -uncut, the Remaster's Sunlight Forge (forge6, as Load Lost Levels
 * converts it into lost\) takes the place of bonus1, behind conecte1's far
 * doorway: the April 14, 1999 prototype has the forge there (its conecte1,
 * shorter, ends at the forge's doorway; the release lengthened the corridor
 * and put bonus1 behind it), the same way round, its doorway on the
 * corridor's middle line.
 *
 *  forge6.drm   forge6's, with its own name and unit ID as the April 14
 *               prototype's (bonus1 is no longer reached), its intros with
 *               UniqueIDs no unit uses (scripts find instances by them in
 *               every loaded unit, and saved games keep their states by
 *               them: forge6's 1312-1317 are out1's and add7's). The
 *               Remaster took its doorway's portal and signal away: they
 *               come back as the disc's bonus1 has them (to conecte1).
 *               conecte1's doorway is narrower than the forge's tunnel and
 *               higher than its roof: the tunnel's last stretch narrows and
 *               rises to end on conecte1's doorway exactly (its mouth's
 *               vertices moved; the faces' normals and the BSP bounds over
 *               them follow, as editor/leveldump/edit.py rebuilds them).
 *               It has the music of its area, whose second part starts when
 *               Raziel uses the forge (uncut_forge_music.c). Its bowl is
 *               smaller (uncut_forge_bowl.c), and he stands on the step before
 *               it: on the rim, his blade went over the bowl.
 *  conecte1.drm its doorway to bonus1 (portal and stream signal) leads to
 *               forge6 instead.
 *  forge6.crm   a unit next to the main one is drawn with the main one's
 *  conecte1.crm textures, so the two share one block: conecte1's (holding
 *               conectc1's too) with the forge's textures laid out beside
 *               them, at fewer colours where they don't fit. Load Lost
 *               Levels does that (lost_levels.c, prepare_sunlight): the
 *               forge6 read here is that one, its .crm the block.
 *
 * Called from uncut_files.c at start-up.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_forges.h"
#include "uncut_link.h"
#include "uncut_script.h"

#define FORGE           "forge6"
#define OLD             "bonus1"      /* the unit it stands in for */
#define HOST            "conecte1"
#define FIRST_ID        6454        /* lost_levels.c, NEW_UNIQUE_ID: 6450-6453 are taken; its recharger and portal are 6460, 6461 (SUNLIGHT_IDS) */
#define SIGNAL_SIZE     40          /* a MultiSignal with one stream signal */

/* the tunnel's mouth, forge6's (y, z) in the doorway's plane, to its place on
 * conecte1's doorway (moved to the forge): the bottom corners, the walls' tops
 * on its sides, the top corners; the floor's middle stays */
#define MOUTH_CORNERS   8
static const short mouth[MOUTH_CORNERS][4] = {
    { 191, 0, 257, 0 }, { 1471, 0, 1405, 0 }, { 831, 0, 831, 0 },
    { 191, 639, 292, 640 }, { 1471, 639, 1370, 640 },
    { 364, 1177, 328, 1280 }, { 1298, 1177, 1334, 1280 }, { 831, 1188, 831, 1280 },
};
#define MIDDLE          831         /* the tunnel floor's middle (y) */

typedef struct
{
    double x, y, z;
} Vec;

/* The normal list, as edit.py's NormalPool: x >= 0, with the main axis in its top 3 bits. The
 * other half is reached by a negative index. Index 0 is never handed out. */
typedef struct
{
    short (*n)[3];
    int count;
} NormalPool;

/* the forge while its tunnel's end moves */
typedef struct
{
    Drm *d;
    long nv, nf;
    int planeX;                 /* the doorway's plane: the greatest x of the forge */
    unsigned char *corner;      /* for each corner: SIGNAL, MORPHS, MOVED, SEEN */
    Vec *place[2];              /* its place in the material and in the spectral realm */
    Vec *point;                 /* the corners under a part of a tree */
    int points, moved;
    NormalPool pool;
} Tunnel;

#define SIGNAL          1       /* of the doorway's signal faces, which stay as they are */
#define MORPHS          2       /* it moves in the spectral realm */
#define MOVED           4
#define SEEN            8

/* --- spheres and boxes --- */

static double dist3(const Vec *a, const Vec *b)
{
    double dx = a->x - b->x, dy = a->y - b->y, dz = a->z - b->z;

    return sqrt(dx * dx + dy * dy + dz * dz);
}

/* the point that is farthest from `from` */
static int farthest(const Vec *p, int n, const Vec *from)
{
    int far = 0, i;

    for (i = 0; i < n; i++)
    {
        far = (dist3(from, &p[i]) > dist3(from, &p[far])) ? i : far;
    }

    return far;
}

/* a sphere around points (Ritter's, then tight around its rounded centre),
 * as edit.py's bounding_sphere: x, y, z, radius at `at` */
static void put_sphere(Drm *d, long at, const Vec *p, int n)
{
    int a = farthest(p, n, &p[0]), b = farthest(p, n, &p[a]), i;
    Vec c = { (p[a].x + p[b].x) / 2, (p[a].y + p[b].y) / 2, (p[a].z + p[b].z) / 2 };
    double r = dist3(&p[a], &p[b]) / 2;

    for (i = 0; i < n; i++)
    {
        double dd = dist3(&c, &p[i]);

        if (dd > r)
        {
            double nr = (r + dd) / 2;

            c.x += (p[i].x - c.x) * (nr - r) / dd;
            c.y += (p[i].y - c.y) * (nr - r) / dd;
            c.z += (p[i].z - c.z) * (nr - r) / dd;
            r = nr;
        }
    }

    c.x = rint(c.x);
    c.y = rint(c.y);
    c.z = rint(c.z);
    r = ceil(dist3(&c, &p[farthest(p, n, &c)]));
    p16(d, at, (int)c.x);
    p16(d, at + 2, (int)c.y);
    p16(d, at + 4, (int)c.z);
    p16(d, at + SPHERE_RADIUS, (int)((r > 0xFFFF) ? 0xFFFF : r));
}

static void put_box(Drm *d, long at, const Vec *p, int n)
{
    int box[6] = { 0x7FFF, 0x7FFF, 0x7FFF, -0x8000, -0x8000, -0x8000 }, i, k;

    for (i = 0; i < n; i++)
    {
        int v[3] = { (int)p[i].x, (int)p[i].y, (int)p[i].z };

        for (k = 0; k < 3; k++)
        {
            box[k] = (v[k] < box[k]) ? v[k] : box[k];
            box[3 + k] = (v[k] > box[3 + k]) ? v[k] : box[3 + k];
        }
    }

    for (k = 0; k < 6; k++)
    {
        p16(d, at + 2 * k, box[k]);
    }
}

/* how far points reach in front of a node's plane (the most; 0 if none
 * does) when `ahead`, else behind it (the least) */
static double plane_reach(Drm *d, long node, const Vec *p, int n, int ahead)
{
    double a = g16(d, node + FIELD(BSPNode, a)), b = g16(d, node + FIELD(BSPNode, b)), c = g16(d, node + FIELD(BSPNode, c)), dd = g32(d, node + FIELD(BSPNode, d));
    double best = 0;
    int k;

    for (k = 0; k < n; k++)
    {
        double dist = (a * p[k].x + b * p[k].y + c * p[k].z) / 4096.0 - dd;

        best = ((ahead != 0) == (dist > best)) ? dist : best;
    }

    return best;
}

/* --- the tunnel's end --- */

static void corners_of(Drm *d, long i, int v[3])
{
    long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
    int k;

    for (k = 0; k < 3; k++)
    {
        v[k] = g16(d, face + 2 * k) & 0xFFFF;
    }
}

/* a signal face that points at no signal */
static int is_unused_signal(Drm *d, long face)
{
    return (g16(d, face + F_FLAGS) & 0x40) && (g16(d, face + F_ENTRY) == -1);
}

/* The forge's corners. The doorway is at its far end, with the signal faces there that point at
 * no signal (two pairs). 1, or 0 for no such doorway. */
static int read_tunnel(Tunnel *t, Drm *d)
{
    long verts = ptr(d, T(d) + T_VERTICES), i, o;
    int v[3], doorway = 0, k;

    t->d = d;
    t->nv = g32(d, T(d) + T_NUMVERTICES);
    t->nf = g32(d, T(d) + T_NUMFACES);
    t->planeX = -0x8000;
    t->corner = (unsigned char *)calloc((size_t)t->nv + 1, 1);
    t->place[0] = (Vec *)calloc((size_t)t->nv + 1, sizeof(Vec));
    t->place[1] = (Vec *)calloc((size_t)t->nv + 1, sizeof(Vec));
    t->point = (Vec *)calloc((size_t)t->nv + 1, sizeof(Vec));

    if ((t->corner == NULL) || (t->place[0] == NULL) || (t->place[1] == NULL) || (t->point == NULL))
    {
        return 0;
    }

    for (i = 0; i < t->nv; i++)
    {
        Vec p = { g16(d, verts + i * VERTEX_SIZE), g16(d, verts + i * VERTEX_SIZE + 2), g16(d, verts + i * VERTEX_SIZE + 4) };

        t->place[0][i] = t->place[1][i] = p;
        t->planeX = (p.x > t->planeX) ? (int)p.x : t->planeX;
    }

    /* spectral = material + the morph delta (delta x y z, vertex, material
     * x y z; a negative vertex ends the list) */
    for (o = ptr(d, T(d) + T_MORPHDIFF); (o != 0) && (o + MORPH_SIZE <= d->size) && (g16(d, o + MORPH_CORNER) >= 0); o += MORPH_SIZE)
    {
        if (g16(d, o + MORPH_CORNER) < t->nv)
        {
            Vec p = { g16(d, o + MORPH_PLACE) + g16(d, o), g16(d, o + MORPH_PLACE + 2) + g16(d, o + 2), g16(d, o + MORPH_PLACE + 4) + g16(d, o + 4) };

            t->place[1][g16(d, o + MORPH_CORNER)] = p;
            t->corner[g16(d, o + MORPH_CORNER)] |= MORPHS;
        }
    }

    for (i = 0; i < t->nf; i++)
    {
        corners_of(d, i, v);

        if (is_unused_signal(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE) && (v[0] < t->nv) && (v[1] < t->nv) && (v[2] < t->nv) &&
            (t->place[0][v[0]].x == t->planeX) && (t->place[0][v[1]].x == t->planeX) && (t->place[0][v[2]].x == t->planeX))
        {
            doorway++;

            for (k = 0; k < 3; k++)
            {
                t->corner[v[k]] |= SIGNAL;
            }
        }
    }

    return doorway > 0;
}

static void free_tunnel(Tunnel *t)
{
    free(t->corner);
    free(t->place[0]);
    free(t->place[1]);
    free(t->point);
    free(t->pool.n);
}

/* The corners of the tunnel's mouth go to conecte1's doorway: 1, or 0 for a mouth that is not
 * as expected. They do not move in the spectral realm. */
static int move_mouth(Tunnel *t, char *report, size_t reportSize)
{
    int found = 0, k;
    long i;

    for (i = 0; i < t->nv; i++)
    {
        Vec *p = &t->place[0][i];
        long v = ptr(t->d, T(t->d) + T_VERTICES) + i * VERTEX_SIZE;

        if ((p->x != t->planeX) || (t->corner[i] & SIGNAL))
        {
            continue;
        }

        for (k = 0; (k < MOUTH_CORNERS) && ((p->y != mouth[k][0]) || (p->z != mouth[k][1])); k++)
        {
        }

        if ((k == MOUTH_CORNERS) || (t->corner[i] & MORPHS))
        {
            snprintf(report, reportSize, "%s's doorway isn't as expected (vertex %ld)", FORGE, i);
            return 0;
        }

        found |= 1 << k;
        p->y = mouth[k][2];
        p->z = mouth[k][3];
        t->place[1][i] = *p;
        p16(t->d, v + 2, mouth[k][2]);
        p16(t->d, v + 4, mouth[k][3]);

        if ((mouth[k][0] != mouth[k][2]) || (mouth[k][1] != mouth[k][3]))
        {
            t->corner[i] |= MOVED;
            t->moved++;
        }
    }

    if (found != (1 << MOUTH_CORNERS) - 1)
    {
        snprintf(report, reportSize, "%s's doorway isn't as expected", FORGE);
        return 0;
    }

    return 1;
}

/* --- the normals --- */

static int find_normal(const NormalPool *pool, int x, int y, int z)
{
    int i;

    for (i = 1; i < pool->count; i++)
    {
        if ((pool->n[i][0] == (short)x) && (pool->n[i][1] == y) && (pool->n[i][2] == z))
        {
            return i;
        }
    }

    return 0;
}

/* the index of the normal `n`, facing as `old` (a face's index) did. The pool has room for it. */
static int pool_index(NormalPool *pool, double n[3], int old)
{
    double length = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    int c[3], axis = 0, sign = 1, k, i;

    if ((old != 0) && (abs(old) < pool->count))
    {
        const short *o = pool->n[abs(old)];
        double facing = n[0] * (o[0] & 0x1FFF) + n[1] * o[1] + n[2] * o[2];

        length = ((old < 0) ? (facing > 0) : (facing < 0)) ? -length : length;
    }

    for (k = 0; k < 3; k++)
    {
        n[k] /= length;
        c[k] = (int)rint(n[k] * 4096);
        axis = (fabs(n[k]) > fabs(n[axis])) ? k : axis;
    }

    if (c[0] < 0)
    {
        sign = -1;
        c[0] = -c[0];
        c[1] = -c[1];
        c[2] = -c[2];
    }

    axis <<= 13;

    if ((i = find_normal(pool, c[0] | axis, c[1], c[2])) != 0)
    {
        return sign * i;
    }

    if ((c[0] == 0) && ((i = find_normal(pool, axis, -c[1], -c[2])) != 0))
    {
        return -sign * i;
    }

    pool->n[pool->count][0] = (short)(c[0] | axis);
    pool->n[pool->count][1] = (short)c[1];
    pool->n[pool->count][2] = (short)c[2];

    return sign * pool->count++;
}

/* The faces with a moved corner get their normals, in both realms, and new ones join the end of
 * the list. 1, or 0 for too many. */
static int turn_normals(Tunnel *t)
{
    Drm *d = t->d;
    long normals = ptr(d, T(d) + T_NORMALS), old = g32(d, T(d) + T_NUMNORMALS), i;
    NormalPool *pool = &t->pool;
    int v[3], at[3][3], realm, k;
    double n[3];

    pool->n = (short (*)[3])calloc((size_t)(old + 2 * t->nf + 1), sizeof(*pool->n));
    pool->count = (int)old;

    if (pool->n == NULL)
    {
        return 0;
    }

    for (i = 0; i < old * 3; i++)
    {
        pool->n[i / 3][i % 3] = (short)g16(d, normals + i * 2);
    }

    for (i = 0; i < t->nf; i++)
    {
        const long field[2] = { ptr(d, T(d) + T_FACES) + i * FACE_SIZE + F_NORMAL, ptr(d, T(d) + T_MORPHNORMALS) };

        corners_of(d, i, v);

        if ((v[0] >= t->nv) || (v[1] >= t->nv) || (v[2] >= t->nv) || !((t->corner[v[0]] | t->corner[v[1]] | t->corner[v[2]]) & MOVED))
        {
            continue;
        }

        for (realm = 0; (realm < 2) && (field[realm] != 0); realm++)
        {
            for (k = 0; k < 3; k++)
            {
                const Vec *p = &t->place[realm][v[k]];

                at[k][0] = (int)p->x;
                at[k][1] = (int)p->y;
                at[k][2] = (int)p->z;
            }

            corners_normal(at, n);

            if ((n[0] != 0) || (n[1] != 0) || (n[2] != 0))
            {
                long to = field[realm] + ((realm == 1) ? i * 2 : 0);

                p16(d, to, pool_index(pool, n, g16(d, to)));
            }
        }
    }

    if (pool->count > 0x7FFF)
    {
        return 0;
    }

    insert(d, normals + ((old * 6 + 3) & ~3L), ((pool->count * 6 + 3) & ~3L) - ((old * 6 + 3) & ~3L));
    normals = ptr(d, T(d) + T_NORMALS);
    p32(d, T(d) + T_NUMNORMALS, pool->count);

    for (i = old * 3; i < pool->count * 3; i++)
    {
        p16(d, normals + i * 2, pool->n[i / 3][i % 3]);
    }

    return 1;
}

/* --- the trees --- */

/* the corners of the faces under the node or leaf `at` of the tree join the points, each one time.
 * 1 if one of them moved */
static int add_points(Tunnel *t, long tree, long at, int realm)
{
    Drm *d = t->d;
    int moved = 0, v[3], k;
    long i, first;

    if ((at == 0) || d->bad)
    {
        return 0;
    }

    if (at < ptr(d, tree + TREE_LEAVES))
    {
        moved = add_points(t, tree, ptr(d, at + NODE_FRONT), realm);

        return add_points(t, tree, ptr(d, at + NODE_BACK), realm) | moved;
    }

    first = (ptr(d, at + LEAF_FACES) - ptr(d, T(d) + T_FACES)) / FACE_SIZE;

    for (i = 0; i < g16(d, at + LEAF_COUNT); i++)
    {
        corners_of(d, first + i, v);

        for (k = 0; k < 3; k++)
        {
            if ((v[k] < t->nv) && !(t->corner[v[k]] & SEEN))
            {
                t->corner[v[k]] |= SEEN;
                t->point[t->points++] = t->place[realm][v[k]];
                moved |= t->corner[v[k]] & MOVED;
            }
        }
    }

    return moved;
}

/* the same for new points */
static int read_points(Tunnel *t, long tree, long at, int realm)
{
    long i;

    for (i = 0; i < t->nv; i++)
    {
        t->corner[i] &= ~SEEN;
    }

    t->points = 0;

    return add_points(t, tree, at, realm);
}

/* The leaves with a changed face get their spheres and boxes. So do the nodes above one, with how
 * far the geometry on each side of the plane reaches across it. The planes stay. */
static void fit_trees(Tunnel *t)
{
    Drm *d = t->d;
    long tree = ptr(d, T(d) + T_TREES), last = tree + g32(d, T(d) + T_NUMTREES) * TREE_SIZE, at;
    int realm;

    for (; (tree < last) && !d->bad; tree += TREE_SIZE)
    {
        for (at = ptr(d, tree + TREE_LEAVES); (at != 0) && (at < ptr(d, tree + TREE_LEAVES_END)); at += LEAF_SIZE)
        {
            for (realm = 0; (realm < 2) && read_points(t, tree, at, realm); realm++)
            {
                put_sphere(d, at + realm * LEAF_SPECTRAL, t->point, t->points);
                put_box(d, at + LEAF_BOX + realm * SIZE(BoundingBox), t->point, t->points);
            }
        }

        for (at = ptr(d, tree); (at != 0) && (at < ptr(d, tree + TREE_LEAVES)); at += NODE_SIZE)
        {
            for (realm = 0; (realm < 2) && read_points(t, tree, at, realm); realm++)
            {
                double back, front;

                put_sphere(d, at + realm * NODE_SPECTRAL, t->point, t->points);
                read_points(t, tree, ptr(d, at + NODE_BACK), realm);
                back = ceil(plane_reach(d, at, t->point, t->points, 1));
                read_points(t, tree, ptr(d, at + NODE_FRONT), realm);
                front = floor(plane_reach(d, at, t->point, t->points, 0));
                p16(d, at + NODE_ERRORS + 4 - realm * 4, (int)((back > 32767) ? 32767 : back));
                p16(d, at + NODE_ERRORS + 6 - realm * 4, (int)((front < -32768) ? -32768 : front));
            }
        }
    }
}

/* --- the doorways --- */

/* `by` is the way from bonus1's portal to the forge's. The game puts the lowest corners of
 * the two portals' boxes together. So the disc's doorway moves onto the forge's plane, with
 * its middle and its floor (0) on the tunnel's. Returns 1, or 0 if its corners are not where
 * `mouth` takes the tunnel's. */
static int fit_portal(Drm *old, long portal, int planeX, int by[3])
{
    int low[3], high[3], top0 = 0x7FFF, top1 = -0x8000, k;

    for (k = 0; k < 3; k++)
    {
        low[k] = g16(old, portal + P_LOW + 2 * k);
        high[k] = g16(old, portal + P_HIGH + 2 * k);
    }

    for (k = 2; k < P_PLACES; k++)
    {
        int y = g16(old, portal + P_PLACE(k) + 2);

        if (g16(old, portal + P_PLACE(k) + 4) == high[2])
        {
            top0 = (y < top0) ? y : top0;
            top1 = (y > top1) ? y : top1;
        }
    }

    by[0] = planeX - low[0];
    by[1] = MIDDLE - (low[1] + high[1]) / 2;
    by[2] = -low[2];

    return (low[0] == high[0]) && (low[1] + by[1] == mouth[0][2]) && (high[1] + by[1] == mouth[1][2]) &&
        (top0 + by[1] == mouth[5][2]) && (top1 + by[1] == mouth[6][2]) && (high[2] + by[2] == mouth[5][3]);
}

/* The stream signal at `from` of `old` joins the end of the signal list. The list moves to
 * the end of the body, with every pointer into it. Two of the doorway's signal faces have
 * the size of the April 14 forge's portal, from the tunnel's floor up, and get the signal.
 * The other pair had no signal in April either. Returns how many faces got it. */
static int add_doorway_signal(Drm *d, Drm *old, long from, int planeX)
{
    long start = ptr(d, L_SIGNALS), size = ptr(d, L_SIGNALS_END) - start, at, i;
    int n = 0, c[3][3], k;

    if ((start == 0) || (from + SIGNAL_SIZE > old->size))
    {
        return 0;
    }

    at = append(d, size + SIGNAL_SIZE);

    if (d->bad)
    {
        return 0;
    }

    memcpy(d->body + at, d->body + start, (size_t)size);
    memcpy(d->body + at + size, old->body + from, SIGNAL_SIZE);

    for (i = 0; i < d->count; i++)
    {
        long v = g32(d, d->relocs[i]);

        if ((v >= start) && (v < start + size))
        {
            p32(d, d->relocs[i], v - start + at);
        }
    }

    p32(d, L_SIGNALS_END, at + size + SIGNAL_SIZE);

    for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        for (k = 0; k < 3; k++)
        {
            face_corner(d, face, k, c[k]);
        }

        if (is_unused_signal(d, face) && (c[0][0] == planeX) && (c[1][0] == planeX) && (c[2][0] == planeX) &&
            (c[0][2] >= 0) && (c[1][2] >= 0) && (c[2][2] >= 0) && ((c[0][2] == 0) || (c[1][2] == 0) || (c[2][2] == 0)))
        {
            p16(d, face + F_ENTRY, (int)(at + size - ptr(d, T(d) + T_SIGNALS)));
            n++;
        }
    }

    return n;
}

/* the portal at `from` of `old` is the forge's only one now, moved by `by`: 1, or 0 for a forge
 * that has one */
static int add_doorway_portal(Drm *d, Drm *old, long from, const int by[3])
{
    long units = ptr(d, T(d) + T_PORTALS), at;
    int k;

    if ((units == 0) || (g32(d, units) != 0))
    {
        return 0;
    }

    at = append(d, 4 + PORTAL_SIZE);

    if (d->bad)
    {
        return 0;
    }

    p32(d, at, 1);
    memcpy(d->body + at + 4, old->body + from, PORTAL_SIZE);
    p32(d, at + 4 + FIELD(StreamUnitPortal, toStreamUnit), 0);

    for (k = 0; k < P_PLACES * 3; k++)
    {
        long c = at + 4 + P_PLACE(k / 3) + k % 3 * 2;

        p16(d, c, g16(d, c) + by[k % 3]);
    }

    p32(d, T(d) + T_PORTALS, at);

    return !d->bad;
}

/* --- all of it --- */

/* The scene gives the reaver, but its music does not hear of it. Its last wait is as long as the
 * voice, also without the voice. 1, or 0 */
static int fit_scene(Drm *forge)
{
    name_music(forge, "pl");

    return time_forge_scene(forge);
}

/* The floor of the room is at -3. In front the step ends at a riser, 683 from the middle, so its foot stays there. */
static const ForgeBowl bowl = { { -1603, 834, 156 }, { 86, 98, 100 }, -164, -159 };

/* On the step, as far from the middle as in the Fire Forge: the point of his blade is in the bowl */
static const short raziel_place[3] = { -1161, 851, 161 };

/* The smaller bowl, and Raziel's place at it. The scene's camera and its target go with him. 1, or 0 */
static int fit_bowl(Drm *forge, Drm *scratch)
{
    short by[3];
    long marker;
    int k;

    if (!fit_forge_bowl(forge, &bowl) || !fit_forge_floors(forge, scratch, &bowl) || ((marker = find_intro(forge, "marker", 1)) == 0))
    {
        return 0;
    }

    intro_place(forge, marker, by);

    for (k = 0; k < 3; k++)
    {
        by[k] = raziel_place[k] - by[k];
    }

    return put_object(forge, "marker", 1, raziel_place) && move_path(forge, "campath", 1, by) && move_path(forge, "campath", 2, by) &&
        fit_forge_press(forge);
}

/* The forge gets bonus1's doorway, and conecte1 leads to it: how many signal faces it has, or 0
 * with why in `report`. `moved` is how many corners of the tunnel moved. */
static int join_rooms(Drm *forge, Drm *old, Drm *host, int *moved, char *report, size_t reportSize)
{
    long portal = portal_to(old, HOST), hostPortal = portal_to(host, OLD), face = (portal != 0) ? signal_face(old, (int)g32(old, portal + P_NUMBER)) : 0;
    long signal = (face != 0) ? ptr(old, T(old) + T_SIGNALS) + (g16(old, face + F_ENTRY) & 0xFFFF) : 0;
    Tunnel t;
    int by[3], faces = 0;

    if ((signal == 0) || (g32(old, signal) != 1) || (g32(old, signal + SIGNAL_LIST) != SIGNAL_STREAM) || (g32(old, signal + SIGNAL_SIZE - 4) != SIGNAL_END))
    {
        snprintf(report, reportSize, "%s on the disc has no doorway to %s", OLD, HOST);
        return 0;
    }

    memset(&t, 0, sizeof(t));

    if (!read_tunnel(&t, forge))
    {
        snprintf(report, reportSize, "%s's doorway wasn't found", FORGE);
    }
    else if (!fit_portal(old, portal, t.planeX, by))
    {
        snprintf(report, reportSize, "%s's doorway to %s isn't as expected", OLD, HOST);
    }
    else if (move_mouth(&t, report, reportSize))
    {
        if (!turn_normals(&t))
        {
            snprintf(report, reportSize, "%s has too many normals", FORGE);
        }
        else
        {
            fit_trees(&t);
            faces = add_doorway_signal(forge, old, signal, t.planeX);

            /* it keeps its own name and unit ID, as the April 14 prototype's */
            if ((faces != 2) || (hash_unit(FORGE) != g32(forge, L_UNIT_ID)) || !renumber_intros(forge, FIRST_ID) ||
                !add_doorway_portal(forge, old, portal, by) || !fit_scene(forge) || forge->bad)
            {
                snprintf(report, reportSize, "%s isn't laid out as expected", FORGE);
                faces = 0;
            }
            else if ((hostPortal == 0) || !link_doorway(host, (int)g32(host, hostPortal + P_NUMBER), FORGE, (int)g32(old, portal + P_NUMBER)))
            {
                snprintf(report, reportSize, "%s's doorway to %s isn't as expected", HOST, OLD);
                faces = 0;
            }
            else if (!fit_bowl(forge, old))      /* nobody needs bonus1 any more */
            {
                snprintf(report, reportSize, "%s's bowl isn't as expected", FORGE);
                faces = 0;
            }
        }
    }

    *moved = t.moved;
    free_tunnel(&t);

    return faces;
}

int uncut_sunlight_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    static const char *const unit[3] = { FORGE, HOST, OLD };
    unsigned char *image[2], *out[2] = { NULL, NULL };
    long size, imageSize[2], outSize[2];
    Drm room[3];
    int have[2], ok = 0, moved = 0, faces, i;

    memset(room, 0, sizeof(room));

    for (i = 0; i < 2; i++)
    {
        image[i] = read_unit_file(read, ctx, unit[i], "crm", &imageSize[i]);
        have[i] = (image[i] != NULL) && (imageSize[i] == CRM_SIZE);
    }

    for (i = 0; i < 3; i++)
    {
        unsigned char *data = read_unit_file(read, ctx, unit[i], "drm", &size);

        have[i > 0] = have[i > 0] && (data != NULL) && level_load(&room[i], data, size);
        free(data);
    }

    if (!have[0])
    {
        snprintf(report, reportSize, "the Lost Levels' %s for it isn't there (Load Lost Levels makes it)", FORGE);
    }
    else if (!have[1])
    {
        snprintf(report, reportSize, "%s or %s isn't on the disc as expected", OLD, HOST);
    }
    else if ((faces = join_rooms(&room[0], &room[2], &room[1], &moved, report, reportSize)) != 0)
    {
        out[0] = drm_save(&room[0], &outSize[0]);
        out[1] = drm_save(&room[1], &outSize[1]);
        ok = (out[0] != NULL) && (out[1] != NULL);
        snprintf(report, reportSize, ok ? "%s in %s's place (its tunnel ending on %s's doorway: %d vertices moved; %d signal faces)" : "no memory",
            FORGE, OLD, HOST, moved, faces);
    }

    if (ok)
    {
        /* the block both share: the forge's, conecte1's with its header */
        memcpy(image[1] + CRM_HEADER, image[0] + CRM_HEADER, CRM_SIZE - CRM_HEADER);

        for (i = 0; i < 2; i++)
        {
            add_unit_file(add, ctx, unit[i], "drm", out[i], outSize[i]);
            add_unit_file(add, ctx, unit[i], "crm", image[i], CRM_SIZE);
        }
    }

    for (i = 0; i < 3; i++)
    {
        drm_free(&room[i]);
    }

    for (i = 0; i < 2; i++)
    {
        free(image[i]);
        free(out[i]);
    }

    return ok;
}
