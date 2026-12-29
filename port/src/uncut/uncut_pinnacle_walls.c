/*
 * -uncut: the unfinished walls and floors of the Cathedral's Pinnacle (cathy56) and of the tunnel below it (cathy63).
 *
 * One filler picture covers two thirds of the first room and one third of the second, and no build has them
 * finished. So their look here is this port's own. The Pinnacle has the bricks of the Cathedral's nave (cathy8)
 * and its own floor slabs. The tunnel has its own bricks, and the ceiling and floor of two finished rooms
 * (cathy19, cathy65).
 *
 * The filler's two triangles of a square do not fit each other. Here two triangles make a square again, which
 * shows a whole picture the right way up. The pictures of a set follow each other from square to square, as
 * they do in the finished rooms.
 *
 * Called from uncut_pinnacle.c, after the pictures are at their new places.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_pinnacle.h"

enum { FLOOR = 1, CEILING = 2, WALL = 4 };          /* the sides that a set is for */
enum { LEFT, RIGHT, TOP, BOTTOM, SIDES };           /* of a square. The other side is `^ 1` */

#define STEEP           0.6     /* a wall's normal goes up or down less than this */
#define SAME_WAY        0.85    /* two triangles of a square look nearly the same way */
#define SNAP            0.2     /* a corner of a triangle alone goes to the picture's edge from here */
#define TILES           8

/* Pictures as a finished room lays them: `rows` rows of `columns`. Each is at (x, y) in the block of its own room */
typedef struct
{
    int sides;
    int of;                     /* the room, as in ImageMove */
    int columns, rows;
    short at[TILES][2];
} Set;

typedef struct
{
    long face[2];               /* 0: a triangle alone */
    int side;
    double normal[3];
    int corners;
    int at[4][3];
    double tile[4][2];          /* where each corner is in the picture, from 0 to 1 */
    int laid, column, row;
} Square;

static const Set peak_sets[] =
{
    { WALL | CEILING, NAVE, 4, 2, { { 32, 64 }, { 224, 0 }, { 384, 0 }, { 384, 128 }, { 32, 0 }, { 272, 0 }, { 384, 64 }, { 304, 0 } } },
    { FLOOR, PEAK, 2, 3, { { 416, 64 }, { 224, 64 }, { 448, 64 }, { 192, 64 }, { 288, 64 }, { 384, 64 } } }
};
static const Set tunnel_sets[] =
{
    { WALL, TUNNEL, 2, 2, { { 432, 192 }, { 432, 0 }, { 400, 192 }, { 272, 0 } } },
    { CEILING, VAULT, 4, 1, { { 128, 0 }, { 128, 64 }, { 128, 192 }, { 128, 128 } } },
    { FLOOR, CELLAR, 3, 1, { { 288, 192 }, { 336, 192 }, { 192, 0 } } }
};

static double dot(const double a[3], const double b[3])
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void cross(const double a[3], const double b[3], double out[3])
{
    int k;

    for (k = 0; k < 3; k++)
    {
        out[k] = a[(k + 1) % 3] * b[(k + 2) % 3] - a[(k + 2) % 3] * b[(k + 1) % 3];
    }
}

static void unit(double v[3])
{
    double length = sqrt(dot(v, v));
    int k;

    for (k = 0; k < 3; k++)
    {
        v[k] = (length > 0) ? v[k] / length : 0;
    }
}

static int same_corner(const int a[3], const int b[3])
{
    return (a[0] == b[0]) && (a[1] == b[1]) && (a[2] == b[2]);
}

/* the way that a triangle looks */
static void normal_of(const int at[4][3], double out[3])
{
    double a[3], b[3];
    int k;

    for (k = 0; k < 3; k++)
    {
        a[k] = at[1][k] - at[0][k];
        b[k] = at[2][k] - at[0][k];
    }

    cross(a, b, out);
    unit(out);
}

/* A triangle's longest side goes from corner 0 to corner 1 */
static void turn_triangle(int at[4][3])
{
    double most = -1;
    int first = 0, turned[3][3], i, k;

    for (i = 0; i < 3; i++)
    {
        double length = 0;

        for (k = 0; k < 3; k++)
        {
            double step = at[(i + 1) % 3][k] - at[i][k];

            length += step * step;
        }

        if (length > most)
        {
            most = length;
            first = i;
        }
    }

    for (i = 0; i < 3; i++)
    {
        memcpy(turned[i], at[(first + i) % 3], sizeof(turned[i]));
    }

    memcpy(at, turned, sizeof(turned));
}

/* The picture's two directions on a square: to the right, and down. On a floor or a ceiling of the round `peak`,
 * down is to the middle of the room. */
static void directions(const Square *s, int peak, double right[3], double down[3])
{
    static const double up[3] = { 0, 0, 1 };
    int i;

    if (s->side == WALL)
    {
        cross(up, s->normal, right);
        unit(right);
        cross(right, s->normal, down);
        return;
    }

    memset(down, 0, 3 * sizeof(*down));
    down[1] = peak ? 0 : -1;

    for (i = 0; peak && (i < s->corners); i++)
    {
        down[0] -= s->at[i][0];
        down[1] -= s->at[i][1];
    }

    unit(down);
    right[0] = -down[1];
    right[1] = down[0];
    right[2] = 0;
}

/* Four corners go round the square. Each gets the picture's corner that is nearest. */
static void fit_corners_to_tile(Square *s)
{
    static const double ring[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
    double area = 0, least = 0;
    int best = 0, way, turn, i;

    for (i = 0; i < 4; i++)
    {
        const double *a = s->tile[i], *b = s->tile[(i + 1) & 3];

        area += a[0] * b[1] - a[1] * b[0];
    }

    way = (area > 0) ? 1 : 3;

    for (turn = 0; turn < 4; turn++)
    {
        double far = 0;

        for (i = 0; i < 4; i++)
        {
            const double *to = ring[(turn + i * way) & 3];

            far += (s->tile[i][0] - to[0]) * (s->tile[i][0] - to[0]) + (s->tile[i][1] - to[1]) * (s->tile[i][1] - to[1]);
        }

        if ((turn == 0) || (far < least))
        {
            least = far;
            best = turn;
        }
    }

    for (i = 0; i < 4; i++)
    {
        memcpy(s->tile[i], ring[(best + i * way) & 3], sizeof(s->tile[i]));
    }
}

/* where the square's corners are in its picture, and its place in a pattern that starts at the room's middle */
static void place_square(Square *s, int peak)
{
    double way[2][3], low, high, middle;
    int axis, i, k;

    directions(s, peak, way[0], way[1]);

    for (axis = 0; axis < 2; axis++)
    {
        low = 1e9;
        high = -1e9;
        middle = 0;

        for (i = 0; i < s->corners; i++)
        {
            double at = 0;

            for (k = 0; k < 3; k++)
            {
                at += s->at[i][k] * way[axis][k];
            }

            s->tile[i][axis] = at;
            low = (at < low) ? at : low;
            high = (at > high) ? at : high;
            middle += at / s->corners;
        }

        for (i = 0; i < s->corners; i++)
        {
            double part = (s->tile[i][axis] - low) / ((high - low > 1) ? high - low : 1);

            s->tile[i][axis] = (s->corners == 4) ? part : (part < SNAP) ? 0 : (part > 1 - SNAP) ? 1 : part;
        }

        *((axis == 0) ? &s->column : &s->row) = (int)floor(middle / TILE);
    }

    if (s->corners == 4)
    {
        fit_corners_to_tile(s);
    }
}

/* The triangles that show the filler, as squares: how many. Two triangles with the same longest side are one. */
static int find_squares(Drm *d, const ImageMove *filler, int peak, Square *square)
{
    long faces = g32(d, T(d) + T_NUMFACES), i;
    int n = 0, k;

    for (i = 0; i < faces; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        double normal[3];
        int at[4][3];
        Tex x;

        if (!is_drawn(d, face))
        {
            continue;
        }

        read_tex(d->body + ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF), &x);

        if ((x.clutX != filler->toClutX) || (x.clutY != filler->toClutY))
        {
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            face_corner(d, face, k, at[k]);
        }

        normal_of(at, normal);
        turn_triangle(at);

        for (k = 0; k < n; k++)
        {
            if ((square[k].corners == 3) && same_corner(square[k].at[0], at[1]) && same_corner(square[k].at[1], at[0]) &&
                (dot(square[k].normal, normal) > SAME_WAY))
            {
                break;
            }
        }

        if (k < n)
        {
            /* the corners go round: the new one is between the ends of the side that both have */
            memcpy(square[k].at[3], square[k].at[2], sizeof(at[0]));
            memcpy(square[k].at[2], square[k].at[1], sizeof(at[0]));
            memcpy(square[k].at[1], at[2], sizeof(at[0]));
            square[k].corners = 4;
            square[k].face[1] = face;
            continue;
        }

        memset(&square[n], 0, sizeof(square[n]));
        memcpy(square[n].at, at, sizeof(at[0]) * 3);
        memcpy(square[n].normal, normal, sizeof(normal));
        square[n].corners = 3;
        square[n].face[0] = face;
        square[n].side = (normal[2] > STEEP) ? FLOOR : (normal[2] < -STEEP) ? CEILING : WALL;
        n++;
    }

    for (k = 0; k < n; k++)
    {
        place_square(&square[k], peak);
    }

    return n;
}

/* The two corners of a square on a side of its picture: 1, or 0 for a side that it does not have */
static int side_ends(const Square *s, int side, const int *end[2])
{
    int n = 0, i;

    for (i = 0; i < s->corners; i++)
    {
        if (s->tile[i][side >> 1] == (side & 1))
        {
            end[n++ & 1] = s->at[i];
        }
    }

    return n == 2;
}

/* `b` is beside `a` there, and both look about the same way: a thin wall has its back at the same corners */
static int touches(const Square *a, int side, const Square *b)
{
    const int *p[2], *q[2];

    return (a->side == b->side) && (dot(a->normal, b->normal) > 0) && side_ends(a, side, p) && side_ends(b, side ^ 1, q) &&
        ((same_corner(p[0], q[0]) && same_corner(p[1], q[1])) || (same_corner(p[0], q[1]) && same_corner(p[1], q[0])));
}

/* The next square in each direction gets the next column or row. `queue` has room for all squares. */
static void number_squares(Square *square, int squares, int *queue)
{
    static const signed char step[SIDES][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
    int first, head, tail, side, i;

    for (first = 0; first < squares; first++)
    {
        if (square[first].laid)
        {
            continue;
        }

        square[first].laid = 1;
        queue[0] = first;

        for (head = 0, tail = 1; head < tail; head++)
        {
            const Square *s = &square[queue[head]];

            for (i = 0; i < squares; i++)
            {
                for (side = 0; !square[i].laid && (side < SIDES); side++)
                {
                    if (touches(s, side, &square[i]))
                    {
                        square[i].laid = 1;
                        square[i].column = s->column + step[side][0];
                        square[i].row = s->row + step[side][1];
                        queue[tail++] = i;
                    }
                }
            }
        }
    }
}

static const ImageMove *find_picture(const ImageMove *move, int moves, int of, int x, int y)
{
    int i;

    for (i = 0; i < moves; i++)
    {
        if ((move[i].of == of) && (move[i].x == x) && (move[i].y == y))
        {
            return &move[i];
        }
    }

    return NULL;
}

/* The floor of the bridge goes on over the arch's sill to the ring in front of it, and has the filler too. There it is the
 * right picture. */
static int is_landing(const Square *s)
{
    int x = 0, y = 0, i;

    for (i = 0; i < s->corners; i++)
    {
        x += s->at[i][0];
        y += s->at[i][1];
    }

    return (s->side == FLOOR) && (x > 9000 * s->corners) && (abs(y) < 1500 * s->corners) && (s->at[0][2] > -400);
}

/* a texture entry for the face, which shows its part of the square's picture. The attributes stay as in `entry`. */
static void write_entry(Drm *d, long face, const Square *s, const ImageMove *picture, unsigned char entry[ENTRY_SIZE])
{
    int clut = ((picture->toClutX + BLOCK_W) >> 4) | (picture->toClutY << 6), at[3], k, i;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);

        for (i = 0; !same_corner(at, s->at[i]); i++)
        {
        }

        entry[k * 4] = (unsigned char)((picture->toX & 63) * 4 + (int)(s->tile[i][0] * (picture->w - 1) + 0.5));
        entry[k * 4 + 1] = (unsigned char)(picture->toY + (int)(s->tile[i][1] * (picture->lines - 1) + 0.5));
    }

    entry[TEX_CLUT] = (unsigned char)clut;
    entry[TEX_CLUT + 1] = (unsigned char)(clut >> 8);
    entry[TEX_PAGE] = (unsigned char)((picture->toX + BLOCK_W) >> 6);
    entry[TEX_PAGE + 1] = 0;
}

/* The squares show the pictures of the sets. 1, or 0 for a picture that `move` lacks, or too many entries. */
static int lay_pictures(Drm *d, const Square *square, int squares, int peak, const Set *set, const ImageMove *move, int moves)
{
    long start = ptr(d, T(d) + T_TEXSTART), end = ptr(d, T(d) + T_TEXEND);
    unsigned char (*entry)[ENTRY_SIZE] = (unsigned char (*)[ENTRY_SIZE])malloc((size_t)squares * 2 * ENTRY_SIZE);
    int made = 0, ok = (entry != NULL), i, k, n;

    for (i = 0; ok && (i < squares); i++)
    {
        const Square *s = &square[i];
        const Set *from = set;
        const ImageMove *picture;
        const short *at;

        if (peak && is_landing(s))
        {
            continue;
        }

        while (!(from->sides & s->side))     /* the sets of a room have all sides */
        {
            from++;
        }

        at = from->at[((s->row % from->rows + from->rows) % from->rows) * from->columns +
            (s->column % from->columns + from->columns) % from->columns];
        picture = find_picture(move, moves, from->of, at[0], at[1]);
        ok = (picture != NULL);

        for (k = 0; ok && (k < s->corners - 2); k++)
        {
            memcpy(entry[made], d->body + start + (g16(d, s->face[k] + F_ENTRY) & 0xFFFF), ENTRY_SIZE);
            write_entry(d, s->face[k], s, picture, entry[made]);

            for (n = 0; memcmp(entry[n], entry[made], ENTRY_SIZE) != 0; n++)
            {
            }

            made += (n == made);
            ok = (end - start + (n + 1) * ENTRY_SIZE <= 0x10000);
            p16(d, s->face[k] + F_ENTRY, (int)(end - start + n * ENTRY_SIZE));
        }
    }

    if (ok)
    {
        insert(d, end, made * ENTRY_SIZE);
        memcpy(d->body + end, entry, d->bad ? 0 : (size_t)made * ENTRY_SIZE);
    }

    free(entry);

    return ok && !d->bad;
}

/* The filler is the picture at (x, y) of the room `of`. `peak`: 1 for the Pinnacle. 1, or 0 for a room without it. */
static int finish_room(Drm *d, int of, int x, int y, int peak, const Set *set, const ImageMove *move, int moves)
{
    const ImageMove *filler = find_picture(move, moves, of, x, y);
    size_t faces = (size_t)g32(d, T(d) + T_NUMFACES);
    Square *square = (Square *)malloc(faces * sizeof(*square));
    int *queue = (int *)malloc(faces * sizeof(*queue)), squares = 0, ok = 0;

    if ((filler != NULL) && (square != NULL) && (queue != NULL) && ((squares = find_squares(d, filler, peak, square)) > 0))
    {
        number_squares(square, squares, queue);
        ok = lay_pictures(d, square, squares, peak, set, move, moves);
    }

    free(queue);
    free(square);

    return ok;
}

int pinnacle_walls(Drm *level, const ImageMove *move, int moves)
{
    return finish_room(&level[CATHY56], PEAK, 128, 0, 1, peak_sets, move, moves) &&
        finish_room(&level[CATHY63], TUNNEL, 400, 0, 0, tunnel_sets, move, moves);
}
