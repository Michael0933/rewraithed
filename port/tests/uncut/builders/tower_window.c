/* uncut_tower_window.c: the window between the outside of the Water Glyph's tower and its shaft, and the
 * pipe without its gate. The rooms are the test's own. Only the places that the builder looks for are the
 * game's. The file is included, for its tables of pictures and of the shaft's edge. */
#include "../../../src/uncut/uncut_tower_window.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"

#define FILES           ROOMS
#include "../common/way_rooms.h"

#define PANEL(z)        { UPRIGHT(-902, 150, -812, -420, z, (z) + 631), 0, NULL }
#define ROW(y)          FLOOR(-1000, y, 4000), FLOOR(-1200, y, 4000), FLOOR(-1400, y, 4000), FLOOR(-1600, y, 4000)
#define LOW             { -700, 0, 4500 }, { -700, 50, 4500 }

/* a floor, the panel, and a doorway that stays */
enum { PANEL_PIECE = 1 };
static const Piece4 outside_piece[] = { FLOOR(0, 0, 0), PANEL(5713), FLOOR(500, 0, 0), { UPRIGHT(3000, 0, 3000, 900, 0, 900), 1, "tower2,2" } };

/* The edge of the shaft: make_rooms gives each piece two corners of the builder's table. The first three pieces
 * have all corners on the window's side, and so does half of LEDGE. The last drawn piece is over the edge. */
enum { EDGE_PIECES = 10, LEDGE = PANEL_PIECE + 1 + EDGE_PIECES, TILE_PIECES = 17, UPPER = LEDGE + 1 + TILE_PIECES, NEAR_EDGE = 3 };
#define NEAR_PIECE      { { { 0 }, { 0 }, LOW }, 0, NULL }
#define FAR_PIECE       { { { 0 }, { 0 }, { 700, 0, 4500 }, { 700, 50, 4500 } }, 0, NULL }
static Piece4 shaft_piece[] =
{
    FLOOR(0, 0, 0), PANEL(5468),
    NEAR_PIECE, NEAR_PIECE, NEAR_PIECE,
    FAR_PIECE, FAR_PIECE, FAR_PIECE, FAR_PIECE, FAR_PIECE, FAR_PIECE, FAR_PIECE,
    QUAD(-1000, 900, 4200, -900, 900, 4200, -900, 1000, 4200, -1000, 1000, 3800),
    ROW(0), ROW(200), ROW(400), ROW(600), FLOOR(-1000, -200, 4000),
    QUAD(-900, 0, 5600, -800, 0, 5600, -800, 100, 5600, -900, 100, 5600),
    { UPRIGHT(0, 2000, 900, 2000, 0, 900), 2, "tower5,3" }
};

/* a floor, the gate of the spectral realm (16 pieces) and that of the material one (8) */
enum { SPECTRAL_GATE = 1, MATERIAL_GATE = 17, GATE_END = 25 };
#define GATE_ROW(x, y)  FLOOR(x, y, 0), FLOOR((x) + 200, y, 0), FLOOR((x) + 400, y, 0), FLOOR((x) + 600, y, 0)
static const Piece4 pipe_piece[] =
{
    FLOOR(0, 5000, 0), GATE_ROW(0, 0), GATE_ROW(0, 200), GATE_ROW(0, 400), GATE_ROW(0, 600), GATE_ROW(0, 1000), GATE_ROW(0, 1200),
    { UPRIGHT(3000, 0, 3000, 900, 0, 900), 2, "tower1,1" }
};
static const SmallObject pipe_object[] = { { "soul", 1, 3657, { 1, 2, 3 }, 0 }, { "frcgate", 0, 3656, { 14, -4524, -7678 }, 0 } };
static const Piece4 floors[] = { FLOOR(0, 0, 0), FLOOR(200, 0, 0), FLOOR(400, 0, 0), FLOOR(600, 0, 0), FLOOR(800, 0, 0), FLOOR(1000, 0, 0) };

static const SmallRoom plan[FILES] =
{
    [TOWER1] = { "tower1", 0, outside_piece, COUNT(outside_piece), NULL, 0, 0, 0 },
    [TOWER2] = { "tower2", 0, pipe_piece, COUNT(pipe_piece), pipe_object, COUNT(pipe_object), 2, 1 },
    [TOWER3] = { "tower3", 0, shaft_piece, COUNT(shaft_piece), NULL, 0, 0, 0 },
    [TOWER4] = { "tower4", 0, floors, 1, NULL, 0, 0, 0 },
    [TOWER5] = { "tower5", 0, floors, COUNT(floors), NULL, 0, 0, 0 },
    [TOWER6] = { "tower6", 0, floors, 1, NULL, 0, 0, 0 }
};

/* a picture of tower1, and one of tower3, that stay. One colour shows that the block has it */
static const Picture own[] = { { 0, 128, 64, 64, 0, 16, 240, 0 }, { 32, 128, 64, 64, 0, 32, 240, 0 } };
enum { OUTSIDE_COLOUR = 901, SHAFT_COLOUR };

static void paint_own(int file, int piece, const Picture *p, int colour)
{
    put_picture(entry_at(&level[file], piece), p, p->h);
    ((unsigned short *)(room[file].image + CRM_HEADER))[p->clutY * BLOCK_W + p->clutX] = (unsigned short)colour;
}

static void make_rooms(void)
{
    int i;

    for (i = 0; i < COUNT(edge); i++)
    {
        memcpy(shaft_piece[PANEL_PIECE + 1 + i / 2].at[i % 2], edge[i].at, sizeof(edge[i].at));
    }

    empty_rooms(&tower_window_route);

    for (i = 0; i < FILES; i++)
    {
        paint(i, 0);
    }

    for (i = 0; i < COUNT(outside_piece); i++)
    {
        paint_own(TOWER1, i, &own[0], OUTSIDE_COLOUR);
    }

    paint_own(TOWER3, UPPER, &own[1], SHAFT_COLOUR);
    give_group(TOWER2, 1, SPECTRAL_GATE, MATERIAL_GATE - SPECTRAL_GATE);
    give_group(TOWER2, 2, MATERIAL_GATE, GATE_END - MATERIAL_GATE);
}

/* 1 if the trigger and its portal fill the window. The trigger looks along x to `side` */
static int fills_window(Drm *d, int num, const char *to, const short low[3], const short high[3], int side)
{
    long portal = portal_to(d, to), face = signal_face(d, num);
    int i, k, c, good = 1;

    for (i = 0; i < 2; i++)
    {
        int at[3][3];
        double n[3];

        for (k = 0; k < 3; k++)
        {
            corner(d, face + i * FACE_SIZE, k, at[k]);

            for (c = 0; c < 3; c++)
            {
                good = good && ((at[k][c] == low[c]) || (at[k][c] == high[c]));
            }
        }

        corners_normal(at, n);
        good = good && (n[0] * side > 0) && (n[2] == 0);
    }

    for (c = 0; c < 3; c++)
    {
        good = good && (g16(d, portal + P_LOW + c * 2) == low[c]) && (g16(d, portal + P_HIGH + c * 2) == high[c]);
    }

    return good;
}

static void test_window(void)
{
    static const short low[3] = { -902, -420, 5713 }, high[3] = { -812, 150, 6344 }, low_inside[3] = { -902, -420, 5468 }, high_inside[3] = { -812, 150, 6099 };
    Drm *d = &level[TOWER1], *shaft = &level[TOWER3];
    int i;

    scenario = "the panel is gone on both sides, and the window leads through";
    make_rooms();
    CHECK((faces_in(d, low, high) == 2) && (faces_in(shaft, low_inside, high_inside) == 2));
    CHECK((change_rooms(level, room, NULL) == NULL) && !d->bad && !shaft->bad);
    CHECK((faces_in(d, low, high) == 0) && (faces_in(shaft, low_inside, high_inside) == 0));
    CHECK(leads(d, 3, "tower3,4") && leads(shaft, 4, "tower1,3") && leads(d, 1, "tower2,2") && leads(shaft, 2, "tower5,3"));

    scenario = "each doorway fills the window, and looks into its own room";
    CHECK(fills_window(d, 3, "tower3", low, high, -1) && fills_window(shaft, 4, "tower1", low_inside, high_inside, 1));

    scenario = "the edge of the shaft goes out, and nothing else moves";
    CHECK(COUNT(edge) == EDGE_PIECES * 2);
    CHECK(is_at(shaft, (PANEL_PIECE + 1) * 4, low_inside[0], high_inside[1], low_inside[2]));      /* the first one meets the window */
    CHECK(is_at(shaft, (PANEL_PIECE + 1) * 4 + 2, -700, 0, 4500) && is_at(shaft, UPPER * 4, -900, 0, 5600));

    for (i = 0; i < COUNT(edge); i++)       /* each corner is farther from the axis, by 7 to 38 */
    {
        const short *old = edge[i].at;
        long at = ptr(shaft, T(shaft) + T_VERTICES) + ((PANEL_PIECE + 1 + i / 2) * 4 + i % 2) * VERTEX_SIZE;
        int x = g16(shaft, at), y = g16(shaft, at + 2), dx = x - old[0], dy = y - old[1];

        CHECK((g16(shaft, at + 4) == old[2]) && (dx * old[0] + dy * old[1] > 0) && (dx * dx + dy * dy >= 7 * 7) && (dx * dx + dy * dy <= 38 * 38));
    }

    scenario = "only the tiles under the window sort nearer";

    for (i = 0; i < COUNT(shaft_piece) - 1; i++)
    {
        int near = (i >= LEDGE - EDGE_PIECES) && (i < UPPER) && ((i < LEDGE - EDGE_PIECES + NEAR_EDGE) || (i >= LEDGE));
        int half;

        for (half = 0; (half < 2) && (i != PANEL_PIECE); half++)
        {
            long face = ptr(shaft, T(shaft) + T_FACES) + (i * 2 + half) * FACE_SIZE;

            CHECK(push_of(shaft, face) == ((near && ((i != LEDGE) || (half == 0))) ? -32 : 0));
        }
    }
}

static void test_gate(void)
{
    Drm *d = &level[TOWER2];
    long pointers, marker;
    short old[32], now[32];
    int words, i;

    scenario = "the pipe has no gate, and a saved game still finds its groups";
    make_rooms();
    pointers = d->count;
    words = words_of(d, 1, E_ACTIONS, 0, old, COUNT(old));
    CHECK((group_faces(d, 1) == 32) && (group_faces(d, 2) == 16));
    CHECK((change_rooms(level, room, NULL) == NULL) && !d->bad);
    CHECK((group_faces(d, 1) == 0) && (group_faces(d, 2) == 0) && (group_faces(d, 0) == 2) && (g32(d, T(d) + T_NUMTREES) == 4));

    scenario = "a marker with a number of its own is in the gate's place";
    marker = find_intro(d, "marker", 0);
    CHECK((marker != 0) && (find_intro(d, "frcgate", 0) == 0) && (g32(d, marker + 0x14) == 7549) && (g16(d, marker + 0x22) == -4524));
    CHECK((marker == find_intro(d, "soul", 1) + INTRO_SIZE) && (g32(d, find_intro(d, "soul", 1) + 0x14) == 3657));

    scenario = "the pipe's script and doorway stay";
    CHECK((words > 0) && (words_of(d, 1, E_ACTIONS, 0, now, COUNT(now)) == words) && (d->count == pointers));

    for (i = 0; i < words; i++)
    {
        CHECK(now[i] == old[i]);
    }

    CHECK(leads(d, 2, "tower1,1"));
}

static void test_objects(void)
{
    static const char *const names[] = { "human", "knife", "stick", "wrshp" };
    int i;

    scenario = "the worshippers can stand at the tower at night";

    for (i = 0; i < COUNT(names); i++)
    {
        CHECK(has_object(&level[TOWER1], names[i]) && !has_object(&level[TOWER3], names[i]));
    }
}

static void test_pictures(void)
{
    int i;

    test_blocks();

    scenario = "the rooms beside one whose pictures move get them too";

    for (i = 0; i < COUNT(moves); i++)
    {
        static const int beside_shaft[] = { TOWER1, TOWER3, TOWER4, TOWER5 }, beside_tower5[] = { TOWER3, TOWER5, TOWER6 };
        int in_shaft = (moves[i].of == (1 << TOWER3)), k;

        CHECK(in_shaft || (moves[i].of == (1 << TOWER5)));

        for (k = 0; k < (in_shaft ? COUNT(beside_shaft) : COUNT(beside_tower5)); k++)
        {
            CHECK(moves[i].rooms & (1 << (in_shaft ? beside_shaft[k] : beside_tower5[k])));
        }
    }

    scenario = "the two rooms at the window show each other's other pictures";

    for (i = 0; i < 2; i++)
    {
        const unsigned short *block = (const unsigned short *)(room[i ? TOWER3 : TOWER1].image + CRM_HEADER);

        CHECK((block[own[0].clutY * BLOCK_W + own[0].clutX] == OUTSIDE_COLOUR) && (block[own[1].clutY * BLOCK_W + own[1].clutX] == SHAFT_COLOUR));
    }
}

static void test_files(void)
{
    static const int parts[FILES] =
    {
        [TOWER1] = NEW_LEVEL | NEW_BLOCK, [TOWER2] = NEW_LEVEL, [TOWER3] = NEW_LEVEL | NEW_BLOCK, [TOWER4] = NEW_BLOCK,
        [TOWER5] = NEW_LEVEL | NEW_BLOCK, [TOWER6] = NEW_BLOCK
    };
    int i;

    scenario = "the game gets each room and block that changes";
    CHECK(tower_window_route.files == FILES);

    for (i = 0; i < FILES; i++)
    {
        CHECK((strcmp(tower_window_route.file[i].name, plan[i].name) == 0) && (tower_window_route.file[i].parts == parts[i]));
    }
}

/* --- rooms that are not as expected --- */

static void no_panel(void) { move_corner(TOWER1, PANEL_PIECE, -1000); }
static void no_panel_inside(void) { move_corner(TOWER3, PANEL_PIECE, -1000); }
static void other_edge(void) { move_corner(TOWER3, LEDGE - 1, 800); }
static void less_tiles(void) { move_corner(TOWER3, LEDGE + 1, 0); }
static void no_gate(void) { p16(&level[TOWER2], find_tree(&level[TOWER2], 2) + TREE_ID, 9); }
static void no_spectral_gate(void) { p16(&level[TOWER2], find_tree(&level[TOWER2], 1) + TREE_ID, 9); }
static void no_gate_object(void) { rename_object(TOWER2, "frcgate", 0); }
static void one_picture_less(void) { memcpy(entry_at(&level[TOWER5], 4), entry_at(&level[TOWER5], 0), ENTRY_SIZE); }
static void odd_end(void) { p32(&level[TOWER1], T(&level[TOWER1]) + T_TEXEND, level[TOWER1].size + 64); }

static void test_refusals(void)
{
    static const struct { const char *name; void (*spoil)(void); const char *why; } row[] =
    {
        { "a tower1 without the panel", no_panel, "window of tower1" }, { "a tower3 without the panel", no_panel_inside, "shaft in tower3" },
        { "a shaft with another edge", other_edge, "shaft in tower3" }, { "a shaft with other tiles", less_tiles, "shaft in tower3" },
        { "a pipe without the gate", no_gate, "gate of tower2" }, { "a gate without its spectral form", no_spectral_gate, "gate of tower2" },
        { "a pipe without the gate's object", no_gate_object, "gate of tower2" }, { "a tower5 without one of its pictures", one_picture_less, "pictures" },
        { "a room whose list of pictures ends at an odd place", odd_end, "pictures" }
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
    test_window();
    test_gate();
    test_objects();
    test_pictures();
    test_files();
    test_refusals();
    free_rooms();
    puts("PASS tower window");

    return 0;
}
