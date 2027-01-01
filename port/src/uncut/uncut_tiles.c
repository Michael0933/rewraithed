/*
 * -uncut: whole stones on the walls and floors of the Lost Levels.
 *
 * A tile is two faces that show the two halves of one picture. In many tiles of the
 * Smokestack one half has the picture's corners at the wrong places, or both faces show the
 * same half. So a cut goes through the stones. straighten_tiles finds these tiles and
 * lays their picture again.
 *
 * Called from uncut_smokestack.c, uncut_lair_light.c, uncut_lair_retreat.c and
 * uncut_turel_scene.c.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_link.h"

#define HIDDEN          1       /* a terrain group's flag: it is solid, and not drawn */
#define TEXELS          8       /* two halves that go together differ by less at their common corners */
#define SQUARE          130     /* the dot product of two edges of a picture that has a right angle there */
#define HALVES_APART    20      /* the own corners of two halves are further from each other in the picture */
#define SKEW            0.12    /* how far a tile can be from a parallelogram, of its diagonal */
#define SAME_WAY        0.9     /* the cosine between two halves */
#define SAME_FLOOR      0.5     /* and between two tiles whose picture goes on */

typedef struct
{
    long face;                  /* its number */
    int corner[3];              /* their numbers */
    int group, page, clut;
    int at[3][3], texel[3][2];
    double normal[3];           /* of length 1 */
    int beside[3];              /* the only other face at the edge from corner k on, or -1 */
    int right, turned;          /* it is a half of such a tile */
} Half;

/* The first two corners are the ends of the edge between the halves. Then comes the corner that only half 0 has,
 * and that of half 1. */
typedef struct
{
    int half[2];
    int own[2];                 /* which corner of the half */
    const int *at[4];
    int whole;                  /* its halves go together */
    int right;                  /* and they are the two halves of the picture */
} Tile;

typedef struct
{
    Half *half;
    Tile *tile;
    int halves, tiles;
} Tiles;

/* the texel of each corner of a tile */
typedef int Lay[4][2];

static double dot(const double *a, const double *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* The square of the distance. It is a whole number, so a comparison does not depend on how the processor rounds. */
static double square(const int a[3], const int b[3])
{
    const double x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];

    return x * x + y * y + z * z;
}

static int same_place(const int a[3], const int b[3])
{
    return memcmp(a, b, sizeof(int) * 3) == 0;
}

static int same_picture(const Half *a, const Half *b)
{
    return (a->page == b->page) && (a->clut == b->clut);
}

static int is_wall(const Half *h)
{
    return fabs(h->normal[2]) < 0.5;
}

/* the texel of the half at that place, or NULL */
static const int *texel_at(const Half *h, const int at[3])
{
    int k;

    for (k = 0; (k < 3) && !same_place(h->at[k], at); k++)
    {
    }

    return (k < 3) ? h->texel[k] : NULL;
}

/* --- the faces and the tiles --- */

typedef struct
{
    int low[3], high[3];        /* its ends in one order */
    int half, k;
} Edge;

static int by_place(const void *a, const void *b)
{
    return memcmp(a, b, offsetof(Edge, half));
}

/* `beside` of each half */
static int find_beside(Tiles *t)
{
    Edge *edge = (Edge *)malloc((size_t)MAX(t->halves, 1) * 3 * sizeof(*edge));
    int edges = t->halves * 3, i, n;

    if (edge == NULL)
    {
        return 0;
    }

    for (i = 0; i < edges; i++)
    {
        const int *a = t->half[i / 3].at[i % 3], *b = t->half[i / 3].at[(i + 1) % 3];
        const int order = memcmp(a, b, sizeof(edge->low));

        memcpy(edge[i].low, (order < 0) ? a : b, sizeof(edge->low));
        memcpy(edge[i].high, (order < 0) ? b : a, sizeof(edge->high));
        edge[i].half = i / 3;
        edge[i].k = i % 3;
        t->half[i / 3].beside[i % 3] = -1;
    }

    qsort(edge, (size_t)edges, sizeof(*edge), by_place);

    for (i = 0; i < edges; i += n)
    {
        for (n = 1; (i + n < edges) && (by_place(&edge[i], &edge[i + n]) == 0); n++)
        {
        }

        if (n == 2)
        {
            t->half[edge[i].half].beside[edge[i].k] = edge[i + 1].half;
            t->half[edge[i + 1].half].beside[edge[i + 1].k] = edge[i].half;
        }
    }

    free(edge);

    return 1;
}

/* the corner where the picture has its right angle, or -1 */
static int right_angle(const Half *h)
{
    int least = SQUARE + 1, corner = -1, k;

    for (k = 0; k < 3; k++)
    {
        const int *o = h->texel[k], *a = h->texel[(k + 1) % 3], *b = h->texel[(k + 2) % 3];
        const int skew = abs((a[0] - o[0]) * (b[0] - o[0]) + (a[1] - o[1]) * (b[1] - o[1]));

        if (skew < least)
        {
            least = skew;
            corner = k;
        }
    }

    return corner;
}

/* the two halves show the same texels at both ends of their common edge */
static int goes_together(const Half *a, const Half *b, const Tile *q)
{
    int k, i, most = 0;

    for (k = 0; k < 4; k++)
    {
        i = k % 2;
        most = MAX(most, abs(texel_at(a, q->at[k / 2])[i] - texel_at(b, q->at[k / 2])[i]));
    }

    return most <= TEXELS;
}

/* The faces at the edge from corner `k` of half `i` on, if they show one picture and are in one plane */
static int read_tile(const Tiles *t, int i, int k, Tile *q)
{
    const int j = t->half[i].beside[k];
    const Half *a = &t->half[i], *b = &t->half[MAX(j, 0)];
    int c;

    if ((j <= i) || !same_picture(a, b) || (dot(a->normal, b->normal) < SAME_WAY))
    {
        return 0;
    }

    q->half[0] = i;
    q->half[1] = j;
    q->own[0] = (k + 2) % 3;
    q->at[0] = a->at[k];
    q->at[1] = a->at[(k + 1) % 3];
    q->at[2] = a->at[q->own[0]];
    q->at[3] = NULL;

    for (c = 0; c < 3; c++)
    {
        if (!same_place(b->at[c], q->at[0]) && !same_place(b->at[c], q->at[1]))
        {
            q->own[1] = c;
            q->at[3] = b->at[c];
        }
    }

    return (q->at[3] != NULL) && !same_place(q->at[2], q->at[3]);
}

/* nearly a parallelogram, and the common edge is its diagonal */
static int is_tile(const Tiles *t, const Tile *q)
{
    const double diagonal = square(q->at[0], q->at[1]);
    double off = 0;
    int k;

    for (k = 0; k < 3; k++)
    {
        const double by = (q->at[0][k] + q->at[1][k] - q->at[2][k] - q->at[3][k]) / 2.0;

        off += by * by;
    }

    return (t->half[q->half[0]].group == t->half[q->half[1]].group) && (off <= SKEW * SKEW * diagonal) &&
        (square(q->at[0], q->at[2]) < diagonal) && (square(q->at[0], q->at[3]) < diagonal) &&
        (square(q->at[1], q->at[2]) < diagonal) && (square(q->at[1], q->at[3]) < diagonal);
}

/* The two faces of a whole tile show the two halves of the picture. So the right angle of the second one is at its own corner too. */
static int shows_two_halves(const Half *a, const Half *b, const Tile *q)
{
    const int *one = a->texel[q->own[0]], *other = b->texel[q->own[1]];

    return (right_angle(a) == q->own[0]) && (abs(one[0] - other[0]) > HALVES_APART) && (abs(one[1] - other[1]) > HALVES_APART);
}

/* Where two halves of a turned tile are equally good, the first one in this order decides */
static int by_corners(const void *a, const void *b)
{
    const Half *one = (const Half *)a, *other = (const Half *)b;
    int k;

    for (k = 0; (k < 2) && (one->corner[k] == other->corner[k]); k++)
    {
    }

    return one->corner[k] - other->corner[k];
}

/* The drawn faces of the room that something can show, and its tiles. 1, or 0 for no memory */
static int read_tiles(Drm *d, Tiles *t)
{
    long faces = g32(d, T(d) + T_NUMFACES), tree = ptr(d, T(d) + T_TREES), leaf;
    int group, i, k;
    Tile q;
    Tex x;

    memset(t, 0, sizeof(*t));
    t->half = (Half *)calloc((size_t)MAX(faces, 1), sizeof(*t->half));
    t->tile = (Tile *)calloc((size_t)MAX(faces, 1) * 3, sizeof(*t->tile));

    if ((t->half == NULL) || (t->tile == NULL))
    {
        return 0;
    }

    for (group = 0; (group < g32(d, T(d) + T_NUMTREES)) && !d->bad; group++, tree += TREE_SIZE)
    {
        const long end = (g16(d, tree + TREE_FLAGS) & HIDDEN) ? 0 : ptr(d, tree + TREE_LEAVES_END);

        for (leaf = ptr(d, tree + TREE_LEAVES); (leaf < end) && !d->bad; leaf += LEAF_SIZE)
        {
            for (i = 0; (i < g16(d, leaf + LEAF_COUNT)) && !d->bad; i++)
            {
                const long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE, entry = drawn_entry(d, face, &x);
                Half *h = &t->half[t->halves];
                double size;

                if (entry == 0)
                {
                    continue;
                }

                d->bad |= (t->halves == faces);

                if (d->bad)
                {
                    return 0;
                }

                for (k = 0; k < 3; k++)
                {
                    h->corner[k] = g16(d, face + k * 2) & 0xFFFF;
                    face_corner(d, face, k, h->at[k]);
                    h->texel[k][0] = d->body[entry + k * 4];
                    h->texel[k][1] = d->body[entry + k * 4 + 1];
                }

                corners_normal(h->at, h->normal);
                size = sqrt(dot(h->normal, h->normal));

                for (k = 0; k < 3; k++)
                {
                    h->normal[k] /= MAX(size, 1);
                }

                h->face = (face - ptr(d, T(d) + T_FACES)) / FACE_SIZE;
                h->group = group;
                h->clut = g16(d, entry + TEX_CLUT);
                h->page = g16(d, entry + TEX_PAGE);
                t->halves++;
            }
        }
    }

    qsort(t->half, (size_t)t->halves, sizeof(*t->half), by_corners);

    if (d->bad || !find_beside(t))
    {
        return 0;
    }

    for (i = 0; i < t->halves * 3; i++)
    {
        if (read_tile(t, i / 3, i % 3, &q))
        {
            Half *a = &t->half[q.half[0]], *b = &t->half[q.half[1]];

            q.whole = goes_together(a, b, &q);
            q.right = q.whole && shows_two_halves(a, b, &q);
            a->right |= q.right;
            b->right |= q.right;

            if (is_tile(t, &q))
            {
                t->tile[t->tiles++] = q;
            }
        }
    }

    return 1;
}

/* --- how the picture lies --- */

/* the place of corner `k` in the tile's plane: level, then up */
static void flat_place(const Half *h, const Tile *q, int k, double flat[2])
{
    const double *n = h->normal, level = hypot(n[0], n[1]), x = -n[1] / level, y = n[0] / level;
    const int *at = q->at[k];

    flat[0] = at[0] * x + at[1] * y;
    flat[1] = n[2] * (at[1] * x - at[0] * y) + at[2] * level;
}

/* The way that u and v grow over a wall tile: each one level and up, as 0 to 2 for less, the same and more. In one number */
#define LIES            81
#define UPRIGHT_LIE     (2 * 27 + 1 * 9 + 1 * 3 + 0)    /* the picture's top is up, and it is not mirrored */

static int picture_lie(const Half *h, const Tile *q, const Lay lay)
{
    double p[4][2], side[2][4], grow[4], turn, most = 0;
    int k, i, lie = 0;

    for (k = 0; k < 4; k++)
    {
        flat_place(h, q, k, p[k]);
    }

    for (i = 0; i < 2; i++)     /* the two sides that meet at corner 0: along the plane, then in the picture */
    {
        for (k = 0; k < 2; k++)
        {
            side[i][k] = p[2 + i][k] - p[0][k] + p[1][k] - p[3 - i][k];
            side[i][2 + k] = lay[2 + i][k] - lay[0][k] + lay[1][k] - lay[3 - i][k];
        }
    }

    turn = side[0][0] * side[1][1] - side[0][1] * side[1][0];

    for (k = 0; k < 2; k++)
    {
        grow[k * 2] = (side[0][2 + k] * side[1][1] - side[1][2 + k] * side[0][1]) / turn;
        grow[k * 2 + 1] = (side[1][2 + k] * side[0][0] - side[0][2 + k] * side[1][0]) / turn;
        most = MAX(most, MAX(fabs(grow[k * 2]), fabs(grow[k * 2 + 1])));
    }

    for (k = 0; k < 4; k++)
    {
        lie = lie * 3 + 1 + (grow[k] > 0.4 * most) - (grow[k] < -0.4 * most);
    }

    return lie;
}

/* the lowest texel of a list, then the highest */
static void texel_box(const int (*texel)[2], int texels, int box[2][2])
{
    int i, k;

    for (k = 0; k < 2; k++)
    {
        box[0][k] = box[1][k] = texel[0][k];

        for (i = 1; i < texels; i++)
        {
            box[0][k] = MIN(box[0][k], texel[i][k]);
            box[1][k] = MAX(box[1][k], texel[i][k]);
        }
    }
}

/* what the tile shows now. The two halves of a right one agree */
static void lay_now(const Tiles *t, const Tile *q, Lay lay)
{
    int k;

    for (k = 0; k < 4; k++)
    {
        memcpy(lay[k], texel_at(&t->half[q->half[k != 2]], q->at[k]), sizeof(lay[k]));
    }
}

/* The whole picture that half `i` shows, with its right angle at the half's own corner. 1, or 0 for a picture without one */
static int lay_from_half(const Tiles *t, const Tile *q, int i, Lay lay)
{
    const Half *h = &t->half[q->half[i]];
    const int right = right_angle(h);
    int c, k;

    for (c = 0; (c < 3) && (right >= 0); c++)
    {
        for (k = 0; !same_place(h->at[c], q->at[k]); k++)
        {
        }

        memcpy(lay[k], h->texel[(c - q->own[i] + right + 3) % 3], sizeof(lay[k]));
    }

    for (k = 0; (k < 2) && (right >= 0); k++)
    {
        lay[3 - i][k] = lay[0][k] + lay[1][k] - lay[2 + i][k];
    }

    return right >= 0;
}

/* The same picture with its top up and not mirrored. 1, or 0 for a tile that has no two corners on each side */
static int lay_upright(const Half *h, const Tile *q, const Lay from, Lay lay)
{
    double p[4][2], middle = 0;
    int box[2][2], k, i, others = 0;

    texel_box(from, 4, box);

    for (k = 0; k < 4; k++)
    {
        flat_place(h, q, k, p[k]);
        middle += p[k][0] / 4;
    }

    for (k = 0; k < 4; k++)
    {
        for (i = 0; i < 4; i++)
        {
            if ((i != k) && ((p[i][0] > middle) == (p[k][0] > middle)))
            {
                lay[k][0] = box[p[k][0] > middle][0];
                lay[k][1] = box[p[k][1] < p[i][1]][1];
                others++;
            }
        }
    }

    return others == 4;
}

/* As the right tile at the same place in the other build. 1, or 0 for none */
static int lay_like(const Tiles *t, const Tile *q, const Tiles *like, Lay lay)
{
    int now[6][2], box[2][2], other[2][2], i, k, c;
    Lay there;

    for (i = 0; i < like->tiles; i++)
    {
        const Tile *o = &like->tile[i];
        const int *texel[4];

        lay_now(like, o, there);

        for (k = 0; k < 4; k++)
        {
            for (c = 0; (c < 4) && !same_place(o->at[c], q->at[k]); c++)
            {
            }

            if (c == 4)
            {
                break;
            }

            texel[k] = there[c];
        }

        if ((k < 4) || !o->right || (dot(like->half[o->half[0]].normal, t->half[q->half[0]].normal) < SAME_WAY))
        {
            continue;
        }

        memcpy(now, t->half[q->half[0]].texel, sizeof(now) / 2);
        memcpy(now + 3, t->half[q->half[1]].texel, sizeof(now) / 2);
        texel_box(now, 6, box);
        texel_box(there, 4, other);

        for (k = 0; k < 8; k++)
        {
            lay[k / 2][k % 2] = box[texel[k / 2][k % 2] * 2 > other[0][k % 2] + other[1][k % 2]][k % 2];
        }

        return 1;
    }

    return 0;
}

/* At how many of the tile's edges the picture goes on, less those where it does not */
static int goes_on(const Tiles *t, const Tile *q, const Lay lay)
{
    int on = 0, i, k, c, end;

    for (i = 0; i < 6; i++)
    {
        const Half *h = &t->half[q->half[i / 3]], *beside = &t->half[MAX(h->beside[i % 3], 0)];
        int by[2][2], same = 1;

        if ((h->beside[i % 3] < 0) || (h->beside[i % 3] == q->half[1 - i / 3]) || beside->turned || !same_picture(h, beside) ||
            (dot(h->normal, beside->normal) < SAME_FLOOR))
        {
            continue;
        }

        for (end = 0; end < 2; end++)
        {
            const int *at = h->at[(i % 3 + end) % 3];

            for (c = 0; !same_place(q->at[c], at); c++)
            {
            }

            for (k = 0; k < 2; k++)
            {
                by[end][k] = lay[c][k] - texel_at(beside, at)[k];
                same = same && ((end == 0) || (abs(by[1][k] - by[0][k]) <= TEXELS));
            }
        }

        on += same ? 1 : -1;
    }

    return on;
}

/* --- the repair --- */

/* A tile whose halves do not go together. On a slanted wall two halves of neighbours look like a tile too. So a
 * face of a right tile is in no other one. */
static int is_turned(const Tiles *t, const Tile *q)
{
    return !q->whole && !t->half[q->half[0]].right && !t->half[q->half[1]].right;
}

/* How many whole wall tiles with the picture of `h` lie in each way, and the count of the most frequent one. A
 * tile that shows one half of the picture two times counts only where there is no better one. */
static int count_lies(const Tiles *t, const Half *h, int lies[LIES])
{
    int i, lie, most = 0;
    Lay lay;

    memset(lies, 0, sizeof(*lies) * LIES);

    for (i = 0; i < t->tiles; i++)
    {
        const Tile *q = &t->tile[i];

        if (q->whole && is_wall(&t->half[q->half[0]]) && same_picture(h, &t->half[q->half[0]]))
        {
            lay_now(t, q, lay);
            lie = picture_lie(&t->half[q->half[0]], q, lay);
            lies[lie] += q->right ? 100 : 1;
            most = MAX(most, lies[lie]);
        }
    }

    return most;
}

/* How the picture of a turned tile lies from now on. 1, or 0 for a picture that no rule fits */
static int choose_lay(const Tiles *t, const Tile *q, const Tiles *like, Lay lay)
{
    const Half *h = &t->half[q->half[0]];
    int lies[LIES] = { 0 }, own[2], can[2], most = 0, best = 0, chosen = -1, i;
    Lay from[2];

    if (lay_like(t, q, like, lay))
    {
        return 1;
    }

    for (i = 0; i < 2; i++)
    {
        can[i] = lay_from_half(t, q, i, from[i]);
        own[i] = right_angle(&t->half[q->half[i]]) == q->own[i];
    }

    if (is_wall(h))
    {
        most = count_lies(t, h, lies);

        /* with no right tile to follow, a half that is not sheared decides */
        if (((most > 0) || (own[0] == own[1])) && (lies[UPRIGHT_LIE] == most) && (can[0] || can[1]) &&
            lay_upright(h, q, from[can[0] ? 0 : 1], lay))
        {
            return 1;
        }
    }

    for (i = 0; i < 2; i++)
    {
        if (can[i])
        {
            const int count = is_wall(h) ? lies[picture_lie(h, q, from[i])] : 0;
            const int score = count * 1000 + ((is_wall(h) && (most == 0)) ? 0 : goes_on(t, q, from[i]) * 10) + own[i];

            if ((chosen < 0) || (score > best))
            {
                best = score;
                chosen = i;
            }
        }
    }

    if (chosen >= 0)
    {
        memcpy(lay, from[chosen], sizeof(from[chosen]));
    }

    return chosen >= 0;
}

static void write_tile(Drm *d, const Tiles *t, const Tile *q, const Lay lay)
{
    int i, c, k;

    for (i = 0; i < 2; i++)
    {
        const Half *h = &t->half[q->half[i]];
        const long entry = own_entry(d, h->face);

        for (c = 0; (c < 3) && !d->bad; c++)
        {
            for (k = 0; !same_place(h->at[c], q->at[k]); k++)
            {
            }

            d->body[entry + c * 4] = (unsigned char)MIN(MAX(lay[k][0], 0), 255);
            d->body[entry + c * 4 + 1] = (unsigned char)MIN(MAX(lay[k][1], 0), 255);
        }
    }
}

int straighten_tiles(Drm *d, Drm *like)
{
    Tiles tiles, other = { 0 };
    int i, made = 0;
    Lay lay;

    if (read_tiles(d, &tiles) && ((like == NULL) || read_tiles(like, &other)))
    {
        for (i = 0; i < tiles.tiles; i++)
        {
            const Tile *q = &tiles.tile[i];

            tiles.half[q->half[0]].turned |= is_turned(&tiles, q);
            tiles.half[q->half[1]].turned |= is_turned(&tiles, q);
        }

        for (i = 0; (i < tiles.tiles) && !d->bad; i++)
        {
            if (is_turned(&tiles, &tiles.tile[i]) && choose_lay(&tiles, &tiles.tile[i], &other, lay))
            {
                write_tile(d, &tiles, &tiles.tile[i], lay);
                made++;
            }
        }
    }

    free(tiles.half);
    free(tiles.tile);
    free(other.half);
    free(other.tile);

    return d->bad ? 0 : made;
}
