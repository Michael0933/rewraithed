/* uncut_sunlight_forge.c and uncut_water_forge.c with invented rooms: the Sunlight Forge's doorway,
 * its numbers and its bowl, and the wait of the forges' scenes. */
#include "uncut_forges.h"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/bowl_room.h"
#include "../common/floor_area.h"

/* --- the files --- */

enum { SUN, OLD, CORRIDOR, WATER, ROOMS };

static const char *const room_name[ROOMS] = { "forge6", "bonus1", "conecte1", "aluka47" };
static Drm room[ROOMS];
static unsigned short image[ROOMS][CRM_SIZE / 2];
static char missing[16];                /* a file that is not there */

static struct
{
    char path[64];
    unsigned char *data;
    long size;
} made[8];
static int files;

static unsigned char *give(void *ctx, const char *path, long *size)
{
    const char *file = strrchr(path, '\\') + 1, *ext = strchr(file, '.') + 1;
    unsigned char *data;
    int r = 0;

    (void)ctx;
    while ((strncmp(file, room_name[r], ext - file - 1) != 0) || (room_name[r][ext - file - 1] != '\0'))
    {
        CHECK(++r < ROOMS);
    }
    if (strcmp(file, missing) == 0)
    {
        return NULL;
    }
    if (strcmp(ext, "drm") == 0)
    {
        return drm_save(&room[r], size);
    }
    *size = (strcmp(ext, "crm") == 0) ? CRM_SIZE : 4;
    data = (unsigned char *)malloc((size_t)*size);
    memcpy(data, (strcmp(ext, "crm") == 0) ? (const void *)image[r] : ext, (size_t)*size);
    return data;
}

static void take(void *ctx, const char *path, const unsigned char *data, long size)
{
    (void)ctx;
    CHECK(files < COUNT(made));
    snprintf(made[files].path, sizeof(made[files].path), "%s", path);
    made[files].data = (unsigned char *)malloc((size_t)size);
    memcpy(made[files].data, data, (size_t)size);
    made[files++].size = size;
}

/* --- the rooms --- */

/* the portal and the signal of the first doorway lead to the same place */
static void name_doorway(Drm *d)
{
    long p = ptr(d, T(d) + T_PORTALS) + 4, signal = ptr(d, T(d) + T_SIGNALS);
    const char *to = (const char *)d->body + p;
    char name[16];

    snprintf(name, sizeof(name), "%.*s", (int)strcspn(to, ","), to);
    p32(d, p + 0x14, hash_unit(name));
    p32(d, signal + 16, hash_unit(name));
    set_name16(d, signal + 20, to);
}

/* the same normals in the spectral realm */
static void spectral_normals(Drm *d)
{
    long n = g32(d, T(d) + T_NUMFACES), at = append(d, n * 2), i;

    point_at(d, T(d) + T_MORPHNORMALS, at);
    for (i = 0; i < n; i++)
    {
        p16(d, at + i * 2, g16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + 8));
    }
}

/* The end of the forge's tunnel, in (y, z), as the builder knows it. The tunnel goes along x to the plane x = 4000. */
static const short mouth[8][2] = { { 191, 0 }, { 831, 0 }, { 1471, 0 }, { 1471, 639 }, { 1298, 1177 }, { 831, 1188 }, { 364, 1177 }, { 191, 639 } };

/* The pieces: the far wall and the bowl, in one leaf, then the doorway's two triggers and the tunnel */
enum { SUN_X = 4000, DOORWAY = 1 + BOWL_PIECES, TUNNEL = DOORWAY + 2, SUN_PIECES = TUNNEL + 8 };

static const short sun_bowl[3] = { -1603, 834, 156 };

static const short sun_scene[] = { DO, TIMER(25), PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, TIMER(355), DONE };

static void make_sunlight_forge(void)
{
    /* bonus1's doorway is narrower at its top */
    static const short door[6][2] = { { 2000, 500 }, { 3148, 500 }, { 3077, 1780 }, { 2000, 500 }, { 3077, 1780 }, { 2071, 1780 } };
    static const SmallObject object[] =
    {
        { "one", 1, 1312, { 1, 2, 3 }, 0 }, { "two", 1, 1313, { 4, 5, 6 }, 0 }, { "marker", 1, 1314, { -1281, 800, 340 }, 0 },
        { "campath", 1, 1315, { 800, -300, 1000 }, 1 }, { "campath", 2, 1316, { -1361, 720, 580 }, 1 }
    };
    static const short here[] = { IF, PLAYER, ATTR(ATTR_POSITION), OBJ(1), ATTR(ATTR_POSITION), AND, ENDIF }, plays[] = { DO, TIMER(1), DONE };
    static Piece4 old_piece[1 + BOWL_PIECES] = { { { { -700, 2000, 500 }, { -700, 3148, 500 }, { -700, 3148, 1780 }, { -700, 2000, 1780 } }, 4, "conecte1,2" } };
    static const Piece4 corridor_piece[] = { { { { 0, 0, 0 }, { 0, 1148, 0 }, { 0, 1148, 1280 }, { 0, 0, 1280 } }, 2, "bonus1,4" } };
    static const SmallRoom old = { "bonus1", 0, old_piece, COUNT(old_piece), NULL, 0, 0, 0 }, corridor = { "conecte1", 0, corridor_piece, 1, NULL, 0, 0, 0 };
    static Piece4 piece[SUN_PIECES] =
    {
        { { { -1000, 0, 900 }, { -1000, 600, 900 }, { -1000, 600, 1500 }, { -1000, 0, 1500 } }, 0, NULL },
        [DOORWAY] = { { { SUN_X, 1400, 0 }, { SUN_X, 260, 0 }, { SUN_X, 260, 1100 }, { SUN_X, 1400, 1100 } }, 8, NULL },
        { { { SUN_X, 1400, 100 }, { SUN_X, 260, 100 }, { SUN_X, 260, 1100 }, { SUN_X, 1400, 1100 } }, 9, NULL },
    };
    SmallRoom forge = { "forge6", 0, piece, SUN_PIECES, object, COUNT(object), 0, 0 };
    Drm *d = &room[SUN];
    long node, record, ev, i;

    bowl_pieces(piece + 1, sun_bowl, -159, 1);
    bowl_pieces(old_piece + 1, sun_bowl, 0, 0);          /* only its lists count */
    for (i = 0; i < 8; i++)
    {
        const short *a = mouth[i], *b = mouth[(i + 1) % 8];

        piece[TUNNEL + i] = (Piece4){ { { 0, a[0], a[1] }, { SUN_X, a[0], a[1] }, { SUN_X, b[0], b[1] }, { 0, b[0], b[1] } }, 0, NULL };
    }
    small_room(d, &forge);
    p32(d, ptr(d, T(d) + T_PORTALS), 0);                /* the Remaster took the doorway away */
    for (i = DOORWAY * 2; i < TUNNEL * 2; i++)
    {
        p16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + 10, -1);
    }
    spectral_normals(d);
    grow_lists(d);
    node = split_group(d, ptr(d, T(d) + T_TREES), DOORWAY * 2);
    p16(d, node + 8, 4096);                           /* the plane x = 2000 */
    p32(d, node + 0x10, 2000);
    ev = add_event(d, 1);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, hash_unit("forge6"), 1313);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, hash_unit("forge6"), 1314);
    add_action(d, ev, here, COUNT(here), plays, COUNT(plays), NULL);
    add_action(d, add_event(d, -1), NULL, 0, sun_scene, COUNT(sun_scene), NULL);

    d = &room[OLD];
    small_room(d, &old);
    grow_lists(d);
    name_doorway(d);
    record = ptr(d, T(d) + T_PORTALS) + 4;
    for (i = 0; i < 6; i++)
    {
        p16(d, record + 0x2C + i * 8, -700);
        p16(d, record + 0x2E + i * 8, door[i][0]);
        p16(d, record + 0x30 + i * 8, door[i][1]);
    }
    small_room(&room[CORRIDOR], &corridor);
    name_doorway(&room[CORRIDOR]);
}

/* the Lost Levels' condition: 160 around the marker */
static const short water_press[] =
{
    IF, PLAYER, ATTR(ATTR_POSITION), OBJ(0), ATTR(ATTR_POSITION), AND, GAME, ATTR(ATTR_KEYPAD), NUM(32), AND, VARIABLE(2, 0), NUM(0), AND,
    PLAYER, ATTR(ATTR_ABILITY), NUM(3), AND, PLAYER, ATTR(ATTR_MATERIAL), NUM(1), AND, ENDIF
};

/* fresh rooms, each with its own noise as the block */
static void make_water_forge(void)
{
    static const Piece4 piece[] = { { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 100, 0 }, { 0, 100, 0 } }, 0, NULL } };
    static const SmallObject object[] = { { "one", 1, 1329, { 1, 2, 3 }, 0 }, { "marker", 1, 1330, { 4, 5, 6 }, 0 } };
    static const SmallRoom forge = { "aluka47", 0, piece, 1, object, COUNT(object), 0, 0 };
    static const short scene[] = { DO, TIMER(50), PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, TIMER(330), TIMER(1), DONE };
    static const short plays[] = { DO, CALL(1), DONE };
    const long unit = hash_unit("aluka47");
    long start;

    small_room(&room[WATER], &forge);
    start = add_event(&room[WATER], 1);
    event_object(&room[WATER], start, EVENT_ID_INSTANCE, 0, unit, 1330);
    event_object(&room[WATER], start, EVENT_ID_EVENT, -1, unit, 0);
    event_object(&room[WATER], start, EVENT_ID_EVENT, 1, unit, 0);
    add_action(&room[WATER], start, water_press, COUNT(water_press), plays, COUNT(plays), NULL);
    add_action(&room[WATER], add_event(&room[WATER], -1), NULL, 0, scene, COUNT(scene), NULL);
}

static void make_rooms(void)
{
    unsigned long noise = 1;
    int r, i;

    for (r = 0; r < ROOMS; r++)
    {
        drm_free(&room[r]);
        for (i = 0; i < CRM_SIZE / 2; i++)
        {
            noise = noise * 1103515245 + 12345;
            image[r][i] = (unsigned short)(noise >> 16);
        }
    }
    for (i = 0; i < files; i++)
    {
        free(made[i].data);
    }
    files = 0;
    missing[0] = '\0';
    make_sunlight_forge();
    make_water_forge();
}

/* --- checks --- */

static int place_is(Drm *d, long at, int x, int y, int z)
{
    return (g16(d, at) == x) && (g16(d, at + 2) == y) && (g16(d, at + 4) == z);
}

static int name_is(Drm *d, long at, const char *name)
{
    return strncmp((const char *)d->body + at, name, 16) == 0;
}

/* doorway `i`, its portal and its signal, leads to `name`: the room behind it, and the number there */
static int leads_to(Drm *d, int i, const char *name, const char *behind)
{
    long p = ptr(d, T(d) + T_PORTALS) + 4 + i * PORTAL_SIZE, signal = ptr(d, T(d) + T_SIGNALS) + i * 40;

    return name_is(d, p, name) && name_is(d, signal + 20, name) && (g32(d, p + 0x14) == hash_unit(behind)) &&
        (g32(d, signal + 16) == hash_unit(behind)) && (g32(d, p + 0x10) == g32(d, signal + 4));
}

/* The angle between a face, from its corners, and the normal with this index: its cosine */
static double looks(Drm *d, long face, int index)
{
    long n = ptr(d, T(d) + T_NORMALS) + abs(index) * 6;
    int at[3][3], k, packed = g16(d, n) & 0x1FFF;
    double c[3], own[3] = { packed, g16(d, n + 2), g16(d, n + 4) }, dot = 0, length = 0;

    for (k = 0; k < 3; k++)
    {
        corner(d, face, k, at[k]);
    }
    for (k = 0; k < 3; k++)
    {
        int a = (k + 1) % 3, b = (k + 2) % 3;

        c[k] = (double)(at[1][a] - at[0][a]) * (at[2][b] - at[0][b]) - (double)(at[1][b] - at[0][b]) * (at[2][a] - at[0][a]);
        dot += c[k] * own[k] / 4096;
        length += c[k] * c[k];
    }
    return ((index < 0) ? -dot : dot) / sqrt(length);
}

/* the faces from `face` on have the normal of their corners in both realms. `side` 0: or the other direction */
static void check_normals(Drm *d, int face, int end, int side)
{
    for (; face < end; face++)
    {
        long f = ptr(d, T(d) + T_FACES) + face * FACE_SIZE;
        double material = looks(d, f, g16(d, f + 8)), spectral = looks(d, f, g16(d, ptr(d, T(d) + T_MORPHNORMALS) + face * 2));

        CHECK(((side != 0) ? material : fabs(material)) > 0.999);
        CHECK(((side != 0) ? spectral : fabs(spectral)) > 0.999);
    }
}

/* the normals of two faces: below 0 when they look to other sides */
static long sides(Drm *a, long faceA, Drm *b, long faceB)
{
    int one = g16(a, faceA + 8), two = g16(b, faceB + 8), k;
    long p = ptr(a, T(a) + T_NORMALS) + abs(one) * 6, q = ptr(b, T(b) + T_NORMALS) + abs(two) * 6;
    long sum = (long)(g16(a, p) & 0x1FFF) * (g16(b, q) & 0x1FFF);

    for (k = 2; k < 6; k += 2)
    {
        sum += (long)g16(a, p + k) * g16(b, q + k);
    }

    return ((one < 0) == (two < 0)) ? sum : -sum;
}

typedef int (*Builder)(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size);

/* the builder makes these files, in this order */
static void build(Builder builder, const char *const *path, int paths, const char *why)
{
    char report[200];

    make_rooms();
    CHECK(builder(give, take, NULL, report, sizeof(report)) && (files == paths));
    CHECK(strstr(report, why) != NULL);
    while (paths-- > 0)
    {
        CHECK((strncmp(made[paths].path, "\\kain2\\area\\", 12) == 0) && (strcmp(made[paths].path + 12, path[paths]) == 0));
        CHECK((strstr(path[paths], ".crm") == NULL) || (made[paths].size == CRM_SIZE));
    }
}

/* the spheres and boxes grow by what the corners of the bowl and of the step move: 33 % of 525, 14 % of 730, 2 % of 750 */
#define GROWN           (174 + 103 + 16)

static void check_bowl(Drm *d)
{
    static const struct { short x, z, floors; } at[] =
    {
        { 100, 155, 1 }, { 100, 161, 0 }, { 280, 155, 0 }, { 280, 161, 0 }, { 280, -3, 0 }, { 442, 161, 1 }, { 600, -3, 0 }, { 690, -3, 1 }
    };
    static const short press[] = { OBJ(1), ATTR(ATTR_POSITION), ATTR(ATTR_CYLINDER), 320, 640, PLAYER, ATTR(ATTR_POSITION), AND, PLAYER, ATTR(ATTR_FULL_HEALTH), NUM(1), AND };
    static const struct { short num, at[3]; } path[] = { { 1, { 920, -249, 821 } }, { 2, { -1241, 771, 401 } } };
    const long marker = find_intro(d, "marker", 1);
    short w[32];
    int i, over;

    scenario = "the bowl is smaller, and its floors end where stone stands on them";

    for (i = 0; i < COUNT(at); i++)
    {
        floor_area(d, at[i].z, sun_bowl[0] + at[i].x, sun_bowl[1] + 11, &over);
        CHECK(over == at[i].floors);
    }

    CHECK(fabs(floor_area(d, 155, 0, 0, &over) / polygon(ROUND, 302 * 0.67 * 1.04) - 1) < 0.02);

    scenario = "he can walk up on each side of the step, also in front";
    CHECK(steepest(d, 1 + STEP_SIDE * ROUND, 2 * ROUND) > 0.708);

    scenario = "he stands on the step, and his blade ends in the bowl";       /* 488 before him, in the Fire Forge's clip */
    CHECK(place_is(d, marker + 0x20, -1161, 851, 161));

    scenario = "the camera and its target go with him";

    for (i = 0; i < COUNT(path); i++)
    {
        const long keys = ptr(d, intro_path(d, "campath", path[i].num));

        CHECK(place_is(d, keys + KEY_AT, path[i].at[0], path[i].at[1], path[i].at[2]));
        CHECK(place_is(d, keys + KEY_SIZE + KEY_AT, path[i].at[0] + 100, path[i].at[1] + 100, path[i].at[2] + 100));
    }

    scenario = "he can press from further away, with full health";
    CHECK(find_statement(w, words_of(d, 1, E_CONDITIONS, 0, w, COUNT(w)), 0, press, COUNT(press)) > 0);
}

static void test_sunlight_forge(void)
{
    static const char *const path[] = { "forge\\bin\\forge6.drm", "forge\\bin\\forge6.crm", "conecte\\bin\\conecte1.drm", "conecte\\bin\\conecte1.crm" };
    Drm d, host;
    static const short solved[] = { DO, TIMER(25), PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, MUSIC_SOLVED, TIMER(150), GAME, ATTR(ATTR_WAITFORVOICEDONE), END, DONE };
    long faces, node, leaf, p, signal;
    short w[64];
    int i, at[3];

    scenario = "the Sunlight Forge";
    build(uncut_sunlight_forge, path, COUNT(path), "14 vertices moved; 2 signal faces");
    CHECK(level_load(&d, made[0].data, made[0].size) && level_load(&host, made[2].data, made[2].size));
    CHECK((memcmp(made[1].data, image[SUN], CRM_SIZE) == 0) && (memcmp(made[3].data, image[CORRIDOR], CRM_HEADER) == 0));
    CHECK(memcmp(made[3].data + CRM_HEADER, image[SUN] + CRM_HEADER / 2, CRM_SIZE - CRM_HEADER) == 0);

    scenario = "the tunnel ends on conecte1's doorway";
    faces = ptr(&d, T(&d) + T_FACES);
    for (i = TUNNEL * 2 * 3; i < SUN_PIECES * 2 * 3; i++)
    {
        /* bonus1's doorway is 1743 further in y, and 500 higher. Its sides lean by 71 on 1280. */
        corner(&d, faces + i / 3 * FACE_SIZE, i % 3, at);
        CHECK((at[0] != SUN_X) || ((at[1] >= 257) && (at[1] <= 1405) && ((at[2] != 1280) || ((at[1] >= 328) && (at[1] <= 1334)))));
        CHECK((at[0] != SUN_X) || (at[2] == 0) || (at[2] == 1280) || (labs((at[1] - 257) * 1280L - at[2] * 71L) <= 1280) ||
            (labs((1405 - at[1]) * 1280L - at[2] * 71L) <= 1280));
    }
    check_normals(&d, TUNNEL * 2, SUN_PIECES * 2, 0);
    for (i = TUNNEL * 2; i < SUN_PIECES * 2; i++)       /* a face looks to the side that it looked to before */
    {
        CHECK(sides(&d, faces + i * FACE_SIZE, &room[SUN], ptr(&room[SUN], T(&room[SUN]) + T_FACES) + i * FACE_SIZE) >= 0);
    }
    for (node = ptr(&d, ptr(&d, T(&d) + T_TREES)); g32(&d, node + 0x10) != 2000; node += NODE_SIZE)      /* the cut floors came in nodes over it */
    {
        CHECK(node < ptr(&d, ptr(&d, T(&d) + T_TREES) + 4));
    }
    leaf = ptr(&d, node + 0x18);
    for (i = 0; i < 2; i++)     /* the tunnel is up to 2000 in front of the plane, and the hall 5003 behind it */
    {
        CHECK(place_is(&d, leaf + 0x10 + i * 12, -GROWN, 191 - GROWN, -GROWN) && place_is(&d, leaf + 0x16 + i * 12, SUN_X + GROWN, 1471 + GROWN, 1280 + GROWN));
        CHECK((g16(&d, node + 0x24 + i * 4) == 2000 + GROWN) && (g16(&d, node + 0x26 + i * 4) == -5003 - GROWN));
        CHECK((g16(&d, leaf + 6 + i * 0x28) > 2100 + GROWN) && (g16(&d, leaf + 6 + i * 0x28) < 2300 + GROWN));     /* half the tunnel's diagonal is 2191 */
    }

    scenario = "its doorway leads to conecte1, and back";
    p = ptr(&d, T(&d) + T_PORTALS);
    CHECK((g32(&d, p) == 1) && name_is(&d, p + 4, "conecte1,2") && (g32(&d, p + 4 + 0x10) == 4) && (g32(&d, p + 4 + 0x14) == hash_unit("conecte1")));
    CHECK(place_is(&d, p + 4 + 0x18, SUN_X, 257, 0) && place_is(&d, p + 4 + 0x20, SUN_X, 1405, 1280));
    CHECK(place_is(&d, p + 4 + 0x2C, SUN_X, 257, 0) && place_is(&d, p + 4 + 0x2C + 5 * 8, SUN_X, 328, 1280));
    for (i = DOORWAY * 2; i < TUNNEL * 2; i++)
    {
        int off = g16(&d, faces + i * FACE_SIZE + 10);

        signal = ptr(&d, T(&d) + T_SIGNALS) + off;
        CHECK((i < DOORWAY * 2 + 2) ? ((g32(&d, signal) == 1) && (g32(&d, signal + 4) == 4) && name_is(&d, signal + 20, "conecte1,2") && (signal + 40 == ptr(&d, 0xD4))) : (off == -1));
    }
    CHECK(leads_to(&host, 0, "forge6,4", "forge6"));

    scenario = "its objects have numbers of their own, also in the scripts";
    CHECK((intro_of(&d, 6454) == find_intro(&d, "one", 1)) && (intro_of(&d, 6455) == find_intro(&d, "two", 1)) && (intro_of(&d, 6455) != 0));
    CHECK(g32(&d, ptr(&d, ptr(&d, find_event(&d, 1) + E_OBJECTS)) + 8) == 6455);

    scenario = "the music of its area, which hears when he uses the forge";
    CHECK(name_is(&d, ptr(&d, L_MUSIC), "pl"));
    CHECK((words_of(&d, -1, E_ACTIONS, 0, w, COUNT(w)) == COUNT(solved)) && (memcmp(w, solved, sizeof(solved)) == 0));
    check_bowl(&d);
    drm_free(&d);
    drm_free(&host);
}

static void test_water_forge(void)
{
    static const short shorter[] = { DO, TIMER(50), PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, MUSIC_SOLVED, TIMER(150), GAME, ATTR(ATTR_WAITFORVOICEDONE), END, TIMER(1), DONE };
    static const short press[] =
    {
        IF, OBJ(0), ATTR(ATTR_POSITION), ATTR(ATTR_CYLINDER), 320, 640, PLAYER, ATTR(ATTR_POSITION), AND, PLAYER, ATTR(ATTR_FULL_HEALTH), NUM(1), AND,
        GAME, ATTR(ATTR_KEYPAD), NUM(32), AND, VARIABLE(2, 0), NUM(0), AND, PLAYER, ATTR(ATTR_ABILITY), NUM(3), AND, PLAYER, ATTR(ATTR_MATERIAL), NUM(1), AND, ENDIF
    };
    char report[200];
    short w[64];
    Drm d;

    scenario = "the Water Forge waits for the line, and not longer, and the music hears of the strike";
    make_rooms();
    CHECK(uncut_water_forge(give, take, NULL, report, sizeof(report)) && (files == 1) && (strcmp(made[0].path, "\\kain2\\area\\aluka\\bin\\aluka47.drm") == 0));
    CHECK(level_load(&d, made[0].data, made[0].size));
    CHECK((words_of(&d, -1, E_ACTIONS, 0, w, COUNT(w)) == COUNT(shorter)) && (memcmp(w, shorter, sizeof(shorter)) == 0));

    scenario = "he can press at the Water Forge from as far as at the others, and with their checks";
    CHECK((words_of(&d, 1, E_CONDITIONS, 0, w, COUNT(w)) == COUNT(press)) && (memcmp(w, press, sizeof(press)) == 0));
    drm_free(&d);
}

/* --- rooms that are not as expected --- */

static long terrain(int r) { return T(&room[r]); }
static long portal(int r) { return ptr(&room[r], terrain(r) + T_PORTALS) + 4; }
static void no_file(int r) { snprintf(missing, sizeof(missing), "%s.drm", room_name[r]); }
static void other_corner(int y) { p16(&room[SUN], ptr(&room[SUN], terrain(SUN) + T_VERTICES) + (TUNNEL * 4 + 1) * VERTEX_SIZE + 2, y); }
static void other_press(int word) { p16(&room[WATER], ptr(&room[WATER], ptr(&room[WATER], ptr(&room[WATER], find_event(&room[WATER], 1) + E_CONDITIONS)) + 4) + word * 2, 99); }
static void no_marker(int k) { p32(&room[WATER], ptr(&room[WATER], terrain(WATER) + 0x0C) + k * INTRO_SIZE + 0x10, 9); }
static void no_scene(int r) { p16(&room[r], find_event(&room[r], -1), 7); }
static void no_object(int k) { p32(&room[SUN], ptr(&room[SUN], terrain(SUN) + 0x0C) + k * INTRO_SIZE + 0x10, 9); }
static void high_bowl(int z)
{
    int i;

    for (i = 4; i < (1 + STEP * ROUND) * 4; i++)
    {
        p16(&room[SUN], ptr(&room[SUN], terrain(SUN) + T_VERTICES) + i * VERTEX_SIZE + 4, z);
    }
}
#define NO_BOWL         "forge6's bowl isn't as expected"
#define WATER_SCENE     "the Lost Levels' aluka47 is not as expected (Load Lost Levels makes it)"

static const struct
{
    const char *name;
    Builder build;
    void (*change)(int value);
    int value;
    const char *why;
} refusals[] =
{
    { "no forge6", uncut_sunlight_forge, no_file, SUN, "the Lost Levels' forge6 for it isn't there (Load Lost Levels makes it)" },
    { "another corner at the tunnel's end", uncut_sunlight_forge, other_corner, 200, "forge6's doorway isn't as expected (vertex 365)" },
    { "the Sunlight Forge without its scene", uncut_sunlight_forge, no_scene, SUN, "forge6 isn't laid out as expected" },
    { "a forge without its bowl", uncut_sunlight_forge, high_bowl, 3000, NO_BOWL },
    { "a forge without its marker", uncut_sunlight_forge, no_object, 2, NO_BOWL },
    { "a forge without its camera", uncut_sunlight_forge, no_object, 3, NO_BOWL },
    { "a forge without the camera's target", uncut_sunlight_forge, no_object, 4, NO_BOWL },
    { "no Water Forge", uncut_water_forge, no_file, WATER, WATER_SCENE },
    { "a Water Forge without its scene", uncut_water_forge, no_scene, WATER, WATER_SCENE },
    { "a Water Forge that asks for another place", uncut_water_forge, other_press, 5, WATER_SCENE },
    { "a Water Forge without its marker", uncut_water_forge, no_marker, 1, WATER_SCENE },
};

static void test_refusals(void)
{
    char report[200];
    int i;

    for (i = 0; i < COUNT(refusals); i++)
    {
        scenario = refusals[i].name;
        make_rooms();
        refusals[i].change(refusals[i].value);
        CHECK(!refusals[i].build(give, take, NULL, report, sizeof(report)) && (files == 0));
        CHECK(strcmp(report, refusals[i].why) == 0);
    }
}

int main(void)
{
    int r;

    test_sunlight_forge();
    test_water_forge();
    test_refusals();
    make_rooms();
    for (r = 0; r < ROOMS; r++)
    {
        drm_free(&room[r]);
    }
    puts("PASS forges");
    return 0;
}
