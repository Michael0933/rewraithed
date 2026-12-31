/* -uncut: finished pictures in place of a filler (uncut_squares.c) */
#ifndef REWRAITHED_UNCUT_SQUARES_H
#define REWRAITHED_UNCUT_SQUARES_H

#include "uncut_link.h"

/* The sides that a set is for. RISER is the front of a step: a wall lower than RISER_HIGH. It shows as much of the
 * picture's top as it is high. Its set comes before that of the walls. In a room without one it is a wall. */
enum { FLOOR = 1, CEILING = 2, WALL = 4, RISER = 8 };
#define RISER_HIGH      200

#define SET_TILES       8

/* Pictures as a finished room lays them: `rows` rows of `columns`. Each is at (x, y) in the block of its own room */
typedef struct
{
    int sides;
    int of;                     /* the room, as in ImageMove */
    int columns, rows;
    short at[SET_TILES][2];
} SquareSet;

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

/* The picture of `move` that was at (x, y) in the room `of`, or NULL */
const ImageMove *find_picture(const ImageMove *move, int moves, int of, int x, int y);

/* The faces with the colour table at `filler` show the pictures of `set`, which has sets for all sides.
 * `move` has the pictures at their new places.
 * `round` is 1 for a room whose floor goes round its middle.
 * A square for which `stays` is not 0 keeps the filler. It can be NULL.
 * Returns 1, or 0 for a room without the filler, or for a picture that `move` lacks. */
int lay_squares(Drm *d, const short filler[2], int round, const SquareSet *set, const ImageMove *move, int moves,
    int (*stays)(const Square *s));

#endif
