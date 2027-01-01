/*
 * -uncut: the first way to the Sound Glyph. In the prototypes up to April a
 * tunnel leads from the tomb at the Pillars (tompil3) to the glyph's shaft. The
 * retail game has rock over that doorway, and a window in the Cathedral
 * (cathy52) leads to the shaft.
 *
 *  - tompil3 keeps the trigger of its doorway, without a signal. The rock in
 *    front of it goes, and the doorway gets April's carved frame. The retail
 *    room has the same frame round its other doorway.
 *  - The tunnel, soundg1 and soundg2, is April's. Its first stretch is in the tomb, and the
 *    doorway is behind it. The tomb gets dark at night, and the tunnel does not, so a face
 *    that both rooms have would show two lights.
 *  - The shaft's opening is square, and the tunnel's corners slant. Two faces close what is
 *    between them.
 *  - The music from the tomb to the glyph is the tomb's (uncut_glyph_music.c has its glyph part).
 *  - soundg3 and soundg4 have no portals, as in the prototypes up to April. Only a
 *    spirit gets through soundg3's gate, and only a body climbs the wall behind it.
 *    So the glyph needs Shift at Will, from the second Kain fight (uncut_kain2.c).
 *  - cathy52 is April's room, which has no window. It has the disc's light and
 *    contents.
 *
 * Called from uncut_routes.c.
 */
#include "uncut_routes.h"
#include "uncut_script.h"

enum { TOMPIL3, SOUNDG1, SOUNDG2, SOUNDG3, CATHY52, CATHY51, CATHY53, TOMPIL2, TOMPIL4, SOUNDG4, APRIL_TOMB, DISC_CATHY52, SOUNDG5, FILES };

#define TOMB_DOORWAY    30      /* as in April */
#define ROCK_FACES      8
#define SHAFT_DOORWAY   90      /* in the retail game it leads to soundg6, behind cathy52's window */

/* Nobody can kill these, so they need no place in the save's list of the dead */
#define TUNNEL_ID       6656    /* UniqueIDs of the start markers of soundg1 and soundg2 */
#define MARKER_ID       6658    /* cathy52: the marker in the window's place */
#define PORTAL_ID       6682    /* the markers in the places of the three portals */

/* --- the tomb --- */

#define S1              (1 << SOUNDG1)
#define S2              (1 << SOUNDG2)
#define TUNNEL          (S1 | S2 | 1 << SOUNDG3 | 1 << TOMPIL3 | 1 << TOMPIL2 | 1 << TOMPIL4)
#define C52             (1 << CATHY52)
#define C51             (1 << CATHY51)
#define C53             (1 << CATHY53)

/* No block gets the first six. The disc's tomb has four, the pool's water is gone,
 * and no face shows the last one. */
static const ImageMove moves[] =
{
    { 272, 192, 64, 64, 0, 384, 153, 192, 128, 432, 247, 0, 1 << APRIL_TOMB },
    { 272, 128, 64, 64, 0, 384, 154, 192, 0, 80, 226, 0, 1 << APRIL_TOMB },
    { 176, 0, 64, 64, 0, 384, 155, 336, 128, 80, 225, 0, 1 << APRIL_TOMB },
    { 176, 128, 64, 64, 0, 384, 156, 192, 192, 432, 246, 0, 1 << APRIL_TOMB },
    { 32, 192, 64, 64, 0, 384, 219, 32, 192, 384, 219, 0, C52 },
    { 448, 0, 64, 62, 0, 384, 134, 448, 0, 384, 134, 0, S1 | S2 },
    { 288, 0, 64, 64, 0, 384, 132, 32, 189, 32, 252, TUNNEL, S1 | S2, 63 },
    { 448, 62, 64, 64, 0, 384, 133, 32, 126, 48, 252, TUNNEL, S1 | S2, 63 },
    { 16, 64, 64, 64, 0, 448, 190, 256, 126, 208, 252, TUNNEL, S1 | S2, 63 },
    { 288, 64, 64, 64, 0, 384, 131, 96, 0, 176, 252, TUNNEL, S1 | S2, 63 },
    { 448, 126, 64, 64, 0, 384, 133, 48, 126, 416, 253, TUNNEL, S1 | S2, 63 },
    { 16, 128, 64, 64, 0, 384, 165, 176, 0, 64, 252, TUNNEL, S1 | S2, 63 },
    { 288, 128, 64, 64, 0, 448, 191, 64, 0, 96, 253, TUNNEL, S1 | S2, 63 },
    { 16, 192, 64, 64, 0, 384, 170, 128, 0, 96, 252, TUNNEL, S1 | S2, 63 },
    { 32, 0, 64, 64, 0, 384, 221, 160, 0, 144, 253, C51 | C52 | C53, C52, 63 },
    { 240, 0, 64, 64, 0, 384, 213, 160, 189, 176, 252, C51 | C52 | C53, C52, 63 },
    { 384, 0, 64, 64, 0, 384, 215, 176, 0, 144, 252, C51 | C52 | C53, C52, 63 },
    { 240, 64, 64, 64, 0, 384, 212, 160, 63, 144, 254, C51 | C52 | C53, C52, 63 },
    { 224, 128, 64, 64, 0, 384, 215, 144, 63, 496, 252, C51 | C52 | C53, C52, 63 },
    { 240, 128, 64, 64, 0, 384, 131, 144, 0, 144, 255, C51 | C52 | C53, C52, 63 },
    { 224, 192, 64, 64, 0, 384, 214, 160, 126, 416, 252, C51 | C52 | C53, C52, 63 },
    { 240, 192, 64, 64, 0, 384, 140, 144, 126, 416, 253, C51 | C52 | C53, C52, 63 }
};

#define FRAME_PICTURES  4       /* the first rows */
#define FRAME_FACES     16
#define RIM_FAR         45      /* the later threshold's middle is this far from April's */

/* The rock leaves the opening. Its corners are up to 25 outside the trigger. The
 * middle of the threshold goes back to the tunnel's edge, as in April. */
static int open_tomb(Drm *d, Drm *april)
{
    static const short corner[3] = { 1806, -23459, 0 }, low[3] = { 1780, -23484, -25 }, high[3] = { 2929, -22199, 1306 }, same[3] = { 0 };

    return (drop_faces(d, low, high) == ROCK_FACES) && number_trigger(d, corner, TOMB_DOORWAY) && link_doorway(d, TOMB_DOORWAY, "soundg1", 31) &&
        fit_rim(d, TOMB_DOORWAY, april, same, RIM_FAR);
}

/* --- the tunnel --- */

#define STRETCH_FACES   48
#define RIM_REACH       30      /* the middle corners of the stretch's end are 24 outside the doorway */

/* between the end of the stretch, which has the mouth's own shape, and the bend's next corners */
static const short stretch_end[3] = { 11351, 8425, 1325 }, to_tomb[3] = { -1401, 1313, 0 };

static int in_stretch(Drm *d, long face)
{
    int at[3], k, in = 1;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);
        in = in && ((at[0] - stretch_end[0]) * to_tomb[0] + (at[1] - stretch_end[1]) * to_tomb[1] > 0);
    }

    return in;
}

/* From tompil4 he looks through the whole tomb into the tunnel, which is two doorways
 * away, and the game draws only the next room. So the first stretch goes over to the tomb,
 * and the doorway is behind it: 1401, -1313 and 5 from the old one. 1, or 0 for a tunnel
 * that is not as expected. */
static int move_mouth(Drm *tomb, Drm *tunnel)
{
    static const short lowest[3] = { -0x8000, -0x8000, -0x8000 }, highest[3] = { 0x7FFF, 0x7FFF, 0x7FFF };
    static const short behind[3] = { -7984 + 1401, -33347 - 1313, -1320 + 5 }, back[3] = { 7984, 33347, 1320 };
    static const short start[3] = { 10518 + 1401, 10017 - 1313, 1333 + 5 };

    if (!copy_part(tomb, TOMB_DOORWAY, tunnel, 31, stretch_end, to_tomb) || (drop_some(tunnel, lowest, highest, in_stretch) != STRETCH_FACES) ||
        !fit_doorway(tomb, TOMB_DOORWAY, TOMB_DOORWAY, tunnel, 31, behind) || !fit_doorway(tunnel, 31, 31, tomb, TOMB_DOORWAY, back))
    {
        return 0;
    }

    hold_rim(tunnel, 31, RIM_REACH);

    return put_object(tunnel, "raziel", 1, start);
}

/* --- the shaft --- */

/* Two faces between the opening's corners and the tunnel's slanted ones, all from the
 * player's disc. 1, or 0 for a room that is not as expected. */
static int close_mouth(Drm *d, Drm *tunnel)
{
    enum { OPENING = 5, SLANT = 2 };
    static const short low[3] = { -9849, -537, -590 }, high[3] = { -9849, 742, 49 };                    /* the opening's upper half */
    static const short slant_low[3] = { 20398, 10044, 3167 }, slant_high[3] = { 20398, 11322, 3167 };   /* the tunnel's slanted corners */
    static const short shift[3] = { -30247, -10580, -3272 };        /* from the tunnel to the shaft */
    /* a new corner gets the light of the one before it */
    static const int order[OPENING + SLANT] = { 1, OPENING + 1, 4, 3, 0, OPENING, 2 };
    static const Quad quad[] = { { { 1, 0, 2, 3 }, 496, 64 }, { { 5, 3, 6, 4 }, 496, 64 } };
    short from[OPENING + SLANT][3], corner[OPENING + SLANT][3];
    int i;

    if ((list_corners(d, low, high, from, OPENING) != OPENING) || (list_corners(tunnel, slant_low, slant_high, from + OPENING, SLANT) != SLANT))
    {
        return 0;
    }

    for (i = 0; i < SLANT * 3; i++)
    {
        from[OPENING + i / 3][i % 3] += shift[i % 3];
    }

    for (i = 0; i < OPENING + SLANT; i++)
    {
        memcpy(corner[i], from[order[i]], sizeof(corner[i]));
    }

    return add_quads(d, corner, COUNT(corner), quad, COUNT(quad));
}

/* --- the portals --- */

/* A marker, which nothing shows, gets the portal's place in the room's list, so
 * the objects behind it keep theirs. 1, or 0 for no such portal. */
static int close_portal(Drm *d, int num, long id)
{
    long it = find_intro(d, "portal", num);
    short place[3];

    if (it == 0)
    {
        return 0;
    }

    memcpy(place, d->body + it + I_PLACE, sizeof(place));
    put_intro(d, it, "marker", num + 1, id, place);     /* soundg3 has a marker 1 */

    return 1;
}

/* --- cathy52 --- */

static const Content contents[] =
{
    { "wallcr", 1 }, { "soul", 0 }, { "sluagh", 1 }, { "sluagh", 2 }
};
static const char *const object_names[] = { "sluagh", "wallcr" };

#define POOL_Z          9593
#define POOL_FACES      28

static const Contents hall = { contents, COUNT(contents), object_names, COUNT(object_names), { -2959, 22138, 11160 }, MARKER_ID, 1 };

/* April's room in the place of the disc's: 1, or 0. April has a pool in the pit,
 * 558 deep. The pit is dry in the disc's room, and it stays dry: Raziel comes here
 * before he can swim. */
static int rebuild_hall(Drm *d, Drm *disc)
{
    static const short low[3] = { -4800, 19500, POOL_Z }, high[3] = { -800, 21700, POOL_Z };
    long start = find_intro(disc, "raziel", 1), moving = ptr(d, T(d) + T_ANIMATED);

    if ((start == 0) || (moving == 0) || (drop_faces(d, low, high) != POOL_FACES))
    {
        return 0;
    }

    p32(d, moving, 0);                  /* no picture moves */
    p32(disc, start + I_NUMBER, 0);         /* April's number */

    if ((take_place(d, disc, "cathy52", &hall, 0, 0) == 0) || !take_light(d, disc, hall.shift, 1))
    {
        return 0;
    }

    take_fog(d, disc);

    return 1;
}

/* --- all of it --- */

/* NULL, or what is not as expected */
static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    static const short frame_low[3] = { 1100, -24100, -10 }, frame_high[3] = { 3700, -21500, 1930 };
    int i;

    (void)sounds;

    room[SOUNDG1].base = room[TOMPIL3].image;
    room[SOUNDG2].base = room[SOUNDG3].image;
    room[CATHY52].base = room[DISC_CATHY52].image;

    if (!move_images(room, FILES, moves, COUNT(moves)))
    {
        return "the textures are not as expected";
    }

    if (take_pictures(&level[TOMPIL3], &level[APRIL_TOMB], moves, FRAME_PICTURES, frame_low, frame_high) != FRAME_FACES)
    {
        return "the frame of tompil3 is not as expected";
    }

    if (!open_tomb(&level[TOMPIL3], &level[APRIL_TOMB]))
    {
        return "the doorway of tompil3 is not as expected";
    }

    /* the rock threw a shadow on the floor before it */
    if (!join_light(&level[TOMPIL3], TOMB_DOORWAY, &level[SOUNDG1], 31, RIM_FAR))
    {
        return "the light of tompil3 is not as expected";
    }

    take_fog(&level[SOUNDG1], &level[TOMPIL3]);
    take_sky(&level[SOUNDG2], &level[SOUNDG3]);

    if (!move_mouth(&level[TOMPIL3], &level[SOUNDG1]))
    {
        return "the tunnel's first stretch is not as expected";
    }

    if (!link_doorway(&level[SOUNDG2], 34, "soundg3", SHAFT_DOORWAY) || !link_doorway(&level[SOUNDG3], SHAFT_DOORWAY, "soundg2", 34))
    {
        return "the doorway between soundg2 and soundg3 is not as expected";
    }

    if (!close_mouth(&level[SOUNDG3], &level[SOUNDG2]))
    {
        return "the opening of soundg3 is not as expected";
    }

    if (!close_portal(&level[SOUNDG3], 1, PORTAL_ID) || !close_portal(&level[SOUNDG3], 2, PORTAL_ID + 1) || !close_portal(&level[SOUNDG4], 1, PORTAL_ID + 2))
    {
        return "the portals of soundg3 and soundg4 are not as expected";
    }

    for (i = SOUNDG1; i <= SOUNDG2; i++)
    {
        name_objects(&level[i], NULL, 0);

        /* April's soundg1 has the outdoor flag: at night it would be almost black. The other one is for the music, as in tompil4 */
        p32(&level[i], L_UNIT_FLAGS, (g32(&level[i], L_UNIT_FLAGS) & ~FLAG_OUTDOORS) | FLAG_SUSPENSE);

        if (!renumber_intros(&level[i], TUNNEL_ID + i - SOUNDG1))
        {
            return "a room of the tunnel has no start";
        }
    }

    if (!rebuild_hall(&level[CATHY52], &level[DISC_CATHY52]))
    {
        return "cathy52 is not as expected";
    }

    return NULL;
}

const Route sound_way_route =
{
    {
        { "tompil3", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "soundg1", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "pl" },
        { "soundg2", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "pl" },
        { "soundg3", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "pl" },
        { "cathy52", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "wc" },
        { "cathy51", NULL, NULL, NEW_BLOCK },
        { "cathy53", NULL, NULL, NEW_BLOCK },
        { "tompil2", NULL, NULL, NEW_BLOCK },
        { "tompil4", NULL, NULL, NEW_BLOCK },
        { "soundg4", NULL, NULL, NEW_LEVEL, "pl" },
        { "tompil3", NULL, APRIL, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
        { "cathy52", NULL, NULL, READ_LEVEL | READ_BLOCK },
        { "soundg5", NULL, NULL, NEW_LEVEL, "pl" }
    },
    FILES, change_rooms
};
