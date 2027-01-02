/* uncut_cathedral_pipes.c: April's sounding pipes in the retail rooms of the Silenced Cathedral. The rooms are
 * the test's own. Only the places, the numbers and the picture table that the builder looks for are the game's.
 * The game's loader then reads the built rooms, and its event code (EVENT.c) runs their scripts, with its camera
 * (CAMERA.c). The builder's file is included, for its tables. */
#include "../../../src/uncut/uncut_cathedral_pipes.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"

enum { FILES = CATHEDRAL_FILES };
#include "../common/way_rooms.h"
#include "../common/room_sounds.h"
#include "../common/way_checks.h"
#define level           image_level     /* a function there, and the rooms here */
#include "../common/level_image.h"
#undef level

enum { STEAM_SFX = ENDING_WHISTLE, OWN_SFX = 5, WIND_SFX = 217, WEB_BURNS_SFX = 488 };

/* --- the rooms --- */

enum { WIDE = 600, DEEP = 700 };

/* A pipe that goes from (x, y, z) along y. The retail room has a wall in its mouth, and April's has two pieces of floor behind that.
 * Both have the floor in front of it */
#define SHUT(x, y, z, by)   { UPRIGHT(x, y, (x) + WIDE, y, z, (z) + WIDE), 0, NULL }, SLAB(x, y, z, -(by) / 2)
#define SLAB(x, y, z, by)   QUAD(x, y, z, (x) + WIDE, y, z, (x) + WIDE, (y) + (by), z, x, (y) + (by), z)
#define PIPE(x, y, z, by)   SLAB(x, y, z, by), SLAB(x, (y) + (by), z, by), SLAB(x, y, z, -(by) / 2)
#define TOUCH(x, y, z, num) { UPRIGHT(x, y, (x) + WIDE, y, z, (z) + WIDE), num, NULL }
#define ELSEWHERE(i)        FLOOR(20000 + (i) * 200, 0, 0)        /* outside each box, for a picture of the table */
#define DOOR(num, to)       { UPRIGHT(30000, 0, 30600, 0, 0, 600), num, to }

enum { WALL, FRONT, STAYS };                     /* the pieces of a retail room */
enum { NEAR_PIPE, FAR_PIPE, APRIL_FRONT };  /* and April's */

static const Piece4 nave[] = { ELSEWHERE(0), ELSEWHERE(1), DOOR(14, "cathy7,13") };
static const Piece4 april_nave[] = { ELSEWHERE(0) };

static const Piece4 organ[] = { SHUT(-3000, 17000, 5300, -DEEP), FLOOR(-3000, 18000, 5290), DOOR(67, "cathy37,66") };
static const Piece4 april_organ[] = { PIPE(-3000, 17000, 5300, -DEEP), FLOOR(-3000, 18000, 5290), TOUCH(-3000, 16500, 5400, 315), TOUCH(-3000, 16800, 5400, 314) };

/* In the box and before the wall with the mouth is a piece that only the retail room has */
static const Piece4 nest[] = { SHUT(-10000, -6000, 1000, DEEP), FLOOR(-4000, -8000, 1000), DOOR(71, "cathy39,70") };
static const Piece4 april_nest[] = { PIPE(-10000 + 2708, -6000 + 27403, 1000 + 9598, DEEP), TOUCH(-7000, 22000, 10700, 313), TOUCH(-7000, 21500, 10700, 312) };

/* The wall beside the glass has corners in nine rows. The pipe along the wall is nearer to the middle */
#define ROW(z, h)           { UPRIGHT(-4360, 4517, -3895, 4939, z, (z) + (h)), 0, NULL }
static const Piece4 hall67[] =
{
    SHUT(-2500, 6500, 0, DEEP), FLOOR(-2500, 5000, 0), ROW(-1781, 640), ROW(-1141, 640), ROW(-501, 639), ROW(138, 640), ROW(778, 640), ROW(1418, 640),
    ROW(2058, 640), ROW(2698, 640), DOOR(103, "cathy68,104")
};
enum { PAST_GLASS = APRIL_FRONT + 1 };      /* the pipe goes on behind the glass wall */
static const Piece4 april_hall67[] = { PIPE(-2500, 6500, 0, DEEP), FLOOR(-5000, 12000, 600), TOUCH(-2500, 7000, 100, 307), TOUCH(-2500, 6800, 100, 306) };

static const Piece4 hall68[] = { SHUT(9000, 0, 200, DEEP), FLOOR(7000, 0, 138), DOOR(104, "cathy67,103") };
static const Piece4 april_hall68[] =
{
    PIPE(9000, 0, 200, DEEP), ELSEWHERE(0), ELSEWHERE(1), ELSEWHERE(2), ELSEWHERE(3), TOUCH(9000, 500, 300, 303), TOUCH(9000, 200, 300, 302)
};

/* April has a crack over the mouth: the last piece ends 24 before the wall */
static const Piece4 hall69[] = { SHUT(-3000, -6000, 1400, -DEEP), FLOOR(0, -5000, 800), DOOR(106, "cathy68,105") };
static const Piece4 april_hall69[] =
{
    PIPE(-3000 + 14711, -6000 + 27, 1400 + 1554, -DEEP),
    QUAD(-2285 + 14711, -5944 + 27, 4190 + 1554, -1785 + 14711, -6100 + 27, 4190 + 1554, -1785 + 14711, -6500 + 27, 4400 + 1554, -2285 + 14711, -6500 + 27, 4400 + 1554),
    TOUCH(12000, -6500, 3000, 301), TOUCH(12000, -6200, 3000, 300)
};

/* The ring: the north pipe is April's, and the south one is on the other side of y = 12800. A wall of the fans' room is in the south box */
enum { SOUTH_WALL = STAYS, FANS = SOUTH_WALL + 2 };
static const Piece4 vault[] = { SHUT(1000, 18600, 6700, DEEP), SHUT(1000, 7000, 6700, -DEEP), { UPRIGHT(-1700, 10700, -1100, 10700, 6200, 6800), 0, NULL }, DOOR(201, "cathy65,204") };
#define TABLE_PIECES        ELSEWHERE(0), ELSEWHERE(1), ELSEWHERE(2), ELSEWHERE(3), ELSEWHERE(4), ELSEWHERE(5), ELSEWHERE(6), ELSEWHERE(7), ELSEWHERE(8), ELSEWHERE(9), \
    ELSEWHERE(10), ELSEWHERE(11)
static const Piece4 april_vault[] =
{
    PIPE(1000, 18600, 6700, DEEP), TABLE_PIECES, TOUCH(1000, 19000, 6800, 308), TOUCH(1000, 18800, 6800, 309)
};
static const Piece4 south_vault[] =
{
    PIPE(1000, 7000, 6700, -DEEP), TABLE_PIECES, TOUCH(1000, 6400, 6800, 311), TOUCH(1000, 6700, 6800, 310), { UPRIGHT(-2400, 6000, -2400, 9000, 6140, 9900), 200, NULL }
};

/* cathy65: a corner of its floor is beside April's place */
enum { SEAM = STAYS, CELLAR_FLOOR, APRIL_FLOOR = APRIL_FRONT + 1 };
static const Piece4 cellar[] =
{
    SHUT(-8000, 9000, 6200, -DEEP), QUAD(-8900, 12500, 6140, -8330, 11259, 6140, -8300, 12500, 6140, -8600, 12600, 6140), FLOOR(-10000, 11000, 6140), { UPRIGHT(-2400, 16000, -2400, 19000, 6140, 9900), 204, "cathy19,201" }
};
static const Piece4 april_cellar[] =
{
    PIPE(-8000, 9000, 6200, -DEEP), FLOOR(-10000, 11200, 6140), ELSEWHERE(0), ELSEWHERE(1), ELSEWHERE(2), ELSEWHERE(3), ELSEWHERE(4), { UPRIGHT(-2400, 9000, -2400, 6000, 6140, 9900), 203, NULL }
};

/* cathy69's hand torch: the wall behind it, the plate that it stands on, and its holder */
enum { TORCH_WALL, PLATE, HOLDER };
static const Piece4 torch_corner[] = { { UPRIGHT(300, 1000, 900, 1000, 0, 600), 0, NULL }, FLOOR(500, 900, 250), { UPRIGHT(480, 950, 620, 950, 200, 300), 0, NULL } };
static const Piece4 block_floor[] = { FLOOR(0, 0, 0) };

static const SmallObject nave_web[] = { { "WEB", 1, 100, { 1, 2, 3 }, 0 }, { "WEB", 2, 101, { 4, 5, 6 }, 0 } }, one_web[] = { { "WEB", 1, 102, { 14711, 27403, 9598 }, 0 } };
static const SmallObject brick_web[] = { { "WEB", 1, 103, { 7, 8, 9 }, 0 }, { "scbrick", 1, 104, { -2300, 6900, 100 }, 0 } };
static const SmallObject torch_web[] = { { "WEB", 1, 105, { 7, 8, 9 }, 0 }, { "hndtrch", 0, 106, { 15000, 7000, 3000 }, 0 } };
static const SmallObject held_torch[] = { { "hndtrch", 0, 107, { 550, 950, 260 }, 0 } };
static const SmallObject old_object[] = { { "raziel", 0, 200, { 0, 0, 0 }, 0 } };

#define RETAIL_ROOM(name, piece)            { name, 0, piece, COUNT(piece), old_object, 1, 0, 0 }
#define APRIL_ROOM_OF(name, piece, object)  { name, 0, piece, COUNT(piece), object, COUNT(object), 0, 0 }

static const SmallRoom plan[FILES] =
{
    [CATHY8] = RETAIL_ROOM("cathy8", nave), [CATHY38] = RETAIL_ROOM("cathy38", organ), [CATHY40] = RETAIL_ROOM("cathy40", nest), [CATHY67] = RETAIL_ROOM("cathy67", hall67),
    [CATHY68] = RETAIL_ROOM("cathy68", hall68), [CATHY69] = RETAIL_ROOM("cathy69", hall69), [CATHY19] = RETAIL_ROOM("cathy19", vault), [CATHY65] = RETAIL_ROOM("cathy65", cellar),
    [APRIL_CATHY8] = APRIL_ROOM_OF("cathy8", april_nave, nave_web), [APRIL_CATHY38] = APRIL_ROOM_OF("cathy38", april_organ, one_web),
    [APRIL_CATHY40] = APRIL_ROOM_OF("cathy40", april_nest, one_web), [APRIL_CATHY67] = APRIL_ROOM_OF("cathy67", april_hall67, brick_web),
    [APRIL_CATHY68] = APRIL_ROOM_OF("cathy68", april_hall68, torch_web), [APRIL_CATHY69] = APRIL_ROOM_OF("cathy69", april_hall69, one_web),
    [APRIL_CATHY19] = APRIL_ROOM_OF("cathy19", april_vault, nave_web), [SOUTH_CATHY19] = APRIL_ROOM_OF("cathy19", south_vault, nave_web),
    [APRIL_CATHY65] = APRIL_ROOM_OF("cathy65", april_cellar, one_web),
    [CATHY13] = RETAIL_ROOM("cathy13", block_floor), [TORCH_CATHY69] = { "cathy69", 0, torch_corner, COUNT(torch_corner), held_torch, 1, 5, 0 }
};

/* the piece's corners `from` to `to` have this light: the material realm's, and the spectral one's in each colour */
static void give_light(int file, int piece, int from, int to, int red, int green, int blue, int spectral)
{
    const int light[6] = { red, green, blue, spectral, spectral, spectral };
    int c;

    for (c = from; c <= to; c++)
    {
        put_light(&level[file], piece * 4 + c, light);
    }
}

/* cathy38's bank has the wind too: the same file again, with another number */
static void add_wind(void)
{
    Bank wind = { calloc(1, sounds[CATHY38].snfSize), calloc(1, sounds[CATHY38].smfSize), sounds[CATHY38].snfSize, sounds[CATHY38].smfSize };

    memcpy(wind.snf, sounds[CATHY38].snf, wind.snfSize);
    memcpy(wind.smf, sounds[CATHY38].smf, wind.smfSize);
    wind.smf[0x10] = wind.snf[0x14] = WIND_SFX;
    CHECK(bank_add(&sounds[CATHY38], &wind, WIND_SFX));
    free(wind.snf);
    free(wind.smf);
}

static void make_rooms(void)
{
    static const long steam[] = { 3250, 3253, 3256 }, old[] = { 900 }, deep[] = { 901 }, april[] = { 901 };
    static const int with_sounds[] = { CATHY8, CATHY40, CATHY67, CATHY68, CATHY69, CATHY19 };
    int i;

    empty_rooms(&cathedral_route);
    give_group(TORCH_CATHY69, 3, PLATE, 1);
    give_group(TORCH_CATHY69, 5, HOLDER, 1);

    for (i = 0; i < FILES; i++)
    {
        free(sounds[i].snf);
        free(sounds[i].smf);
        sounds[i] = (Bank){ 0 };

        if (plan[i].name != NULL)
        {
            paint(i, 0);
        }
    }

    for (i = CATHY8; i <= CATHY65; i++)
    {
        give_loaded_signal(i);
    }

    give_sounds(CATHY38, steam, COUNT(steam), STEAM_SFX, 1);
    give_sounds(PILLARS9, deep, 1, ENDING_DEEP, 1);
    add_wind();

    for (i = APRIL_CATHY8; i <= APRIL_CATHY19; i++)
    {
        if (cathedral_route.file[i].parts & READ_SOUNDS)
        {
            give_sounds(i, april, 1, 164, 1);
        }
    }

    web_object(&level[WEB], 164);

    for (i = 0; i < COUNT(with_sounds); i++)
    {
        if (cathedral_route.file[with_sounds[i]].parts & READ_SOUNDS)      /* as uncut_routes.c does it */
        {
            give_sounds(with_sounds[i], old, 1, OWN_SFX, 1);
        }
    }
}

/* --- the walls --- */

static int has_face(Drm *d, const Piece4 *piece, const int shift[3])
{
    Piece4 there = *piece;
    long face = ptr(d, T(d) + T_FACES), end = face + g32(d, T(d) + T_NUMFACES) * FACE_SIZE;
    int found = 0, at[3], c, k;

    for (; face < end; face += FACE_SIZE)
    {
        int same = is_drawn(d, face);

        for (c = 0; (c < 3) && same; c++)
        {
            corner(d, face, c, at);

            for (k = 0; k < 3; k++)
            {
                same = same && (at[k] == there.at[c][k] + shift[k]);
            }
        }

        found += same;
    }

    return found;
}

static Piece4 moved_piece(const Piece4 *piece, const int shift[3])
{
    Piece4 there = *piece;
    int c, k;

    for (c = 0; c < 4; c++)
    {
        for (k = 0; k < 3; k++)
        {
            there.at[c][k] = (short)(there.at[c][k] + shift[k]);
        }
    }

    return there;
}

/* the first face of the pipe behind the mouth, at its place in the retail room */
static long mouth_face(Drm *d, const PipeWall *w)
{
    const Piece4 pipe = moved_piece(&plan[w->april].piece[NEAR_PIPE], w->shift);

    return face_of(d, &pipe, 0);
}

static void test_walls(void)
{
    static const int none[3];
    int i;

    scenario = "each mouth is open, and April's pipe is behind it one time";
    CHECK(make_way() == NULL);

    for (i = 0; i < COUNT(walls); i++)
    {
        const PipeWall *w = &walls[i];
        const Piece4 *april = plan[w->april].piece;
        int wall = (w->april == SOUTH_CATHY19) ? SOUTH_WALL : WALL;

        CHECK(!has_face(&level[w->room], &plan[w->room].piece[wall], none));
        CHECK(has_face(&level[w->room], &plan[w->room].piece[wall + FRONT], none) == 1);
        CHECK((has_face(&level[w->room], &april[NEAR_PIPE], w->shift) == 1) && (has_face(&level[w->room], &april[FAR_PIPE], w->shift) == 1));
    }

    scenario = "what is beside a pipe stays as in the retail room";
    CHECK(has_face(&level[CATHY38], &organ[STAYS], none) == 1);
    CHECK(has_face(&level[CATHY40], &nest[STAYS], none) && has_face(&level[CATHY67], &hall67[STAYS], none) && has_face(&level[CATHY68], &hall68[STAYS], none));
    CHECK(has_face(&level[CATHY19], &vault[FANS], none) && has_face(&level[CATHY65], &cellar[CELLAR_FLOOR], none) && !has_face(&level[CATHY65], &april_cellar[APRIL_FLOOR], none));

    scenario = "a pipe starts at the retail room's own corners, so both move alike after a shift";

    for (i = 0; i < COUNT(walls); i++)
    {
        const PipeWall *w = &walls[i];
        Drm *d = &level[w->room];

        CHECK(g16(d, mouth_face(d, w)) < plan[w->room].pieces * 4);
    }

    scenario = "the alcove of cathy67 ends at the glass wall, and the crack in cathy69 is shut";

    for (i = STAYS + 1; i < COUNT(hall67) - 1; i++)
    {
        CHECK(is_at(&level[CATHY67], i * 4 + 1, -3718, 5070, hall67[i].at[1][2]) && is_at(&level[CATHY67], i * 4 + 2, -3718, 5070, hall67[i].at[2][2]));
        CHECK(is_at(&level[CATHY67], i * 4, -4360, 4517, hall67[i].at[0][2]));
    }

    {
        const int place[3] = { -2285, -5920, 4201 };
        double far;

        nearest_corner(&level[CATHY69], g32(&level[CATHY69], T(&level[CATHY69]) + T_NUMFACES), place, &far);
        CHECK(far == 0);
    }

    CHECK(has_face(&level[CATHY67], &april_hall67[PAST_GLASS], none));

    scenario = "the floor of cathy65 meets April's";
    CHECK(is_at(&level[CATHY65], SEAM * 4 + 1, -8433, 11413, 6140));

    scenario = "April's triggers are in the mouth, also in a room that has moved since";

    for (i = 0; i < COUNT(walls); i++)
    {
        const PipeWall *w = &walls[i];
        long face = signal_face(&level[w->room], w->touch[0]), april = signal_face(&level[w->april], w->touch[0]);
        int here[3][3], there[6][3], c, k, found = 0;
        double way[3], old[3];

        if (w->touch[0] == 0)
        {
            continue;
        }

        for (c = 0; c < 6; c++)             /* take_some_faces has moved April's room to its place here */
        {
            corner(&level[w->april], april + c / 3 * FACE_SIZE, c % 3, there[c]);
        }

        for (c = 0; c < 3; c++)
        {
            corner(&level[w->room], face, c, here[c]);

            for (k = 0; (k < 6) && (memcmp(here[c], there[k], sizeof(here[c])) != 0); k++)
            {
            }

            found += (k < 6);
        }

        corners_normal(here, way);
        corners_normal(there, old);
        CHECK((found == 3) && (way[0] * old[0] + way[1] * old[1] + way[2] * old[2] > 0));     /* he crosses it the same way */
    }

    scenario = "a save has a place for each terrain group";

    for (i = CATHY8; i <= CATHY65; i++)
    {
        CHECK(g32(&level[i], T(&level[i]) + T_NUMTREES) == 2);
    }

    scenario = "the ring goes on from cathy19 into cathy65, and back";
    CHECK(leads(&level[CATHY19], 200, "cathy65,203") && leads(&level[CATHY65], 203, "cathy19,200"));
    CHECK(g32(&level[CATHY19], ptr(&level[CATHY19], T(&level[CATHY19]) + T_SIGNALS) + g16(&level[CATHY19], signal_face(&level[CATHY19], 200) + F_ENTRY) + SIGNAL_LIST) == SIGNAL_STREAM);
    CHECK(leads(&level[CATHY19], 201, "cathy65,204") && leads(&level[CATHY65], 204, "cathy19,201"));
}

/* --- the light --- */

/* the light of the drawn corner there */
static void light_there(int file, int x, int y, int z, int light[6])
{
    const int place[3] = { x, y, z };
    double far;
    long v = nearest_corner(&level[file], g32(&level[file], T(&level[file]) + T_NUMFACES), place, &far);

    CHECK(far == 0);
    get_light(&level[file], v, light);
}

static void light_mouth(void)
{
    give_light(CATHY38, WALL, 0, 3, 200, 100, 50, 20);
    give_light(CATHY38, FRONT, 0, 1, 200, 100, 50, 20);
    give_light(APRIL_CATHY38, NEAR_PIPE, 0, 1, 80, 80, 80, 3);
    give_light(APRIL_CATHY38, APRIL_FRONT, 0, 1, 80, 80, 80, 3);
}

static void test_light(void)
{
    int light[6], south[6], i;

    scenario = "a pipe starts with the light of the retail wall, and gets darker as April's does";
    make_rooms();
    light_mouth();
    give_light(APRIL_CATHY38, NEAR_PIPE, 2, 3, 40, 40, 40, 3);
    give_light(APRIL_CATHY38, FAR_PIPE, 0, 1, 40, 40, 40, 3);
    give_light(APRIL_CATHY38, FAR_PIPE, 2, 3, 0, 0, 0, 3);
    CHECK(change_rooms(level, room, sounds) == NULL);
    light_there(CATHY38, -3000, 17000, 5300, light);
    CHECK((light[0] == 200) && (light[1] == 100) && (light[2] == 50) && (light[3] == 20));
    light_there(CATHY38, -3000, 17000 - DEEP, 5300, light);
    CHECK((light[0] == 140) && (light[1] == 70) && (light[2] == 35));

    scenario = "it does not get black, and in the spectral realm not darker";
    light_there(CATHY38, -3000, 17000 - 2 * DEEP, 5300, light);
    CHECK((light[0] == 80) && (light[1] == 40) && (light[2] == 20) && (light[3] == 20));

    scenario = "a place that April lit more than the mouth is not lighter than the retail wall";
    make_rooms();
    light_mouth();
    give_light(APRIL_CATHY38, FAR_PIPE, 2, 3, 250, 250, 250, 3);
    CHECK(change_rooms(level, room, sounds) == NULL);
    light_there(CATHY38, -3000, 17000 - 2 * DEEP, 5300, light);
    CHECK(light[0] == 200);

    scenario = "the south half of the ring has the light of the north half";

    for (i = 0; i <= 2; i++)
    {
        light_there(CATHY19, 1000, 18600 + i * DEEP, 6700, light);
        light_there(CATHY19, 1000, 7000 - i * DEEP, 6700, south);
        CHECK(memcmp(light, south, sizeof(light)) == 0);
    }
}

/* --- the pictures --- */

static void test_pictures(void)
{
    static const Picture own = { 32, 64, 64, 64, 0, 96, 200, 0 }, twin = { 480, 128, 64, 64, 0, 64, 250, 0 }, other = { 16, 0, 64, 64, 0, 96, 201, 0 }, outside = { 16, 0, 64, 64, 0, 96, 300, 0 };
    unsigned short *april = (unsigned short *)(room[APRIL_CATHY38].image + CRM_HEADER), *retail = (unsigned short *)(room[CATHY38].image + CRM_HEADER);
    unsigned char want[ENTRY_SIZE] = { 0 }, stays[ENTRY_SIZE] = { 0 }, *entry;
    int last;

    test_blocks();

    scenario = "a picture that the retail room has too is not copied: the pipe shows the room's own";

    for (last = 0; last < 2; last++)            /* 1: they are different in the last texel */
    {
        int i;

        make_rooms();
        april = (unsigned short *)(room[APRIL_CATHY38].image + CRM_HEADER);
        retail = (unsigned short *)(room[CATHY38].image + CRM_HEADER);

        for (i = 0; i < 64 * 16; i++)
        {
            /* the same colours, in tables of another order */
            april[(own.y + i / 16) * BLOCK_W + own.x + i % 16] = (unsigned short)((i & 1) ? 0x1212 : 0x2121);
            retail[(twin.y + i / 16) * BLOCK_W + twin.x + i % 16] = (unsigned short)((i & 1) ? 0x2121 : 0x1212);
        }

        april[own.clutY * BLOCK_W + own.clutX + 1] = retail[twin.clutY * BLOCK_W + twin.clutX + 2] = 0x111;
        april[own.clutY * BLOCK_W + own.clutX + 2] = retail[twin.clutY * BLOCK_W + twin.clutX + 1] = 0x222;
        retail[(twin.y + 63) * BLOCK_W + twin.x + 15] ^= (unsigned short)(last * 0x3000);
        put_picture(entry_at(&level[APRIL_CATHY38], NEAR_PIPE), &own, 64);
        put_picture(entry_at(&level[CATHY38], STAYS), &twin, 64);
        put_picture(entry_at(&level[APRIL_CATHY38], FAR_PIPE), &other, 64);
        april[other.clutY * BLOCK_W + other.clutX] = 0x333;
        put_picture(want, last ? &own : &twin, 64);
        put_picture(stays, &other, 64);
        CHECK(change_rooms(level, room, sounds) == NULL);
        entry = entry_of_face(&level[CATHY38], face_of(&level[CATHY38], &april_organ[NEAR_PIPE], 0));
        CHECK(memcmp(entry, want, 11) == 0);
        CHECK(memcmp(entry_of_face(&level[CATHY38], face_of(&level[CATHY38], &april_organ[FAR_PIPE], 0)), stays, 11) == 0);
    }

    scenario = "a picture whose colours are not in the block stays as it is";
    make_rooms();
    put_picture(entry_at(&level[APRIL_CATHY38], NEAR_PIPE), &outside, 64);
    put_picture(entry_at(&level[CATHY38], STAYS), &outside, 64);
    put_picture(want, &outside, 64);
    CHECK(change_rooms(level, room, sounds) == NULL);
    CHECK(memcmp(entry_of_face(&level[CATHY38], face_of(&level[CATHY38], &april_organ[NEAR_PIPE], 0)), want, 11) == 0);

    scenario = "cathy33 shows the new pictures of the ring in one colour";
    CHECK(make_way() == NULL);

    for (last = 0; last < COUNT(plain); last++)
    {
        const unsigned short *table = (const unsigned short *)(room[CATHY33].image + CRM_HEADER) + plain[last].clutY * BLOCK_W + plain[last].clutX;
        int k;

        for (k = 1; k < 16; k++)
        {
            CHECK((table[k] == table[0]) && (table[0] != 0));
        }
    }
}

/* --- the webs, in the game's event code --- */

enum { VAULT_UNIT, HALL_UNIT, ORGAN_UNIT, NEST_UNIT, GATE_UNIT, GLASS_UNIT, UNIT_COUNT };
enum { NORTH_WEB, SOUTH_WEB, HALL_WEB, BRICK, ORGAN_WEB, NEST_WEB, GATE_WEB, GLASS_WEB, INSTANCES };

static int added;

static int build(char *report, size_t size) { (void)report; (void)size; return 0; }
static void make_images(void) { }

#define SAVED_EVENTS
static SavedEventSmallVars kept[8];     /* what the save has of the rooms that are not loaded. A savedID of 0: a free place */

#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

static int voice_length(int number) { (void)number; return 0; }

/* the end of CAMERA_SetShake */
void GAMEPAD_Shock1(int speed, int time) { (void)speed; note("shake %d", time / 4096); }

SavedBasic *SAVE_GetSavedEvent(long areaID, long eventNumber)
{
    int i;

    for (i = 0; i < COUNT(kept); i++)
    {
        if ((kept[i].savedID != 0) && (kept[i].areaID == areaID) && (kept[i].eventNumber == eventNumber))
        {
            return (SavedBasic *)&kept[i];
        }
    }

    return NULL;
}

/* a new record for a room that he has never entered. It has old bytes */
void *SAVE_GetSavedBlock(long saveType, long extraSize)
{
    int i = 0;

    while (kept[i].savedID != 0)
    {
        CHECK(++i < COUNT(kept));
    }

    CHECK((saveType == SAVED_ID_EVENT_SMALL_VARS) && (extraSize == 0));
    memset(&kept[i], 1, sizeof(kept[i]));

    return &kept[i];
}

/* a variable of a room that is not loaded */
static char *far_variable(const char *room, int number, int variable)
{
    SavedEventSmallVars *saved = (SavedEventSmallVars *)SAVE_GetSavedEvent(hash_unit(room), number);

    if (saved == NULL)
    {
        saved = SAVE_GetSavedBlock(SAVED_ID_EVENT_SMALL_VARS, 0);
        memset(saved, 0, sizeof(*saved));
        saved->savedID = SAVED_ID_EVENT_SMALL_VARS;
        saved->areaID = hash_unit(room);
        saved->eventNumber = (char)number;
    }

    return &saved->eventVariables[variable];
}

static void valve_turned(int turned) { *far_variable("cathy56", PINNACLE_EVENT, 0) = (char)turned; }
static int organ_sounded(void) { return *far_variable("cathy56", 3, 0); }

static void start(const char *name)
{
    static const int file[UNIT_COUNT] = { CATHY19, CATHY67, CATHY38, CATHY40, CATHY68, CATHY69 };
    static const Prop prop[INSTANCES] = { { VAULT_UNIT, 7487 }, { VAULT_UNIT, 7488 }, { HALL_UNIT, 7484 }, { HALL_UNIT, 7489 },
        { ORGAN_UNIT, 7482 }, { NEST_UNIT, 7483 }, { GATE_UNIT, 7485 }, { GLASS_UNIT, 7486 } };
    int u;

    CHECK(make_way() == NULL);
    scenario = name;
    memset(kept, 0, sizeof(kept));

    for (u = 0; u < UNIT_COUNT; u++)
    {
        load_built(u, file[u]);
    }

    start_units(prop);
}

static short *variable(int unit, int v) { return &find_event(unit, 9)->eventVariables[v]; }

/* he goes over the trigger (COLLIDE_HandleSignal) */
static void cross(int unit, int number)
{
    Terrain *t = levels[unit]->terrain;
    int i, found = 0;

    for (i = 0; i < t->numFaces; i++)
    {
        MultiSignal *signal = (MultiSignal *)((char *)t->signals + (unsigned short)t->faceList[i].textoff);

        if ((t->faceList[i].attr & 0xC0) && (t->faceList[i].textoff != -1) && (signal->signalNum == number))
        {
            CHECK((signal->numSignals == 0) && (signal->signalList[0].id == SIGNAL_END));        /* for scripts only: the game loads no room */
            signal->flags = 1;
            run(1);
            signal->flags = 0;
            found = 1;
            break;
        }
    }

    CHECK(found);
}

/* a trigger of a pipe tilts the camera, and changes neither its mode nor its stack */
static void go_through(int unit, int number, long tilt)
{
    const int mode = theCamera.mode, stack = theCamera.stack;

    cross(unit, number);
    CHECK((theCamera.mode == mode) && (theCamera.stack == stack) && (theCamera.signalRot.x == tilt));
}

/* The game's side of a blast (uncut_pipe_blast.c): the answers to the script, and its steps with their ticks */
static int hunted, someone;     /* 1: there is a blast, and somebody to film */
static int steps[16][2], step_count, tick;

static void play(int frames)
{
    for (; frames > 0; frames--)
    {
        int u, v;

        EVENT_DoProcess();              /* in the order of GAMELOOP_Process: the ticks of a scene depend on it */

        for (u = 0; u < UNIT_COUNT; u++)
        {
            EVENT_ProcessEvents(levels[u]->PuzzleInstances, levels[u]);
        }

        waited++;
        tick++;

        for (u = 0; u < UNIT_COUNT; u++)
        {
            short *blast = find_event(u, BLAST_EVENT)->eventVariables;

            for (v = 0; v < 2; v++)
            {
                if ((blast[v] == BLAST_ASKS) && (blast[1 - v] < BLAST_GOES))        /* one at a time */
                {
                    blast[v] = hunted ? BLAST_GOES : NO_BLAST;
                    tick = -3;          /* the scene's tick 0 has its first picture: the game takes a frame for .STOPCONTROL */
                    step_count = 0;
                }
            }

            if ((blast[STEP_AT] != NO_STEP) && ((step_count == 0) || (steps[step_count - 1][0] != blast[STEP_AT])))
            {
                CHECK(step_count < COUNT(steps));
                steps[step_count][0] = blast[STEP_AT];
                steps[step_count++][1] = tick;
            }

            if ((blast[STEP_AT] == ALL_DIE) && (tick == 141))
            {
                blast[STEP_AT] = ENDS;
            }

            if (blast[STEP_AT] == LOOKS)
            {
                blast[STEP_AT] = (short)(someone ? FILMS : NOBODY);
            }
        }
    }
}

enum { NEVER = -100 };

/* the tick of the step, in the last scene */
static int at_step(int step)
{
    int i;

    for (i = 0; i < step_count; i++)
    {
        if (steps[i][0] == step)
        {
            return steps[i][1];
        }
    }

    return NEVER;
}

static void test_webs(void)
{
    /* April's numbers */
    static const struct { int unit, in, out; } way[] =
    {
        { ORGAN_UNIT, 315, 314 }, { NEST_UNIT, 313, 312 }, { HALL_UNIT, 307, 306 }, { GATE_UNIT, 303, 302 }, { GLASS_UNIT, 301, 300 }, { VAULT_UNIT, 308, 309 }, { VAULT_UNIT, 311, 310 }
    };
    int i;

    start("fire burns a web, which goes away after its clip, and no pipe sounds before the valve of the Pinnacle");
    room_loads(VAULT_UNIT);
    run(5);
    CHECK(!hidden(NORTH_WEB) && !hidden(SOUTH_WEB) && !heard("sound"));
    props[SOUTH_WEB].flags |= 8;                /* the engine marks it (InteractPhysOb) */
    play(50);
    CHECK((*variable(VAULT_UNIT, 1) == 1) && !hidden(SOUTH_WEB));       /* it burns */
    play(30);
    CHECK(hidden(SOUTH_WEB) && !hidden(NORTH_WEB) && (*variable(VAULT_UNIT, 0) == 0) && !heard("sound"));

    scenario = "it does not burn again";
    trace[0] = 0;
    props[SOUTH_WEB].flags |= 8;
    play(5);
    CHECK(find_event(VAULT_UNIT, BLAST_EVENT)->eventVariables[1] == NO_BLAST);
    play(95);
    CHECK(trace[0] == 0);

    scenario = "it is gone when he comes back, and the other one is there. The pipes sound from the valve on";
    props[SOUTH_WEB].flags = 0;
    valve_turned(1);
    room_loads(VAULT_UNIT);
    play(100);
    CHECK(hidden(SOUTH_WEB) && !hidden(NORTH_WEB));
    CHECK(heard("sound 7499 0 start\n") && !heard("7499 1 start") && heard("sound 7498 1 start\n") && heard("sound 7498 2 start\n") && !heard("7498 0 start"));

    scenario = "a pipe is silent while its web burns. Then it draws breath, and its note stays";
    trace[0] = 0;
    waited = 0;
    props[NORTH_WEB].flags |= 8;
    play(1);
    expect("sound 7498 1 stop\nsound 7498 2 stop\n");
    play(150);
    expect("wait 66\nsound 7498 3 start\nwait 20\nsound 7498 0 start\nwait 45\nsound 7498 3 stop\n");

    scenario = "it sounds in the next visit too, with no breath";
    trace[0] = 0;
    room_loads(VAULT_UNIT);
    play(5);
    CHECK(heard("sound 7498 0 start\n") && heard("sound 7499 0 start\n") && !heard("sound 7498 3"));

    scenario = "and each room starts its sounds one time in a visit";
    trace[0] = 0;
    play(300);
    CHECK(!heard("sound"));

    CHECK(!organ_sounded());

    start("each kind of Force breaks the bricks");
    room_loads(HALL_UNIT);
    CHECK(!hidden(BRICK));
    props[BRICK].flags |= 0x80000000;
    run(2);
    CHECK((*variable(HALL_UNIT, 2) == 1) && heard("scbrick#1"));
    room_loads(HALL_UNIT);
    CHECK(hidden(BRICK) && !hidden(HALL_WEB));
    start("each kind of Force breaks the bricks");
    props[BRICK].flags2 |= 0x10000;
    run(2);
    CHECK(*variable(HALL_UNIT, 2) == 1);

    for (i = 0; i < COUNT(way); i++)
    {
        /* the modes that older scenes gave the camera: none, no RESTOREMODE at the end, and two scenes of that kind */
        static const int before[][4] = { { 0 }, { 5, 13 }, { 5, 16, 13 } };
        int k, modes, trip;

        for (k = 0; k < COUNT(before); k++)
        {
            start("the camera tilts in each pipe, and follows him out of it, also after a scene that left its mode");
            theCamera.mode = 13;
            theCamera.stack = theCamera.targetStack = -1;

            for (modes = 0; before[k][modes] != 0; modes++)
            {
                CAMERA_SetMode(&theCamera, before[k][modes]);
            }

            CHECK((theCamera.mode == 13) && (theCamera.stack == modes - 1));

            for (trip = 0; trip < 2; trip++)
            {
                go_through(way[i].unit, way[i].in, 20 * 4096 / 360);      /* the script's -20: EVENT.c turns an angle round */
                go_through(way[i].unit, way[i].out, 0);
            }
        }
    }
}

/* the nine webs in the Cathedral's order: the unit of the room, or -1 for cathy8, which is not loaded */
static const struct { int unit, variable, prop; } nine[CATHEDRAL_WEBS] =
{
    { -1, 0 }, { -1, 1 }, { ORGAN_UNIT, 0, ORGAN_WEB }, { NEST_UNIT, 0, NEST_WEB }, { HALL_UNIT, 0, HALL_WEB }, { GATE_UNIT, 0, GATE_WEB },
    { GLASS_UNIT, 0, GLASS_WEB }, { VAULT_UNIT, 0, NORTH_WEB }, { VAULT_UNIT, 1, SOUTH_WEB }
};

static void set_web(int i, int gone)
{
    if (nine[i].unit < 0)
    {
        *far_variable("cathy8", 9, nine[i].variable) = (char)gone;
    }
    else
    {
        *variable(nine[i].unit, nine[i].variable) = (short)gone;
    }
}

/* the four notes of the organ, from the marker of the room of web `i` */
static int chord(int i, const char *what)
{
    int k, notes = 0;

    for (k = 0; k < 4; k++)
    {
        char line[40];

        snprintf(line, sizeof(line), "sound %d %d %s\n", 7765 + i, k, what);
        notes += heard(line);
    }

    return notes;
}

/* All webs are gone but `last` and `other` (-1 for none). He is in the room of `last`, and burns it */
static void burn_last(const char *name, int last, int other, int valve)
{
    int i, u;

    start(name);
    raziel_plane = 1;
    valve_turned(valve);

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        set_web(i, (i != last) && (i != other));
    }

    raziel.currentStreamUnitID = levels[nine[last].unit]->streamUnitID;

    for (u = 0; u < UNIT_COUNT; u++)
    {
        room_loads(u);
    }

    play(5);
    trace[0] = 0;
    props[nine[last].prop].flags |= 8;
    play(50);
    CHECK(!organ_sounded() && !heard("shake"));     /* it still burns */
    play(300);
}

static const short organ_tone[4] = { -452, -344, -167, 120 };        /* A, C, E, A */

/* words of the trace between two lines */
static int ticks_between(const char *from, const char *to)
{
    const char *at = strstr(trace, from), *end = (at != NULL) ? strstr(at, to) : NULL;
    int ticks = 0;

    CHECK(end != NULL);

    for (; (at = strstr(at, "wait ")) != NULL && (at < end); at++)
    {
        ticks += atoi(at + 5);
    }

    return ticks;
}

/* The notes of the last pipe do not stop before the organ's start. Those start together, an octave lower and soft, and are the organ's
 * after 1.5 s */
static void check_rising(int i, int first)
{
    Drm *d = &level[webs[i].room];
    long marker = ptr(d, L_SOUND_LIST);
    char line[60], choke[40], start[40], gust[40];
    int k;

    while (g32(d, marker + SFXMKR_ID) != 7765 + first)
    {
        marker += SFXMKR_SIZE;
    }

    snprintf(start, sizeof(start), "sound %d 0 start\n", 7765 + first);

    for (k = 0; k < 4; k++)
    {
        const ObjectEventSound *sound = (const ObjectEventSound *)(d->body + ptr(d, marker) + 4 + k * 16);

        snprintf(line, sizeof(line), "sound %d %d pitch %d 45\n", 7765 + first, k, organ_tone[k] - sound->pitch);
        CHECK(heard(line) && (ticks_between(start, line) == 3) && (abs((1024 + sound->pitch) * 2 - 1024 - organ_tone[k]) <= 1));
        snprintf(line, sizeof(line), "sound %d %d volume %d 54\n", 7765 + first, k, 56 - sound->maxVolume);
        CHECK(heard(line) && (sound->maxVolume < 28));
    }

    snprintf(choke, sizeof(choke), "sound %d 1 stop\n", 7491 + i);
    snprintf(gust, sizeof(gust), "sound %d 1 start\n", BLAST_ID(i, SCENE_SOUND));
    CHECK((ticks_between(gust, start) >= 25) && (ticks_between(gust, start) <= 40));
    CHECK(ticks_between(start, choke) <= 5);

    /* the pipe has no breath, and no note of its own: the ending takes him away */
    snprintf(line, sizeof(line), "sound %d 0 start\n", 7491 + i);
    CHECK(!heard(line));
    snprintf(line, sizeof(line), "sound %d 3 ", 7491 + i);
    CHECK(!heard(line));
}

/* the first place of a line in the trace, which has it `times` times (0: more than one time) */
static const char *line_at(int times, const char *format, ...)
{
    char line[60];
    const char *first = NULL, *found;
    va_list args;
    int count = 0;

    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);

    for (found = strstr(trace, line); found != NULL; found = strstr(found + 1, line))
    {
        first = (first == NULL) ? found : first;
        count++;
    }

    CHECK((times == 0) ? (count > 1) : (count == times));

    return first;
}

static void test_organ(void)
{
    int last, first, sounded;

    for (last = 2; last < CATHEDRAL_WEBS; last++)
    {
        first = (last == 8) ? 7 : last;             /* the marker is at the first web of the room */
        burn_last("the ninth web burns: the organ sounds in his room, and the ground shakes", last, -1, 1);
        CHECK((organ_sounded() == 1) && (*far_variable("cathy56", 3, 4) == 1) && heard("shake") && (chord(first, "start") == 4) && (chord(first, "stop") == 4));

        scenario = "he stands in the pipe of the web that burned last, and the ending follows the last note. The rumble starts again, for one that got no voice";
        {
            const Intro *stands = find_intro(nine[last].unit, 8155 + 3 * last);
            const char *held = line_at(1, "post raziel 4000e 1\n"), *bridge = line_at(1, "ending raziel 280\n");
            const char *jump = line_at(1, "ending raziel 283\n"), *note_4 = line_at(1, "sound %d 3 start\n", 7765 + first);
            char at[60];

            snprintf(at, sizeof(at), "position raziel %d %d %d\n", stands->position.x, stands->position.y, stands->position.z);
            CHECK((held < line_at(1, "%s", at)) && (held < bridge) && (bridge < note_4) && (note_4 < jump));
            CHECK((line_at(0, "sound %d 0 start\n", 8182 + first) < note_4) && (jump < line_at(1, "sound %d 0 stop\n", 8182 + first)));
        }

        scenario = "the ground shakes three times, more and more, while the chord grows";
        {
            char note_1[40];

            snprintf(note_1, sizeof(note_1), "sound %d 0 start\n", 7765 + first);
            CHECK((ticks_between(note_1, "shake 29\n") == 37) && (ticks_between(note_1, "shake 34\n") == 67) && (ticks_between(note_1, "shake 44\n") == 102));
        }

        scenario = "without the ending's rooms he is free in the pipe";
        CHECK(!(gameTrackerX.gameFlags & 0x90) && (line_at(1, "ending raziel 283\n") < line_at(1, "post raziel 4000e 0\n")));

        CHECK(levels[nine[last].unit]->fogFar == levels[nine[last].unit]->holdFogFar);
        check_rising(last, first);

        scenario = "it sounds one time";
        trace[0] = 0;
        room_loads(nine[last].unit);
        play(300);
        CHECK(!heard("shake") && (chord(first, "start") == 0));

        burn_last("the eighth web burns: nothing happens", last, (last + 3) % CATHEDRAL_WEBS, 1);
        CHECK(!organ_sounded() && !heard("shake") && (chord(first, "start") == 0));

        burn_last("the ninth web burns before the valve: nothing happens", last, -1, 0);
        CHECK(!organ_sounded() && !heard("shake") && (chord(first, "start") == 0));
    }

    /* in older saves the organ has sounded, and no ending followed */
    for (sounded = 0; sounded < 2; sounded++)
    {
        start("a save with no web left: the ending starts in the room with a web where he is");
        valve_turned(1);
        *far_variable("cathy56", 3, 0) = (char)sounded;

        for (last = 0; last < CATHEDRAL_WEBS; last++)
        {
            set_web(last, 1);
        }

        raziel.currentStreamUnitID = 1;
        room_loads(HALL_UNIT);
        room_loads(GATE_UNIT);
        play(20);
        CHECK(!heard("ending raziel"));
        raziel.currentStreamUnitID = levels[GATE_UNIT]->streamUnitID;
        raziel_plane = 2;
        play(20);
        CHECK(!heard("ending raziel"));             /* a spirit */
        raziel_plane = 1;
        play(150);
        CHECK(organ_sounded() && heard("ending raziel 280\n") && (chord(5, "start") == 4) && (chord(4, "start") == 0));
    }
}

/* --- the blast --- */

/* a place of the scene, from its web: along the pipe to its mouth, to the side, and up */
static void from_web(int unit, int i, Position at, double out[3])
{
    const Intro *web = find_intro(unit, PIPE_WEB_ID + i);
    const double turn = web->rotation.z * M_PI / 2048, x = at.x - web->position.x, y = at.y - web->position.y;

    out[0] = x * sin(turn) - y * cos(turn);
    out[1] = x * cos(turn) + y * sin(turn);
    out[2] = at.z - web->position.z;
}

/* the first camera at a tick of its shot */
static void camera_at(int unit, int i, int what, int frame, double out[3])
{
    SVector point;

    CHECK((SplineSetDef2FrameNumber(find_intro(unit, BLAST_ID(i, what))->multiSpline->positional, &spline_def, frame) == 0) &&
        (SplineGetData(find_intro(unit, BLAST_ID(i, what))->multiSpline->positional, &spline_def, &point) != 0));
    from_web(unit, i, (Position){ point.x, point.y, point.z }, out);
}

static void check_first_shot(int unit, int i)
{
    const Intro *stand = find_intro(unit, BLAST_ID(i, SCENE_PLACE));
    double he[3], eye[3], target[3], before = 0;
    int frame;

    from_web(unit, i, stand->position, he);
    CHECK((he[0] > 800) && (he[0] < 1400) && (fabs(he[1]) < 2) && (he[2] < 0));       /* disc.c has the floor */
    CHECK(stand->rotation.z == ((find_intro(unit, PIPE_WEB_ID + i)->rotation.z + 2048) & 4095));        /* he looks at the web */

    for (frame = 0; frame <= 50; frame += 10)
    {
        camera_at(unit, i, SCENE_CAMERA, frame, eye);
        camera_at(unit, i, SCENE_TARGET, frame, target);
        CHECK((eye[0] > he[0] + 1000) && (eye[0] < he[0] + 3000) && (fabs(eye[1]) < 700));  /* behind him, in the pipe */
        CHECK((target[0] > 0) && (target[0] < he[0]) && (fabs(target[1]) < 200));           /* to the web */
        CHECK(eye[0] > before);                                                             /* and it goes back */
        before = eye[0];
    }
}

/* he burns web `i`. All other ones but one are there */
static void burn_web(const char *name, int i)
{
    int u;

    start(name);
    valve_turned(1);
    raziel.currentStreamUnitID = levels[nine[i].unit]->streamUnitID;
    theCamera.mode = 13;
    theCamera.stack = theCamera.targetStack = -1;
    theCamera.focusInstance = &raziel;
    theCamera.maxFocusDistance = 4096;
    theCamera.minFocusDistance = 512;

    for (u = 0; u < UNIT_COUNT; u++)
    {
        room_loads(u);
    }

    play(5);
    trace[0] = 0;
    waited = step_count = 0;
    props[nine[i].prop].flags |= 8;
}

static int count_heard(const char *line)
{
    const char *at;
    int found = 0;

    for (at = trace; (at = strstr(at, line)) != NULL; at++)
    {
        found++;
    }

    return found;
}

static void test_blast(void)
{
    static const int order[] = { BLOWS, LOOKS, HE_DIES, ALL_DIE };
    char line[80];
    int i, k;

    hunted = someone = 1;

    for (i = 2; i < CATHEDRAL_WEBS; i++)
    {
        static Instance stand_in;
        const Intro *web;
        const int unit = nine[i].unit, mark = BLAST_ID(i, SCENE_PLACE);
        short *blast;

        burn_web("the scene of a blast", i);
        blast = find_event(unit, BLAST_EVENT)->eventVariables;
        web = find_intro(unit, PIPE_WEB_ID + i);
        play(40);
        CHECK((blast[nine[i].variable] == BLAST_COMES) && !heard("post raziel"));       /* the game keeps those who wait for their return */

        for (k = 0; blast[nine[i].variable] != BLAST_PLAYS; k++)
        {
            CHECK(k < 30);
            play(1);
        }

        CHECK((tick == -2) && heard("post raziel 4000e 1") && !heard("position raziel"));
        check_first_shot(unit, i);

        play(2);
        snprintf(line, sizeof(line), "position raziel %d %d %d\n", find_intro(unit, mark)->position.x, find_intro(unit, mark)->position.y, find_intro(unit, mark)->position.z);
        CHECK((tick == 0) && heard(line) && heard("broadcast 42 4000e 1\n") && (theCamera.mode == 5));
        CHECK(theCamera.data.Cinematic.posSpline == find_intro(unit, BLAST_ID(i, SCENE_CAMERA))->multiSpline);
        CHECK(theCamera.data.Cinematic.targetSpline == find_intro(unit, BLAST_ID(i, SCENE_TARGET))->multiSpline);
        play(49);
        CHECK(theCamera.mode == 5);
        play(1);                                /* the cut */
        CHECK((theCamera.mode == 13) && (theCamera.stack == -1) && (theCamera.focusInstance == &raziel));
        theCamera.focusInstance = &stand_in;    /* the game's camera on one of them */
        play(94);
        CHECK((theCamera.focusInstance == &stand_in) && !heard("4000e 0") && (blast[nine[i].variable] == BLAST_PLAYS));

        scenario = "its end: the camera is behind him, and he and the others go on";
        play(2);
        CHECK((tick == 146) && (theCamera.focusInstance == &raziel) && (theCamera.mode == 13) && (theCamera.stack == -1) && (theCamera.smooth != 0));
        CHECK((theCamera.signalFocusDistance == 1600) && (theCamera.signalRot.x == 20 * 4096 / 360));
        k = (theCamera.signalRot.z - web->rotation.z) & 4095;
        CHECK(((k < 16) || (k > 4080)) && heard("broadcast 10 4000e 0\n"));
        play(6);
        CHECK(heard("post raziel 4000e 0") && (blast[nine[i].variable] == NO_BLAST) && (blast[STEP_AT] == NO_STEP));

        scenario = "its steps, and the second voice of the note";
        CHECK(step_count == COUNT(order));

        for (k = 0; k < COUNT(order); k++)
        {
            CHECK(steps[k][0] == order[k]);
        }

        CHECK((at_step(BLOWS) == 0) && (at_step(LOOKS) == 50) && (at_step(HE_DIES) == 54) && (at_step(ALL_DIE) == 59));
        snprintf(line, sizeof(line), "sound %d 0 ", BLAST_ID(i, SCENE_SOUND));
        CHECK(count_heard(line) == 2);

        {
            char on[40], off[40], note[40];

            snprintf(on, sizeof(on), "sound %d 0 start\n", BLAST_ID(i, SCENE_SOUND));
            snprintf(off, sizeof(off), "sound %d 0 stop\n", BLAST_ID(i, SCENE_SOUND));
            snprintf(note, sizeof(note), "sound %d 0 start\n", PIPE_SOUND_ID + i);
            CHECK(ticks_between(on, off) == 142 - 24);
            CHECK(ticks_between("broadcast 42", on) == 24);
            CHECK(ticks_between("broadcast 42", note) == 24);
        }

        scenario = "it plays one time";
        trace[0] = 0;
        play(300);
        CHECK(!heard("post raziel") && (find_event(unit, BLAST_EVENT)->eventVariables[nine[i].variable] == NO_BLAST));
    }

    someone = 0;
    burn_web("nobody is there: the scene ends after the dust", 4);
    play(116);
    CHECK((theCamera.mode == 13) && heard("post raziel 4000e 1") && heard("broadcast 10 4000e 0\n"));
    play(10);
    CHECK(heard("post raziel 4000e 0") && (at_step(HE_DIES) == NEVER) && (at_step(LOOKS) == 50));
    snprintf(line, sizeof(line), "sound %d 0 ", BLAST_ID(4, SCENE_SOUND));
    CHECK(count_heard(line) == 2);
    CHECK(find_event(HALL_UNIT, BLAST_EVENT)->eventVariables[0] == NO_BLAST);
    someone = 1;

    burn_web("two webs of a room burn together: one scene after the other", 7);
    play(10);
    props[SOUTH_WEB].flags |= 8;
    play(600);
    CHECK((count_heard("post raziel 4000e 1") == 2) && (count_heard("post raziel 4000e 0") == 2) && hidden(NORTH_WEB) && hidden(SOUTH_WEB) && (theCamera.mode == 13));

    burn_web("a save from the middle of a scene: the next visit has none", 4);
    play(120);
    EVENT_Init();                   /* a load ends all timers */
    trace[0] = 0;
    find_event(HALL_UNIT, BLAST_EVENT)->eventVariables[0] = BLAST_GOES;
    room_loads(HALL_UNIT);
    play(300);
    CHECK(!heard("post raziel") && hidden(HALL_WEB) && (*variable(HALL_UNIT, 0) == 1));
    hunted = 0;
}

#undef find_intro
#undef find_event

/* --- what the rooms load --- */

/* the number of the sound, after its record */
static int sfx_of(const ObjectEventSound *sound) { return *(const short *)(sound + 1); }

/* the record of the sound in the bank's file of waves, or -1. All of them are read */
static long wave_of(const Bank *b, int sfx, int *waves)
{
    long at = 0x10, found = -1;
    int i;

    for (i = *waves = 0; i < (int)get16(b->smf + 8); i++, at += 0x18 + (long)get32(b->smf + at + 0x14))
    {
        if ((int)get16(b->smf + at) == sfx)
        {
            found = at;
            (*waves)++;
        }
    }

    CHECK(at == b->smfSize);

    return found;
}

static void test_web_sound(void)
{
    Drm *web = &level[WEB], before;
    long clip, fx;
    int i, k, waves, count = 0;

    for (i = CATHY8; i <= CATHY19; i++)
    {
        const long at = wave_of(&sounds[i], WEB_BURNS_SFX, &waves);

        CHECK((at >= 0) && (waves == 1) && bank_has(&sounds[i], WEB_BURNS_SFX) && !bank_has(&sounds[i], 164));
        CHECK(((int)get16(sounds[i].smf + at + 2) == WEB_BURNS_SFX) && (wave_of(&sounds[i], 164, &waves) == -1));
    }

    web_object(&before, 164);

    for (i = 0; i < web->size; i++)
    {
        count += web->body[i] != before.body[i];
    }

    CHECK(count == 5 * 2);          /* two bytes of each sound */
    fx = ptr(web, ptr(web, ptr(web, offsetof(Object, animList))) + offsetof(G2AnimKeylist, fxList));

    for (k = 0; k < 7; k++)
    {
        CHECK(g16(web, fx + 4) == ((k == 1) ? 164 : (k == 4) ? 165 : WEB_BURNS_SFX));
        fx += (web->body[fx] & 0xF0) >> 2;
    }

    clip = ptr(web, ptr(web, offsetof(Object, animList)) + 4);
    CHECK(g16(web, ptr(web, clip + offsetof(G2AnimKeylist, fxList)) + 4) == 164);
    drm_free(&before);
}

static void test_objects(void)
{
    enum { PIPE_SOUND = 7491 };     /* UniqueID of the first marker */
    int note[CATHEDRAL_WEBS];
    static const int web_room[CATHEDRAL_WEBS] = { CATHY8, CATHY8, CATHY38, CATHY40, CATHY67, CATHY68, CATHY69, CATHY19, CATHY19 };
    Drm *puzzle = &level[CATHY13];
    int i, k, variable, other;
    short at[3];

    CHECK(make_way() == NULL);
    scenario = "each web is in its room, and has a sound that the room's bank has";

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        Drm *d = &level[web_room[i]];

        CHECK((intro_of(d, 7480 + i) != 0) && has_object(d, "WEB") && bank_has(&sounds[web_room[i]], STEAM_SFX) && bank_has(&sounds[web_room[i]], WIND_SFX));
        CHECK(g32(d, L_SOUNDS) == ((web_room[i] == CATHY38) ? 7 : ((web_room[i] == CATHY8) || (web_room[i] == CATHY19)) ? 7 : 5));
        CHECK((web_room[i] == CATHY38) || bank_has(&sounds[web_room[i]], OWN_SFX));     /* its own stay */
    }

    scenario = "a pipe has its own note, two wavering sounds an octave lower when it chokes, and a breath";

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        Drm *d = &level[web_room[i]];
        long marker = ptr(d, L_SOUND_LIST);
        const ObjectEventSound *sound[4];

        for (; g32(d, marker + SFXMKR_ID) != PIPE_SOUND + i; marker += SFXMKR_SIZE)
        {
            CHECK(marker < ptr(d, L_SOUND_LIST) + g32(d, L_SOUNDS) * SFXMKR_SIZE);
        }

        CHECK(d->body[ptr(d, marker) + 2] == 4);

        for (k = 0; k < 4; k++)
        {
            sound[k] = (const ObjectEventSound *)(d->body + ptr(d, marker) + 4 + k * 16);
        }

        note[i] = 1024 + sound[0]->pitch;

        for (k = 1; k <= 2; k++)
        {
            CHECK((abs((1024 + sound[k]->pitch) * 2 - note[i]) <= 24) && (sound[k]->maxVolume > sound[0]->maxVolume) && (sfx_of(sound[k]) == STEAM_SFX));
            CHECK(sound[k]->minVolDistance == PIPE_REACH);
        }

        CHECK((sound[1]->pitch != sound[2]->pitch) && (sfx_of(sound[0]) == STEAM_SFX) && (sfx_of(sound[3]) == WIND_SFX) && (sound[0]->minVolDistance == PIPE_REACH));

        for (k = 0; k < i; k++)
        {
            CHECK(abs(note[k] - note[i]) > 20);
        }
    }

    scenario = "the scene of its blast has the same note a little lower, and two gusts of wind";

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        Drm *d = &level[web_room[i]];
        long marker = ptr(d, L_SOUND_LIST);
        const ObjectEventSound *sound;

        for (; g32(d, marker + SFXMKR_ID) != BLAST_ID(i, SCENE_SOUND); marker += SFXMKR_SIZE)
        {
            CHECK(marker < ptr(d, L_SOUND_LIST) + g32(d, L_SOUNDS) * SFXMKR_SIZE);
        }

        CHECK(d->body[ptr(d, marker) + 2] == 3);
        sound = (const ObjectEventSound *)(d->body + ptr(d, marker) + 4);
        CHECK((1024 + sound->pitch == note[i] - 39) && (sfx_of(sound) == STEAM_SFX));
        CHECK((sfx_of((const ObjectEventSound *)((const char *)sound + 16)) == WIND_SFX) && (sfx_of((const ObjectEventSound *)((const char *)sound + 32)) == WIND_SFX));
    }

    scenario = "the first web of each room has the four notes of the organ";

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        Drm *d = &level[web_room[i]];
        long marker = ptr(d, L_SOUND_LIST);
        const long end = marker + g32(d, L_SOUNDS) * SFXMKR_SIZE;

        for (; (marker < end) && (g32(d, marker + SFXMKR_ID) != 7765 + i); marker += SFXMKR_SIZE)
        {
        }

        CHECK((marker == end) == ((i > 0) && (web_room[i] == web_room[i - 1])));

        for (k = 0; (k < 4) && (marker < end); k++)
        {
            const ObjectEventSound *sound = (const ObjectEventSound *)(d->body + ptr(d, marker) + 4 + k * 16);

            CHECK((d->body[ptr(d, marker) + 2] == 4) && (abs((1024 + sound->pitch) * 2 - 1024 - organ_tone[k]) <= 1) && (sfx_of(sound) == STEAM_SFX) && (sound->maxVolume > 0));
            CHECK(sound->minVolDistance == 0);       /* it is everywhere: he can stand at the other pipe of cathy19 */
        }
    }

    scenario = "a burning web has April's sound with a number that the disc does not use, one time in each bank. Nothing else of it changes";
    test_web_sound();

    scenario = "a web of a room that has moved since April moves with it";
    intro_place(&level[CATHY40], intro_of(&level[CATHY40], 7483), at);
    CHECK((at[0] == 14711 - 2708) && (at[1] == 0) && (at[2] == 0));
    intro_place(&level[CATHY69], intro_of(&level[CATHY69], 7486), at);
    CHECK((at[0] == 0) && (at[1] == 27403 - 27) && (at[2] == 9598 - 1554));

    scenario = "the bricks and the torch are there";
    CHECK(has_object(&level[CATHY67], "scbrick") && (intro_of(&level[CATHY67], 7489) != 0) && has_object(&level[CATHY68], "hndtrch") && (intro_of(&level[CATHY68], 7490) != 0));

    scenario = "the block puzzle has two torches with numbers of their own, each in a holder and on a plate that is not drawn";
    CHECK(has_object(puzzle, "hndtrch") && (g32(puzzle, T(puzzle) + T_NUMINTROS) == plan[CATHY13].objects + 2));

    for (i = 0; i < 2; i++)
    {
        const long torch = find_intro(puzzle, "hndtrch", i + 1);
        Piece4 plate, holder;
        int shift[3];

        CHECK((torch != 0) && (g32(puzzle, torch + I_ID) == 7661 + i));
        intro_place(puzzle, torch, at);

        for (k = 0; k < 3; k++)
        {
            shift[k] = at[k] - held_torch[0].at[k];
        }

        CHECK((has_face(puzzle, &torch_corner[PLATE], shift) == 1) && (has_face(puzzle, &torch_corner[HOLDER], shift) == 1) && !has_face(puzzle, &torch_corner[TORCH_WALL], shift));
        plate = moved_piece(&torch_corner[PLATE], shift);
        holder = moved_piece(&torch_corner[HOLDER], shift);

        for (k = 0; k < 2; k++)
        {
            CHECK((g16(puzzle, face_of(puzzle, &plate, k) + F_FLAGS) & 4) && !(g16(puzzle, face_of(puzzle, &holder, k) + F_FLAGS) & 4));
        }
    }

    scenario = "an old save of the block puzzle has a record for each terrain group";
    CHECK(g32(puzzle, T(puzzle) + T_NUMTREES) == plan[CATHY13].groups + 2);

    scenario = "the Pinnacle finds the variable of each web, and no two webs have one";

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        const char *name = cathedral_web(i, &variable);

        CHECK((strcmp(name, plan[web_room[i]].name) == 0) && (variable >= 0) && (variable < 5));

        for (k = 0; k < i; k++)
        {
            CHECK((strcmp(cathedral_web(k, &other), name) != 0) || (other != variable));
        }
    }
}

/* --- rooms that are not as expected --- */

static void no_wall(void) { move_corner(APRIL_CATHY38, NEAR_PIPE, 9000); move_corner(APRIL_CATHY38, FAR_PIPE, 9000); }
static void no_touch(void) { other_number(APRIL_CATHY69, 301); }
static void no_ring(void) { other_number(APRIL_CATHY65, 203); }
static void no_corner(void) { p16(&level[CATHY67], ptr(&level[CATHY67], T(&level[CATHY67]) + T_VERTICES) + ((COUNT(hall67) - 2) * 4 + 2) * VERTEX_SIZE, 1); }
static void other_floor(void) { p16(&level[CATHY65], ptr(&level[CATHY65], T(&level[CATHY65]) + T_VERTICES) + (SEAM * 4 + 1) * VERTEX_SIZE, 1); }
static void no_web(void) { rename_object(APRIL_CATHY19, "WEB", 2); }
static void no_steam(void) { p32(&level[CATHY38], ptr(&level[CATHY38], L_SOUND_LIST) + SFXMKR_ID, 1); }
static void no_brick(void) { rename_object(APRIL_CATHY67, "scbrick", 1); }
static void no_torch(void) { rename_object(APRIL_CATHY68, "hndtrch", 0); }
static void no_holder(void) { p16(&level[TORCH_CATHY69], find_tree(&level[TORCH_CATHY69], 5) + TREE_ID, 9); }
static void no_plate(void) { p16(&level[TORCH_CATHY69], find_tree(&level[TORCH_CATHY69], 3) + TREE_ID, 9); }
static void no_held_torch(void) { rename_object(TORCH_CATHY69, "hndtrch", 0); }
static void no_wind(void) { sounds[CATHY38].smf[0x10 + 0x18 + WAVE] = 1; }
static void no_web_wave(void) { sounds[APRIL_CATHY69].smf[0x10] = 1; }
static void other_clip(void) { drm_free(&level[WEB]); web_object(&level[WEB], 163); }
static void no_gate(void) { memcpy(entry_at(&level[APRIL_CATHY68], 4), entry_at(&level[APRIL_CATHY68], 0), ENTRY_SIZE); }

static void test_refusals(void)
{
    static const Spoiled row[] =
    {
        { "no pipe", no_wall, "wall" }, { "no trigger in a pipe", no_touch, "triggers" }, { "no doorway in the ring", no_ring, "doorway" }, { "another glass wall", no_corner, "walls round" },
        { "another floor", other_floor, "floor" }, { "a web less", no_web, "web" }, { "no steam", no_steam, "sounds" }, { "no wind", no_wind, "sounds" },
        { "no sound of a web", no_web_wave, "sounds" }, { "another web", other_clip, "sounds of April's web" }, { "no bricks", no_brick, "bricks" }, { "no torch", no_torch, "torch" },
        { "no holder", no_holder, "holder" }, { "no plate under the torch", no_plate, "holder" }, { "a holder with no torch", no_held_torch, "holder" },
        { "another gate", no_gate, "textures" }
    };

    check_spoiled(row, COUNT(row));
}

int main(void)
{
    test_walls();
    test_light();
    CHECK(make_way() == NULL);
    test_pictures();
    test_webs();
    test_organ();
    test_blast();
    test_objects();
    test_refusals();
    free_units();
    free_rooms();
    printf("PASS cathedral pipes\n");

    return 0;
}
