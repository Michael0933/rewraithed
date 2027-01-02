/* uncut_stone_forge.c: the prototype's room behind nightb5, with its doorway, its light, its
 * scene and what the disc's hall gives. The rooms are the test's own. Only the places that the
 * builder looks for are the game's. */
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"
#include "../common/forge_scene.h"
#include "uncut_routes.h"

#include <math.h>

#define QUAD(ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, dz)  { { { ax, ay, az }, { bx, by, bz }, { cx, cy, cz }, { dx, dy, dz } }, 0, NULL }

/* the prototype's room: the trigger, its floor up to the doorway, the end wall over that, a wall, and the light. All are in one leaf,
 * and a face that goes gets the last one in its place */
enum { DOOR, FLOOR_LEFT, FLOOR_RIGHT, END_WALL, SIDE, BEAM, FORGE_PIECES };
static const Piece4 forge_piece[FORGE_PIECES] =
{
    [BEAM] = QUAD(3000, -600, 70, 3000, 0, 70, 3300, -400, 2674, 3300, -600, 2674),
    [FLOOR_LEFT] = QUAD(-3220, -776, -83, 1000, -776, -83, 1000, -224, -83, -3220, -224, -83),
    [FLOOR_RIGHT] = QUAD(-3220, -224, -83, 1000, -224, -83, 1000, 326, -83, -3220, 326, -83),
    [END_WALL] = QUAD(-3232, -1497, 1279, -3235, 1057, 1279, -3235, 1057, 2400, -3232, -1497, 2400),
    [SIDE] = QUAD(500, -2000, 0, 500, -1500, 0, 500, -1500, 2700, 500, -2000, 2700),
    [DOOR] = { { { -3232, 686, -106 }, { -3232, -1233, -106 }, { -3232, -1233, 2177 }, { -3232, 686, 2177 } }, 41, "nightb5,40" }
};
/* nightb5: the doorway to nightb10, the one without a room, and a wall at each side of it */
enum { HALL_DOOR, OLD_DOOR, RIM, GATE_PIECES = RIM + 2 };
static const Piece4 gate_piece[GATE_PIECES] =
{
    [HALL_DOOR] = { { { 15244, -3680, -2656 }, { 15244, -1121, -2656 }, { 15244, -1121, -96 }, { 15244, -3680, -96 } }, 97, "nightb10,96" },
    [OLD_DOOR] = { { { 15244, -3360, -2656 }, { 15244, -1441, -2656 }, { 15244, -1441, -372 }, { 15244, -3360, -372 } }, 40, NULL },
    [RIM] = QUAD(15244, -3360, -2656, 15244, -3360, -1376, 14600, -3360, -1376, 14600, -3360, -2656),
    QUAD(15244, -1440, -2656, 15244, -1440, -1376, 14600, -1440, -1376, 14600, -1440, -2656)
};

static const SmallObject forge_object[] =
{
    { "raziel", 0, 603, { 0 }, 0 }, { "marker", 1, 5391, { 2560, -160, 160 }, 0 }, { "campath", 1, 5392, { 2960, -1200, 1679 }, 1 }, { "campath", 2, 5393, { 2640, -80, 400 }, 1 },
    { "hostfor", 0, 5394, { -3360, -160, 159 }, 0 }, { "mstone", 0, 9535, { 2880, -160, 0 }, 0 }
};
static const SmallObject hall_object[] = { { "flameb", 1, 5862, { 10, 20, 30 }, 0 }, { "eaggotr", 1, 5863, { 4528, -23, -2239 }, 0 } };

static const SmallRoom forge_plan = { "nightb7", 152, forge_piece, FORGE_PIECES, forge_object, COUNT(forge_object), 0, 0 };
static const SmallRoom gate_plan = { "nightb5", 0, gate_piece, GATE_PIECES, NULL, 0, 0, 0 };
static const SmallRoom hall_plan = { "nightb10", 0, NULL, 0, hall_object, COUNT(hall_object), 0, 0 };

static Drm forge, light, gate, hall;

/* what the builder has to find by itself */
static const ForgeIds old_ids = { 5391, 5392, 5393, 5394 }, new_ids = { 7775, 7776, 7777, 7778 };
enum { PASS = 0x2000, PLAIN_CODE = 52, LIGHT_CODE = 54, FOG = 8000, PARTS = 4, GATE_LIGHT = 200 };

/* The second half of the light has an entry of its own, after the others. Each corner has its place in the picture. */
static void paint_forge(Drm *d)
{
    static const Picture stone = { 128, 64, 64, 64, 0, 336, 248, 0 };
    static const unsigned char second[3][2] = { { 0, 63 }, { 0, 0 }, { 0, 0 } };      /* also the slanted edge has one column */
    const long entries = append(d, (FORGE_PIECES + 1) * ENTRY_SIZE);
    int k;

    memcpy(d->body + entries, d->body + ptr(d, T(d) + T_TEXSTART), FORGE_PIECES * ENTRY_SIZE);
    p32(d, T(d) + T_TEXSTART, entries);
    p32(d, T(d) + T_TEXEND, entries + (FORGE_PIECES + 1) * ENTRY_SIZE);
    put_picture(d->body + entries + SIDE * ENTRY_SIZE, &stone, 64);
    p16(d, entries + BEAM * ENTRY_SIZE + 10, PASS);
    p16(d, entries + FORGE_PIECES * ENTRY_SIZE + 10, PASS);
    p16(d, ptr(d, T(d) + T_FACES) + (BEAM * 2 + 1) * FACE_SIZE + 10, FORGE_PIECES * ENTRY_SIZE);

    for (k = 0; k < 3; k++)
    {
        d->body[entries + FORGE_PIECES * ENTRY_SIZE + k * 4] = second[k][0];
        d->body[entries + FORGE_PIECES * ENTRY_SIZE + k * 4 + 1] = second[k][1];
    }
}

/* each corner has light in both realms */
static void light_room(Drm *d, int all)
{
    static const int foot[6] = { 24, 0, 0, 0, 0, 4 }, top[6] = { 104, 0, 0, 0, 0, 28 };
    long v;

    point_at(d, T(d) + T_MORPHCOLOR, append(d, g32(d, T(d) + T_NUMVERTICES) * 2));

    for (v = 0; v < g32(d, T(d) + T_NUMVERTICES); v++)
    {
        const int one[6] = { all, 0, 0, 0, 0, 9 };

        put_light(d, v, ((d == &gate) || (v / 4 != BEAM)) ? one : (v % 4 < 2) ? foot : top);
        d->body[ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + 11] = ((d == &gate) || (v / 4 != BEAM)) ? PLAIN_CODE : LIGHT_CODE;
    }
}

static void make_rooms(void)
{
    Drm *const copy[] = { &forge, &light };
    int i;

    for (i = 0; i < 2; i++)
    {
        drm_free(copy[i]);
        small_room(copy[i], &forge_plan);
        add_forge(copy[i], &old_ids, 14);
        paint_forge(copy[i]);
        light_room(copy[i], 50);
        copy[i]->body[ptr(copy[i], T(copy[i]) + T_FACES) + FLOOR_LEFT * 2 * FACE_SIZE + 7] = (unsigned char)-5;   /* his foot would be behind it */
    }

    drm_free(&gate);
    small_room(&gate, &gate_plan);
    light_room(&gate, GATE_LIGHT);
    p16(&gate, offsetof(Level, fogFar), FOG);

    for (i = OLD_DOOR * 2; i < OLD_DOOR * 2 + 2; i++)       /* the disc took the room behind it away */
    {
        p16(&gate, ptr(&gate, T(&gate) + T_FACES) + i * FACE_SIZE + 10, -1);
    }

    {
        const long units = ptr(&gate, T(&gate) + T_PORTALS);

        p32(&gate, units, 1);
    }

    drm_free(&hall);
    small_room(&hall, &hall_plan);
}

static int build(void) { return stone_forge(&forge, &light, &gate, &hall) && !forge.bad && !gate.bad; }

/* --- the doorway --- */

/* the portal of doorway `num`, and how many faces have its signal */
static long doorway(Drm *d, int num, const char *to, int *faces)
{
    const long units = ptr(d, T(d) + T_PORTALS), signals = ptr(d, T(d) + T_SIGNALS);
    long found = 0, i;

    for (i = 0; i < g32(d, units); i++)
    {
        const long p = units + 4 + i * PORTAL_SIZE;

        found = ((g32(d, p + 0x10) == num) && (strncmp((const char *)d->body + p, to, 16) == 0)) ? p : found;
    }

    for (i = 0, *faces = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        const long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        *faces += (d->body[face + 6] & 0x40) && (g16(d, face + 10) != -1) && (g16(d, signals + (g16(d, face + 10) & 0xFFFF) + 4) == num);
    }

    return found;
}

static void test_doorway(void)
{
    int faces;
    long p;

    make_rooms();
    scenario = "nightb5 and nightb7 lead to each other";
    CHECK(build());
    p = doorway(&gate, 40, "nightb7,41", &faces);
    CHECK((p != 0) && (faces == 2) && (g32(&gate, p + 0x14) == hash_unit("nightb7")) && (g16(&gate, p + 0x18) == 15244));
    p = doorway(&forge, 41, "nightb5,40", &faces);
    CHECK((p != 0) && (faces == 2) && (g32(&forge, p + 0x14) == hash_unit("nightb5")) && (g32(&forge, L_UNIT_ID) == hash_unit("nightb7")));

    scenario = "nothing leads to nightb10 any more";
    CHECK((doorway(&gate, 97, "nightb10,96", &faces) == 0) && (faces == 0) && (g32(&gate, ptr(&gate, T(&gate) + T_PORTALS)) == 1));

    scenario = "one sees as far as in nightb5";
    CHECK(g16(&forge, offsetof(Level, fogFar)) == FOG);
}

/* how many faces in the end's plane are at (y, z), of those that look into the room, or to nightb5 */
static int end_at(double y, double z, int inside)
{
    int found = 0, k, at[3][3];
    long i;

    for (i = 0; i < g32(&forge, T(&forge) + T_NUMFACES); i++)
    {
        const long face = ptr(&forge, T(&forge) + T_FACES) + i * FACE_SIZE;
        int in = is_drawn(&forge, face);

        for (k = 0; k < 3; k++)
        {
            corner(&forge, face, k, at[k]);
            in = in && (at[k][0] <= -3232);
        }

        for (k = 0; (k < 3) && in; k++)
        {
            const int *a = at[k], *b = at[(k + 1) % 3];
            const double left = (double)(b[1] - a[1]) * (z - a[2]) - (double)(b[2] - a[2]) * (y - a[1]);

            in = inside ? (left > 0) : (left < 0);
        }

        found += in;
    }

    return found;
}

/* nightb5's arch. The floor goes up at its two sides */
static int in_arch(double y, double z) { return (y > -1233) && (y < 687) && ((z < 1174) || (fabs(y + 273) < 960 - (z - 1174) / 2)); }
static double floor_height(double y) { return -106 + ((y < -776) ? (-776 - y) * 105 / 721 : (y > 326) ? (y - 326) * 105 / 730 : 0); }

static void test_end(void)
{
    int y, z, k, light_there[6], at[3];
    long v, rim = 0;

    scenario = "a wall is beside the arch, and only there";

    for (y = -1490; y < 1050; y += 23)
    {
        for (z = -90; z < 1270; z += 37)
        {
            const double beside = (y < -273) ? -1233 - y : y - 687;

            if ((fabs(beside) > 4) && ((z < 1150) || (fabs(beside) > 60)))
            {
                CHECK(end_at(y + 0.5, z + 0.5, 1) == !in_arch(y, z));
            }

            if ((fabs(beside) > 4) && (beside < 0) && (fabs(z - floor_height(y)) > 4))
            {
                CHECK(end_at(y + 0.5, z + 0.5, 0) == (z < floor_height(y)));        /* the edge of the floor, from nightb5 */
            }
        }
    }

    scenario = "the floor meets nightb5's";

    for (k = 0; k < 2; k++)
    {
        corner(&forge, ptr(&forge, T(&forge) + T_FACES) + (FLOOR_LEFT + k) * 2 * FACE_SIZE, 0, at);
        CHECK((at[0] == -3232) && (at[1] == (k ? -224 : -776)) && (at[2] == -106));
    }

    scenario = "the light goes on from nightb5's";

    for (v = 0; v < g32(&forge, T(&forge) + T_NUMVERTICES); v++)
    {
        read_place(&forge, ptr(&forge, T(&forge) + T_VERTICES) + v * VERTEX_SIZE, at);
        get_light(&forge, v, light_there);

        if ((at[0] == -3232) && (at[1] == -1233) && (at[2] == 1174))
        {
            CHECK(light_there[0] == GATE_LIGHT);
            rim++;
        }

        CHECK((at[0] < 0) || (light_there[0] != GATE_LIGHT));
    }

    CHECK(rim == 1);
}

/* --- the light --- */

static void test_light(void)
{
    static const int height[PARTS + 1] = { -10, 661, 1332, 2003, 2674 }, row[PARTS + 1] = { 63, 48, 32, 16, 0 }, blue[PARTS + 1] = { 4, 10, 16, 22, 28 }, red[PARTS + 1] = { 24, 44, 64, 84, 104 };
    const long tree = find_tree(&forge, 0);
    /* The two upright edges, from the floor to the ceiling. The light leans, so the slanted edge is shorter than the second one */
    static const int edge[2][4] = { { 3000, -600, 3300, -600 }, { 3000, 0, 3300, -400 } };
    int faces[PARTS] = { 0 }, others = 0, i, k, n;
    long leaf;

    scenario = "the light is in parts that go on from each other, in front of the walls";

    for (leaf = ptr(&forge, tree + 4); leaf < ptr(&forge, tree + 8); leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(&forge, leaf + 0xC); i++)
        {
            const long face = ptr(&forge, leaf + 8) + i * FACE_SIZE, entry = ptr(&forge, T(&forge) + T_TEXSTART) + (g16(&forge, face + 10) & 0xFFFF);
            const int push = (signed char)forge.body[face + 7];
            int at[3], got[6], low = PARTS, side, on;

            if (!is_drawn(&forge, face) || !(g16(&forge, entry + 10) & PASS))
            {
                others += is_drawn(&forge, face);
                CHECK(push >= 0);       /* nothing else is drawn over him */
                continue;
            }

            for (k = 0; k < 3; k++)
            {
                corner(&forge, face, k, at);

                for (n = 0; (n < PARTS) && (abs(height[n] - at[2]) > 1); n++)
                {
                }

                get_light(&forge, g16(&forge, face + k * 2) & 0xFFFF, got);
                CHECK((abs(height[n] - at[2]) <= 1) && (abs(got[0] - red[n]) <= 1) && (abs(got[5] - blue[n]) <= 1) && (abs(forge.body[entry + k * 4 + 1] - row[n]) <= 1));
                CHECK(forge.body[ptr(&forge, T(&forge) + T_VERTICES) + (g16(&forge, face + k * 2) & 0xFFFF) * VERTEX_SIZE + 11] == LIGHT_CODE);

                for (side = 0, on = 0; side < 2; side++)
                {
                    const int *e = edge[side];

                    on += (abs(at[0] - (e[0] + (e[2] - e[0]) * n / PARTS)) <= 1) && (abs(at[1] - (e[1] + (e[3] - e[1]) * n / PARTS)) <= 1);
                }

                CHECK(on == 1);
                low = (n < low) ? n : low;
            }

            CHECK(push == ((low == PARTS - 1) ? -40 : -12));
            faces[low]++;
        }
    }

    for (i = 0; i < PARTS; i++)
    {
        CHECK(faces[i] == 2);
    }

    CHECK(others == (FORGE_PIECES - 2) * 2 + 6 + 2 + 4);       /* the room's, and the wall beside the arch with the floor's edge */
}

/* --- the contents --- */

static void test_contents(void)
{
    static const struct { const char *name; int num, x, y, z; } object[] =
    {
        { "raziel", 0, 0, 0, 0 }, { "marker", 1, 2790, -160, 160 }, { "campath", 1, 2960, -1200, 1679 }, { "campath", 2, 2640, -80, 400 }, { "hostfor", 0, -3360, -160, 159 }, { "mstone", 0, 2880, -160, 0 }
    };
    long it, key;
    int i;

    scenario = "its objects have UniqueIDs of their own, and he stands nearer to the stone";

    for (i = 0; i < COUNT(object); i++)
    {
        it = find_intro(&forge, object[i].name, object[i].num);
        CHECK((it != 0) && (g32(&forge, it + 0x14) == 7774 + i));
        CHECK((g16(&forge, it + 0x20) == object[i].x) && (g16(&forge, it + 0x22) == object[i].y) && (g16(&forge, it + 0x24) == object[i].z));
    }

    scenario = "the camera and its target go with him";

    for (i = 2; i < 4; i++)
    {
        key = ptr(&forge, intro_path(&forge, "campath", i - 1));
        CHECK((g16(&forge, key + 2) == object[i].x + 230) && (g16(&forge, key + 4) == object[i].y) && (g16(&forge, key + 6) == object[i].z));
    }

    scenario = "the hall's recharger comes along, with its own UniqueID";
    it = find_intro(&forge, "eaggotr", 1);
    CHECK((it != 0) && (g32(&forge, it + 0x14) == 5863) && (g32(&forge, T(&forge) + 0x08) == COUNT(object) + 1));
    CHECK(has_object(&forge, "hostfor") && has_object(&forge, "mstone") && has_object(&forge, "eaggotr"));

    scenario = "the room has the forge's music";
    CHECK(g32(&forge, L_UNIT_FLAGS) == (FLAG_FORGE | FLAG_SUSPENSE));
}

/* --- rooms that are not as expected --- */

static void rename_object(Drm *d, const char *name, int num) { p32(d, find_intro(d, name, num) + 0x10, 9); }
static void no_marker(void) { rename_object(&forge, "marker", 1); }
static void no_camera(void) { rename_object(&forge, "campath", 1); }
static void no_target(void) { rename_object(&forge, "campath", 2); }
static void no_recharger(void) { rename_object(&hall, "eaggotr", 1); }
static void no_scene(void) { p16(&forge, find_event(&forge, -1), 7); }
static void no_start(void) { p16(&forge, find_event(&forge, 1), 7); }
static void no_events(void) { cut_pointer(&forge, L_EVENTS); }
static void no_light(void) { cut_pointer(&light, T(&light) + T_MORPHCOLOR); }
static void no_floor(void) { p16(&forge, ptr(&forge, T(&forge) + T_VERTICES) + FLOOR_LEFT * 4 * VERTEX_SIZE, 0); }
static void no_stone(void) { p16(&forge, ptr(&forge, T(&forge) + T_TEXSTART) + SIDE * ENTRY_SIZE + 6, 0x44); }
static void other_trigger(void) { p16(&gate, ptr(&gate, T(&gate) + T_VERTICES) + OLD_DOOR * 4 * VERTEX_SIZE, 1); }
static void no_hall_door(void) { p32(&gate, ptr(&gate, T(&gate) + T_PORTALS), 0); }
static void dark_gate(void) { cut_pointer(&gate, T(&gate) + T_MORPHCOLOR); }

static void no_beam(void)
{
    p16(&forge, ptr(&forge, T(&forge) + T_TEXSTART) + BEAM * ENTRY_SIZE + 10, 0);
    p16(&forge, ptr(&forge, T(&forge) + T_TEXSTART) + FORGE_PIECES * ENTRY_SIZE + 10, 0);
}

static void test_refusals(void)
{
    static const struct { const char *name; void (*spoil)(void); } row[] =
    {
        { "no marker", no_marker }, { "no camera", no_camera }, { "no target", no_target }, { "a hall without its recharger", no_recharger }, { "no scene", no_scene },
        { "no event that starts it", no_start }, { "no events", no_events }, { "a room without its light", no_beam }, { "a light without the spectral realm's", no_light },
        { "another floor at the doorway", no_floor }, { "a room without the wall's picture", no_stone }, { "nightb5 without the old trigger", other_trigger },
        { "nightb5 without the hall's doorway", no_hall_door }, { "nightb5 without the light of the spectral realm", dark_gate }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        make_rooms();
        row[i].spoil();
        CHECK(!build());
    }
}

int main(void)
{
    test_doorway();
    test_end();
    test_light();
    test_contents();
    check_forge(&forge, &new_ids, 14);
    test_refusals();
    drm_free(&forge);
    drm_free(&light);
    drm_free(&gate);
    drm_free(&hall);
    puts("PASS stone forge");

    return 0;
}
