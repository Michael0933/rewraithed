/* The bowl of the Lost Levels' forges on its step, with the hall's floor under both. Include it after small_room.h. */
#ifndef REWRAITHED_TEST_BOWL_ROOM_H
#define REWRAITHED_TEST_BOWL_ROOM_H

#include <math.h>

/* Each row is a ring of tiles from one radius and height to the next, seen from outside or above. The heights are
 * from the middle of the bowl's floor. */
#define ROUND           12
static const struct { short r0, z0, r1, z1; } ring[] =
{
    { 311, 185, 302, 0 }, { 525, 100, 311, 185 }, { 510, 0, 525, 100 }, { 730, 5, 6, 5 }, { 750, -75, 730, 5 }, { 864, -150, 750, -75 }
};
enum { INSIDE, TOP_SIDE, OUTSIDE, STEP, STEP_SIDE, SLOPE, RINGS, TILES = 16, BOWL_PIECES = RINGS * ROUND + TILES };

/* corner `way` of a ring */
static void ring_corner(short at[3], const short middle[3], int way, int r, int z, int edge)
{
    double x = r * cos(way * 2 * M_PI / ROUND), y = r * sin(way * 2 * M_PI / ROUND);

    /* with an `edge` the step is flat on the side of +x, as in front of the Sunlight Forge. No corner is in the middle there */
    if (edge && (r > 525))
    {
        const double side = (z == -150) ? 683 : (z == -75) ? 595 : 574;

        y = (way % ROUND == 0) ? 165 : y;
        x = (x > side) ? side : x;
    }

    at[0] = (short)rint(middle[0] + x);
    at[1] = (short)rint(middle[1] + y);
    at[2] = (short)(middle[2] + z);
}

/* `floor` is from the middle of the bowl's floor too */
static void bowl_pieces(Piece4 *piece, const short middle[3], int floor, int edge)
{
    int i, c;

    memset(piece, 0, BOWL_PIECES * sizeof(*piece));

    for (i = 0; i < RINGS * ROUND; i++)
    {
        for (c = 0; c < 4; c++)
        {
            const int low = (c < 2);

            ring_corner(piece[i].at[c], middle, i % ROUND + (c == 1 || c == 2), low ? ring[i / ROUND].r0 : ring[i / ROUND].r1, low ? ring[i / ROUND].z0 : ring[i / ROUND].z1, edge);
        }
    }

    for (i = 0; i < TILES; i++)
    {
        const short x = (short)(middle[0] - 1400 + i % 4 * 700), y = (short)(middle[1] - 1400 + i / 4 * 700), z = (short)(middle[2] + floor);

        piece[RINGS * ROUND + i] = (Piece4){ { { x, y, z }, { x + 700, y, z }, { x + 700, y + 700, z }, { x, y + 700, z } }, 0, NULL };
    }
}

/* room for the pieces of the cut floors, and light in the spectral realm */
static void grow_lists(Drm *d)
{
    const long size = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART), entries = append(d, 2 * size);

    memcpy(d->body + entries, d->body + ptr(d, T(d) + T_TEXSTART), (size_t)size);
    p32(d, T(d) + T_TEXSTART, entries);
    p32(d, T(d) + T_TEXEND, entries + 2 * size);
    point_at(d, T(d) + T_MORPHCOLOR, append(d, g32(d, T(d) + T_NUMVERTICES) * 2));
}

/* how steep the faces of these pieces are: the cosine of the steepest one. He slides from 0.707 on */
static double steepest(Drm *d, int piece, int pieces)
{
    double least = 1, n[3];
    int i, k, at[3][3];

    for (i = piece * 2; i < (piece + pieces) * 2; i++)
    {
        for (k = 0; k < 3; k++)
        {
            corner(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE, k, at[k]);
        }

        corners_normal(at, n);
        least = fmin(least, n[2] / sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]));
    }

    return least;
}

#endif
