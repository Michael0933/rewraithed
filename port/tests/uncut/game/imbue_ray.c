/* The blade in a ray of light: the element Sunlight (uncut_imbue.c). The room and its ray are invented: a column of 1000 by 1000,
 * whose sides look in, out or both ways. A side that meets a wall is not there. */
#include "../../common/check.h"
#include "uncut_daylight.h"
#include "uncut_reaver.h"
#include "uncut_spirit.h"
#include "Game/DEBUG.h"
#include "Game/INSTANCE.h"
#include "Game/STREAM.h"
#include "Game/RAZIEL/RAZLIB.h"

#include <string.h>

enum { SOUTH = 1, EAST = 2, NORTH = 4, WEST = 8, ALL = 15, RAY = 0x42, HIDDEN = 0x43, WALL = 0x02, HEIGHT = 3000 };
enum { ROOM = 7, OTHER = 8 };

GameTracker gameTrackerX;
ObjectAccess objectAccess[28];
unsigned long debugRazielFlags2;

static Instance raziel, blade;
static MATRIX hold;
enum { NIGHT, DAY, ARENA };             /* the arena of the third Kain fight at night: its rays shine then too */
static int lit, sun, always, amplified, touched;
static Object soul;
static Instance ghost = { .object = &soul, .position = { 300, 100, 700 } };     /* beside the blade, whose hand is at (0, 0) */
static InstanceList souls;
static Instance *held;                                  /* the object that he lifted */
static TVertex corner[8];
static TFace face[16];
static BSPLeaf leaf[2];
static BSPTree tree[2];
static Terrain terrain = { .vertexList = corner, .BSPTreeArray = tree, .numBSPTrees = 2 };
static Level level = { .terrain = &terrain, .waterZLevel = -32767 };

int port_has_flag(const char *name)
{
    return strcmp(name, "-uncut") == 0;
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    CHECK((instance == &raziel) && (query == queryRazielAbilities));

    return REAVER_BIT(REAVER_SPIRIT) | REAVER_BIT(REAVER_SUNLIGHT) | REAVER_BIT(REAVER_WATER) | REAVER_BIT(REAVER_STONE);
}

const Instance *port_uncut_lit_blade(void)
{
    return lit ? &blade : NULL;
}

int port_daylight_sun(void)
{
    return sun;
}

int port_daylight_always(const Level *room)
{
    CHECK(room == &level);

    return always;
}

int port_uncut_reaver_amplifies(void)
{
    return amplified;
}

void port_uncut_reaver_frame(void)
{
}

Level *STREAM_GetLevelWithID(long id)
{
    CHECK((id == ROOM) || (id == OTHER));

    return &level;
}

Instance *razGetHeldItem(void)
{
    return held;
}

void razReaverImbue(int reaverType)
{
    debugRazielFlags2 = REAVER_BIT(reaverType);
}

void port_uncut_spirit_touch(Instance *soul)
{
    CHECK(soul == &ghost);
    touched++;
}

static void add_face(int a, int b, int c)
{
    face[leaf[0].numFaces + leaf[1].numFaces] = (TFace){ .face = { .v0 = a, .v1 = b, .v2 = c } };
    leaf[leaf[0].numFaces == 8].numFaces++;
}

/* Tree 0 is the room, tree 1 the ray from (0, 0) to (1000, 1000) */
static void build(int sides, int twice, int flags)
{
    int i;

    memset(leaf, 0, sizeof(leaf));
    leaf[0].faceList = face;
    leaf[1].faceList = face + 8;
    tree[0] = (BSPTree){ 0 };
    tree[1] = (BSPTree){ .startLeaves = leaf, .endLeaves = leaf + 2, .flags = flags, .ID = 1 };

    for (i = 0; i < 8; i++)
    {
        corner[i].vertex.x = ((i & 3) == 1 || (i & 3) == 2) ? 1000 : 0;
        corner[i].vertex.y = ((i & 3) >= 2) ? 1000 : 0;
        corner[i].vertex.z = (i >= 4) ? HEIGHT : 0;
    }

    for (i = 0; i < 4; i++)
    {
        int a = i, b = (i + 1) & 3;

        if (sides & (1 << i))
        {
            add_face(a, b, b + 4);
            add_face(a, b + 4, a + 4);

            if (twice)
            {
                add_face(b + 4, b, a);
                add_face(a + 4, b + 4, a);
            }
        }
    }
}

static int height = 700;                                /* of the hand */

/* One frame with the hand at x, y and the blade of 400 along `way`: '+' and '-' for x, 'n' and 's' for y */
static void frame(int x, int y, char way)
{
    int turn = (way == '+') ? 4096 : (way == '-') ? -4096 : 0, side = (way == 'n') ? 4096 : (way == 's') ? -4096 : 0;

    hold = (MATRIX){ .m = { { 0, 0, turn }, { 0, 0, side } }, .t = { x, y, height } };
    port_uncut_imbue_frame(&raziel);
}

static void start(const char *name)
{
    scenario = name;
    sun = 1;
    always = 0;
    raziel.currentStreamUnitID = ROOM;
    lit = 0;
    frame(0, 0, '+');                                   /* he starts with no contact */
    lit = 1;
    debugRazielFlags2 = REAVER_BIT(2);
}

static int sunlight(void)
{
    return debugRazielFlags2 == REAVER_BIT(REAVER_SUNLIGHT);
}

static void check_places(void)
{
    static const struct { const char *name; int sides, twice, flags, x, y; char way; int day, gets; } row[] =
    {
        { "the blade goes in through a side", ALL, 1, RAY, -200, 500, '+', 1, 1 }, { "the hand is in, the tip is out", ALL, 1, RAY, 900, 500, '+', 1, 1 },
        { "the whole blade is in the ray", ALL, 1, RAY, 300, 500, '+', 1, 1 }, { "at night in the arena", ALL, 1, RAY, 300, 500, '+', ARENA, 1 },
        { "sides with one face", ALL, 0, RAY, 300, 500, '+', 1, 1 },
        { "the tip is just short of the ray", ALL, 1, RAY, -410, 500, '+', 1, 0 }, { "beside the ray", ALL, 1, RAY, 300, -20, '+', 1, 0 },
        { "in a ray that meets a wall in the south", ALL & ~SOUTH, 1, RAY, 300, 400, '+', 1, 1 },
        { "in a ray that meets a wall in the east", ALL & ~EAST, 1, RAY, 300, 400, '+', 1, 1 },
        { "in a ray that meets a wall in the north", ALL & ~NORTH, 1, RAY, 300, 400, '+', 1, 1 },
        { "in a ray that meets a wall in the west", ALL & ~WEST, 1, RAY, 300, 400, '+', 1, 1 },
        { "beside a ray with an open side", ALL & ~EAST, 1, RAY, 1100, 400, '+', 1, 0 },
        { "behind the wall of a ray with two open sides", NORTH | WEST, 1, RAY, 300, 300, '+', 1, 0 },
        { "the blade goes in through the south", ALL, 1, RAY, 500, -200, 'n', 1, 1 },
        { "a ray that is not drawn", ALL, 1, HIDDEN, 300, 500, '+', 1, 0 }, { "a group that is no ray", ALL, 1, WALL, 300, 500, '+', 1, 0 },
        { "a ray at night", ALL, 1, RAY, 300, 500, '+', 0, 0 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        build(row[i].sides, row[i].twice, row[i].flags);
        start(row[i].name);
        sun = (row[i].day == DAY);
        always = (row[i].day == ARENA);
        frame(row[i].x, row[i].y, row[i].way);
        CHECK(sunlight() == row[i].gets);
    }

    build(ALL, 1, RAY);
    tree[1].globalOffset = (Position){ 5000, -3000, 0 };
    start("a ray that moved with its room");
    frame(5300, -2500, '+');
    CHECK(sunlight());
    start("the place where the ray was");
    frame(300, 500, '+');
    CHECK(!sunlight());

    build(ALL, 1, RAY);
    start("above the ray");
    height = HEIGHT + 100;
    frame(-200, 500, '+');
    CHECK(!sunlight());
    height = 700;

    tree[1].ID = -1;
    start("a group that the game does not use");
    frame(300, 500, '+');
    CHECK(!sunlight());
}

/* The blade is on one side of the ray in a frame, and on the other in the next */
static void check_swings(void)
{
    build(ALL, 1, RAY);
    start("a fast swing through the ray");
    frame(-100, 500, '-');
    CHECK(!sunlight());
    frame(1100, 500, '+');
    CHECK(sunlight());

    start("he goes into another room");
    frame(-100, 500, '-');
    raziel.currentStreamUnitID = OTHER;
    frame(1100, 500, '+');
    CHECK(!sunlight());

    start("the world moves");
    frame(-100, 500, '-');
    tree[0].globalOffset.y = 2000;
    frame(1100, 500, '+');
    CHECK(!sunlight());
    frame(-100, 500, '-');                              /* and then it stands still */
    CHECK(sunlight());

    start("the blade was out");
    frame(-100, 500, '-');
    lit = 0;
    frame(-100, 500, '-');
    lit = 1;
    frame(1100, 500, '+');
    CHECK(!sunlight());
}

static void check_contacts(void)
{
    build(ALL, 1, RAY);
    start("another element in the ray");
    frame(300, 500, '+');
    CHECK(sunlight());
    debugRazielFlags2 = REAVER_BIT(REAVER_SOUND);
    frame(400, 500, 'n');
    frame(900, 500, '+');
    CHECK(debugRazielFlags2 == REAVER_BIT(REAVER_SOUND));
    frame(1100, 500, '+');                              /* the tip went out through the side, so this is still a contact */
    frame(1200, 500, '+');
    CHECK(debugRazielFlags2 == REAVER_BIT(REAVER_SOUND));
    frame(900, 500, '+');
    CHECK(sunlight());
}

/* Several sources in one frame: a boulder comes before light, and light before water */
static void check_order(void)
{
    Object object = { .name = "boldasc_" };
    Instance boulder = { .object = &object };

    build(ALL, 1, RAY);
    level.waterZLevel = HEIGHT;
    start("a ray over water");
    frame(300, 500, '+');
    CHECK(sunlight());

    start("a boulder in a ray over water");
    held = &boulder;
    frame(300, 500, '+');
    CHECK(debugRazielFlags2 == REAVER_BIT(REAVER_STONE));
}

/* The amplified Reaver takes nothing, so a soul stays for his health */
static void check_amplified(void)
{
    int i;

    build(ALL, 1, RAY);
    souls.first = &ghost;

    for (i = 0; i < 2; i++)
    {
        start((i == 0) ? "a soul at the blade" : "a soul and a ray at the amplified Reaver");
        amplified = i;
        touched = 0;
        frame(0, 0, '+');
        CHECK(touched == !i);
        frame(300, 500, '+');
        CHECK(sunlight() == !i);
    }

    amplified = 0;
    souls.first = NULL;
}

int main(void)
{
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.instanceList = &souls;
    objectAccess[9].object = &soul;
    blade.matrix = &hold;
    check_places();
    check_swings();
    check_contacts();
    check_amplified();
    check_order();
    puts("PASS imbue ray");

    return 0;
}
