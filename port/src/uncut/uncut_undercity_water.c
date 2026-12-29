/*
 * -uncut: the water of the Undercity, in copies of the rooms (uncut_undercity.c):
 *
 *  - Three gates fill the main chamber, each 640 higher than in the Lost Levels.
 *    So Raziel can jump from the water to a ring. The water falls again when
 *    undrct5's gate shuts: there the script asks a unit that does not exist.
 *  - The passage behind undrct1's upper doorway to undrct4 is full with the third water.
 *  - Each stage of the chamber has each tile of water one time. The Lost Levels have some twice,
 *    and the game adds the colour of the water to what is behind it.
 *  - The chamber's middle tower gets thinner in the spectral realm, and the water follows it.
 *  - The chamber's water is darker, and equal in both halves. How dark is this port's choice.
 *  - The water of five rooms does not go away near the camera.
 *
 * Called from uncut_undercity.c.
 */
#include <stdlib.h>

#include "uncut_routes.h"

/* The water of undrct1 or undrct22 falls again when undrct5's gate shuts. The
 * script asks a unit that no build has. The room's own event 1 has the height
 * of the water, as for the other two gates. */
static int fit_water(Drm *d)
{
    long ob = find_object(d, find_event(d, 7), EVENT_ID_AREA, O_UNIT, -28809);

    if (ob == 0)
    {
        return 0;
    }

    p16(d, ob, EVENT_ID_EVENT);
    p16(d, ob + O_NUMBER, 1);
    p32(d, ob + O_UNIT, g32(d, L_UNIT_ID));

    return 1;
}

/* Each gate fills the main chamber to a height below one of its rings, 640 higher than in the
 * Lost Levels. In February the first height is level with the water behind the barred window
 * of undrct22. The Lost Levels have the window and its rooms 640 higher, but the old height.
 * The second and the third height are this port's choice: from the old ones Raziel cannot
 * jump to a ring. The last action of each event moves the `groups` of water. */
static int raise_water(Drm *d, int groups)
{
    static const short rise[] = { 1, ANY, ATTR(ATTR_WATERMOVEZ) };
    static const int events[] = { 2, 3, 4, 6, 7 };      /* a gate opens, and the second or the third one shuts again */
    int i;

    for (i = 0; i < COUNT(events); i++)
    {
        long ev = find_event(d, events[i]);
        long code = ((ev != 0) && (d->body[ev + E_NUMACTIONS] > 0)) ? ptr(d, ptr(d, ev + E_ACTIONS) + (d->body[ev + E_NUMACTIONS] - 1) * 4) : 0;
        int n, at, count = 0;
        short *w = script_words(d, code, &n);

        for (at = (w != NULL) ? find_statement(w, n, 0, rise, COUNT(rise)) : -1; at >= 0;
             at = find_statement(w, n, statement_end(w, n, at), rise, COUNT(rise)))
        {
            p16(d, ptr(d, code + CODE_WORDS) + (at + COUNT(rise)) * 2, w[at + COUNT(rise)] + 640);
            count++;
        }

        free(w);

        if (count != groups)
        {
            return 0;
        }
    }

    return 1;
}

/* Event 1 of undrct4 fills its passage (state 1) and event 2 empties it (state 0), both by undrct5's gate.
 * State 2 is new: with the third water of undrct1 the passage is full to its roof. */
static int fill_passage(Drm *d)
{
    static const short half[] = { VARIABLE(0, 0), NUM(1) }, height[] = { OBJ(2), ATTR(ATTR_WATERMOVEZ) };
    static const short state[] = { VARIABLE(0, 0), NUM(1), AND }, any[] = { VARIABLE(0, 0), NUM(1), AT_LEAST, END };
    static const Edit empties = { state, COUNT(state), NULL, 0, any, COUNT(any) };
    long ev = find_event(d, 1), last = find_event(d, 2);
    int n, number, water;
    short *w;

    if ((ev == 0) || (last == 0) || (d->body[ev + E_NUMACTIONS] != 2) || (d->body[last + E_NUMACTIONS] != 2))
    {
        return 0;
    }

    w = script_words(d, ptr(d, ptr(d, ev + E_ACTIONS) + 4), &n);
    number = (w != NULL) ? find_statement(w, n, 0, half, COUNT(half)) : -1;
    water = (w != NULL) ? find_statement(w, n, 0, height, COUNT(height)) : -1;

    if ((number >= 0) && (water >= 0))
    {
        const short chamber = (short)event_object(d, ev, EVENT_ID_EVENT, 1, hash_unit("undrct1"), 0);
        const short falls[] = { IF, VARIABLE(0, 0), NUM(2), AND, VARIABLE(chamber, 0), NUM(3), LESS, ENDIF };
        const short rises[] = { IF, VARIABLE(0, 0), NUM(1), AND, VARIABLE(chamber, 0), NUM(3), AND, ENDIF };

        add_action(d, ev, falls, COUNT(falls), w, n, NULL);
        w[number + COUNT(half) - 1] = 2;
        w[water + COUNT(height)] = 3200;
        add_action(d, ev, rises, COUNT(rises), w, n, NULL);
    }

    free(w);

    return (number >= 0) && (water >= 0) && edit_script(d, last, E_CONDITIONS, 0, &empties, 1) && edit_script(d, last, E_CONDITIONS, 1, &empties, 1);
}

/* --- the surface --- */

#define WATER           8       /* the bit of F_FLAGS that all water has */
#define GRID_X          4485    /* the lowest x of the chamber's water */

/* Two towers of undrct1 are wide at some heights. At the others there is water in their place. Group 4 is
 * the water of the first tower, and group 3 that of the second one. Group 2 has both once more, and the
 * events show it at the same time. The tiles that lie twice go: a cross at each tower. The corners stay,
 * because only one group has them. Those of group 4 are 35 beside the grid of the other tiles. */
static int drop_twice(Drm *d)
{
    static const struct { int id, faces; short low[3], high[3]; } twice[] =
    {
        { 4, 32, { 12840, 630, -11176 }, { 14120, 3190, -11176 } }, { 4, 16, { 12200, 1270, -11176 }, { 14760, 2550, -11176 } },
        { 2, 32, { 12805, 5750, -11176 }, { 14085, 8310, -11176 } }, { 2, 16, { 12165, 6390, -11176 }, { 14725, 7670, -11176 } }
    };
    long tree = find_tree(d, 4), leaf;
    int i, x;

    for (i = 0; i < COUNT(twice); i++)
    {
        if (drop_group_faces(d, twice[i].id, twice[i].low, twice[i].high) != twice[i].faces)
        {
            return 0;
        }
    }

    for (leaf = ptr(d, tree + TREE_LEAVES); (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + LEAF_COUNT) * 3) && !d->bad; i++)
        {
            long corner = ptr(d, T(d) + T_VERTICES) + (g16(d, ptr(d, leaf + LEAF_FACES) + (i / 3) * FACE_SIZE + (i % 3) * 2) & 0xFFFF) * VERTEX_SIZE;

            x = g16(d, corner);
            p16(d, corner, x - (x - GRID_X) % TILE);
        }
    }

    return !d->bad;
}

/* The water gets `percent` of its light, and its tiles sort where they are. The Lost Levels sort the
 * water of some rooms up to 800 nearer. The game skips a tile that sorts behind the camera
 * (DRAW_DisplayPolytopeList_S). */
static void change_surface(Drm *d, int percent)
{
    long vertices = g32(d, T(d) + T_NUMVERTICES), i, v;
    unsigned char *done = (unsigned char *)calloc((size_t)MAX(vertices, 1), 1);
    int light[6], k;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES) * 3) && (done != NULL) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + (i / 3) * FACE_SIZE;
        int kind = g16(d, face + F_FLAGS);

        v = g16(d, face + (i % 3) * 2) & 0xFFFF;

        if (d->bad || !(kind & WATER) || (v >= vertices))
        {
            continue;
        }

        if (kind < 0)       /* TFace.sortPush, the high byte */
        {
            p16(d, face + F_FLAGS, kind & 0xFF);
        }

        if ((percent != 100) && !done[v])
        {
            get_light(d, v, light);

            for (k = 0; k < 6; k++)
            {
                light[k] = light[k] * percent / 100;
            }

            put_light(d, v, light);
            done[v] = 1;
        }
    }

    free(done);
}

#define TOWER_REACH     2000    /* the corners of the water at the tower are 1915 to 1925 from its middle */
#define TOWER_CORNERS   16
#define THINNER         30      /* percent. The tower's radius is 1920, and 1340 to 1660 in the spectral realm */

/* The two halves of the chamber get the same light at their border. The Lost Levels have 126 and 100 there. */
static int fit_surface(Drm *level)
{
    static const short tower[2] = { 8325, 7030 };
    static const struct { int room, percent; } water[] =
    {
        { UNDRCT1, 40 }, { UNDRCT22, 50 }, { UNDRCT2, 100 }, { UNDRCT3, 100 }, { UNDRCT4, 100 }, { UNDRCT20, 100 }, { UNDRCT21, 100 }
    };
    int i;

    for (i = 0; i < COUNT(water); i++)
    {
        change_surface(&level[water[i].room], water[i].percent);
    }

    return drop_twice(&level[UNDRCT1]) && (bend_ring(&level[UNDRCT1], 5, tower, TOWER_REACH, THINNER) == TOWER_CORNERS);
}

int undercity_water(Drm *level)
{
    return fit_water(&level[UNDRCT1]) && fit_water(&level[UNDRCT22]) && raise_water(&level[UNDRCT1], 5) && raise_water(&level[UNDRCT22], 2) &&
           fill_passage(&level[UNDRCT4]) && fit_surface(level);
}
