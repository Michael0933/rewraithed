/* uncut_pinnacle.c, uncut_pinnacle_pipes.c and uncut_pinnacle_walls.c: the bridge behind Kain's Retreat leads into the
 * Pinnacle, and its round door down behind Zephon. The rooms are the test's own. Only the places,
 * the counts and the picture tables that the builder looks for are the game's. The game's loader then
 * reads the built rooms, and its event code (EVENT.c) runs their scripts. The builder's first file is
 * included, for the tables. */
#include "../../../src/uncut/uncut_pinnacle.c"
#include "uncut_pipe_views.h"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"

enum { FILES = PINNACLE_FILES };
#include "../common/way_rooms.h"
#include "../common/room_sounds.h"
#include "../common/way_checks.h"
#include <math.h>
#define level           image_level     /* a function there, and the rooms here */
#include "../common/level_image.h"
#undef level

/* --- the rooms --- */

enum { STEAM_SFX = 71, WIND_SFX, STONE_SFX, COURTYARD_SFX, UNKNOWN_SFX, WEB_BURNS_SFX, DISC_VOLUME = 90 };

/* The bridge: a floor in the light of its neighbours, the way to treat13, and the trigger with no signal */
enum { FAR_END = 2 };
static const Piece4 bridge_piece[] =
{
    FLOOR(300, -9000, 14084), FLOOR(700, -9000, 14084), { UPRIGHT(17246, -9604, 17246, -8311, 7678, 9445), 28, "treat13,27" },
    { { { 177, -8411, 15704 }, { 177, -9512, 15704 }, { 177, -9774, 14084 }, { 177, -8149, 14084 } }, 98, NULL }
};

/* The Pinnacle. A pipe has 42 pieces between its lid and the ceiling, which are flat. The door has two layers with a small
 * piece of its frame between them. The ring round it has the corner that gives the new door its light. Then the blind arch, the round door's corridor, and the floor. */
enum { PIPE_PIECES = 42, PIPE_ALL = PIPE_PIECES + 2, DOOR = PIPES * PIPE_ALL, FRAME = DOOR + 2, RING, ARCH, CORRIDOR = ARCH + 4, BARREL_SIDE, PEAK_FLOOR,
    BRICKS, BACK = BRICKS + 9, VAULTED, SLAB, LANDING, PEAK_PIECES };
#define SIDE            640     /* of a square with the filler */
#define NARROW          500
static Piece4 peak_piece[PEAK_PIECES];

static void make_piece(int at, const Piece4 piece)
{
    memcpy(&peak_piece[at], &piece, sizeof(piece));
}

static void make_peak(void)
{
    static const short middle[PIPES][2] = { { 5230, 3724 }, { 5221, -3752 }, { -2247, 3733 }, { -2255, -3744 } };
    int p, i;

    for (p = 0; p < PIPES; p++)
    {
        const short x = middle[p][0], y = middle[p][1];

        for (i = 0; i < PIPE_PIECES; i++)
        {
            make_piece(p * PIPE_ALL + i, (Piece4){ UPRIGHT((short)(x - 600), (short)(y - 600 + i), (short)(x + 600), (short)(y - 600 + i), (short)(-2253 + i * 100), (short)(-2153 + i * 100)), 0, NULL });
        }

        make_piece(p * PIPE_ALL + PIPE_PIECES, (Piece4)QUAD((short)(x - 500), (short)(y - 500), -2232, (short)(x + 500), (short)(y - 500), -2232, (short)(x + 500), (short)(y + 500), -2232, (short)(x - 500), (short)(y + 500), -2232));
        make_piece(p * PIPE_ALL + PIPE_PIECES + 1, (Piece4)QUAD((short)(x - 500), (short)(y - 500), 2233, (short)(x + 500), (short)(y - 500), 2233, (short)(x + 500), (short)(y + 500), 2233, (short)(x - 500), (short)(y + 500), 2233));
    }

    make_piece(DOOR, (Piece4){ UPRIGHT(9610, -1243, 9610, 1100, -3142, -668), 0, NULL });
    make_piece(DOOR + 1, (Piece4){ UPRIGHT(9868, 1100, 9868, -1243, -3142, -668), 0, NULL });
    make_piece(FRAME, (Piece4){ UPRIGHT(9613, 647, 9613, 827, -1785, -1434), 0, NULL });
    make_piece(RING, (Piece4){ UPRIGHT(9865, 737, 9865, 942, -1785, -1434), 0, NULL });

    for (i = 0; i < 4; i++)
    {
        make_piece(ARCH + i, (Piece4){ UPRIGHT(10365, (short)(-800 + i * 400), 10365, (short)(-400 + i * 400), 16, 1600), 0, NULL });
    }

    make_piece(CORRIDOR, (Piece4)QUAD(10380, -780, -2872, 10380, 735, -2872, 9700, 735, -2872, 9700, -780, -2872));
    make_piece(BARREL_SIDE, (Piece4)QUAD(10389, 926, -2137, 10389, 942, -1719, 9700, 942, -1719, 9700, 926, -2137));
    make_piece(PEAK_FLOOR, (Piece4)QUAD(9990, -824, 13, 10367, -824, 13, 10367, 801, 13, 9990, 801, 13));

    /* with the filler: five squares of a wall from left to right, four over them, the back of the first of those,
     * a ceiling, a floor, and the arch's sill. The wall's squares are narrower than a picture, so their places do not give the order */
    for (i = 0; i < BACK - BRICKS; i++)
    {
        const short y = (short)(i % 5 * NARROW), z = (short)(3000 + i / 5 * SIDE);

        make_piece(BRICKS + i, (Piece4){ UPRIGHT(-6000, y, -6000, (short)(y + NARROW), z, (short)(z + SIDE)), 0, NULL });
    }

    make_piece(BACK, (Piece4)QUAD(-6000, 0, 3000 + SIDE, -6000, 0, 3000 + 2 * SIDE, -6000, NARROW, 3000 + 2 * SIDE, -6000, NARROW, 3000 + SIDE));

    make_piece(VAULTED, (Piece4)QUAD(-320, 3000, 5000, -320, 3640, 5000, 320, 3640, 5000, 320, 3000, 5000));
    make_piece(SLAB, (Piece4)QUAD(-320, -3640, -7992, 320, -3640, -7992, 320, -3000, -7992, -320, -3000, -7992));
    make_piece(LANDING, (Piece4)QUAD(9700, -320, 12, 10340, -320, 12, 10340, 320, 12, 9700, 320, 12));
}

/* The tunnel: April's copy of the corridor behind Zephon, the way from there, and the open end 7 beside the round door's corridor */
#define MORE_FLOOR(y)   FLOOR(9000, y, 5000), FLOOR(9200, y, 5000), FLOOR(9400, y, 5000), FLOOR(9600, y, 5000)     /* for each picture of the table a piece */
enum { HALL_COPY, SLOPE, TOP_FLOOR, TOP_WALL, TUNNEL_WALL = 31, TUNNEL_CEILING, TUNNEL_FLOOR };     /* the last three have the filler */
static const Piece4 tunnel_piece[] =
{
    QUAD(3400, 0, 1000, 4600, 0, 1560, 4600, 600, 1560, 3400, 600, 1000), QUAD(4606, -372, 1570, 5500, -372, 2000, 5500, 1009, 2000, 4606, 1009, 1570),
    QUAD(7553, 1157, 10393, 8300, 1157, 10393, 8300, 2662, 10393, 7553, 2662, 10393), QUAD(7557, 2897, 11033, 7884, 2687, 11033, 7884, 2687, 11673, 7884, 2787, 11673), FLOOR(9200, 0, 5000), FLOOR(9400, 0, 5000), FLOOR(9600, 0, 5000),
    FLOOR(9000, 200, 5000), FLOOR(9200, 200, 5000), FLOOR(9400, 200, 5000), FLOOR(9600, 200, 5000), FLOOR(9000, 400, 5000), FLOOR(9200, 400, 5000), FLOOR(9400, 400, 5000), FLOOR(9600, 400, 5000),
    MORE_FLOOR(600), MORE_FLOOR(800), MORE_FLOOR(1000), MORE_FLOOR(1200),
    { UPRIGHT(12000, 0, 12000, SIDE, 6000, 6000 + SIDE), 0, NULL }, QUAD(12000, 0, 8000, 12000, SIDE, 8000, 12640, SIDE, 8000, 12640, 0, 8000), QUAD(12000, 0, 5000, 12640, 0, 5000, 12640, SIDE, 5000, 12000, SIDE, 5000),
    { UPRIGHT(4606, -372, 4606, 1009, 1570, 4130), 102, "cathy55,101" }
};
static const SmallObject tunnel_object[] = { { "raziel", 0, 900, { 11000, -1900, 2700 }, 0 } };

/* Zephon's room: its wall of two pieces, the floor under it, and the front door */
enum { WALL, NEST_FLOOR = 2 };
static const Piece4 nest_piece[] =
{
    { UPRIGHT(3300, -300, 3300, 300, 1000, 1600), 0, NULL }, { UPRIGHT(3300, 300, 3300, 900, 1000, 1600), 0, NULL }, FLOOR(0, 0, -922), FLOOR(200, 0, -900),
    { UPRIGHT(-6247, -1270, -6247, 1906, 325, 3370), 88, "cathy54,87" }
};
static const SmallObject nest_object[] = { { "marker", 1, 901, { -1500, 300, -2000 }, 0 } };

/* April's: the corridor behind the wall */
static const Piece4 april_piece[] =
{
    QUAD(3360, 0, 1000, 4606, -372, 1570, 4606, 1009, 1570, 3360, 600, 1000), { UPRIGHT(3360, 0, 4600, 0, 1600, 2600), 0, NULL }, FLOOR(0, 0, -922), FLOOR(0, 200, -922), FLOOR(0, 400, -922), FLOOR(0, 600, -922),
    FLOOR(0, 800, -922), FLOOR(0, 1000, -922), FLOOR(0, 1200, -922)
};
static const SmallObject april_object[] = { { "sphincb", 1, 902, { 2900, 300, 1400 }, 0 } };
static const Piece4 one_piece[] = { FLOOR(0, 0, 0) };
static const Piece4 finished_piece[] = { FLOOR(0, 0, 0), FLOOR(200, 0, 0), FLOOR(400, 0, 0), FLOOR(600, 0, 0), FLOOR(800, 0, 0), FLOOR(1000, 0, 0), FLOOR(1200, 0, 0), FLOOR(1400, 0, 0) };
static const SmallObject organ_object[] = { { "wallcr", 1, 903, { 1, 2, 3 }, 0 }, { "wallcr", 2, 904, { 4, 5, 6 }, 0 } };

static const SmallRoom plan[FILES] =
{
    [TREAT14] = { "treat14", 0, bridge_piece, COUNT(bridge_piece), NULL, 0, 0, 0 },
    [CATHY56] = { "cathy56", 0, peak_piece, PEAK_PIECES, NULL, 0, 4, 0 },
    [CATHY63] = { "cathy63", 0, tunnel_piece, COUNT(tunnel_piece), tunnel_object, 1, 0, 0 },
    [CATHY55] = { "cathy55", 0, nest_piece, COUNT(nest_piece), nest_object, 1, 4, 0 },
    [APRIL_CATHY55] = { "cathy55", 0, april_piece, COUNT(april_piece), april_object, 1, 0, 0 },
    [CATHY36] = { "cathy36", 0, one_piece, 1, NULL, 0, 0, 0 },
    [CATHY38] = { "cathy38", 0, one_piece, 1, organ_object, COUNT(organ_object), 0, 0 },
    [SKINNR14] = { "skinnr14", 0, one_piece, 1, NULL, 0, 0, 0 },
    [CATHY1] = { "cathy1", 0, one_piece, 1, NULL, 0, 0, 0 },
    [CATHY8] = { "cathy8", 0, finished_piece, COUNT(finished_piece), NULL, 0, 0, 0 },
    [CATHY19] = { "cathy19", 0, finished_piece, COUNT(finished_piece), NULL, 0, 0, 0 },
    [CATHY65] = { "cathy65", 0, finished_piece, COUNT(finished_piece), NULL, 0, 0, 0 }
};

/* Zephon's first scene: Raziel is further along x than the marker, and it has not run */
static void give_meeting(void)
{
    static const short meets[] = { IF, VARIABLE(1, 0), NUM(1), LESS, OBJ(0), ATTR(ATTR_POSITION), ATTR(ATTR_X), PLAYER, ATTR(ATTR_POSITION), ATTR(ATTR_X), LESS, ENDIF };
    static const short scene[] = { DO, VARIABLE(1, 0), NUM(1), SET, DONE };
    Drm *d = &level[CATHY55];
    long ev = add_event(d, 3), unit = g32(d, L_UNIT_ID);

    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 901);
    event_object(d, ev, EVENT_ID_EVENT, 3, unit, 0);
    add_action(d, ev, meets, COUNT(meets), scene, COUNT(scene), NULL);
}

/* The piece shows the filler, which is the picture at (x, y) of its room */
static void give_filler(int file, int piece, int of, int x, int y)
{
    unsigned char *entry = entry_at(&level[file], piece);
    int i = 0;

    while ((moves[i].of != of) || (moves[i].x != x) || (moves[i].y != y))
    {
        i++;
    }

    put_picture(entry, &(Picture){ x, y, 64, 64, 0, moves[i].clutX, moves[i].clutY, 0 }, 64);
    entry[11] = 0x80;           /* the attributes, which stay */
}

/* sound `number` of the sound marker `marker` of a room */
static long sound_record(Drm *d, int marker, int number)
{
    return ptr(d, ptr(d, L_SOUND_LIST) + marker * SFXMKR_SIZE) + 4 + number * EVENT_SOUND_SIZE;
}

static void make_rooms(void)
{
    static const long steam[] = { 3250, 3253, 3256 }, wind[] = { 1540, 1541, 1542 }, stone[] = { 2312 }, courtyard[] = { 1513 };
    /* two sounds that a room plays by itself: a header of 18 bytes each (type 0, one sfx ID), and the ID */
    static const unsigned char of_the_room[4 + 2 * 20] = { 0xBE, 0xEF, 2, [5] = 1, [22] = COURTYARD_SFX, [25] = 1, [42] = COURTYARD_SFX };
    Drm *peak;
    long leaf, face;
    int i;

    make_peak();
    empty_rooms(&pinnacle_route);
    free_sounds();

    for (i = 0; i < FILES; i++)
    {
        paint(i, 0);
    }

    for (i = BRICKS; i <= LANDING; i++)
    {
        give_filler(CATHY56, i, PEAK, 128, 0);
    }

    for (i = TUNNEL_WALL; i <= TUNNEL_FLOOR; i++)
    {
        give_filler(CATHY63, i, TUNNEL, 400, 0);
    }

    /* the bridge's far trigger has no signal, and another builder named its music */
    face = signal_face(&level[TREAT14], 98);
    p16(&level[TREAT14], face + F_ENTRY, -1);
    p16(&level[TREAT14], face + FACE_SIZE + F_ENTRY, -1);
    name_music(&level[TREAT14], "kn");

    /* the Pinnacle's group for signals has no face, and no pointer to one. The other groups are empty too */
    peak = &level[CATHY56];

    for (i = 1; i <= 5; i++)
    {
        static const int box[6];

        put_tree(peak, i, 0, 0, box, 3, (i == 5) ? -1 : i);
        leaf = ptr(peak, ptr(peak, T(peak) + T_TREES) + i * TREE_SIZE);
        cut_pointer(peak, leaf + LEAF_FACES);
    }

    leaf = append(peak, 16);            /* one signal that no face has, then the end of the list */
    point_at(peak, L_SIGNALS, leaf);
    point_at(peak, T(peak) + T_SIGNALS, leaf);
    point_at(peak, L_SIGNALS_END, leaf + 12);
    p32(peak, L_UNIT_FLAGS, FLAG_BATTLE | 1 << 20);
    p32(peak, L_SOUNDS, 7);         /* Zephon's, of which nothing is here */
    give_loaded_signal(CATHY56);
    give_loaded_signal(CATHY55);
    give_meeting();
    p32(&level[TREAT14], offsetof(Level, fogFar), 3000 << 16 | 7000);
    p32(&level[CATHY63], offsetof(Level, backColorR), 0x808080);
    give_sounds(CATHY38, steam, COUNT(steam), STEAM_SFX, 1);
    give_sounds(CATHY36, wind, COUNT(wind), WIND_SFX, 2);

    for (i = 0; i < 2; i++)
    {
        level[CATHY36].body[sound_record(&level[CATHY36], 0, i) + offsetof(ObjectEventSound, maxVolume)] = DISC_VOLUME;
    }

    sound_object(&level[WEB], 1, 2);
    append(&level[APRIL_CATHY8], SIZE(Level));
    give_sounds(APRIL_CATHY8, stone, 1, WEB_BURNS_SFX, 1);
    give_sounds(SKINNR14, stone, COUNT(stone), STONE_SFX, 2);
    give_sounds(CATHY1, courtyard, COUNT(courtyard), COURTYARD_SFX, 2);
    leaf = append(&level[CATHY1], sizeof(of_the_room));
    memcpy(level[CATHY1].body + leaf, of_the_room, sizeof(of_the_room));
    point_at(&level[CATHY1], ptr(&level[CATHY1], L_SOUND_LIST), leaf);
}

/* --- the webs of the Cathedral, in rooms of the test --- */

static int open_pipes;                              /* 1: the game got those rooms */
#define SAVED_EVENTS
static SavedEventSmallVars hall[CATHEDRAL_WEBS];    /* what a save has of them, with a savedID of 0 for nothing. Two webs share a room */
static int asked;               /* the hall that the scripts asked for last */

int uncut_way_made(UncutWay way)
{
    CHECK(way == WAY_CATHEDRAL);

    return open_pipes;
}

static const char *hall_name(int i)
{
    static char name[CATHEDRAL_WEBS][8];

    snprintf(name[i], sizeof(name[i]), "hall%d", i + 1);

    return name[i];
}

const char *cathedral_web(int i, int *variable)
{
    *variable = i & 1;

    return hall_name(i / 2);
}

int cathedral_note(int i) { return i; }
const short organ_note[ORGAN_PIPES];

void cathedral_count(Stage *s, int event, int variable)
{
    int i, web;

    WORDS(s, BECOMES(VARIABLE(EVENT_NO(event), variable), 0));

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        s->there = hash_unit(cathedral_web(i, &web));
        WORDS(s, VARIABLE(EVENT_NO(event), variable), VARIABLE(EVENT_NO(event), variable), VARIABLE(EVENT_THERE(CATHEDRAL_EVENT), web), PLUS, SET);
    }
}

/* one sound is enough here: the trace has the numbers of the three states */
int add_pipe_sounds(Drm *d, long id, const short at[3], int note, Drm *cathy38, Bank *bank, const Bank *cathy38Bank)
{
    (void)note;

    return add_sounds(d, id, at, cathy38, 3250, bank, cathy38Bank);
}

/* the builder of the Cathedral tests these two. Here: who calls them, and with what */
static int named;
int name_web_sound(Drm *web) { return named = (web == &level[WEB]) && (web->body != NULL); }
int add_web_sound(Bank *bank, const Bank *april) { return (april == &sounds[APRIL_CATHY8]) && bank_add(bank, april, WEB_BURNS_SFX); }

/* --- the views of the Cathedral, in rooms of the test --- */

static int views;               /* 1: the game got them */

int pipe_views_made(void) { return views; }
void pipe_view_name(int number, char *name, size_t size) { snprintf(name, size, "view%d", number + 1); }

/* the first two have two webs */
int pipe_room_webs(int number, int *web)
{
    *web = number + MIN(number, 2);

    return (number < 2) ? 2 : 1;
}

void pipe_view_sound(int web, short at[3])
{
    at[0] = (short)(web * 100);
    at[1] = at[2] = 0;
}

SavedBasic *SAVE_GetSavedEvent(long areaID, long eventNumber)
{
    int i = 0;

    CHECK(eventNumber == CATHEDRAL_EVENT);

    while (hash_unit(hall_name(i)) != areaID)
    {
        CHECK(++i < CATHEDRAL_WEBS);
    }

    asked = i;

    return (hall[i].savedID != 0) ? (SavedBasic *)&hall[i] : NULL;
}

/* a new record, for a hall that he has never entered. It has old bytes */
void *SAVE_GetSavedBlock(long saveType, long extraSize)
{
    CHECK((saveType == SAVED_ID_EVENT_SMALL_VARS) && (extraSize == 0));
    memset(&hall[asked], 1, sizeof(hall[asked]));

    return &hall[asked];
}

/* --- the ways --- */

/* the faces of a terrain group */
static int group_faces(Drm *d, int id)
{
    return g16(d, ptr(d, find_tree(d, id)) + LEAF_COUNT);
}

/* the two sides of a doorway have triggers that look at each other, with the same corners `shift` apart */
static void check_doorway(int one, int num, int other, int there, const short shift[3])
{
    Drm *a = &level[one], *b = &level[other];
    long face = signal_face(a, num), back = signal_face(b, there);
    int at[3], to[3], one_side[3][3], other_side[3][3], i, k, n;
    double near[3], far[3], facing = 0;

    for (i = 0; i < 6; i++)
    {
        int found = 0;

        corner(a, face + i / 3 * FACE_SIZE, i % 3, at);

        for (n = 0; n < 6; n++)
        {
            corner(b, back + n / 3 * FACE_SIZE, n % 3, to);
            found |= (at[0] + shift[0] == to[0]) && (at[1] + shift[1] == to[1]) && (at[2] + shift[2] == to[2]);
        }

        CHECK(found);
    }

    for (i = 0; i < 3; i++)
    {
        corner(a, face, i, one_side[i]);
        corner(b, back, i, other_side[i]);
    }

    corners_normal(one_side, near);
    corners_normal(other_side, far);

    for (k = 0; k < 3; k++)
    {
        facing += near[k] * far[k];
    }

    CHECK(facing < 0);
}

/* how many drawn faces have a corner there and are seen from `side` of it, along x */
static int edge_faces(Drm *d, int side, int x, int y, int z)
{
    long face = ptr(d, T(d) + T_FACES), end = face + g32(d, T(d) + T_NUMFACES) * FACE_SIZE;
    int found = 0, k;

    for (; face < end; face += FACE_SIZE)
    {
        int at[3][3], here = 0;
        double n[3];

        for (k = 0; k < 3; k++)
        {
            corner(d, face, k, at[k]);
            here |= (at[k][0] == x) && (at[k][1] == y) && (at[k][2] == z);
        }

        corners_normal(at, n);
        found += here && is_drawn(d, face) && (n[0] * side > 0);
    }

    return found;
}

static void test_ways(void)
{
    static const short arch_low[3] = { 10360, -830, 0 }, arch_high[3] = { 10440, 810, 1640 }, wall_low[3] = { 3290, -400, 900 }, wall_high[3] = { 3310, 1000, 1700 };
    static const short hall_low[3] = { 3340, -400, 900 }, hall_high[3] = { 4607, 1010, 4200 }, nobody[3];
    static const Piece4 old_floor = QUAD(3360, 0, 1000, 4606, -372, 1570, 4606, 1009, 1570, 3360, 600, 1000);
    Drm *peak = &level[CATHY56], *tunnel = &level[CATHY63], *nest = &level[CATHY55];

    scenario = "the way goes over the bridge and down behind Zephon";
    CHECK(make_way() == NULL);
    CHECK(leads(&level[TREAT14], 28, "treat13,27") && leads(&level[TREAT14], 29, "cathy56,30") && leads(peak, 30, "treat14,29"));
    CHECK(leads(peak, 104, "cathy63,103") && leads(tunnel, 103, "cathy56,104") && leads(tunnel, 102, "cathy55,101") && leads(nest, 101, "cathy63,102") && leads(nest, 88, "cathy54,87"));

    scenario = "the two sides of each doorway fit";
    check_doorway(TREAT14, 29, CATHY56, 30, bridge_shift);
    check_doorway(CATHY63, 103, CATHY56, 104, tunnel_shift);
    check_doorway(CATHY63, 102, CATHY55, 101, nobody);

    scenario = "the walls in the way are gone";
    CHECK((faces_in(peak, arch_low, arch_high) == 0) && (faces_in(nest, wall_low, wall_high) == 0));

    scenario = "April's corridor is behind Zephon, one time";
    CHECK((face_of(nest, &old_floor, 0) != 0) && (faces_in(nest, hall_low, hall_high) == 4) && (faces_in(tunnel, hall_low, hall_high) == 0));

    scenario = "the tunnel meets the corridor of the round door, in one light";
    CHECK(is_at(tunnel, TOP_FLOOR * 4, 7560, 1152, 10393) && is_at(tunnel, TOP_FLOOR * 4 + 3, 7560, 2667, 10393));
    CHECK(memcmp(tunnel->body + ptr(tunnel, T(tunnel) + T_VERTICES) + TOP_FLOOR * 4 * VERTEX_SIZE + 8,
        peak->body + ptr(peak, T(peak) + T_VERTICES) + CORRIDOR * 4 * VERTEX_SIZE + 8, 3) == 0);

    scenario = "faces close the gable over the round door, and the floor before the tunnel";
    CHECK((edge_faces(peak, -1, 10361, -686, -1187) == 2) && (edge_faces(peak, -1, 10441, -16, -952) == 2));
    CHECK((edge_faces(tunnel, 1, 7585, 2509, 10595) == 2) && (edge_faces(tunnel, 1, 7603, 1919, 10393) == 2));

    scenario = "the bridge's fog is in the Pinnacle, black is behind the tunnel, and no boss has his music";
    CHECK((g32(peak, offsetof(Level, fogFar)) == (3000 << 16 | 7000)) && (g32(tunnel, offsetof(Level, fogFar)) == (3000 << 16 | 7000)));
    CHECK((g32(tunnel, offsetof(Level, backColorR)) == 0) && (g32(peak, L_UNIT_FLAGS) == 1 << 20));

    scenario = "the tunnel's start has a UniqueID of its own";
    CHECK(g32(tunnel, find_intro(tunnel, "raziel", 0) + I_ID) == TUNNEL_ID);

    scenario = "an old save's terrain groups fit in Zephon's room";
    CHECK(g32(nest, T(nest) + T_NUMTREES) == 6);
}

/* The hole of the stone ring has a radius of 757 at its end. Its middle is at y -8 and z -1916, and it ends at x 9865 */
static void test_slab(Drm *d)
{
    enum { HOLE = 757, MIDDLE_Y = -8, MIDDLE_Z = -1916, RING_END = 9865 };
    long leaf = ptr(d, find_tree(d, DOOR_GROUP) + 4), face = ptr(d, leaf + 8);
    int turn, i, k, top = -9999, sides[2] = { 0 };

    scenario = "the round door is behind the ring, covers its hole, and lets him through when it is down";

    for (i = 0; i < 16; i++)
    {
        int at[3][3];
        double n[3];

        for (k = 0; k < 3; k++)
        {
            corner(d, face + i * FACE_SIZE, k, at[k]);
            CHECK(at[k][0] >= RING_END);
            top = (at[k][2] > top) ? at[k][2] : top;
        }

        corners_normal(at, n);
        CHECK((n[0] != 0) && (at[0][0] == at[1][0]) && (at[1][0] == at[2][0]));
        sides[n[0] > 0]++;
    }

    CHECK((sides[0] == 8) && (sides[1] == 8) && (top + DOOR_DROP < MIDDLE_Z - HOLE));

    /* each place on the rim of the hole is in a face of both sides */
    for (turn = 0; turn < 64; turn++)
    {
        const double y = MIDDLE_Y + HOLE * cos(turn * 0.0981748), z = MIDDLE_Z + HOLE * sin(turn * 0.0981748);
        int covered[2] = { 0 };

        for (i = 0; i < 16; i++)
        {
            int at[3][3], left = 0, right = 0;
            double n[3];

            for (k = 0; k < 3; k++)
            {
                corner(d, face + i * FACE_SIZE, k, at[k]);
            }

            for (k = 0; k < 3; k++)
            {
                const int *a = at[k], *b = at[(k + 1) % 3];
                const double cross = (b[1] - a[1]) * (z - a[2]) - (b[2] - a[2]) * (y - a[1]);

                left += (cross >= 0);
                right += (cross <= 0);
            }

            corners_normal(at, n);
            covered[n[0] > 0] |= (left == 3) || (right == 3);
        }

        CHECK(covered[0] && covered[1]);
    }
}

static void test_groups(void)
{
    static const short layer_low[3] = { 9609, -1250, -3150 }, layer_high[3] = { 9869, 1105, -660 };
    Drm *d = &level[CATHY56];
    int i;

    scenario = "each pipe and the round door can move, without the lid, the ceiling and the frame";

    for (i = 0; i < PIPES; i++)
    {
        const short low[3] = { peak_piece[i * PIPE_ALL].at[0][0] - 50, peak_piece[i * PIPE_ALL].at[0][1] - 50, -2300 }, high[3] = { low[0] + 1300, low[1] + 1300, 2300 };

        CHECK((group_faces(d, PIPE_GROUP + i) == 2 * PIPE_PIECES) && (faces_in(d, low, high) == 4));
        CHECK(g16(d, ptr(d, T(d) + T_TREES) + (PIPE_GROUP + i) * TREE_SIZE + TREE_ID) == PIPE_GROUP + i);
        CHECK(g16(d, ptr(d, T(d) + T_TREES) + (PIPE_GROUP + i) * TREE_SIZE + TREE_FLAGS) == 0);     /* it shows, and it stops him */
    }

    CHECK((group_faces(d, DOOR_GROUP) == 16) && (faces_in(d, layer_low, layer_high) == 4));      /* the frame and the ring stay */
    CHECK((g32(d, T(d) + T_NUMTREES) == 7) && (find_tree(d, DOOR_GROUP) == ptr(d, T(d) + T_TREES) + DOOR_GROUP * TREE_SIZE));
    test_slab(d);
}

static void test_pictures(void)
{
    int i, r;

    scenario = "no two pictures are at one place, also with those that stay";

    for (r = TREAT14; r <= CATHY55; r++)
    {
        CHECK(first_clash(moves, COUNT(moves), copies, COUNT(copies), r) == -1);

        for (i = 0; i < COUNT(flat); i++)       /* also the colours of those that do not fit */
        {
            int k, on = 0, x = flat[i].clutX, y = flat[i].clutY;

            for (k = 0; k < COUNT(moves) + COUNT(copies); k++)
            {
                Place p = place_of(moves, COUNT(moves), copies, k);
                int rooms = (k < COUNT(moves)) ? moves[k].rooms : copies[k - COUNT(moves)].rooms;

                on |= (rooms & (1 << r)) && (((x < p.x + p.w) && (x + 16 > p.x) && (y >= p.y) && (y < p.y + p.h)) || ((x < p.clutX + p.colours) && (x + 16 > p.clutX) && (y == p.clutY)));
            }

            CHECK(!(flat[i].rooms & (1 << r)) || !on);
        }
    }

    scenario = "a picture that stays at its place is also in the blocks of the rooms that show it";

    for (i = 0; i < COUNT(copies); i++)
    {
        Picture p = { copies[i].x, copies[i].y, 64, 63, (copies[i].colours == 16) ? 0 : 1, copies[i].clutX, copies[i].clutY, 0 };
        unsigned char entry[ENTRY_SIZE] = { 0 };

        put_picture(entry, &p, copies[i].h);

        for (r = 0; (copies[i].rooms >> r) != 0; r++)
        {
            if (copies[i].rooms & (1 << r))
            {
                CHECK(colour_at(entry, (const unsigned short *)(room[r].image + CRM_HEADER), 5, 5) == colour_at(entry, (const unsigned short *)(room[copies[i].from].image + CRM_HEADER), 5, 5));
            }
        }
    }

    scenario = "a picture that a block has no place for shows its mean colour there, and is whole at home";

    for (i = 0; i < COUNT(flat); i++)
    {
        const unsigned short *own = (const unsigned short *)(room[flat[i].from].image + CRM_HEADER);
        Picture p = { flat[i].x, flat[i].y, 64, 63, 0, flat[i].clutX, flat[i].clutY, 0 };
        unsigned char entry[ENTRY_SIZE] = { 0 };
        int colour;

        put_picture(entry, &p, 63);
        colour = colour_at(entry, own, 5, 5);       /* the test's pictures have one colour */
        CHECK(!(flat[i].rooms & (1 << flat[i].from)));

        for (r = 0; (flat[i].rooms >> r) != 0; r++)
        {
            const unsigned short *block = (const unsigned short *)(room[r].image + CRM_HEADER);

            for (int k = 0; (flat[i].rooms & (1 << r)) && (k < 16); k++)
            {
                CHECK(block[flat[i].clutY * BLOCK_W + flat[i].clutX + k] == colour);
            }
        }
    }

    scenario = "a black picture is not a hole there";
    memset(room[flat[0].from].image + CRM_HEADER + (flat[0].clutY * BLOCK_W + flat[0].clutX) * 2, 0, 32);
    flat_images(room, flat, 1);
    CHECK(((const unsigned short *)(room[TREAT14].image + CRM_HEADER))[flat[0].clutY * BLOCK_W + flat[0].clutX] == 1);
}

/* the row of `moves` whose picture the piece shows in its own room. Both halves must show the same one, with the attributes of before. */
static int shown(int file, const Piece4 *piece)
{
    Drm *d = &level[file];
    const unsigned short *block = (const unsigned short *)(room[file].image + CRM_HEADER);
    const unsigned char *half[2] = { entry_of_face(d, face_of(d, piece, 0)), entry_of_face(d, face_of(d, piece, 1)) };
    int colour = colour_at(half[0], block, 0, 0), i = 0;

    CHECK((colour_at(half[1], block, 0, 0) == colour) && (half[0][11] == 0x80) && (half[1][11] == 0x80));

    while ((i < COUNT(moves)) && (colour_of(i) != colour))
    {
        i++;
    }

    CHECK(i < COUNT(moves));

    return i;
}

/* Corner `c` of the piece shows the texel (u, v) of its picture, in each half that has it */
static void check_texel(int file, const Piece4 *piece, int c, int u, int v)
{
    const ImageMove *m = &moves[shown(file, piece)];
    int half, k, found = 0;

    for (half = 0; half < 2; half++)
    {
        const unsigned char *e = entry_of_face(&level[file], face_of(&level[file], piece, half));

        for (k = 0; k < 3; k++)
        {
            if (((k == 0) ? 0 : k + half) == c)
            {
                CHECK((e[k * 4] == (m->toX & 63) * 4 + u) && (e[k * 4 + 1] == m->toY + v));
                found++;
            }
        }
    }

    CHECK(found > 0);
}

static void test_walls(void)
{
    static const int corner_at[4][2] = { { 0, 62 }, { 63, 62 }, { 63, 0 }, { 0, 0 } };      /* of an upright piece, from its lower left */
    const Piece4 *brick = &peak_piece[BRICKS];
    static const int back_at[4][2] = { { 63, 62 }, { 63, 0 }, { 0, 0 }, { 0, 62 } };
    int row[BACK - BRICKS + 1], i, k;

    scenario = "the Pinnacle's walls and ceilings have the bricks of the nave, the right way up from each side";

    for (i = 0; i < COUNT(row); i++)
    {
        row[i] = shown(CATHY56, &brick[i]);
        CHECK(moves[row[i]].of == NAVE);

        for (k = 0; k < 4; k++)
        {
            const int *at = (i == BACK - BRICKS) ? back_at[k] : corner_at[k];

            check_texel(CATHY56, &brick[i], k, at[0], at[1]);
        }
    }

    CHECK(moves[shown(CATHY56, &peak_piece[VAULTED])].of == NAVE);

    scenario = "four bricks follow each other, then the first comes again. Four others are over them, also where the wall has a back";
    CHECK(row[4] == row[0]);

    for (i = 1; i < BACK - BRICKS; i++)
    {
        for (k = (i == 4); k < i; k++)
        {
            CHECK(row[i] != row[k]);
        }
    }

    scenario = "a brick is over the one that it is over in the nave";

    for (i = 0; i < 4; i++)
    {
        CHECK((moves[row[i]].x == 32) == (moves[row[i + 5]].x == 32));      /* the only two in this column of the nave's block */
    }

    scenario = "its floors have its own slabs, which look to the middle of the room";
    i = shown(CATHY56, &peak_piece[SLAB]);
    CHECK((moves[i].of == PEAK) && (moves[i].y != 0));
    check_texel(CATHY56, &peak_piece[SLAB], 0, 63, 0);         /* far from the middle, and on the right as one looks from there */
    check_texel(CATHY56, &peak_piece[SLAB], 2, 0, 62);

    scenario = "the arch's sill goes on with the bridge's floor";
    i = shown(CATHY56, &peak_piece[LANDING]);
    CHECK((moves[i].of == PEAK) && (moves[i].x == 128) && (moves[i].y == 0));

    scenario = "the tunnel has its own bricks, and the ceiling and floor of finished rooms";
    i = shown(CATHY63, &tunnel_piece[TUNNEL_WALL]);
    CHECK((moves[i].of == TUNNEL) && ((moves[i].x != 400) || (moves[i].y != 0)));
    CHECK((moves[shown(CATHY63, &tunnel_piece[TUNNEL_CEILING])].of == VAULT) && (moves[shown(CATHY63, &tunnel_piece[TUNNEL_FLOOR])].of == CELLAR));

    scenario = "a triangle alone shows its part of a picture, and is no half of the wall's front";
    make_rooms();
    p16(&level[CATHY56], face_of(&level[CATHY56], &brick[BACK - BRICKS], 1) + F_ENTRY, 0);
    CHECK(change_rooms(level, room, sounds) == NULL);

    {
        const unsigned char *e = entry_of_face(&level[CATHY56], face_of(&level[CATHY56], &brick[BACK - BRICKS], 0));

        CHECK((e[0] == e[4]) && (e[1] - e[5] == 62) && (e[4] - e[8] == 63) && (e[5] == e[9]));
    }

    for (k = 0; k < 4; k++)
    {
        check_texel(CATHY56, &brick[5], k, corner_at[k][0], corner_at[k][1]);
    }
}

/* --- the puzzle, in the game's event code --- */

enum { PEAK_UNIT, NEST_UNIT, BRIDGE_UNIT, VIEW_UNIT, UNIT_COUNT = VIEW_UNIT + PIPE_ROOMS };
enum { WEB_PROP, DRAFT_PROP = 3, DUST_PROP = 6, VAMPIRE_PROP = 9, SEAL_PROP = 13, MARKER_PROP, NICHE_PROP, VIEW_WEB_PROP, INSTANCES = VIEW_WEB_PROP + CATHEDRAL_WEBS };

static int added;

static int build(char *report, size_t size) { (void)report; (void)size; return 0; }
static void make_images(void) { }

/* The script disables the valve in the niche, or enables it (ATTR_DISABLE, ATTR_ENABLE) */
#define LOCKS       "post valve#5 800022 0\n"
#define FREES       "post valve#5 800021 0\n"

#define find_intro  find_game_intro
#define find_event  find_game_event
#define TRACE_SIZE  65536
#include "Game/CAMERA.h"
#define CAMERA_SetMode  note_camera     /* the harness's, which writes the line */
#include "../common/event_game.h"
#undef CAMERA_SetMode

/* the cuts of the scene: the frame of the test, and the camera's two paths */
static struct { int at; Spline *path[2]; } cuts[40];
static int cut_count, clock_now;

void CAMERA_SetMode(Camera *camera, long mode)
{
    if ((mode == 5) && (cut_count < COUNT(cuts)))
    {
        cuts[cut_count].at = clock_now;
        cuts[cut_count].path[0] = camera->Spline00->positional;
        cuts[cut_count++].path[1] = camera->Spline01->positional;
    }

    note_camera(camera, mode);
}

static int voice_length(int number) { (void)number; return 900; }

static int turned;          /* 1: he turns the valve in the niche */
static int dead;            /* the vampire that is dead already, or -1 */

static uintptr_t answer(Instance *instance, int number)
{
    if (instance == &raziel)
    {
        return (number == queryPlane) ? raziel_plane : 0;
    }

    int i = (int)(instance - props);

    if (number == queryPhysicalStatus)
    {
        return (turned && (i == NICHE_PROP)) ? 5 : 0;       /* on, and turning */
    }

    return ((number == queryHitState) && (i == VAMPIRE_PROP + dead)) ? 0x40000000 : 0;
}

/* a view has its webs, and a way of the camera for the room and one for each web */
static void load_view(int number)
{
    static const short nowhere[3];
    static const PathKey wide[] = { { VIEW_TICKS, { 0, 0, 0 } }, { 0, { 100, 0, 0 } } }, near[] = { { IN_PIPE_TICKS, { 0, 0, 0 } }, { 0, { 100, 0, 0 } } };
    static const Piece4 floor[] = { FLOOR(0, 0, 0) };
    char name[16];
    const SmallRoom plan = { name, 0, floor, 1 };
    int web, webs = pipe_room_webs(number, &web), i;
    unsigned char *file;
    long size;
    Drm d;
    Stage s;

    pipe_view_name(number, name, sizeof(name));
    small_room(&d, &plan);
    stage_open(&s, &d, webs + 2 * (1 + webs), VIEW_CAMERA(number, 0), 1);

    for (i = 0; i < webs; i++)
    {
        stage_put(&s, VIEW_WEB_ID + web + i, "WEB", i + 1, nowhere, 0);
    }

    stage_setup(&s, wide, wide);

    for (i = 0; i < webs; i++)
    {
        stage_setup(&s, near, near);
    }

    CHECK(stage_close(&s) && ((file = drm_save(&d, &size)) != NULL));
    load_unit(VIEW_UNIT + number, file, size);
    free(file);
    drm_free(&d);
}

static void start(const char *name)
{
    static const Prop prop[INSTANCES] =
    {
        { PEAK_UNIT, 7400 }, { PEAK_UNIT, 7401 }, { PEAK_UNIT, 7402 }, { PEAK_UNIT, 7403 }, { PEAK_UNIT, 7404 }, { PEAK_UNIT, 7405 }, { PEAK_UNIT, 7406 },
        { PEAK_UNIT, 7407 }, { PEAK_UNIT, 7408 },
        { PEAK_UNIT, 6648 }, { PEAK_UNIT, 6649 }, { PEAK_UNIT, 6650 }, { PEAK_UNIT, 6651 }, { NEST_UNIT, SEAL_ID }, { NEST_UNIT, 901 },
        { PEAK_UNIT, NICHE_VALVE_ID },
#define VIEW_WEB(number, web)   { VIEW_UNIT + (number), VIEW_WEB_ID + (web) }
        VIEW_WEB(0, 0), VIEW_WEB(0, 1), VIEW_WEB(1, 2), VIEW_WEB(1, 3), VIEW_WEB(2, 4), VIEW_WEB(3, 5), VIEW_WEB(4, 6), VIEW_WEB(5, 7), VIEW_WEB(6, 8)
    };
    static const int file[VIEW_UNIT] = { CATHY56, CATHY55, TREAT14 };
    static int made = -1;
    int u;

    /* the builder makes the same rooms each time, but not with other views or pipes */
    if (made != views * 2 + open_pipes)
    {
        CHECK(make_way() == NULL);
        made = views * 2 + open_pipes;
    }

    scenario = name;

    for (u = 0; u < VIEW_UNIT; u++)
    {
        load_built(u, file[u]);
    }

    for (u = 0; u < PIPE_ROOMS; u++)
    {
        load_view(u);
    }

    start_units(prop);
    answer_of = answer;
    raziel_plane = 1;
    turned = 0;
    dead = -1;
    find_event(PEAK_UNIT, 4)->eventVariables[0] = 1;        /* he has turned the valve in the niche */
    raziel.position.x = 5000;       /* the bridge is further along x than Zephon's marker */
}

static short *variable(int unit, int number, int v) { return &find_event(unit, number)->eventVariables[v]; }

static void webs_gone(void) { *variable(PEAK_UNIT, 1, 0) = *variable(PEAK_UNIT, 1, 1) = *variable(PEAK_UNIT, 1, 2) = 1; }

static int height(int group) { return levels[PEAK_UNIT]->terrain->BSPTreeArray[group].localOffset.z; }

static int count_of(const char *line)
{
    const char *at;
    int found = 0;

    for (at = trace; (at = strstr(at, line)) != NULL; at++)
    {
        found++;
    }

    return found;
}

/* fire on a web: the engine marks it (InteractPhysOb) */
static void burn(int web)
{
    props[WEB_PROP + web].flags |= 8;
    run(100);
}

/* He saves now and loads: a save has the variables, and nothing of an action that runs */
static void save_and_load(void)
{
    enum { EVENTS = 5 };
    short kept[EVENTS][5];
    int i;

    for (i = 0; i < EVENTS; i++)
    {
        memcpy(kept[i], variable(PEAK_UNIT, i + 1, 0), sizeof(kept[i]));
    }

    start(scenario);

    for (i = 0; i < EVENTS; i++)
    {
        memcpy(variable(PEAK_UNIT, i + 1, 0), kept[i], sizeof(kept[i]));
    }

    room_loads(PEAK_UNIT);
}

/* all nine webs of the Cathedral are gone but `left`, or all for -1 */
static void cathedral_webs(int left)
{
    int i;

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        hall[i / 2].savedID = SAVED_ID_EVENT_SMALL_VARS;
        hall[i / 2].eventVariables[i & 1] = (i != left);
    }
}

static void test_saves(void)
{
    static const int save_at[] = { 1, 40, 100, 140, 250 };
    int i, first;

    for (first = 0; first < 3; first++)
    {
        start("a save while a web burns does not lock the valve for ever");
        *variable(PEAK_UNIT, 4, 0) = 0;
        room_loads(PEAK_UNIT);
        props[WEB_PROP + first].flags |= 8;
        run(30);
        save_and_load();
        CHECK(hidden(WEB_PROP + first) && !hidden(DRAFT_PROP + first) && heard(LOCKS) && !heard(FREES));

        for (i = 1; i < 3; i++)
        {
            burn((first + i) % 3);
        }

        CHECK(heard(FREES));
    }

    open_pipes = 1;

    for (i = 0; i < COUNT(save_at); i++)
    {
        start("a save in the end does not take it away");
        cathedral_webs(-1);
        webs_gone();
        room_loads(PEAK_UNIT);
        run(save_at[i]);
        save_and_load();
        run(700);
        CHECK((*variable(PEAK_UNIT, 3, 0) == 1) && (gameTrackerX.gameFlags == 0) && (height(PIPE_GROUP) == 1920));
    }

    scenario = "the end waits until he is in the room";
    start(scenario);
    cathedral_webs(-1);
    raziel.currentStreamUnitID = levels[NEST_UNIT]->streamUnitID;
    room_loads(PEAK_UNIT);
    run(100);
    CHECK(!heard("camera"));
    raziel.currentStreamUnitID = levels[PEAK_UNIT]->streamUnitID;
    run(900);
    CHECK(*variable(PEAK_UNIT, 3, 0) == 1);

    for (first = 0; first < PIPES; first++)
    {
        start("a save from when each pipe had a valve, with an open pipe, does not need the one in the niche");
        memset(hall, 0, sizeof(hall));
        *variable(PEAK_UNIT, 4, 0) = 0;
        room_loads(PEAK_UNIT);
        run(3);
        CHECK((height(DOOR_GROUP) == 0) && !heard("wallcr"));
        *variable(PEAK_UNIT, 2, first) = 1;
        room_loads(PEAK_UNIT);
        run(3);
        CHECK((*variable(PEAK_UNIT, 4, 0) == 1) && (height(DOOR_GROUP) == -1800) && (height(PIPE_GROUP + first) == 0));
    }

    open_pipes = 0;
}

/* the UniqueID of the room's sound marker `i` */
static int room_marker(int i) { return (int)g32(&level[CATHY56], ptr(&level[CATHY56], L_SOUND_LIST) + i * SFXMKR_SIZE + SFXMKR_ID); }

/* sound `number` of a marker started, and did not stop after it */
static int goes_on(int marker, int number)
{
    char on[40], off[40];
    const char *line, *last = NULL;

    snprintf(on, sizeof(on), "sound %d %d start", marker, number);
    snprintf(off, sizeof(off), "sound %d %d stop", marker, number);

    for (line = trace; (line = strstr(line, on)) != NULL; line++)
    {
        last = line;
    }

    return (last != NULL) && (strstr(last, off) == NULL);
}

static int blows(int marker) { return goes_on(marker, 1); }

static void test_wind(void)
{
    enum { WINDS = 2 + PIPES + CATHEDRAL_WEBS, SOFTEST = WINDS + 3 };       /* places in the list of markers, after the stones and the pipes */
    static const int order[] = { 1, 0, 2 };
    int i, k;

    start("before the valve a soft wind blows, no pipe sounds, and the valve is stuck");
    *variable(PEAK_UNIT, 4, 0) = 0;
    room_loads(PEAK_UNIT);
    run(3);

    for (i = 0; i < 3; i++)
    {
        CHECK(!hidden(WEB_PROP + i) && hidden(DRAFT_PROP + i) && hidden(DUST_PROP + i));
    }

    CHECK(heard(LOCKS) && !heard(FREES));

    for (i = 0; i < WINDS; i++)
    {
        CHECK(!blows(room_marker(i)));
    }

    CHECK(blows(room_marker(SOFTEST)) && !heard("music"));

    scenario = "each web that burns lets its own wind in, and the wind gets louder. The third one frees the valve";

    for (i = 0; i < 3; i++)
    {
        burn(order[i]);

        for (k = 0; k < 3; k++)
        {
            int gone = *variable(PEAK_UNIT, 1, k);

            CHECK(gone == ((order[0] == k) || ((i > 0) && (order[1] == k)) || (i > 1)));
            CHECK((hidden(WEB_PROP + k) == gone) && (hidden(DRAFT_PROP + k) == !gone) && (hidden(DUST_PROP + k) == !gone));
            CHECK(blows(room_marker(WINDS + k)) == (k == i));
        }

        CHECK(!blows(room_marker(SOFTEST)) && (count_of(FREES) == (i == 2)));
    }

    scenario = "a web that is gone does not burn again";
    burn(order[2]);
    CHECK(*variable(PEAK_UNIT, 1, 3) == 3);

    scenario = "the wind and the open tunnels are there when he comes back";

    for (i = 0; i < 9; i++)
    {
        props[i].flags = (i < DRAFT_PROP) ? 0 : 0x800;
    }

    trace[0] = 0;
    room_loads(PEAK_UNIT);
    run(3);

    for (i = 0; i < 3; i++)
    {
        CHECK(hidden(WEB_PROP + i) && !hidden(DRAFT_PROP + i) && !hidden(DUST_PROP + i) && (blows(room_marker(WINDS + i)) == (i == 2)));
    }

    CHECK(heard(LOCKS) && (strstr(trace, FREES) > strstr(trace, LOCKS)) && !blows(room_marker(SOFTEST)));

    start("after the valve the wind blows, and dust comes out of each tunnel, also with all webs. Nothing frees the valve again");
    room_loads(PEAK_UNIT);
    run(5);
    CHECK(heard(LOCKS) && !heard(FREES));
    CHECK(blows(room_marker(WINDS)) && !blows(room_marker(SOFTEST)) && !hidden(DUST_PROP) && !hidden(DUST_PROP + 2) && hidden(DRAFT_PROP));
}

/* Which of the pipe's sounds go on: a bit for each */
enum { CLEAR_NOTE = 1, CHOKED_NOTES = 6 };

static int sounds_of(int pipe)
{
    const int marker = room_marker(2 + pipe);

    return goes_on(marker, 0) | goes_on(marker, 1) << 1 | goes_on(marker, 2) << 2;
}

static void check_pipes(int lifted, int sounds)
{
    int i;

    for (i = 0; i < PIPES; i++)
    {
        CHECK((height(PIPE_GROUP + i) == lifted) && (sounds_of(i) == sounds));
    }
}

static void test_organ(void)
{
    int left;

    open_pipes = 1;

    for (left = 0; left < CATHEDRAL_WEBS; left++)
    {
        start("while one web of the Cathedral is left, all four pipes choke");
        cathedral_webs(left);
        webs_gone();
        room_loads(PEAK_UNIT);
        run(500);
        check_pipes(0, CHOKED_NOTES);
        CHECK((*variable(PEAK_UNIT, 3, 0) == 0) && !heard("camera") && (gameTrackerX.gameFlags == 0));
        CHECK(heard(LOCKS) && !heard(FREES));       /* he has turned the valve */
    }

    start("he has never been in a hall with a web");
    cathedral_webs(-1);
    hall[2].savedID = 0;
    room_loads(PEAK_UNIT);
    run(500);
    check_pipes(0, CHOKED_NOTES);

    start("no web of the Cathedral is left: the pipes lift, and then all four sound");
    cathedral_webs(-1);
    room_loads(PEAK_UNIT);
    run(60);
    CHECK((height(PIPE_GROUP) > 0) && (height(PIPE_GROUP) < 1920) && (height(PIPE_GROUP + 3) == height(PIPE_GROUP)));
    CHECK((sounds_of(0) == 0) && (*variable(PEAK_UNIT, 3, 0) == 0));       /* the vampires die when it is 1 (uncut_last_rush.c) */
    run(700);
    check_pipes(1920, CLEAR_NOTE);
    CHECK((*variable(PEAK_UNIT, 3, 0) == 1) && (gameTrackerX.gameFlags == 0) && heard("shake") && (count_of("camera restore\n") == 1));

    scenario = "the ending follows: the bridge comes into memory, and he goes there. Without the ending's rooms he is free here";
    {
        const char *bridge = strstr(trace, "ending raziel 280\n"), *jump = strstr(trace, "ending raziel 283\n");

        CHECK((bridge != NULL) && (jump > bridge) && (strstr(jump, "post raziel 4000e 0\n") != NULL));
    }

    scenario = "nobody plays the end again when he comes back, and no vampire is there";
    levels[PEAK_UNIT]->terrain->BSPTreeArray[PIPE_GROUP + 2].localOffset.z = 0;
    trace[0] = 0;
    room_loads(PEAK_UNIT);
    run(900);
    CHECK((height(PIPE_GROUP + 2) == 1920) && (sounds_of(2) == CLEAR_NOTE) && !heard("camera") && !heard("wallcr"));

    start("a spirit does not start the end");
    raziel_plane = 2;
    cathedral_webs(-1);
    room_loads(PEAK_UNIT);
    run(500);
    CHECK((*variable(PEAK_UNIT, 3, 0) == 0) && !heard("ending raziel"));
    raziel_plane = 1;
    run(200);
    CHECK(*variable(PEAK_UNIT, 3, 0) == 1);

    start("the ending has played: the pipes are up when he comes back, and nothing happens");
    cathedral_webs(-1);
    *variable(PEAK_UNIT, 3, 0) = *variable(PEAK_UNIT, 3, 4) = 1;
    room_loads(PEAK_UNIT);
    run(100);
    check_pipes(1920, CLEAR_NOTE);
    CHECK((height(DOOR_GROUP) == -1800) && !heard("camera") && !heard("wallcr"));

    start("an older save, in which the organ has sounded and no ending followed: it starts here. The pipes are up, and stay so");
    cathedral_webs(-1);
    *variable(PEAK_UNIT, 3, 0) = 1;
    room_loads(PEAK_UNIT);
    run(400);
    check_pipes(1920, CLEAR_NOTE);
    CHECK((count_of("ending raziel 283\n") == 1) && !heard("wallcr"));

    start("with one web left it does not start there");
    cathedral_webs(3);
    *variable(PEAK_UNIT, 3, 0) = 1;
    room_loads(PEAK_UNIT);
    run(400);
    CHECK(!heard("ending raziel"));

    start("a Pinnacle that is finished in an old save stays open");
    memset(hall, 0, sizeof(hall));
    webs_gone();
    *variable(PEAK_UNIT, 4, 0) = 0;
    *variable(PEAK_UNIT, 2, 0) = *variable(PEAK_UNIT, 2, 1) = *variable(PEAK_UNIT, 2, 2) = *variable(PEAK_UNIT, 2, 3) = *variable(PEAK_UNIT, 3, 0) = 1;
    room_loads(PEAK_UNIT);
    run(3);
    check_pipes(1920, CLEAR_NOTE);
    CHECK((height(DOOR_GROUP) == -1800) && !heard("sound 7425 1 start") && !heard("wallcr"));       /* also with a web in the Cathedral */

    open_pipes = 0;
    start("a game without the sounding pipes of the Cathedral: no web is missing");
    room_loads(PEAK_UNIT);
    run(700);
    check_pipes(1920, CLEAR_NOTE);
}

static void test_nest(void)
{
    start("Zephon does not see him in the tunnel");
    run(5);
    CHECK(*variable(NEST_UNIT, 3, 0) == 0);

    scenario = "and he does in his own room";
    raziel.currentStreamUnitID = levels[NEST_UNIT]->streamUnitID;
    run(5);
    CHECK(*variable(NEST_UNIT, 3, 0) == 1);

    start("the living door is shut until the valve in the niche has turned, or the pipes have sounded in an old save");
    *variable(PEAK_UNIT, 4, 0) = 0;
    room_loads(NEST_UNIT);
    CHECK(heard("pose sphincb#1 0 frame 30\n") && !heard("frame 0\n"));
    *variable(PEAK_UNIT, 3, 0) = 1;
    trace[0] = 0;
    room_loads(NEST_UNIT);
    CHECK(heard("sphincb#1 0") && !heard("frame 30"));
    *variable(PEAK_UNIT, 3, 0) = 0;
    *variable(PEAK_UNIT, 4, 0) = 1;
    trace[0] = 0;
    room_loads(NEST_UNIT);
    CHECK(strstr(trace, "animation sphincb#1 0 frames 0") > strstr(trace, "pose sphincb#1 0 frame 30"));
}

/* --- the scene --- */

enum { SCENE_FRAMES = 2300, LIFE = 4000 };
enum { ON_BRIDGE = 7, ON_BLADE, ALL_FOUR = 12, FIRST_VIEW, CUTS = FIRST_VIEW + PIPE_ROOMS + 2 };      /* cuts of the scene: the last one is behind him */

/* the frame of the scene at which `line` comes for the first time after `from`, or -1 */
static int frame_of(const char *line, int from)
{
    const char *at;
    int now = 0, n;

    for (at = trace; *at != '\0'; at = strchr(at, '\n') + 1)
    {
        now += (sscanf(at, "wait %d", &n) == 1) ? n : 0;

        if ((now >= from) && (strncmp(at, line, strlen(line)) == 0))
        {
            return now;
        }
    }

    return -1;
}

static int path_frames(const Spline *path)
{
    int frames = 0, i;

    for (i = 0; i < path->numkeys; i++)
    {
        frames += path->key[i].count;
    }

    return frames;
}

static int is_still(const vecL *speed) { return (speed->x == 0) && (speed->y == 0) && (speed->z == 0); }

static void scene_runs(int frames)
{
    for (; frames > 0; frames--)
    {
        run(1);
        clock_now++;
    }
}

/* he turns the valve in the niche */
static void scene_starts(void)
{
    *variable(PEAK_UNIT, 4, 0) = 0;
    room_loads(PEAK_UNIT);
    trace[0] = 0;
    waited = 0;
    cut_count = clock_now = 0;
    turned = 1;
    scene_runs(1);
    turned = 0;
}

/* the first web of view `number`, and how many are gone there */
static int gone_in(int number, int *web, int *webs)
{
    int gone = 0, i;

    *webs = pipe_room_webs(number, web);

    for (i = *web; i < *web + *webs; i++)
    {
        gone += hall[i / 2].eventVariables[i & 1];
    }

    return gone;
}

/* the sound marker of web `web` in its view says so in the time from `from` to `to` */
static int view_sound(int web, int number, const char *what, int from, int to)
{
    char line[40];
    int at;

    snprintf(line, sizeof(line), "sound %d %d %s\n", VIEW_SOUND_ID + web, number, what);
    at = frame_of(line, from);

    return (at >= from) && (at <= to);
}

/* one of the ways of the camera in view `number` */
static int is_way_of(int number, const Spline *path)
{
    int way, found = 0;

    for (way = 0; way < 3; way++)
    {
        const Intro *in = find_game_intro(VIEW_UNIT + number, VIEW_CAMERA(number, way));

        found |= (in != NULL) && (in->multiSpline->positional == path);
    }

    return found;
}

/* The rooms of the Cathedral, from the cut `first` on. The first web that is left has its room first. The camera goes into its pipe. */
static void check_views(int first)
{
    int shown[PIPE_ROOMS] = { 0 }, start = 0, c, v, i, web, webs;

    while ((start < PIPE_ROOMS - 1) && (gone_in(start, &web, &webs) == webs))
    {
        start++;
    }

    start = (gone_in(start, &web, &webs) == webs) ? 0 : start;      /* all are gone */

    for (c = first; c <= first + PIPE_ROOMS; c++)
    {
        for (v = 0; (v < PIPE_ROOMS) && !is_way_of(v, cuts[c].path[0]); v++)
        {
        }

        CHECK(v < PIPE_ROOMS);
        CHECK((c > first + 1) || (v == start));
        shown[v]++;
        gone_in(v, &web, &webs);

        for (i = web; i < web + webs; i++)
        {
            const int gone = hall[i / 2].eventVariables[i & 1], from = cuts[c].at, to = cuts[c + 1].at;

            CHECK(hidden(VIEW_WEB_PROP + i) == gone);
            CHECK((c == first + 1) || (view_sound(i, PIPE_CLEAR, "start", from, to) == gone));
            CHECK((c == first + 1) || (view_sound(i, PIPE_CHOKED, "start", from, to) == !gone));
            CHECK((c == first) || (view_sound(i, PIPE_CLEAR, "stop", from, to + 1) && view_sound(i, PIPE_CHOKED_TOO, "stop", from, to + 1)));
        }
    }

    for (v = 0; v < PIPE_ROOMS; v++)
    {
        CHECK(shown[v] == ((v == start) ? 2 : 1));
    }
}

/* nobody stands beside himself after a cut: each vampire has one place in the air, over the post where he lands */
static void check_vampires(void)
{
    int post[VAMPIRES][2], i, k;

    for (i = 0; i < VAMPIRES; i++)
    {
        char line[40];
        const char *at;
        int x, y, z, turn;

        snprintf(line, sizeof(line), "position wallcr#%d", i + 1);
        CHECK((count_of(line) == 1) && ((at = strstr(trace, line)) != NULL) && (sscanf(at + strlen(line), "%d %d %d", &x, &y, &z) == 3));
        snprintf(line, sizeof(line), "rotation wallcr#%d 0 0 ", i + 1);
        CHECK((count_of(line) == 1) && (sscanf(strstr(trace, line) + strlen(line), "%d", &turn) == 1));
        CHECK(z > -1500);           /* the floor is at -2872 */

        post[i][0] = x;
        post[i][1] = y;

        for (k = 0; k < i; k++)
        {
            CHECK(hypot(post[k][0] - x, post[k][1] - y) > 600);
        }
    }
}

static void test_scene(void)
{
    static const int save_at[] = { 1, 200, 500, 800, 1300, 1400, 1800, 2130 };
    int left, i, k;

    views = open_pipes = 1;

    for (left = -1; left < CATHEDRAL_WEBS; left++)
    {
        start("the valve starts the scene, and the rooms of the Cathedral show which pipes have a web");

        for (i = 0; i < CATHEDRAL_WEBS; i++)
        {
            hall[i / 2].savedID = SAVED_ID_EVENT_SMALL_VARS;
            hall[i / 2].eventVariables[i & 1] = (left < 0) || ((i != left) && (i % 4 != 3) && (i < left));      /* all, or those before the first one that is left */
        }

        scene_starts();
        scene_runs(SCENE_FRAMES);

        /* the organ sounds at once when no web is left */
        CHECK((count_of("camera campath") == CUTS + (left < 0)) && ((height(PIPE_GROUP) > 0) == (left < 0)));
        cut_count = CUTS;

        scenario = "no camera moves longer than its picture shows, or stands for long";

        for (i = 0; i < cut_count; i++)
        {
            const int end = (i + 1 < cut_count) ? cuts[i + 1].at : frame_of("camera restore", 0);
            const int moves_for = path_frames(cuts[i].path[0]), lasts = end - cuts[i].at;

            /* on the bridge and on the blade it moves at the cut already. The views are the test's own */
            if ((i != ON_BRIDGE) && (i != ON_BLADE) && ((i < FIRST_VIEW) || (i == cut_count - 1)))
            {
                const Spline *path = cuts[i].path[0];

                CHECK(is_still(&path->key[0].dd) && is_still(&path->key[path->numkeys - 1].ds));
            }

            CHECK((moves_for <= lasts + 2) && (moves_for >= lasts - 40) && (path_frames(cuts[i].path[1]) <= moves_for));
        }

        check_views(FIRST_VIEW);
    }

    scenario = "the line comes one time, and the fight begins after it";
    check_vampires();
    scene_runs(LIFE);
    CHECK((count_of("voice 475\n") == 1) && (count_of("camera campath") == CUTS) && (count_of("camera restore\n") == 1));
    CHECK((frame_of("post raziel 4000e 1", 0) < frame_of("voice 475", 0)) && (frame_of("post raziel 4000e 0", 0) == frame_of("camera restore", 0)));
    CHECK((frame_of("broadcast 10 4000e 0", 0) == frame_of("camera restore", 0)) && (gameTrackerX.gameFlags == 0));
    CHECK(heard("camera rotation 179\n") && heard("sound 7671 0 stop\n"));        /* from behind him, and without the scene's wind */

    scenario = "the round door sinks in the scene, and the pipes and the wind go on after it";
    CHECK((height(DOOR_GROUP) == DOOR_DROP) && (*variable(PEAK_UNIT, 4, 0) == 1) && heard(LOCKS));
    CHECK((sounds_of(0) == CHOKED_NOTES) && (sounds_of(3) == CHOKED_NOTES) && !hidden(DUST_PROP) && blows(room_marker(2 + PIPES + CATHEDRAL_WEBS)));

    scenario = "the valve in the niche starts nothing more";
    trace[0] = 0;
    turned = 1;
    run(50);
    turned = 0;
    CHECK(!heard("camera"));

    for (i = 0; i < COUNT(save_at); i++)
    {
        start("a save in the scene");
        memset(hall, 0, sizeof(hall));
        scene_starts();
        scene_runs(save_at[i]);
        save_and_load();
        run(100);
        CHECK((height(DOOR_GROUP) == DOOR_DROP) && (*variable(PEAK_UNIT, 4, 0) == 1) && (gameTrackerX.gameFlags == 0));
        CHECK(!heard("camera") && !heard("voice") && heard(LOCKS));

        for (k = 0; k < VAMPIRES; k++)      /* he stands on the floor, and can fight */
        {
            char line[40];
            const char *at;
            int z;

            snprintf(line, sizeof(line), "position wallcr#%d", k + 1);
            CHECK((count_of(line) == 1) && ((at = strstr(trace, line)) != NULL) && (sscanf(at + strlen(line), "%*d %*d %d", &z) == 1) && (z == -2872));
            snprintf(line, sizeof(line), "post wallcr#%d 4000e 0", k + 1);
            CHECK(frame_of(line, 0) > 0);
        }

        CHECK((sounds_of(1) == CHOKED_NOTES) && !hidden(DUST_PROP + 1));
    }

    start("without the views the scene goes from the half circle to the fight");
    views = 0;
    start(scenario);
    scene_starts();
    scene_runs(SCENE_FRAMES);
    CHECK((count_of("camera campath") == CUTS - PIPE_ROOMS - 1) && (count_of("camera restore\n") == 1) && (gameTrackerX.gameFlags == 0));
    CHECK(frame_of("camera restore", 0) - cuts[ALL_FOUR].at < 200);       /* no camera waits for the views */
    open_pipes = 0;
}

/* --- what the room loads --- */

#undef find_intro
#undef find_event

static void test_objects(void)
{
    static const char *const name[] = { "dust", "updraft", "valve", "wallcr", "web" };
    Drm *d = &level[CATHY56];
    int i, k;

    scenario = "the room loads its objects, and the vampires can stay dead in a save";
    CHECK(make_way() == NULL);

    for (i = 0; i < COUNT(name); i++)
    {
        CHECK(has_object(d, name[i]));
    }

    for (i = 0; i < 4; i++)
    {
        CHECK(g32(d, find_intro(d, "wallcr", i + 1) + I_ID) <= 6655);
    }

    CHECK(has_object(&level[CATHY55], "sphincb") && !has_object(&level[CATHY63], "wallcr"));

    scenario = "no fire, no torch, and one valve, in the niche";
    CHECK(!has_object(d, "blaze") && !has_object(d, "hndtrch"));

    for (i = 0; i < g32(d, T(d) + T_NUMINTROS); i++)
    {
        const long it = ptr(d, T(d) + T_INTROS) + i * INTRO_SIZE;

        CHECK((strcmp((char *)d->body + it, "valve") != 0) || (g32(d, it + I_ID) == NICHE_VALVE_ID));
        CHECK((strcmp((char *)d->body + it, "blaze") != 0) && (strcmp((char *)d->body + it, "hndtrch") != 0));
    }

    scenario = "no two objects of the room have one UniqueID";

    for (i = 0; i < g32(d, T(d) + T_NUMINTROS); i++)
    {
        for (k = 0; k < i; k++)
        {
            CHECK(g32(d, ptr(d, T(d) + T_INTROS) + i * INTRO_SIZE + I_ID) != g32(d, ptr(d, T(d) + T_INTROS) + k * INTRO_SIZE + I_ID));
        }
    }

    scenario = "each camera path has the flag of the disc's";

    for (i = 1; i <= 2; i++)
    {
        CHECK(g32(d, find_intro(d, "campath", i) + I_FLAGS) == 0x10000);
    }

    scenario = "the wind blows 10000 high, from the floor of the pit";

    for (i = 1; i <= 3; i++)
    {
        long it = find_intro(d, "updraft", i), data = ptr(d, it + I_DATA);

        CHECK((data != 0) && (g16(d, data) == 19) && (g32(d, data + 4) == 4) && (g16(d, it + I_PLACE + 4) == -7992));
    }

    scenario = "the room's bank has the steam, the wind and the stone";
    CHECK(named && bank_has(&sounds[CATHY56], STEAM_SFX) && bank_has(&sounds[CATHY56], WIND_SFX) && bank_has(&sounds[CATHY56], STONE_SFX) && bank_has(&sounds[CATHY56], WEB_BURNS_SFX) && (g32(d, L_SOUNDS) == 20));

    scenario = "the first wind has the disc's volume, the soft one is softer, and he hears that of the scene everywhere";

    for (i = 0; i < 2; i++)
    {
        const long first = sound_record(d, 15, i), soft = sound_record(d, 18, i), scene = sound_record(d, 19, i);

        CHECK((d->body[first + offsetof(ObjectEventSound, maxVolume)] == DISC_VOLUME) && (d->body[soft + offsetof(ObjectEventSound, maxVolume)] == 40));
        CHECK((g16(d, soft + offsetof(ObjectEventSound, minVolDistance)) == 12000) && (d->body[scene + offsetof(ObjectEventSound, maxVolume)] == 53));
        CHECK(g16(d, scene + offsetof(ObjectEventSound, minVolDistance)) == 0);
    }

    scenario = "the bridge has its scene, and the wind of the Cathedral's courtyard";
    CHECK((find_event(&level[TREAT14], 1) != 0) && bank_has(&sounds[TREAT14], COURTYARD_SFX) && (g32(&level[TREAT14], L_SOUNDS) == 1));
}

/* --- rooms that are not as expected --- */

static void no_retreat(void) { p32(&level[TREAT14], L_MUSIC, 0); }
static void other_arch(void) { move_corner(CATHY56, ARCH, 9000); }
static void less_pipe(void) { move_corner(CATHY56, PIPE_ALL, 9000); }
static void other_layer(void) { move_corner(CATHY56, DOOR, 9000); }
static void other_wall(void) { move_corner(CATHY55, WALL, 9000); }
static void no_end(void) { other_number(CATHY63, 102); }
static void no_meeting(void) { p16(&level[CATHY55], find_event(&level[CATHY55], 3), 9); }
static void no_seal(void) { rename_object(APRIL_CATHY55, "sphincb", 1); }
static void no_vampire(void) { rename_object(CATHY38, "wallcr", 2); }
static void no_steam(void) { p32(&level[CATHY38], ptr(&level[CATHY38], L_SOUND_LIST) + SFXMKR_ID, 1); }
static void no_wind(void) { p32(&level[CATHY1], ptr(&level[CATHY1], L_SOUND_LIST) + SFXMKR_ID, 1); }
static void no_pit_wind(void) { p32(&level[CATHY36], ptr(&level[CATHY36], L_SOUND_LIST) + SFXMKR_ID, 1); }
static void no_picture(void) { memcpy(entry_at(&level[CATHY63], 12), entry_at(&level[CATHY63], 11), ENTRY_SIZE); }     /* nobody shows one of the table's */

static void no_brick(void) { memcpy(entry_at(&level[CATHY8], 1), entry_at(&level[CATHY8], 0), ENTRY_SIZE); }

static void no_web_wave(void) { sounds[APRIL_CATHY8].smf[0x10] = 1; }

static void test_refusals(void)
{
    static const Spoiled row[] =
    {
        { "without the way to the Retreat", no_retreat, "the way to Kain's Retreat" }, { "another picture", no_picture, "textures" }, { "another nave", no_brick, "textures" },
        { "another arch", other_arch, "arch" }, { "another pipe", less_pipe, "pipes" }, { "another door", other_layer, "round door" },
        { "another wall behind Zephon", other_wall, "wall behind Zephon" }, { "April's tunnel without its lower end", no_end, "cathy63" },
        { "a Zephon without his scene", no_meeting, "cathy55" }, { "no living door", no_seal, "sphincb" }, { "no vampire", no_vampire, "cathy38" },
        { "no steam", no_steam, "sounds" }, { "no sound of a web", no_web_wave, "sounds" }, { "no wind for the pit", no_pit_wind, "sounds" }, { "no wind for the bridge", no_wind, "the scene on the bridge" }
    };

    check_spoiled(row, COUNT(row));
}

int main(void)
{
    test_ways();
    test_groups();
    test_blocks();
    test_pictures();
    test_walls();
    CHECK(make_way() == NULL);
    test_saves();
    test_wind();
    test_organ();
    test_nest();
    test_scene();
    test_objects();
    test_refusals();
    free_units();
    free_rooms();
    printf("PASS pinnacle\n");

    return 0;
}
