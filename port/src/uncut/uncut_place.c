/*
 * -uncut: a whole room of a prototype. It takes the place of the disc's room with the
 * same name, or it turns by a quarter.
 *
 * A save knows a room's objects and terrain groups by their places in the lists
 * (INSTANCE.c, SAVEINFO.c). So both lists keep the order of the disc's.
 *
 * Called from the level builders (uncut_*.c), which change copies of the rooms at
 * start-up. The prototypes are in uncut_link.h.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_link.h"
#include "uncut_script.h"

/* --- a prototype's room in the place of the disc's --- */

#define L_DAYLIGHT      FIELD(Level, TODLighting)       /* the times' other colours and fogs */
#define DAYLIGHT_SIZE   0x44
#define L_COLORS        FIELD(Level, backColorR)        /* what is behind the fog, in the two realms */

/* the unit flags and the colours of the times of day are the disc's */
static void take_daylight(Drm *d, Drm *disc)
{
    if (disc->size < L_DAYLIGHT + DAYLIGHT_SIZE)
    {
        disc->bad = 1;
        return;
    }

    p32(d, L_UNIT_FLAGS, g32(disc, L_UNIT_FLAGS));
    memcpy(d->body + L_DAYLIGHT, disc->body + L_DAYLIGHT, DAYLIGHT_SIZE);
}

/* The room gets the disc's unit number for `name`. Its events wait for its own
 * signals, so they get it too. 1, or 0 for an event that waits for more. */
static int name_unit(Drm *d, const char *name)
{
    long unit = g32(d, L_UNIT_ID);
    int others;

    p32(d, L_UNIT_ID, hash_unit(name));
    move_event_objects(d, EVENT_ID_SIGNAL, unit, hash_unit(name), &others);

    return (others == 0) && !d->bad;
}

void name_objects(Drm *d, const char *const *object, int objects)
{
    long names = append(d, 4);
    int i;

    p16(d, names, 255);
    p32(d, L_OBJECTS, names);
    add_reloc(d, L_OBJECTS);

    for (i = 0; i < objects; i++)
    {
        add_object_name(d, object[i]);
    }
}

#define MAX_OWN         4       /* objects of the prototype's room */

/* The room's objects are the disc's, then its own, then `more` empty ones: the
 * place of the first empty one, or 0. A marker, which nothing shows, has the
 * place of each object that does not come along. */
static long add_contents(Drm *d, Drm *disc, const Contents *c, int more)
{
    long start = find_intro(d, "raziel", 0), intro = ptr(disc, T(disc) + T_INTROS), it;
    int count = (int)g32(disc, T(disc) + T_NUMINTROS), had = (int)g32(d, T(d) + T_NUMINTROS), kept = 0, found = 0, markers = 0, i, k;
    unsigned char raziel[INTRO_SIZE], mine[MAX_OWN][INTRO_SIZE];

    if ((start == 0) || (find_intro(disc, "raziel", 0) == 0) || (had - 1 > MAX_OWN) || (count <= 0) || (count > 100) || (count - 1 - c->contents + had - 1 != c->ids))
    {
        return 0;
    }

    for (i = 0; i < had; i++)
    {
        it = ptr(d, T(d) + T_INTROS) + i * INTRO_SIZE;

        if ((ptr(d, it + I_DATA) != 0) || (ptr(d, it + I_PATH) != 0) || (g32(d, it + I_SIGNAL) != 0) || (it + INTRO_SIZE > d->size))
        {
            return 0;
        }

        memcpy((it == start) ? raziel : mine[kept], d->body + it, INTRO_SIZE);
        kept += (it != start);
    }

    it = grow_intros(d, count + kept + more - had);

    for (i = 0; (i < count) && !d->bad && !disc->bad; i++, it += INTRO_SIZE, intro += INTRO_SIZE)
    {
        const Content *content = NULL;
        Turn turn = { { 0, 0, 0 }, { 0, 0, 0 }, 0, 0 };
        short at[3];

        for (k = 0; k < c->contents; k++)
        {
            content = (find_intro(disc, c->content[k].name, c->content[k].num) == intro) ? &c->content[k] : content;
        }

        memset(d->body + it, 0, INTRO_SIZE);

        if (find_intro(disc, "raziel", 0) == intro)     /* the prototype's start, with the disc's number */
        {
            memcpy(d->body + it, raziel, INTRO_SIZE);
            p32(d, it + I_ID, g32(disc, intro + I_ID));
            continue;
        }

        if (content == NULL)
        {
            memcpy(at, raziel + I_PLACE, sizeof(at));
            put_intro(d, it, "marker", 1, c->firstId + kept + markers++, at);
            continue;
        }

        read_place(disc, intro + I_PLACE, turn.from);

        for (k = 0; k < 3; k++)
        {
            turn.to[k] = turn.from[k] + c->shift[k];
        }

        turn.to[0] = (content->x != 0) ? content->x : turn.to[0];
        turn.to[1] = (content->y != 0) ? content->y : turn.to[1];
        turn.to[2] += content->up;

        if (!copy_intro(d, it, disc, intro, &turn))
        {
            return 0;
        }

        found++;
    }

    for (i = 0; (i < kept) && !d->bad; i++, it += INTRO_SIZE)
    {
        memcpy(d->body + it, mine[i], INTRO_SIZE);
        p32(d, it + I_ID, c->firstId + i);
    }

    name_objects(d, c->object, c->objects);

    return ((found == c->contents) && !d->bad && !disc->bad) ? it : 0;
}

/* the disc's daylight and number of groups: 1, or 0 */
static int fit_place(Drm *d, Drm *disc, int after)
{
    long groups = g32(disc, T(disc) + T_NUMTREES) - g32(d, T(d) + T_NUMTREES);

    if ((groups < 0) || (groups > 16))
    {
        return 0;
    }

    take_daylight(d, disc);
    add_empty_groups(d, after, (int)groups);

    return !d->bad && !disc->bad;
}

long take_place(Drm *d, Drm *disc, const char *name, const Contents *c, int after, int more)
{
    return (name_unit(d, name) && fit_place(d, disc, after)) ? add_contents(d, disc, c, more) : 0;
}

int keep_place(Drm *d, Drm *disc, const char *name, long firstId, const char *const *object, int objects, int after)
{
    static const int own[] = { EVENT_ID_SIGNAL, EVENT_ID_EVENT, EVENT_ID_INSTANCE };
    long unit = g32(d, L_UNIT_ID);
    int moved = 0, others = 0, all = 0, i;

    for (i = 0; i < COUNT(own); i++)
    {
        int n = move_event_objects(d, own[i], unit, hash_unit(name), &others);

        moved += n;
        all = n + others;
    }

    p32(d, L_UNIT_ID, hash_unit(name));
    name_objects(d, object, objects);

    return (moved > 0) && (moved == all) && fit_place(d, disc, after) && renumber_intros(d, firstId);
}

void take_water(Drm *d, Drm *from)
{
    take_fog(d, from);
    take_daylight(d, from);
    memcpy(d->body + L_COLORS, from->body + L_COLORS, 8);
}

int take_script(Drm *d, Drm *disc, int number)
{
    long from = find_event(disc, number), to = find_event(d, number);
    int n = 0, ok = 0;
    short *w = ((from != 0) && (to != 0)) ? script_words(disc, ptr(disc, ptr(disc, from + E_ACTIONS)), &n) : NULL;

    if ((w != NULL) && objects_fit(w, n, 0))
    {
        set_script(d, to, E_ACTIONS, 0, w, n);
        ok = !d->bad;
    }

    free(w);

    return ok;
}

/* --- a quarter turn, (x, y) -> (-y, x), about the origin --- */

static void turn(Drm *d, long off)
{
    int x = g16(d, off), y = g16(d, off + 2);

    p16(d, off, -y);
    p16(d, off + 2, x);
}

static void turn32(Drm *d, long off)
{
    long x = g32(d, off), y = g32(d, off + 4);

    p32(d, off, -y);
    p32(d, off + 4, x);
}

/* a box: min x y z at `lo`, max x y z at `hi` */
static void turn_box(Drm *d, long lo, long hi)
{
    int x0 = g16(d, lo), y0 = g16(d, lo + 2), x1 = g16(d, hi), y1 = g16(d, hi + 2);

    p16(d, lo, -y1);
    p16(d, lo + 2, x0);
    p16(d, hi, -y0);
    p16(d, hi + 2, x1);
}

static void turn_light_list(Drm *d, long list)
{
    long groups, i, r;

    if (list == 0)
    {
        return;
    }

    groups = ptr(d, list + FIELD(LightList, lightGroupList));

    for (i = 0; (groups != 0) && (i < g32(d, list + FIELD(LightList, numLightGroups))) && !d->bad; i++)
    {
        for (r = 0; r < 3; r++)
        {
            turn(d, groups + i * 0x40 + r * 6);      /* lightMatrix: a light's direction per row */
        }
    }
}

/* The normals have x >= 0 (x & 0x1FFF), and x's top 3 bits have the main axis
 * (0 x, 1 y, 2 z). A negative index is the other half.
 * Turned, x and y swap axes. A normal whose x turns negative has the other direction
 * in the list. So the faces that use it take it negated, also in the spectral realm. */
static const char *turn_normals(Drm *d)
{
    long t = T(d), o = ptr(d, t + T_NORMALS), n = g32(d, t + T_NUMNORMALS), i;
    unsigned char *flipped = (unsigned char *)calloc((size_t)(n > 0 ? n : 1), 1);
    long faces = ptr(d, t + T_FACES), morph = ptr(d, t + T_MORPHNORMALS), nf = g32(d, t + T_NUMFACES);

    if ((flipped == NULL) || (o == 0) || (faces == 0))
    {
        free(flipped);
        return "no normals";
    }

    for (i = 1; i < n; i++)
    {
        int sx = g16(d, o + i * 6), x = sx & 0x1FFF, axis = (sx >> 13) & 7;
        int nx = -g16(d, o + i * 6 + 2), ny = x, nz = g16(d, o + i * 6 + 4);

        axis = (axis == 0) ? 1 : ((axis == 1) ? 0 : axis);

        if (nx < 0)
        {
            nx = -nx;
            ny = -ny;
            nz = -nz;
            flipped[i] = 1;
        }

        p16(d, o + i * 6, nx | (axis << 13));
        p16(d, o + i * 6 + 2, ny);
        p16(d, o + i * 6 + 4, nz);
    }

    for (i = 0; i < nf; i++)
    {
        int f = g16(d, faces + i * FACE_SIZE + F_NORMAL);

        if ((f != 0) && (abs(f) < n) && flipped[abs(f)])
        {
            p16(d, faces + i * FACE_SIZE + F_NORMAL, -f);
        }

        if (morph != 0)
        {
            f = g16(d, morph + i * 2);

            if ((f != 0) && (abs(f) < n) && flipped[abs(f)])
            {
                p16(d, morph + i * 2, -f);
            }
        }
    }

    free(flipped);

    return NULL;
}

const char *turn_room(Drm *d)
{
    long t = T(d), i, k, o, n;
    const char *odd;

    /* what no room that turns has */
    static const struct { long off; const char *what; } none[] = {
        { FIELD(Level, numSpotLights), "spot lights" }, { FIELD(Level, numPointLights), "point lights" },
        { FIELD(Level, numSpotSpecturalLights), "spectral spot lights" }, { FIELD(Level, numPointSpecturalLights), "spectral point lights" },
        { FIELD(Level, numBGObjects), "background objects" }, { FIELD(Level, numCameras), "cameras" }, { FIELD(Level, numVGroups), "vertex groups" },
        { FIELD(Level, numHotSpots), "hot spots" }, { L_PLAN_MARKERS, "planning markers" }
    };

    for (i = 0; i < (long)(sizeof(none) / sizeof(none[0])); i++)
    {
        if (g32(d, none[i].off) != 0)
        {
            return none[i].what;
        }
    }

    /* terrain vertices, morph data, normals */
    o = ptr(d, t + T_VERTICES);
    for (i = 0; i < g32(d, t + T_NUMVERTICES); i++)
    {
        turn(d, o + i * VERTEX_SIZE);
    }

    o = ptr(d, t + T_MORPHDIFF);
    while ((o != 0) && (g16(d, o + MORPH_CORNER) >= 0) && !d->bad)
    {
        turn(d, o);             /* spectral delta */
        turn(d, o + MORPH_PLACE);         /* material position */
        o += MORPH_SIZE;
    }

    if ((odd = turn_normals(d)) != NULL)
    {
        return odd;
    }

    /* intros (position, spectral position, facing) and their paths. A path's turns are in
     * the room's axes, not in the object's (SCRIPT_InstanceSplineSet), so they turn too */
    o = ptr(d, t + T_INTROS);
    for (i = 0; i < g32(d, t + T_NUMINTROS); i++)
    {
        long it = o + i * INTRO_SIZE, ms, rz;

        turn(d, it + I_PLACE);
        turn(d, it + I_SPECTRAL_PLACE);
        rz = (g16(d, it + I_TURN) + 1024) & 4095;
        p16(d, it + I_TURN, (rz >= 2048) ? rz - 4096 : rz);

        if ((ms = ptr(d, it + I_PATH)) != 0)
        {
            long spl = ptr(d, ms), keys = (spl != 0) ? ptr(d, spl) : 0;
            long turns = ptr(d, ms + FIELD(MultiSpline, rotational)), turnKeys = (turns != 0) ? ptr(d, turns) : 0;

            for (k = 0; (keys != 0) && (k < g16(d, spl + SPLINE_COUNT)); k++)
            {
                turn(d, keys + KEY_SIZE * k + KEY_AT);
                turn32(d, keys + KEY_SIZE * k + KEY_OUT);
                turn32(d, keys + KEY_SIZE * k + KEY_IN);
            }

            for (k = 0; (turnKeys != 0) && (k < g16(d, turns + SPLINE_COUNT)) && !d->bad; k++)
            {
                turn(d, turnKeys + ROT_KEY_SIZE * k + FIELD(SplineRotKey, q));
            }
        }
    }

    /* portals: triangles and box */
    o = ptr(d, t + T_PORTALS);
    for (i = 0; (o != 0) && (i < g32(d, o)); i++)
    {
        long p = o + 4 + i * PORTAL_SIZE;

        for (k = 0; k < 3; k++)
        {
            turn(d, p + P_FACES + 8 * k);
            turn(d, p + FIELD(StreamUnitPortal, t2) + 8 * k);
        }

        turn_box(d, p + P_LOW, p + P_HIGH);
    }

    /* VM objects (position, and the offsets of moving ones) */
    n = g32(d, FIELD(Level, numVMObjects));
    o = ptr(d, FIELD(Level, vmobjectList));
    for (i = 0; (o != 0) && (i < n); i++)
    {
        long vm = o + SIZE(VMObject) * i, tl;

        turn(d, vm + FIELD(VMObject, position));

        if ((g16(d, vm) & 0x8) && ((tl = ptr(d, vm + FIELD(VMObject, vmoffsetTableList))) != 0))
        {
            for (k = 0; (k < g32(d, vm + FIELD(VMObject, numVMOffsetTables))) && (ptr(d, tl + 4 * k) != 0) && !d->bad; k++)
            {
                long tab = ptr(d, tl + 4 * k), m;

                for (m = 0; (m < g32(d, tab)) && !d->bad; m++)
                {
                    turn(d, tab + 4 + 6 * m);
                }
            }
        }
    }

    /* BSP trees: the offsets, the nodes (spheres and planes) and the leaves (spheres and
     * boxes). A plane (a, b, c) . p = d turns with its normal, and d stays. */
    o = ptr(d, t + T_TREES);
    for (i = 0; i < g32(d, t + T_NUMTREES); i++)
    {
        long tree = o + i * TREE_SIZE;
        long root = ptr(d, tree), leaves = ptr(d, tree + TREE_LEAVES), end = ptr(d, tree + TREE_LEAVES_END);

        turn(d, tree + FIELD(BSPTree, globalOffset));
        turn(d, tree + FIELD(BSPTree, localOffset));

        for (k = root; (k != 0) && (k < leaves) && !d->bad; k += NODE_SIZE)
        {
            turn(d, k);
            turn(d, k + FIELD(BSPNode, a));
            turn(d, k + NODE_SPECTRAL);
        }

        for (k = leaves; (k != 0) && (k < end) && !d->bad; k += LEAF_SIZE)
        {
            turn(d, k);
            turn_box(d, k + LEAF_BOX, k + LEAF_BOX + 6);
            turn_box(d, k + FIELD(BSPLeaf, spectralBox), k + FIELD(BSPLeaf, spectralBox) + 6);
            turn(d, k + LEAF_SPECTRAL);
        }
    }

    turn_light_list(d, ptr(d, FIELD(Level, lightList)));
    turn_light_list(d, ptr(d, FIELD(Level, spectrallightList)));

    for (i = 0; (i < g32(d, L_SOUNDS)) && !d->bad; i++)
    {
        turn(d, ptr(d, L_SOUND_LIST) + i * SFXMKR_SIZE + SFXMKR_PLACE);
    }

    return NULL;
}
