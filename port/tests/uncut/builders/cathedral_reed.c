/* uncut_cathedral_reed.c: April's reed in the ring round the Cathedral's fans, the passage to it and the column. The rooms
 * and April's scene are the test's own. Only what the builder looks for is the game's: some places and numbers, and the
 * picture table. The game's loader then reads the built rooms, and its event code (EVENT.c) runs their script. The builder's file is
 * included, for its tables. */
#include "../../../src/uncut/uncut_cathedral_reed.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"

enum { FILES = REED_FILES };
#include "../common/way_rooms.h"
#include "../common/room_sounds.h"
#include "../common/way_checks.h"
#define level           image_level     /* a function there, and the rooms here */
#include "../common/level_image.h"
#undef level

/* --- the rooms --- */

#define ELSEWHERE(i)        FLOOR(20000 + (i) * 200, 0, 0)      /* outside each box, for a picture of the table */

/* The ring has a wall in the passage's end. Its first two corners move after a shift, and one of the floor */
enum { RING_WALL, RING_FLOOR };
static const Piece4 ring[] =
{
    { UPRIGHT(-7600, 12500, -7600, 13100, 7221, 8600), 0, NULL }, FLOOR(-10000, 11000, 6140), { UPRIGHT(-2400, 9000, -2400, 6000, 6140, 9900), 203, "cathy19,200" }
};

/* The passage, then the open column, the closed one, and pieces for the rest of the pictures */
enum { PASSAGE, BESIDE, OPENED, CLOSED = OPENED + 2, COLUMN_END = CLOSED + 1 };
static const Piece4 april_ring[] =
{
    QUAD(-7600, 12500, 7221, -5120, 12500, 6261, -5120, 13100, 6261, -7600, 13100, 7221), FLOOR(-10000, 14500, 6140),
    FLOOR(-10800, 12800, 6200), FLOOR(-10800, 12800, 9000), FLOOR(-10800, 12800, 8000),
    ELSEWHERE(0), ELSEWHERE(1), ELSEWHERE(2), ELSEWHERE(3), ELSEWHERE(4), ELSEWHERE(5), ELSEWHERE(6)
};

/* the wall of the fans' room, over and under the sill */
#define PANEL(z)            { UPRIGHT(-4620, 12400, -4680, 12790, z, (z) + 600), 0, NULL }
enum { SHUT_PANEL, UNDER_SILL };
static const Piece4 fans[] = { PANEL(6200), PANEL(5500), { UPRIGHT(-2400, 6000, -2400, 9000, 6140, 9900), 200, "cathy65,203" } };

/* April's fans have a group of their own. A piece of it is in the box, but not in the passage's first ring */
enum { FUNNEL = 1, FANS_WALL };
static const Piece4 april_fans[] =
{
    ELSEWHERE(0), QUAD(-4620, 12400, 6200, -5120, 12160, 6261, -5120, 13440, 6261, -4650, 13200, 6200), QUAD(-4620, 12400, 9000, -4680, 12790, 9000, -4680, 12790, 9600, -4620, 12400, 9600)
};

#define REED_AT             { -10900, 12700, 6100 }
#define BLOCK_AT            { -7300, 12700, 7200 }
#define PIT_AT              { -7900, 12700, 4700 }
#define CAMERA_AT(num, x)   { "campath", num, 120 + (num), { x, 100, 200 }, 1 }
static const SmallObject april_object[] =
{
    { "screed", 1, 101, REED_AT, 1 }, { "ScdoorA", 1, 102, { -10500, 13000, 7000 }, 1 }, { "scdoorb", 1, 103, { -10500, 12400, 7000 }, 1 },
    { "spldum", 1, 104, { -11100, 11500, 7500 }, 1 }, { "marker", 2, 105, PIT_AT, 0 },
    CAMERA_AT(3, 300), CAMERA_AT(4, 400), CAMERA_AT(7, 700), CAMERA_AT(8, 800), CAMERA_AT(9, 900), CAMERA_AT(10, 1000)
};
static const short reed_at[3] = REED_AT, block_at[3] = BLOCK_AT, pit_at[3] = PIT_AT;
static const SmallObject block_object[] = { { "shvsca", 1, 110, BLOCK_AT, 0 } }, old_object[] = { { "raziel", 0, 200, { 0, 0, 0 }, 0 } }, lender_object[] = { { "healthu", 1, 300, { 10, 20, 30 }, 0 } };

static const SmallRoom plan[FILES] =
{
    [CATHY65] = { "cathy65", 0, ring, COUNT(ring), old_object, 1, 1, 0 }, [CATHY19] = { "cathy19", 0, fans, COUNT(fans), old_object, 1, 0, 0 },
    [APRIL_CATHY65] = { "cathy65", 0, april_ring, COUNT(april_ring), april_object, COUNT(april_object), 2, 0 },
    [APRIL_CATHY19] = { "cathy19", 0, april_fans, COUNT(april_fans), block_object, 1, 2, 0 }, [HUBA18] = { "huba18", 0, ring, COUNT(ring), lender_object, 1, 0, 0 }
};

enum { TURNS = 8, CLOCKWISE_TO = 60, BACK_TO = 180, ENDING = 14 };

#define PLAYS_TO(o, n)      OBJ(o), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(n), SET
#define LEFT_OUT            CAMERA(ATTR_RESTOREMODE), END           /* a statement that is not for the retail room */
#define LEFT_OUT_5          LEFT_OUT, LEFT_OUT, LEFT_OUT, LEFT_OUT, LEFT_OUT

/* The ending has three blocks for the retail room. Each starts with one of the arguments. The objects are the
 * event's: the reed, the open column, a door, the closed column, the shaker and the other door */
#define ENDING_OF(shakes, changes, opens) \
    { \
        DO, LEFT_OUT_5, LEFT_OUT, LEFT_OUT, shakes, OBJ(3), ATTR(ATTR_UNHIDE), NUM(1), SET, TIMER(3), PLAYS_TO(4, 90), TIMER(110), \
        LEFT_OUT_5, changes, OBJ(1), ATTR(ATTR_UNHIDE), NUM(1), SET, LEFT_OUT, opens, PLAYS_TO(2, 80), PLAYS_TO(5, 70), TIMER(140), LEFT_OUT, DONE \
    }
#define REED_GOES           OBJ(0), ATTR(ATTR_HIDE), NUM(1), SET
#define CLOSED_GOES         OBJ(3), ATTR(ATTR_HIDE), NUM(1), SET

/* April's event 1: its first eight actions turn the reed, and the last one is the ending. The others are not for the retail room */
static void give_scripts(void)
{
    static const short other[] = { DO, LEFT_OUT, DONE }, ending_words[] = ENDING_OF(REED_GOES, CLOSED_GOES, TIMER(4));
    Drm *d = &level[APRIL_CATHY65];
    long ev = add_event(d, 1);
    int i;

    object_by_id(d, ev, 101);
    event_object(d, ev, EVENT_ID_TGROUP, 1, g32(d, L_UNIT_ID), 0);
    object_by_id(d, ev, 102);
    event_object(d, ev, EVENT_ID_TGROUP, 2, g32(d, L_UNIT_ID), 0);
    object_by_id(d, ev, 104);
    object_by_id(d, ev, 103);

    for (i = 0; i < TURNS; i++)
    {
        const short back = (i >= TURNS / 2);
        const short when[] = { IF, OBJ(0), ATTR(ATTR_CONSTRICT), ATTR(back ? ATTR_COUNTERCLOCKWISE : ATTR_CLOCKWISE), END, FRAME(0), NUM(i % 4 * 60), AND, ENDIF };
        const short turn[] = { DO, PLAYS_TO(0, (back ? BACK_TO : CLOCKWISE_TO) + i % 4), DONE };

        add_action(d, ev, when, COUNT(when), turn, COUNT(turn), NULL);
    }

    for (i = TURNS; i < ENDING; i++)
    {
        add_action(d, ev, NULL, 0, other, COUNT(other), NULL);
    }

    add_action(d, ev, NULL, 0, ending_words, COUNT(ending_words), NULL);
}

/* the room's spectral light is a tenth of its material light. April did not light the column in the spectral realm */
static void give_light(void)
{
    Drm *d = &level[CATHY65];
    long v;

    for (v = 0; v < g32(d, T(d) + T_NUMVERTICES); v++)
    {
        const int k = (int)(v % 12) + 1, light[6] = { k * 10, k * 10, k * 10, k, k, k };

        put_light(d, v, light);
    }

    for (v = OPENED * 4; v < COLUMN_END * 4; v++)
    {
        static const int light[6] = { 150, 150, 150, 0, 0, 0 };

        put_light(&level[APRIL_CATHY65], v, light);
    }
}

enum { BEND = 355 };

/* a corner of the wall in the passage, and one of the ring's floor, go down after a shift */
static void give_bends(void)
{
    static const int corner_of[2] = { RING_WALL * 4, RING_FLOOR * 4 };
    Drm *d = &level[CATHY65];
    long list = append(d, 3 * MORPH_SIZE + 2);
    int i, k;

    point_at(d, T(d) + T_MORPHDIFF, list);

    for (i = 0; i < 2; i++)
    {
        p16(d, list + i * MORPH_SIZE + 4, -BEND);
        p16(d, list + i * MORPH_SIZE + MORPH_CORNER, corner_of[i]);

        for (k = 0; k < 3; k++)
        {
            p16(d, list + i * MORPH_SIZE + 8 + k * 2, ring[corner_of[i] / 4].at[0][k]);
        }
    }

    p16(d, list + 2 * MORPH_SIZE + MORPH_CORNER, -1);
}

static void group(int file, int number, int piece, int pieces)
{
    static const int box[6];

    put_tree(&level[file], number, piece * 2, pieces * 2, box, 0, number);
}

static void make_rooms(void)
{
    Drm *april = &level[APRIL_CATHY65], *d;
    int i;

    empty_rooms(&cathedral_reed_route);
    paint(APRIL_CATHY65, 0);
    group(APRIL_CATHY65, 0, PASSAGE, OPENED);
    group(APRIL_CATHY65, 1, OPENED, CLOSED - OPENED);
    group(APRIL_CATHY65, 2, CLOSED, COLUMN_END - CLOSED);
    group(APRIL_CATHY19, 0, 0, 1);
    group(APRIL_CATHY19, 1, 0, 1);
    group(APRIL_CATHY19, 2, FUNNEL, COUNT(april_fans) - FUNNEL);

    for (i = 0; i < COUNT(april_object); i++)
    {
        if (april_object[i].path)
        {
            p16(april, ptr(april, intro_path(april, april_object[i].name, april_object[i].num)), 240);      /* the frames to its other end */
        }
    }

    /* the doors of the column only turn */
    cut_pointer(april, ptr(april, find_intro(april, "ScdoorA", 1) + I_PATH));
    cut_pointer(april, ptr(april, find_intro(april, "scdoorb", 1) + I_PATH));

    give_scripts();
    give_light();
    give_bends();
    give_loaded_signal(CATHY65);
    add_event(&level[CATHY19], 1);

    /* the pipes' builder has put walls after the faces of the signals */
    for (i = CATHY65; i <= CATHY19; i++)
    {
        d = &level[i];
        grow_terrain(d, 0, 1, 0);
        memcpy(d->body + ptr(d, T(d) + T_FACES) + (g32(d, T(d) + T_NUMFACES) - 1) * FACE_SIZE, d->body + ptr(d, T(d) + T_FACES), FACE_SIZE);
    }
}

/* --- the passage --- */

/* how many faces of the terrain group `id` are on the piece */
static int shown(Drm *d, int id, const Piece4 *piece)
{
    long tree = find_tree(d, id), leaf = ptr(d, tree + TREE_LEAVES);
    int found = 0, i, c, k, at[3];

    for (; leaf < ptr(d, tree + TREE_LEAVES_END); leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(d, leaf + LEAF_COUNT); i++)
        {
            int on = 1;

            for (c = 0; c < 3; c++)
            {
                int is = 0;

                corner(d, ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE, c, at);

                for (k = 0; k < 4; k++)
                {
                    is |= (at[0] == piece->at[k][0]) && (at[1] == piece->at[k][1]) && (at[2] == piece->at[k][2]);
                }

                on &= is;
            }

            found += on;
        }
    }

    return found;
}

/* 1 if the trigger's faces look along x to `side`: he passes against that */
static int looks(Drm *d, int num, int side)
{
    int at[3][3], k;
    double n[3];

    for (k = 0; k < 3; k++)
    {
        corner(d, signal_face(d, num), k, at[k]);
    }

    corners_normal(at, n);

    return (n[0] * side > 0) && (n[1] == 0) && (n[2] == 0) && (at[0][0] == -5120);
}

static void test_passage(void)
{
    Drm *d = &level[CATHY65], *there = &level[CATHY19];
    long bends, leaf;
    int i, r;

    scenario = "April's passage is in the place of the wall, and what is beside it stays";
    CHECK(make_way() == NULL);
    CHECK((shown(d, 0, &ring[RING_WALL]) == 0) && (shown(d, 0, &april_ring[PASSAGE]) == 2) && (shown(d, 0, &ring[RING_FLOOR]) == 2) && (shown(d, 0, &april_ring[BESIDE]) == 0));

    scenario = "the wall of the fans' room is open over the sill, and only the funnel is April's";
    CHECK((shown(there, 0, &fans[SHUT_PANEL]) == 0) && (shown(there, 0, &fans[UNDER_SILL]) == 2));
    CHECK((shown(there, 0, &april_fans[FUNNEL]) == 2) && (shown(there, 0, &april_fans[FANS_WALL]) == 0));

    scenario = "a doorway is between the two, and he passes it both ways";
    CHECK(leads(d, 205, "cathy19,202") && leads(there, 202, "cathy65,205") && looks(d, 205, -1) && looks(there, 202, 1));

    scenario = "the older doorway still works, with all signals in one leaf at the end of the list";
    CHECK(leads(d, 203, "cathy19,200") && leads(there, 200, "cathy65,203"));

    for (r = CATHY65; r <= CATHY19; r++)
    {
        int named = 0;

        d = &level[r];
        leaf = signal_leaf(d);
        CHECK(g16(d, leaf + LEAF_COUNT) == 4);

        for (i = 0; i < 4; i++)
        {
            CHECK(g16(d, ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE + F_FLAGS) & 0x40);
        }

        for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
        {
            long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

            named += (g16(d, face + F_FLAGS) & 0x40) && (g16(d, face + F_ENTRY) != -1);
        }

        CHECK(named == 4);                      /* the faces at the old place have no signal */
    }

    scenario = "the passage stays in its place after a shift, and the rest of the ring moves as before";
    d = &level[CATHY65];
    bends = ptr(d, T(d) + T_MORPHDIFF);
    CHECK((g16(d, bends + 4) == 0) && (g16(d, bends + MORPH_SIZE + 4) == -BEND));
}

/* --- the column --- */

static void test_column(void)
{
    Drm *d = &level[CATHY65];
    int id, k;

    scenario = "the closed column and the open one are groups of their own, after the retail room's";
    CHECK(make_way() == NULL);
    CHECK((g32(d, T(d) + T_NUMTREES) == 5) && (g16(d, find_tree(d, 1) + TREE_FLAGS) == 0) && (find_tree(d, -1) == ptr(d, T(d) + T_TREES) + 4 * TREE_SIZE));
    CHECK((shown(d, 2, &april_ring[CLOSED]) == 2) && (shown(d, 3, &april_ring[OPENED]) == 2) && (shown(d, 3, &april_ring[OPENED + 1]) == 2));

    for (id = 2; id <= 3; id++)
    {
        long tree = find_tree(d, id), leaf = ptr(d, tree + TREE_LEAVES);

        scenario = "nobody sees the column before the script shows it, and it stops nobody";
        CHECK((tree == ptr(d, T(d) + T_TREES) + id * TREE_SIZE) && (g16(d, tree + TREE_FLAGS) == 3));

        scenario = "its spectral light follows its material light as the room's does";

        for (k = 0; k < 6; k++)
        {
            int light[6];

            get_light(d, g16(d, ptr(d, leaf + LEAF_FACES) + k / 3 * FACE_SIZE + k % 3 * 2) & 0xFFFF, light);
            CHECK((light[0] == 150) && (abs(light[3] - 15) <= 1) && (light[3] == light[4]) && (light[4] == light[5]));
        }
    }

    scenario = "the closed one has the shaking path";
    CHECK(g32(d, find_tree(d, 2) + TREE_MOVER) == g32(d, find_intro(d, "spldum", 1) + I_ID));
}

/* --- the script, in the game's event code --- */

enum { RING_UNIT, FANS_UNIT, UNIT_COUNT };
enum { REED_PROP, DOOR_A_PROP, DOOR_B_PROP, SHAKER_PROP, BLOCK_PROP, UPGRADE_PROP, INSTANCES };

static int added;

static int build(char *report, size_t size) { (void)report; (void)size; return 0; }
static void make_images(void) { }

#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

static int voice_length(int number) { (void)number; return 0; }

static short *is_open(void) { return &find_event(RING_UNIT, 9)->eventVariables[0]; }
static short *has_looked(void) { return &find_event(RING_UNIT, 9)->eventVariables[1]; }
static int hidden(int prop) { return (props[prop].flags & 0x800) != 0; }

/* 0: no column, 1: the closed one, 2: the open one, -1: both, or a half state */
static int column(void)
{
    const BSPTree *tree = levels[RING_UNIT]->terrain->BSPTreeArray;
    const int closed = tree[2].flags & 3, open = tree[3].flags & 3;

    return ((closed % 3 != 0) || (open % 3 != 0) || ((closed == 0) && (open == 0))) ? -1 : (closed == 0) ? 1 : (open == 0) ? 2 : 0;
}

static void put(Instance *instance, int x, int y, int z)
{
    instance->position.x = (short)x;
    instance->position.y = (short)y;
    instance->position.z = (short)z;
}

/* the block `under` the place, and a little beside it */
static void put_block(const short at[3], int under) { put(&props[BLOCK_PROP], at[0] - 1, at[1] - 1, at[2] - under); }

/* All is ready for the ending: the reed stands across the passage, the fans run and the block is in the pit. He has seen the reed before */
static void start(const char *name)
{
    static const Prop prop[INSTANCES] = { { RING_UNIT, 7500 }, { RING_UNIT, 7501 }, { RING_UNIT, 7502 }, { RING_UNIT, 7503 }, { RING_UNIT, 7504 }, { RING_UNIT, 6453 } };
    int u;

    CHECK(make_way() == NULL);
    scenario = name;

    for (u = 0; u < UNIT_COUNT; u++)
    {
        load_built(u, (u == RING_UNIT) ? CATHY65 : CATHY19);
    }

    start_units(prop);
    put(&props[REED_PROP], reed_at[0], reed_at[1], reed_at[2]);
    put_block(pit_at, 40);
    put(&raziel, -10800, 13300, 6140);
    *has_looked() = 1;
    find_event(FANS_UNIT, 1)->eventVariables[4] = 1;
    spline_frame = 60;
}

static void slow_fans(void) { find_event(FANS_UNIT, 1)->eventVariables[4] = 0; }
static void block_up(void) { put_block(block_at, 0); }
static void reed_first(void) { spline_frame = 0; }
static void reed_far(void) { spline_frame = 180; }
static void he_is_at_the_fans(void) { raziel.currentStreamUnitID = levels[FANS_UNIT]->streamUnitID; }

static void test_ending(void)
{
    static const struct { const char *name; void (*change)(void); } missing[] =
    {
        { "the fans do not have their full speed", slow_fans }, { "the block is still in the passage", block_up }, { "nobody has turned the reed", reed_first },
        { "the reed stands the other way across", reed_far }, { "the fans get their speed last, and he is still in their room", he_is_at_the_fans }
    };
    int i;

    for (i = 0; i < COUNT(missing); i++)
    {
        start(missing[i].name);
        missing[i].change();
        room_loads(RING_UNIT);
        run(300);
        CHECK((*is_open() == 0) && (column() == 0) && !hidden(REED_PROP) && hidden(DOOR_A_PROP) && hidden(DOOR_B_PROP) && hidden(UPGRADE_PROP) && (trace[0] == 0) && (gameTrackerX.gameFlags == 0));
    }

    scenario = "he comes from the fans, and the column opens";
    raziel.currentStreamUnitID = levels[RING_UNIT]->streamUnitID;
    run(1);
    CHECK((*is_open() == 1) && (trace[0] != 0));

    start("with all of them the column opens");
    run(1);
    CHECK(*is_open() == 1);                     /* first: a save in the middle has the open column */
    run(20);
    CHECK((column() == 1) && hidden(REED_PROP) && hidden(UPGRADE_PROP));
    run(500);
    CHECK((column() == 2) && !hidden(UPGRADE_PROP) && !hidden(DOOR_A_PROP) && !hidden(DOOR_B_PROP) && (gameTrackerX.gameFlags == 0));
    expect("post raziel 4000e 1\n"
           "post raziel 40014 0\n"
           "camera campath#3 campath#4\n"
           "position raziel -12900 12786 6142\n"
           "rotation raziel 0 0 1024\n"
           "wait 3\n"
           "play spldum#1 to 90\n"
           "wait 110\n"
           "camera campath#5 campath#6\n"
           "wait 4\n"
           "play ScdoorA#1 to 80\n"
           "play scdoorb#1 to 70\n"
           "wait 140\n"
           "focus raziel\n"
           "camera restore\n"
           "wait 5\n"
           "post raziel 40010 0\n"
           "post raziel 4000e 0\n");

    scenario = "and nothing happens a second time";
    run(300);
    CHECK((column() == 2) && (trace[0] == 0));

    start("an open column is open after a load, without a scene");
    *is_open() = 1;
    *has_looked() = 0;
    room_loads(RING_UNIT);
    run(1);
    CHECK((column() == 2) && hidden(REED_PROP) && !hidden(DOOR_A_PROP) && !hidden(DOOR_B_PROP) && !hidden(UPGRADE_PROP));
    run(300);
    CHECK(gameTrackerX.gameFlags == 0);
    expect("spline ScdoorA#1 frame 120\n"
           "spline scdoorb#1 frame 120\n");
}

/* The game does this when he takes the upgrade. A room that loads again does not have it then */
static void take_upgrade(void)
{
    EVENT_RemoveInstanceFromInstanceList(&props[UPGRADE_PROP]);
    props[BLOCK_PROP].next = NULL;
}

static void test_taken(void)
{
    start("an old save has the upgrade already, and the ending lets him go all the same");
    take_upgrade();
    run(600);
    CHECK((*is_open() == 1) && (column() == 2) && (gameTrackerX.gameFlags == 0));

    start("he took it, and the column is open when he comes back");
    take_upgrade();
    *is_open() = 1;
    room_loads(RING_UNIT);
    run(300);
    CHECK((column() == 2) && hidden(REED_PROP) && !hidden(DOOR_B_PROP) && (gameTrackerX.gameFlags == 0));
}

static void test_look(void)
{
    start("he looks at the reed when he comes near for the first time");
    slow_fans();
    *has_looked() = 0;
    put(&raziel, -14000, 12800, 6140);
    room_loads(RING_UNIT);
    run(100);
    CHECK((*has_looked() == 0) && (trace[0] == 0));
    waited = 0;
    put(&raziel, -12500, 12800, 6140);
    run(300);
    CHECK((*has_looked() == 1) && (gameTrackerX.gameFlags == 0));
    expect("post raziel 4000e 1\n"
           "post raziel 40014 0\n"
           "camera campath#1 campath#2\n"
           "wait 150\n"
           "focus raziel\n"
           "camera restore\n"
           "wait 5\n"
           "post raziel 40010 0\n"
           "post raziel 4000e 0\n");
    run(300);
    CHECK(trace[0] == 0);
}

static void test_turns(void)
{
    start("Constrict turns the reed as in April, both ways");
    slow_fans();
    props[REED_PROP].constrictAngle = -2;
    run(1);
    expect("play screed#1 to 61\n");
    spline_frame = 180;
    props[REED_PROP].constrictAngle = 2;
    run(1);
    expect("play screed#1 to 183\n");

    scenario = "a circle that is not finished does not turn it";
    props[REED_PROP].constrictAngle = 1;
    run(1);
    props[REED_PROP].constrictAngle = -1;
    run(1);
    expect("");
}

#undef find_intro
#undef find_event

/* --- what the room loads --- */

static void test_objects(void)
{
    static const char *const name[] = { "screed", "ScdoorA", "scdoorb", "shvsca", "spldum", "healthu" };
    static const struct { const char *name; int num, x; } camera[] = { { "campath", 1, 300 }, { "campath", 2, 400 }, { "campath", 3, 700 }, { "campath", 4, 800 }, { "campath", 5, 900 }, { "campath", 6, 1000 } };
    Drm *d = &level[CATHY65];
    int i, k;
    long door, turns;
    short at[3];

    scenario = "the room loads April's objects";
    CHECK(make_way() == NULL);

    for (i = 0; i < COUNT(name); i++)
    {
        CHECK(has_object(d, name[i]));
    }

    scenario = "a door that only turns keeps its turn, and has no way";
    door = ptr(d, find_intro(d, "ScdoorA", 1) + I_PATH);
    CHECK((door != 0) && (ptr(d, door) == 0));
    turns = ptr(d, door + 4);
    CHECK((turns != 0) && (g16(d, turns + 4) == 3) && (g16(d, ptr(d, turns)) == 100) && (g16(d, ptr(d, turns) + 14 * 2) == 114));

    scenario = "the block and April's cameras are at their places";
    intro_place(d, find_intro(d, "shvsca", 1), at);
    CHECK(memcmp(at, block_at, sizeof(at)) == 0);

    for (i = 0; i < COUNT(camera); i++)
    {
        CHECK(g16(d, ptr(d, intro_path(d, camera[i].name, camera[i].num)) + KEY_AT) == camera[i].x);
    }

    scenario = "the upgrade is over the floor of the column, inside its walls, and out of reach from the ring";
    intro_place(d, intro_of(d, 6453), at);
    CHECK((at[0] > -11350) && (at[0] < -10700) && (at[1] > 12500) && (at[1] < 13000) && (at[2] > 7196 + 100) && (at[2] < 7196 + 400));

    scenario = "no two objects have one UniqueID";

    for (i = 0; i < g32(d, T(d) + T_NUMINTROS); i++)
    {
        for (k = 0; k < i; k++)
        {
            CHECK(g32(d, ptr(d, T(d) + T_INTROS) + i * INTRO_SIZE + I_ID) != g32(d, ptr(d, T(d) + T_INTROS) + k * INTRO_SIZE + I_ID));
        }
    }
}

/* --- rooms that are not as expected --- */

static void no_ring(void) { other_number(CATHY65, 203); }
static void has_script(void) { add_event(&level[CATHY65], CATHEDRAL_EVENT); }
static void no_signal(void) { p32(&level[CATHY65], L_LOADED_SIGNAL, 0); }
static void other_picture(void) { memcpy(entry_at(&level[APRIL_CATHY65], 4), entry_at(&level[APRIL_CATHY65], 0), ENTRY_SIZE); }
static void no_passage(void) { move_corner(APRIL_CATHY65, PASSAGE, 9000); p16(&level[APRIL_CATHY65], ptr(&level[APRIL_CATHY65], T(&level[APRIL_CATHY65]) + T_VERTICES) + 2 * VERTEX_SIZE, 9000); }
static void no_funnel(void) { p16(&level[APRIL_CATHY19], ptr(&level[APRIL_CATHY19], find_tree(&level[APRIL_CATHY19], 2) + TREE_LEAVES) + LEAF_COUNT, 0); }
static void other_wall(void) { move_corner(CATHY19, SHUT_PANEL, 0); p16(&level[CATHY19], ptr(&level[CATHY19], T(&level[CATHY19]) + T_VERTICES) + 2 * VERTEX_SIZE, 0); }
static void less_groups(void) { p16(&level[CATHY65], find_tree(&level[CATHY65], 1) + TREE_ID, 7); }
static void no_column(void) { p16(&level[APRIL_CATHY65], ptr(&level[APRIL_CATHY65], find_tree(&level[APRIL_CATHY65], 1) + TREE_LEAVES) + LEAF_COUNT, 0); }
static void no_reed(void) { rename_object(APRIL_CATHY65, "screed", 1); }
static void no_block(void) { rename_object(APRIL_CATHY19, "shvsca", 1); }
static void no_upgrade(void) { rename_object(HUBA18, "healthu", 1); }
static void no_pit(void) { rename_object(APRIL_CATHY65, "marker", 2); }
static void no_camera(void) { rename_object(APRIL_CATHY65, "campath", 8); }
static void no_turns(void) { p16(&level[APRIL_CATHY65], find_event(&level[APRIL_CATHY65], 1), 9); }

static void other_ending(const short *w, int n) { set_script(&level[APRIL_CATHY65], find_event(&level[APRIL_CATHY65], 1), E_ACTIONS, ENDING, w, n); }
static void other_shake(void) { static const short w[] = ENDING_OF(LEFT_OUT, CLOSED_GOES, TIMER(4)); other_ending(w, COUNT(w)); }
static void other_change(void) { static const short w[] = ENDING_OF(REED_GOES, LEFT_OUT, TIMER(4)); other_ending(w, COUNT(w)); }
static void other_opening(void) { static const short w[] = ENDING_OF(REED_GOES, CLOSED_GOES, LEFT_OUT); other_ending(w, COUNT(w)); }

static void test_refusals(void)
{
    static const Spoiled row[] =
    {
        { "the pipes were refused", no_ring, "ring" }, { "the script is there already", has_script, "script" }, { "no signal of the load", no_signal, "script" },
        { "another picture of the column", other_picture, "pictures" }, { "no passage", no_passage, "wall" }, { "no funnel", no_funnel, "wall" }, { "another wall round the fans", other_wall, "wall" },
        { "another terrain group", less_groups, "column" }, { "no open column", no_column, "column" }, { "no reed", no_reed, "scene" }, { "no block", no_block, "scene" }, { "no upgrade", no_upgrade, "huba18" },
        { "no place for the block", no_pit, "scene" }, { "a camera less", no_camera, "scene" }, { "no script of the reed", no_turns, "scene" },
        { "the reed does not go in April's ending", other_shake, "scene" }, { "the closed column stays in it", other_change, "scene" }, { "its doors open at once", other_opening, "scene" }
    };

    check_spoiled(row, COUNT(row));
}

int main(void)
{
    test_passage();
    test_column();
    CHECK(make_way() == NULL);
    test_blocks();
    test_turns();
    test_look();
    test_ending();
    test_taken();
    test_objects();
    test_refusals();
    free_units();
    free_rooms();
    printf("PASS cathedral reed\n");

    return 0;
}
