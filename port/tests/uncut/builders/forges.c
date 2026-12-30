/* uncut_sunlight_forge.c, uncut_water_forge.c and uncut_huba16.c with invented rooms: the
 * Sunlight Forge's doorway and its numbers, the wait of the forges' scenes, and the health
 * upgrade with its scene. */
#include "uncut_forges.h"
#include "uncut_huba16.h"
#include "../../common/check.h"
#include "../common/small_room.h"

#include <math.h>

/* --- the files --- */

enum { SUN, OLD, CORRIDOR, LEDGE, DONOR, WATER, ROOMS };

static const char *const room_name[ROOMS] = { "forge6", "bonus1", "conecte1", "huba16", "huba18", "aluka47" };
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

enum { SUN_X = 4000, SUN_PIECES = 11, FAR_FACES = 2 };

static const short sun_scene[] = { DO, TIMER(25), PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, TIMER(355), DONE };

static void make_sunlight_forge(void)
{
    /* bonus1's doorway is narrower at its top */
    static const short door[6][2] = { { 2000, 500 }, { 3148, 500 }, { 3077, 1780 }, { 2000, 500 }, { 3077, 1780 }, { 2071, 1780 } };
    static const SmallObject object[] = { { "one", 1, 1312, { 1, 2, 3 }, 0 }, { "two", 1, 1313, { 4, 5, 6 }, 0 } };
    static const Piece4 old_piece[] = { { { { -700, 2000, 500 }, { -700, 3148, 500 }, { -700, 3148, 1780 }, { -700, 2000, 1780 } }, 4, "conecte1,2" } };
    static const Piece4 corridor_piece[] = { { { { 0, 0, 0 }, { 0, 1148, 0 }, { 0, 1148, 1280 }, { 0, 0, 1280 } }, 2, "bonus1,4" } };
    static const SmallRoom old = { "bonus1", 0, old_piece, 1, NULL, 0, 0, 0 }, corridor = { "conecte1", 0, corridor_piece, 1, NULL, 0, 0, 0 };
    Piece4 piece[SUN_PIECES] =
    {
        { { { -1000, 0, 0 }, { -1000, 600, 0 }, { -1000, 600, 600 }, { -1000, 0, 600 } }, 0, NULL },
        { { { SUN_X, 1400, 0 }, { SUN_X, 260, 0 }, { SUN_X, 260, 1100 }, { SUN_X, 1400, 1100 } }, 8, NULL },
        { { { SUN_X, 1400, 100 }, { SUN_X, 260, 100 }, { SUN_X, 260, 1100 }, { SUN_X, 1400, 1100 } }, 9, NULL },
    };
    SmallRoom forge = { "forge6", 0, piece, SUN_PIECES, object, COUNT(object), 0, 0 };
    Drm *d = &room[SUN];
    long node, record, i;

    for (i = 0; i < 8; i++)
    {
        const short *a = mouth[i], *b = mouth[(i + 1) % 8];

        piece[3 + i] = (Piece4){ { { 0, a[0], a[1] }, { SUN_X, a[0], a[1] }, { SUN_X, b[0], b[1] }, { 0, b[0], b[1] } }, 0, NULL };
    }
    small_room(d, &forge);
    p32(d, ptr(d, T(d) + T_PORTALS), 0);                /* the Remaster took the doorway away */
    for (i = 2; i < 6; i++)
    {
        p16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + 10, -1);
    }
    spectral_normals(d);
    node = split_group(d, ptr(d, T(d) + T_TREES), FAR_FACES);
    p16(d, node + 8, 4096);                           /* the plane x = 2000 */
    p32(d, node + 0x10, 2000);
    event_object(d, add_event(d, 1), EVENT_ID_INSTANCE, 0, hash_unit("forge6"), 1313);
    add_action(d, add_event(d, -1), NULL, 0, sun_scene, COUNT(sun_scene), NULL);

    d = &room[OLD];
    small_room(d, &old);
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

static const short scene_if[] = { IF, OBJ(3), ATTR(ATTR_CROSSED), NUM(1), AND, ENDIF };
static const short scene_do[] = { DO, CAMERA_PATH(1), OBJ(0), ATTR(ATTR_CALL), END, VOICE(402), DONE };
static const PathKey swing[] = { { 30, { 0, 0, 0 } }, { 0, { 100, 0, 50 } } };

static void make_upgrade(void)
{
    static const SmallObject ledge_object[] = { { "raziel", 0, 3280, { 0, 0, 0 }, 0 }, { "EAGGOTS", 0, 3290, { -500, -500, 0 }, 0 } };
    static const SmallObject donor_object[] =
    {
        { "healthu", 1, 90, { 3000, 2000, 700 }, 0 }, { "campath", 1, 91, { 4000, 2000, 900 }, 0 }, { "marker", 1, 92, { 3000, 7000, 458 }, 0 },
    };
    static const SmallRoom ledge = { "huba16", 0, NULL, 0, ledge_object, COUNT(ledge_object), 0, 1 };
    static const SmallRoom donor = { "huba18", 0, NULL, 0, donor_object, COUNT(donor_object), 0, 0 };
    Drm *d = &room[DONOR];
    long unit = hash_unit("huba18"), camera, ev;
    int i;
    small_room(&room[LEDGE], &ledge);
    small_room(d, &donor);
    camera = ptr(d, T(d) + 0x0C) + INTRO_SIZE;
    put_path(d, camera, "campath", 1, 91, donor_object[1].at, swing, COUNT(swing));
    ev = add_event(d, 6);
    for (i = 0; i < 3; i++)
    {
        event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 90 + i);
    }
    event_object(d, ev, EVENT_ID_EVENT, 1, -9233, 0);
    add_action(d, ev, scene_if, COUNT(scene_if), scene_do, COUNT(scene_do), NULL);
}

/* fresh rooms, each with its own noise as the block */
static void make_water_forge(void)
{
    static const Piece4 piece[] = { { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 100, 0 }, { 0, 100, 0 } }, 0, NULL } };
    static const SmallRoom forge = { "aluka47", 0, piece, 1, NULL, 0, 0, 0 };
    static const short scene[] = { DO, TIMER(50), PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, TIMER(330), TIMER(1), DONE };

    small_room(&room[WATER], &forge);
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
    make_upgrade();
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
    for (i = 6 * 3; i < SUN_PIECES * 2 * 3; i++)
    {
        /* bonus1's doorway is 1743 further in y, and 500 higher. Its sides lean by 71 on 1280. */
        corner(&d, faces + i / 3 * FACE_SIZE, i % 3, at);
        CHECK((at[0] != SUN_X) || ((at[1] >= 257) && (at[1] <= 1405) && ((at[2] != 1280) || ((at[1] >= 328) && (at[1] <= 1334)))));
        CHECK((at[0] != SUN_X) || (at[2] == 0) || (at[2] == 1280) || (labs((at[1] - 257) * 1280L - at[2] * 71L) <= 1280) ||
            (labs((1405 - at[1]) * 1280L - at[2] * 71L) <= 1280));
    }
    check_normals(&d, 6, SUN_PIECES * 2, 0);
    for (i = 6; i < SUN_PIECES * 2; i++)       /* a face looks to the side that it looked to before */
    {
        CHECK(sides(&d, faces + i * FACE_SIZE, &room[SUN], ptr(&room[SUN], T(&room[SUN]) + T_FACES) + i * FACE_SIZE) >= 0);
    }
    node = ptr(&d, ptr(&d, T(&d) + T_TREES));
    leaf = node + NODE_SIZE + LEAF_SIZE;
    for (i = 0; i < 2; i++)     /* the tunnel is up to 2000 in front of the plane, and the far wall 3000 behind it */
    {
        CHECK(place_is(&d, leaf + 0x10 + i * 12, 0, 191, 0) && place_is(&d, leaf + 0x16 + i * 12, SUN_X, 1471, 1280));
        CHECK((g16(&d, node + 0x24 + i * 4) == 2000) && (g16(&d, node + 0x26 + i * 4) == -3000));
        CHECK((g16(&d, leaf + 6 + i * 0x28) > 2100) && (g16(&d, leaf + 6 + i * 0x28) < 2300));     /* half the tunnel's diagonal is 2191 */
    }

    scenario = "its doorway leads to conecte1, and back";
    p = ptr(&d, T(&d) + T_PORTALS);
    CHECK((g32(&d, p) == 1) && name_is(&d, p + 4, "conecte1,2") && (g32(&d, p + 4 + 0x10) == 4) && (g32(&d, p + 4 + 0x14) == hash_unit("conecte1")));
    CHECK(place_is(&d, p + 4 + 0x18, SUN_X, 257, 0) && place_is(&d, p + 4 + 0x20, SUN_X, 1405, 1280));
    CHECK(place_is(&d, p + 4 + 0x2C, SUN_X, 257, 0) && place_is(&d, p + 4 + 0x2C + 5 * 8, SUN_X, 328, 1280));
    for (i = 2; i < 6; i++)
    {
        int off = g16(&d, faces + i * FACE_SIZE + 10);

        signal = ptr(&d, T(&d) + T_SIGNALS) + off;
        CHECK((i < 4) ? ((g32(&d, signal) == 1) && (g32(&d, signal + 4) == 4) && name_is(&d, signal + 20, "conecte1,2") && (signal + 40 == ptr(&d, 0xD4))) : (off == -1));
    }
    CHECK(leads_to(&host, 0, "forge6,4", "forge6"));

    scenario = "its objects have numbers of their own, also in the scripts";
    CHECK((intro_of(&d, 6454) == find_intro(&d, "one", 1)) && (intro_of(&d, 6455) == find_intro(&d, "two", 1)) && (intro_of(&d, 6455) != 0));
    CHECK(g32(&d, ptr(&d, ptr(&d, find_event(&d, 1) + E_OBJECTS)) + 8) == 6455);

    scenario = "the music of its area, which hears when he uses the forge";
    CHECK(name_is(&d, ptr(&d, L_MUSIC), "pl"));
    CHECK((words_of(&d, -1, E_ACTIONS, 0, w, COUNT(w)) == COUNT(solved)) && (memcmp(w, solved, sizeof(solved)) == 0));
    drm_free(&d);
    drm_free(&host);
}

static void test_water_forge(void)
{
    static const short shorter[] = { DO, TIMER(50), PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, MUSIC_SOLVED, TIMER(150), GAME, ATTR(ATTR_WAITFORVOICEDONE), END, TIMER(1), DONE };
    char report[200];
    short w[64];
    Drm d;

    scenario = "the Water Forge waits for the line, and not longer, and the music hears of the strike";
    make_rooms();
    CHECK(uncut_water_forge(give, take, NULL, report, sizeof(report)) && (files == 1) && (strcmp(made[0].path, "\\kain2\\area\\aluka\\bin\\aluka47.drm") == 0));
    CHECK(level_load(&d, made[0].data, made[0].size));
    CHECK((words_of(&d, -1, E_ACTIONS, 0, w, COUNT(w)) == COUNT(shorter)) && (memcmp(w, shorter, sizeof(shorter)) == 0));
    drm_free(&d);
}

static void test_upgrade(void)
{
    static const char *const path[] = { "huba\\bin\\huba16.drm" };
    short w[64];
    Drm d;
    long it, ev, list, keys;
    int i;

    scenario = "the health upgrade is on huba16's ledge";
    build(uncut_huba16, path, COUNT(path), "EAGGOTS is a health upgrade (healthu), with huba18's scene as event 2");
    CHECK(level_load(&d, made[0].data, made[0].size));
    it = find_intro(&d, "healthu", 0);
    CHECK((it != 0) && place_is(&d, it + 0x20, 11712, -8463, 4800) && (g16(&d, it + 0x1C) == 512) && (g32(&d, it + 0x14) == 6453));
    CHECK(has_object(&d, "healthu") && (find_intro(&d, "raziel", 0) != 0) && (find_intro(&d, "EAGGOTS", 0) == 0));

    /* 225 degrees around the upgrade. 242 is its height over huba18's floor. What is 5000 away comes to 2800. */
    scenario = "its scene is around it";
    it = find_intro(&d, "campath", 1);
    keys = ptr(&d, ptr(&d, ptr(&d, it + 0x38)));
    CHECK((g32(&d, it + 0x14) == 6462) && place_is(&d, it + 0x20, 11712 - 707, -8463 - 707, 4800 + 242 + 200));
    CHECK(place_is(&d, keys + 2, 11712 - 707, -8463 - 707, 4800 + 242 + 200) && place_is(&d, keys + 0x22, 11712 - 778, -8463 - 778, 4800 + 242 + 250));
    it = find_intro(&d, "marker", 1);
    CHECK((g32(&d, it + 0x14) == 6463) && place_is(&d, it + 0x20, 11712 + 1980, -8463 - 1980, 4800));

    scenario = "its event";
    ev = find_event(&d, 2);
    CHECK((g32(&d, ptr(&d, L_EVENTS)) == 2) && (find_event(&d, 1) != 0) && (g16(&d, ev + 2) == 4) && (d.body[ev + 4] == 1));
    list = ptr(&d, ev + E_OBJECTS);
    for (i = 0; i < 4; i++)
    {
        static const long id[4] = { 6453, 6462, 6463, 0 };
        long ob = ptr(&d, list + i * 4);

        CHECK((g16(&d, ob) == ((i < 3) ? EVENT_ID_INSTANCE : EVENT_ID_EVENT)) && (g32(&d, ob + 8) == id[i]));
        CHECK(g32(&d, ob + 4) == ((i < 3) ? hash_unit("huba16") : -9233));
    }
    CHECK((words_of(&d, 2, E_CONDITIONS, 0, w, COUNT(w)) == COUNT(scene_if)) && (memcmp(w, scene_if, sizeof(scene_if)) == 0));
    CHECK((words_of(&d, 2, E_ACTIONS, 0, w, COUNT(w)) == COUNT(scene_do)) && (memcmp(w, scene_do, sizeof(scene_do)) == 0));
    drm_free(&d);
}

/* --- rooms that are not as expected --- */

static long terrain(int r) { return T(&room[r]); }
static long portal(int r) { return ptr(&room[r], terrain(r) + T_PORTALS) + 4; }
static void no_file(int r) { snprintf(missing, sizeof(missing), "%s.drm", room_name[r]); }
static void other_corner(int y) { p16(&room[SUN], ptr(&room[SUN], terrain(SUN) + T_VERTICES) + (3 * 4 + 1) * VERTEX_SIZE + 2, y); }
static void no_scene(int r) { p16(&room[r], find_event(&room[r], -1), 7); }
static void other_upgrade(int num) { p32(&room[DONOR], ptr(&room[DONOR], terrain(DONOR) + 0x0C) + 0x10, num); }
static void other_kind(int type) { p16(&room[DONOR], ptr(&room[DONOR], ptr(&room[DONOR], find_event(&room[DONOR], 6) + E_OBJECTS)), type); }
static void two_events(int number) { add_event(&room[DONOR], number); }
static void more_objects(int count) { int i; for (i = 4; i < count; i++) event_object(&room[DONOR], find_event(&room[DONOR], 6), EVENT_ID_EVENT, i, 1, 0); }

#define WATER_SCENE     "the Lost Levels' aluka47 is not as expected (Load Lost Levels makes it)"
#define SCENE           "huba18's health upgrade scene isn't as expected"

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
    { "another corner at the tunnel's end", uncut_sunlight_forge, other_corner, 200, "forge6's doorway isn't as expected (vertex 13)" },
    { "the Sunlight Forge without its scene", uncut_sunlight_forge, no_scene, SUN, "forge6 isn't laid out as expected" },
    { "no Water Forge", uncut_water_forge, no_file, WATER, WATER_SCENE },
    { "a Water Forge without its scene", uncut_water_forge, no_scene, WATER, WATER_SCENE },
    { "huba18 has another upgrade", uncut_huba16, other_upgrade, 2, "huba18's health upgrade isn't as expected" },
    { "huba18's event does not have the upgrade", uncut_huba16, other_kind, EVENT_ID_EVENT, SCENE },
    { "huba18 has two events", uncut_huba16, two_events, 7, SCENE },
    { "huba18's event has 9 objects", uncut_huba16, more_objects, 9, SCENE },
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

    scenario = "8 objects are not too many";
    make_rooms();
    more_objects(8);
    CHECK(uncut_huba16(give, take, NULL, report, sizeof(report)));
}

int main(void)
{
    int r;

    test_sunlight_forge();
    test_water_forge();
    test_upgrade();
    test_refusals();
    make_rooms();
    for (r = 0; r < ROOMS; r++)
    {
        drm_free(&room[r]);
    }
    puts("PASS forges");
    return 0;
}
