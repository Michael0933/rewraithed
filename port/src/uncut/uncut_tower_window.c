/*
 * -uncut: the window at the balcony of the Water Glyph's tower. In the builds up to April
 * it leads from the outside (tower1) into the flooded shaft (tower3). The pipe under the tower
 * (tower2) has no gate there. The retail game has a panel in the window, and a gate that only
 * the Force Projectile breaks.
 *
 *  - tower1 and tower3 lose the panel, and get a doorway to each other.
 *  - The upper edge of the shaft meets the wall over it. Nobody can see it from above
 *    in the retail game.
 *  - tower2's gate has no faces. Its groups stay, so a save of the retail game stays valid
 *    (SAVE_UpdateLevelWithSave). Its script stays too, because it also sets the camera.
 *  - Some pictures of tower3 and tower5 move, because tower1 and tower3 are beside each other now.
 *
 * tower1 is also a room of citadel_route (uncut_citadel_night.c). This way comes first, so it
 * gives tower1 what a worshipper needs too.
 *
 * Called from uncut_routes.c.
 */
#include "uncut_routes.h"
#include "uncut_script.h"

enum { TOWER1, TOWER2, TOWER3, TOWER4, TOWER5, TOWER6, ROOMS };

#define WINDOW_OUTSIDE  3       /* the doorway of tower1, as in April */
#define WINDOW_INSIDE   4       /* and of tower3 */
#define GATE_ID         7549    /* of the marker in the gate's place */

/* --- the window --- */

/* The panel goes, and a doorway comes in its place. `z` is its lower edge. A trigger looks into its own
 * room. With the other side he falls into the shaft, but the game has him in tower1. 1, or 0 */
static int open_panel(Drm *d, int z, int num, const char *target, int there)
{
    const short low[3] = { -902, -420, z }, high[3] = { -812, 150, z + 631 };
    const int out = (num == WINDOW_OUTSIDE);
    const short first = out ? low[2] : high[2], last = out ? high[2] : low[2];      /* this order turns the trigger */
    const short corner[4][3] = { { low[0], high[1], first }, { high[0], low[1], first }, { high[0], low[1], last }, { low[0], high[1], last } };

    return (drop_faces(d, low, high) == 2) && add_trigger(d, corner, num) && link_doorway(d, num, target, there);
}

/* The corners of the shaft's upper edge go out to the foot of the wall over it. Else tower1 shows
 * through the ring between the two. */
static const CornerMove edge[] =
{
    { { -874, 139, 5468 }, { -28, 11, 0 } }, { { -828, -131, 5468 }, { -29, -5, 0 } }, { { -779, -407, 5468 }, { -33, -13, 0 } },
    { { -754, 395, 5468 }, { -18, 9, 0 } }, { { -633, 656, 5468 }, { -6, 7, 0 } }, { { -587, -603, 5468 }, { -21, -21, 0 } },
    { { -391, -797, 5468 }, { -14, -31, 0 } }, { { -375, 774, 5468 }, { -9, 19, 0 } }, { { -116, -846, 5468 }, { -5, -28, 0 } },
    { { -116, 895, 5468 }, { -8, 30, 0 } }, { { 152, 850, 5468 }, { 5, 30, 0 } }, { { 155, -891, 5468 }, { 9, -29, 0 } },
    { { 411, -772, 5468 }, { 9, -18, 0 } }, { { 429, 801, 5468 }, { 16, 32, 0 } }, { { 623, 607, 5468 }, { 24, 24, 0 } },
    { { 671, -651, 5468 }, { 8, -7, 0 } }, { { 792, -392, 5468 }, { 19, -9, 0 } }, { { 817, 411, 5468 }, { 35, 14, 0 } },
    { { 865, 136, 5468 }, { 32, 5, 0 } }, { { 913, -134, 5468 }, { 29, -11, 0 } }
};

/* The shaft's tiles under the window sort before the slope of tower1 behind them: 1, or 0 */
static int push_shaft(Drm *d)
{
    enum { NEARER = -32, TILES = 41 };
    static const short side[2][3] = { { -2600, -2600, 3831 }, { -400, 2600, 5468 } };

    return push_faces(d, 0, side, NEARER) == TILES;
}

/* --- the gate --- */

/* A save has the groups by their places, so they stay, without faces. 1, or 0 */
static int remove_gate(Drm *d)
{
    enum { SPECTRAL = 1, MATERIAL = 2, SPECTRAL_FACES = 32, MATERIAL_FACES = 16 };
    static const short low[3] = { -0x8000, -0x8000, -0x8000 }, high[3] = { 0x7FFF, 0x7FFF, 0x7FFF };

    return (drop_group_faces(d, SPECTRAL, low, high) == SPECTRAL_FACES) && (drop_group_faces(d, MATERIAL, low, high) == MATERIAL_FACES) &&
        hide_object(d, "frcgate", 0, GATE_ID);
}

/* --- the pictures --- */

#define R(room)     (1 << (room))
#define SHAFT       (R(TOWER1) | R(TOWER3) | R(TOWER4) | R(TOWER5))
#define BESIDE      (R(TOWER3) | R(TOWER5) | R(TOWER6))

static const ImageMove moves[] =
{
    { 320, 0, 64, 64, 0, 432, 253, 128, 189, 304, 252, SHAFT, R(TOWER3), 63 },
    { 320, 128, 64, 64, 0, 432, 255, 288, 189, 176, 252, SHAFT, R(TOWER3), 63 },
    { 496, 192, 64, 64, 0, 416, 192, 176, 0, 304, 253, SHAFT, R(TOWER3), 63 },
    { 416, 216, 64, 32, 0, 80, 194, 176, 63, 160, 252, SHAFT, R(TOWER3) },
    { 432, 0, 64, 64, 0, 416, 200, 160, 0, 416, 252, BESIDE, R(TOWER5), 63 },
    { 32, 64, 64, 64, 0, 432, 254, 176, 126, 160, 253, BESIDE, R(TOWER5), 63 },
    { 432, 64, 64, 64, 0, 416, 250, 160, 126, 272, 252, BESIDE, R(TOWER5), 63 },
    { 432, 128, 64, 64, 0, 416, 248, 160, 63, 464, 252, BESIDE, R(TOWER5), 63 },
    { 496, 128, 64, 64, 0, 416, 249, 160, 189, 160, 254, BESIDE, R(TOWER5), 63 }
};

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    (void)sounds;

    if (!open_panel(&level[TOWER1], 5713, WINDOW_OUTSIDE, "tower3", WINDOW_INSIDE))
    {
        return "the window of tower1 is not as expected";
    }

    if (!open_panel(&level[TOWER3], 5468, WINDOW_INSIDE, "tower1", WINDOW_OUTSIDE) || !move_corners(&level[TOWER3], 0, edge, COUNT(edge), 0) ||
        !push_shaft(&level[TOWER3]))
    {
        return "the shaft in tower3 is not as expected";
    }

    if (!remove_gate(&level[TOWER2]))
    {
        return "the gate of tower2 is not as expected";
    }

    if (!move_images(room, ROOMS, moves, COUNT(moves)) || !copy_images(&level[TOWER1], room[TOWER1].image, room[TOWER3].image) ||
        !copy_images(&level[TOWER3], room[TOWER3].image, room[TOWER1].image))
    {
        return "the pictures of the tower are not as expected";
    }

    citadel_objects(&level[TOWER1]);

    return NULL;
}

const Route tower_window_route =
{
    {
        { "tower1", NULL, NULL, NEW_LEVEL | NEW_BLOCK }, { "tower2", NULL, NULL, NEW_LEVEL }, { "tower3", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "tower4", NULL, NULL, NEW_BLOCK }, { "tower5", NULL, NULL, NEW_LEVEL | NEW_BLOCK }, { "tower6", NULL, NULL, NEW_BLOCK }
    },
    ROOMS, change_rooms
};
