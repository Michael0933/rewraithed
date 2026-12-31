/* uncut_pillars_way.c: the hole over pillars9 leads through the tunnel and the canyon to a
 * gap in the wall of pillars6. The hall that joined the two is shut on both sides. cathy3
 * has no door for the sword, and a slab is in the doorway of tompil1 until Kain is beaten.
 * The rooms are the test's own. Only the places, the counts and the picture table that the
 * builder looks for are the game's. The file is included, for that table. */
#include "../../../src/uncut/uncut_pillars_way.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"
#include "../common/way_rooms.h"

static int story;       /* what the story's scripts answer */

int pillars_story(Drm *cathy55, Drm *pillars1, Drm *pillars9)
{
    CHECK((cathy55 == &level[CATHY55]) && (pillars1 == &level[PILLARS1]) && (pillars9 == &level[PILLARS9]));

    return story;
}

#define FLOORS(x, y, z) FLOOR(x, y, z), FLOOR((x) + 200, y, z), FLOOR((x) + 400, y, z), FLOOR((x) + 600, y, z)
#define WALL_TILE(x, z) { UPRIGHT((x) + 640, WALL_Y, x, WALL_Y, z, (z) + 640), 0, NULL }

/* The court: the plug, the rock round it, and the climbing wall with one face across two
 * tiles. Then a wall beside it. Group 1 has the torch that goes, and the other one. */
enum { PLUG, RIM = 2, RIBS, ACROSS = RIBS + 8, BESIDE, TORCH_PIECE, OTHER_TORCH = TORCH_PIECE + 9, COURT_DRAWN };
#define FLAME(n)        { UPRIGHT(-6700 + (n) * 10, -1500, -6690 + (n) * 10, -1500, -3300, -3200), 0, NULL }
static const Piece4 court_piece[] =
{
    QUAD(-7950, -629, -1240, -7551, -691, -1880, -7154, -1000, -1880, -7154, -1000, -1240),
    QUAD(-7940, -640, -1240, -7154, -1000, -1240, -7154, -1000, -600, -7930, -700, -600),
    QUAD(-7930, -631, -592, -7154, -1267, -592, -7154, -1267, 0, -7930, -631, 0),
    { { { -6186, WALL_Y, -3800 }, { -6826, WALL_Y, -3800 }, { -6826, WALL_Y, -3160 }, { -6186, WALL_Y, -3160 } }, 0, NULL },
    { { { -6186, WALL_Y, -3160 }, { -6826, WALL_Y, -3160 }, { -6826, WALL_Y, -2520 }, { -6186, WALL_Y, -2520 } }, 0, NULL },
    WALL_TILE(-6825, -2520), WALL_TILE(-6825, -1880), WALL_TILE(-6825, -1240), WALL_TILE(-6185, -2520), WALL_TILE(-6185, -1880), { UPRIGHT(-5545, WALL_Y, -5865, WALL_Y, -1240, -600), 0, NULL },
    { { { -5705, WALL_Y, -2200 }, { -6345, WALL_Y, -2200 }, { -6345, WALL_Y, -1880 }, { -5705, WALL_Y, 0 } }, 0, NULL },
    { UPRIGHT(-4900, WALL_Y, -5540, WALL_Y, -1240, -600), 0, NULL },
    FLAME(0), FLAME(1), FLAME(2), FLAME(3), FLAME(4), FLAME(5), FLAME(6), FLAME(7), FLAME(8), FLAME(160),
    { UPRIGHT(-5223, -1890, -6507, -1890, -3800, -1880), ARCH_DOORWAY, "pillars8,96" }, { UPRIGHT(3000, 0, 3000, 900, 0, 900), 21, "clfpil2,22" }
};

/* the blind door beside the arch, 1600 further, and a wall that both rooms have */
static const Piece4 blind_piece[] = { { UPRIGHT(-3630, -1890, -4900, -1890, -3790, -1890), 0, NULL }, FLOORS(0, 0, 0) };

/* The tunnel: its floor and roof at the hole, up to 20 away from the rock, and its other end */
#define HX(x)           ((x) - 214)     /* from the court to the tunnel */
#define HY(y)           ((y) + 11449)
#define HZ(z)           ((z) + 3800)
enum { TUNNEL_ROOF = 1, TUNNEL_END, TUNNEL_MIDDLE };
static const Piece4 tunnel_piece[] =
{
    QUAD(HX(-7930), HY(-631), HZ(-1886), HX(-7154), HY(-1267), HZ(-1886), -8000, 9000, 2000, -8900, 9600, 2000),
    QUAD(HX(-7920), HY(-641), HZ(-602), HX(-7164), HY(-1257), HZ(-602), -8000, 9000, 3300, -8900, 9600, 3300),
    QUAD(-11000, 12000, 4400, -12000, 12000, 4400, -12000, 12500, 4400, -11000, 12500, 4400), FLOORS(-10000, 11000, 4000), FLOORS(-10000, 11200, 4000), FLOORS(-10000, 11400, 4000),
    { UPRIGHT(-11000, 12500, -12000, 12500, 4400, 5400), 16, "pillars7,15" }, { UPRIGHT(HX(-7930), HY(-631), HX(-7154), HY(-1267), HZ(-1886), HZ(-592)), TUNNEL_DOORWAY, "pillars9,18" }
};

/* The canyon: its stream, the rock and its two ends. Then the lip of rock over pillars6's stains, with one face over it */
enum { STREAM, BANK, CANYON_START, GAP_FLOOR, LIP };
static const Piece4 canyon_piece[] =
{
    QUAD(-9000, 7000, 3000, -8000, 7000, 3000, -8000, 8000, 3000, -9000, 8000, 3000), QUAD(-9000, 7000, 2940, -8000, 7000, 2940, -8000, 8000, 2940, -9000, 8000, 2940),
    QUAD(-11000, 12500, 4400, -12000, 12500, 4400, -12000, 13000, 4400, -11000, 13000, 4400), QUAD(-5119, 19900, 1290, -5119, 21700, 1290, -5800, 21700, 1280, -5800, 19900, 1280),
    { UPRIGHT(-5120, 2838, -5120, 3478, 1280, 1500), 0, NULL }, { { { -5120, 3478, 1280 }, { -5120, 4118, 1280 }, { -5120, 3735, 1486 }, { -5120, 3478, 1919 } }, 0, NULL },
    FLOORS(0, 0, 4000), FLOORS(0, 200, 4000), FLOORS(0, 400, 4000), FLOORS(0, 600, 4000), FLOORS(0, 800, 4000),
    { UPRIGHT(-11000, 12500, -12000, 12500, 4400, 5400), 15, "pillars8,16" }, { UPRIGHT(-5119, 22112, -5119, 18848, 1280, 4494), CANYON_DOORWAY, "pillars6,13" }
};

/* pillars6's west wall, 20 tiles that April stains, a wall over it that goes, the seam, and the door that hangs over its doorway */
enum { STAINED, STAINED_PIECES = 20, OLD_WALL = STAINED_PIECES, SEAM, FAR_WALL, HANGING_DOOR };
#define STAIN(y, z)     { UPRIGHT(-5120, y, -5120, (y) + 640, z, (z) + 640), 0, NULL }
#define STAIN_ROW(z)    STAIN(18560, z), STAIN(19200, z), STAIN(19840, z), STAIN(20480, z), STAIN(21120, z)
static const Piece4 yard_piece[] =
{
    STAIN_ROW(0), STAIN_ROW(640), STAIN_ROW(1280), STAIN_ROW(1920), { UPRIGHT(-5300, 19000, -5300, 22000, 2600, 4500), 0, NULL },
    QUAD(-6500, 15300, 2540, -5600, 15300, 2540, -5600, 14700, 2540, -6500, 14700, 2540), FLOOR(0, 0, 0),
    { UPRIGHT(-600, 26450, 600, 26450, 1920, 3800), 0, NULL }, { UPRIGHT(-600, 26450, 600, 26450, 0, 1920), HALL_DOORWAY, "pillars8,95" }, { UPRIGHT(-900, 11000, 900, 11000, 0, 1900), 12, "pillars5,11" }
};

/* April's: the same tiles, the waterfall down to its own pool, the rock at the gap, and the seam 40 lower. 18 more pieces have the other pictures. */
enum { FALL = STAINED_PIECES, ROCK, APRIL_SEAM };
static const Piece4 april_piece[] =
{
    STAIN_ROW(0), STAIN_ROW(640), STAIN_ROW(1280), STAIN_ROW(1920), { UPRIGHT(-5080, 19900, -5080, 20700, -500, 1280), 0, NULL },
    QUAD(-5119, 19900, 1290, -5119, 21700, 1290, -5900, 21700, 1300, -5900, 19900, 1300), QUAD(-6500, 15300, 2500, -5600, 15300, 2500, -5600, 16000, 2600, -6500, 16000, 2600),
    FLOORS(30000, 0, 0), FLOORS(30000, 200, 0), FLOORS(30000, 400, 0), FLOORS(30000, 600, 0)
};

/* cathy3's door is groups 1 and 2. The disc has the sides of its doorway before it (FAR) and behind it, next to the
 * hall (NEAR), each in two heights. */
enum { WEST_NEAR = 1, WEST_FAR = WEST_NEAR + 2, EAST_NEAR = WEST_FAR + 2, EAST_FAR = EAST_NEAR + 2, FIRST_LEAF_PIECE = EAST_FAR + 2 };
#define LOW_SIDE(x0, y0, x1, y1)    { UPRIGHT(x0, y0, x1, y1, 16640, 17280), 0, NULL }
#define HIGH_SIDE(x0, y0, x1, y1)   { UPRIGHT(x0, y0, x1, y1, 17280, 17920), 0, NULL }
#define DOOR(x)         { UPRIGHT(x, 0, (x) + 100, 0, 0, 100), 0, NULL }
#define DOOR_HALF(x)    DOOR(x), DOOR((x) + 100), DOOR((x) + 200), DOOR((x) + 300), DOOR((x) + 400), DOOR((x) + 500), DOOR((x) + 600), DOOR((x) + 700)
static const Piece4 cathedral_piece[] =
{
    FLOOR(0, 0, 0),
    { { { 10017, -5556, 16640 }, { 10266, -5347, 16640 }, { 10266, -5347, 17280 }, { 10018, -5556, 17280 } }, 0, NULL }, HIGH_SIDE(10018, -5556, 10266, -5347),
    LOW_SIDE(9285, -6170, 9769, -5764), HIGH_SIDE(9285, -6170, 9769, -5764),
    LOW_SIDE(11291, -6373, 11083, -6619), HIGH_SIDE(11291, -6373, 11083, -6619), LOW_SIDE(10875, -6864, 10469, -7354), HIGH_SIDE(10875, -6864, 10469, -7354),
    DOOR_HALF(1000), DOOR_HALF(3000)
};

#define TOMB            { UPRIGHT(-5285, -3539, -4493, -4504, 3199, 4215), TOMB_DOORWAY, "pillars1,10" }
static const Piece4 tomb_piece[] = { FLOOR(-4500, -5000, 3199), TOMB };
static const Piece4 slab_piece[] = { FLOOR(-4500, -5000, 3199), { UPRIGHT(-5285, -3539, -4493, -4504, 3199, 4215), 0, NULL }, { UPRIGHT(-4759, -4723, -5552, -3758, 3199, 4215), 0, NULL }, TOMB };
static const Piece4 fight_piece[] = { QUAD(-5285, -3539, 3199, -4493, -4504, 3199, -4000, -4000, 3199, -4600, -3100, 3199), FLOOR(0, 0, 0), { UPRIGHT(-4493, -4504, -5285, -3539, 3199, 4215), 10, "tompil1,11" } };
static const Piece4 one_piece[] = { FLOOR(0, 0, 0) };

static const SmallObject court_object[] = { { "flameh", 1, 2030, { 1, 2, 3 }, 0 }, { "flameh", 2, 2031, { 4, 5, 6 }, 0 }, { "campath", 26, 2032, { 7, 8, 9 }, 1 } };
static const SmallObject tunnel_object[] = { { "raziel", 0, 2040, { 1, 2, 3 }, 0 }, { "campath", 8, 2041, { 4, 5, 6 }, 0 } };
static const SmallObject hall_object[] =
{
    { "marker", 1, 2061, { 1, 2, 3 }, 0 }, { "marker", 2, 2062, { 4, 5, 6 }, 0 }, { "marker", 3, 2063, { 7, 8, 9 }, 0 }, { "campath", 1, 2064, { 100, 200, 300 }, 1 },
    { "campath", 2, 2065, { 400, 500, 600 }, 1 }, { "campath", 3, 2066, { 700, 800, 900 }, 1 }, { "healthu", 1, 2067, { 10, 11, 12 }, 0 }
};
static const SmallObject canyon_object[] = { { "Hunter", 3, 2050, { 1, 2, 3 }, 0 }, { "raziel", 0, 2051, { 4, 5, 6 }, 0 }, { "campath", 7, 2052, { 7, 8, 9 }, 0 } };
static const SmallObject cathedral_object[] = { { "srdoor", 1, 2070, { 1, 2, 3 }, 0 }, { "sluagh", 1, 2071, { 4, 5, 6 }, 0 }, { "comcath", 1, 2072, { 7, 8, 9 }, 0 } };

static const SmallRoom plan[FILES] =
{
    [PILLARS9] = { "pillars9", 0, court_piece, COUNT(court_piece), court_object, COUNT(court_object), 1, 0 },
    [PILLARS8] = { "pillars8", 0, tunnel_piece, COUNT(tunnel_piece), tunnel_object, COUNT(tunnel_object), 0, 1 },
    [PILLARS7] = { "pillars7", 0, canyon_piece, COUNT(canyon_piece), canyon_object, COUNT(canyon_object), 0, 0 },
    [PILLARS6] = { "pillars6", 0, yard_piece, COUNT(yard_piece), NULL, 0, 2, 0 },
    [CATHY3] = { "cathy3", 0, cathedral_piece, COUNT(cathedral_piece), cathedral_object, COUNT(cathedral_object), 2, 0 },
    [TOMPIL1] = { "tompil1", 0, tomb_piece, COUNT(tomb_piece), NULL, 0, 1, 1 },
    [CATHY55] = { "cathy55", 0, one_piece, 1, NULL, 0, 0, 0 },
    [PILLARS1] = { "pillars1", 0, fight_piece, COUNT(fight_piece), NULL, 0, 0, 0 },
    [HUBB1] = { "hubb1", 0, one_piece, 1, NULL, 0, 0, 0 },
    [APRIL_PILLARS6] = { "pillars6", 0, april_piece, COUNT(april_piece), NULL, 0, 0, 0 },
    [APRIL_TOMPIL1] = { "tompil1", 0, slab_piece, COUNT(slab_piece), NULL, 0, 1, 0 },
    [DISC_PILLARS9] = { "pillars9", 0, blind_piece, COUNT(blind_piece), NULL, 0, 0, 0 },
    [DISC_PILLARS8] = { "pillars8", 0, one_piece, 1, hall_object, COUNT(hall_object), 3, 0 },
    [DISC_PILLARS6] = { "pillars6", 0, yard_piece, COUNT(yard_piece), NULL, 0, 2, 0 }
};

/* the pieces from `piece` on leave the first group for the group `id` */
static void give_group(int file, int id, int piece, int pieces)
{
    static const int box[6] = { 0 };
    Drm *d = &level[file];
    long first = ptr(d, T(d) + T_TREES);

    if (g16(d, ptr(d, first + 4) + 0xC) > piece * 2)
    {
        p16(d, ptr(d, first + 4) + 0xC, piece * 2);
    }

    put_tree(d, id, piece * 2, pieces * 2, box, 0, id);
}

/* `row` of the picture table is on the piece */
static void show_picture(int file, int piece, int row)
{
    const ImageMove *m = &moves[row];
    Picture p = { m->x, m->y, 64, 64, 0, m->clutX, m->clutY, 0 };

    put_picture(entry_at(&level[file], piece), &p, 64);
}

/* the picture that moves, with two frames. `mark` is in the first one. */
static void add_moving(int file, int mark)
{
    Drm *d = &level[file];
    long list = append(d, 8), picture = append(d, ANI_SIZE + 2 * FRAME_SIZE);

    point_at(d, T(d) + T_ANIMATED, list);
    p32(d, list, 1);
    point_at(d, list + 4, picture);
    p32(d, picture + ANI_FRAMES, 2);
    p16(d, picture + ANI_SIZE, mark);
    p16(d, picture + ANI_SIZE + FRAME_SIZE, mark + 1);
}

/* an event whose actions wait 1, 2, 3... frames */
static long add_actions(Drm *d, int number, int actions)
{
    long ev = add_event(d, number);
    int i;

    for (i = 1; i <= actions; i++)
    {
        const short condition[] = { IF, GAME, ATTR(ATTR_KEYPAD), NUM((short)i), AND, ENDIF }, action[] = { DO, TIMER((short)i), DONE };

        add_action(d, ev, condition, COUNT(condition), action, COUNT(action), NULL);
    }

    return ev;
}

/* the hall's event 1: action 1 is the scene of the upgrade */
static void hall_script(Drm *d)
{
    long ev = add_actions(d, 1, 1), unit = g32(d, L_UNIT_ID);
    const short seen = (short)event_object(d, ev, EVENT_ID_EVENT, 1, hash_unit("under2"), 0);
    short object[COUNT(hall_object)];
    int i;

    for (i = 0; i < COUNT(hall_object); i++)
    {
        object[i] = (short)event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, hall_object[i].id);
    }

    {
        const short condition[] = { IF, VARIABLE(seen, 0), NUM(0), AND, OBJ(object[6]), ATTR(ATTR_POSITION), END, ENDIF };
        const short scene[] =
        {
            DO, VARIABLE(seen, 0), NUM(1), SET, PLAYER, ATTR(ATTR_SETPOSITION), OBJ(object[0]), ATTR(ATTR_POSITION), SET, CAMERA_PATH(object[3]), CAMERA_TARGET(object[4]), VOICE(402),
            PLAYER, ATTR(ATTR_LOOKAT), OBJ(object[1]), ATTR(ATTR_POSITION), SET, PLAYER, ATTR(ATTR_LOOKAT), OBJ(object[2]), ATTR(ATTR_POSITION), SET, CAMERA_PATH(object[5]), DONE
        };

        add_action(d, ev, condition, COUNT(condition), scene, COUNT(scene), NULL);
    }
}

#define OWN_WORD        (100 * BLOCK_W + BLOCK_W - 1)   /* no picture is there */
#define POOL_WORD       (100 * BLOCK_W + 130)           /* the pool's picture is there, which shows its frames */

/* the stone of cathy3's doorway: its left half and its right half, each in two heights */
static const Picture stone[4] = { { 320, 192, 64, 64, 0, 416, 213, 0 }, { 384, 64, 64, 64, 0, 416, 218, 0 }, { 16, 0, 64, 64, 0, 432, 243, 0 }, { 16, 64, 64, 64, 0, 432, 242, 0 } };

static void make_rooms(void)
{
    static const Picture rock = { 320, 192, 64, 64, 0, 432, 254, 0 };       /* the wall behind the rock shows it (widen_wall) */
    Drm *tomb = &level[TOMPIL1];
    long group;
    int i, falls = -1;

    story = 1;
    empty_rooms(&pillars_way_route);
    paint(HUBB1, 0);
    paint(APRIL_PILLARS6, 0);
    paint(PILLARS8, 0);
    paint(PILLARS7, 0);
    paint(APRIL_TOMPIL1, 0);

    for (i = 0; i < COUNT(april_piece); i++)        /* the stains on the wall, and the water's on the fall */
    {
        show_picture(APRIL_PILLARS6, i, (i < STAINED_PIECES) ? STAINS + i % STAIN_PICTURES : STAINS + STAIN_PICTURES + (i - FALL + 5) % 18);
    }

    for (i = 0; i < COUNT(moves); i++)
    {
        if ((moves[i].of == A6) && (moves[i].toClutX == water[0].clutX) && (moves[i].toClutY == water[0].clutY))
        {
            falls = i;
        }
    }

    CHECK(falls >= 0);
    show_picture(APRIL_PILLARS6, COUNT(april_piece) - 1, STAINS + STAIN_PICTURES + 5);
    show_picture(APRIL_PILLARS6, FALL, falls);

    put_picture(entry_at(&level[PILLARS9], BESIDE), &rock, 64);

    for (i = 0; i < 8; i++)     /* a side has the left half and then the right one, as he sees it from the passage */
    {
        const int left = (i / 2 == 1) || (i / 2 == 2);

        put_picture(entry_at(&level[CATHY3], WEST_NEAR + i), &stone[(left ? 0 : 2) + i % 2], 64);
    }

    give_group(PILLARS9, 1, TORCH_PIECE, COURT_DRAWN - TORCH_PIECE);
    give_group(PILLARS6, 2, HANGING_DOOR, 1);
    give_group(PILLARS6, 1, FAR_WALL, 0);
    give_group(DISC_PILLARS6, 2, HANGING_DOOR, 1);
    give_group(CATHY3, 1, FIRST_LEAF_PIECE, 8);
    give_group(CATHY3, 2, FIRST_LEAF_PIECE + 8, 8);
    give_group(APRIL_TOMPIL1, 1, 1, 2);
    group = find_tree(tomb, 1);
    p32(tomb, group + 8, ptr(tomb, group + 4));     /* the retail game's group has no leaf at all */

    add_moving(PILLARS7, 50);
    add_moving(PILLARS6, 70);
    add_actions(&level[PILLARS6], 1, 11);
    add_actions(&level[CATHY3], 1, 7);
    hall_script(&level[DISC_PILLARS8]);
    p32(&level[PILLARS9], offsetof(Level, fogFar), 3000 << 16 | 7000);
    p32(&level[DISC_PILLARS8], offsetof(Level, backColorR), 0);
    p32(&level[PILLARS8], offsetof(Level, backColorR), 0x141E28);
    p32(&level[PILLARS6], offsetof(Level, backColorR), 0x3C2800);

    ((unsigned short *)(room[PILLARS6].image + CRM_HEADER))[POOL_WORD] = 4321;

    for (i = 0; i < FILES; i++)     /* the block of each room has a word of its own */
    {
        ((unsigned short *)(room[i].image + CRM_HEADER))[OWN_WORD] = (unsigned short)(1000 + i);
    }
}

/* --- what the builder made --- */

/* the first corner there, or -1 */
static long corner_at_place(Drm *d, int x, int y, int z)
{
    long v;

    for (v = 0; v < g32(d, T(d) + T_NUMVERTICES); v++)
    {
        if (is_at(d, v, x, y, z))
        {
            return v;
        }
    }

    CHECK(!"no corner there");

    return -1;
}

static int light_of(Drm *d, long v)
{
    return d->body[ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + 8];
}

static int stands_at(Drm *d, const char *name, int num, long id, int x, int y, int z)
{
    long it = find_intro(d, name, num);

    return (it != 0) && (g32(d, it + 0x14) == id) && (g16(d, it + 0x20) == x) && (g16(d, it + 0x22) == y) && (g16(d, it + 0x24) == z);
}

/* the faces of a terrain group */
static int group_faces(Drm *d, int id)
{
    long tree = find_tree(d, id), leaf;
    int faces = 0;

    for (leaf = ptr(d, tree + 4); leaf < ptr(d, tree + 8); leaf += LEAF_SIZE)
    {
        faces += g16(d, leaf + 0xC);
    }

    return faces;
}

static int can_climb(Drm *d, long face)
{
    return (entry_of_face(d, face)[11] << 8 & CLIMB) != 0;
}

static void test_hole(void)
{
    static const short low[3] = { -8040, -1370, -2000 }, high[3] = { -7000, -560, -580 };
    static const short door_low[3] = { -6507, -1891, -3801 }, door_high[3] = { -5223, -1889, -1879 };
    Drm *d = &level[PILLARS9], *tunnel = &level[PILLARS8];

    scenario = "the hole is open, and it leads to the tunnel";
    make_rooms();
    CHECK(faces_in(d, low, high) == PLUG_FACES);
    CHECK((change_rooms(level, room, NULL) == NULL) && !d->bad && !tunnel->bad);
    CHECK((faces_in(d, low, high) == 0) && leads(d, HOLE_DOORWAY, "pillars8,17") && leads(d, 21, "clfpil2,22") && leads(tunnel, 16, "pillars7,15"));

    scenario = "the rock meets the tunnel";
    CHECK(is_at(d, RIM * 4, -7920, -641, -602) && is_at(d, RIM * 4 + 1, -7164, -1257, -602) && is_at(d, RIM * 4 + 2, -7154, -1267, 0));

    scenario = "the plug's shadow is gone";
    CHECK(light_of(d, PLUG * 4) == light_of(d, PLUG * 4 + 1));

    scenario = "a blind door is in the arch, and nobody can go in there";
    CHECK((signal_face(d, ARCH_DOORWAY) == 0) && (faces_in(d, door_low, door_high) == 2));

    scenario = "the torch in the way is gone, and the other one stays";
    CHECK((group_faces(d, 1) == 2) && (find_intro(d, "flameh", 1) == 0) && stands_at(d, "marker", 1, 6689, 1, 2, 3) && stands_at(d, "flameh", 2, 2031, 4, 5, 6));

    scenario = "the first scene looks up the wall to the hole";
    {
        long multi = ptr(d, find_intro(d, "campath", 26) + 0x38), keys = ptr(d, ptr(d, multi)), last = keys + (g16(d, ptr(d, multi) + 4) - 1) * 0x20;

        CHECK((g32(d, find_intro(d, "campath", 26) + 0x14) == 2032) && (g16(d, keys + 6) < -1880) && (g16(d, keys + 4) == WALL_Y));
        CHECK((g16(d, last + 2) > -7930) && (g16(d, last + 2) < -7154) && (g16(d, last + 4) > -1267) && (g16(d, last + 4) < -631) && (g16(d, last + 6) > -1886) && (g16(d, last + 6) < -592));
    }
}

/* the place in the picture of corner `c` of a face, from the picture's left and upper edge */
static void check_texel(Drm *d, int piece, int half, int c, int u, int v)
{
    const unsigned char *e = entry_of_face(d, face_of(d, &court_piece[piece], half)) + c * 4;

    CHECK((e[0] - (moves[RIBBED_STONE].toX & 63) * 4 == u) && (e[1] - moves[RIBBED_STONE].toY == v));
}

static void test_wall(void)
{
    Drm *d = &level[PILLARS9];
    long face;
    int climbs = 0, i;
    Tex x;

    scenario = "he can climb the wall, and only there";

    for (i = RIBS; i < ACROSS; i++)
    {
        CHECK(can_climb(d, face_of(d, &court_piece[i], 0)) && can_climb(d, face_of(d, &court_piece[i], 1)));
    }

    CHECK(can_climb(d, face_of(d, &court_piece[ACROSS], 0)) && !can_climb(d, face_of(d, &court_piece[ACROSS], 1)) && !can_climb(d, face_of(d, &court_piece[BESIDE], 0)));

    scenario = "each tile has the whole picture, and a face across two tiles has one of its own";
    check_texel(d, RIBS, 0, 0, 0, 62);
    check_texel(d, RIBS, 0, 1, 63, 62);
    check_texel(d, RIBS, 0, 2, 63, 0);
    check_texel(d, RIBS + 5, 0, 0, 0, 62);
    check_texel(d, RIBS + 5, 0, 2, 63, 0);
    check_texel(d, RIBS + 7, 0, 1, 32, 62);         /* half a tile */
    check_texel(d, ACROSS, 0, 0, 0, 31);            /* and half as high */
    check_texel(d, ACROSS, 0, 1, 63, 31);
    read_tex(entry_of_face(d, face_of(d, &court_piece[RIBS], 0)), &x);
    CHECK((x.x0 == moves[RIBBED_STONE].toX) && (x.clutX == moves[RIBBED_STONE].toClutX) && (x.clutY == moves[RIBBED_STONE].toClutY));

    scenario = "the wall goes on behind the rock, so he gets a hold at its edge";

    for (face = ptr(d, T(d) + T_FACES); face < ptr(d, T(d) + T_FACES) + g32(d, T(d) + T_NUMFACES) * FACE_SIZE; face += FACE_SIZE)
    {
        climbs += is_drawn(d, face) && can_climb(d, face);
    }

    CHECK(climbs == RIB_FACES + 2);
}

/* the water of a room is half see-through, and each other face goes back in the drawing order */
static void check_water(Drm *d, const Piece4 *stream, const Piece4 *rock)
{
    long wet = face_of(d, stream, 0), dry = face_of(d, rock, 0);

    CHECK(((entry_of_face(d, wet)[6] & 0x60) == 0) && (d->body[wet + 7] == 0) && (d->body[dry + 7] == 35));
}

static void test_canyon(void)
{
    static const Piece4 fall = { UPRIGHT(-5080, 19900, -5080, 20700, POOL_Z, 1280), 0, NULL };
    Drm *d = &level[PILLARS7], *yard = &level[PILLARS6];
    long list = ptr(d, T(d) + T_ANIMATED), picture = ptr(d, list + 4);

    scenario = "the stream is clear, and so is the waterfall, which ends at the pool";
    check_water(d, &canyon_piece[STREAM], &canyon_piece[BANK]);
    check_water(yard, &fall, &april_piece[ROCK]);
    CHECK((signal_face(d, CANYON_DOORWAY) != 0) && (d->body[signal_face(d, CANYON_DOORWAY) + 7] == 0));     /* a trigger has no place in the order */

    scenario = "the stream moves as the pool does";
    CHECK((g32(d, list) == 1) && (g32(d, picture + ANI_FRAMES) == 2) && (g16(d, picture + ANI_SIZE) == 70) && (g16(d, picture + ANI_SIZE + FRAME_SIZE) == 71));

    scenario = "he climbs back over the lip at the gap, which keeps its picture";
    CHECK(can_climb(d, face_of(d, &canyon_piece[LIP], 0)) && can_climb(d, face_of(d, &canyon_piece[LIP], 1)) && can_climb(d, face_of(d, &canyon_piece[LIP + 1], 0)));
    CHECK(!can_climb(d, face_of(d, &canyon_piece[LIP + 1], 1)) && !can_climb(d, face_of(d, &canyon_piece[BANK], 0)));
    CHECK(memcmp(entry_of_face(d, face_of(d, &canyon_piece[LIP + 1], 0)), entry_of_face(d, face_of(d, &canyon_piece[LIP + 1], 1)), 10) == 0);

    scenario = "the light goes from the court's to that of pillars6";
    CHECK((light_of(&level[PILLARS8], TUNNEL_ROOF * 4) < light_of(&level[PILLARS8], TUNNEL_MIDDLE * 4)) && (light_of(&level[PILLARS8], TUNNEL_MIDDLE * 4) < light_of(d, CANYON_START * 4)));
    CHECK((light_of(d, CANYON_START * 4) < light_of(d, STREAM * 4)) && (light_of(d, STREAM * 4) < light_of(d, GAP_FLOOR * 4)));

    scenario = "the canyon's Hunter can stay dead in a save, and the room loads what the disc has";
    CHECK(stands_at(d, "Hunter", 3, 6644, 1, 2, 3) && stands_at(d, "raziel", 0, 6687, 4, 5, 6) && stands_at(d, "campath", 7, 6688, 7, 8, 9));
    CHECK(has_object(d, "Hunter") && has_object(d, "fthrow") && has_object(d, "waterfx"));

    scenario = "black is behind the tunnel, and the sky behind the canyon";
    CHECK((g32(&level[PILLARS8], offsetof(Level, backColorR)) == 0) && (g32(d, offsetof(Level, backColorR)) == 0x3C2800));
    CHECK(g32(&level[PILLARS8], offsetof(Level, fogFar)) == (3000 << 16 | 7000));

    scenario = "no line shows between two rooms";
    CHECK((light_of(&level[PILLARS8], TUNNEL_ROOF * 4) == light_of(&level[PILLARS9], RIM * 4)) && (light_of(&level[PILLARS8], TUNNEL_ROOF * 4 + 1) == light_of(&level[PILLARS9], RIM * 4 + 1)));
    CHECK(light_of(d, GAP_FLOOR * 4) == light_of(yard, corner_at_place(yard, -5119, 19900, 1290)));
    CHECK((light_of(d, CANYON_START * 4) == light_of(&level[PILLARS8], TUNNEL_END * 4 + 3)) && (light_of(d, CANYON_START * 4 + 1) == light_of(&level[PILLARS8], TUNNEL_END * 4 + 2)));
}

static void test_tunnel(void)
{
    static const int stands = 1, looks_left = 2, looks_right = 3, near = 4, target = 5, far = 6, seen = 7;      /* objects of the new event */
    const short expected[] =
    {
        DO, VARIABLE(seen, 0), NUM(1), SET, PLAYER, ATTR(ATTR_SETPOSITION), OBJ(stands), ATTR(ATTR_POSITION), SET, CAMERA_PATH(near), CAMERA_TARGET(target), VOICE(402),
        PLAYER, ATTR(ATTR_LOOKAT), OBJ(looks_left), ATTR(ATTR_POSITION), SET, PLAYER, ATTR(ATTR_LOOKAT), OBJ(looks_right), ATTR(ATTR_POSITION), SET, CAMERA_PATH(far), DONE
    };
    Drm *d = &level[PILLARS8];
    short w[COUNT(expected)];

    scenario = "the tunnel has the hall's upgrade, and an old save's terrain groups fit";
    CHECK((find_intro(d, "healthu", 1) != 0) && (g32(d, find_intro(d, "healthu", 1) + 0x14) == 2067) && has_object(d, "healthu"));
    CHECK((g32(d, T(d) + T_NUMTREES) == g32(&level[DISC_PILLARS8], T(&level[DISC_PILLARS8]) + T_NUMTREES)) && (g32(d, find_intro(d, "raziel", 0) + 0x14) == 6685));

    scenario = "the upgrade's scene is the hall's, with its places in the tunnel";
    CHECK((words_of(d, 2, E_ACTIONS, 0, w, COUNT(w)) == COUNT(expected)) && (memcmp(w, expected, sizeof(expected)) == 0));
    CHECK(d->body[find_event(d, 2) + 4] == 1);
    CHECK((g32(d, find_intro(d, "marker", 1) + 0x14) == 2061) && (g16(d, find_intro(d, "marker", 1) + 0x1C) == 1536));

    scenario = "he stands behind the upgrade, seen from the hole";
    {
        long upgrade = find_intro(d, "healthu", 1), marker = find_intro(d, "marker", 1);
        int k;

        for (k = 0; k < 2; k++)     /* the hole is at the higher x and y */
        {
            CHECK((g16(d, marker + 0x20 + k * 2) < g16(d, upgrade + 0x20 + k * 2)) && (g16(d, marker + 0x20 + k * 2) > g16(d, upgrade + 0x20 + k * 2) - 640));
        }
    }
}

static void test_yard(void)
{
    Drm *d = &level[PILLARS6];
    static const short door_low[3] = { -700, 26400, -100 }, door_high[3] = { 700, 26500, 1930 };
    int i;

    scenario = "the gap is open, and he can climb back to it on the stained tiles";
    CHECK(leads(d, GAP_DOORWAY, "pillars7,14") && leads(&level[PILLARS7], CANYON_DOORWAY, "pillars6,13"));

    for (i = 0; i < STAINED_PIECES; i++)
    {
        Tex x;

        read_tex(entry_of_face(d, face_of(d, &yard_piece[i], 1)), &x);
        CHECK((x.clutX == moves[STAINS + i % STAIN_PICTURES].toClutX) && (x.clutY == moves[STAINS + i % STAIN_PICTURES].toClutY));
    }

    scenario = "April's rock is there, and the wall over the pool is gone";
    {
        static const short low[3] = { -5301, 18999, 2599 }, high[3] = { -5299, 22001, 4501 }, seam_low[3] = { -6501, 15299, 2539 }, seam_high[3] = { -5599, 16001, 2601 };

        CHECK((faces_in(d, low, high) == 0) && (face_of(d, &april_piece[ROCK], 0) != 0) && (faces_in(d, seam_low, seam_high) == 2));
    }

    scenario = "the hall's door is down, as a part of the wall, and its scene is gone";
    CHECK((group_faces(d, 2) == 0) && (faces_in(d, door_low, door_high) == 2) && (signal_face(d, HALL_DOORWAY) == 0) && leads(d, 12, "pillars5,11"));
    CHECK(d->body[find_event(d, 1) + 4] == 10);
}

/* Without the door he sees the sides of the doorway. On each one the stone goes on from the disc's wall on the left to
 * that on the right. It has the corners of both, so their light too, and it shows the right half of the picture. */
static void test_sides(void)
{
    static const struct { int left, right; } gap[] = { { WEST_FAR, WEST_NEAR }, { WEST_FAR + 1, WEST_NEAR + 1 }, { EAST_NEAR, EAST_FAR }, { EAST_NEAR + 1, EAST_FAR + 1 } };
    Drm *d = &level[CATHY3];
    int i, half, k;

    scenario = "the sides of cathy3's doorway are closed where the door was";
    CHECK((group_faces(d, 0) == (FIRST_LEAF_PIECE + COUNT(gap)) * 2) && (g32(d, T(d) + T_NUMVERTICES) == COUNT(cathedral_piece) * 4));

    for (i = 0; i < COUNT(gap); i++)
    {
        const Piece4 *left = &cathedral_piece[gap[i].left], *right = &cathedral_piece[gap[i].right];
        Piece4 tile = *left;
        Tex shown, expected;

        for (k = 0; k < 3; k++)
        {
            tile.at[0][k] = left->at[1][k];
            tile.at[1][k] = right->at[0][k];
            tile.at[2][k] = right->at[3][k];
            tile.at[3][k] = left->at[2][k];
        }

        for (half = 0; half < 2; half++)
        {
            const long face = face_of(d, &tile, half);

            read_tex(entry_of_face(d, face), &shown);
            read_tex(entry_of_face(d, face_of(d, right, half)), &expected);
            CHECK((shown.x0 == expected.x0) && (shown.y0 == expected.y0) && (shown.clutX == expected.clutX) && (shown.clutY == expected.clutY));
            CHECK(push_of(d, face) == 15);      /* drawn as late as the disc's stone beside the door */
        }
    }
}

static void test_doors(void)
{
    Drm *d = &level[CATHY3], *tomb = &level[TOMPIL1];
    short w[40];
    int v, corners = COUNT(tomb_piece) * 4;

    scenario = "cathy3 has no door, and a save's terrain groups fit";
    CHECK((group_faces(d, 1) == 0) && (group_faces(d, 2) == 0) && (g32(d, T(d) + T_NUMTREES) == 4) && (d->body[find_event(d, 1) + 4] == 3));
    CHECK(stands_at(d, "marker", 1, 6690, 1, 2, 3) && stands_at(d, "sluagh", 1, 2071, 4, 5, 6) && (find_intro(d, "comcath", 1) == 0) && (find_intro(d, "srdoor", 1) == 0));
    CHECK(g32(d, ptr(d, T(d) + 0x0C) + 2 * INTRO_SIZE + 0x14) == 6691);

    scenario = "a slab is in the tomb's doorway, in the light of the room before it";
    CHECK(group_faces(tomb, 1) == 4);

    for (v = corners; v < g32(tomb, T(tomb) + T_NUMVERTICES); v++)
    {
        CHECK((light_of(tomb, v) >= PILLARS1 * 10) && (light_of(tomb, v) < PILLARS1 * 10 + 4));
    }

    scenario = "the slab goes when Kain is beaten";
    {
        long ev = find_event(tomb, 1);
        const short kain = (short)event_object(tomb, ev, EVENT_ID_EVENT, 1, hash_unit("pillars1"), 0), slab = (short)event_object(tomb, ev, EVENT_ID_TGROUP, 1, hash_unit("tompil1"), 0);
        const short condition[] = { IF, VARIABLE(kain, 4), NUM(2), AND, ENDIF };
        const short action[] = { DO, OBJ(slab), ATTR(ATTR_NODRAW), NUM(1), SET, OBJ(slab), ATTR(ATTR_NOCOLLIDE), NUM(1), SET, DONE };

        CHECK(tomb->body[ev + 4] == 2);
        CHECK((words_of(tomb, 1, E_CONDITIONS, 1, w, COUNT(w)) == COUNT(condition)) && (memcmp(w, condition, sizeof(condition)) == 0));
        CHECK((words_of(tomb, 1, E_ACTIONS, 1, w, COUNT(w)) == COUNT(action)) && (memcmp(w, action, sizeof(action)) == 0));
    }
}

static void test_pictures(void)
{
    static const struct { int file, starts_as; } base[] = { { PILLARS8, PILLARS9 }, { PILLARS7, PILLARS6 }, { TRAIN12, TRAIN12 } };
    int i;

    test_blocks();

    scenario = "the tunnel's block shows the stream too";
    CHECK(((unsigned short *)(room[PILLARS8].image + CRM_HEADER))[POOL_WORD] == 4321);

    scenario = "a new block starts as that of the room beside it";

    for (i = 0; i < COUNT(base); i++)
    {
        CHECK(((unsigned short *)(room[base[i].file].image + CRM_HEADER))[OWN_WORD] == 1000 + base[i].starts_as);
    }
}

/* --- rooms that are not as expected --- */

static void other_picture(void) { entry_at(&level[PILLARS7], BANK)[2]++; }
static void still_pool(void) { cut_pointer(&level[PILLARS6], T(&level[PILLARS6]) + T_ANIMATED); }
static void other_plug(void) { move_corner(PILLARS9, PLUG, -9000); }
static void no_shadow(void) { move_corner(PILLARS9, PLUG, -7960); move_corner(PILLARS9, PLUG + 1, -7960); }
static void no_tunnel(void) { other_number(PILLARS8, TUNNEL_DOORWAY); }
static void no_arch(void) { other_number(PILLARS9, ARCH_DOORWAY); }
static void other_wall(void) { move_corner(PILLARS9, RIBS, -5000); }
static void other_torch(void) { move_corner(PILLARS9, TORCH_PIECE, -6000); }
static void no_flame(void) { rename_object(PILLARS9, "flameh", 1); }
static void no_look(void) { rename_object(PILLARS9, "campath", 26); }
static void other_stains(void) { move_corner(PILLARS6, STAINED, -5100); }
static void no_portal(int file, int portal) { p32(&level[file], ptr(&level[file], T(&level[file]) + T_PORTALS) + 4 + portal * PORTAL_SIZE + 0x10, 99); }
static void no_canyon(void) { no_portal(PILLARS7, 1); }
static void other_lip(void) { move_corner(PILLARS7, LIP, -5000); }
static void no_hall(void) { other_number(PILLARS6, HALL_DOORWAY); }
static void no_door(void) { p16(&level[DISC_PILLARS6], find_tree(&level[DISC_PILLARS6], 2) + 0x1A, 5); }
static void other_fight(void) { level[PILLARS6].body[find_event(&level[PILLARS6], 1) + 4] = 10; }
static void no_scene(void) { level[DISC_PILLARS8].body[find_event(&level[DISC_PILLARS8], 1) + 4] = 1; }
static void no_marker(void) { rename_object(DISC_PILLARS8, "marker", 2); }
static void no_hunter(void) { rename_object(PILLARS7, "Hunter", 3); }
static void dark_court(void) { cut_pointer(&level[PILLARS9], T(&level[PILLARS9]) + T_MORPHCOLOR); }
static void other_leaf(void) { p16(&level[CATHY3], ptr(&level[CATHY3], find_tree(&level[CATHY3], 2) + 4) + 0xC, 14); }
static void other_door_script(void) { level[CATHY3].body[find_event(&level[CATHY3], 1) + 4] = 6; }
static void other_stone(void) { for (int i = 0; i < 8; i++) { entry_at(&level[CATHY3], WEST_NEAR + i)[9]--; } }
static void no_sword_door(void) { rename_object(CATHY3, "srdoor", 1); }
static void no_slab(void) { p16(&level[APRIL_TOMPIL1], find_tree(&level[APRIL_TOMPIL1], 1) + 0x1A, 5); }
static void no_tomb_event(void) { p16(&level[TOMPIL1], find_event(&level[TOMPIL1], 1), 5); }
static void dark_tomb(void) { cut_pointer(&level[TOMPIL1], T(&level[TOMPIL1]) + T_MORPHCOLOR); }
static void no_tomb_group(void) { p16(&level[TOMPIL1], find_tree(&level[TOMPIL1], 1) + 0x1A, 5); }
static void no_fight_doorway(void) { no_portal(PILLARS1, 0); }
static void no_story(void) { story = 0; }

static void test_refusals(void)
{
    static const struct { const char *name; void (*spoil)(void); const char *why; } row[] =
    {
        { "a canyon with another picture", other_picture, "textures" }, { "a pool that does not move", still_pool, "textures" },
        { "a court with another plug", other_plug, "hole in pillars9" }, { "a court without the plug's shadow", no_shadow, "hole in pillars9" },
        { "a tunnel without its doorway", no_tunnel, "hole in pillars9" }, { "a court without the arch", no_arch, "hole in pillars9" },
        { "a court with another wall", other_wall, "hole in pillars9" }, { "a court with another torch", other_torch, "hole in pillars9" },
        { "a court without the torch's flame", no_flame, "hole in pillars9" }, { "a court without the camera", no_look, "hole in pillars9" },
        { "a court without light", dark_court, "hole in pillars9" }, { "a yard with other stains", other_stains, "west wall" },
        { "a canyon without its doorway", no_canyon, "canyon" }, { "a yard without the hall's doorway", no_hall, "north door" },
        { "a yard without the hall's door", no_door, "north door" }, { "a yard with another fight", other_fight, "north door" },
        { "a hall without the scene", no_scene, "canyon" }, { "a hall without a marker", no_marker, "canyon" }, { "a canyon without the Hunter", no_hunter, "canyon" }, { "a canyon with another lip", other_lip, "canyon" },
        { "a sword door with other faces", other_leaf, "cathy3" }, { "a sword door with another script", other_door_script, "cathy3" },
        { "a cathy3 without the sword's door", no_sword_door, "cathy3" }, { "a cathy3 with another stone", other_stone, "cathy3" }, { "a tomb without April's slab", no_slab, "tompil1" },
        { "a tomb without the slab's group", no_tomb_group, "tompil1" }, { "a tomb without its event", no_tomb_event, "tompil1" },
        { "a tomb without light", dark_tomb, "tompil1" }, { "a fight without the tomb's doorway", no_fight_doorway, "tompil1" },
        { "other scripts of the story", no_story, "story" }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        const char *why;

        scenario = row[i].name;
        make_rooms();
        row[i].spoil();
        why = change_rooms(level, room, NULL);
        CHECK((why != NULL) && (strstr(why, row[i].why) != NULL));
    }
}

int main(void)
{
    test_hole();
    test_wall();
    test_canyon();
    test_tunnel();
    test_yard();
    test_doors();
    test_sides();
    test_pictures();
    test_refusals();
    free_rooms();
    puts("PASS pillars way");

    return 0;
}
