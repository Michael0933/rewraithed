/* uncut_undercity.c: the Undercity in the Human Citadel. The test makes small
 * rooms with the doorways, textures and scripts that the builder looks for.
 * city9 has the April prototype's layout and the pipe's two rooms have
 * February's. proto_convert.c converts them. The built rooms go through the
 * game's loader (LOAD_RelocBinaryData), and the game's code crosses their
 * triggers (COLLIDE.c). A moved save (port/tests/game/saved_room.c) of the disc's city9 goes
 * into the built one (SAVEINFO.c, INSTANCE.c). The rooms that move the camera run
 * their events (EVENT.c) on the game's camera (CAMERA.c).
 *
 * uncut_undercity_rooms.c is included, for its table of images. Each room has
 * the images that the table looks for, of random colours. */
#include "../../../src/uncut/uncut_undercity_rooms.c"
#include "../../common/check.h"
#include "../common/fog.h"
#include "../common/image_moves.h"
#include "../common/small_room.h"
#include "Game/CAMERA.h"
#include "Game/COLLIDE.h"
#include "Game/EVENT.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include <math.h>

GameTracker gameTrackerX;
long DoMainMenu;
long cameraMode;
void SAVE_Init_psx(GameTracker *gt);
long EVENT_DoTGroupAction(TGroupObject *terrainGroup, StackType *operand2);

char *MEMPACK_Malloc(unsigned long size, unsigned char type)
{
    (void)type;
    return calloc(1, size);
}

void port_daylight_restore(void)
{
}

static int noFight;     /* the fight's room is not as expected */
static int noLine;      /* nor is city9, for the scene after the fight */

/* it has its own test (priestess_scene.c) */
int priestess_fight(Drm *level, Bank *sounds)
{
    CHECK((level[HUBA4].size > 0) && (level[NIGHTA4].size > 0) && (sounds[NIGHTA4].smf[0] == NIGHTA4));
    return !noFight && (sounds[UNDRCT17].snf == NULL) && bank_seed(&sounds[UNDRCT17], &sounds[HUBA4]);
}

/* so has this one (story_lines.c) */
int story_line(Drm *d, StoryBoss boss)
{
    CHECK((g32(d, L_UNIT_ID) == hash_unit("city9")) && (boss == AFTER_PRIESTESS));

    return !noLine;
}

static int noWay;       /* the way behind it is not as expected */

/* it has its own test (under_priestess.c). It is last: undrct25 has its light and its doorway, and the camera leaves it */
const char *under_priestess(Drm *level, const LinkRoom *room, Bank *sounds, Drm *scratch)
{
    CHECK((scratch > &level[UNDRCT26]) && (scratch != &level[HUBA4]) && (sounds[HUBA4].smf[0] == HUBA4));
    CHECK((room[UNDRCT17].image != NULL) && (room[UNDRCT24].image != NULL) && (room[UNDRCT25].image != NULL) && (room[CITY9].image != NULL));
    CHECK((ptr(&level[UNDRCT25], T(&level[UNDRCT25]) + T_MORPHCOLOR) != 0) && (find_event(&level[UNDRCT25], 1) != 0));

    return noWay ? "the way is not as expected" : bank_seed(&sounds[UNDRCT25], &sounds[HUBA4]) ? NULL : "no sounds";
}

/* --- small rooms --- */

#define DOORS       4
#define PICTURES    64                      /* the most images of one room */
enum { AS_JULY, AS_APRIL, AS_FEBRUARY, AS_FEBRUARY_16 };             /* the layout of a room's structs */

static const char *const unit[UNDERCITY_FILES] =
{
    "city8", "city9", "city10", "city11", "city12", "city16", "undrct1", "undrct2", "undrct3", "undrct4", "undrct5", "undrct8",
    "undrct9", "undrct10", "undrct11", "undrct12", "undrct15", "undrct16", "undrct17", "undrct20", "undrct21", "undrct22", "undrct23", "undrct24",
    "undrct25", "undrct26", "city9", "undrct1", "undrct10", "undrct11", "undrct22", "huba4", "nighta4", "undrct3"
};

/* A doorway: its trigger's number (0: no signal), where it leads, and two
 * corners. The rectangle is flat in x or y, or nearly so. Its trigger faces the
 * higher side, or the lower one (`back`). */
typedef struct
{
    int num;
    const char *to;
    short low[3], high[3];
    int back;
} Door;

typedef struct
{
    int layout;
    Door door[DOORS];
    Picture picture[3];                     /* those that do not move */
} Room;

/* city10's doorways are not where the two rooms beside it have theirs. undrct1 and
 * undrct4 have two between them, and the upper one of undrct1 is 320 too low. */
static const Room shape[UNDERCITY_FILES] =
{
    [CITY8] = { AS_JULY, { { 1, "city1,2", { 0, 50, 0 }, { 300, 50, 400 } }, { 2, "city9,1", { 0, 0, 0 }, { 300, 0, 400 } } },
      { { 256, 0, 64, 64, 0, 208, 110, 1 << CITY8 | 1 << CITY9 }, { 272, 0, 64, 64, 0, 240, 110, 1 << CITY8 | 1 << CITY9 } } },
    [CITY9] = { AS_APRIL, { { 2, "city10,1", { 0, 900, 0 }, { 300, 900, 400 } }, { 0, NULL, { 7694, -2561, -642 }, { 8974, -2561, 629 } },
        { 3, "city10,2", { 500, 900, 0 }, { 800, 900, 400 } } } },
    [CITY10] = { AS_JULY, { { 1, "city9,2", { 70, 80, 90 }, { 370, 80, 490 }, 1 }, { 2, "city9,3", { 400, 900, 30 }, { 700, 900, 430 }, 1 },
        { 3, "city11,1", { -60, -70, -80 }, { 240, -70, 320 }, 1 } }, { { 256, 64, 64, 64, 0, 288, 110, 1 << CITY9 | 1 << CITY10 }, { 272, 0, 64, 64, 0, 240, 110, 1 << CITY9 | 1 << CITY10 } } },
    [CITY11] = { AS_JULY, { { 1, "city10,3", { 0, 2500, -500 }, { 300, 2500, -100 } }, { 0, NULL, { -660, 2342, -7144 }, { -660, 3700, -5786 } } },
      { { 256, 64, 64, 64, 0, 288, 110, 1 << CITY11 | 1 << CITY12 }, { 272, 0, 64, 64, 0, 240, 110, 1 << CITY11 | 1 << CITY12 } } },
    [CITY12] = { AS_FEBRUARY, { { 1, "city11,2", { -660, 2342, -7144 }, { -660, 3700, -5786 } }, { 98, "city16,97", { 2686, 2086, -10878 }, { 2686, 3611, -9147 } } } },
    [CITY16] = { AS_FEBRUARY, { { 97, "city12,98", { 2686, 2086, -10878 }, { 2686, 3611, -9147 } }, { 2, "undrct1,90", { 10880, -1396, -14072 }, { 10880, 1163, -12792 } } } },
    [UNDRCT1] = { AS_JULY, { { 1, "undrct2,1", { 12160, 6390, -12447 }, { 12160, 7670, -10527 }, 1 },
        { 2, "undrct4,2", { 12900, 10870, -3806 }, { 14100, 10870, -2526 }, 1 }, { 3, "undrct4,1", { 15000, 10870, -6100 }, { 16500, 10870, -4900 }, 1 },
        { 99, "undrct22,98", { 4480, 10870, -11837 }, { 12160, 10870, -287 } } },
      { { 320, 0, 64, 64, 0, 304, 110, 1 << UNDRCT1 | 1 << CITY12 | 1 << CITY16 }, { 272, 64, 64, 64, 0, 320, 110, 1 << UNDRCT1 | 1 << CITY12 | 1 << CITY16 },
        { 48, 126, 64, 63, 0, 64, 254, 1 << UNDRCT1 } } },
    [UNDRCT4] = { AS_JULY, { { 1, "undrct1,3", { 15000, 10880, -5454 }, { 16500, 10880, -4254 } }, { 2, "undrct1,2", { 12900, 10880, -2840 }, { 14100, 10880, -1560 } } } },
    [UNDRCT3] = { AS_JULY, { { 0 } }, { { 208, 63, 64, 63, 0, 384, 255, 1 << UNDRCT3 } } },
    [UNDRCT11] = { AS_JULY, { { 2, "undrct12,1", { 15300, 23000, -7700 }, { 17900, 23000, -6700 } } } },
    [UNDRCT12] = { AS_JULY, { { 1, "undrct11,2", { 15300, 23000, -7700 }, { 17900, 23000, -6700 } } }, { { 352, 63, 96, 95, 0, 432, 255, 1 << UNDRCT12 }, { 192, 0, 64, 63, 0, 240, 255, 1 << UNDRCT12 } } },
    [UNDRCT15] = { AS_JULY, { { 3, "undrct1,8", { 0, 900, 0 }, { 300, 900, 400 } }, { 4, "undrct1,9", { 300, 900, 0 }, { 600, 900, 400 } } } },
    [UNDRCT24] = { AS_JULY, { { 20, "undrct25,21", { 0, 0, 0 }, { 300, 0, 400 } }, { 10, "undrct17,11", { 3910, -640, 3200 }, { 5190, -640, 5120 } } },
      { { 352, 0, 64, 64, 0, 448, 110, 1 << UNDRCT24 }, { 368, 0, 64, 64, 0, 464, 110, 1 << UNDRCT24 } } },
    [UNDRCT25] = { AS_JULY, { { 21, "undrct24,20", { 0, 0, 0 }, { 300, 0, 400 } }, { 22, "city9,23", { 0, 2203, 0 }, { 1280, 2203, 1271 } } },
      { { 320, 0, 64, 64, 0, 304, 110, 1 << CITY9 | 1 << UNDRCT25 }, { 336, 0, 64, 64, 0, 320, 110, 1 << CITY9 | 1 << UNDRCT25 } } },
    [UNDRCT22] = { AS_JULY, { { 98, "undrct1,99", { 4480, 10879, -11831 }, { 12160, 10879, -281 } } }, { { 352, 0, 64, 64, 0, 448, 110, 1 << UNDRCT22 }, { 368, 0, 64, 64, 0, 464, 110, 1 << UNDRCT22 } } },
    [UNDRCT17] = { AS_JULY, { { 11, "undrct24,10", { 0, 0, 0 }, { 300, 0, 400 } } } },
    [FEB_UNDRCT1] = { AS_FEBRUARY_16 }, [FEB_UNDRCT10] = { AS_FEBRUARY_16 }, [FEB_UNDRCT11] = { AS_FEBRUARY_16 }, [FEB_UNDRCT22] = { AS_FEBRUARY_16 }, [FEB_UNDRCT3] = { AS_FEBRUARY_16 },
    [UNDRCT23] = { AS_JULY, { { 0 } }, { { 0, 128, 64, 63, 0, 416, 255, 1 << UNDRCT23 | 1 << UNDRCT26 }, { 496, 129, 64, 63, 0, 80, 254, 1 << UNDRCT23 | 1 << UNDRCT26 } } }
};

/* the doorway in the pipe, in undrct1 and in city16 */
static const Door ring[2] =
{
    { 90, "city16,2", { 7190, 6434, -12447 }, { 7320, 7708, -11167 } }, { 2, "undrct1,90", { 7830, -712, -14072 }, { 7960, 562, -12792 }, 1 }
};

/* the pictures of a room: those that stay, then those of the builder's tables. Returns their count. */
static int pictures_of(int room, Picture *list)
{
    int n = 0, i;

    if (room >= UNDERCITY_ROOMS)
    {
        return 0;               /* a room that gives only sounds, or the alcove's light */
    }

    for (i = 0; (i < 3) && (shape[room].picture[i].w != 0); i++)
    {
        list[n++] = shape[room].picture[i];
    }

    for (i = 0; i < COUNT(moves); i++)
    {
        const ImageMove *m = &moves[i];

        if (m->of & (1 << room))
        {
            list[n++] = (Picture){ m->x, m->y, m->w, m->h, m->mode, m->clutX, m->clutY, m->rooms };
        }
    }

    for (i = 0; i < COUNT(copies); i++)
    {
        const SharedImage *c = &copies[i];
        int mode = (c->colours == 0) ? 2 : (c->colours == 256);

        if (c->from == room)
        {
            list[n++] = (Picture){ c->x, c->y, c->w * (4 >> mode), c->h, mode, c->clutX, c->clutY, 1 << room | c->rooms };
        }
    }

    CHECK(n <= PICTURES);

    return n;
}

static Drm rooms[UNDERCITY_FILES];
static unsigned short blocks[UNDERCITY_FILES][BLOCK_H][BLOCK_W];
static int missing, cut;                /* a file that is not there, one that ends early */

/* where a field of the July build's Level and Terrain is in another layout */
static long level_at(int layout, long field)
{
    static const struct { long first, by; } moved[][2] = { [AS_APRIL] = { { 0xE8, 8 }, { 0x1000, 0 } }, [AS_FEBRUARY] = { { 0x50, 8 }, { 0xF0, 8 } },
        [AS_FEBRUARY_16] = { { 0x50, 4 }, { 0xF0, 8 } } };

    if (layout != AS_JULY)
    {
        field -= ((field >= moved[layout][0].first) ? moved[layout][0].by : 0) + ((field >= moved[layout][1].first) ? moved[layout][1].by : 0);
    }

    return field;
}

static long terrain_at(int layout, long field)
{
    return ((layout == AS_JULY) || (field < 0x3C)) ? field : field + 8;
}
/* where a list of a room's terrain starts */
static long list_of(int room, long field)
{
    Drm *d = &rooms[room];

    return g32(d, g32(d, 0) + terrain_at(shape[room].layout, field));
}


static int entry_size(int layout) { return (layout >= AS_FEBRUARY) ? ENTRY_SIZE + 4 : ENTRY_SIZE; }

static void put_vertex(Drm *d, long vertices, int v, int x, int y, int z)
{
    long at = vertices + v * VERTEX_SIZE;

    p16(d, at, x);
    p16(d, at + 2, y);
    p16(d, at + 4, z);
    p32(d, at + 8, 0x01020300 + v);
}

static void put_face(Drm *d, long face, int a, int b, int c, int normal, int signal)
{
    p16(d, face, a);
    p16(d, face + 2, b);
    p16(d, face + 4, c);
    p16(d, face + 8, normal);
    p16(d, face + 10, signal);
}

static int flat_axis(const Door *door) { return (door->high[0] - door->low[0] < door->high[1] - door->low[1]) ? 0 : 1; }

/* two faces with four vertices, from the number `v` on */
static void put_door(Drm *d, long face, long vertices, int v, const Door *door, int signal)
{
    static const int corner[4][2] = { { 0, 0 }, { 0, 1 }, { 1, 1 }, { 1, 0 } };
    int flat = flat_axis(door), k;

    for (k = 0; k < 4; k++)
    {
        int across = corner[k][0] ? door->high[1 - flat] : door->low[1 - flat];

        put_vertex(d, vertices, v + k, flat ? across : door->low[0], flat ? door->low[1] : across,
            corner[k][1] ? door->high[2] : door->low[2]);
    }

    for (k = 0; k < 2; k++, face += FACE_SIZE)
    {
        put_face(d, face, v, v + 1 + k, v + 2 + k, (door->back ? -1 : 1) * (2 - flat), signal);
        d->body[face + 6] = 0x44;
    }
}

/* --- the wall of undrct1: 4 columns of 3 rows, in two leaves that each have a floor --- */

#define COLUMNS         4
#define WALL_VERTICES   ((COLUMNS + 1) * 4)
#define FLOOR           WALL_VERTICES       /* the first vertex of the two floors */
#define ROOM_VERTICES   (DOORS * 4 + FLOOR + 6)
#define WALL_FACES      13

static const short wall_y[COLUMNS + 1] = { 5747, 6384, 7024, 7664, 8309 };
static const short wall_z[4] = { -12447, -11807, -11168, -10527 };

/* A leaf's faces: a column and a row, or the floor (-1). The last two faces
 * of the leaf go away with the mouth. So do two others, and a face of the upper
 * row and the floor take their places. */
static const signed char wall_faces[WALL_FACES][2] =
{
    { 0, 1 }, { 0, 1 }, { 1, 1 }, { 1, 1 }, { 0, 0 }, { 0, 0 }, { 0, 2 }, { 0, 2 }, { 1, 2 }, { 1, 2 }, { -1, 0 }, { 1, 0 }, { 1, 0 }
};

static void put_wall(Drm *d, long list, long vertices, int v)
{
    int i, column, row;

    /* its middle bulges back from its edges, and the row over the mouth has a dip */
    for (i = 0; i < WALL_VERTICES; i++)
    {
        column = i % (COLUMNS + 1);
        row = i / (COLUMNS + 1);
        put_vertex(d, vertices, v + i, ((column % COLUMNS != 0) && ((row == 1) || (row == 2))) ? 10215 : 10240, wall_y[column],
            wall_z[row] - ((column == 2) && (row == 2)) * 10);
    }

    for (i = 0; i < 6; i++)
    {
        put_vertex(d, vertices, v + FLOOR + i, (i % 3 == 0) ? 10240 : 12160, wall_y[i / 3 * 2 + (i % 3 == 2) * 2], -12447);
    }

    for (i = 0; i < 2 * WALL_FACES; i++)
    {
        const signed char *at = wall_faces[i % WALL_FACES];
        int upper = (i % WALL_FACES > 0) && (at[0] == at[-2]) && (at[1] == at[-1]);     /* the second half of a square */
        int a = (at[0] < 0) ? v + FLOOR + i / WALL_FACES * 3 : v + at[1] * (COLUMNS + 1) + at[0] + i / WALL_FACES * 2;

        if (at[0] < 0)
        {
            put_face(d, list + i * FACE_SIZE, a, a + 1, a + 2, 100 + i, 0);
        }
        else
        {
            put_face(d, list + i * FACE_SIZE, a, upper ? a + COLUMNS + 2 : a + 1, upper ? a + COLUMNS + 1 : a + COLUMNS + 2, 100 + i, 0);
        }
    }
}

/* a leaf with `n` faces from `face` on, and the bounds of their vertices */
static void put_leaf(Drm *d, long leaf, long face, int n, long vertices)
{
    int box[6] = { 0x7FFF, 0x7FFF, 0x7FFF, -0x7FFF, -0x7FFF, -0x7FFF }, i, k;

    for (i = 0; i < n * 3; i++)
    {
        long v = vertices + g16(d, face + i / 3 * FACE_SIZE + i % 3 * 2) * VERTEX_SIZE;

        for (k = 0; k < 3; k++)
        {
            int c = g16(d, v + k * 2);

            box[k] = (c < box[k]) ? c : box[k];
            box[3 + k] = (c > box[3 + k]) ? c : box[3 + k];
        }
    }

    point_at(d, leaf + 8, face);
    p16(d, leaf + 0xC, n);
    p16(d, leaf + 0xE, 2);
    put_bounds(d, leaf, box);
}

/* the triangle of the pipe's roof in city16 that faces out of the pipe */
static const short roof[3][3] = { { 7943, 374, -12979 }, { 7895, -75, -12792 }, { 8432, -116, -12792 } };

/* a triangle of the pipe's elbow, in front of city12's doorway to the cistern */
static const short elbow[3][3] = { { -1000, 2500, -7000 }, { -1000, 3500, -7000 }, { -2000, 3000, -6000 } };

/* A triangle of wall beside city9's arch, one beside undrct17's doorway, and one of each railing, where February has it */
static const short arch_side[3][3] = { { 8000, -2500, 0 }, { 8400, -2500, 0 }, { 8400, -2500, 400 } };
static const short upper_side[3][3] = { { 0, 50, 0 }, { 300, 50, 0 }, { 300, 50, 400 } };
static const short rail1[3][3] = { { 9000, 3010, -6041 }, { 9600, 3010, -6041 }, { 9600, 3010, -5721 } };
static const short rail22[3][3] = { { 5000, 12000, -6041 }, { 5600, 12000, -6041 }, { 5600, 12000, -5721 } };
/* A triangle of the wall over the doorway from undrct1 to undrct4. That room has the last corner too. */
static const short over_door[3][3] = { { 12500, 10870, -2000 }, { 13400, 10870, -1700 }, { 14300, 10870, -2000 } };
static const short over_door4[3][3] = { { 14300, 10880, -1354 }, { 15000, 10880, -1354 }, { 15000, 10880, -900 } };
/* A half of a tile at the top of the walls, in each half of the chamber */
static const short top1[3][3] = { { 5000, 9000, -927 }, { 5640, 9000, -287 }, { 5000, 9000, -287 } };
static const short top22[3][3] = { { 5000, 13000, -921 }, { 5640, 13000, -281 }, { 5000, 13000, -281 } };
static const short (*const solid_at[UNDERCITY_FILES])[3] =
{
    [UNDRCT22] = top22,
    [UNDRCT4] = over_door4,
    [CITY12] = elbow, [CITY16] = roof, [CITY9] = arch_side, [UNDRCT17] = upper_side, [FEB_UNDRCT1] = rail1, [FEB_UNDRCT22] = rail22
};

/* This corner of the wall or floor bends, by `bend`, in the three rooms. February's undrct1 is at another place.
 * There the first and the last corner over the doorway to undrct4 bend too. */
#define BENT            (DOORS * 4 + FLOOR + 1)
static const short bend[3] = { 30, 40, 50 };

/* --- undrct12's bars, the end of undrct1's walkway, and the stairs --- */

#define HALL_FACES      (92 + 3)
#define HALL_VERTICES   (7 * 3)

/* The first four stand for the faces that go. They are bars with the right picture, bars that
 * show a floor, a wall that shows the bars, and a floor that shows them. The others stay: the
 * level floor inside the bars, the wall beside them, and bars at another place. */
static const short hall[HALL_VERTICES / 3][3][3] =
{
    { { 19840, 19200, -3961 }, { 20480, 19371, -3481 }, { 19840, 19200, -3481 } }, { { 20948, 19840, -3961 }, { 21120, 20480, -3481 }, { 20948, 19840, -3481 } },
    { { 19840, 21760, -3065 }, { 19840, 22400, -2841 }, { 19840, 21760, -2553 } }, { { 19840, 19840, -3481 }, { 20480, 19840, -3481 }, { 20480, 20480, -3481 } },
    { { 19840, 19200, -3961 }, { 20480, 19371, -3961 }, { 19840, 19840, -3961 } },
    { { 19840, 21760, -3481 }, { 19840, 22400, -3481 }, { 19840, 21760, -2841 } }, { { 19840, 19200, -5000 }, { 20480, 19371, -5000 }, { 19840, 19200, -4500 } }
};
#define TOP_ROWS        13      /* the tiles that go on over it, up to 8032 */
#define EDGE_FACES      (8 + 2 * TOP_ROWS)      /* undrct1's last faces */
static const short walkway[3][3] = { { 12800, 4470, -6047 }, { 13440, 4470, -6047 }, { 13440, 5110, -6047 } };
#define OVER_DOOR       (ROOM_VERTICES + 3)     /* undrct1's corners over the doorway, after the walkway's */
#define TOP_CORNERS     (OVER_DOOR + 3)         /* and those of `top1` */

enum { WALL_NORMAL = 1, FLOOR_NORMAL = 3, SLOPE_NORMAL = 4 };
enum { OWN = 0, FIRST_MOVED = 1 };                      /* the pictures of undrct12: the bars, and one that is not of them */
enum { LETS_THROUGH = 0x1000, BAR_FLAGS = 0x8001 };     /* the force goes through a face with the first one */

/* the bars' second picture, which the builder moves */
static int other_bars(void)
{
    Picture list[PICTURES];
    int n = pictures_of(UNDRCT12, list), i = 0;

    while ((i < n) && ((list[i].clutX != 160) || (list[i].clutY != 251)))
    {
        i++;
    }

    CHECK(i < n);

    return i;
}

/* which of them face `i` of the hall is, its normal and its picture */
static int hall_face(int i, int *normal, int *picture)
{
    int which = (i < 84) ? 0 : (i < 88) ? 1 : (i < 90) ? 2 : (i < 92) ? 3 : i - 92 + 4;

    *normal = ((which == 3) || (which == 4)) ? FLOOR_NORMAL : WALL_NORMAL;
    *picture = ((which == 0) || (which == 2) || (which == 6)) ? OWN : (which == 3) ? other_bars() : FIRST_MOVED;

    return which;
}

/* the stairs under a ramp of so many faces, from their lowest corner to their highest */
static const struct { int room, faces; short low[3], high[3]; } stairs[] =
{
    { UNDRCT3, 6, { 21759, 7359, -12121 }, { 23679, 8639, -11481 } }, { UNDRCT8, 16, { 2814, -1596, -4908 }, { 4734, 963, -3628 } },
    { UNDRCT9, 6, { 4791, 4483, -4761 }, { 6071, 6403, -4121 } }, { UNDRCT9, 6, { 4791, -1916, -4121 }, { 6071, 3, -3481 } },
    { UNDRCT9, 6, { 2871, 3, -4121 }, { 11191, 1283, -3481 } }, { UNDRCT9, 8, { 2871, 3203, -4121 }, { 11191, 4483, -3481 } },
    { UNDRCT9, 6, { 7991, -1916, -4121 }, { 9271, 3, -3481 } }, { UNDRCT9, 6, { 7991, 4483, -4761 }, { 9271, 6403, -4121 } },
    { UNDRCT12, 37, { 16640, 16640, -6681 }, { 20480, 19200, -4761 } }, { UNDRCT12, 6, { 21120, 18560, -5401 }, { 23680, 19840, -4761 } }
};
#define STAIR_VERTICES  12      /* four faces: the ramp's, a step, its front, and a ramp that goes on beside the stairs */

/* the faces and the vertices of a room's stairs. With a `list` they are written, from vertex `v` on */
static int put_stairs(Drm *d, int room, long list, long vertices, int v, int size)
{
    static const int normal[] = { SLOPE_NORMAL, FLOOR_NORMAL, WALL_NORMAL, SLOPE_NORMAL };
    int i, k, n = 0;

    for (i = 0; i < COUNT(stairs); i++)
    {
        const short *a = stairs[i].low, *b = stairs[i].high;
        const int middle = (a[2] + b[2]) / 2, at[STAIR_VERTICES][3] =
        {
            { a[0], a[1], a[2] }, { b[0], a[1], b[2] }, { b[0], b[1], b[2] }, { a[0], a[1], middle }, { b[0], a[1], middle }, { b[0], b[1], middle },
            { a[0], a[1], a[2] }, { a[0], b[1], a[2] }, { a[0], b[1], middle }, { a[0], a[1], a[2] }, { b[0], a[1], b[2] }, { b[0], b[1] + 640, b[2] }
        };

        if (stairs[i].room != room)
        {
            continue;
        }

        for (k = 0; (list != 0) && (k < STAIR_VERTICES); k++)
        {
            put_vertex(d, vertices, v + k, at[k][0], at[k][1], at[k][2]);
        }

        for (k = 0; (list != 0) && (k < stairs[i].faces + 3); k++)
        {
            int which = MAX(k - stairs[i].faces + 1, 0), corner = v + which * 3;

            put_face(d, list + (n + k) * FACE_SIZE, corner, corner + 1, corner + 2, normal[which], FIRST_MOVED * size);
        }

        n += stairs[i].faces + 3;
        v += STAIR_VERTICES;
    }

    return n;
}

/* Squares of floor and wall. For each lever's step: the floor under it, the side of the curb, the curb's top and the
 * floor on the other side. For undrct3: the wall that shuts the alcove, which goes, and the one beside it. For February's: the back of the alcove. */
static const struct { int room; short low[3], high[3]; } tile[] =
{
    { UNDRCT5, { 12800, 23040, -4121 }, { 13440, 23680, -4121 } }, { UNDRCT5, { 13440, 23040, -4121 }, { 13440, 23680, -3961 } },
    { UNDRCT5, { 13440, 23040, -3961 }, { 14080, 23680, -3961 } }, { UNDRCT5, { 12160, 23040, -4121 }, { 12800, 23680, -4121 } },
    { UNDRCT12, { 15360, 21760, -6681 }, { 16000, 22400, -6681 } }, { UNDRCT12, { 15360, 22400, -6681 }, { 16000, 22400, -6521 } },
    { UNDRCT12, { 15360, 22400, -6521 }, { 16000, 23040, -6521 } }, { UNDRCT12, { 14720, 21760, -6681 }, { 15360, 22400, -6681 } },
    { UNDRCT3, { 21119, 6079, -12121 }, { 21119, 6719, -11481 } }, { UNDRCT3, { 21119, 5439, -12121 }, { 21119, 6079, -11481 } },
    { FEB_UNDRCT3, { 20479, 6079, -12121 }, { 20479, 6719, -11481 } },
    /* the rest of the wall round the alcove, and one square that is not beside it */
    { UNDRCT3, { 21119, 6719, -12121 }, { 21119, 7360, -11481 } }, { UNDRCT3, { 21119, 5439, -11481 }, { 21119, 6079, -10841 } }, { UNDRCT3, { 21119, 6079, -11481 }, { 21119, 6719, -10841 } },
    { UNDRCT3, { 21119, 6719, -11481 }, { 21119, 7360, -10841 } }, { UNDRCT3, { 21119, 4799, -12121 }, { 21119, 5439, -11481 } }
};

static const short alcove_block[3] = { 20800, 6410, -12130 };       /* this test's place */

/* the axis that a flat box has no length on */
static int flat_of(const short low[3], const short high[3]) { return (low[0] == high[0]) ? 0 : (low[1] == high[1]) ? 1 : 2; }

/* the faces of a room's squares, two for each, from vertex `v` on. With a `list` they are written */
static int put_tiles(Drm *d, int room, long list, long vertices, int v, int size)
{
    static const int normal[] = { 2, WALL_NORMAL, FLOOR_NORMAL };
    int i, k, n = 0;

    for (i = 0; i < COUNT(tile); i++)
    {
        const short *a = tile[i].low, *b = tile[i].high;
        const int flat = flat_of(a, b);

        if (tile[i].room != room)
        {
            continue;
        }

        for (k = 0; (list != 0) && (k < 4); k++)
        {
            const int far = (k == 1) || (k == 2), up = (k >= 2);

            put_vertex(d, vertices, v + n * 2 + k, (flat != 0) && far ? b[0] : a[0], (flat == 1) ? a[1] : ((flat == 0) ? far : up) ? b[1] : a[1], (flat != 2) && up ? b[2] : a[2]);
        }

        for (k = 0; (list != 0) && (k < 2); k++)
        {
            put_face(d, list + (n + k) * FACE_SIZE, v + n * 2, v + n * 2 + 1 + k, v + n * 2 + 2 + k, normal[flat], FIRST_MOVED * size);
        }

        n += 2;
    }

    return n;
}

/* --- water --- */

enum { CROSS, TOWER, RING, SHEET };     /* a tower's tiles without its four corners, all of them, those round the middle tower, one tile */
#define WATER_Z         (-11176)
#define RING_X          8325
#define RING_Y          7030
#define CROSS_FACES     48              /* each tile has two faces for each side */
#define CORNER_FACES    8
#define SHEETS          (int)COUNT(sheet)

/* the sheets of a group are beside each other */
static const struct { int room, group, kind; short x, y; signed char sort; } sheet[] =
{
    { UNDRCT1, 2, CROSS, 12165, 630, 0 }, { UNDRCT1, 2, TOWER, 12165, 5750, 0 }, { UNDRCT1, 4, TOWER, 12200, 630, 0 }, { UNDRCT1, 5, RING, RING_X, RING_Y, 0 },
    { UNDRCT22, 1, SHEET, 5000, 12000, 0 }, { UNDRCT2, 1, SHEET, 0, 0, -50 }, { UNDRCT3, 1, SHEET, 0, 0, -25 }, { UNDRCT3, 1, SHEET, 640, 0, 16 },
    { UNDRCT4, 5, SHEET, 0, 0, -48 }, { UNDRCT20, 1, SHEET, 0, 0, -50 }, { UNDRCT21, 1, SHEET, 0, 0, -48 }
};
static const int sheet_corners[] = { 25, 25, 32, 4 };

/* A tile that Raziel sees from over the water and from below. Returns the number of faces. */
static int put_water_face(Drm *d, long list, int n, int a, int b, int c, int sort)
{
    int side;

    for (side = 0; (list != 0) && (side < 2); side++)
    {
        long face = list + (n + side) * FACE_SIZE;

        put_face(d, face, a, side ? c : b, side ? b : c, side ? -FLOOR_NORMAL : FLOOR_NORMAL, 0);
        d->body[face + 6] = 8;
        d->body[face + 7] = (unsigned char)sort;
    }

    return 2;
}

/* the faces and the corners of sheet `i`. With a `list` they are written, from corner `v` on */
static int put_sheet(Drm *d, int i, long list, long vertices, int v)
{
    const int kind = sheet[i].kind, wide = (kind == SHEET) ? 2 : 5, sort = sheet[i].sort;
    int n = 0, k, x, y;

    for (k = 0; (list != 0) && (k < sheet_corners[kind]); k++)
    {
        double angle = k * 3.14159265 / 8, far = (k < 16) ? 1920 : 2560;

        x = (kind == RING) ? (int)(cos(angle) * far) : k % wide * 640;
        y = (kind == RING) ? (int)(sin(angle) * far) : k / wide * 640;
        put_vertex(d, vertices, v + k, sheet[i].x + x, sheet[i].y + y, WATER_Z);
        p32(d, vertices + (v + k) * VERTEX_SIZE + 8, (sheet[i].room == UNDRCT1) ? 0x027E7E7E : (sheet[i].room == UNDRCT22) ? 0x02646464 : 0x02191919);
    }

    for (k = 0; (kind == RING) && (k < 16); k++)
    {
        n += put_water_face(d, list, n, v + k, v + 16 + k, v + (k + 1) % 16, sort);
    }

    for (y = 0; (kind != RING) && (y < wide - 1); y++)
    {
        for (x = 0; x < wide - 1; x++)
        {
            const int a = v + y * wide + x, corner[4] = { a, a + 1, a + wide + 1, a + wide };
            int gone = (kind == SHEET) || ((x % 3 != 0) || (y % 3 != 0)) ? -1 : (y == 0) ? x / 3 : 3 - x / 3;       /* the corner that is not there */

            if (gone < 0)
            {
                n += put_water_face(d, list, n, corner[0], corner[1], corner[2], sort);
                n += put_water_face(d, list, n, corner[0], corner[2], corner[3], sort);
            }
            else if (kind == TOWER)
            {
                n += put_water_face(d, list, n, corner[(gone + 1) % 4], corner[(gone + 2) % 4], corner[(gone + 3) % 4], sort);
            }
        }
    }

    return n;
}

static int in_spectral(int room)        /* the room has a list of spectral colours */
{
    static const int has = 1 << CITY9 | 1 << CITY12 | 1 << CITY16 | 1 << UNDRCT1 | 1 << UNDRCT3 | 1 << UNDRCT5 | 1 << UNDRCT10 | 1 << UNDRCT11 | 1 << UNDRCT12 | 1 << UNDRCT15 | 1 << UNDRCT17 | 1 << UNDRCT22 |
        1 << UNDRCT24 | 1 << FEB_UNDRCT1 | 1 << FEB_UNDRCT10 | 1 << FEB_UNDRCT11 | 1 << FEB_UNDRCT22;

    return (room == FEB_UNDRCT3) || ((room < UNDERCITY_ROOMS) && ((has >> room) & 1));
}

/* the pipe's pictures have a line that undrct1's lack */
static int lines_of(int room, const Picture *p) { return p->h + (shape[room].layout == AS_FEBRUARY); }

static void make_room(int room)
{
    const Room *s = &shape[room];
    int bends = (room == UNDRCT1) || (room == UNDRCT10) || (room == UNDRCT11), earlier = (room >= FEB_UNDRCT1) && (room <= FEB_UNDRCT11);
    int end = (s->layout == AS_JULY) ? SIGNAL_END : 60, stream = (s->layout == AS_JULY) ? SIGNAL_STREAM : 78, i, k, doors = 0;
    int leaves = (room == UNDRCT1) ? 2 : 1, first = (room == UNDRCT12) ? 1 + HALL_FACES : 1;        /* the first face of the stairs */
    int squares = first + put_stairs(NULL, room, 0, 0, 0, 0), solid = (room == UNDRCT1) ? 2 * WALL_FACES + 2 : squares + put_tiles(NULL, room, 0, 0, 0, 0), faces = solid;
    int own = ROOM_VERTICES + ((room == UNDRCT12) ? HALL_VERTICES : (room == UNDRCT1) ? 9 : 0), corners = own;
    int size = entry_size(s->layout), pictures, wet = 0, groups = 0, tiles, dry;
    Picture picture[PICTURES];
    Drm *d = &rooms[room];
    long t, units, signals, vertices, list, normals, entries, trees, leaf, names, intros;

    for (i = 0; i < COUNT(stairs); i++)
    {
        corners += (stairs[i].room == room) ? STAIR_VERTICES : 0;
    }

    tiles = corners;
    corners += put_tiles(NULL, room, 0, 0, 0, 0) * 2;

    for (dry = corners, i = 0; i < SHEETS; i++)
    {
        if (sheet[i].room == room)
        {
            wet += put_sheet(NULL, i, 0, 0, 0);
            corners += sheet_corners[sheet[i].kind];
            groups += (i == 0) || (sheet[i - 1].room != room) || (sheet[i - 1].group != sheet[i].group);
        }
    }

    faces += wet;

#define LEVEL(f)    level_at(s->layout, offsetof(Level, f))
#define TERRAIN(f)  (t + terrain_at(s->layout, f))
    drm_free(d);
    memset(d, 0, sizeof(*d));
    append(d, sizeof(Level));
    t = append(d, sizeof(Terrain) + 8);
    point_at(d, 0, t);
    p32(d, LEVEL(streamUnitID), (s->layout >= AS_FEBRUARY) ? 60 + room : hash_unit(unit[room]));

    for (i = 0; i < 4; i++)         /* where each fog ends, then where it starts */
    {
        long fog = (i == 0) ? LEVEL(fogFar) : (i == 1) ? LEVEL(spectralFogFar) : (i == 2) ? LEVEL(waterFogFar) : LEVEL(holdFogFar);

        p16(d, fog, (room == UNDRCT12) ? 20000 : (room == UNDRCT1) ? 8000 : 7000);
        p16(d, fog + 2, (room == UNDRCT12) ? 19999 : (room == UNDRCT1) ? 6000 : 5000);
    }

    signals = append(d, DOORS * 40);
    units = append(d, 4 + DOORS * PORTAL_SIZE);
    vertices = append(d, corners * VERTEX_SIZE);
    list = append(d, (solid + wet + DOORS * 2) * FACE_SIZE);
    normals = append(d, (100 + 2 * WALL_FACES) * 6);       /* the wall's faces have numbers in place of normals */
    p16(d, normals + 6 + 2, 4096);
    p16(d, normals + 12, 4096);
    p16(d, normals + FLOOR_NORMAL * 6 + 4, 4096);
    p16(d, normals + SLOPE_NORMAL * 6, -1832);
    p16(d, normals + SLOPE_NORMAL * 6 + 4, 3663);
    put_wall(d, (room == UNDRCT1) ? list : append(d, FACE_SIZE * 2 * WALL_FACES), vertices, DOORS * 4);

    if (room != UNDRCT1)
    {
        put_face(d, list, DOORS * 4 + FLOOR, DOORS * 4 + FLOOR + 1, DOORS * 4 + FLOOR + 2, 1, ((room == CITY16) ? 3 : 1) * size);
    }

    for (i = 0; (room == UNDRCT1) && (i < 3); i++)
    {
        put_vertex(d, vertices, ROOM_VERTICES + i, walkway[i][0], walkway[i][1], walkway[i][2]);
        put_vertex(d, vertices, OVER_DOOR + i, over_door[i][0], over_door[i][1], over_door[i][2]);
        put_vertex(d, vertices, TOP_CORNERS + i, top1[i][0], top1[i][1], top1[i][2]);
    }

    if (room == UNDRCT1)            /* the second one is in no leaf */
    {
        put_face(d, list + 2 * WALL_FACES * FACE_SIZE, TOP_CORNERS, TOP_CORNERS + 1, TOP_CORNERS + 2, 1, 0);
        put_face(d, list + (2 * WALL_FACES + 1) * FACE_SIZE, OVER_DOOR, OVER_DOOR + 1, OVER_DOOR + 2, 1, 0);
    }

    for (i = 0; (room == UNDRCT12) && (i < HALL_VERTICES); i++)
    {
        const short *at = hall[i / 3][i % 3];

        put_vertex(d, vertices, ROOM_VERTICES + i, at[0], at[1], at[2]);
    }

    for (i = 0; (room == UNDRCT12) && (i < HALL_FACES); i++)
    {
        int normal, shows, v = ROOM_VERTICES + hall_face(i, &normal, &shows) * 3;

        put_face(d, list + (1 + i) * FACE_SIZE, v, v + 1, v + 2, normal, shows * size);
    }

    put_stairs(d, room, list + first * FACE_SIZE, vertices, own, size);
    put_tiles(d, room, list + squares * FACE_SIZE, vertices, tiles, size);

    for (i = 0; (room == FEB_UNDRCT3) && (i < 4); i++)      /* each corner of the alcove has a light of its own */
    {
        p32(d, vertices + (tiles + i) * VERTEX_SIZE + 8, 0x01212223 + i * 0x101010);
    }

    for (i = 0; (solid_at[room] != NULL) && (i < 3); i++)
    {
        const short *at = solid_at[room][i];

        put_vertex(d, vertices, DOORS * 4 + FLOOR + i, at[0], at[1], at[2]);

        if (room == CITY16)         /* a bright spot */
        {
            p32(d, vertices + (DOORS * 4 + FLOOR + i) * VERTEX_SIZE + 8, 0x01024650);
        }
        else if (room == CITY9)     /* light of its own, as undrct17 has it: red, and blue there */
        {
            p32(d, vertices + (DOORS * 4 + FLOOR + i) * VERTEX_SIZE + 8, 0x010032C8);
        }
        else if (room == UNDRCT17)
        {
            p32(d, vertices + (DOORS * 4 + FLOOR + i) * VERTEX_SIZE + 8, 0x01C83200);
        }
    }

    for (i = 0; (i < DOORS) && (s->door[i].high[2] != s->door[i].low[2]); i++, faces += 2)
    {
        const Door *door = &s->door[i];
        long signal = signals + doors * 40, portal = units + 4 + doors * PORTAL_SIZE;

        put_door(d, list + faces * FACE_SIZE, vertices, i * 4, door, door->num ? doors * 40 : 0xFFFF);

        if (door->num != 0)
        {
            p32(d, signal, 1);
            p32(d, signal + 4, door->num);
            p32(d, signal + 8, stream);
            p32(d, signal + 12, door->num);
            p32(d, signal + 16, 77);
            set_name16(d, signal + 20, door->to);
            p32(d, signal + 36, end);
            set_name16(d, portal, door->to);
            p32(d, portal + 0x10, door->num);
            p32(d, portal + 0x14, 77);

            for (k = 0; k < 3; k++)
            {
                p16(d, portal + 0x18 + k * 2, door->low[k]);
                p16(d, portal + 0x20 + k * 2, door->high[k]);
            }

            for (k = 0; k < 6; k++)
            {
                memcpy(d->body + portal + 0x2C + k * 8, d->body + vertices + (i * 4 + ((k % 3) ? k % 3 + k / 3 : 0)) * VERTEX_SIZE, 6);
            }

            doors++;
        }
    }

    p32(d, units, doors);
    point_at(d, LEVEL(SignalListStart), signals);
    point_at(d, LEVEL(SignalListEnd), signals + doors * 40);
    point_at(d, TERRAIN(T_SIGNALS), signals);
    point_at(d, TERRAIN(T_PORTALS), units);
    point_at(d, TERRAIN(T_VERTICES), vertices);
    p32(d, TERRAIN(T_NUMVERTICES), corners);
    point_at(d, TERRAIN(T_FACES), list);
    p32(d, TERRAIN(T_NUMFACES), faces);
    point_at(d, TERRAIN(offsetof(Terrain, normalList)), normals);
    p32(d, TERRAIN(T_NUMNORMALS), 100 + 2 * WALL_FACES);

    /* the spectral realm's normals and colours, which follow the faces and the vertices, and its bends */
    if (in_spectral(room))
    {
        point_at(d, TERRAIN(T_MORPHNORMALS), append(d, faces * 2));
        point_at(d, TERRAIN(T_MORPHCOLOR), append(d, corners * 2));

        for (i = 0; i < faces; i++)
        {
            p16(d, g32(d, TERRAIN(T_MORPHNORMALS)) + i * 2, 1000 + g16(d, list + i * FACE_SIZE + 8));
        }

        for (i = 0; i < corners; i++)
        {
            p16(d, g32(d, TERRAIN(T_MORPHCOLOR)) + i * 2, (room == CITY9) ? 20 : (room == UNDRCT17) ? 20 << 10 : (i < dry) ? 2000 + i : ((room == UNDRCT1) ? 20 : 16) * 0x421);
        }
    }

    if (bends || earlier)
    {
        static const short from[3] = { 0, 10, 6 };
        /* undrct1's floor, which the others have too, and its wall */
        const short *const place[3] = { (const short[]){ 12160, 5747, -12447 }, over_door[0], over_door[2] };
        int moved = !earlier ? 0 : (room == FEB_UNDRCT1) ? 3 : 1;
        long moves = append(d, 4 * MORPH_SIZE);

        for (i = 0; i < moved; i++)
        {
            for (k = 0; k < 3; k++)
            {
                p16(d, moves + i * MORPH_SIZE + k * 2, bend[k]);
                p16(d, moves + i * MORPH_SIZE + 8 + k * 2, place[i][k] + ((room == FEB_UNDRCT1) ? from[k] : 0));
            }

            p16(d, moves + i * MORPH_SIZE + 6, BENT);
        }

        p16(d, moves + moved * MORPH_SIZE + 6, -1);
        point_at(d, TERRAIN(T_MORPHDIFF), moves);
    }

    entries = append(d, PICTURES * size);

    pictures = pictures_of(room, picture);

    for (i = 0; i < pictures; i++)
    {
        put_picture(d->body + entries + i * size, &picture[i], lines_of(room, &picture[i]));
        p16(d, entries + i * size + offsetof(TextureFT3, attr), (room != UNDRCT12) ? 0x8000 : ((i == OWN) || (i == other_bars())) ? BAR_FLAGS | LETS_THROUGH : BAR_FLAGS);
    }

    point_at(d, TERRAIN(T_TEXSTART), entries);
    point_at(d, TERRAIN(T_TEXEND), entries + pictures * size);

    /* the tree that shows, those of the water, and the tree of the signals */
    trees = append(d, (groups + 2) * TREE_SIZE);
    leaf = append(d, (leaves + groups + 1) * LEAF_SIZE);
    point_at(d, TERRAIN(T_TREES), trees);
    p32(d, TERRAIN(T_NUMTREES), groups + 2);
    p16(d, trees + (groups + 1) * TREE_SIZE + 0x1A, -1);

    for (i = 0, k = 0, wet = 0; i < SHEETS; i++)
    {
        int first = wet;

        for (; (i < SHEETS) && (sheet[i].room == room); i++)
        {
            wet += put_sheet(d, i, list + (solid + wet) * FACE_SIZE, vertices, dry);
            dry += sheet_corners[sheet[i].kind];

            if ((i + 1 == SHEETS) || (sheet[i + 1].room != room) || (sheet[i + 1].group != sheet[i].group))
            {
                put_leaf(d, leaf + (leaves + k++) * LEAF_SIZE, list + (solid + first) * FACE_SIZE, wet - first, vertices);
                p16(d, trees + k * TREE_SIZE + 0x1A, sheet[i].group);
                first = wet;
            }
        }
    }

    for (i = 0; i < groups + 2; i++)
    {
        point_at(d, trees + i * TREE_SIZE, leaf + ((i > 0) ? leaves + i - 1 : 0) * LEAF_SIZE);
        point_at(d, trees + i * TREE_SIZE + 4, leaf + ((i > 0) ? leaves + i - 1 : 0) * LEAF_SIZE);
        point_at(d, trees + i * TREE_SIZE + 8, leaf + (leaves + i) * LEAF_SIZE);
    }

    for (i = 0; i < leaves; i++)
    {
        put_leaf(d, leaf + i * LEAF_SIZE, list + i * WALL_FACES * FACE_SIZE, (room == UNDRCT1) ? WALL_FACES + i : solid, vertices);
    }

    put_leaf(d, leaf + (leaves + groups) * LEAF_SIZE, list + (solid + wet) * FACE_SIZE, faces - solid - wet, vertices);
    names = append(d, 20);
    d->body[names + ((s->layout >= AS_FEBRUARY) ? 16 : 0)] = 255;
    point_at(d, LEVEL(objectNameList), names);

    if (s->layout >= AS_FEBRUARY)
    {
        set_name16(d, names, "gone");
        intros = append(d, INTRO_SIZE + 4);
        put_intro(d, intros, (room == FEB_UNDRCT3) ? "pshblk" : "raziel", 0, 12, (room == FEB_UNDRCT3) ? alcove_block : (const short[3]){ 0 });
        p32(d, LEVEL(numIntros), 1);
        point_at(d, LEVEL(introList), intros);
        p32(d, TERRAIN(offsetof(Terrain, numIntros)), 1);
        point_at(d, TERRAIN(offsetof(Terrain, introList)), intros);
    }
}

/* The hatch between undrct12 and undrct11 lies flat. put_door makes an upright one. */
#define HATCH_FAR       24900   /* its highest y */
#define HATCH_Z         (-6700)

static void lay_hatch(int room)
{
    Drm *d = &rooms[room];
    long vertices = g32(d, g32(d, 0) + T_VERTICES);
    int i;

    for (i = 0; i < 4; i++)
    {
        p16(d, vertices + i * VERTEX_SIZE + 2, ((i == 1) || (i == 2)) ? HATCH_FAR : 23000);
        p16(d, vertices + i * VERTEX_SIZE + 4, HATCH_Z);
    }
}

/* --- April's scenes --- */

#define SPEAKER         1       /* the objects of both events */
#define HOST            2
#define CLIP(n)         OBJ(SPEAKER), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(n), SET
#define PLAYER_POSE(a)  PLAYER, ATTR(ATTR_ANIMATE), ATTR(a)

#define GOES_ON         PLAYER, ATTR(ATTR_STARTCONTROL), END
#define ALL_STOP        GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END
#define ALL_GO_ON       GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END

/* The number `n` stands for a line, a pose, or an animation of Raziel's. The
 * words of the result are the same, without Raziel's statements. All enemies stop
 * until he can move again. */
static const short view[] = { DO, TIMER(4), VOICE(299), CALL(0), GOES_ON, DONE };
static const short view_built[] = { DO, ALL_STOP, TIMER(4), VOICE(381), CALL(0), ALL_GO_ON, GOES_ON, DONE };
static const short speech[] =
{
    DO, CLIP(3), PLAYER_POSE(ATTR_HOSTINSTANCE), OBJ(HOST), SET, CLIP(7), PLAYER_POSE(ATTR_ANIMATION), NUM(1), SET, VOICE(321),
    PLAYER_POSE(ATTR_PLAY), END, CLIP(11), GOES_ON, CLIP(4), DONE
};
static const short speech_built[] =
{
    DO, ALL_STOP, CLIP(17), CLIP(13), VOICE(417), CLIP(11), ALL_GO_ON, GOES_ON, CLIP(17), DONE
};

static long make_event(Drm *d, long list, int index, int number, const short *w, int n)
{
    long ev = append(d, sizeof(Event)), objects = append(d, 3 * 4), field = append(d, 4), code = append(d, 8);
    int i;

    point_at(d, list + 4 + index * 4, ev);
    p16(d, ev, number);
    p16(d, ev + 2, 3);
    d->body[ev + 4] = 1;
    point_at(d, ev + E_OBJECTS, objects);
    point_at(d, ev + E_CONDITIONS, append(d, 4));
    point_at(d, ev + E_ACTIONS, field);
    point_at(d, field, code);
    p16(d, code, n);
    point_at(d, code + 4, append(d, n * 2));

    for (i = 0; i < n; i++)
    {
        p16(d, g32(d, code + 4) + i * 2, w[i]);
    }

    /* its marker, one of the two worshippers, and an instance that no intro has */
    for (i = 0; i < 3; i++)
    {
        long ob = append(d, sizeof(EventInstanceObject));

        p16(d, ob, EVENT_ID_INSTANCE);
        p32(d, ob + 4, hash_unit("city9"));
        p32(d, ob + 8, (i == 2) ? 3214 : 3209 + i);
        point_at(d, objects + i * 4, ob);
    }

    return code;
}

static long scene_code[2];

/* The room puts the camera on a path of its own each time that Raziel enters. */
static void make_camera(int room)
{
    static const short enters[] = { IF, OBJ(0), ATTR(ATTR_CROSSED), END, ENDIF };
    static const short take[] = { DO, CAMERA(ATTR_SPLINE0), OBJ(1), SET, CAMERA(ATTR_MODE), NUM(4), SET, DONE };
    static const PathKey key[] = { { 20, { 0, 0, 0 } }, { 20, { 70, 0, 50 } }, { 0, { 90, 300, 60 } } };
    static const short base[3] = { 110, 220, 330 };
    Drm *d = &rooms[room];
    long intro = append(d, INTRO_SIZE), entered = append(d, 12), events = append(d, 4), unitID = hash_unit(unit[room]), ev;
    int object[2];

    put_path(d, intro, "campath", 1, 40 + room, base, key, COUNT(key));
    p32(d, offsetof(Level, numIntros), 1);
    point_at(d, offsetof(Level, introList), intro);
    p32(d, entered + 8, SIGNAL_END);
    point_at(d, offsetof(Level, startUnitMainSignal), entered);
    point_at(d, offsetof(Level, PuzzleInstances), events);
    ev = add_event(d, 1);
    object[0] = event_object(d, ev, EVENT_ID_SIGNAL, -5, unitID, 0);
    object[1] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unitID, 40 + room);
    add_action(d, ev, enters, COUNT(enters), take, COUNT(take), object);
}

/* The gates' scripts. undrct17's name switches that the room does not have.
 * Event 7 of undrct1 and undrct22 names a unit that no build has. Their events 2 to 4, 6
 * and 7 move the water to the height of a gate, in the last action. */
#define GONE_UNIT       (-28809)
#define OTHER_HEIGHT    1500
#define RISE(height)    OBJ(1), ATTR(ATTR_WATERMOVEZ), (height), 1, END

/* the events that move the water, with the port's height */
static const struct { int event, action; short from, to; } rises[] = { { 2, 1, 3200, 3840 }, { 3, 1, 5760, 6400 }, { 4, 1, 8320, 8960 }, { 6, 3, 3200, 3840 }, { 7, 5, 5760, 6400 } };

/* The last action of the event is now `groups` moves to `height`. Those before it move the water
 * to another height. No condition is true. */
static void add_rises(Drm *d, long ev, int action, int groups, short height, long id)
{
    static const short never[] = { IF, VARIABLE(0, 0), NUM(20), AND, ENDIF }, other[] = { DO, RISE(OTHER_HEIGHT) };
    const short rise[] = { DO, RISE(height), RISE(height), RISE(height), RISE(height), RISE(height) };
    int object[2] = { event_object(d, ev, EVENT_ID_EVENT, 1, id, 0), event_object(d, ev, EVENT_ID_TGROUP, 1, id, 0) };

    while (d->body[ev + 4] < action)
    {
        add_action(d, ev, never, COUNT(never), other, COUNT(other), object);
    }

    add_action(d, ev, never, COUNT(never), rise, COUNT(rise) - (5 - groups) * 7, object);
}

#define GATE_LEVER      830
#define GATE_BLOCK      831
#define GATE_MARKER     832
#define FAR_BLOCK       827     /* the block of undrct8 */
#define HIGH_BLOCK      835     /* the block behind undrct12's bars */
#define HIGH            2560    /* it is so much higher than the marker */
#define GATE_RISES      9       /* this test's number */
#define GATE_FALLS      5

static const struct { int room; short lever[3], block[3]; } gate[] =
{
    { UNDRCT3, { 22117, 5082, -11961 }, { 22400, 6400, -12122 } }, { UNDRCT5, { 13119, 23360, -4121 }, { 13119, 22080, -4121 } }, { UNDRCT12, { 15657, 22080, -6681 }, { 16319, 20799, -6680 } }
};

/* The lever raises the gate when it is shut (0) or comes down (5). It does not with the block
 * on the marker. As in the game's files, the first condition has no action of its own. The
 * events 2 to 5 only name the block. Event 6 shuts the gate when the block leaves the marker. */
static void add_lever(int room, const short lever_at[3], const short block_at[3])
{
    static const short raise[] = { DO, VARIABLE(1, 0), NUM(GATE_RISES), SET, DONE }, falls[] = { DO, VARIABLE(1, 0), NUM(GATE_FALLS), SET, DONE };
    static const short leaves[] = { IF, VARIABLE(1, 0), NUM(3), AND, OBJ(0), ATTR(ATTR_SWITCHOFF), NUM(1), AND, OBJ(2), ATTR(ATTR_POSITION), OBJ(3), ATTR(ATTR_POSITION), NOT_EQUAL, ENDIF };
    static const short marker_at[3] = { 1000, 0, 0 };
    Drm *d = &rooms[room];
    long id = hash_unit(unit[room]), intros = append(d, 4 * INTRO_SIZE), t = g32(d, 0), ev;
    int object[4], i, number, objects = (room == UNDRCT12) ? 4 : 3;

    put_intro(d, intros, "marker", 0, GATE_MARKER, marker_at);
    p32(d, intros + offsetof(Intro, flags), 0x4000);
    put_intro(d, intros + INTRO_SIZE, "lngswch", 0, GATE_LEVER, lever_at);
    put_intro(d, intros + 2 * INTRO_SIZE, "pshblk", 0, GATE_BLOCK, block_at);
    put_intro(d, intros + 3 * INTRO_SIZE, "pshblk", 2, HIGH_BLOCK, block_at);
    p32(d, t + offsetof(Terrain, numIntros), objects);
    point_at(d, t + offsetof(Terrain, introList), intros);
    p32(d, offsetof(Level, numIntros), objects);
    point_at(d, offsetof(Level, introList), intros);
    point_at(d, offsetof(Level, PuzzleInstances), append(d, 4));

    for (number = 1; number <= 6; number++)
    {
        ev = add_event(d, number);

        if ((number > 1) && (number < 6))
        {
            event_object(d, ev, EVENT_ID_INSTANCE, 0, id, GATE_BLOCK);
            continue;
        }

        object[0] = event_object(d, ev, EVENT_ID_INSTANCE, 0, id, GATE_LEVER);
        object[1] = event_object(d, ev, EVENT_ID_EVENT, 1, id, 0);
        object[2] = event_object(d, ev, EVENT_ID_INSTANCE, 0, id, GATE_BLOCK);
        object[3] = event_object(d, ev, EVENT_ID_INSTANCE, 0, id, GATE_MARKER);

        if (number == 6)
        {
            add_action(d, ev, leaves, COUNT(leaves), falls, COUNT(falls), object);
            continue;
        }

        for (i = 0; i <= 5; i += 5)
        {
            const short lever[] = { IF, NUM(7), NUM(7), AND, OBJ(0), ATTR(ATTR_SWITCHON), NUM(1), AND, VARIABLE(1, 0), NUM((short)i), AND, OBJ(2), ATTR(ATTR_POSITION), OBJ(3), ATTR(ATTR_POSITION), NOT_EQUAL, ENDIF };      /* 7 is 7, which the disc does not ask */

            add_action(d, ev, lever, COUNT(lever), raise, COUNT(raise), object);
        }

        cut_pointer(d, g32(d, ev + E_ACTIONS));
    }
}

/* undrct8 has the block that the force knocks off its beam. */
static void add_far_block(void)
{
    static const short at[3] = { 3770, -2551, -3641 };
    Drm *d = &rooms[UNDRCT8];
    long intros = append(d, INTRO_SIZE), t = g32(d, 0);

    put_intro(d, intros, "pshblk", 0, FAR_BLOCK, at);
    p32(d, t + offsetof(Terrain, numIntros), 1);
    point_at(d, t + offsetof(Terrain, introList), intros);
    p32(d, offsetof(Level, numIntros), 1);
    point_at(d, offsetof(Level, introList), intros);
}

#define PASSAGE_HALF    1000    /* this test's numbers */
#define PASSAGE_TIME    7
#define PASSAGE_FULL    3200    /* The passage starts 3200 under the third water of the chamber. */

/* The water of undrct4 rises when undrct5's gate opens, and falls when it shuts. */
static void make_passage(void)
{
    static const short values[2][3] = { { 1, 0, 0 }, { 0, 1, PASSAGE_HALF } };      /* event 2, then event 1: the room's state before and after, and the height */
    static const short gate[2][2] = { { 5, 0 }, { 3, 1 } };
    Drm *d = &rooms[UNDRCT4];
    long id = hash_unit("undrct4");
    int i, k;

    p16(d, g32(d, g32(d, 0) + T_TREES) + 0x1A, 1);          /* its group 1 is the water */
    point_at(d, offsetof(Level, PuzzleInstances), append(d, 4));

    for (i = 0; i < 2; i++)
    {
        long ev = add_event(d, 2 - i);
        int object[3] = { event_object(d, ev, EVENT_ID_EVENT, 1, id, 0), event_object(d, ev, EVENT_ID_EVENT, 1, hash_unit("undrct5"), 0), event_object(d, ev, EVENT_ID_TGROUP, 1, id, 0) };
        const short moves_water[] = { DO, VARIABLE(0, 0), NUM(values[i][1]), SET, OBJ(2), ATTR(ATTR_WATERMOVEZ), values[i][2], PASSAGE_TIME, END, DONE };

        for (k = 0; k < 2; k++)
        {
            const short when[] = { IF, VARIABLE(0, 0), NUM(values[i][0]), AND, VARIABLE(1, 0), NUM(gate[i][k]), AND, ENDIF };

            add_action(d, ev, when, COUNT(when), moves_water, COUNT(moves_water), object);
        }

        cut_pointer(d, g32(d, ev + E_ACTIONS));
    }
}

static void make_gates(void)
{
    static const short full[] = { IF, OBJ(0), ATTR(ATTR_VARIABLE), 0, NUM(6), 4, END, ENDIF };      /* 4: == */
    static const short lowers[] = { DO, OBJ(1), ATTR(ATTR_VARIABLE), 0, NUM(2), SET, DONE };
    static const int gate[2][2] = { { 7, 750 }, { 6, 751 } }, water[2] = { UNDRCT1, UNDRCT22 };
    Drm *d = &rooms[UNDRCT17];
    long intros = append(d, 2 * INTRO_SIZE);
    int i, k, object[2];

    point_at(d, offsetof(Level, PuzzleInstances), append(d, 4));

    for (i = 0; i < 2; i++)
    {
        strcpy((char *)d->body + intros + i * INTRO_SIZE, "plswtch");
        p32(d, intros + i * INTRO_SIZE + 0x10, 2 - i);
        p32(d, intros + i * INTRO_SIZE + 0x14, 768 + i);
        event_object(d, add_event(d, gate[i][0]), EVENT_ID_INSTANCE, 0, hash_unit("undrct17"), gate[i][1]);
    }

    p32(d, g32(d, 0) + offsetof(Terrain, numIntros), 2);
    point_at(d, g32(d, 0) + offsetof(Terrain, introList), intros);

    for (i = 0; i < 2; i++)
    {
        long ev;

        d = &rooms[water[i]];
        point_at(d, offsetof(Level, PuzzleInstances), append(d, 4));
        add_event(d, 1);
        ev = add_event(d, 7);
        object[0] = event_object(d, ev, EVENT_ID_AREA, 0, GONE_UNIT, 0);
        object[1] = event_object(d, ev, EVENT_ID_EVENT, 1, hash_unit(unit[water[i]]), 0);
        add_action(d, ev, full, COUNT(full), lowers, COUNT(lowers), object);

        for (k = 0; k < COUNT(rises); k++)
        {
            add_rises(d, (rises[k].event == 7) ? ev : add_event(d, rises[k].event), rises[k].action, i ? 2 : 5, rises[k].from, hash_unit(unit[water[i]]));
        }
    }
}

static void make_scenes(void)
{
    /* The events 1 and 2 start a scene one time. The variable 1 is the test's own. */
    static const short first[] = { IF, VARIABLE(0, 0), NUM(0), AND, ENDIF }, starts[] = { DO, VARIABLE(0, 1), NUM(7), SET, VARIABLE(0, 0), NUM(1), SET, DONE };
    Drm *d = &rooms[CITY9];
    long intros = append(d, 2 * INTRO_SIZE), list = append(d, 3 * 4), t = g32(d, 0);
    int number;

    strcpy((char *)d->body + intros, "marker");
    strcpy((char *)d->body + intros + INTRO_SIZE, "wrshp");
    p32(d, intros + 0x14, 3209);
    p32(d, intros + INTRO_SIZE + 0x14, 3210);
    p32(d, offsetof(Level, numIntros), 2);
    point_at(d, offsetof(Level, introList), intros);
    p32(d, t + offsetof(Terrain, numIntros), 2);
    point_at(d, t + offsetof(Terrain, introList), intros);
    p32(d, list, 2);
    point_at(d, offsetof(Level, PuzzleInstances), list);
    scene_code[0] = make_event(d, list, 0, -1, view, COUNT(view));
    scene_code[1] = make_event(d, list, 1, -2, speech, COUNT(speech));

    for (number = 1; number <= 2; number++)
    {
        long ev = add_event(d, number);
        int self = event_object(d, ev, EVENT_ID_EVENT, number, hash_unit("city9"), 0);

        add_action(d, ev, first, COUNT(first), starts, COUNT(starts), &self);
    }
}

/* The disc's objects that April's room gets: each is 100 from the last, in the disc's order. */
static const struct { const char *name; int num; long id; } citizen[] =
{
    { "vlgrc", 1, 4596 }, { "vlgra", 2, 4598 }, { "vlgra", 1, 4599 }, { "soul", 0, 4603 }, { "sluagh", 4, 4604 }, { "sluagh", 3, 4605 },
    { "sluagh", 2, 4606 }, { "sluagh", 1, 4607 }, { "flagcty", 5, 4581 }, { "flagcty", 4, 4580 }, { "flagcty", 3, 4579 }, { "flagcty", 2, 4578 },
    { "flagcty", 1, 4577 }, { "EAGGOTS", 1, 4625 }, { "EAGGOT", 1, 4626 }, { "banrcty", 2, 4576 }, { "banrcty", 1, 4575 }
};

/* the disc's city9: its objects, and event 2, which moves the seven flags */
static void make_citizens(void)
{
    static const short loaded[] = { IF, OBJ(0), ATTR(ATTR_CROSSED), NUM(1), AND, ENDIF };
    Drm *d = &rooms[DISC_CITY9];
    long intros = append(d, COUNT(citizen) * INTRO_SIZE), t = g32(d, 0), ev;
    short flags[7 * 7 + 3] = { DO };
    int i, n = 2;

    p32(d, offsetof(Level, numIntros), COUNT(citizen));
    point_at(d, offsetof(Level, introList), intros);
    p32(d, t + offsetof(Terrain, numIntros), COUNT(citizen));
    point_at(d, t + offsetof(Terrain, introList), intros);
    point_at(d, offsetof(Level, PuzzleInstances), append(d, 4));

    for (i = 0; i < COUNT(citizen); i++)
    {
        const short at[3] = { 100 * i, -100 * i, 7 };

        put_intro(d, intros + i * INTRO_SIZE, citizen[i].name, citizen[i].num, citizen[i].id, at);
    }

    ev = add_event(d, 2);
    event_object(d, ev, EVENT_ID_SIGNAL, -4, hash_unit("city9"), 0);

    for (i = 0; i < COUNT(citizen); i++)
    {
        if (strstr(citizen[i].name, "cty") != NULL)
        {
            const short move[] = { OBJ(event_object(d, ev, EVENT_ID_INSTANCE, 0, hash_unit("city9"), citizen[i].id)), ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAYLOOP), 0 };

            memcpy(&flags[n], move, 6 * sizeof(short));
            n += 6;
        }
    }

    flags[n++] = DONE;
    add_action(d, ev, loaded, COUNT(loaded), flags, n, NULL);
}

/* The blocks: noise that differs in each room. Rooms of the disc that have a
 * picture at one place have the same one. */
static void make_blocks(void)
{
    Picture picture[PICTURES];
    int room, x, y;

    srand(7);

    for (room = 0; room < UNDERCITY_ROOMS; room++)
    {
        for (y = 0; y < BLOCK_H; y++)
        {
            for (x = 0; x < BLOCK_W; x++)
            {
                blocks[room][y][x] = (unsigned short)rand();
            }
        }
    }

    for (y = 0; y < 64; y++)
    {
        memcpy(&blocks[CITY10][y][272], &blocks[CITY8][y][272], 16 * 2);
        memcpy(&blocks[CITY11][y][272], &blocks[CITY8][y][272], 16 * 2);
        memcpy(&blocks[CITY11][64 + y][256], &blocks[CITY10][64 + y][256], 16 * 2);
    }

    memcpy(&blocks[CITY10][110][240], &blocks[CITY8][110][240], 16 * 2);
    memcpy(&blocks[CITY11][110][240], &blocks[CITY8][110][240], 16 * 2);
    memcpy(&blocks[CITY11][110][288], &blocks[CITY10][110][288], 16 * 2);

    /* rooms whose picture moves together have the same one */
    for (x = 0; x < COUNT(moves); x++)
    {
        const ImageMove *m = &moves[x];
        int first = 0;

        while (!(m->of & (1 << first)))
        {
            first++;
        }

        for (room = first + 1; room < UNDERCITY_ROOMS; room++)
        {
            for (y = 0; (m->of & (1 << room)) && (y < m->h); y++)
            {
                memcpy(&blocks[room][m->y + y][m->x], &blocks[first][m->y + y][m->x], (size_t)((m->w + 3) / (4 >> m->mode)) * 2);
            }

            if (m->of & (1 << room))
            {
                memcpy(&blocks[room][m->clutY][m->clutX], &blocks[first][m->clutY][m->clutX], (size_t)(16 << (4 * m->mode)) * 2);
            }
        }
    }

    /* an image of 256 colours that gets 16 does not change if it has no more */
    for (room = 0; room < UNDERCITY_FILES; room++)
    {
        for (x = pictures_of(room, picture) - 1; x >= 0; x--)
        {
            for (y = 16; (picture[x].mode == 1) && (y < 256); y++)
            {
                blocks[room][picture[x].clutY][picture[x].clutX + y] = blocks[room][picture[x].clutY][picture[x].clutX + y % 16];
            }
        }
    }
}

static const short lamp[3] = { 4000, 5000, -6000 };

/* undrct1's lamps: number 0 hangs in the wall, and it is not the first one in the list */
static void add_lamps(void)
{
    const short other[3] = { 1000, 2000, 3000 };
    Drm *d = &rooms[UNDRCT1];
    const long at = grow_intros(d, 2);

    put_intro(d, at, "lantrn", 1, 41, other);
    put_intro(d, at + INTRO_SIZE, "lantrn", 0, 42, lamp);
}

/* TFace.sortPush of each room's first face, which is a floor */
static const struct { int room, order, built; } ordered[] = { { UNDRCT2, -30, 0 }, { UNDRCT20, -20, 0 }, { UNDRCT21, 16, 16 }, { UNDRCT5, -7, -7 } };

static void make_rooms(void)
{
    int room, i;

    missing = cut = -1;
    noFight = noLine = noWay = 0;

    for (room = 0; room < UNDERCITY_FILES; room++)
    {
        make_room(room);
    }

    lay_hatch(UNDRCT11);
    lay_hatch(UNDRCT12);
    make_scenes();
    make_citizens();
    make_gates();
    make_passage();

    for (i = 0; i < COUNT(gate); i++)
    {
        add_lever(gate[i].room, gate[i].lever, gate[i].block);
    }

    add_far_block();
    make_camera(UNDRCT24);
    make_camera(UNDRCT25);
    add_lamps();

    for (i = 0; i < COUNT(ordered); i++)
    {
        rooms[ordered[i].room].body[list_of(ordered[i].room, T_FACES) + FIELD(TFace, sortPush)] = (unsigned char)ordered[i].order;
    }
}

/* --- the builder --- */

typedef struct
{
    unsigned char *data;
    long size;
} File;

enum { KINDS = 4 };
static const char *const kind[KINDS] = { "drm", "crm", "snf", "smf" };
static File built[UNDERCITY_FILES][KINDS];
static int added;
static char asked[UNDERCITY_FILES][KINDS];      /* the files that the builder reads */

/* the room of this layout, or the first one of that name for a `layout` of -1 */
static int room_of(const char *path, int layout, int *image)
{
    char name[64];
    int room;

    for (room = 0; room < UNDERCITY_FILES; room++)
    {
        for (*image = 0; *image < KINDS; ++*image)
        {
            area_path(unit[room], kind[*image], name, sizeof(name));

            if ((strcmp(path, name) == 0) && ((layout < 0) || (layout == shape[room].layout)))
            {
                return room;
            }
        }
    }

    CHECK(!"a file of another room");
    return 0;
}

static unsigned char *read_file(void *ctx, const char *build, const char *path, long *size)
{
    int image, room = room_of(path, (build == NULL) ? AS_JULY : (strcmp(build, APRIL) == 0) ? AS_APRIL : (strcmp(build, FEBRUARY_16) == 0) ? AS_FEBRUARY_16 : AS_FEBRUARY, &image);
    unsigned char *file;

    CHECK(ctx == built);
    asked[room][image] = 1;

    if (missing == room * KINDS + image)
    {
        return NULL;
    }

    if (!image)
    {
        return drm_save(&rooms[room], size);
    }

    if (image >= 2)
    {
        *size = 0x20;
        file = calloc(1, 0x20);
        file[0] = (unsigned char)room;

        return file;
    }

    *size = (cut == room) ? CRM_SIZE - 4 : CRM_SIZE;
    file = calloc(1, CRM_SIZE);
    file[29] = BLOCK_W >> 8;        /* the width and the height */
    file[33] = BLOCK_H >> 8;
    memcpy(file + CRM_HEADER, blocks[room], sizeof(blocks[room]));

    return file;
}

static void add_file(void *ctx, const char *path, const unsigned char *data, long size)
{
    int image, room = room_of(path, -1, &image);

    CHECK((ctx == built) && (built[room][image].data == NULL));
    built[room][image].data = malloc((size_t)size);
    memcpy(built[room][image].data, data, (size_t)size);
    built[room][image].size = size;
    added++;
}

static int build(char *report, size_t size)
{
    int i;

    for (i = 0; i < UNDERCITY_FILES * KINDS; i++)
    {
        free(built[i / KINDS][i % KINDS].data);
        built[i / KINDS][i % KINDS].data = NULL;
    }

    added = 0;

    return uncut_way(WAY_UNDERCITY, read_file, add_file, built, report, size);
}

/* a built room, loaded as the game loads a level */
static Level *load_built(int room)
{
    static intptr_t *data[UNDERCITY_FILES];

    free(data[room]);
    data[room] = malloc((size_t)built[room][0].size);
    memcpy(data[room], built[room][0].data, (size_t)built[room][0].size);
    LOAD_RelocBinaryData(data[room], built[room][0].size);

    return (Level *)data[room];
}

/* the bytes of a loaded room: its file without the list of pointers */
static long loaded_size(int room)
{
    return built[room][0].size - (*(long *)built[room][0].data + 512) / 512 * 2048;
}

/* --- checks --- */

/* Raziel crosses the rectangle of `at` from its front, or from its `back`. The
 * number of triggers that he meets, and `list` gets them. */
static int cross(Level *level, const Door *at, int back, MultiSignal **list)
{
    int flat = flat_axis(at), k;
    short from[3], to[3];

    for (k = 0; k < 3; k++)
    {
        int middle = (at->low[k] + at->high[k]) / 2 + ((k == 1 - flat) ? 60 : 0);       /* off the diagonal */
        int side = (k == flat) ? (back ? -50 : 50) : 0;

        from[k] = (short)(middle + side);
        to[k] = (short)(middle - side);
    }

    return COLLIDE_LineWithSignals(&(SVector){ from[0], from[1], from[2] }, &(SVector){ to[0], to[1], to[2] }, list, 4, level);
}

/* The portal at `index` is `door`'s. It has the corners of the two faces of its
 * trigger, the other way round if it is `turned`. Raziel meets the
 * trigger where `at` has its rectangle. */
static void check_doorway(Level *level, int index, const Door *door, const Door *at, int turned)
{
    StreamUnitPortal *portal = (StreamUnitPortal *)((long *)level->terrain->StreamUnits + 1) + index;
    int k;
    char name[16];
    TFace *face = level->terrain->faceList;
    MultiSignal *list[4];

    strcpy(name, door->to);
    *strchr(name, ',') = '\0';
    CHECK((portal->MSignalID == door->num) && (strcmp(portal->tolevelname, door->to) == 0));
    CHECK((portal->minx == at->low[0]) && (portal->miny == at->low[1]) && (portal->minz == at->low[2]));
    CHECK((portal->maxx == at->high[0]) && (portal->maxy == at->high[1]) && (portal->maxz == at->high[2]));
    CHECK(cross(level, at, door->back, list) == 1);
    CHECK((list[0]->signalNum == door->num) && (list[0]->signalList[0].id == SIGNAL_STREAM));
    CHECK(strcmp(list[0]->signalList[0].data.StreamLevel.toname, door->to) == 0);

    /* a doorway that the builder does not change keeps the fixture's ID */
    if (list[0]->signalList[0].data.StreamLevel.streamID != 77)
    {
        CHECK((portal->streamID == hash_unit(name)) && (list[0]->signalList[0].data.StreamLevel.streamID == hash_unit(name)));
    }

    while (!(face->attr & 0xC0) || ((char *)level->terrain->signals + face->textoff != (char *)list[0]))
    {
        face++;
    }

    for (k = 0; k < 6; k++)
    {
        SVector *corner = (k < 3) ? &portal->t1[turned ? 2 - k : k] : &portal->t2[turned ? 5 - k : k - 3];
        unsigned short *v = &face[k / 3].face.v0;

        CHECK(memcmp(corner, &level->terrain->vertexList[v[k % 3]].vertex, 6) == 0);
    }
}

/* the doorway leads there by the unit ID that the disc's name gives */
static void check_linked(Level *level, int index, const Door *door, const Door *at, int turned)
{
    check_doorway(level, index, door, at, turned);
    CHECK(((StreamUnitPortal *)((long *)level->terrain->StreamUnits + 1))[index].streamID != 77);
}

/* the cistern's doorway to the pipe */
static const Door cistern = { 2, "city12,1", { -660, 2342, -7144 }, { -660, 3700, -5786 } };

static void check_doorways(void)
{
    static const Door arch = { 23, "undrct25,22", { 7694, -2561, -642 }, { 8974, -2561, 629 } };
    Level *level = load_built(CITY9);
    MultiSignal *list[4];
    int i;

    scenario = "the arch";
    CHECK(*(long *)level->terrain->StreamUnits == 3);
    check_doorway(level, 0, &shape[CITY9].door[0], &shape[CITY9].door[0], 0);
    check_linked(level, 2, &arch, &arch, 0);

    scenario = "the cellar";
    level = load_built(CITY10);
    check_doorway(level, 0, &shape[CITY10].door[0], &shape[CITY9].door[0], 0);
    check_doorway(level, 1, &shape[CITY10].door[1], &shape[CITY9].door[2], 0);
    check_doorway(level, 2, &shape[CITY10].door[2], &shape[CITY11].door[0], 0);

    scenario = "the pipe";
    level = load_built(CITY11);
    CHECK(*(long *)level->terrain->StreamUnits == 2);
    check_linked(level, 1, &cistern, &cistern, 0);
    level = load_built(CITY12);
    check_linked(level, 0, &shape[CITY12].door[0], &shape[CITY12].door[0], 1);
    check_linked(level, 1, &shape[CITY12].door[1], &shape[CITY12].door[1], 1);
    level = load_built(CITY16);
    check_linked(level, 0, &shape[CITY16].door[0], &shape[CITY16].door[0], 1);
    check_linked(level, 1, &ring[1], &ring[1], 0);
    level = load_built(UNDRCT1);
    CHECK(*(long *)level->terrain->StreamUnits == 5);
    check_doorway(level, 0, &shape[UNDRCT1].door[0], &shape[UNDRCT1].door[0], 0);
    check_linked(level, 4, &ring[0], &ring[0], 0);

    scenario = "out of undrct15 to undrct1";
    level = load_built(UNDRCT15);

    for (i = 0; i < 2; i++)
    {
        Door out = shape[UNDRCT15].door[i];

        out.back = 1;
        check_doorway(level, i, &out, &out, 0);
        CHECK(cross(level, &out, 0, list) == 0);
    }

    for (i = 0; i < 4; i++)
    {
        CHECK(level->terrain->morphNormalIdx[1 + i] == -1001);
    }
}

/* The two doorways from undrct1 to undrct4 put that room at the same place. The hole in the wall
 * for the upper one goes up to -2208. Raziel can swim through it just under that. */
static void check_twin_doorways(void)
{
    const Door *lower = &shape[UNDRCT1].door[2], *there = shape[UNDRCT4].door;
    Door upper = shape[UNDRCT1].door[1], top = upper;
    Level *level = load_built(UNDRCT1);
    MultiSignal *list[4];
    int k;

    scenario = "the upper doorway from undrct1 to undrct4";

    for (k = 0; k < 3; k++)
    {
        upper.low[k] = there[1].low[k] + lower->low[k] - there[0].low[k];
        upper.high[k] = there[1].high[k] + lower->high[k] - there[0].high[k];
    }

    top.low[2] = -2240;
    top.high[2] = -2208;
    CHECK((cross(level, &top, 1, list) == 1) && (list[0]->signalNum == 2));
    check_doorway(level, 1, &shape[UNDRCT1].door[1], &upper, 0);
    check_doorway(level, 2, lower, lower, 0);
}

/* what February's rooms need on the disc, and their fog */
static void check_pipe_rooms(void)
{
    int room;

    scenario = "the pipe's rooms";

    for (room = CITY12; room <= CITY16; room++)
    {
        Level *level = load_built(room);

        CHECK((level->streamUnitID == hash_unit(unit[room])) && (*(unsigned char *)level->objectNameList == 255));
        CHECK((level->introList[0].UniqueID == 6587 + room - CITY12) && (strcmp(level->dynamicMusicName, "ct") == 0));
    }

    /* each has the fog of the room beside it */
    check_fog(load_built(CITY12), 5000, 7000);
    check_fog(load_built(CITY16), 6000, 8000);
}

/* The triangle faces into the pipe, in both realms, and each corner keeps its
 * place in the picture. */
static void check_roof(void)
{
    static const int corner[3] = { 0, 2, 1 };
    Terrain *terrain = load_built(CITY16)->terrain;
    TFace *face = terrain->faceList;
    unsigned char *entry = (unsigned char *)terrain->StartTextureList + face->textoff;
    int k;

    scenario = "the pipe's roof";

    for (k = 0; k < 3; k++)
    {
        CHECK(memcmp(&terrain->vertexList[(&face->face.v0)[k]].vertex, roof[corner[k]], 6) == 0);
    }

    CHECK(((short)face->normal == -1) && (terrain->morphNormalIdx[0] == -1001));
    CHECK((entry[4] == entry[0] + 63) && (entry[5] == entry[1] + 62) && (entry[8] == entry[0] + 63) && (entry[9] == entry[1]));
}

/* The game's collision code finds a face of the pipe also in the room beside it,
 * `shift` away, and with the same light. A line along `axis` meets it. */
static void check_end(const char *name, int room, int pipe, const short corner[3][3], int axis, const int shift[3])
{
    Terrain *terrain = load_built(room)->terrain, *other = load_built(pipe)->terrain;
    TFace *face = &terrain->faceList[terrain->numFaces - ((room == UNDRCT1) ? 2 + EDGE_FACES : 1)], *old = other->faceList;     /* undrct1's railing and edge come after it */
    int at[3][3], i, k;
    SVECTOR from, to;
    PCollideInfo there = { .newPoint = &to, .oldPoint = &from }, back = { .newPoint = &from, .oldPoint = &to };
    LCollideInfo hit;
    TFace *found;

    scenario = name;

    for (i = 0; i < 3; i++)
    {
        TVertex *v = &terrain->vertexList[(&face->face.v0)[i]], *w = &other->vertexList[(&old->face.v0)[i]];

        CHECK((v->vertex.x == w->vertex.x + shift[0]) && (v->vertex.y == w->vertex.y + shift[1]) && (v->vertex.z == w->vertex.z + shift[2]));
        CHECK(*(int *)&v->r0 == *(int *)&w->r0);

        for (k = 0; k < 3; k++)
        {
            at[i][k] = corner[i][k] + shift[k];
        }
    }

    for (i = 0; i < 3; i++)
    {
        int middle = (at[0][i] + at[1][i] + at[2][i]) / 3;

        (&from.vx)[i] = (short)(middle + ((i == axis) ? 60 : 0));
        (&to.vx)[i] = (short)(middle - ((i == axis) ? 60 : 0));
    }

    /* from the front or from the back */
    if ((found = COLLIDE_PointAndTerrainFunc(terrain, &there, 0, NULL, 0, 0, &hit)) == NULL)
    {
        found = COLLIDE_PointAndTerrainFunc(terrain, &back, 0, NULL, 0, 0, &hit);
    }

    CHECK(found == face);
}

static void check_ends(void)
{
    static const int same[3] = { 0, 0, 0 }, undercity[3] = { -640, 7146, 1625 };

    check_end("the pipe's elbow in the cistern", CITY11, CITY12, elbow, 0, same);
    check_end("the stretch of the pipe in undrct1", UNDRCT1, CITY16, roof, 2, undercity);
}

/* The hatch in undrct12's floor has an arch beside it, where the tunnel under it (undrct11) is higher than
 * the hatch. He can jump through the arch, so it has a doorway too. */
static void check_arch(void)
{
    static const Door arch[2] =
    {
        { 3, "undrct11,3", { 15300, 23000, HATCH_Z }, { 15300, HATCH_FAR, HATCH_Z + 640 } }, { 3, "undrct12,3", { 15300, 23000, HATCH_Z }, { 15300, HATCH_FAR, HATCH_Z + 640 }, 1 }
    };
    static const int room[2] = { UNDRCT12, UNDRCT11 };
    MultiSignal *list[4];
    int i;

    scenario = "the arch between undrct12 and undrct11";

    for (i = 0; i < 2; i++)
    {
        Level *level = load_built(room[i]);

        check_linked(level, (int)*(long *)level->terrain->StreamUnits - 1, &arch[i], &arch[i], 0);
        CHECK(cross(level, &arch[i], !arch[i].back, list) == 0);
    }
}

/* The light of vertex `v` of a room of the pipe, in the material realm and in
 * the spectral one (five bits for each colour). It was the vertex's number and
 * 3 and 2, and 2000 and the number. The bright spot's was 80, 70 and 2. */
static void check_light(int room, int v, int r, int g, int b, int spectral)
{
    Terrain *terrain = load_built(room)->terrain;
    TVertex *vertex = &terrain->vertexList[v];

    scenario = "the pipe's light";
    CHECK((vertex->r0 == r) && (vertex->g0 == g) && (vertex->b0 == b));
    CHECK((unsigned short)terrain->MorphColorList[v].morphColor15 == spectral);
}

/* --- the wall in undrct1 --- */

/* the faces of the tree that shows which have (y, z) inside, on the wall's plane */
static int faces_at(Terrain *terrain, int y, int z)
{
    BSPLeaf *leaf = terrain->BSPTreeArray[0].startLeaves;
    int found = 0, i, k;

    for (; leaf < terrain->BSPTreeArray[0].endLeaves; leaf++)
    {
        for (i = 0; i < leaf->numFaces; i++)
        {
            unsigned short *v = &leaf->faceList[i].face.v0;
            int left = 0, right = 0, flat = 1;

            for (k = 0; k < 3; k++)
            {
                Position *a = (Position *)&terrain->vertexList[v[k]].vertex, *b = (Position *)&terrain->vertexList[v[(k + 1) % 3]].vertex;
                long side = (long)(b->y - a->y) * (z - a->z) - (long)(b->z - a->z) * (y - a->y);

                flat = flat && (a->x == 10240);
                left += (side >= 0);
                right += (side <= 0);
            }

            found += flat && ((left == 3) || (right == 3));
        }
    }

    return found;
}

static void check_wall(void)
{
    /* the top of the pipe's end, y and z: its middle reaches the row over the mouth */
    static const short top[][2] =
    {
        { 5750, -11807 }, { 5870, -11327 }, { 6402, -11291 }, { 7024, -11178 }, { 7657, -11291 }, { 8189, -11327 }, { 8309, -11807 }
    };
    static const struct { int added, from; } light[] = { { 0, 10 }, { 5, 5 }, { 9, 14 } };     /* the arch's vertex, the wall's nearest one */
    Level *level = load_built(UNDRCT1);
    Terrain *terrain = level->terrain;
    BSPLeaf *leaf = terrain->BSPTreeArray[0].startLeaves;
    const int dry = TOP_CORNERS + COUNT(top1);
    int old = dry + 25 + 25 + 25 + 32, last = terrain->numFaces - EDGE_FACES, bent, y, z, i, k;

    scenario = "the pipe's mouth";

    for (y = 5761; y < 8300; y += 37)
    {
        for (i = 0; y > top[i + 1][0]; i++)
        {
        }

        k = top[i][1] + (top[i + 1][1] - top[i][1]) * (y - top[i][0]) / (top[i + 1][0] - top[i][0]);

        for (z = -12440; z < -10530; z += 29)
        {
            if (abs(z - k) > 3)
            {
                CHECK((faces_at(terrain, y, z) == 0) == (z < k));
            }
        }
    }

    scenario = "the wall's faces";

    for (; leaf < terrain->BSPTreeArray[0].startLeaves + 2; leaf++)
    {
        CHECK(leaf->numFaces == 9 + (leaf > terrain->BSPTreeArray[0].startLeaves));     /* the second one has `top1` too */

        for (i = 0; i < leaf->numFaces; i++)
        {
            TFace *face = &leaf->faceList[i];

            for (k = 0, bent = 0; k < 3; k++)
            {
                bent |= ((&face->face.v0)[k] == BENT);
            }

            CHECK((terrain->morphNormalIdx[face - terrain->faceList] == 1000 + face->normal) == !bent);

            for (k = 0; k < 3; k++)
            {
                Position *v = (Position *)&terrain->vertexList[(&face->face.v0)[k]].vertex;

                CHECK((v->y >= leaf->box.minY) && (v->y <= leaf->box.maxY) && (v->z >= leaf->box.minZ) && (v->z <= leaf->box.maxZ));
            }
        }
    }

    /* the new trigger's two faces, before the pipe's and the railing's */
    for (i = last - 4; i < last - 2; i++)
    {
        CHECK((terrain->faceList[i].attr == 0x44) && (terrain->faceList[i].normal == terrain->morphNormalIdx[i]));
    }

    scenario = "the wall's light";

    for (i = 0; i < dry; i++)       /* this list comes after the normals, which grew */
    {
        CHECK(((short *)terrain->MorphColorList)[i] == 2000 + i);
    }

    for (i = 0; i < COUNT(light); i++)
    {
        CHECK(*(int *)&terrain->vertexList[old + light[i].added].r0 == 0x01020300 + DOORS * 4 + light[i].from);
        CHECK(((short *)terrain->MorphColorList)[old + light[i].added] == 2000 + DOORS * 4 + light[i].from);
    }
}

/* The last two rooms have light from undrct17's blue to city9's red. This corner is as
 * bright as the mean of its room. It is 19,352 from doorway 10 and 17,788 from doorway 22. */
static void check_last_rooms(void)
{
    static const int last[] = { UNDRCT24, UNDRCT25 };
    int i;

    scenario = "the light of undrct24 and undrct25";

    for (i = 0; i < COUNT(last); i++)
    {
        Terrain *terrain = load_built(last[i])->terrain;
        TVertex *v = &terrain->vertexList[BENT];

        /* undrct25 had none of the two lists */
        CHECK((last[i] == UNDRCT24) || ((terrain->MorphColorList != NULL) && (terrain->MorphDiffList != NULL) && (terrain->MorphDiffList[0].vindex < 0)));
        CHECK((v->r0 == 104) && (v->g0 == 50) && (v->b0 == 96) && ((terrain->MorphColorList[BENT].morphColor15 & 0x7FFF) == (10 << 10 | 10)));
    }
}

static void check_bends(void)
{
    static const int bent[] = { UNDRCT1, UNDRCT10, UNDRCT11 };
    int i;

    scenario = "the rooms bend where February's do";

    for (i = 0; i < COUNT(bent); i++)
    {
        MorphVertex *m = load_built(bent[i])->terrain->MorphDiffList;

        CHECK((m[0].vindex == BENT) && (m[0].x == bend[0]) && (m[0].y == bend[1]) && (m[0].z == bend[2]));
        CHECK((m[0].hx == 12160) && (m[0].hy == 5747) && (m[0].hz == -12447) && (m[(bent[i] == UNDRCT1) ? 2 + 16 : 1].vindex < 0));       /* the water of the middle tower: see check_water */

        /* near a doorway, a corner that the next room has too stays, and the others bend */
        CHECK((bent[i] != UNDRCT1) || ((m[1].vindex == OVER_DOOR) && (m[1].x == bend[0]) && (m[1].y == bend[1]) && (m[1].z == bend[2])));
    }
}

/* The railing's face is the last one before undrct1's edge. Its picture is in the block of each room that shows it. */
static void check_railing(void)
{
    static const int shows = 1 << UNDRCT1 | 1 << UNDRCT2 | 1 << UNDRCT4 | 1 << UNDRCT10 | 1 << UNDRCT15 | 1 << UNDRCT22 | 1 << CITY16;
    static const struct { int room; const short (*at)[3]; short by[2]; } rail[] = { { UNDRCT1, rail1, { -10, -6 } }, { UNDRCT22, rail22, { 0, 0 } } };
    const ImageMove *wood = moves;
    int i, k, x, y, there;

    scenario = "the railing";

    while (!(wood->of & (1 << FEB_UNDRCT1)))
    {
        wood++;
    }

    wood++;                 /* the face shows the second picture */

    for (i = 0; i < COUNT(rail); i++)
    {
        Terrain *terrain = load_built(rail[i].room)->terrain;
        TFace *face = &terrain->faceList[terrain->numFaces - 1 - ((rail[i].room == UNDRCT1) ? EDGE_FACES : 2 * TOP_ROWS)];
        const unsigned char *entry = (const unsigned char *)terrain->StartTextureList + face->textoff;

        for (k = 0; k < 3; k++)
        {
            Position *v = (Position *)&terrain->vertexList[(&face->face.v0)[k]].vertex;

            CHECK((v->x == rail[i].at[k][0]) && (v->y == rail[i].at[k][1] + rail[i].by[0]) && (v->z == rail[i].at[k][2] + rail[i].by[1]));
        }

        for (there = 0; there < UNDERCITY_ROOMS; there++)
        {
            for (y = 0; (shows & (1 << there)) && (y < 31); y++)     /* the line in the middle goes */
            {
                for (x = 0; x < 64; x++)
                {
                    unsigned short word = blocks[FEB_UNDRCT1][wood->y + y][wood->x + x / 4];

                    CHECK(colour_at(entry, (unsigned short *)(built[there][1].data + CRM_HEADER), x, y) ==
                          blocks[FEB_UNDRCT1][wood->clutY][wood->clutX + ((word >> (x % 4 * 4)) & 15)]);
                }
            }
        }
    }
}

/* --- a moved save of the disc's city9 --- */

static Instance raziel;
static InstanceList instance_list;

static StreamUnit *load(int room);

static char tracked[16];                /* the object that the game loads */

int port_last_rush_forgets(SavedIntroWithIntro *saved, Intro *intro, int *deleted) { (void)saved, (void)intro, (void)deleted; return 0; }     /* it has its own test */

/* The game starts to load an object that it has not, and for one with no file
 * it never ends. The test stops there. */
ObjectTracker *STREAM_GetObjectTracker(char *name)
{
    strcpy(tracked, name);

    return NULL;
}

/* what the game loads for a saved object with this place in the list and this UniqueID, or "" */
static const char *saved_object(StreamUnit *unit, int place, int id)
{
    SavedIntroWithIntro saved = { .introOffset = (short)place, .introUniqueID = (short)id };
    int deleted = 0;

    tracked[0] = '\0';
    CHECK((INSTANCE_IntroduceSavedInstanceWithIntro(&saved, unit, &deleted) == NULL) && !deleted);

    return tracked;
}

/* A save has an object by its place in the room's list and by its UniqueID. April's
 * list has others than the disc's. The disc's sluagh (4607) is at another place. */
static void check_saved_objects(void)
{
    StreamUnit *city9;
    int i;

    scenario = "the objects in a save of the disc's city9";
    memset(&StreamTracker, 0, sizeof(StreamTracker));
    gameTrackerX.instanceList = &instance_list;
    city9 = load(CITY9);

    for (i = -1; i < 60; i++)       /* an ID that the room does not have, also at places that the list does not have */
    {
        CHECK(*saved_object(city9, i, 4400 + i) == '\0');
    }

    CHECK((strcmp(saved_object(city9, 1, 6541), "wrshp") == 0) && (strcmp(saved_object(city9, 0, 6541), "wrshp") == 0));
    CHECK(strcmp(saved_object(city9, 12, 4607), "sluagh") == 0);
    city9->level->numIntros = 1;
    CHECK(*saved_object(city9, 1, 6541) == '\0');
}

/* The disc's enemies, villagers and flags are in April's room, each once and with the ID that a save knows. */
static void check_citizens(void)
{
    Level *level = load_built(CITY9);
    Event *flags = NULL;
    int i, k, found = 0;

    scenario = "the disc's objects in April's city9";

    for (i = 0; i < COUNT(citizen); i++)
    {
        int here = (citizen[i].id != 4599) && (strncmp(citizen[i].name, "EAGG", 4) != 0), seen = 0;      /* April has vlgra 1 */

        for (k = 0; k < level->numIntros; k++)
        {
            const Intro *it = &level->introList[k];

            if (it->UniqueID == citizen[i].id)
            {
                CHECK((strncmp(it->name, citizen[i].name, 16) == 0) && (it->intronum == ((citizen[i].id == 4598) ? 3 : citizen[i].num)));
                CHECK((it->position.x == 100 * i) || (strcmp(citizen[i].name, "soul") == 0));
                seen++;
            }
        }

        CHECK(seen == here);
    }

    for (i = 0; i < level->PuzzleInstances->numPuzzles; i++)
    {
        flags = (level->PuzzleInstances->eventInstances[i]->eventNumber == 3) ? level->PuzzleInstances->eventInstances[i] : flags;
    }

    CHECK((flags != NULL) && (flags->numActions == 1) && (flags->numInstances == 8));

    for (i = 0; i < flags->numInstances; i++)
    {
        const EventInstanceObject *it = (const EventInstanceObject *)flags->instanceList[i];

        found += (it->id == EVENT_ID_INSTANCE) && (it->introUniqueID >= 4575) && (it->introUniqueID <= 4581);
    }

    CHECK(found == 7);

    for (i = 0; i < 8; i++)         /* the game loads these with the room. The last four are a worshipper's */
    {
        static const char *const name[] = { "sluagh", "vlgrc", "flagcty", "banrcty", "human", "knife", "stick", "wrshp" };
        const char *list = (const char *)level->objectNameList;

        while ((*(const unsigned char *)list != 255) && (strcmp(list, name[i]) != 0))
        {
            list += 16;
        }

        CHECK(*(const unsigned char *)list != 255);
    }
}

/* The disc's city9 has two groups of terrain (the trench's water and another)
 * between the tree that shows and the tree of the signals. A save has them by
 * their places in that list. It must change no other data of April's room,
 * which has no such groups. */
static void check_save(void)
{
    static BSPTree group[4] = { { .ID = 0 }, { .ID = 2, .flags = 1 }, { .ID = 1, .localOffset = { 0, 0, -1613 } }, { .ID = -1 } };
    static Terrain terrain = { .numBSPTrees = 4, .BSPTreeArray = group, .UnitChangeFlags = 3 };
    static Level disc = { .terrain = &terrain, .waterZLevel = -3433 };
    static StreamUnit city9;
    Level *level = load_built(CITY9);
    BSPTree *tree = level->terrain->BSPTreeArray;
    long size = loaded_size(CITY9), i;
    char *before = malloc((size_t)size);

    scenario = "the terrain in a save of the disc's city9";
    SAVE_Init_psx(&gameTrackerX);
    city9.StreamUnitID = hash_unit("city9");
    city9.level = level;
    CHECK(SAVE_CreatedSavedLevel(city9.StreamUnitID, &disc)->numberBSPTreesSaved == 2);
    memcpy(before, level, (size_t)size);
    SAVE_UpdateLevelWithSave(&city9);

    for (i = 0; i < size; i++)
    {
        char *at = (char *)level + i;
        long k = (at - (char *)tree) / TREE_SIZE;
        int group = (at >= (char *)tree) && (k < level->terrain->numBSPTrees) && (tree[k].ID > 0);
        int water = (at >= (char *)&level->waterZLevel) && (at < (char *)(&level->waterZLevel + 1));
        int flags = (at >= (char *)&level->terrain->UnitChangeFlags) && (at < (char *)(&level->terrain->UnitChangeFlags + 1));

        CHECK((*at == before[i]) || group || water || flags);
    }

    free(before);
    CHECK((level->terrain->numBSPTrees == 4) && (tree[1].ID == 1) && (tree[2].ID == 2) && (tree[3].ID == -1));
    CHECK((tree[1].startLeaves->numFaces == 0) && (tree[1].startLeaves->flags == 2) && (tree[2].startLeaves == tree[1].startLeaves));
}

static void check_scene(Level *level, int event, const short *w, int n)
{
    ScriptPCode *code = level->PuzzleInstances->eventInstances[event]->actionList[0];

    CHECK((code->sizeOfPcodeStream == n) && (memcmp(code->data, w, (size_t)n * sizeof(*w)) == 0));
}

/* --- the camera on the paths of undrct24 and undrct25 --- */

StreamUnit *STREAM_GetStreamUnitWithID(long id)
{
    int i;

    for (i = 0; i < 16; i++)
    {
        if ((StreamTracker.StreamList[i].used == 2) && (StreamTracker.StreamList[i].StreamUnitID == id))
        {
            return &StreamTracker.StreamList[i];
        }
    }

    return NULL;
}

Level *STREAM_GetLevelWithID(long id)
{
    StreamUnit *stream = STREAM_GetStreamUnitWithID(id);

    return (stream != NULL) ? stream->level : NULL;
}

/* no wider lens (CAMERA.c) */
int port_kain3_lens(int retail) { return retail; }

/* the fog's table, which this test does not draw with */
void LIGHT_CalcDQPTable(Level *level)
{
    (void)level;
}

/* the events of the loaded rooms, in GAMELOOP_Process's order */
static void run_events(void)
{
    int i;

    EVENT_DoProcess();

    for (i = 0; i < 16; i++)
    {
        StreamUnit *stream = &StreamTracker.StreamList[i];

        if ((stream->used == 2) && (stream->level->PuzzleInstances != NULL))
        {
            EVENT_ProcessEvents(stream->level->PuzzleInstances, stream->level);
        }
    }

    EVENT_ResetAllOneTimeVariables();
}

/* the game has 16 units. No check loads two rooms with one place */
static StreamUnit *unit_of(int room) { return &StreamTracker.StreamList[room % 16]; }

static StreamUnit *load(int room)
{
    StreamUnit *stream = unit_of(room);

    stream->level = load_built(room);
    stream->StreamUnitID = stream->level->streamUnitID;
    stream->used = 2;
    EVENT_AddStreamToInstanceList(stream);

    return stream;
}

static void give_signal(MultiSignal *signal)
{
    signal->flags |= 1;
    EVENT_AddSignalToReset(signal);
}

static int on_path_of(int room)
{
    return (theCamera.mode == 4) && (theCamera.data.Cinematic.posSpline == unit_of(room)->level->introList->multiSpline);
}

/* a game with no room, and its camera */
static void new_game(int mode)
{
    memset(&StreamTracker, 0, sizeof(StreamTracker));
    memset(&theCamera, 0, sizeof(theCamera));
    gameTrackerX.playerInstance = theCamera.focusInstance = &raziel;
    gameTrackerX.instanceList = &instance_list;
    theCamera.stack = -1;
    theCamera.mode = (short)mode;
    EVENT_Init();
}

/* Raziel goes from `room` through doorway `num` to `next`, and the game
 * unloads `room`. The camera must not stay on the path of `room`, or the game
 * would crash. It follows him again, or goes to the path of `next` if that
 * room `takes` it. */
static void check_exit(const char *name, int room, int num, int next, int takes)
{
    const Door *door = shape[room].door;
    StreamUnit *left, *entered;
    MultiSignal *list[4];

    scenario = name;
    new_game(13);
    left = load(room);
    entered = load(next);
    give_signal(left->level->startUnitMainSignal);
    run_events();
    CHECK(on_path_of(room));

    while (door->num != num)
    {
        door++;
    }

    CHECK(cross(left->level, door, door->back, list) == 1);
    give_signal(list[0]);

    if (takes)
    {
        give_signal(entered->level->startUnitMainSignal);
    }

    run_events();
    EVENT_RemoveStreamToInstanceList(left);
    left->used = 0;
    memset(left->level, 0xA5, (size_t)loaded_size(room));
    run_events();
    CHECK(takes ? on_path_of(next) : (theCamera.mode == 13));
}

/* The camera has one mode in the pipe and another one outside. The game sets
 * its own smoothness with a new mode, and keeps the script's for the same mode. */
static void check_pipe_cameras(void)
{
    static const struct { const char *name; int room; const Door *door; int before, mode, smooth; } way[] =
    {
        { "the camera into the pipe from the cistern", CITY11, &cistern, 13, 12, 40 },
        { "the camera into the pipe from undrct1", UNDRCT1, &ring[0], 13, 12, 40 },
        { "the camera out of the pipe to the cistern", CITY12, &shape[CITY12].door[0], 12, 13, 60 },
        { "the camera out of the pipe to undrct1", CITY16, &ring[1], 12, 13, 60 },
        { "the camera in the pipe, from city12", CITY12, &shape[CITY12].door[1], 12, 12, 5 },
        { "the camera in the pipe, from city16", CITY16, &shape[CITY16].door[0], 12, 12, 5 }
    };
    MultiSignal *list[4];
    int i;

    for (i = 0; i < COUNT(way); i++)
    {
        StreamUnit *left;

        scenario = way[i].name;
        new_game(way[i].before);
        theCamera.smooth = 5;
        left = load(way[i].room);
        run_events();
        CHECK((theCamera.mode == way[i].before) && (theCamera.smooth == 5));
        CHECK(cross(left->level, way[i].door, way[i].door->back, list) == 1);
        give_signal(list[0]);
        run_events();
        CHECK(theCamera.mode == way[i].mode);
        give_signal(list[0]);
        run_events();
        CHECK(theCamera.smooth == way[i].smooth);
    }
}

static int hour = 700;          /* the part of the day (GAMELOOP.c) */

static Event *event_of(Level *level, int number)
{
    int i = 0;

    while (level->PuzzleInstances->eventInstances[i]->eventNumber != number)
    {
        i++;
    }

    return level->PuzzleInstances->eventInstances[i];
}

int port_daylight_script(void)
{
    return hour;
}

/* The scenes of city9 wait for the first night, also when he was there by day. */
static void check_night_scenes(void)
{
    static const struct { const char *name; int hour, starts; } visit[] =
    {
        { "no scene at dawn", 600, 0 }, { "no scene by day", 700, 0 }, { "no scene at dusk", 1800, 0 }, { "the scenes at night", 1900, 1 }, { "no second time", 1900, 0 }
    };
    Level *level;
    int i, number;

    new_game(13);
    level = load(CITY9)->level;

    for (i = 0; i < COUNT(visit); i++)
    {
        scenario = visit[i].name;
        hour = visit[i].hour;
        run_events();

        for (number = 1; number <= 2; number++)
        {
            CHECK(event_of(level, number)->eventVariables[1] == (visit[i].starts ? 7 : 0));
            event_of(level, number)->eventVariables[1] = 0;
        }
    }
}

/* each switch of undrct17 opens the door beside it, and event 6 comes first */
static void check_switches(void)
{
    Level *level = load_built(UNDRCT17);

    scenario = "undrct17's switches";
    CHECK(((EventInstanceObject *)event_of(level, 6)->instanceList[0])->introUniqueID == 769);
    CHECK(((EventInstanceObject *)event_of(level, 7)->instanceList[0])->introUniqueID == 768);
}

/* undrct5's gate is shut again. The event that lowers the water in the rooms
 * beside it runs at one level (6) only. */
static void check_lower_water(void)
{
    static const int room[2] = { UNDRCT1, UNDRCT22 };
    int i;

    for (i = 0; i < 2; i++)
    {
        Event *level;

        scenario = unit[room[i]];
        memset(&StreamTracker, 0, sizeof(StreamTracker));
        EVENT_Init();
        level = event_of(load(room[i])->level, 1);
        level->eventVariables[0] = 1;
        run_events();
        CHECK(level->eventVariables[0] == 1);
        level->eventVariables[0] = 6;
        run_events();
        CHECK(level->eventVariables[0] == 2);
    }
}

/* The heights of the three gates are 640 more in each event that has them. No other height changes. */
static void check_water_heights(void)
{
    static const struct { int room, groups; } row[] = { { UNDRCT1, 5 }, { UNDRCT22, 2 } };
    int i, k, n;

    for (i = 0; i < COUNT(row); i++)
    {
        Level *level = load(row[i].room)->level;

        scenario = unit[row[i].room];

        for (k = 0; k < COUNT(rises); k++)
        {
            ScriptPCode **action = event_of(level, rises[k].event)->actionList;
            const short *w = action[rises[k].action]->data;

            CHECK(action[rises[k].action - 1]->data[2 + 4] == OTHER_HEIGHT);

            for (n = 0; n < row[i].groups; n++)
            {
                CHECK(w[2 + n * 7 + 4] == rises[k].to);
            }
        }
    }
}

static BSPTree *water_group(Terrain *terrain, int id)
{
    int i = 1;              /* the first one is the room */

    while (terrain->BSPTreeArray[i].ID != id)
    {
        i++;
    }

    return &terrain->BSPTreeArray[i];
}

/* the faces of a group of water with their middle in the square of a tower, from its lowest x and y on */
static int tower_faces(Terrain *terrain, int id, int x, int y)
{
    BSPLeaf *leaf = water_group(terrain, id)->startLeaves;
    int found = 0, i, k;

    for (i = 0; i < leaf->numFaces; i++)
    {
        int at[2] = { -x * 3, -y * 3 };

        for (k = 0; k < 3; k++)
        {
            const Position *v = (const Position *)&terrain->vertexList[(&leaf->faceList[i].face.v0)[k]].vertex;

            at[0] += v->x;
            at[1] += v->y;
            CHECK((v->z == WATER_Z) && ((id == 5) || ((v->x - 4485) % 640 == 0)));       /* one grid for all tiles */
        }

        found += (at[0] > 0) && (at[0] < 4 * 640 * 3) && (at[1] > 0) && (at[1] < 4 * 640 * 3);
    }

    return found;
}

/* The events show groups 2 to 5 at the first height, and 2, 3 and 5 at the third. Group 3 has the second tower's cross. */
static void check_single_water(void)
{
    Terrain *terrain = load_built(UNDRCT1)->terrain;

    scenario = "each tile of water one time";
    CHECK((tower_faces(terrain, 2, 12165, 630) == CROSS_FACES) && (tower_faces(terrain, 4, 12165, 630) == CORNER_FACES));
    CHECK((tower_faces(terrain, 2, 12165, 5750) == CORNER_FACES) && (tower_faces(terrain, 5, RING_X - 1280, RING_Y - 2560) > 0));
    CHECK(terrain->numBSPTrees == 5);               /* a save has a record for each group */
}

/* In the spectral realm the tower's radius is 1340 at the narrowest height of the water. */
static void check_thin_tower(void)
{
    Terrain *terrain = load_built(UNDRCT1)->terrain;
    MorphVertex *m;
    int ring = 0;

    scenario = "the water follows the tower in the spectral realm";

    for (m = terrain->MorphDiffList; m->vindex >= 0; m++)
    {
        if (m->hz == WATER_Z)
        {
            const Position *v = (const Position *)&terrain->vertexList[m->vindex].vertex;
            double far = hypot(m->hx + m->x - RING_X, m->hy + m->y - RING_Y);

            CHECK((v->x == m->hx) && (v->y == m->hy) && (m->z == 0));
            CHECK((far > 1300) && (far <= 1350));
            CHECK((abs((m->x) * (m->hy - RING_Y) - (m->y) * (m->hx - RING_X)) < 4000));        /* straight to the middle */
            ring++;
        }
    }

    CHECK(ring == 16);
}

/* The two halves of the chamber have one light at their border, and it is less than before. */
static void check_water_light(void)
{
    static const int half[2] = { UNDRCT1, UNDRCT22 };
    Terrain *passage;
    int light[2][2], i, k;

    scenario = "the light of the water";

    for (i = 0; i < 2; i++)
    {
        Terrain *terrain = load_built(half[i])->terrain;
        TFace *face = water_group(terrain, i ? 1 : 5)->startLeaves->faceList;
        TVertex *v = &terrain->vertexList[face->face.v0];

        light[i][0] = v->r0;
        light[i][1] = terrain->MorphColorList[face->face.v0].morphColor15 & 31;

        for (k = 0; k < 3; k++)
        {
            CHECK((&v->r0)[k] == light[i][0]);
            CHECK(((terrain->MorphColorList[face->face.v0].morphColor15 >> (k * 5)) & 31) == light[i][1]);
        }
    }

    CHECK((abs(light[0][0] - light[1][0]) <= 1) && (abs(light[0][1] - light[1][1]) <= 1));
    CHECK((light[1][0] > 25) && (light[1][0] < 100) && (light[1][1] < 16));
    passage = load_built(UNDRCT4)->terrain;
    CHECK(passage->vertexList[water_group(passage, 5)->startLeaves->faceList->face.v0].r0 == 25);       /* the other rooms keep theirs */
}

/* A tile that sorts nearer than it is goes away near the camera (DRAW_DisplayPolytopeList_S). */
static void check_near_water(void)
{
    int i, k;

    for (i = 0; i < SHEETS; i++)
    {
        BSPLeaf *leaf = water_group(load_built(sheet[i].room)->terrain, sheet[i].group)->startLeaves;
        int behind = 0;

        scenario = unit[sheet[i].room];

        for (k = 0; k < leaf->numFaces; k++)
        {
            CHECK((leaf->faceList[k].attr == 8) && (leaf->faceList[k].sortPush >= 0));
            behind += leaf->faceList[k].sortPush == 16;
        }

        CHECK(behind == ((sheet[i].room == UNDRCT3) ? 4 : 0));
    }
}

/* Two floors of undrct2 and undrct20 do not cover his legs, and do not vanish near the camera */
static void check_floor_order(void)
{
    int i, k;

    for (i = 0; i < COUNT(ordered); i++)
    {
        const BSPTree *tree = load_built(ordered[i].room)->terrain->BSPTreeArray;
        const BSPLeaf *leaf;
        int found = 0;

        scenario = unit[ordered[i].room];

        for (leaf = tree->startLeaves; leaf < tree->endLeaves; leaf++)
        {
            for (k = 0; k < leaf->numFaces; k++)
            {
                CHECK((leaf->faceList[k].sortPush == 0) || (leaf->faceList[k].sortPush == ordered[i].built));
                found += leaf->faceList[k].sortPush != 0;
            }
        }

        CHECK(found == (ordered[i].built != 0));
    }
}

/* The lamp in the wall comes out to +y, and the other one stays */
static void check_lamp(void)
{
    const Level *level = load_built(UNDRCT1);
    int i, found = 0;

    scenario = "undrct1's lamps";

    for (i = 0; i < level->numIntros; i++)
    {
        const Intro *it = &level->introList[i];

        if ((strcmp(it->name, "lantrn") == 0) && (it->intronum == 0))
        {
            CHECK((it->position.x == lamp[0]) && (it->position.z == lamp[2]) && (abs(it->position.y - lamp[1] - 217) < 20));
            found++;
        }
        else if (strcmp(it->name, "lantrn") == 0)
        {
            CHECK((it->position.x == 1000) && (it->position.y == 2000) && (it->position.z == 3000));
            found++;
        }
    }

    CHECK(found == 2);
}

/* From one doorway of these rooms the other one shows, so far away. Raziel is in the room beside
 * them, and the game does not draw what is behind the second doorway. */
static void check_far_doorways(void)
{
    static const struct { int room, far; } row[] = { { UNDRCT8, 7039 }, { UNDRCT10, 5760 }, { UNDRCT21, 7130 } };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        Level *level = load_built(row[i].room);

        scenario = unit[row[i].room];
        CHECK((level->fogFar < row[i].far) && (level->fogFar > row[i].far - 200));
        check_fog(level, level->fogFar - 2000, level->fogFar);
    }

    scenario = "undrct12 has no fog of its own, and gets that of undrct11";
    check_fog(load_built(UNDRCT12), 5000, 7000);
}

/* The chamber's third water stands at the top of the upper doorway to undrct4. So the passage behind it is
 * full then. The chamber counts for it only while the gate is open. */
static void check_passage(void)
{
    static const struct { const char *name; int gate, chamber, height; } row[] =
    {
        { "the passage before its gate opens", 0, 2, 0 }, { "the passage with its gate open", 1, 2, PASSAGE_HALF },
        { "the passage behind the third water", 3, 3, PASSAGE_FULL }, { "the passage stays full", 3, 3, PASSAGE_FULL },
        { "another gate shuts", 3, 2, PASSAGE_HALF }, { "the third water again", 3, 3, PASSAGE_FULL },
        { "two gates shut", 3, 1, PASSAGE_HALF }, { "the third water once more", 3, 3, PASSAGE_FULL },
        { "the passage's gate shuts, and the chamber still has its third water", 5, 3, 0 }, { "the chamber falls too", 5, 2, 0 },
        { "the gate opens again", 1, 3, PASSAGE_FULL }, { "the gate is shut again, as before the puzzle", 0, 3, 0 },
        { "the gate opens before the others", 1, 0, PASSAGE_HALF }, { "the chamber dry again", 0, 0, 0 }
    };
    Event *gate, *chamber;
    Level *passage;
    int i, k;

    new_game(13);
    gameTrackerX.timeMult = 4096;
    chamber = event_of(load(UNDRCT1)->level, 1);
    gate = event_of(load(UNDRCT5)->level, 1);
    passage = load(UNDRCT4)->level;
    passage->waterZLevel = -4761;
    scenario = "the passage fills as fast as before";
    CHECK((event_of(passage, 1)->numActions == 4) && (event_of(passage, 1)->actionList[3]->data[15] == PASSAGE_FULL) && (event_of(passage, 1)->actionList[3]->data[16] == PASSAGE_TIME));

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        gate->eventVariables[0] = (short)row[i].gate;
        chamber->eventVariables[0] = (short)row[i].chamber;

        for (k = 0; k < 40; k++)
        {
            run_events();
            EVENT_ProcessMovingWater();
        }

        CHECK(passage->terrain->BSPTreeArray[0].localOffset.z == row[i].height);
        CHECK(passage->waterZLevel == -4761 + row[i].height);
    }
}

StreamUnit *STREAM_WhichUnitPointerIsIn(void *pointer)
{
    int i = 0;

    (void)pointer;          /* one room is loaded */

    while (StreamTracker.StreamList[i].used != 2)
    {
        i++;
    }

    return &StreamTracker.StreamList[i];
}

static unsigned long switched_on(Instance *instance, unsigned long query) { (void)instance; return query == queryPhysicalStatus; }

/* The state of a room's gate after a frame. The block is in the room `at`, or not loaded (-1), and Raziel is in the room `he`. */
static int run_gate(int room, int state, int pulled, int at, int x, int z, int he)
{
    static Object object;
    static PhysObProperties properties;
    static PhysObData data;
    Instance block = { .introUniqueID = (room == UNDRCT5) ? FAR_BLOCK : (room == UNDRCT12) ? HIGH_BLOCK : GATE_BLOCK, .object = &object, .data = &properties, .extraData = &data, .position = { .x = (short)x, .z = (short)z } };
    Instance lever = { .introUniqueID = GATE_LEVER, .object = &object, .queryFunc = pulled ? switched_on : NULL };
    Event *event;

    new_game(13);
    event = event_of(load(room)->level, 1);
    lever.currentStreamUnitID = hash_unit(unit[room]);
    EVENT_AddInstanceToInstanceList(&lever);

    if (at >= 0)
    {
        block.currentStreamUnitID = hash_unit(unit[at]);
        EVENT_AddInstanceToInstanceList(&block);
    }

    raziel.currentStreamUnitID = hash_unit(unit[he]);
    event->eventVariables[0] = (short)state;
    run_events();

    return event->eventVariables[0];
}

/* A shove that comes late puts the block under the gate while it shuts. The gate must open again. */
static void check_gates(void)
{
    static const struct { const char *name; int state, x, lever, opens; } row[] =
    {
        { "the lever, and a shut gate", 0, 360, 1, 1 }, { "the lever, and a gate that comes down", 5, 360, 1, 1 },
        { "a shut gate", 0, 360, 0, 0 }, { "a gate that comes down", 5, 360, 0, 0 },
        { "a gate that shuts on the block", 0, 1000, 0, 1 }, { "a gate that comes down on the block again", 5, 1000, 0, 1 },
        { "the lever, and a gate on the block", 0, 1000, 1, 1 }, { "a gate that opens over the block", 1, 1000, 0, 0 },
        { "a gate that shakes over the block", 2, 1000, 0, 0 }, { "the block holds the gate", 3, 1000, 1, 0 }
    };
    int i, k;

    for (i = 0; i < COUNT(gate); i++)
    {
        for (k = 0; k < COUNT(row); k++)
        {
            scenario = row[k].name;
            CHECK(run_gate(gate[i].room, row[k].state, row[k].lever, gate[i].room, row[k].x, 0, gate[i].room) == (row[k].opens ? GATE_RISES : row[k].state));
        }
    }
}

/* The gate of undrct5 takes the block of undrct8, and undrct12's the one behind the bars. An old save can have an open
 * gate and that block still at its first place, or not loaded. Then the gate stays open. undrct5's also waits for
 * Raziel, who shoves the block through the doorway: water that moves while he goes through it ends at a wrong height. */
static void check_far_blocks(void)
{
    static const struct { const char *name; int gate, state, pulled, room, x, z, he, after; } row[] =
    {
        { "undrct8's block on the marker", UNDRCT5, 3, 0, UNDRCT5, 1000, 0, UNDRCT5, 3 }, { "undrct8's block beside the marker", UNDRCT5, 3, 0, UNDRCT5, 360, 0, UNDRCT5, GATE_FALLS },
        { "undrct8's block at the other end of undrct5", UNDRCT5, 3, 0, UNDRCT5, 9900, 0, UNDRCT5, GATE_FALLS }, { "undrct8's block in the pit", UNDRCT5, 3, 0, UNDRCT5, 360, -1920, UNDRCT5, GATE_FALLS },
        { "undrct8's block in undrct5, and Raziel is not", UNDRCT5, 3, 0, UNDRCT5, 360, 0, UNDRCT8, 3 }, { "undrct8's block in its own room", UNDRCT5, 3, 0, UNDRCT8, 360, 0, UNDRCT5, 3 },
        { "undrct8's block in its own room, at the marker's place", UNDRCT5, 3, 0, UNDRCT8, 1000, 0, UNDRCT5, 3 }, { "undrct8's block is not loaded", UNDRCT5, 3, 0, -1, 0, 0, UNDRCT5, 3 },
        { "the lever, and undrct8's block still in its own room", UNDRCT5, 0, 1, UNDRCT8, 1000, 0, UNDRCT5, GATE_RISES },
        { "the block behind the bars", UNDRCT12, 3, 0, UNDRCT12, 1000, HIGH, UNDRCT12, 3 }, { "the block fell into the hall", UNDRCT12, 3, 0, UNDRCT12, 360, 0, UNDRCT12, GATE_FALLS },
        { "the block of undrct12 on the marker", UNDRCT12, 3, 0, UNDRCT12, 1000, 0, UNDRCT12, 3 }, { "the lever, and the block behind the bars", UNDRCT12, 0, 1, UNDRCT12, 1000, HIGH, UNDRCT12, GATE_RISES }
    };
    static const struct { const char *name; int room, from; long id, gone; } taken[] = { { "undrct5's own block is gone", UNDRCT5, UNDRCT8, FAR_BLOCK, 7448 }, { "undrct12's block beside the lever is gone", UNDRCT12, UNDRCT12, HIGH_BLOCK, 7449 } };
    int i, k;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        CHECK(run_gate(row[i].gate, row[i].state, row[i].pulled, row[i].room, row[i].x, row[i].z, row[i].he) == row[i].after);
    }

    for (i = 0; i < COUNT(taken); i++)
    {
        Level *level = load_built(taken[i].room);

        scenario = taken[i].name;
        CHECK((strcmp(level->introList[2].name, "marker") == 0) && (level->introList[2].UniqueID == taken[i].gone));
        CHECK((level->introList[0].UniqueID == GATE_MARKER) && (level->introList[1].UniqueID == GATE_LEVER));

        for (k = 1; k <= 6; k++)
        {
            const Event *event = event_of(level, k);
            const EventInstanceObject *block = (const EventInstanceObject *)event->instanceList[((k == 1) || (k == 6)) ? 2 : 0];

            CHECK((block->id == EVENT_ID_INSTANCE) && (block->unitID == hash_unit(unit[taken[i].from])) && (block->introUniqueID == taken[i].id));
        }
    }

    CHECK((load_built(UNDRCT12)->numIntros == 4) && (strcmp(load_built(UNDRCT12)->introList[3].name, "pshblk") == 0));
}

static const Picture *shows;             /* faces_in counts only the faces with this picture. NULL: all */

/* The first terrain group has so many drawn faces with all corners in the box. `side` is the axis of
 * their normal, with its sign (1 to 3), and `row` the picture's lines at the lowest and the highest corner. */
static int faces_in(Terrain *terrain, const short low[3], const short high[3], int side, const int row[2])
{
    unsigned char picture[ENTRY_SIZE];
    BSPLeaf *leaf;
    int found = 0, i, k, n;

    for (leaf = terrain->BSPTreeArray[0].startLeaves; leaf < terrain->BSPTreeArray[0].endLeaves; leaf++)
    {
        for (i = 0; i < leaf->numFaces; i++)
        {
            TFace *face = &leaf->faceList[i];
            const unsigned char *entry = (const unsigned char *)terrain->StartTextureList + face->textoff;
            SVector normal;
            int in = face->textoff != 0xFFFF;

            if (in && (shows != NULL))
            {
                put_picture(picture, shows, shows->h);
                in = (memcmp(entry + 2, picture + 2, 2) == 0) && (memcmp(entry + 6, picture + 6, 2) == 0);      /* the colours and the page */
            }

            for (k = 0; k < 3; k++)
            {
                const short *at = &terrain->vertexList[(&face->face.v0)[k]].vertex.x;

                for (n = 0; n < 3; n++)
                {
                    in = in && (at[n] >= low[n]) && (at[n] <= high[n]);
                }

                in = in && ((row == NULL) || (entry[k * 4 + 1] == row[at[2] == high[2]]));
            }

            COLLIDE_GetNormal((short)face->normal, (short *)terrain->normalList, &normal);
            found += in && ((side == 0) || ((&normal.x)[abs(side) - 1] * ((side < 0) ? -1 : 1) > 0));
        }
    }

    return found;
}

/* Seven panels of bars, whole from inside and from outside */
static void check_hall(void)
{
    static const short ring[8][2] = { { 19840, 19200 }, { 20480, 19371 }, { 20948, 19840 }, { 21120, 20480 }, { 21120, 21120 }, { 20948, 21760 }, { 20480, 22228 }, { 19840, 22400 } };
    static const struct { short low, high; int line[2]; } row[] = { { -3961, -3481, { 63, 157 } }, { -3481, -2841, { 220, 126 } }, { -2841, -2201, { 157, 63 } } };
    static const short low[3] = { 19840, 19200, -3961 }, high[3] = { 21120, 22400, -2201 }, under[3] = { 19840, 19200, -5000 };
    static const short base[2][3] = { { 21120, 20480, -4121 }, { 21120, 21120, -3961 } };
    Terrain *terrain = load_built(UNDRCT12)->terrain;
    const TextureFT3 *entry;
    int i, r, out, marked = 0;

    scenario = "undrct12's bars";

    for (i = 0; i < 7; i++)
    {
        const short *a = ring[i], *b = ring[i + 1];

        for (r = 0; r < COUNT(row); r++)
        {
            const short from[3] = { MIN(a[0], b[0]), a[1], row[r].low }, to[3] = { MAX(a[0], b[0]), b[1], row[r].high };

            out = (a[1] < 20800) ? -2 : 2;          /* the panels before the front look to -y, and those behind it to +y */
            CHECK(faces_in(terrain, from, to, (i == 3) ? 1 : out, row[r].line) == 2);
            CHECK(faces_in(terrain, from, to, (i == 3) ? -1 : -out, row[r].line) == 2);
        }
    }

    CHECK(faces_in(terrain, base[0], base[1], 1, NULL) == 2);
    CHECK(faces_in(terrain, low, high, 0, NULL) == 7 * COUNT(row) * 4 + 2);         /* and the floor and the wall there */
    CHECK(faces_in(terrain, under, high, 0, NULL) == 7 * COUNT(row) * 4 + 2 + 2 + 1);     /* and the base, and the bars below it */

    scenario = "a spirit goes through undrct12's bars";

    for (entry = terrain->StartTextureList; entry < terrain->EndTextureList; entry++)
    {
        marked += entry->attr == (BAR_FLAGS | LETS_THROUGH);
    }

    CHECK(marked == 2 + 7 * COUNT(row) * 4);        /* the room's own two pictures, and one for each new face */
}

/* the faces of a new flat square, which show the picture and are seen from this side only */
static void check_square(Terrain *terrain, const short low[3], const short high[3], int side, const Picture *picture)
{
    const int row[2] = { picture->y + picture->h - 1, picture->y };

    CHECK(faces_in(terrain, low, high, 0, NULL) == 2);
    shows = picture;
    CHECK(faces_in(terrain, low, high, side, (abs(side) == 3) ? NULL : row) == 2);
    shows = NULL;
}

/* The levers of undrct5 and undrct12 stand on a step, a curb high, which is open to three sides. The old floor is
 * still under it, for a block that stands there in an old save. */
static void check_steps(void)
{
    static const struct { int room, floor, curb; Picture picture; } step[] =
    {
        { UNDRCT5, 0, 1, { 160, 189, 64, 63, 0, 480, 253, 0 } }, { UNDRCT12, 4, 2, { 192, 0, 64, 63, 0, 240, 255, 0 } }      /* a place in `tile`, and the side with the curb */
    };
    static const int side[] = { -1, 1, 2, -2 };
    int i, k;

    for (i = 0; i < COUNT(step); i++)
    {
        const short *low = tile[step[i].floor].low, *end = tile[step[i].floor].high, high[3] = { end[0], end[1], (short)(low[2] + 160) }, top[3] = { low[0], low[1], high[2] };
        Level *level = load_built(step[i].room);

        scenario = unit[step[i].room];
        check_square(level->terrain, top, high, 3, &step[i].picture);
        CHECK(faces_in(level->terrain, low, high, 0, NULL) == 8 + 4);

        for (k = 0; k < COUNT(side); k++)
        {
            const int axis = abs(side[k]) - 1;
            short from[3] = { low[0], low[1], low[2] }, to[3] = { high[0], high[1], high[2] };

            from[axis] = to[axis] = (side[k] < 0) ? low[axis] : high[axis];

            if (side[k] != step[i].curb)
            {
                check_square(level->terrain, from, to, side[k], &step[i].picture);
            }
        }

        for (k = 0; k < 4; k++)
        {
            CHECK(faces_in(level->terrain, tile[step[i].floor + k].low, tile[step[i].floor + k].high, 0, NULL) == 2);
        }

        CHECK(level->introList[1].position.z == high[2]);
        CHECK(level->introList[1].position.x == gate[i + 1].lever[0]);
    }
}

/* undrct3's block stands in an alcove, which is dark at the back. */
static void check_alcove(void)
{
    static const struct { short low[3], high[3]; int side; Picture picture; } square[] =
    {
        { { 20479, 6079, -12121 }, { 20479, 6719, -11481 }, 1, { 208, 63, 64, 63, 0, 384, 255, 0 } }, { { 20479, 6079, -12121 }, { 21119, 6079, -11481 }, 2, { 208, 63, 64, 63, 0, 384, 255, 0 } },
        { { 20479, 6719, -12121 }, { 21119, 6719, -11481 }, -2, { 208, 63, 64, 63, 0, 384, 255, 0 } }, { { 20479, 6079, -12121 }, { 21119, 6719, -12121 }, 3, { 224, 126, 64, 63, 0, 304, 255, 0 } },
        { { 20479, 6079, -11481 }, { 21119, 6719, -11481 }, -3, { 144, 126, 64, 63, 0, 416, 253, 0 } }
    };
    static const short low[3] = { 20479, 6079, -12121 }, high[3] = { 21119, 6719, -11481 }, front[3] = { 21119, 6079, -12121 }, beside[3] = { 21119, 5439, -12121 }, beside_end[3] = { 21119, 6079, -11481 };
    Level *level = load_built(UNDRCT3);
    Terrain *terrain = level->terrain;
    Drm *february = &rooms[FEB_UNDRCT3];
    const BSPLeaf *leaf;
    int i, k, lit = 0, beside_it = 0, over_it = 0;

    scenario = "undrct3's alcove";
    CHECK((faces_in(terrain, low, high, 0, NULL) == 10) && (faces_in(terrain, front, high, 0, NULL) == 0) && (faces_in(terrain, beside, beside_end, 1, NULL) == 2));

    for (i = 0; i < COUNT(square); i++)
    {
        check_square(terrain, square[i].low, square[i].high, square[i].side, &square[i].picture);
    }

    /* the back has February's light, corner by corner, in both realms */
    for (i = 0; i < terrain->numVertices; i++)
    {
        const TVertex *v = &terrain->vertexList[i];

        if (v->vertex.x == low[0])
        {
            const unsigned short spectral = (unsigned short)terrain->MorphColorList[i].morphColor15;
            const long vertices = list_of(FEB_UNDRCT3, T_VERTICES), colours = list_of(FEB_UNDRCT3, T_MORPHCOLOR);
            const short at[3] = { v->vertex.x, v->vertex.y, v->vertex.z };
            const long same = find_corner(february, at);

            CHECK((same >= 0) && (memcmp(&v->r0, february->body + vertices + same * VERTEX_SIZE + 8, 3) == 0));
            CHECK(((spectral ^ g16(february, colours + same * 2)) & 0x7FFF) == 0);
            lit++;
        }
    }

    CHECK(lit == 4);
    CHECK(memcmp(&level->introList[2].position, alcove_block, sizeof(alcove_block)) == 0);
    scenario = "the wall round the alcove covers the block in it, but not Raziel beside it";

    for (leaf = terrain->BSPTreeArray->startLeaves; leaf < terrain->BSPTreeArray->endLeaves; leaf++)
    {
        for (k = 0; k < leaf->numFaces; k++)
        {
            const TFace *face = &leaf->faceList[k];
            const Vertex *a = &terrain->vertexList[face->face.v0].vertex, *b = &terrain->vertexList[face->face.v1].vertex, *c = &terrain->vertexList[face->face.v2].vertex;
            const int y = (a->y + b->y + c->y) / 3, z = (a->z + b->z + c->z) / 3;

            if (face->sortPush == 0)
            {
                continue;
            }

            CHECK((a->x == high[0]) && (b->x == high[0]) && (c->x == high[0]) && (face->sortPush < 0) && (face->sortPush > -10));
            CHECK((y > beside[1]) && (y < high[1] + 641));

            if (z < high[2])
            {
                beside_it++;
            }
            else
            {
                CHECK((z < high[2] + 640) && (face->sortPush > -3));       /* a lamp hangs there */
                over_it++;
            }
        }
    }

    CHECK((beside_it == 4) && (over_it == 6));
    CHECK(level->introList[1].position.z == gate[0].lever[2]);      /* its lever had a step before */
}

/* Nothing covers the steps: a step and its front stay, and so does a ramp beside the stairs. */
static void check_stairs(void)
{
    int i;

    for (i = 0; i < COUNT(stairs); i++)
    {
        const short *low = stairs[i].low, *high = stairs[i].high, beside[3] = { high[0], high[1] + 640, high[2] };
        Terrain *terrain = load_built(stairs[i].room)->terrain;

        scenario = unit[stairs[i].room];
        CHECK((faces_in(terrain, low, high, 0, NULL) == 2) && (faces_in(terrain, low, high, 3, NULL) == 1) && (faces_in(terrain, low, high, 2, NULL) == 1));
        CHECK(faces_in(terrain, low, beside, 0, NULL) == 3);
    }
}

/* Raziel holds an edge with an upright face under it. It shows from the water and from the walkway. */
static void check_edge(void)
{
    static const short low[3] = { 12800, 4470, -6187 }, high[3] = { 14080, 4470, -6047 };
    static const int line[2] = { 188, 174 };                /* the last 15 of the picture */

    scenario = "the edge of undrct1's walkway";
    CHECK(faces_in(load_built(UNDRCT1)->terrain, low, high, -2, line) == 4);
    CHECK(faces_in(load_built(UNDRCT1)->terrain, low, high, 2, line) == 4);
}

/* The walls of the chamber go on into the fog, which both halves have. The doorway between them goes up
 * with them, so he cannot jump over it. */
static void check_chamber(void)
{
    static const struct { const char *name; int room, index, top; const short (*tile)[3]; } half[] =
    {
        { "the walls of undrct1", UNDRCT1, 3, 8032, top1 }, { "the walls of undrct22", UNDRCT22, 0, 8038, top22 }
    };
    int i, z;

    for (i = 0; i < COUNT(half); i++)
    {
        const Door *door = &shape[half[i].room].door[half[i].index];
        const short *edge = half[i].tile[2];
        const short low[3] = { edge[0], edge[1], edge[2] }, high[3] = { (short)(edge[0] + 640), edge[1], (short)half[i].top }, over[3] = { 9999, 20000, 20000 };
        Door raised = *door;
        Level *level = load_built(half[i].room);
        MultiSignal *list[4];

        scenario = half[i].name;
        CHECK((faces_in(level->terrain, low, high, -2, NULL) == 2 * TOP_ROWS) && (faces_in(level->terrain, low, over, 0, NULL) == 2 * TOP_ROWS));
        check_fog(level, 6000, 8000);
        raised.high[2] = (short)half[i].top;
        check_doorway(level, half[i].index, door, &raised, 0);

        for (z = -11000; z < half[i].top; z += 500)
        {
            Door place = *door;

            place.low[2] = (short)(z - 10);
            place.high[2] = (short)(z + 10);
            CHECK((cross(level, &place, door->back, list) == 1) && (list[0]->signalNum == door->num));
        }
    }
}

/* Raziel leaves a room while its water rises. The game saves the room's height
 * of water after this call, so the water must be at its end. Then nothing
 * writes to the room's memory any more. The world moved by 500 when he went
 * through the doorway (STREAM_RelocateLevel). The water of the other room goes on. */
static void check_moving_water(void)
{
    StreamUnit *left, *other;
    TGroupObject water = { .attribute = ATTR_WATERMOVEZ, .arg = { 640, 200 } };
    int i;

    scenario = "a room that goes away while its water moves";
    memset(&StreamTracker, 0, sizeof(StreamTracker));
    EVENT_Init();
    left = load(UNDRCT1);
    other = load(CITY11);

    for (i = 0; i < 2; i++)
    {
        water.streamUnit = i ? other : left;
        water.bspTree = &water.streamUnit->level->terrain->BSPTreeArray[1];
        water.streamUnit->level->waterZLevel = -854;
        water.bspTree->localOffset.z = 40;
        water.bspTree->globalOffset.z = 40;
        EVENT_DoTGroupAction(&water, NULL);
    }

    gameTrackerX.timeMult = 4096;
    EVENT_ProcessMovingWater();
    CHECK((left->level->waterZLevel == -851) && (other->level->waterZLevel == -851));
    left->level->terrain->BSPTreeArray[0].globalOffset.z += 500;
    left->level->terrain->BSPTreeArray[1].globalOffset.z += 500;
    left->level->waterZLevel += 500;
    left->level->terrain->UnitChangeFlags = 0;
    EVENT_RemoveStreamToInstanceList(left);
    CHECK((left->level->terrain->BSPTreeArray[1].localOffset.z == 640) && (left->level->waterZLevel == 246));
    CHECK(left->level->terrain->UnitChangeFlags & 1);

    left->level->terrain->BSPTreeArray[1].localOffset.z = 7;
    EVENT_ProcessMovingWater();
    CHECK(left->level->terrain->BSPTreeArray[1].localOffset.z == 7);
    CHECK((other->level->waterZLevel == -848) && (other->level->terrain->BSPTreeArray[1].localOffset.z == 46));
}

static int uncut = 1;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

/* Terrain groups that move, as undrct1's five and undrct22's two do in one frame.
 * Each goes up to 640, and `back` frames later it goes down again, in `down`
 * frames. A script counts each move as done. */
static void check_moves(void)
{
    static const struct
    {
        const char *name;
        int uncut, groups, back, down, first, last;     /* where the first group and the last one end */
    } row[] =
    {
        { "eight groups in one frame", 1, 8, 0, 0, 640, 640 },
        { "water that turns round when all of it moves", 1, 8, 10, 100, 0, 0 },
        { "water that comes down faster than it went up", 1, 1, 10, 20, 0, 0 },
        { "water at its end turns round", 1, 8, 150, 100, 0, 0 },
        { "without -uncut: a sixth group", 0, 6, 0, 0, 640, 0 },
        { "without -uncut: water that comes down faster", 0, 1, 10, 20, 640, 640 }
    };
    int i, k, frame;

    for (i = 0; i < COUNT(row); i++)
    {
        BSPTree tree[8] = { { 0 } };
        Terrain terrain = { .BSPTreeArray = tree };
        Level level = { .terrain = &terrain, .waterZLevel = -854 };
        StreamUnit room = { .level = &level };

        scenario = row[i].name;
        uncut = row[i].uncut;
        EVENT_Init();
        gameTrackerX.timeMult = 4096;

        for (frame = 0; frame < 400; frame++)
        {
            for (k = 0; (k < row[i].groups) && ((frame == 0) || ((frame == row[i].back) && (row[i].down > 0))); k++)
            {
                TGroupObject move = { .attribute = (k == 0) ? ATTR_WATERMOVEZ : ATTR_MOVEZ, .arg = { frame ? 0 : 640, frame ? row[i].down : 100 } };

                move.streamUnit = &room;
                move.bspTree = &tree[k];
                EVENT_DoTGroupAction(&move, NULL);
            }

            EVENT_ProcessMovingWater();
        }

        CHECK((tree[0].localOffset.z == row[i].first) && (level.waterZLevel == -854 + row[i].first));
        CHECK(tree[row[i].groups - 1].localOffset.z == row[i].last);
    }

    uncut = 1;
}

/* a new game while water moves: nothing writes to the old room */
static void check_new_game(void)
{
    BSPTree tree[2] = { { 0 } };
    Level level = { 0 };
    StreamUnit room = { .level = &level };
    TGroupObject move = { .attribute = ATTR_MOVEZ, .streamUnit = &room, .arg = { 640, 100 } };
    int k;

    scenario = "a new game while water moves";
    EVENT_Init();

    for (k = 0; k < 2; k++)
    {
        move.bspTree = &tree[k];
        EVENT_DoTGroupAction(&move, NULL);

        if (k == 0)
        {
            EVENT_Init();
        }
    }

    EVENT_ProcessMovingWater();
    CHECK((tree[0].localOffset.z == 0) && (tree[1].localOffset.z == 6));
}

static void check_scenes(Level *level)
{
    EventInstanceObject **object = (EventInstanceObject **)level->PuzzleInstances->eventInstances[1]->instanceList;

    scenario = "the scenes";
    check_scene(level, 0, view_built, COUNT(view_built));
    check_scene(level, 1, speech_built, COUNT(speech_built));

    scenario = "the UniqueIDs";
    CHECK((level->introList[0].UniqueID == 6540) && (level->introList[1].UniqueID == 6541));
    CHECK((object[0]->introUniqueID == 6540) && (object[1]->introUniqueID == 6541) && (object[2]->introUniqueID == 3214));
    CHECK(strcmp(level->dynamicMusicName, "ct") == 0);
}

/* --- the pictures --- */

/* A picture is as before in the block of each room that shows it. The room
 * that has it is one of these. The pipe shows pictures of undrct1. */
static void check_picture(int room, int i, const Picture *p)
{
    int pipe = (shape[room].layout == AS_FEBRUARY), moved = (built[room][0].data != NULL), there, k;
    int from = pipe ? 1 << room | 1 << UNDRCT1 | ((room == CITY12) ? 1 << CITY11 | 1 << CITY10 : 0) : p->from;
    Drm *before = &rooms[room], after = { 0 };
    const unsigned char *old = before->body + g32(before, g32(before, 0) + terrain_at(shape[room].layout, T_TEXSTART)) + i * entry_size(shape[room].layout), *new = old;
    unsigned char stone[ENTRY_SIZE];

    if (moved)
    {
        CHECK(drm_load(&after, built[room][0].data, built[room][0].size));
        new = after.body + g32(&after, g32(&after, 0) + T_TEXSTART) + i * ENTRY_SIZE;
    }

    /* the roof's triangle in city16 is turned, so its last two corners changed places */
    CHECK((new[4] - new[0] == p->w - 1) && (new[5] + new[9] == 2 * new[1] + p->h - 1) && ((new[5] == new[1]) || (new[9] == new[1])));

    if (pipe)
    {
        const ImageMove *m = moves, *own;
        Picture at;

        while (!(m->of & (1 << room)) || (m->x != p->x) || (m->y != p->y))
        {
            m++;
        }

        at = (Picture){ m->toX, m->toY, p->w, p->h, 0, m->toClutX, m->toClutY, 0 };

        for (own = moves; own < moves + COUNT(moves); own++)
        {
            if ((own->rooms & (1 << room)) && (own->toX == m->toX) && (own->toY == m->toY))
            {
                at = (Picture){ own->x, own->y, p->w, p->h, 0, own->clutX, own->clutY, 0 };     /* undrct1's stone moves too */
            }
        }

        put_picture(stone, &at, p->h);
        old = stone;
    }

    for (there = 0; there < UNDERCITY_ROOMS; there++)
    {
        unsigned char *file = built[there][1].data;

        for (k = 0; (from & (1 << there)) && (k < p->w * p->h); k++)
        {
            CHECK(colour_at(new, file ? (unsigned short *)(file + CRM_HEADER) : blocks[there][0], k % p->w, k / p->w) ==
                  colour_at(old, blocks[pipe ? UNDRCT1 : room][0], k % p->w, k / p->w));
        }
    }

    drm_free(&after);
}

/* the rooms beside one whose pictures move */
static const struct { int room, beside; } shown[] =
{
    { CITY9, 1 << CITY8 | 1 << CITY10 | 1 << UNDRCT25 }, { UNDRCT3, 1 << UNDRCT20 | 1 << UNDRCT26 }, { UNDRCT5, 1 << UNDRCT8 | 1 << UNDRCT21 },
    { UNDRCT9, 1 << UNDRCT8 }, { UNDRCT11, 1 << UNDRCT10 | 1 << UNDRCT12 }, { UNDRCT12, 1 << UNDRCT11 }, { UNDRCT15, 1 << UNDRCT1 | 1 << UNDRCT16 }
};

/* a picture that only one room has gets its new place in the blocks of all rooms beside it */
static void check_tables(void)
{
    int i, k;

    scenario = "the rooms that show a picture";
    CHECK(COUNT(copies) == 18);     /* pictures_of has its rooms from this table, so it does not see a lost row */

    for (i = 0; i < COUNT(shown); i++)
    {
        for (k = 0; k < COUNT(moves); k++)
        {
            CHECK((moves[k].of != 1 << shown[i].room) || (moves[k].rooms == (1 << shown[i].room | shown[i].beside)));
        }
    }
}

static void check_pictures(void)
{
    Picture picture[PICTURES];
    int room, i;

    CHECK((added == 51) && (built[UNDRCT17][2].size > 0) && (built[UNDRCT17][3].size > 0) && (built[UNDRCT25][2].size > 0) && (built[UNDRCT24][1].size > 0) && (built[UNDRCT23][0].data == NULL) && (built[UNDRCT23][1].data == NULL));     /* the warp gate's room keeps its files */

    for (room = 0; room < FEB_UNDRCT1; room++)        /* check_railing has February's */
    {
        scenario = unit[room];
        CHECK(first_clash(moves, COUNT(moves), copies, COUNT(copies), room) < 0);

        for (i = pictures_of(room, picture) - 1; i >= 0; i--)
        {
            check_picture(room, i, &picture[i]);
        }
    }
}

/* --- refusals: no file, and the reason --- */

/* A refusal serves no picture. To find the best 16 colours of each picture would take most of the test's time. */
static int refusing;
int __real_area_convert_sixteen_colours(unsigned short *pix, int w, int h, unsigned short colours[16]);

int __wrap_area_convert_sixteen_colours(unsigned short *pix, int w, int h, unsigned short colours[16])
{
    if (refusing)
    {
        memset(pix, 0, (size_t)(w * h) * sizeof(*pix));
        return 0;
    }

    return __real_area_convert_sixteen_colours(pix, w, h, colours);
}

static void check_refusal(const char *why)
{
    char report[128];

    CHECK((build(report, sizeof(report)) == 0) && (added == 0));
    CHECK(strcmp(report, why) == 0);
}

static void check_missing(void)
{
    char why[64], read[UNDERCITY_FILES][KINDS];
    int i;

    scenario = "a missing file";
    memcpy(read, asked, sizeof(read));

    for (i = 0; i < UNDERCITY_FILES * KINDS; i++)
    {
        if (!read[i / KINDS][i % KINDS])
        {
            continue;
        }

        make_rooms();
        missing = i;
        snprintf(why, sizeof(why), "%s is missing or not as expected", unit[i / KINDS]);
        check_refusal(why);
    }
}

/* --- what each refusal spoils: `at` is an index, a field or a word --- */

static void end_early(int room, int at) { (void)at; cut = room; }
static void no_fight(int room, int at) { (void)room; noFight = at; }
static void no_line(int room, int at) { (void)room; noLine = at; }
static void no_way(int room, int at) { (void)room; noWay = at; }

/* signal or portal `at` of a room has another number, its vertex another x, its picture another table */
static void other_signal(int room, int at) { p32(&rooms[room], list_of(room, T_SIGNALS) + at * 40 + 4, 24); }
static void other_portal(int room, int at) { p32(&rooms[room], list_of(room, T_PORTALS) + 4 + at * PORTAL_SIZE + 0x10, 9); }
static void other_vertex(int room, int at) { p16(&rooms[room], list_of(room, T_VERTICES) + at * VERTEX_SIZE, 0); }
static void other_normal(int room, int at) { p16(&rooms[room], list_of(room, T_FACES) + at * FACE_SIZE + 8, WALL_NORMAL); }
static void other_clut(int room, int at) { rooms[room].body[list_of(room, T_TEXSTART) + at * entry_size(shape[room].layout) + 2] ^= 1; }

static long event_at(int room, int at)
{
    Drm *d = &rooms[room];

    return g32(d, g32(d, offsetof(Level, PuzzleInstances)) + 4 + at * 4);
}

/* event `at` has another number, or its first object another UniqueID or unit */
static void other_event(int room, int at) { p16(&rooms[room], event_at(room, at), 5); }
static void other_object(int room, int at) { p32(&rooms[room], g32(&rooms[room], g32(&rooms[room], event_at(room, at) + E_OBJECTS)) + O_ID, 5); }
static void other_unit(int room, int at) { p32(&rooms[room], g32(&rooms[room], g32(&rooms[room], event_at(room, at) + E_OBJECTS)) + O_UNIT, 5); }
static void other_intro(int room, int at) { p32(&rooms[room], list_of(room, offsetof(Terrain, introList)) + at * INTRO_SIZE + 0x10, 5); }

/* the signals' faces, in the last group, are not the last of the list */
static void other_leaf(int room, int at)
{
    Drm *d = &rooms[room];
    long leaf = g32(d, list_of(room, T_TREES) + (g32(d, g32(d, 0) + T_NUMTREES) - at) * TREE_SIZE);

    p16(d, leaf + 0xC, g16(d, leaf + 0xC) - 1);
}

static void no_intros(int room, int at)
{
    int i;

    for (i = 0; i < rooms[room].count; i++)
    {
        if (rooms[room].relocs[i] == g32(&rooms[room], 0) + at)
        {
            memmove(&rooms[room].relocs[i], &rooms[room].relocs[i + 1], (size_t)(--rooms[room].count - i) * sizeof(long));
        }
    }

    p32(&rooms[room], g32(&rooms[room], 0) + at, 0);
    p32(&rooms[room], g32(&rooms[room], 0) + at - 4, 0);
}

/* the word `old` of a scene is another one */
static void other_word(int room, int scene, const short *w, int n, int old)
{
    int i;

    for (i = 0; (i < n) && (w[i] != old); i++)
    {
    }

    CHECK(i < n);
    p16(&rooms[room], g32(&rooms[room], scene_code[scene] + 4) + i * 2, 300);
}

/* the last group of an event's water is not water */
static void other_rise(int room, int number)
{
    Drm *d = &rooms[room];
    long ev = find_event(d, number), code = g32(d, g32(d, ev + E_ACTIONS) + (d->body[ev + 4] - 1) * 4);

    p16(d, g32(d, code + 4) + (g16(d, code) - 4) * 2, ATTR_MOVEZ);
}

/* one of the lever's two conditions, or the one of event 6, does not ask this */
static void other_question(int room, int at)
{
    static const struct { int event, condition, asks; } question[] =
    {
        { 1, 0, ATTR_VARIABLE }, { 1, 1, ATTR_SWITCHON }, { 1, 1, ATTR_VARIABLE }, { 1, 1, ATTR_POSITION }, { 6, 0, ATTR_POSITION }
    };
    Drm *d = &rooms[room];
    long code = g32(d, g32(d, find_event(d, question[at].event) + E_CONDITIONS) + question[at].condition * 4), w = g32(d, code + 4);

    while ((g16(d, w) != 2) || (g16(d, w + 2) != question[at].asks))        /* ATTR(asks) */
    {
        w += 2;
    }

    p16(d, w + 2, ATTR_ANIMATE);
}

/* the first corner that moves is the end of the list */
static void no_bends(int room, int at) { (void)at; p16(&rooms[room], list_of(room, T_MORPHDIFF) + 6, -1); }

/* the list of corners that move names one that the room does not have */
static void no_corner(int room, int at) { (void)at; p16(&rooms[room], list_of(room, T_MORPHDIFF) + 6, 30000); }

static void other_voice(int room, int at) { other_word(room, 0, view, COUNT(view), at); }
static void other_pose(int room, int at) { other_word(room, 1, speech, COUNT(speech), at); }

#define NO_SCRIPT   "the switches or the water are not as expected"
#define NO_WALL     "the walls of the main chamber or the alcove, the lamp, the levers' steps, undrct12's bars or the stairs are not as expected"

int main(void)
{
    static const struct { const char *name; void (*spoil)(int room, int at); int room, at; const char *why; } refusals[] =
    {
        { "a block of city10 that ends early", end_early, CITY10, 0, "city10 is missing or not as expected" },
        { "a block of city9 that ends early", end_early, CITY9, 0, "city9 is missing or not as expected" },
        { "another picture in city9", other_clut, CITY9, 0, "the textures are not as expected" },
        { "another picture in city12", other_clut, CITY12, 0, "the textures are not as expected" },
        { "another picture in city16", other_clut, CITY16, 0, "the textures are not as expected" },
        { "another picture in undrct12", other_clut, UNDRCT12, FIRST_MOVED + 3, "the textures are not as expected" },
        { "another switch in event 6 of undrct17", other_object, UNDRCT17, 1, NO_SCRIPT },
        { "another switch in event 7 of undrct17", other_object, UNDRCT17, 0, NO_SCRIPT },
        { "another unit in event 7 of undrct1", other_unit, UNDRCT1, 1, NO_SCRIPT },
        { "another unit in event 7 of undrct22", other_unit, UNDRCT22, 1, NO_SCRIPT },
        { "a water group less in event 7 of undrct1", other_rise, UNDRCT1, 7, NO_SCRIPT },
        { "a water group less in event 2 of undrct22", other_rise, UNDRCT22, 2, NO_SCRIPT },
        { "undrct4's event 2 has another number", other_event, UNDRCT4, 0, NO_SCRIPT },
        { "undrct4's event 1 has another number", other_event, UNDRCT4, 1, NO_SCRIPT },
        { "undrct1's first tower with other water", other_vertex, UNDRCT1, TOP_CORNERS + 3 + 50 + 6, NO_SCRIPT },
        { "undrct1's second tower with other water", other_vertex, UNDRCT1, TOP_CORNERS + 3 + 25 + 6, NO_SCRIPT },
        { "undrct1's middle tower at another place", other_vertex, UNDRCT1, TOP_CORNERS + 3 + 75, NO_SCRIPT },
        { "undrct1's list of bends with a corner that is not there", no_corner, UNDRCT1, 0, NO_SCRIPT },
        { "undrct12 without a hatch", other_leaf, UNDRCT12, 1, "undrct12's hatch to undrct11 is not as expected" },
        { "another number of the lever's event in undrct3", other_event, UNDRCT3, 0, NO_SCRIPT },
        { "another number of the lever's event in undrct5", other_event, UNDRCT5, 0, NO_SCRIPT },
        { "another number of the lever's event in undrct12", other_event, UNDRCT12, 0, NO_SCRIPT },
        { "undrct5's shut gate has another state", other_question, UNDRCT5, 0, NO_SCRIPT },
        { "undrct5's gate that comes down has another lever", other_question, UNDRCT5, 1, NO_SCRIPT },
        { "undrct5's gate that comes down has another state", other_question, UNDRCT5, 2, NO_SCRIPT },
        { "undrct5's gate that comes down has another block", other_question, UNDRCT5, 3, NO_SCRIPT },
        { "undrct5's gate stays open for another block", other_question, UNDRCT5, 4, NO_SCRIPT },
        { "undrct5 without its own block", other_intro, UNDRCT5, 2, NO_SCRIPT },
        { "undrct8 without a block", other_intro, UNDRCT8, 0, NO_SCRIPT },
        { "undrct12 without the block beside the lever", other_intro, UNDRCT12, 2, NO_SCRIPT },
        { "undrct12 without the block behind the bars", other_intro, UNDRCT12, 3, NO_SCRIPT },
        { "another object in event 2 of undrct5", other_object, UNDRCT5, 1, NO_SCRIPT },
        { "another object in event 5 of undrct5", other_object, UNDRCT5, 4, NO_SCRIPT },
        { "undrct5 without its event 4", other_event, UNDRCT5, 3, NO_SCRIPT },
        { "undrct5 without a lever", other_intro, UNDRCT5, 1, NO_WALL },
        { "undrct12 without a lever", other_intro, UNDRCT12, 1, NO_WALL },
        { "another wall in front of undrct3's alcove", other_vertex, UNDRCT3, ROOM_VERTICES + STAIR_VERTICES, NO_WALL },
        { "undrct3 with another wall round the alcove", other_vertex, UNDRCT3, ROOM_VERTICES + STAIR_VERTICES + 8, NO_WALL },
        { "undrct1 without the lamp in the wall", other_intro, UNDRCT1, 1, NO_WALL },
        { "undrct3 without a block", other_intro, UNDRCT3, 2, NO_WALL },
        { "a February undrct3 without a block", other_intro, FEB_UNDRCT3, 0, NO_WALL },
        { "a February undrct3 without its alcove", other_vertex, FEB_UNDRCT3, ROOM_VERTICES, NO_WALL },
        { "the walkway at another place", other_vertex, UNDRCT1, ROOM_VERTICES, NO_WALL },
        { "undrct1 without the doorway to its other half", other_portal, UNDRCT1, 3, NO_WALL },
        { "undrct22 without the doorway to its other half", other_portal, UNDRCT22, 0, NO_WALL },
        { "other bars in undrct12", other_clut, UNDRCT12, OWN, NO_WALL },
        { "a ramp in undrct3 with a face less", other_normal, UNDRCT3, 1, NO_WALL },
        { "another ramp in undrct8", other_vertex, UNDRCT8, ROOM_VERTICES, NO_WALL },
        { "another ramp in undrct9", other_vertex, UNDRCT9, ROOM_VERTICES + 5 * STAIR_VERTICES, NO_WALL },
        { "another ramp in undrct12", other_vertex, UNDRCT12, ROOM_VERTICES + HALL_VERTICES, NO_WALL },
        { "another ramp by undrct12's second block", other_vertex, UNDRCT12, ROOM_VERTICES + HALL_VERTICES + STAIR_VERTICES, NO_WALL },
        { "a switch that undrct17 lacks", other_intro, UNDRCT17, 1, NO_SCRIPT },
        { "no fight in undrct17", no_fight, UNDRCT17, 1, "the Priestess' room is not as expected" },
        { "no place for the scene in city9", no_line, CITY9, 1, "city9 has no place for the scene after the Priestess" },
        { "another way behind undrct17", no_way, UNDRCT17, 1, "the way is not as expected" },
        { "another doorway 1 in city10", other_portal, CITY10, 0, "the cellar's doorways are not as expected" },
        { "another doorway 2 in city10", other_portal, CITY10, 1, "the cellar's doorways are not as expected" },
        { "another doorway 3 in city10", other_portal, CITY10, 2, "the cellar's doorways are not as expected" },
        { "another doorway in undrct25", other_signal, UNDRCT25, 1, "the doorways are not as expected" },
        { "the arch at another place", other_vertex, CITY9, 5, "the doorways are not as expected" },
        { "the cistern's mouth at another place", other_vertex, CITY11, 5, "the pipe's mouths are not as expected" },
        { "another wall in undrct1", other_vertex, UNDRCT1, DOORS * 4 + 6, "the pipe's mouths are not as expected" },     /* six faces have it */
        { "another leaf in undrct1", other_leaf, UNDRCT1, 1, "the pipe's mouths are not as expected" },
        { "another event in undrct24", other_event, UNDRCT24, 0, "the camera's rooms are not as expected" },
        { "another event in undrct25", other_event, UNDRCT25, 0, "the camera's rooms are not as expected" },
        { "another doorway in undrct24", other_signal, UNDRCT24, 1, "the camera's rooms are not as expected" },
        { "another roof in city16", other_vertex, CITY16, DOORS * 4 + FLOOR + 1, "the pipe's roof is not as expected" },
        { "another portal 1 in city12", other_portal, CITY12, 0, "the pipe's portals are not as expected" },
        { "another portal 98 in city12", other_portal, CITY12, 1, "the pipe's portals are not as expected" },
        { "another portal 97 in city16", other_portal, CITY16, 0, "the pipe's portals are not as expected" },
        { "another trigger 3 in undrct15", other_signal, UNDRCT15, 0, "undrct15's doorway to undrct1 is not as expected" },
        { "another portal 2 in undrct1", other_portal, UNDRCT1, 1, "undrct1's upper doorway to undrct4 is not as expected" },
        { "another trigger 2 in undrct4", other_signal, UNDRCT4, 1, "undrct1's upper doorway to undrct4 is not as expected" },
        { "another portal 4 in undrct15", other_portal, UNDRCT15, 1, "undrct15's doorway to undrct1 is not as expected" },
        { "another place of the elbow", other_vertex, CITY12, DOORS * 4 + FLOOR + 1, "the pipe's ends are not as expected" },
        { "another trigger 1 in city12", other_signal, CITY12, 0, "the pipe's doorways are not as expected" },
        { "another trigger 98 in city12", other_signal, CITY12, 1, "the pipe's doorways are not as expected" },
        { "another trigger 97 in city16", other_signal, CITY16, 0, "the pipe's doorways are not as expected" },
        { "another trigger 2 in city16", other_signal, CITY16, 1, "the pipe's mouths are not as expected" },
        { "another portal 2 in city16", other_portal, CITY16, 1, "the pipe's mouths are not as expected" },
        { "another doorway 11 in undrct17", other_portal, UNDRCT17, 0, "the light of undrct24 or undrct25 is not as expected" },
        { "a February undrct1 that does not bend", no_bends, FEB_UNDRCT1, 0, "February's undrct1, undrct10, undrct11 or undrct22 is not as expected" },
        { "a February undrct11 that does not bend", no_bends, FEB_UNDRCT11, 0, "February's undrct1, undrct10, undrct11 or undrct22 is not as expected" },
        { "a February undrct22 without its railing", other_vertex, FEB_UNDRCT22, DOORS * 4 + FLOOR, "February's undrct1, undrct10, undrct11 or undrct22 is not as expected" },
        { "another voice", other_voice, CITY9, 299, "the scenes of April's city9 are not as expected" },
        { "another pose", other_pose, CITY9, 7, "the scenes of April's city9 are not as expected" },
        { "a scene that never gives Raziel back", other_voice, CITY9, ATTR_STARTCONTROL, "the scenes of April's city9 are not as expected" },
        { "no event -2", other_event, CITY9, 1, "the scenes of April's city9 are not as expected" },
        { "no event 1", other_event, CITY9, 2, "the scenes of April's city9 are not as expected" },
        { "no event 2", other_event, CITY9, 3, "the scenes of April's city9 are not as expected" },
        { "the disc's city9 without a flag", other_intro, DISC_CITY9, 12, "the disc's city9 is not as expected" },
        { "the disc's city9 without its event", other_event, DISC_CITY9, 0, "the disc's city9 is not as expected" },
        { "no intros in city9", no_intros, CITY9, 0xC, "a prototype's room has no objects" },
        { "no intros in city12", no_intros, CITY12, 0xC, "a prototype's room has no objects" },
        { "no intros in city16", no_intros, CITY16, 0xC, "a prototype's room has no objects" }
    };
    char report[128];
    int i;

    scenario = "the report";
    make_blocks();
    make_rooms();
    CHECK((build(report, sizeof(report)) == 1) && (strcmp(report, "through the cistern and the pipe, and out by April's city9") == 0));
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    check_doorways();
    check_twin_doorways();
    check_arch();
    check_pipe_rooms();
    check_roof();
    check_ends();
    check_light(CITY12, 0, 109, 125, 129, 22510);       /* at the cistern's rim */
    check_light(CITY16, 4, 56, 55, 53, 12274);              /* at undrct1's */
    check_light(CITY16, 0, 93, 105, 107, 19438);            /* a third of the way */
    check_light(CITY16, DOORS * 4 + FLOOR, 103, 106, 73, 13728);        /* the bright spot */
    check_wall();
    check_last_rooms();
    check_bends();
    check_railing();
    check_scenes(load_built(CITY9));
    check_exit("out of undrct25 to city9", UNDRCT25, 22, CITY9, 0);
    check_exit("out of undrct24", UNDRCT24, 10, UNDRCT1, 0);        /* in place of undrct17, which gives the camera back one time only */
    check_exit("from undrct25 to undrct24", UNDRCT25, 21, UNDRCT24, 1);
    check_pipe_cameras();
    check_night_scenes();
    check_tables();
    check_pictures();
    check_switches();
    check_lower_water();
    check_water_heights();
    check_passage();
    check_single_water();
    check_thin_tower();
    check_water_light();
    check_near_water();
    check_floor_order();
    check_lamp();
    check_far_doorways();
    check_gates();
    check_far_blocks();
    check_steps();
    check_alcove();
    check_hall();
    check_stairs();
    check_edge();
    check_chamber();
    check_moving_water();
    check_moves();
    check_new_game();
    check_save();
    check_citizens();
    check_saved_objects();
    refusing = 1;
    check_missing();

    for (i = 0; i < COUNT(refusals); i++)
    {
        scenario = refusals[i].name;
        make_rooms();
        refusals[i].spoil(refusals[i].room, refusals[i].at);
        check_refusal(refusals[i].why);
    }

    puts("undercity: ok");

    return 0;
}
