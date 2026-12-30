/*
 * -uncut: the unfinished walls and floors of the Cathedral's Pinnacle (cathy56) and of the tunnel below it (cathy63).
 *
 * One filler picture covers two thirds of the first room and one third of the second, and no build has them
 * finished. So their look here is this port's own. The Pinnacle has the bricks of the Cathedral's nave (cathy8)
 * and its own floor slabs. The tunnel has its own bricks, and the ceiling and floor of two finished rooms
 * (cathy19, cathy65).
 *
 * Called from uncut_pinnacle.c, after the pictures are at their new places.
 */
#include <stdlib.h>

#include "uncut_pinnacle.h"
#include "uncut_squares.h"

static const SquareSet peak_sets[] =
{
    { WALL | CEILING, NAVE, 4, 2, { { 32, 64 }, { 224, 0 }, { 384, 0 }, { 384, 128 }, { 32, 0 }, { 272, 0 }, { 384, 64 }, { 304, 0 } } },
    { FLOOR, PEAK, 2, 3, { { 416, 64 }, { 224, 64 }, { 448, 64 }, { 192, 64 }, { 288, 64 }, { 384, 64 } } }
};
static const SquareSet tunnel_sets[] =
{
    { WALL, TUNNEL, 2, 2, { { 432, 192 }, { 432, 0 }, { 400, 192 }, { 272, 0 } } },
    { CEILING, VAULT, 4, 1, { { 128, 0 }, { 128, 64 }, { 128, 192 }, { 128, 128 } } },
    { FLOOR, CELLAR, 3, 1, { { 288, 192 }, { 336, 192 }, { 192, 0 } } }
};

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

/* The filler is the picture at (x, y) of the room `of`. 1, or 0 for a room without it. */
static int finish_room(Drm *d, int of, int x, int y, int round, const SquareSet *set, const ImageMove *move, int moves,
    int (*stays)(const Square *s))
{
    const ImageMove *filler = find_picture(move, moves, of, x, y);
    const short table[2] = { (filler != NULL) ? filler->toClutX : 0, (filler != NULL) ? filler->toClutY : 0 };

    return (filler != NULL) && lay_squares(d, table, round, set, move, moves, stays);
}

int pinnacle_walls(Drm *level, const ImageMove *move, int moves)
{
    return finish_room(&level[CATHY56], PEAK, 128, 0, 1, peak_sets, move, moves, is_landing) &&
        finish_room(&level[CATHY63], TUNNEL, 400, 0, 0, tunnel_sets, move, moves, NULL);
}
