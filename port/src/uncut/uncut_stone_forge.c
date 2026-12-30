/*
 * -uncut: the Stone Forge in Dumah's area. The February 16 prototype had it in
 * nightb7, a room of its own beside nightb5. The disc has a hall there, nightb10.
 * This file puts the forge's altar into that hall:
 *
 *  - The altar stands at the far end of the hall, in front of the energy recharger. It
 *    is a round step with a raised stone and a column of light. A wall was behind it,
 *    so its back is a copy of its front. The column goes up to the hall's ceiling.
 *  - The hall's floor ends at the step.
 *  - The scene starts as the other forges' do (fit_forge_scene). It gives the Stone
 *    Reaver (uncut_content.c).
 *  - The forge's source of the element (mstone) is there too (uncut_reaver.c).
 *  - The hall has the forge's music (uncut_forge_music.c).
 *
 * Called from uncut_oracle_route.c, which has the pictures.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_forges.h"
#include "uncut_routes.h"
#include "uncut_script.h"

#define FIRST_ID        6670    /* UniqueIDs: nobody can kill these objects */
#define ABILITY         14      /* the Stone Reaver's */
#define PASS_THROUGH    0x2000  /* TextureFT3.attr: only the light's faces have it here */

/* nightb7's floor is at 0. Its place in the hall: the altar's middle is on the hall's axis. */
#define FLOOR           -2240
#define CEILING         2240
static const int altar_shift[3] = { 240, 225, FLOOR };
static const int back_shift[3] = { 6598, -225, FLOOR };     /* after half a turn, the back meets the front corner on corner */

/* --- the shape --- */

static const short step_low[3] = { 2280, -1095, -10 }, step_high[3] = { 3205, 645, 170 };
static const short stone_low[3] = { 3178, -960, 155 }, stone_high[3] = { 3895, 510, 355 };
static const short top_low[3] = { 2280, -1095, 161 }, top_high[3] = { 3205, 645, 161 };

/* TFace.sortPush: the game draws a face behind all that is nearer than its farthest
 * corner. Each step moves that by 16. The hall's arch is nearer to the light than
 * nightb7's walls were, and would hide parts of it. */
#define LIGHT_PUSH      -40

enum { STEP = 1, TREAD = 2, STONE = 4, LIGHT = 8 };

static int is_light(Drm *d, long face)
{
    return (g16(d, face + F_ENTRY) != -1) && (g16(d, ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF) + TEX_FLAGS) & PASS_THROUGH);
}

/* only the parts `keep` stay in the room */
static void keep_altar(Drm *d, int keep)
{
    long tree = find_tree(d, 0), leaf = ptr(d, tree + TREE_LEAVES), end = ptr(d, tree + TREE_LEAVES_END);
    int i;

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + LEAF_COUNT) - 1; (i >= 0) && !d->bad; i--)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;
            int part = is_light(d, face) ? LIGHT : face_in_box(d, face, top_low, top_high) ? TREAD : face_in_box(d, face, step_low, step_high) ? STEP :
                       face_in_box(d, face, stone_low, stone_high) ? STONE : 0;

            if (part & keep)
            {
                d->body[face + 7] = (unsigned char)((part == LIGHT) ? LIGHT_PUSH : 0);
            }
            else
            {
                drop_face(d, leaf, i);
            }
        }
    }
}

/* The outer edge and the light's foot go under the floor, so no gap shows. The light's top goes to the ceiling. */
static void fit_height(Drm *d)
{
    long v = ptr(d, T(d) + T_VERTICES) + 4, i;

    for (i = 0; (i < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; i++, v += VERTEX_SIZE)
    {
        if (g16(d, v) < 75)
        {
            p16(d, v, -10);
        }
        else if (g16(d, v) > 2600)
        {
            p16(d, v, CEILING - FLOOR);
        }
    }
}

/* The game cuts a triangle that goes past the camera. One from the floor to the hall's
 * ceiling is too long for that, and leaves bright splinters. So the light is in parts, one
 * above the other. Each part gets its share of the shape, the picture and the light. */
#define LIGHT_PARTS     3

static int between(int low, int high, int share)
{
    return low + (high - low) * share / LIGHT_PARTS;
}

/* The corner that is at `low` or at `high` of the whole light goes between the two */
static void put_between(Drm *d, long corner, Drm *whole, long low, long high, int share)
{
    long vertices = ptr(d, T(d) + T_VERTICES);
    int from[6], to[6], k;

    get_light(whole, low, from);
    get_light(whole, high, to);

    for (k = 0; k < 6; k++)
    {
        from[k] = between(from[k], to[k], share);
    }

    put_light(d, corner, from);

    for (k = 0; k < 6; k += 2)
    {
        p16(d, vertices + corner * VERTEX_SIZE + k, between(g16(whole, vertices + low * VERTEX_SIZE + k), g16(whole, vertices + high * VERTEX_SIZE + k), share));
    }
}

/* the light in `d` becomes part `part` of the one in `whole` */
static void cut_light(Drm *d, Drm *whole, int part)
{
    long face = ptr(d, T(d) + T_FACES), vertices = ptr(d, T(d) + T_VERTICES), i;
    int k, n;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++, face += FACE_SIZE)
    {
        long entry = ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF);

        for (k = 0; (k < 9) && is_light(d, face); k++)
        {
            long low = g16(d, face + k / 3 * 2) & 0xFFFF, high = g16(d, face + k % 3 * 2) & 0xFFFF;
            const unsigned char *foot = whole->body + entry + k / 3 * 4, *top = whole->body + entry + k % 3 * 4;

            if ((g16(whole, vertices + low * VERTEX_SIZE + 4) > 2600) || (g16(whole, vertices + high * VERTEX_SIZE + 4) <= 2600))
            {
                continue;
            }

            for (n = 0; n < 2; n++)
            {
                d->body[entry + ((n == 0) ? k / 3 : k % 3) * 4 + 1] = (unsigned char)between(foot[1], top[1], part + n);

                if (foot[0] == top[0])       /* an upright edge */
                {
                    put_between(d, (n == 0) ? low : high, whole, low, high, part + n);
                }
            }
        }
    }
}

/* The step's outline, a little inside it */
static const short outline[][2] = { { 2540, -690 }, { 3419, -854 }, { 4298, -690 }, { 4298, 690 }, { 3419, 854 }, { 2540, 690 } };

static int add_altar(Drm *d, Drm *altar, Drm *back)
{
    static const short all[3] = { 0 };
    Drm whole = *altar;
    int part, done;

    keep_altar(altar, STEP | TREAD | STONE | LIGHT);
    fit_height(altar);
    keep_altar(back, STEP);     /* the raised stone has the tread of the back */
    fit_height(back);
    done = (turn_room(back) == NULL) && (turn_room(back) == NULL) && take_group(d, back, 0, all, all, back_shift) && (ptr(altar, T(altar) + T_MORPHCOLOR) != 0);
    whole.body = (unsigned char *)malloc((size_t)altar->size);

    if ((whole.body == NULL) || altar->bad)
    {
        free(whole.body);

        return 0;
    }

    memcpy(whole.body, altar->body, (size_t)altar->size);

    for (part = 0; (part < LIGHT_PARTS) && done; part++)
    {
        cut_light(altar, &whole, part);
        done = !whole.bad && take_group(d, altar, 0, all, all, altar_shift);
        keep_altar(altar, LIGHT);
    }

    free(whole.body);

    return done && cut_floor(d, altar, outline, COUNT(outline), FLOOR);
}

/* --- the scene --- */

#define MARKER          9       /* the hall has 1 to 8 */

static int add_scene_objects(Drm *d, Drm *altar)
{
    static const ObjectCopy object[] =
    {
        { "marker", 1, MARKER, FIRST_ID }, { "campath", 1, 0, FIRST_ID + 1 }, { "campath", 2, 0, FIRST_ID + 2 }, { "hostfor", 0, 0, FIRST_ID + 3 },
        { "mstone", 0, 0, FIRST_ID + 4 }
    };
    long target = ptr(altar, find_intro(altar, "campath", 2) + I_PATH);

    if (target == 0)
    {
        return 0;
    }

    /* the camera looks at one place, but its path also has sizes, which copy_intro does not take */
    p32(altar, target + FIELD(MultiSpline, scaling), 0);

    if (!copy_objects(d, altar, object, COUNT(object), altar_shift))
    {
        return 0;
    }

    add_object_name(d, "hostfor");
    add_object_name(d, "mstone");

    return !d->bad;
}

/* a new event with the scene's objects. `index` gets their numbers. */
static long add_forge_event(Drm *d, int number, const Part *part, int parts, int *index)
{
    long ev = add_event(d, number);
    int i;

    for (i = 0; i < parts; i++)
    {
        index[i] = event_object(d, ev, part[i].type, (part[i].name == NULL) ? part[i].num : 0, g32(d, L_UNIT_ID),
                                (part[i].name == NULL) ? 0 : FIRST_ID + i);
    }

    return ev;
}

/* Event 1 waits for him at the forge, and event -1 is the scene, which has no condition */
static int add_scenes(Drm *d, Drm *altar)
{
    static const Part part[] =
    {
        { EVENT_ID_INSTANCE, "marker", 1, 0 }, { EVENT_ID_INSTANCE, "campath", 1, 1 }, { EVENT_ID_INSTANCE, "campath", 2, 2 },
        { EVENT_ID_INSTANCE, "hostfor", 0, 3 }, { EVENT_ID_EVENT, NULL, 1, 4 }, { EVENT_ID_EVENT, NULL, -1, 5 }
    };
    int index[COUNT(part)], n = 0, added;
    long ev;
    short *w;

    if (ptr(d, L_EVENTS) != 0)
    {
        return 0;
    }

    ev = add_forge_event(d, -1, part, COUNT(part), index);
    w = disc_words(altar, -1, E_ACTIONS, 0, part, COUNT(part), index, &n);
    added = add_scene(d, ev, NULL, 0, w, n);
    free(w);
    ev = add_forge_event(d, 1, part, COUNT(part), index);

    return added && add_disc_scene(d, ev, altar, 1, 0, part, COUNT(part), index, NULL, 0) && fit_forge_scene(d, ABILITY);
}

int stone_forge(Drm *d, Drm *altar, Drm *back)
{
    p32(d, L_UNIT_FLAGS, g32(d, L_UNIT_FLAGS) | FLAG_FORGE);

    return add_scene_objects(d, altar) && add_scenes(d, altar) && add_altar(d, altar, back);
}
