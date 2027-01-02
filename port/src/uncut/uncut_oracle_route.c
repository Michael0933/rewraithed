/*
 * -uncut: the Oracle's Cave opens from Dumah's area, as in the April
 * prototype. Its rooms adda1 and adda2 are between them, in the place of the
 * retail game's dead end nightb11. This file writes into copies of the rooms:
 *
 *  - nightb5's far doorway leads to adda1, which leads to oracle2 and adda2.
 *    adda1's entrance is wider than the doorway, so a wall goes around it. It ends at the
 *    arch of nightb5's tunnel.
 *    The corners of oracle2's doorway go to those of adda1's.
 *  - nightb11's two monsters are in adda1. nightb5 shuts its gate behind
 *    Raziel and opens it when they are dead (event 4).
 *  - nightb11's health upgrade is on adda2's altar, with its scene.
 *  - No build has light in adda2. It goes from that of adda1's doorway to the mean of
 *    adda1: this port's choice.
 *  - The Stone Forge is in nightb7, beside nightb5, in the place of nightb10 (uncut_stone_forge.c).
 *  - The textures that each room shows of the others (uncut_textures.c).
 *
 * Called from uncut_routes.c.
 */
#include "uncut_routes.h"
#include "uncut_script.h"

enum { NIGHTB5, ADDA1, ADDA2, ORACLE2, ORACLE3, ORACLE23, NIGHTB4, NIGHTB7, NIGHTB10, NIGHTB11, FORGE_LIGHT, FILES };

#define START_ID        6529    /* UniqueID (lost_levels.c, NEW_UNIQUE_ID) */

/* nightb5 is at this place from adda1, and adda1 from oracle2 */
static const short nightb5_shift[3] = { -4732, -19115, 4416 };
static const short adda1_shift[3] = { -7823, -23822, -6940 };

/* --- adda1's entrance --- */

/* adda1's opening is six tiles wide and high, nightb5's doorway four */
static const Wall frame = { { -1968, -11276, 1760 }, 6, 6, 4, 4 };
static const short frame_like[3] = { -1968, -11276, 3680 };

/* The wall's opening is square, and this fills it up to the arch. Call it before fit_doorway: the doorway's corners have no
 * light and no draw command, and add_quads would take them. 1, or 0 for a room without the wall. */
static int close_arch(Drm *d)
{
#define FRONT(x, z)     { x, -11276, z }
#define STONE           336, 64         /* the wall's picture */
    /* a corner of the wall, then the one of the arch beside it: add_quads takes its light from the one before it */
    static const short corner[][3] =
    {
        FRONT(-1328, 1760), FRONT(-1008, 1760), FRONT(-1328, 2400), FRONT(-1008, 2400),
        FRONT(-1328, 3040), FRONT(-1008, 3040), FRONT(-1328, 3680), FRONT(-688, 3680),
        FRONT(1232, 1760), FRONT(911, 1760), FRONT(1232, 2400), FRONT(911, 2400),
        FRONT(1232, 3040), FRONT(911, 3040), FRONT(1232, 3680), FRONT(591, 3680),
        FRONT(-1328, 4320), FRONT(-688, 4320), FRONT(-48, 4320), FRONT(-49, 4000), FRONT(592, 4320), FRONT(1232, 4320)
    };
    static const Quad quad[] =
    {
        { { 1, 0, 2, 3 }, STONE }, { { 3, 2, 4, 5 }, STONE }, { { 5, 4, 6, 7 }, STONE },
        { { 7, 6, 16, 17 }, STONE }, { { 19, 7, 17, 18 }, STONE },
        { { 8, 9, 11, 10 }, STONE }, { { 10, 11, 13, 12 }, STONE }, { { 12, 13, 15, 14 }, STONE },
        { { 14, 15, 20, 21 }, STONE }, { { 15, 19, 18, 20 }, STONE }
    };

    return add_quads(d, corner, COUNT(corner), quad, COUNT(quad));
#undef STONE
#undef FRONT
}

/* --- the monsters --- */

/* those of nightb11 in adda1, and those of nightb10 in nightb7 */
static const ObjectCopy ronins[] = { { "ronin", 1, 0, 0, { 300, -850, -70 } }, { "ronin", 2, 0, 0, { 300, 500, -60 } } };
static const ObjectCopy monsters[] = { { "morlock", 1, 0, 0, { 2900, -6443, 2580 } }, { "morlock", 2, 0, 0, { -1000, -6443, 2610 } } };

#define GUARDS          2

/* Two monsters go from the disc's room `from` to the room `to`. nightb5's gate waits for them, and names their room. */
static int move_guards(Drm *d, const char *to, Drm *disc, const char *from, const ObjectCopy guard[GUARDS], Drm *gate)
{
    long it = g32(d, T(d) + T_NUMINTROS) * INTRO_SIZE, data;
    int i, n = 0, others;

    if (!copy_objects(d, disc, guard, GUARDS, NULL))
    {
        return 0;
    }

    it += ptr(d, T(d) + T_INTROS);

    for (i = 0; i < GUARDS; i++, it += INTRO_SIZE)
    {
        for (data = ptr(d, it + I_DATA); (data != 0) && (g16(d, data) != 0) && !d->bad; data += 4 + g16(d, data + 2) * 4)
        {
            if ((g16(d, data) == INI_VALID_UNITS) && (g32(d, data + 4) == hash_unit(from)))
            {
                p32(d, data + 4, hash_unit(to));
                n++;
            }
        }
    }

    add_object_name(d, guard[0].name);

    return (n == GUARDS) && (move_event_objects(gate, EVENT_ID_INSTANCE, hash_unit(from), hash_unit(to), &others) == GUARDS);
}

static int move_monsters(Drm *d, Drm *from, Drm *gate)
{
    int i, k;

    if (!move_guards(d, "adda1", from, "nightb11", monsters, gate))
    {
        return 0;
    }

    /* both jump at Raziel when he is near the place 1 */
    for (i = 0; i < g32(from, L_PLAN_MARKERS); i++)
    {
        long marker = ptr(from, L_MARKER_LIST) + i * 8, intro = find_intro(from, "morlock", 1);
        short at[3];

        for (k = 0; k < 3; k++)
        {
            at[k] = (short)(g16(from, marker + k * 2) - g16(from, intro + I_PLACE + k * 2) + monsters[0].at[k]);
        }

        if (g16(from, marker + 6) == 1)
        {
            add_plan_marker(d, at, 1);
        }
    }

    return !d->bad && !from->bad;
}

/* --- the health upgrade --- */

#define ALTAR           { -13565, -1918, 4371 }
#define ALTAR_FLOOR     4091    /* where he stands */

static int move_upgrade(Drm *d, Drm *from)
{
    Turn turn = { { 0, 0, 0 }, ALTAR, 1024 };    /* nightb11 goes to +y, adda2 to -x */
    long it = g32(d, T(d) + T_NUMINTROS) * INTRO_SIZE, ev, upgrade = find_intro(from, "healthu", 1);
    int index[UPGRADE_PARTS], i;

    if ((upgrade == 0) || (ptr(d, L_EVENTS) != 0))
    {
        return 0;
    }

    read_place(from, upgrade + I_PLACE, turn.from);
    ev = add_event(d, 1);
    it += grow_intros(d, UPGRADE_INTROS);

    for (i = 0; i < UPGRADE_INTROS; i++, it += INTRO_SIZE)
    {
        long intro = find_intro(from, upgrade_part[i].name, upgrade_part[i].num);

        if ((intro == 0) || !copy_intro(d, it, from, intro, &turn))
        {
            return 0;
        }

        if (i == UPGRADE_STAND)
        {
            p16(d, it + I_PLACE + 4, ALTAR_FLOOR);
        }

        index[i] = event_object(d, ev, EVENT_ID_INSTANCE, 0, hash_unit("adda2"), g32(d, it + I_ID));
    }

    index[UPGRADE_SEEN] = event_object(d, ev, EVENT_ID_EVENT, 1, hash_unit("under2"), 0);

    return add_disc_scene(d, ev, from, 1, 0, upgrade_part, UPGRADE_PARTS, index, NULL, 0);
}

/* --- textures --- */

#define N5              (1 << NIGHTB5)
#define A1              (1 << ADDA1)
#define A2              (1 << ADDA2)
#define O2              (1 << ORACLE2)
#define O3              (1 << ORACLE3)
#define O23             (1 << ORACLE23)
#define N4              (1 << NIGHTB4)
#define N7              (1 << NIGHTB7)
#define FORGE           (N7 | (1 << FORGE_LIGHT))

/* The images that show through the doorways of the way. adda1's block has room
 * for all of them. In those of nightb5 and oracle2, what shows in less than one
 * of 2,000 sight lines stays out. Images that look the same share a place, and
 * those of 64 lines lose one.
 *
 * nightb7 shows the pictures of nightb10 (this port's choice): its block starts as that
 * room's, and only the light keeps its own. nightb5's block has them on the disc. */
static const ImageMove moves[] =
{
    { 112, 128, 64, 64, 0, 432, 226, 80, 4, 16, 0, N5 | A1 | N4 | N7, N5, 63 },
    { 112, 192, 64, 64, 0, 432, 222, 352, 4, 16, 1, N5 | A1 | N4 | N7, N5, 63 },
    { 128, 192, 64, 64, 0, 432, 229, 0, 67, 32, 129, N5 | N4 | N7, N5, 63 },
    { 168, 0, 64, 64, 0, 432, 230, 16, 193, 48, 0, N5 | N4 | N7, N5, 63 },
    { 192, 0, 64, 64, 0, 432, 212, 240, 4, 48, 1, N5 | N4 | N7, N5, 63 },
    { 192, 64, 64, 64, 0, 432, 211, 368, 130, 16, 2, N5 | A1 | N4 | N7, N5, 63 },
    { 192, 128, 64, 64, 0, 432, 210, 464, 128, 16, 3, N5 | A1 | N4 | N7, N5, 63 },
    { 224, 192, 64, 64, 0, 432, 251, 336, 3, 32, 0, N5 | A1 | N4 | N7, N5, 63 },
    { 232, 0, 64, 64, 0, 432, 254, 64, 4, 48, 2, N5 | N4 | N7, N5, 63 },
    { 232, 64, 64, 64, 0, 432, 253, 368, 4, 32, 1, N5 | A1 | N4 | N7, N5, 63 },
    { 232, 128, 64, 64, 0, 432, 252, 480, 63, 0, 0, N5 | A1 | A2 | N4 | N7, N5, 63 },
    { 240, 192, 32, 64, 0, 432, 223, 304, 130, 96, 3, N5 | A1 | N4 | N7, N5, 63 },
    { 248, 0, 32, 64, 0, 432, 224, 16, 4, 112, 128, N5 | A1 | N4 | N7, N5, 63 },
    { 248, 64, 32, 64, 0, 432, 225, 112, 130, 112, 129, N5 | A1 | N4 | N7, N5, 63 },
    { 256, 0, 64, 64, 0, 432, 250, 384, 129, 192, 0, N5 | A1 | N4 | N7, N5, 63 },
    { 256, 64, 64, 64, 0, 432, 249, 480, 0, 192, 1, N5 | A1 | N4 | N7, N5, 63 },
    { 256, 128, 64, 64, 0, 432, 248, 272, 193, 48, 3, N5 | N4 | N7, N5, 63 },
    { 256, 192, 64, 64, 0, 432, 247, 192, 129, 192, 2, N5 | A1 | N4 | N7, N5, 63 },
    { 272, 0, 64, 64, 0, 432, 231, 112, 193, 64, 0, N5 | N4 | N7, N5, 63 },
    { 272, 128, 64, 64, 0, 432, 228, 256, 193, 64, 1, N5 | N4 | N7, N5, 63 },
    { 272, 192, 64, 64, 0, 432, 227, 352, 193, 224, 192, N5 | A1 | N4 | N7, N5, 63 },
    { 288, 0, 64, 64, 0, 432, 205, 400, 66, 64, 2, N5 | N4 | N7, N5, 63 },
    { 288, 64, 64, 64, 0, 432, 204, 192, 66, 240, 2, N5 | A1 | N4 | N7, N5, 63 },
    { 288, 128, 64, 64, 0, 432, 203, 64, 193, 64, 3, N5 | N4 | N7, N5, 63 },
    { 288, 192, 64, 64, 0, 432, 202, 352, 130, 80, 0, N5 | N4 | N7, N5, 63 },
    { 304, 64, 64, 64, 0, 432, 215, 32, 193, 80, 1, N5 | N4 | N7, N5, 63 },
    { 304, 128, 64, 64, 0, 432, 214, 80, 193, 80, 2, N5 | N4 | N7, N5, 63 },
    { 304, 192, 64, 64, 0, 432, 213, 384, 0, 80, 3, N5 | N4 | N7, N5, 63 },
    { 320, 0, 64, 64, 0, 432, 209, 416, 63, 96, 1, N5 | N4 | N7, N5, 63 },
    { 320, 64, 64, 64, 0, 432, 208, 368, 67, 96, 2, N5 | N4 | N7, N5, 63 },
    { 320, 128, 64, 64, 0, 432, 207, 288, 193, 160, 63, N5 | N4 | N7, N5, 63 },
    { 320, 192, 64, 64, 0, 432, 206, 432, 66, 336, 197, N5 | N4 | N7, N5, 63 },
    { 336, 0, 64, 64, 0, 432, 218, 272, 1, 336, 198, N5 | N4 | N7, N5, 63 },
    { 336, 64, 64, 64, 0, 432, 217, 192, 3, 336, 199, N5 | N4 | N7, N5, 63 },
    { 336, 128, 64, 64, 0, 432, 216, 448, 65, 0, 1, N5 | A1 | A2 | N4 | N7, N5, 63 },
    { 352, 0, 64, 64, 0, 336, 255, 480, 126, 336, 200, N5 | N4 | N7, N5, 63 },
    { 352, 64, 64, 64, 0, 336, 254, 304, 67, 288, 0, N5 | A1 | N4 | N7, N5, 63 },
    { 352, 128, 64, 64, 0, 336, 253, 16, 130, 288, 2, N5 | A1 | N4 | N7, N5, 63 },
    { 352, 192, 64, 64, 0, 336, 252, 0, 193, 0, 2, N5 | A1 | A2 | N4 | N7, N5, 63 },
    { 368, 0, 64, 64, 0, 336, 251, 336, 66, 0, 3, N5 | A1 | A2 | N4 | N7, N5, 63 },
    { 368, 64, 64, 64, 0, 336, 250, 464, 193, 304, 64, N5 | A1 | N4 | N7, N5, 63 },
    { 368, 128, 64, 64, 0, 336, 249, 400, 129, 304, 65, N5 | A1 | N4 | N7, N5, 63 },
    { 368, 192, 64, 64, 0, 432, 243, 96, 67, 304, 66, N5 | A1 | N4 | N7, N5, 63 },
    { 384, 0, 64, 64, 0, 432, 242, 432, 0, 320, 0, N5 | A1 | N4 | N7, N5, 63 },
    { 400, 0, 64, 64, 0, 432, 201, 32, 65, 320, 1, N5 | A1 | N4 | N7, N5, 63 },
    { 400, 64, 64, 64, 0, 432, 198, 384, 66, 336, 201, N5 | N4 | N7, N5, 63 },
    { 400, 128, 64, 64, 0, 432, 195, 336, 129, 336, 202, N5 | N4 | N7, N5, 63 },
    { 416, 0, 64, 64, 0, 432, 200, 48, 193, 336, 203, N5 | N4 | N7, N5, 63 },
    { 416, 64, 64, 64, 0, 432, 197, 320, 4, 336, 204, N5 | N4 | N7, N5, 63 },
    { 416, 128, 64, 64, 0, 432, 194, 416, 129, 336, 205, N5 | N4 | N7, N5, 63 },
    { 432, 0, 64, 64, 0, 432, 199, 432, 129, 336, 206, N5 | N4 | N7, N5, 63 },
    { 432, 64, 64, 64, 0, 432, 196, 256, 4, 32, 128, N5 | A1 | A2 | O2 | N4 | N7, N5, 63 },
    { 432, 128, 64, 64, 0, 432, 255, 0, 130, 336, 207, N5 | N4 | N7, N5, 63 },
    { 448, 0, 64, 64, 0, 432, 241, 368, 193, 320, 2, N5 | A1 | N4 | N7, N5, 63 },
    { 448, 64, 64, 64, 0, 432, 240, 80, 67, 320, 3, N5 | A1 | N4 | N7, N5, 63 },
    { 496, 64, 64, 64, 0, 432, 221, 96, 4, 336, 0, N5 | A1 | N4 | N7, N5, 63 },
    { 496, 128, 64, 64, 0, 432, 220, 32, 2, 336, 1, N5 | A1 | N4 | N7, N5, 63 },
    { 496, 192, 64, 64, 0, 432, 219, 176, 1, 336, 208, N5 | N4 | N7, N5, 63 },
    { 64, 0, 64, 64, 0, 384, 245, 0, 193, 0, 2, N5 | A1 | A2 | N4 | N7, A1, 63 },
    { 96, 192, 64, 64, 0, 384, 246, 336, 66, 0, 3, N5 | A1 | A2 | N4 | N7, A1, 63 },
    { 208, 0, 64, 64, 0, 384, 240, 416, 126, 192, 3, A1 | A2, A1, 63 },
    { 208, 64, 64, 64, 0, 384, 239, 416, 193, 208, 0, A1 | A2, A1, 63 },
    { 208, 192, 64, 64, 0, 384, 247, 448, 65, 0, 1, N5 | A1 | A2 | N4 | N7, A1, 63 },
    { 224, 0, 64, 64, 0, 384, 248, 112, 193, 208, 1, A1 | A2, A1 | A2, 63 },
    { 224, 128, 64, 64, 0, 384, 242, 240, 130, 96, 0, N5 | A1 | A2 | O2, A1, 63 },
    { 224, 192, 64, 64, 0, 384, 241, 432, 126, 208, 2, A1 | A2, A1, 63 },
    { 240, 0, 64, 64, 0, 384, 133, 0, 4, 160, 3, N5 | A1 | A2, A1, 63 },
    { 240, 64, 64, 64, 0, 384, 132, 80, 130, 336, 2, N5 | A1 | A2, A1, 63 },
    { 240, 128, 64, 64, 0, 384, 131, 240, 67, 128, 192, N5 | A1 | A2 | O2, A1, 63 },
    { 240, 192, 64, 64, 0, 384, 130, 400, 1, 160, 0, N5 | A1 | A2 | O2, A1, 63 },
    { 256, 0, 64, 64, 0, 384, 129, 96, 130, 176, 0, N5 | A1 | A2 | O2, A1, 63 },
    { 256, 64, 64, 64, 0, 384, 128, 496, 67, 240, 0, N5 | A1 | A2 | O2, A1, 63 },
    { 256, 128, 64, 64, 0, 384, 163, 144, 4, 176, 1, A1 | A2 | O2, A1, 63 },
    { 256, 192, 64, 64, 0, 384, 162, 304, 193, 336, 255, N5 | A1 | A2, A1, 63 },
    { 272, 64, 64, 64, 0, 384, 233, 224, 193, 352, 0, N5 | A1 | A2, A1, 63 },
    { 272, 128, 64, 64, 0, 384, 232, 16, 67, 352, 1, N5 | A1 | A2, A1, 63 },
    { 272, 192, 64, 64, 0, 384, 231, 320, 130, 352, 2, N5 | A1 | A2, A1, 63 },
    { 288, 0, 64, 64, 0, 384, 161, 48, 4, 240, 1, N5 | A1 | A2 | O2, A1, 63 },
    { 288, 64, 64, 64, 0, 384, 160, 240, 4, 176, 2, A1 | A2 | O2, A1, 63 },
    { 288, 128, 64, 64, 0, 384, 159, 256, 130, 240, 3, N5 | A1 | A2 | O2, A1, 63 },
    { 288, 192, 64, 64, 0, 384, 158, 288, 193, 176, 3, A1 | A2 | O2, A1, 63 },
    { 304, 0, 64, 64, 0, 384, 157, 240, 193, 256, 0, N5 | A1 | A2 | O2, A1, 63 },
    { 304, 64, 64, 64, 0, 384, 156, 48, 130, 256, 1, N5 | A1 | A2 | O2, A1, 63 },
    { 304, 128, 64, 64, 0, 384, 155, 480, 193, 256, 2, N5 | A1 | A2 | O2, A1, 63 },
    { 304, 192, 64, 64, 0, 384, 154, 64, 130, 256, 3, N5 | A1 | A2 | O2, A1, 63 },
    { 320, 0, 64, 64, 0, 384, 153, 256, 67, 272, 0, N5 | A1 | A2 | O2, A1, 63 },
    { 320, 64, 64, 64, 0, 384, 167, 288, 4, 272, 128, N5 | A1 | A2 | O2, A1, 63 },
    { 320, 128, 64, 64, 0, 384, 166, 96, 193, 272, 129, N5 | A1 | A2 | O2, A1, 63 },
    { 320, 192, 64, 64, 0, 384, 165, 256, 4, 32, 128, N5 | A1 | A2 | O2 | N4 | N7, A1, 63 },
    { 336, 64, 64, 64, 0, 384, 244, 480, 63, 0, 0, N5 | A1 | A2 | N4 | N7, A1, 63 },
    { 336, 128, 64, 64, 0, 384, 243, 0, 67, 208, 3, A1 | A2, A1, 63 },
    { 352, 0, 64, 64, 0, 384, 141, 448, 2, 352, 3, N5 | A1 | A2, A1, 63 },
    { 352, 64, 64, 64, 0, 384, 140, 496, 193, 288, 1, N5 | A1 | A2 | O2, A1, 63 },
    { 352, 128, 64, 64, 0, 384, 139, 352, 67, 368, 0, N5 | A1 | A2, A1, 63 },
    { 352, 192, 64, 64, 0, 384, 138, 384, 193, 288, 3, N5 | A1 | A2 | O2, A1, 63 },
    { 368, 0, 64, 64, 0, 384, 137, 496, 4, 384, 64, N5 | A1 | A2 | O2, A1, 63 },
    { 368, 64, 64, 64, 0, 384, 136, 288, 130, 384, 192, N5 | A1 | A2 | O2, A1, 63 },
    { 368, 128, 64, 64, 0, 384, 135, 496, 130, 400, 0, N5 | A1 | A2 | O2, A1, 63 },
    { 368, 192, 64, 64, 0, 384, 134, 320, 193, 368, 1, N5 | A1 | A2, A1, 63 },
    { 384, 0, 64, 64, 0, 384, 238, 352, 130, 224, 0, A1 | A2, A1, 63 },
    { 384, 64, 64, 64, 0, 384, 237, 368, 67, 224, 1, A1 | A2, A1, 63 },
    { 400, 0, 64, 64, 0, 384, 236, 448, 193, 224, 2, A1 | A2, A1, 63 },
    { 400, 64, 64, 64, 0, 384, 235, 336, 129, 272, 1, A1 | A2, A1, 63 },
    { 400, 128, 64, 64, 0, 384, 234, 432, 193, 304, 0, A1 | A2, A1, 63 },
    { 416, 0, 64, 64, 0, 384, 230, 416, 0, 368, 2, N5 | A1 | A2, A1, 63 },
    { 416, 64, 64, 64, 0, 384, 229, 48, 67, 480, 192, N5 | A1 | A2 | O2, A1, 63 },
    { 416, 128, 64, 64, 0, 384, 228, 64, 67, 496, 0, N5 | A1 | A2 | O2, A1, 63 },
    { 416, 192, 64, 64, 0, 384, 142, 320, 67, 368, 3, N5 | A1 | A2, A1, 63 },
    { 448, 0, 64, 64, 0, 384, 174, 32, 130, 496, 1, N5 | A1 | A2 | O2, A1, 63 },
    { 448, 64, 64, 64, 0, 384, 173, 128, 193, 496, 2, N5 | A1 | A2 | O2, A1, 63 },
    { 448, 128, 64, 64, 0, 384, 170, 288, 67, 496, 3, N5 | A1 | A2 | O2, A1, 63 },
    { 448, 192, 64, 64, 0, 384, 177, 272, 130, 160, 1, N5 | A1 | A2 | O2, A1, 63 },
    { 0, 192, 64, 64, 0, 416, 210, 176, 4, 32, 129, A1 | O2 | O3 | O23, O2, 63 },
    { 16, 128, 64, 64, 0, 416, 253, 144, 130, 48, 0, A1 | O2 | O3 | O23, O2, 63 },
    { 16, 192, 64, 64, 0, 432, 255, 32, 193, 48, 1, A1 | O2 | O3 | O23, O2, 63 },
    { 80, 0, 64, 64, 0, 416, 209, 112, 2, 48, 2, A1 | O2 | O3 | O23, O2, 63 },
    { 192, 0, 64, 64, 0, 416, 219, 256, 193, 48, 3, A1 | O2 | O3 | O23, O2, 63 },
    { 192, 64, 64, 64, 0, 416, 254, 128, 3, 64, 0, A1 | O2 | O3 | O23, O2, 63 },
    { 192, 128, 64, 64, 0, 80, 221, 144, 67, 64, 1, A1 | O2 | O3 | O23, O2, 63 },
    { 192, 192, 64, 64, 0, 80, 220, 128, 66, 64, 2, A1 | O2 | O3 | O23, O2, 63 },
    { 208, 0, 64, 64, 0, 80, 219, 272, 2, 64, 3, A1 | O2 | O3 | O23, O2, 63 },
    { 208, 64, 64, 64, 0, 80, 218, 64, 193, 80, 252, A1 | O2 | O3 | O23, O2, 63 },
    { 208, 128, 64, 64, 0, 80, 217, 160, 130, 80, 253, A1 | O2 | O3 | O23, O2, 63 },
    { 208, 192, 64, 64, 0, 80, 216, 272, 193, 80, 254, A1 | O2 | O3 | O23, O2, 63 },
    { 224, 0, 64, 64, 0, 416, 207, 272, 65, 80, 255, A1 | O2 | O3 | O23, O2, 63 },
    { 224, 64, 64, 64, 0, 416, 206, 96, 66, 80, 195, O2 | O3 | O23, O2, 63 },
    { 224, 128, 64, 64, 0, 432, 234, 160, 67, 96, 1, A1 | O2 | O3 | O23, O2, 63 },
    { 224, 192, 64, 64, 0, 432, 233, 160, 193, 96, 2, A1 | O2 | O3 | O23, O2, 63 },
    { 304, 128, 64, 64, 0, 416, 211, 48, 193, 112, 0, A1 | O2 | O3 | O23, O2, 63 },
    { 320, 0, 64, 64, 0, 432, 244, 96, 3, 80, 196, O2 | O3 | O23, O2, 63 },
    { 336, 128, 64, 64, 0, 80, 64, 128, 129, 112, 1, A1 | O2 | O3 | O23, O2, 63 },
    { 336, 192, 64, 64, 0, 416, 220, 176, 193, 128, 0, A1 | O2 | O3 | O23, O2, 63 },
    { 352, 128, 64, 64, 0, 432, 245, 144, 193, 128, 1, A1 | O2 | O3 | O23, O2, 63 },
    { 352, 192, 64, 64, 0, 80, 224, 384, 65, 128, 2, A1 | O2 | O3 | O23, O2, 63 },
    { 368, 0, 64, 64, 0, 80, 225, 176, 67, 144, 0, A1 | O2 | O3 | O23, O2, 63 },
    { 464, 0, 64, 64, 0, 80, 66, 176, 130, 144, 1, A1 | O2 | O3 | O23, O2, 63 },
    { 464, 64, 64, 64, 0, 80, 65, 112, 65, 144, 2, A1 | O2 | O3 | O23, O2, 63 },
    { 464, 128, 64, 64, 0, 80, 223, 160, 4, 144, 3, A1 | O2 | O3 | O23, O2, 63 },
    { 464, 192, 64, 64, 0, 80, 222, 64, 4, 160, 2, A1 | O2 | O3 | O23, O2, 63 },
    { 368, 192, 16, 64, 0, 192, 236, 160, 64, 160, 4, N5 | N7, FORGE },
    { 32, 64, 64, 64, 0, 32, 224, 368, 193, 320, 2, 0, FORGE, 63 },
    { 32, 204, 64, 16, 0, 192, 239, 464, 0, 432, 193, 0, FORGE },
    { 64, 0, 64, 64, 0, 192, 229, 272, 64, 432, 239, 0, FORGE },
    { 64, 64, 64, 64, 0, 192, 228, 464, 64, 432, 192, 0, FORGE },
    { 64, 128, 64, 64, 0, 192, 226, 464, 64, 432, 192, 0, FORGE },
    { 80, 0, 64, 64, 0, 192, 226, 464, 64, 432, 192, 0, FORGE },
    { 80, 64, 64, 64, 0, 192, 227, 128, 64, 336, 248, 0, FORGE },
    { 80, 128, 64, 64, 0, 192, 242, 128, 64, 336, 248, 0, FORGE },
    { 208, 128, 64, 64, 0, 32, 223, 368, 193, 320, 2, 0, FORGE, 63 },
    { 208, 192, 64, 64, 0, 32, 222, 464, 0, 432, 193, 0, FORGE },
    { 256, 192, 64, 64, 0, 32, 225, 368, 193, 320, 2, 0, FORGE, 63 },
    { 288, 0, 64, 64, 0, 32, 221, 464, 0, 432, 193, 0, FORGE },
    { 288, 64, 64, 64, 0, 192, 240, 464, 64, 432, 192, 0, FORGE },
    { 304, 0, 64, 64, 0, 32, 220, 464, 64, 432, 192, 0, FORGE },
    { 304, 64, 64, 64, 0, 192, 238, 128, 64, 336, 248, 0, FORGE },
    { 320, 0, 64, 64, 0, 192, 237, 272, 64, 432, 239, 0, FORGE },
    { 320, 64, 64, 64, 0, 192, 235, 464, 64, 432, 192, 0, FORGE },
    { 320, 128, 64, 64, 0, 192, 234, 464, 0, 432, 193, 0, FORGE },
    { 400, 0, 64, 64, 0, 192, 233, 128, 0, 432, 232, 0, FORGE },
    { 400, 64, 64, 64, 0, 192, 232, 464, 64, 432, 192, 0, FORGE },
    { 400, 128, 64, 64, 0, 192, 231, 368, 193, 320, 2, 0, FORGE, 63 },
    { 400, 192, 64, 64, 0, 192, 230, 368, 193, 320, 2, 0, FORGE, 63 },
    { 464, 0, 64, 64, 0, 192, 255, 128, 128, 336, 247, 0, FORGE },
    { 480, 0, 64, 64, 0, 192, 224, 368, 193, 320, 2, 0, FORGE, 63 }
};

/* --- adda2's light --- */

static int light_altar(Drm *d, Drm *beside)
{
    WayEnd end[2];

    return way_end(d, 55, beside, 56, &end[0]) && far_end(d, &end[0], beside, &end[1]) && light_way(d, end);
}

/* --- all of it --- */

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    Drm *d = &level[ADDA1];
    long start;

    (void)sounds;

    if (!fit_rim(&level[ORACLE2], 53, d, adda1_shift, 260) || !add_wall(d, &frame, frame_like, 1) || !close_arch(d) ||
        !fit_doorway(d, 51, 51, &level[NIGHTB5], 99, nightb5_shift) || !fit_doorway(&level[ORACLE2], 53, 53, d, 52, adda1_shift) ||
        !link_doorway(&level[NIGHTB5], 99, "adda1", 51) || !link_doorway(d, 51, "nightb5", 99) ||
        !link_doorway(d, 52, "oracle2", 53) || !link_doorway(&level[ORACLE2], 53, "adda1", 52))
    {
        return "the doorways between nightb5, adda1 and oracle2 are not as expected";
    }

    if ((start = find_intro(d, "raziel", 0)) == 0)
    {
        return "adda1 is not as expected";
    }

    p32(d, start + I_ID, START_ID);     /* a retail room has the prototype's */

    if (!move_monsters(d, &level[NIGHTB11], &level[NIGHTB5]))
    {
        return "the monsters of nightb11 are not as expected";
    }

    if (!move_upgrade(&level[ADDA2], &level[NIGHTB11]))
    {
        return "the health upgrade of nightb11 is not as expected";
    }

    if (!light_altar(&level[ADDA2], d))
    {
        return "the light of adda1 or adda2 is not as expected";
    }

    room[NIGHTB7].base = room[NIGHTB10].image;

    if (!move_images(room, FILES, moves, COUNT(moves)))
    {
        return "the textures of nightb5, nightb7, adda1 or oracle2 are not as expected";
    }

    if (!stone_forge(&level[NIGHTB7], &level[FORGE_LIGHT], &level[NIGHTB5], &level[NIGHTB10]) ||
        !move_guards(&level[NIGHTB7], "nightb7", &level[NIGHTB10], "nightb10", ronins, &level[NIGHTB5]))
    {
        return "the Stone Forge of nightb7 is not as expected";
    }

    return NULL;
}

const Route oracle_route =
{
    {
        { "nightb5", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "adda1", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "pl" },
        { "adda2", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "pl" },
        { "oracle2", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "oracle3", NULL, NULL, NEW_BLOCK },
        { "oracle23", NULL, NULL, NEW_BLOCK },
        { "nightb4", NULL, NULL, NEW_BLOCK },
        { "nightb7", NULL, FEBRUARY_16, NEW_LEVEL | NEW_BLOCK, "uc" },
        { "nightb10", NULL, NULL, READ_LEVEL | READ_BLOCK },
        { "nightb11", NULL, NULL, READ_LEVEL },
        { "nightb7", NULL, FEBRUARY_16, READ_LEVEL | MOVE_PICTURES }
    },
    FILES, change_rooms
};
