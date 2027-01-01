/*
 * -uncut: the doors of three rooms of the Smokestack do not go through walls and floors.
 * The Lost Levels' doors do. The retail game's stand in a recess, both leaves of a pair end
 * on the same side, and a door that sinks goes under the floor. This file writes into copies
 * of the rooms:
 *
 *  - lair2: the doors stand further back in the wall. They were in one plane with it. The three
 *    small ones go back, and then up behind the wall. The game sorts whole faces by their distance,
 *    so a door that is near to the wall shows through it. The wall is thin and the room behind it
 *    is wider, so they cannot stand so far back when they are shut.
 *  - lair4: one leaf of the double door opens outward from the start. It opened inward, and came
 *    out through the frame.
 *  - lair9: the three doors sink under the floor. Their tops stood out of it. They have the
 *    emblem of the doors behind them (dndoor), and not the pictures of the floor. No build has
 *    light on them in the spectral realm, so they get that of the walls beside them.
 *
 * Called from uncut_lair_retreat.c (lair2), uncut_lair_light.c (lair4) and uncut_smokestack.c
 * (lair9).
 */
#include <math.h>
#include <string.h>

#include "uncut_routes.h"
#include "uncut_script.h"

/* --- lair2 --- */

typedef struct
{
    const char *leaf[2];        /* a door has one leaf or two */
    short num, by;
} LairDoor;

/* The door goes away from the room's middle, which is at 0, 0. Its leaves stay beside each
 * other. 1, or 0 for no such door. */
static int push_back(Drm *d, const LairDoor *door)
{
    const int leaves = (door->leaf[1] != NULL) ? 2 : 1;
    double way[2] = { 0, 0 }, far;
    int i, k, a;

    for (i = 0; i < leaves; i++)
    {
        const long it = find_intro(d, door->leaf[i], door->num);

        if ((it == 0) || (intro_path(d, door->leaf[i], door->num) == 0))
        {
            return 0;
        }

        way[0] += g16(d, it + I_PLACE);
        way[1] += g16(d, it + I_PLACE + 2);
    }

    far = hypot(way[0], way[1]);

    for (i = 0; (i < leaves) && (far > 0); i++)
    {
        const long it = find_intro(d, door->leaf[i], door->num), path = intro_path(d, door->leaf[i], door->num);

        for (a = 0; a < 2; a++)
        {
            const int by = (int)rint(way[a] * door->by / far);

            p16(d, it + I_PLACE + a * 2, g16(d, it + I_PLACE + a * 2) + by);

            for (k = 0; (k < g16(d, path + SPLINE_COUNT)) && !d->bad; k++)
            {
                const long at = ptr(d, path) + k * KEY_SIZE + KEY_AT + a * 2;

                p16(d, at, g16(d, at) + by);
            }
        }
    }

    return (far > 0) && !d->bad;
}

#define RISE_KEYS       4       /* of a small door: shut, two for a jerk up, and open */

/* The small door goes back in the place of the jerk, and goes on while it goes up */
static int rise_behind(Drm *d, int num)
{
    static const short back[RISE_KEYS] = { 0, 400, 400, 660 };
    const long path = intro_path(d, "ldoore", num), key = (path != 0) ? ptr(d, path) : 0;
    double x, y, far;
    int k, a;

    if ((key == 0) || (g16(d, path + SPLINE_COUNT) != RISE_KEYS))
    {
        return 0;
    }

    x = g16(d, key + KEY_AT);
    y = g16(d, key + KEY_AT + 2);
    far = hypot(x, y);

    for (k = 0; (k < RISE_KEYS) && (far > 0) && !d->bad; k++)
    {
        const long at = key + k * KEY_SIZE;

        p16(d, at + KEY_AT, (int)rint(x + x * back[k] / far));
        p16(d, at + KEY_AT + 2, (int)rint(y + y * back[k] / far));
        p16(d, at + KEY_AT + 4, g16(d, (k < RISE_KEYS - 1) ? key + KEY_AT + 4 : at + KEY_AT + 4));

        for (a = 0; a < 3; a++)         /* no tangents: it stops at each key */
        {
            p32(d, at + KEY_OUT + a * 4, 0);
            p32(d, at + KEY_IN + a * 4, 0);
        }
    }

    return (far > 0) && !d->bad;
}

int lair2_doors(Drm *d)
{
    static const LairDoor door[] =
    {
        { { "ldoora", "ldoorb" }, 0, 120 }, { { "ldoora", "ldoorb" }, 1, 120 },
        { { "ldoore" }, 0, 40 }, { { "ldoore" }, 1, 40 }, { { "ldoore" }, 2, 40 }
    };
    int i;

    for (i = 0; i < COUNT(door); i++)
    {
        if (!push_back(d, &door[i]))
        {
            return 0;
        }
    }

    return rise_behind(d, 0) && rise_behind(d, 1) && rise_behind(d, 2);
}

/* --- lair4 --- */

/* of the leaf: it opens at key 1, and swings a little up to the last one. On the disc it opens inward and then comes out
 * through the frame. The doorway to lair12 is in the wall inside, so it opens outward from the start. */
#define TURN_KEYS       5

int lair4_doors(Drm *d)
{
    const long it = find_intro(d, "lairdr", 0), path = (it != 0) ? ptr(d, it + I_PATH) : 0;
    const long turns = (path != 0) ? ptr(d, path + FIELD(MultiSpline, rotational)) : 0;
    int k;

    if ((turns == 0) || (g16(d, turns + SPLINE_COUNT) != TURN_KEYS))
    {
        return 0;
    }

    for (k = 1; (k < TURN_KEYS) && !d->bad; k++)
    {
        const long turn = ptr(d, turns) + k * ROT_KEY_SIZE + FIELD(SplineRotKey, q);
        const int z = g16(d, turn + FIELD(G2Quat, z));

        /* w has one sign in all keys, so the sign of z is the side */
        if ((g16(d, turn + FIELD(G2Quat, w)) >= 0) || ((k == 1) ? (z <= 0) : (z >= 0)))
        {
            return 0;
        }

        p16(d, turn + FIELD(G2Quat, z), (k == 1) ? -z : z);
    }

    return !d->bad;
}

/* --- lair9 --- */

#define SINKS           2480    /* a door is 1919 high, and its top is 1935 over the lower floor */
#define PATH_KEYS       3
#define DOOR_FACES      42      /* three tiles by three on both sides, and three on the top */
#define PICTURE_END     62      /* a picture's last texel */
#define EMBLEM_PLAIN    1       /* the middle of the lowest row, and the top */

/* The path goes on from the key `key` to the height `to`. It leaves the key as the file's paths do: with
 * the whole step to the next one */
static void sink_to(Drm *d, long key, int to)
{
    p32(d, key + KEY_OUT + 8, to - g16(d, key + KEY_AT + 4));
    p16(d, key + KEY_SIZE + KEY_AT + 4, to);
}

/* The door's faces show the emblem on both sides. Who stands behind it sees it mirrored. 1, or 0
 * for another door. */
static int show_emblem(Drm *d, int group, const SharedImage *emblem)
{
    long face[DOOR_FACES];
    int at[DOOR_FACES][3][3], low[3] = { 32767, 32767, 32767 }, high[3] = { -32768, -32768, -32768 }, i, c, k;
    double back[2] = { 0, 0 }, middle[2], length;

    if (list_group_faces(d, group, face, DOOR_FACES) != DOOR_FACES)
    {
        return 0;
    }

    for (i = 0; i < DOOR_FACES; i++)
    {
        double normal[3];

        for (c = 0; c < 3; c++)
        {
            face_corner(d, ptr(d, T(d) + T_FACES) + face[i] * FACE_SIZE, c, at[i][c]);

            for (k = 0; k < 3; k++)
            {
                low[k] = MIN(low[k], at[i][c][k]);
                high[k] = MAX(high[k], at[i][c][k]);
            }
        }

        corners_normal(at[i], normal);

        /* the side that looks away from the room's middle, which is at 0, 0 */
        if (normal[0] * at[i][0][0] + normal[1] * at[i][0][1] > 0)
        {
            back[0] = normal[0];
            back[1] = normal[1];
        }
    }

    middle[0] = (low[0] + high[0]) / 2.0;
    middle[1] = (low[1] + high[1]) / 2.0;
    length = hypot(back[0], back[1]);

    for (i = 0; (i < DOOR_FACES) && (length > 0) && !d->bad; i++)
    {
        const int top = (at[i][0][2] == at[i][1][2]) && (at[i][0][2] == at[i][2][2]);
        int tile[3][2], first[2] = { 3, 3 }, behind[3], texel[3][2], mirrored;
        const SharedImage *picture;

        for (c = 0; c < 3; c++)
        {
            const double x = (at[i][c][0] - middle[0]) / length, y = (at[i][c][1] - middle[1]) / length;

            behind[c] = x * back[0] + y * back[1] > 0;
            tile[c][0] = (int)rint((x * back[1] - y * back[0]) / TILE + 1.5);       /* from the left, as seen from the room's middle */
            tile[c][1] = (int)rint((double)(at[i][c][2] - low[2]) / TILE);

            for (k = 0; k < 2; k++)
            {
                first[k] = MIN(first[k], tile[c][k]);
            }
        }

        if ((first[0] < 0) || (first[0] > 2) || (first[1] < 0) || (first[1] > (top ? 3 : 2)))
        {
            return 0;
        }

        mirrored = (first[1] > 0) || (first[0] > 0);        /* as the pictures lie in the block. One of them is on both ends of the lowest row */
        picture = &emblem[top ? EMBLEM_PLAIN : (first[1] == 0) ? (first[0] == 1) ? EMBLEM_PLAIN : 0 : first[1] * 3 + first[0] - 1];

        for (c = 0; c < 3; c++)
        {
            const int right = tile[c][0] - first[0], up = tile[c][1] - first[1];

            texel[c][0] = PICTURE_END * (top ? behind[c] : mirrored ? 1 - right : right);
            texel[c][1] = PICTURE_END * (top ? right : 1 - up);
        }

        point_entry(d, own_entry(d, face[i]), picture->x, picture->y, picture->clutX, picture->clutY, texel);
    }

    return (length > 0) && !d->bad;
}

int lair9_doors(Drm *d, const SharedImage *emblem)
{
    int door;

    for (door = 1; door <= 3; door++)
    {
        const long path = intro_path(d, "spldum", door);

        if ((path == 0) || (g16(d, path + SPLINE_COUNT) != PATH_KEYS) || !show_emblem(d, door, emblem))
        {
            return 0;
        }

        /* the pictures moved the path, so it is looked for again */
        sink_to(d, ptr(d, intro_path(d, "spldum", door)) + (PATH_KEYS - 2) * KEY_SIZE,
            g16(d, find_intro(d, "spldum", door) + I_PLACE + 4) - SINKS);
    }

    return spread_light(d);
}
