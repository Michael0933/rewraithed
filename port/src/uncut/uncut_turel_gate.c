/*
 * -uncut: the gate that Turel comes through, between mrlock13 and his arena (mrlock6).
 *
 *  - The path of its two leaves is slow at first and then too fast for the scene. The shot of
 *    the gate shows no gap, and the shot of Turel shows no gate. So the path gets more keys for
 *    the scene. A blow knocks the gate open to a gap. It goes on slowly while the camera is on
 *    Raziel, and then it opens for Turel. The old frames shut it in the scene, and open it after
 *    the fight.
 *  - Where the leaves meet, the middle panel of the left one faces into the leaf. The game does
 *    not draw it from outside, so there was a hole. It turns around.
 *
 * Called from uncut_turel_intro.c, whose scripts move the gate.
 */
#include <string.h>

#include "uncut_link.h"
#include "uncut_script.h"
#include "uncut_turel_gate.h"

#define LEFT_LEAF       5       /* the terrain group */
#define PANEL_FACES     2

static void put_key(Drm *d, long key, int axis, long at, long in, long out)
{
    p16(d, key + KEY_AT + axis * 2, at);
    p32(d, key + KEY_IN + axis * 4, in);
    p32(d, key + KEY_OUT + axis * 4, out);
}

/* the leaf `num` gets the opening of the scene: 1, or 0 for a path that is not as expected */
static int open_path(Drm *d, int num)
{
    enum { DISC_KEYS = 3, KEYS = DISC_KEYS + 4 };
    static const short frames[] = { 1, GATE_BLOW_TICKS, GATE_RAZIEL_TICKS, GATE_TUREL_TICKS, 0 };       /* from the disc's last key on */
    const long path = intro_path(d, "spldum", num), old = (path != 0) ? ptr(d, path) : 0;
    long keys, key;
    int i, a;

    /* GATE_WIDE is in the middle between the last two keys */
    if ((old == 0) || (g16(d, path + SPLINE_COUNT) != DISC_KEYS) || (g16(d, old) != 100) || (g16(d, old + KEY_SIZE) != 100))
    {
        return 0;
    }

    keys = append(d, KEYS * KEY_SIZE);

    if (d->bad)
    {
        return 0;
    }

    memcpy(d->body + keys, d->body + old, DISC_KEYS * KEY_SIZE);
    key = keys + (DISC_KEYS - 1) * KEY_SIZE;

    for (i = 0; i < COUNT(frames); i++)
    {
        p16(d, key + i * KEY_SIZE, frames[i]);
    }

    for (a = 0; a < 3; a++)
    {
        const long shut = g16(d, old + KEY_AT + a * 2), middle = g16(d, old + KEY_SIZE + KEY_AT + a * 2), last = g16(d, old + 2 * KEY_SIZE + KEY_AT + a * 2);
        const long wide = (middle + last) / 2 + (g32(d, old + KEY_SIZE + KEY_OUT + a * 4) - g32(d, old + 2 * KEY_SIZE + KEY_IN + a * 4)) / 8;
        const long way = middle - shut, half = way / 2, slow = way / 14, gap = half - slow;

        /* the blow starts at three times its mean speed, and ends as slow as the next part */
        put_key(d, key + KEY_SIZE, a, shut, 0, gap * 3);
        put_key(d, key + 2 * KEY_SIZE, a, shut + gap, slow * GATE_BLOW_TICKS / GATE_RAZIEL_TICKS, slow);
        put_key(d, key + 3 * KEY_SIZE, a, shut + half, slow, slow * GATE_TUREL_TICKS / GATE_RAZIEL_TICKS);
        put_key(d, key + 4 * KEY_SIZE, a, wide, (wide - shut - half) * 3 / 2, 0);
    }

    p32(d, path, keys);
    p16(d, path + SPLINE_COUNT, KEYS);

    return !d->bad;
}

/* The two faces of the panel turn: 1, or 0 for a leaf that does not have just these two */
static int turn_panel(Drm *d)
{
    static const short low[3] = { -3952, 21268, -4 }, high[3] = { -3645, 21376, 639 };
    const long tree = find_tree(d, LEFT_LEAF), end = (tree != 0) ? ptr(d, tree + TREE_LEAVES_END) : 0;
    long leaf, face;
    int turned = 0, first, i, k, at[3][3];
    double n[3];

    for (leaf = (tree != 0) ? ptr(d, tree + TREE_LEAVES) : 0; (leaf != 0) && (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + LEAF_COUNT), face = ptr(d, leaf + LEAF_FACES); (i > 0) && !d->bad; i--, face += FACE_SIZE)
        {
            for (k = 0; k < 3; k++)
            {
                face_corner(d, face, k, at[k]);
            }

            corners_normal(at, n);

            if (face_in_box(d, face, low, high) && (n[1] > 0))      /* to the other leaf is -y */
            {
                turn_face(d, face);

                /* its picture has the corners that it has on the panel over it */
                first = g16(d, face);
                p16(d, face, g16(d, face + 2));
                p16(d, face + 2, g16(d, face + 4));
                p16(d, face + 4, first);
                turned++;
            }
        }
    }

    return (turned == PANEL_FACES) && !d->bad;
}

int uncut_turel_gate(Drm *d)
{
    return open_path(d, 1) && open_path(d, 2) && turn_panel(d);
}
