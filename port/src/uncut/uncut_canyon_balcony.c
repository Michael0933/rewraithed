/*
 * -uncut: the balcony over the snow canyon (mrlock2), and the way to use it. The switch of
 * the Smokestack's door is there, out of Raziel's reach. A Turelim walks beside it, and
 * Raziel possesses him to work it (uncut_possession.c).
 *
 *  - The balcony has a doorway with nothing behind it, in each prototype that has the
 *    balcony. It gets a wall, and the switch is on that wall.
 *  - From the ground the balcony is too far away for the possession bolt. So Raziel can
 *    climb a strip of the rock, up to a ledge that is near enough. The strip shows the
 *    ribbed wall of the Cathedral (cathy52), whose edge is the same dark rock.
 *
 * Called from uncut_smokestack.c.
 */
#include "Libs/SDK.h"

#include "uncut_routes.h"
#include "uncut_script.h"

/* --- the wall in the doorway --- */

/* The corners of the doorway, from the floor up, with one more in the middle of each row */
static const short doorway[][3] =
{
    { -3966, -7893, 2561 }, { -3357, -7893, 2561 }, { -2749, -7893, 2561 }, { -3883, -7846, 3201 }, { -3365, -7846, 3201 }, { -2848, -7846, 3201 },
    { -3792, -7799, 3841 }, { -3358, -7799, 3841 }, { -2925, -7799, 3841 }, { -3716, -7750, 4481 }, { -3357, -7750, 4481 }, { -2999, -7750, 4481 }
};

#define STONE           384, 126, 63    /* the picture of the wall beside it */

static const Quad stones[] =
{
    { { 0, 1, 4, 3 }, STONE }, { { 1, 2, 5, 4 }, STONE }, { { 3, 4, 7, 6 }, STONE },
    { { 4, 5, 8, 7 }, STONE }, { { 6, 7, 10, 9 }, STONE }, { { 7, 8, 11, 10 }, STONE }
};

/* --- the strip of rock --- */

#define STRIP_FACES     36
#define STRIP_TOP       1281    /* the ledge */
#define STRIP_MIDDLE    -16560  /* y: its two columns meet here. Each shows the picture with its rock outside */
#define STEEP           2048    /* a floor has more: he cannot hold on to it */

/* The strip shows the ribs, one picture for each row, and he can climb it. Returns how many faces. */
static int rib_rock(Drm *d, const ImageMove *ribs)
{
    static const short low[3] = { -1650, -17280, -4320 }, high[3] = { -1300, -15920, STRIP_TOP };
    long i;
    int made = 0, c;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int at[3][3], texel[3][2], top;

        if (!is_drawn(d, face) || !face_in_box(d, face, low, high) || (abs(normal_z(d, face)) >= STEEP))
        {
            continue;
        }

        for (c = 0; c < 3; c++)
        {
            face_corner(d, face, c, at[c]);
        }

        top = MAX(at[0][2], MAX(at[1][2], at[2][2]));

        for (c = 0; c < 3; c++)
        {
            texel[c][0] = (abs(at[c][1] - STRIP_MIDDLE) < TILE / 4) ? 63 : 0;
            texel[c][1] = MIN((top - at[c][2]) * 62 / (TILE - 1), 62);
        }

        climb_picture(d, i, ribs, texel);
        made++;
    }

    return made;
}

/* --- the Turelim --- */

#define GUARD_ID        6537    /* UniqueID (lost_levels.c, NEW_UNIQUE_ID) */
#define FIRST_PLACE     7       /* plan markers: ronin 2 has 1 to 6 */
#define PATROL          3       /* a behaviour */

void balcony_guard(Drm *d, long it)
{
    /* The bolt reaches both from where the climb ends: at most 8000, as MATH3D_LengthXYZ counts it */
    static const short place[][3] = { { -2950, -9100, 2561 }, { -1650, -9000, 2561 } };
    const short data[] =
    {
        INI_COMES_BACK, 0, INI_BEHAVIOUR, 1, PATROL, 0, INI_TRIGGERED, 1, PATROL, 0, INI_WALKS, 2, FIRST_PLACE, 0, FIRST_PLACE + 1, 0,
        INI_VALID_UNITS, 1, (short)hash_unit("mrlock2"), -1, 0, 0      /* a long: the number is negative */
    };
    int i;

    put_intro(d, it, "morlock", 1, GUARD_ID, place[1]);
    p16(d, it + I_TURN, 3072);
    put_data(d, it, data, COUNT(data));

    for (i = 0; i < COUNT(place); i++)
    {
        add_plan_marker(d, place[i], FIRST_PLACE + i);
    }
}

int canyon_balcony(Drm *d, const ImageMove *ribs)
{
    return add_quads(d, doorway, COUNT(doorway), stones, COUNT(stones)) && (rib_rock(d, ribs) == STRIP_FACES) && !d->bad;
}
