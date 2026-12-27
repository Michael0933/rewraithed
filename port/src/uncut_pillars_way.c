/*
 * -uncut: Zephon before Kain. In the prototypes up to April the way into the Pillars is
 * a hole in the rock over the court (pillars9). Raziel gets there only with Zephon's
 * gift, on a wall that he can climb. A canyon (pillars8, pillars7) leads from the hole to
 * a gap in the wall of pillars6. The retail game has an arch on the ground and a hall in
 * the canyon's place. So Kain comes first there, and a door in the Cathedral needs his
 * sword.
 *
 *  - pillars9 has the hole and the climbing wall again. A blind door is in the arch.
 *  - pillars8 and pillars7 are April's, with the retail game's rock and light. The hall's
 *    health upgrade and its scene are behind the hole, in sight from the court.
 *  - pillars6 has April's gap and waterfall. The door to the hall is shut.
 *  - cathy3 has no door for the sword.
 *  - tompil1 has April's slab in its doorway until Kain is beaten. Without it, Raziel can
 *    climb out of the fight.
 *  - The story follows (uncut_pillars_story.c).
 *
 * Called from uncut_routes.c.
 */
#include <string.h>

#include "Libs/SDK.h"

#include "uncut_routes.h"
#include "uncut_script.h"

enum { PILLARS9, PILLARS8, PILLARS7, PILLARS6, CATHY3, TOMPIL1, CATHY55, PILLARS1, SKINNR9, CLFPIL2, TRAIN12, HUBB1, APRIL_PILLARS6,
       APRIL_TOMPIL1, DISC_PILLARS9, DISC_PILLARS8, DISC_PILLARS6, FILES };

#define HOLE_DOORWAY    18      /* pillars9's, as in April */
#define TUNNEL_DOORWAY  17      /* pillars8's, to the hole */
#define ARCH_DOORWAY    97      /* pillars9's, to the retail game's pillars8 */
#define GAP_DOORWAY     13      /* pillars6's, as in April */
#define CANYON_DOORWAY  14      /* pillars7's, to the gap */
#define HALL_DOORWAY    94      /* pillars6's, to the retail game's pillars8 */
#define TOMB_DOORWAY    11      /* tompil1's, to pillars1 */

/* The Hunter can die, so his UniqueID is one that a save has a place for */
enum
{
    HUNTER_ID = 6644,
    TUNNEL_ID = 6685,           /* pillars8: the start marker and the camera */
    CANYON_ID = 6687,           /* pillars7: the same */
    TORCH_ID = 6689,            /* markers in the place of pillars9's torch, */
    DOOR_ID,                    /* and of cathy3's door */
    BLAST_ID                    /* and its effect */
};

static const short tunnel_shift[3] = { 214, -11449, -3800 };        /* from April's rooms to the retail game's pillars9 */
static const short same_place[3];
static const int no_shift[3];

/* --- textures --- */

#define P9              (1 << PILLARS9)
#define P8              (1 << PILLARS8)
#define P7              (1 << PILLARS7)
#define CANYON          (P8 | P7)
#define COURT           (P9 | P8 | 1 << CLFPIL2 | 1 << TRAIN12)
#define RIBBED          (1 << HUBB1)
#define A6              (1 << APRIL_PILLARS6)
#define A1              (1 << APRIL_TOMPIL1)

/* First the ribbed stone of a wall that he can climb, from hubb1 (rib_wall). Then April's
 * pictures of pillars6 that the retail game has too: six that he can climb, and the water
 * and the rock. Those of the canyon are next, by the same places in the blocks of
 * pillars9 and pillars6. The last one is the slab's stone. */
enum { RIBBED_STONE, STAINS, STAIN_PICTURES = 6 };

static const ImageMove moves[] =
{
    { 352, 128, 64, 64, 0, 416, 219, 32, 0, 32, 63, COURT, RIBBED, 63 },
    { 448, 192, 64, 64, 0, 384, 232, 160, 192, 416, 236, 0, A6 },
    { 448, 64, 64, 64, 0, 384, 234, 304, 0, 416, 237, 0, A6 },
    { 448, 128, 64, 64, 0, 384, 233, 464, 192, 416, 232, 0, A6 },
    { 448, 0, 64, 64, 0, 384, 235, 464, 128, 416, 233, 0, A6 },
    { 224, 128, 64, 64, 0, 384, 153, 352, 192, 416, 227, 0, A6 },
    { 176, 192, 64, 64, 0, 384, 154, 368, 192, 416, 226, 0, A6 },
    { 272, 64, 64, 64, 0, 384, 165, 208, 192, 416, 217, 0, A6 },
    { 368, 128, 64, 64, 0, 384, 244, 80, 128, 432, 231, 0, A6 },
    { 368, 192, 64, 64, 0, 384, 243, 304, 64, 432, 237, 0, A6 },
    { 400, 128, 64, 64, 0, 384, 246, 320, 64, 416, 213, 0, A6 },
    { 400, 64, 64, 64, 0, 384, 247, 0, 0, 432, 253, 0, A6 },
    { 368, 64, 64, 64, 0, 384, 245, 432, 64, 416, 255, 0, A6 },
    { 464, 128, 64, 64, 0, 384, 247, 0, 64, 432, 253, 0, A6 },
    { 384, 0, 64, 64, 0, 384, 151, 416, 128, 432, 249, 0, A6 },
    { 240, 192, 64, 64, 0, 384, 240, 432, 0, 432, 230, 0, A6 },
    { 400, 0, 64, 64, 0, 384, 144, 80, 64, 432, 232, 0, A6 },
    { 416, 64, 64, 64, 0, 384, 147, 416, 0, 432, 251, 0, A6 },
    { 464, 0, 64, 64, 0, 384, 149, 80, 0, 432, 248, 0, A6 },
    { 416, 128, 64, 64, 0, 384, 146, 320, 128, 416, 212, 0, A6 },
    { 224, 192, 64, 64, 0, 384, 152, 368, 64, 416, 216, 0, A6 },
    { 416, 192, 64, 64, 0, 384, 145, 416, 64, 432, 250, 0, A6 },
    { 384, 64, 64, 64, 0, 384, 150, 0, 128, 432, 252, 0, A6 },
    { 464, 64, 64, 64, 0, 384, 148, 320, 192, 432, 254, 0, A6 },
    { 176, 64, 64, 64, 0, 384, 155, 320, 192, 432, 254, 0, A6 },
    { 240, 0, 64, 64, 0, 384, 164, 208, 192, 416, 217, 0, P7 },
    { 480, 0, 64, 64, 0, 112, 193, 320, 192, 432, 254, 0, CANYON },
    { 480, 64, 64, 64, 0, 112, 192, 416, 0, 432, 251, 0, CANYON },
    { 432, 128, 64, 64, 0, 384, 250, 0, 0, 432, 253, 0, CANYON },
    { 432, 0, 64, 64, 0, 384, 252, 80, 128, 432, 231, 0, CANYON },
    { 112, 64, 64, 64, 0, 384, 254, 80, 64, 432, 232, 0, CANYON },
    { 112, 0, 64, 64, 0, 384, 255, 304, 64, 432, 237, 0, CANYON },
    { 432, 64, 64, 64, 0, 384, 251, 416, 64, 432, 250, 0, CANYON },
    { 112, 128, 64, 64, 0, 384, 253, 0, 64, 432, 253, 0, CANYON },
    { 432, 192, 64, 64, 0, 384, 249, 320, 128, 416, 212, 0, CANYON },
    { 224, 64, 64, 64, 0, 384, 143, 80, 0, 432, 248, 0, CANYON },
    { 368, 0, 64, 64, 0, 384, 171, 416, 128, 432, 249, 0, P7 },
    { 176, 128, 64, 64, 0, 384, 176, 432, 64, 416, 255, 0, P7 },
    { 224, 0, 64, 64, 0, 384, 226, 320, 64, 416, 213, 0, P7 },
    { 176, 0, 64, 64, 0, 384, 175, 432, 0, 432, 230, 0, P7 },
    { 400, 192, 64, 64, 0, 384, 172, 368, 64, 416, 216, 0, P7 },
    { 464, 192, 64, 64, 0, 384, 166, 0, 128, 432, 252, 0, P7 },
    { 416, 0, 64, 64, 0, 384, 248, 320, 192, 432, 254, 0, P7 },
    { 240, 0, 64, 64, 0, 384, 168, 368, 192, 432, 237, 0, A1 }
};

/* pillars6's water, for the stream: the moving picture, and what it shows */
static const SharedImage water[] =
{
    { PILLARS6, P8, 208, 192, 16, 64, 416, 217, 16 },
    { PILLARS6, P8, 128, 64, 16, 128, 416, 209, 16 }
};

/* the canyon's stream moves as pillars6's pool does */
static int take_moving(Drm *d, Drm *from)
{
    long list = ptr(from, T(from) + T_ANIMATED), picture = (list != 0) ? ptr(from, list + 4) : 0, own = ptr(d, T(d) + T_ANIMATED);

    if ((picture == 0) || (own == 0) || (g32(from, list) != 1) || (g32(d, own) != 1))
    {
        return 0;
    }

    p32(d, own + 4, copy_in(d, from, picture, ANI_SIZE + g32(from, picture + ANI_FRAMES) * FRAME_SIZE));

    return !d->bad;
}

/* April's water darkens what is behind it. Now it is half water and half bed, as the retail
 * game's shallow water (city9). The game sorts a face by its farthest corner, and the bed is
 * just under the water. So all other faces go back in the drawing order, as the ground of
 * train7 does. */
static void thin_water(Drm *d)
{
    enum { BLEND = 0x60, FARTHER = 35 };    /* TextureFT3.tpage, TFace.sortPush */
    long i;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE, entry = ptr(d, T(d) + T_TEXSTART) + (g16(d, face + 10) & 0xFFFF);
        Tex x;

        if (!is_drawn(d, face) || (entry + ENTRY_SIZE > d->size))
        {
            continue;
        }

        read_tex(d->body + entry, &x);

        if ((x.clutX == water[0].clutX) && (x.clutY == water[0].clutY))
        {
            p16(d, entry + 6, g16(d, entry + 6) & ~BLEND);
        }
        else
        {
            d->body[face + 7] = FARTHER;
        }
    }
}

#define CLIMB           0x200   /* TextureFT3.attr */

/* Face `i` gets a copy of its texture entry that he can climb. No other face has it. The place of the copy */
static long climb_entry(Drm *d, long i)
{
    long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE, start = ptr(d, T(d) + T_TEXSTART), end = ptr(d, T(d) + T_TEXEND);
    long entry = start + (g16(d, face + 10) & 0xFFFF);

    if (entry + ENTRY_SIZE > end)
    {
        d->bad = 1;
        return end;
    }

    insert(d, end, ENTRY_SIZE);
    memcpy(d->body + end, d->body + entry, d->bad ? 0 : ENTRY_SIZE);
    p16(d, end + 10, g16(d, end + 10) | CLIMB);
    p16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + 10, (int)(end - start));

    return end;
}

/* he can climb the faces in the box, which keep their pictures: how many */
static int let_climb(Drm *d, const short low[3], const short high[3])
{
    long i;
    int made = 0;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        if (is_drawn(d, face) && face_in_box(d, face, low, high))
        {
            climb_entry(d, i);
            made++;
        }
    }

    return made;
}

/* --- pillars9 --- */

#define PLUG_FACES      4
#define HOLE_FAR        80      /* the hole's corners are up to this much away from the tunnel's */
#define TORCH           1       /* the terrain group with the bowls of the two torches beside the arch */
#define TORCH_FACES     18

static const short lowest[3] = { -0x8000, -0x8000, -0x8000 }, highest[3] = { 0x7FFF, 0x7FFF, 0x7FFF };

#define WALL_Y          -1570
#define RIB_FACES       17

/* The strip of wall beside the hole, where April's is, gets the ribbed stone, and he can climb it: how many
 * faces. The wall is in tiles from its lowest corner, and a corner can be 1 past the edge of its tile. A face
 * across two tiles starts its own. */
static int rib_wall(Drm *d)
{
    static const short low[3] = { -6826, WALL_Y, -3800 }, high[3] = { -5545, WALL_Y, -600 };
    const ImageMove *m = &moves[RIBBED_STONE];
    long i;
    int c, made = 0;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE, entry;
        int at[3][3], left, right, down;

        if (!is_drawn(d, face) || !face_in_box(d, face, low, high))
        {
            continue;
        }

        for (c = 0; c < 3; c++)
        {
            face_corner(d, face, c, at[c]);
        }

        left = MIN(at[0][0], MIN(at[1][0], at[2][0]));
        right = MAX(at[0][0], MAX(at[1][0], at[2][0]));
        down = MIN(at[0][2], MIN(at[1][2], at[2][2]));
        down -= (down - low[2]) % TILE;

        if ((left - low[0]) / TILE == (right - low[0] - 2) / TILE)
        {
            left -= (left - low[0]) % TILE;
        }

        entry = climb_entry(d, i);

        for (c = 0; (c < 3) && !d->bad; c++)
        {
            d->body[entry + c * 4] = (unsigned char)((m->toX & 63) * 4 + 63 - MIN((at[c][0] - left) * 63 / TILE, 63));
            d->body[entry + c * 4 + 1] = (unsigned char)(m->toY + 62 - (at[c][2] - down) * 62 / TILE);
        }

        p16(d, entry + 2, ((m->toClutX + BLOCK_W) >> 4) | (m->toClutY << 6));
        p16(d, entry + 6, (m->toX + BLOCK_W) >> 6);
        made++;
    }

    return made;
}

/* He gets a hold only where the wall that he can climb goes on 128 to his left and right. The rock beside it
 * stops him 18 too early. So the wall goes on behind the rock, where nobody sees it. 1, or 0 */
static int widen_wall(Drm *d)
{
    static const short corner[4][3] = { { -6826, WALL_Y, -3800 }, { -6900, WALL_Y, -3800 }, { -6900, WALL_Y, -600 }, { -6825, WALL_Y, -600 } };
    static const short low[3] = { -6900, WALL_Y, -3800 }, high[3] = { -6825, WALL_Y, -600 };
    static const Quad quad = { { 0, 1, 2, 3 }, 320, 192 };      /* a picture of the rock */

    return add_quads(d, corner, COUNT(corner), &quad, 1) && (let_climb(d, low, high) == 2);
}

/* The plug had a shadow, at one corner of the hole. That corner gets the light of the one beside it. 1, or 0 */
static int light_rim(Drm *d)
{
    static const short place[2][3] = { { -7950, -629, -1240 }, { -7551, -691, -1880 } };
    long corners = ptr(d, T(d) + T_VERTICES), corner[2] = { -1, -1 }, v;
    int light[6], k;

    for (v = 0; (v < g32(d, T(d) + T_NUMVERTICES) * 2) && !d->bad; v++)
    {
        k = (int)(v % 2);
        corner[k] = (memcmp(d->body + corners + v / 2 * VERTEX_SIZE, place[k], sizeof(place[k])) == 0) ? v / 2 : corner[k];
    }

    if ((corner[0] < 0) || (corner[1] < 0))
    {
        return 0;
    }

    get_light(d, corner[1], light);
    put_light(d, corner[0], light);

    return !d->bad;
}

/* The last look of the first scene in the court (event -1) was at the arch. Now it goes up the wall to the hole. */
static int show_hole(Drm *d)
{
    enum { TARGET = 26 };
    static const short wall[3] = { -6505, -1570, -2400 };
    static const PathKey look[] = { { 100, { 0, 0, 0 } }, { 0, { -1045, 620, 1160 } } };
    long it = find_intro(d, "campath", TARGET);

    if (it != 0)
    {
        put_path(d, it, "campath", TARGET, g32(d, it + 0x14), wall, look, COUNT(look));
    }

    return (it != 0) && !d->bad;
}

/* the hole, the wall, and the blind door of the arch beside it in the open one: 1, or 0 */
static int open_hole(Drm *d, Drm *tunnel, Drm *disc)
{
    static const short low[3] = { -8040, -1370, -2000 }, high[3] = { -7000, -560, -500 };
    static const short corner[4][3] = { { -7930, -631, -592 }, { -7154, -1267, -592 }, { -7154, -1267, -1886 }, { -7930, -631, -1886 } };
    static const short arch_low[3] = { -6507, -1891, -3801 }, arch_high[3] = { -5223, -1889, -1879 };
    static const int door_shift[3] = { -1600, 0, 0 };
    static const short torch_high[3] = { -6400, 0x7FFF, 0x7FFF };

    if ((drop_faces(d, low, high) != PLUG_FACES) || !light_rim(d) || !add_trigger(d, corner, HOLE_DOORWAY) || !link_doorway(d, HOLE_DOORWAY, "pillars8", TUNNEL_DOORWAY) ||
        !fit_rim(d, HOLE_DOORWAY, tunnel, tunnel_shift, HOLE_FAR) || !fit_doorway(d, HOLE_DOORWAY, HOLE_DOORWAY, tunnel, TUNNEL_DOORWAY, tunnel_shift))
    {
        return 0;
    }

    return close_doorway(d, ARCH_DOORWAY) && add_rail(d, disc, arch_low, arch_high, door_shift) && (rib_wall(d) == RIB_FACES) && widen_wall(d) &&
        (drop_group_faces(d, TORCH, lowest, torch_high) == TORCH_FACES) && hide_object(d, "flameh", 1, TORCH_ID) && show_hole(d);
}

/* --- pillars8 and pillars7 --- */

/* The Elder God explains the first health upgrade that Raziel finds. Each of the game's
 * scenes has this variable of under2. He stands behind the upgrade, with the court behind it. */
static int tell_upgrade(Drm *d, Drm *disc)
{
    enum { UPGRADE, STANDS, LOOKS_LEFT, LOOKS_RIGHT, NEAR_CAMERA, NEAR_TARGET, FAR_CAMERA, SEEN, SCENE_OBJECTS };
    enum { SCENE = 2, TO_COURT = 1536 };    /* April's room has an event 1 */
    static const ObjectCopy object[] =
    {
        { "healthu", 1, 0, 0, { -7950, 10250, 2290 } }, { "marker", 1, 0, 0, { -8300, 9950, 2162 } },
        { "marker", 2, 0, 0, { -8100, 10500, 2500 } }, { "marker", 3, 0, 0, { -7750, 9950, 2500 } },
        { "campath", 1, 0, 0, { -7700, 10850, 2620 } }, { "campath", 2, 0, 0, { -8250, 10000, 2560 } },
        { "campath", 3, 0, 0, { -9050, 9400, 3250 } }
    };
    const Part part[] =
    {
        { EVENT_ID_INSTANCE, "healthu", 1, UPGRADE }, { EVENT_ID_INSTANCE, "marker", 1, STANDS },
        { EVENT_ID_INSTANCE, "marker", 2, LOOKS_LEFT }, { EVENT_ID_INSTANCE, "marker", 3, LOOKS_RIGHT },
        { EVENT_ID_INSTANCE, "campath", 1, NEAR_CAMERA }, { EVENT_ID_INSTANCE, "campath", 2, NEAR_TARGET },
        { EVENT_ID_INSTANCE, "campath", 3, FAR_CAMERA }, { EVENT_ID_EVENT, NULL, 1, SEEN, hash_unit("under2") }
    };
    int index[SCENE_OBJECTS];
    long ev;

    if (!copy_objects(d, disc, object, COUNT(object), NULL))
    {
        return 0;
    }

    p16(d, find_intro(d, "marker", 1) + 0x1C, TO_COURT);
    ev = add_part_event(d, SCENE, part, COUNT(part), index);

    return (ev != 0) && add_disc_scene(d, ev, disc, 1, 1, part, COUNT(part), index, NULL, 0);
}

/* The disc's room is another one with the same name. A save can have it, so the tunnel gets its number of groups. */
static int fit_tunnel(Drm *d, Drm *disc)
{
    static const char *const objects[] = { "healthu" };

    return keep_place(d, disc, "pillars8", TUNNEL_ID, objects, COUNT(objects), 0) && tell_upgrade(d, disc);
}

/* The canyon ends at a lip of rock over the stains of pillars6. He climbs over it on his way back: the hole is
 * the only way out of the Pillars. */
static int fit_canyon(Drm *d)
{
    enum { LIP_FACES = 3 };
    static const char *const objects[] = { "Hunter", "fthrow", "waterfx" };
    static const short lip_low[3] = { -5121, 2830, 1279 }, lip_high[3] = { -5119, 4120, 1520 };
    long hunter = find_intro(d, "Hunter", 3), start = find_intro(d, "raziel", 0), camera = find_intro(d, "campath", 7);

    if ((hunter == 0) || (start == 0) || (camera == 0))
    {
        return 0;
    }

    name_objects(d, objects, COUNT(objects));

    return renumber_intro(d, g32(d, hunter + 0x14), HUNTER_ID) && renumber_intro(d, g32(d, start + 0x14), CANYON_ID) &&
        renumber_intro(d, g32(d, camera + 0x14), CANYON_ID + 1) && (let_climb(d, lip_low, lip_high) == LIP_FACES);
}

/* The light goes from the court's, through the two rooms, to pillars6's: 1, or 0 */
static int light_canyon(Drm *level)
{
    enum { ABOVE = 16, BELOW = 15, TUNNEL_PART = 40 };      /* percent of the way */
    Drm *tunnel = &level[PILLARS8], *canyon = &level[PILLARS7];
    WayEnd first[2], second[2];
    int k;

    if (!way_end(tunnel, TUNNEL_DOORWAY, &level[PILLARS9], HOLE_DOORWAY, &first[0]) || !way_end(tunnel, ABOVE, canyon, BELOW, &first[1]) ||
        !way_end(canyon, BELOW, tunnel, ABOVE, &second[0]) || !way_end(canyon, CANYON_DOORWAY, &level[PILLARS6], GAP_DOORWAY, &second[1]))
    {
        return 0;
    }

    for (k = 0; k < 6; k++)
    {
        first[1].light[k] = first[0].light[k] + (second[1].light[k] - first[0].light[k]) * TUNNEL_PART / 100;
        second[0].light[k] = first[1].light[k];
    }

    return light_way(tunnel, first) && light_way(canyon, second) && join_light(tunnel, TUNNEL_DOORWAY, &level[PILLARS9], HOLE_DOORWAY, HOLE_FAR) &&
        join_light(canyon, CANYON_DOORWAY, &level[PILLARS6], GAP_DOORWAY, HOLE_FAR) && join_light(canyon, BELOW, tunnel, ABOVE, HOLE_FAR);
}

/* --- pillars6 --- */

#define STAIN_FACES     40
#define POOL_Z          -411    /* April's pool is up to 89 higher */

/* April's rock and gap take the place of the retail game's west wall. He can climb the two stained parts of the
 * wall under it, as in April: the retail game has the same pictures. 1, or 0. */
static int open_gap(Drm *d, Drm *april)
{
    static const short wall_low[3] = { -5121, 18500, -1 }, wall_high[3] = { -5118, 23100, 2561 };
    static const short low[3] = { -8100, 15150, POOL_Z }, high[3] = { -5000, 27600, 5100 };
    static const short seam_low[3] = { -6700, 15150, 1900 }, seam_high[3] = { -5500, 15360, 4600 };
    static const short corner[4][3] = { { -5119, 22112, 4494 }, { -5119, 18848, 4494 }, { -5119, 19840, 1280 }, { -5119, 21760, 1280 } };
    long v;

    if (take_pictures(d, april, &moves[STAINS], STAIN_PICTURES, wall_low, wall_high) != STAIN_FACES)
    {
        return 0;
    }

    /* the waterfall ends at the water */
    for (v = ptr(april, T(april) + T_VERTICES); (v < ptr(april, T(april) + T_VERTICES) + g32(april, T(april) + T_NUMVERTICES) * VERTEX_SIZE) && !april->bad; v += VERTEX_SIZE)
    {
        if ((g16(april, v) >= -5101) && (g16(april, v) <= -5071) && (g16(april, v + 4) < -300))
        {
            p16(april, v + 4, POOL_Z);
        }
    }

    return add_trigger(d, corner, GAP_DOORWAY) && link_doorway(d, GAP_DOORWAY, "pillars7", CANYON_DOORWAY) &&
        fit_corners(april, seam_low, seam_high, d, same_place, 60) && take_faces(d, april, low, high, no_shift);
}

/* The door to the hall hangs over its doorway until the fight starts. It is always down now, as a part of the wall.
 * Its scene is the last action of event 1. It shut him in, and he comes over the wall now. */
static int shut_hall(Drm *d, Drm *disc)
{
    enum { DOOR = 2, FIGHT_ACTIONS = 11 };
    static const short low[3] = { -700, 26400, -100 }, high[3] = { 700, 26500, 1930 };
    static const int down[3] = { 0, 0, -1920 };
    long door = find_tree(disc, DOOR), ev = find_event(d, 1);

    if ((door == 0) || (ev == 0) || (d->body[ev + 4] != FIGHT_ACTIONS))
    {
        return 0;
    }

    d->body[ev + 4] = FIGHT_ACTIONS - 1;

    memcpy(disc->body + ptr(disc, T(disc) + T_TREES), disc->body + door, TREE_SIZE);        /* add_rail reads the first group */

    return add_rail(d, disc, low, high, down) && (drop_group_faces(d, DOOR, lowest, highest) > 0) && close_doorway(d, HALL_DOORWAY);
}

/* --- cathy3 --- */

#define LEAF_FACES      16      /* of each of the door's two parts */

/* The door for the sword goes. A save has the groups by their places, so they stay, without faces. */
static int open_cathedral(Drm *d)
{
    enum { DOOR_ACTIONS = 3 };      /* these and those after them of event 1 are the door's */
    long ev = find_event(d, 1);

    if ((ev == 0) || (d->body[ev + 4] != 7) || (drop_group_faces(d, 1, lowest, highest) != LEAF_FACES) || (drop_group_faces(d, 2, lowest, highest) != LEAF_FACES) ||
        !hide_object(d, "srdoor", 1, DOOR_ID) || !hide_object(d, "comcath", 1, BLAST_ID))
    {
        return 0;
    }

    d->body[ev + 4] = DOOR_ACTIONS;

    return 1;
}

/* --- tompil1 --- */

/* April's slab goes into the doorway, in the light of the room before it. A script takes it away
 * when Kain is beaten: variable 4 of pillars1's event 1 is 2 then. 1, or 0 */
static int close_tomb(Drm *d, Drm *april, Drm *before)
{
    enum { SLAB = 1, PILLARS1_DOORWAY = 10 };
    static const int box[6];
    long corners = g32(d, T(d) + T_NUMVERTICES), group = find_tree(d, SLAB), ev, v;
    WayEnd end;
    int light[6], k;

    if ((group == 0) || (find_event(d, 1) == 0))
    {
        return 0;
    }

    put_tree(d, (group - ptr(d, T(d) + T_TREES)) / TREE_SIZE, 0, 0, box, 0, SLAB);      /* the group has no leaf, and take_group needs one */

    if (!take_group(d, april, SLAB, same_place, same_place, no_shift) || !way_end(d, TOMB_DOORWAY, before, PILLARS1_DOORWAY, &end))
    {
        return 0;
    }

    for (k = 0; k < 6; k++)
    {
        light[k] = (int)end.light[k];
    }

    for (v = corners; v < g32(d, T(d) + T_NUMVERTICES); v++)
    {
        put_light(d, v, light);
    }

    ev = find_event(d, 1);      /* the slab moved it */

    {
        const short kain = (short)event_object(d, ev, EVENT_ID_EVENT, 1, hash_unit("pillars1"), 0);
        const short slab = (short)event_object(d, ev, EVENT_ID_TGROUP, SLAB, g32(d, L_UNIT_ID), 0);
        const short beaten[] = { IF, VARIABLE(kain, 4), NUM(2), AND, ENDIF };
        const short away[] = { DO, OBJ(slab), ATTR(ATTR_NODRAW), NUM(1), SET, OBJ(slab), ATTR(ATTR_NOCOLLIDE), NUM(1), SET, DONE };

        add_action(d, ev, beaten, COUNT(beaten), away, COUNT(away), NULL);
    }

    return !d->bad;
}

/* --- all of it --- */

/* NULL, or what is not as expected */
static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    int i;

    (void)sounds;

    for (i = HUBB1; i <= APRIL_TOMPIL1; i++)
    {
        room[i].level = &level[i];      /* its pictures move */
        room[i].some = 1;
    }

    room[PILLARS8].base = room[PILLARS9].image;
    room[PILLARS7].base = room[PILLARS6].image;

    if (!move_images(room, FILES, moves, COUNT(moves)) || !take_moving(&level[PILLARS7], &level[PILLARS6]))
    {
        return "the textures are not as expected";
    }

    share_images(room, water, COUNT(water));
    thin_water(&level[PILLARS7]);
    thin_water(&level[APRIL_PILLARS6]);

    if (!open_hole(&level[PILLARS9], &level[PILLARS8], &level[DISC_PILLARS9]))
    {
        return "the hole in pillars9 is not as expected";
    }

    if (!open_gap(&level[PILLARS6], &level[APRIL_PILLARS6]))
    {
        return "the west wall of pillars6 is not as expected";
    }

    if (!shut_hall(&level[PILLARS6], &level[DISC_PILLARS6]))
    {
        return "the north door of pillars6 is not as expected";
    }

    if (!fit_tunnel(&level[PILLARS8], &level[DISC_PILLARS8]) || !fit_canyon(&level[PILLARS7]) || !light_canyon(level))
    {
        return "the canyon is not as expected";
    }

    /* the fog, and the colour behind it: black in the tunnel, as in the hall, and the sky in the canyon */
    take_water(&level[PILLARS8], &level[DISC_PILLARS8]);
    take_fog(&level[PILLARS8], &level[PILLARS9]);
    take_water(&level[PILLARS7], &level[PILLARS6]);

    if (!open_cathedral(&level[CATHY3]))
    {
        return "the door of cathy3 is not as expected";
    }

    if (!close_tomb(&level[TOMPIL1], &level[APRIL_TOMPIL1], &level[PILLARS1]))
    {
        return "the doorway of tompil1 is not as expected";
    }

    if (!pillars_story(&level[SKINNR9], &level[CATHY55], &level[PILLARS1], &level[PILLARS9]))
    {
        return "the story's scripts are not as expected";
    }

    return NULL;
}

const Route pillars_way_route =
{
    {
        { "pillars9", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "pillars8", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "pl" },
        { "pillars7", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "pl" },
        { "pillars6", NULL, NULL, NEW_LEVEL | READ_BLOCK },
        { "cathy3", NULL, NULL, NEW_LEVEL },
        { "tompil1", NULL, NULL, NEW_LEVEL },
        { "cathy55", NULL, NULL, NEW_LEVEL },
        { "pillars1", NULL, NULL, NEW_LEVEL },
        { "skinnr9", NULL, NULL, NEW_LEVEL },
        { "clfpil2", NULL, NULL, NEW_BLOCK },
        { "train12", NULL, NULL, NEW_BLOCK },
        { "hubb1", NULL, NULL, READ_LEVEL | READ_BLOCK },
        { "pillars6", NULL, APRIL, READ_LEVEL | READ_BLOCK },
        { "tompil1", NULL, APRIL, READ_LEVEL | READ_BLOCK },
        { "pillars9", NULL, NULL, READ_LEVEL },
        { "pillars8", NULL, NULL, READ_LEVEL },
        { "pillars6", NULL, NULL, READ_LEVEL }
    },
    FILES, change_rooms
};
