/*
 * -uncut: the Stone Forge in Dumah's area. The February 16 prototype has it in nightb7,
 * a room of its own beside nightb5. The disc has the hall nightb10 there. This file puts
 * nightb7 in its place:
 *
 *  - nightb5's trigger for nightb7 is still on the disc, without a room behind it. It gets
 *    one again, and the one for nightb10 loses its own.
 *  - nightb7's end at nightb5 was open beside the arch. It gets walls there, and its floor
 *    meets nightb5's.
 *  - The column of light is in front of the walls behind it. In the prototype they hid
 *    parts of it.
 *  - The room has nightb5's fog, so one sees the forge from its doorway.
 *  - Raziel stands nearer to the raised stone than in the prototype, and his blade goes
 *    into it. The scene starts as the other forges' do (fit_forge_scene). It gives the
 *    Stone Reaver (uncut_content.c).
 *  - The energy recharger of nightb10 comes along. uncut_oracle_route.c brings its two ronins.
 *  - The forge's source of the element (mstone) is there too (uncut_reaver.c).
 *  - The room has the forge's music (uncut_forge_music.c).
 *
 * Called from uncut_oracle_route.c, which has the pictures: those of nightb10.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_forges.h"
#include "uncut_routes.h"
#include "uncut_script.h"

#define FIRST_ID        7774    /* UniqueIDs: nobody can kill these objects */
#define ABILITY         14      /* the Stone Reaver's */
#define PASS_THROUGH    0x2000  /* TextureFT3.attr: only the light's faces have it here */

/* --- the doorway --- */

enum { DOORWAY = 41, NIGHTB5_DOORWAY = 40, NIGHTB10_DOORWAY = 97 };

#define LIGHT_REACH     400     /* so far into the room nightb5's light goes */

static int open_doorway(Drm *d, Drm *nightb5)
{
    static const short corner[3] = { 15244, -3360, -2656 };

    return number_trigger(nightb5, corner, NIGHTB5_DOORWAY) && close_doorway(nightb5, NIGHTB10_DOORWAY) &&
        link_doorway(nightb5, NIGHTB5_DOORWAY, "nightb7", DOORWAY) && link_doorway(d, DOORWAY, "nightb5", NIGHTB5_DOORWAY);
}

/* The arch of nightb5 goes from -1233 to 687, up to 1174 and then inwards. The room's end wall starts at 1279,
 * and its floor is over nightb5's, which is at -106. No corner is on one of the trigger's, which have no light
 * (add_quads). */
static int close_end(Drm *d)
{
#define END_WALL(y, z)  { -3232, y, z }
#define STONE           128, 64         /* the wall's picture */
    static const CornerMove floor[] = { { { -3220, -776, -83 }, { -12, 0, -23 } }, { { -3220, -224, -83 }, { -12, 0, -23 } }, { { -3220, 326, -83 }, { -12, 0, -23 } } };
    static const short corner[][3] =
    {
        END_WALL(-1497, 1279), END_WALL(-1180, 1279), END_WALL(-1233, 1174), END_WALL(-1497, 560), END_WALL(-1232, 560), END_WALL(-1497, -106),
        END_WALL(-1232, -106), END_WALL(-1232, -40), END_WALL(-776, -106),
        { -3235, 1057, 1279 }, END_WALL(634, 1279), END_WALL(687, 1174), END_WALL(1057, 560), END_WALL(687, 560), END_WALL(1057, -106),
        END_WALL(687, -106), END_WALL(687, -54), END_WALL(326, -106)
    };
    static const Quad quad[] =
    {
        { { 5, 6, 4, 3 }, STONE }, { { 3, 4, 2, 0 }, STONE }, { { 2, 1, 0, 0 }, STONE },
        { { 15, 14, 12, 13 }, STONE }, { { 13, 12, 9, 11 }, STONE }, { { 11, 9, 10, 10 }, STONE },
        { { 8, 6, 7, 7 }, STONE }, { { 15, 17, 16, 16 }, STONE }       /* the floor's edge, seen from nightb5 */
    };

    return move_corners(d, 0, floor, COUNT(floor), 0) && add_quads(d, corner, COUNT(corner), quad, COUNT(quad));
#undef STONE
#undef END_WALL
}

/* --- the light --- */

/* TFace.sortPush of the light's parts (push_faces): in front of the walls behind it, and its top also in
 * front of the ceiling. The scene's camera is near the lower parts, which would vanish with that of the top. */
#define LIGHT_PUSH      -12
#define TOP_PUSH        -40

static int is_light(Drm *d, long face)
{
    return (g16(d, face + F_ENTRY) != -1) && (g16(d, ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF) + TEX_FLAGS) & PASS_THROUGH);
}

static int is_no_light(Drm *d, long face)
{
    return !is_light(d, face);
}

/* The game cuts a triangle that goes past the camera. One from the floor to the
 * ceiling is too long for that, and leaves bright splinters. So the light is in parts, one
 * above the other. Each part gets its share of the shape, the picture and the light. */
#define LIGHT_PARTS     4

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

#define LIGHT_MIDDLE    2600    /* between the corners of its foot and those of its top */

/* how far apart two corners are on the ground, squared */
static long apart(Drm *d, long one, long two)
{
    const long vertices = ptr(d, T(d) + T_VERTICES);
    const long x = g16(d, vertices + one * VERTEX_SIZE) - g16(d, vertices + two * VERTEX_SIZE);
    const long y = g16(d, vertices + one * VERTEX_SIZE + 2) - g16(d, vertices + two * VERTEX_SIZE + 2);

    return x * x + y * y;
}

/* An edge from the foot to the top is upright when no corner of the top is nearer. The others are slanted */
static int is_upright(Drm *d, long low, long high)
{
    const long vertices = ptr(d, T(d) + T_VERTICES), reach = apart(d, low, high);
    long face = ptr(d, T(d) + T_FACES), i;
    int k;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++, face += FACE_SIZE)
    {
        for (k = 0; (k < 3) && is_light(d, face); k++)
        {
            const long corner = g16(d, face + k * 2) & 0xFFFF;

            if ((g16(d, vertices + corner * VERTEX_SIZE + 4) > LIGHT_MIDDLE) && (apart(d, low, corner) < reach))
            {
                return 0;
            }
        }
    }

    return 1;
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
            const int foot = k / 3, top = k % 3;
            const long low = g16(d, face + foot * 2) & 0xFFFF, high = g16(d, face + top * 2) & 0xFFFF;
            int upright;

            if ((g16(whole, vertices + low * VERTEX_SIZE + 4) > LIGHT_MIDDLE) || (g16(whole, vertices + high * VERTEX_SIZE + 4) <= LIGHT_MIDDLE))
            {
                continue;
            }

            upright = is_upright(whole, low, high);

            for (n = 0; n < 2; n++)
            {
                const int corner = (n == 0) ? foot : top;

                d->body[entry + corner * 4 + 1] = (unsigned char)between(whole->body[entry + foot * 4 + 1], whole->body[entry + top * 4 + 1], part + n);

                if (upright)
                {
                    put_between(d, (n == 0) ? low : high, whole, low, high, part + n);
                }
            }
        }
    }
}

/* The light's foot goes into the step, so its edge does not show */
#define FOOT            -10

/* `light` is a copy of the room, and only its light stays */
static int fit_light(Drm *d, Drm *light)
{
    static const short all[3] = { 0 }, low[3] = { -0x8000, -0x8000, -0x8000 }, high[3] = { 0x7FFF, 0x7FFF, 0x7FFF };
    static const int same[3] = { 0 };
    long v = ptr(light, T(light) + T_VERTICES) + 4, i;
    Drm whole;
    int part, done = (drop_some(d, low, high, is_light) > 0) && (ptr(light, T(light) + T_MORPHCOLOR) != 0);

    sort_in_place(d);
    drop_some(light, low, high, is_no_light);

    for (i = 0; (i < g32(light, T(light) + T_NUMVERTICES)) && !light->bad; i++, v += VERTEX_SIZE)
    {
        if (g16(light, v) < 75)
        {
            p16(light, v, FOOT);
        }
    }

    whole = *light;
    whole.body = (unsigned char *)malloc((size_t)light->size);

    if ((whole.body == NULL) || light->bad)
    {
        free(whole.body);

        return 0;
    }

    memcpy(whole.body, light->body, (size_t)light->size);

    for (part = 0; (part < LIGHT_PARTS) && done; part++)
    {
        cut_light(light, &whole, part);
        push_faces(light, 0, NULL, (part < LIGHT_PARTS - 1) ? LIGHT_PUSH : TOP_PUSH);
        done = !whole.bad && take_group(d, light, 0, all, all, same);
    }

    free(whole.body);

    return done;
}

/* --- the contents --- */

/* The point of his blade is 488 before him in the scene, and the raised stone starts at 3178 */
static const short nearer[3] = { 230, 0, 0 };

static int place_scene(Drm *d)
{
    long marker = find_intro(d, "marker", 1);

    if (marker == 0)
    {
        return 0;
    }

    p16(d, marker + I_PLACE, g16(d, marker + I_PLACE) + nearer[0]);

    return move_path(d, "campath", 1, nearer) && move_path(d, "campath", 2, nearer) && fit_forge_scene(d, ABILITY) && fit_forge_press(d);
}

static int take_contents(Drm *d, Drm *hall)
{
    static const ObjectCopy recharger = { "eaggotr", 1, 0, 0, { 1500, 760, -28 } };
    static const char *const names[] = { "hostfor", "mstone", "eaggotr" };

    name_objects(d, names, COUNT(names));

    return copy_objects(d, hall, &recharger, 1, NULL);
}

int stone_forge(Drm *d, Drm *light, Drm *nightb5, Drm *hall)
{
    const long old = g32(d, L_UNIT_ID), unit = hash_unit("nightb7");
    int others;

    p32(d, L_UNIT_ID, unit);
    p32(d, L_UNIT_FLAGS, FLAG_FORGE | FLAG_SUSPENSE);
    take_fog(d, nightb5);

    return (move_event_objects(d, ANY, old, unit, &others) > 0) && renumber_intros(d, FIRST_ID) && place_scene(d) && take_contents(d, hall) &&
        fit_light(d, light) && close_end(d) && open_doorway(d, nightb5) && join_light(d, DOORWAY, nightb5, NIGHTB5_DOORWAY, LIGHT_REACH);
}
