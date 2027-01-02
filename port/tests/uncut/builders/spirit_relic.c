/* uncut_spirit_relic.c: the Spirit Glyph's relic from the six of the disc. All files are small ones of the test's own. Each relic is a
 * grey stone with a white mark for its sign, and April's menu has the same marks. Only the names, the places of the palettes and the
 * layouts are the game's. The game's loader (RESOLVE.c) reads the objects that come out. */
#include "common.h"
#include "Game/LOAD3D.h"

#include "uncut_reaver_icons.h"
#include "uncut_spirit_relic.h"
#include "../common/level_image.h"
#include "../common/object_files.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { SIDE = 128, HEADER = 36, STONE = 8, WHITE = 15, ICON_W = 64, ICON_H = 31, SHEET_W = 16, SHEET_H = 256, SPIRIT = 4 };
enum { RECORDS = 256, APRIL_RECORD = 56, APRIL_RECORDS = 30, SPARKS = 254 };

/* --- the files --- */

enum { RELICS = 6, FIRE = 0, FIRE_DRM = RELICS, PARTICLE, SHEET, MENU, APRIL_PARTICLE, FILES };

static const struct { const char *name; int clut, width, height, icon; } relic[RELICS] =
{
    { "gfire", 0x2021, 32, 161, 2 }, { "gforce", 0x30E1, 32, 256, 5 }, { "gsnlght", 0x2021, 32, 145, 0 }, { "gstone", 0x2061, 32, 146, 3 },
    { "gsound", 0x0122, 48, 256, 6 }, { "gwater", 0x2060, 32, 146, 1 }
};

typedef struct { char path[64]; int april; unsigned char *data; long size; } File;

static File source[FILES];
static File served[3];
static int served_count;

static File *new_file(int i, const char *name, const char *ending, int april, long size)
{
    File *f = &source[i];

    free(f->data);
    snprintf(f->path, sizeof(f->path), "\\kain2\\object\\%s\\%s.%s", name, name, ending);
    f->april = april;
    f->size = size;
    f->data = calloc(1, size);
    CHECK(f->data != NULL);

    return f;
}

static unsigned char *new_texture(int i, const char *name, int april, int width, int height)
{
    unsigned char *data = new_file(i, name, "crm", april, HEADER + width * height * 2)->data;

    put16(data + HEADER - 8, width);
    put16(data + HEADER - 4, height);

    return data + HEADER;
}

static void put_texel(unsigned char *rows, int width, int x, int y, int index)
{
    unsigned char *at = &rows[y * width * 2 + x / 2];

    *at = (unsigned char)((x & 1) ? (*at & 0x0F) | (index << 4) : (*at & 0xF0) | index);
}

static int get_texel(const unsigned char *rows, int width, int x, int y)
{
    return (rows[y * width * 2 + x / 2] >> ((x & 1) * 4)) & 15;
}

/* 16 greys: colour n is n * 2 of 31 */
static void put_palette(unsigned char *rows, int width, int x, int y)
{
    int i;

    for (i = 0; i < 16; i++)
    {
        put16(&rows[(y * width + x + i) * 2], i * 2 * 0x421 + (i == 0));
    }
}

/* Six places round the middle of a relic, in its texels. The sign of each relic has marks at all but one of them, so one relic alone has clean
 * stone there. All six have a mark below. The Spirit Glyph's sign is a square in the middle */
enum { PLACES = 6, HALF_WIDTH = 11, HALF_HEIGHT = 15, SMALL = 4, MIDDLE_X = 64, BELOW = 26 };
#define MIDDLE_Y 62.5

static void place_of(int place, double at[2])
{
    at[0] = 26 * cos(place * 3.14159265 / 3);
    at[1] = 26 * sin(place * 3.14159265 / 3);
}

static int is_marked(int icon, double x, double y)
{
    int i, marked = (fabs(x) < SMALL) && (fabs(y - BELOW) < SMALL);

    if (icon == SPIRIT)
    {
        return (fabs(x) < HALF_WIDTH) && (fabs(y) < HALF_HEIGHT);
    }

    for (i = 0; i < PLACES; i++)
    {
        double at[2];

        place_of(i, at);
        marked |= (i != ((icon > SPIRIT) ? icon - 1 : icon)) && (fabs(x - at[0]) < SMALL) && (fabs(y - at[1]) < SMALL);
    }

    return marked;
}

/* an object of the game's file form, with room for `size` bytes after its header */
static Drm *new_object(const char *name)
{
    static Drm d;
    long at;

    memset(&d, 0, sizeof(d));
    append(&d, sizeof(Object));
    at = append(&d, 12);
    memcpy(d.body + at, name, strlen(name));
    point_at(&d, offsetof(Object, name), at);

    return &d;
}

static long give(Drm *d, long field, long size)
{
    const long at = append(d, size);

    point_at(d, field, at);

    return at;
}

static void save(int i, Drm *d, const char *name, int april)
{
    long size;
    unsigned char *data = drm_save(d, &size);

    CHECK(!d->bad && (data != NULL));
    memcpy(new_file(i, name, "drm", april, size)->data, data, size);
    free(data);
    drm_free(d);
}

static void make_objects(void)
{
    Drm *d = new_object("gfire___");
    long list, data, effects, i;

    list = give(d, offsetof(Object, modelList), 8);
    give(d, list, sizeof(Model));
    give(d, list + 4, sizeof(Model));
    data = give(d, offsetof(Object, data), sizeof(PhysObCollectibleProperties));
    effects = give(d, offsetof(Object, effectList), 3 * sizeof(ObjectEffect));
    give(d, offsetof(Object, soundData), 16);
    p16(d, offsetof(Object, numModels), 2);
    p16(d, offsetof(Object, numberOfEffects), 3);
    p32(d, offsetof(Object, oflags2), 0x30004);
    p16(d, offsetof(Object, vramSize) + 4, relic[FIRE].width);
    p16(d, offsetof(Object, vramSize) + 6, relic[FIRE].height);
    p16(d, data + offsetof(PhysObCollectibleProperties, collectClass), 3);
    p16(d, data + offsetof(PhysObCollectibleProperties, collectValue), 0x777);
    p32(d, data + offsetof(PhysObCollectibleProperties, distance), 123);

    for (i = 0; i < 12; i++)
    {
        d->body[effects + i] = (unsigned char)(0x21 + i);
    }

    save(FIRE_DRM, d, "gfire", 0);

    /* the disc's effects: each byte tells its place */
    d = new_object("particle");
    data = give(d, offsetof(Object, data), sizeof(GenericFXObject));
    list = give(d, data, RECORDS * sizeof(GenericParticleParams));

    for (i = 0; i < RECORDS * (long)sizeof(GenericParticleParams); i++)
    {
        d->body[list + i] = (unsigned char)(i * 7 + i / 256);
    }

    save(PARTICLE, d, "particle", 0);

    /* April's: a word, and shorts for the accelerations. The numbers are the test's own */
    d = new_object("particle");
    data = give(d, offsetof(Object, data), sizeof(GenericFXObject));
    list = give(d, data, APRIL_RECORDS * APRIL_RECORD);

    for (i = 0; i < 2; i++)
    {
        const long at = list + ((i == 0) ? 24 : 5) * APRIL_RECORD;
        const int n = (int)i * 50;
        int k;

        p16(d, at + 4, 201 + n);            /* size */
        d->body[at + 6] = 1;                /* it starts with the object */
        p16(d, at + 8, 11);                 /* radius */
        p16(d, at + 10, 0x0303);            /* segments */
        p16(d, at + 12, 31 + n);            /* direction */
        p16(d, at + 14, 32 + n);
        p16(d, at + 16, -33 - n);
        p16(d, at + 20, -2);                /* acceleration */
        p16(d, at + 22, 3);
        p16(d, at + 24, -4 - n);
        p32(d, at + 28, 0x00AABBCC);        /* colours */
        p32(d, at + 32, 0x05010203);

        for (k = 36; k < APRIL_RECORD; k += 2)
        {
            p16(d, at + k, 1000 + k + n);
        }
    }

    save(APRIL_PARTICLE, d, "particle", 1);

    d = new_object("glphicon");
    data = give(d, offsetof(Object, data), 12 + 8 * 16);

    for (i = 0; i < 8 * 4; i++)
    {
        p32(d, data + 12 + i * 4, 0x010203 * (i + 1));
    }

    save(MENU, d, "glphicon", 1);
}

static void make_files(void)
{
    unsigned char *rows = new_texture(SHEET, "glphicon", 1, SHEET_W, SHEET_H);
    int i, x, y;

    for (i = 0; i < 8; i++)
    {
        put_palette(rows, SHEET_W, 0, 255 - i);

        for (y = 0; y < ICON_H; y++)
        {
            for (x = 0; (i < 7) && (x < ICON_W); x++)
            {
                put_texel(rows, SHEET_W, x, i * ICON_H + y, is_marked(i, (x + 0.5 - 32) * 88 / ICON_W, (y + 0.5 - 15.5) * 88 / ICON_H) ? WHITE : 0);
            }
        }
    }

    for (i = 0; i < RELICS; i++)
    {
        const int width = relic[i].width;

        rows = new_texture(i, relic[i].name, 0, width, relic[i].height);
        memset(rows, 0xEE, width * relic[i].height * 2);

        for (y = 0; y < SIDE; y++)
        {
            for (x = 0; x < SIDE; x++)
            {
                put_texel(rows, width, x, y, is_marked(relic[i].icon, x + 0.5 - MIDDLE_X, y + 0.5 - MIDDLE_Y) ? WHITE : STONE);
            }
        }

        put_palette(rows, width, (relic[i].clut & 63) * 16 - 512, relic[i].clut >> 6);
    }

    make_objects();
}

/* --- the builder --- */

static unsigned char *read_file(int april, const char *path, long *length)
{
    int i;

    for (i = 0; (i < FILES) && ((source[i].april != april) || (strcmp(source[i].path, path) != 0)); i++)
    {
    }

    CHECK(i < FILES);

    return copy_of(source[i].data, source[i].size, length);
}

static unsigned char *read_main(void *ctx, const char *path, long *size) { (void)ctx; return read_file(0, path, size); }
static unsigned char *read_april(void *ctx, const char *path, long *size) { (void)ctx; return read_file(1, path, size); }

static void add_file(void *ctx, const char *path, const unsigned char *data, long length)
{
    File *f = &served[served_count++];

    (void)ctx;
    CHECK(served_count <= COUNT(served));
    snprintf(f->path, sizeof(f->path), "%s", path);
    f->data = copy_of(data, length, &f->size);
}

static char report[200];

static void forget(void)
{
    while (served_count > 0)
    {
        free(served[--served_count].data);
    }
}

static int build(const unsigned char *skin)
{
    int made;

    forget();
    made = uncut_spirit_relic(read_main, read_april, add_file, NULL, skin, report, sizeof(report));
    CHECK(served_count == made * 2);

    return made;
}

/* the colour of the relic's texel, from the middle of its sign */
static int at_sign(double x, double y)
{
    return get_texel(served[1].data + HEADER, 32, (int)floor(MIDDLE_X + x), (int)floor(MIDDLE_Y + y));
}

/* a sign with its middle at x, y: dark along its upper edge inside, white under the lower one, and a floor a little darker */
static void check_cut(double x, double y, double half_width, double half_height)
{
    CHECK((at_sign(x, y) < STONE) && (at_sign(x, y) >= STONE - 2));
    CHECK(at_sign(x, y - half_height + 1) < STONE - 3);
    CHECK((at_sign(x, y + half_height + 0.5) > STONE + 4) && (at_sign(x, y + half_height + 4) == STONE));
    CHECK((at_sign(x, y - half_height - 3) == STONE) && (at_sign(x + half_width + 3, y) == STONE) && (at_sign(x - half_width - 3, y) == STONE));
}

static void test_signs(void)
{
    static unsigned char skin[SPIRIT_SKIN_SIDE * SPIRIT_SKIN_SIDE * 4];
    const unsigned char *fire = source[FIRE].data;
    double at[2];
    int i, x, y;

    scenario = "the sign of April's menu, cut into clean stone";
    CHECK(build(NULL) && (strcmp(report, "the Spirit Glyph's relic, with the sign of April's menu") == 0));
    CHECK((strcmp(served[0].path, UNCUT_ISPIRIT_DRM) == 0) && (strcmp(served[1].path, UNCUT_ISPIRIT_CRM) == 0));
    check_cut(0, 0, HALF_WIDTH, HALF_HEIGHT);

    for (i = 0; i < PLACES; i++)
    {
        place_of(i, at);

        for (y = -SMALL; y <= SMALL; y++)
        {
            CHECK(at_sign(at[0], at[1] + y) == STONE);      /* nothing of the six signs is left */
        }
    }

    CHECK(at_sign(0, BELOW) == WHITE);      /* no relic has clean stone here */

    scenario = "the texture has the picture and its palette, and no flame";
    CHECK(served[1].size == HEADER + 32 * 129 * 2);
    CHECK((served[1].data[HEADER - 8] == 32) && (served[1].data[HEADER - 4] == 129));
    CHECK(memcmp(served[1].data + HEADER + (128 * 32 + 16) * 2, fire + HEADER + (128 * 32 + 16) * 2, 32) == 0);

    scenario = "the Remaster's sign comes before April's";
    memset(skin, 200, sizeof(skin));

    for (y = 0; y < 40; y++)
    {
        for (x = 0; x < 40; x++)
        {
            memset(&skin[((160 + y) * SPIRIT_SKIN_SIDE + 240 + x) * 4], 10, 3);
            memset(&skin[((236 + y) * SPIRIT_SKIN_SIDE + 72 + x) * 4], 10, 3);
        }
    }

    CHECK(build(skin) && (strcmp(report, "the Spirit Glyph's relic, with the sign of the Remaster") == 0));
    check_cut(1.2, -23.2, 6.1, 6.1);        /* 0.305 texels for a pixel of the skin */
    CHECK((at_sign(0, 0) == STONE) && (at_sign(0, 14) == STONE));
    CHECK(at_sign(-50, -4.5) == STONE);     /* the other one is over the ring */
}

static void test_object(void)
{
    const PhysObCollectibleProperties *data;
    Object *object;
    int i;

    scenario = "the pickup is the disc's relic with April's name";
    CHECK(build(NULL));
    object = (Object *)served[0].data;
    LOAD_RelocBinaryData((long *)served[0].data, served[0].size);
    CHECK((memcmp(object->name, "ispirit_", 8) == 0) && (object->numModels == 1));
    CHECK((object->oflags2 == 0x30000) && (object->vramSize.w == 32) && (object->vramSize.h == 129));     /* no sounds */
    data = (const PhysObCollectibleProperties *)object->data;
    CHECK((data->collectClass == 3) && (data->collectValue == 0) && (data->distance == 123));
    CHECK(object->numberOfEffects == 3);

    for (i = 0; i < 3; i++)
    {
        const ObjectEffect *e = &object->effectList[i];

        CHECK((e->effectNumber == 5) && (e->modifierList[0] == SPARKS + (i > 0)) && (e->modifierList[1] == 0) && (e->modifierList[2] == 0));
    }
}

static int build_sparks(void)
{
    int made;

    forget();
    made = uncut_spirit_sparks(read_main, read_april, add_file, NULL, report, sizeof(report));
    CHECK(served_count == made);
    CHECK(strcmp(report, made ? "the sparks of the Spirit Glyph's relic" :
        "no sparks for the Spirit Glyph's relic: the effects of the disc or of the April disc are not as expected") == 0);

    return made;
}

static void test_sparks(void)
{
    static const long start[] = { 0x010203 * 17, 0x010203 * 19 };       /* the fifth glyph's upper and lower corners */
    const GenericParticleParams *list;
    int i, k;

    scenario = "the relic's sparks take two records of the disc's effects, and the others stay";
    CHECK(build_sparks() && (strcmp(served[0].path, UNCUT_PARTICLE_DRM) == 0));
    LOAD_RelocBinaryData((long *)served[0].data, served[0].size);
    list = ((GenericFXObject *)((Object *)served[0].data)->data)->ParticleList;

    for (i = 0; i < SPARKS * (int)sizeof(*list); i++)
    {
        CHECK(((const unsigned char *)list)[i] == (unsigned char)(i * 7 + i / 256));
    }

    scenario = "April's numbers in the disc's form, from the rim of the relic";

    for (i = 0; i < 2; i++)
    {
        const GenericParticleParams *p = &list[SPARKS + i];
        const int n = i * 50;

        CHECK((p->size == 201 + n) && (p->StartOnInit == 1) && (p->type == 0) && (p->birthRadius == ((i == 0) ? 150 : 190)));
        CHECK((p->startSegment == 0) && (p->endSegment == 0));
        CHECK((p->direction.x == 31 + n) && (p->direction.y == 32 + n) && (p->direction.z == -33 - n));
        CHECK((p->accx == -2) && (p->accy == 3) && (p->accz == -4 - n) && (p->useInstanceModel == 0));
        CHECK((p->startColor_red == (start[i] & 255)) && (p->startColor_green == ((start[i] >> 8) & 255)) && (p->startColor_blue == (start[i] >> 16)));
        CHECK((p->model == 0) && (p->endColor_red == 3) && (p->endColor_blue == 1) && (p->texture == 5));

        for (k = 0; k < 10; k++)
        {
            CHECK((&p->lifeTime)[k] == 1036 + k * 2 + n);
        }
    }
}

/* --- files that are not as expected --- */

/* the reader of texture files (uncut_image.c), which the achievements have too */
static void test_reader(void)
{
    const unsigned char *rows;
    CrmBlock b;
    int x;

    scenario = "the texels of a texture file with their colours";
    CHECK(crm_load(&b, read_main, NULL, source[FIRE].path) && (b.width == relic[FIRE].width) && (b.height == relic[FIRE].height));
    rows = b.data + HEADER;

    for (x = 0; x < 16; x++)
    {
        put_texel(b.data + HEADER, b.width, x, 3, x);
    }

    for (x = 0; x < 16; x++)
    {
        CHECK((crm_texel(&b, relic[FIRE].clut, x, 3) == get16(&rows[(128 * b.width + 16 + x) * 2])) && (crm_texel(&b, relic[FIRE].clut, x, 3) != 0));
    }

    CHECK((crm_word(&b, -1, 3) == 0) && (crm_word(&b, b.width, 3) == 0) && (crm_word(&b, 0, -1) == 0) && (crm_word(&b, 0, b.height) == 0));
    free(b.data);

    scenario = "a texture file that is smaller than its block";
    source[FIRE].size -= 2;
    CHECK(crm_load(&b, read_main, NULL, source[FIRE].path) && (b.width == 0) && (crm_word(&b, 0, 0) == 0));
    free(b.data);
    source[FIRE].size += 2;
}

static void test_refusals(void)
{
    static const struct { const char *what; int file; long size; const char *says; } row[] =
    {
        { "no Fire relic", FIRE_DRM, 0, "the disc's gfire.drm is not as expected" }, { "no picture of it", FIRE, 0, "the disc's gfire.drm is not as expected" },
        { "its picture is cut short", FIRE, HEADER + 129 * 32 * 2 - 2, "the disc's gfire.drm is not as expected" },
        { "a relic is missing", 3, 0, "\\kain2\\object\\gstone\\gstone.crm is not as expected" },
        { "a relic has no palette", 1, HEADER + 195 * 32 * 2, "\\kain2\\object\\gforce\\gforce.crm is not as expected" },
        { "a header alone", 5, HEADER - 1, "\\kain2\\object\\gwater\\gwater.crm is not as expected" },
        { "no icons", SHEET, 0, "April's " UNCUT_GLPHICON_CRM " is not as expected" },
        { "icons without the last palette", SHEET, HEADER + 255 * 32, "April's " UNCUT_GLPHICON_CRM " is not as expected" }
    };
    static const struct { const char *what; long at; int value; } other[] =
    {
        { "a relic with other effects", offsetof(Object, numberOfEffects), 2 }, { "a relic with a narrow picture", offsetof(Object, vramSize) + 4, 16 },
        { "a relic without room for the palette", offsetof(Object, vramSize) + 6, 128 }
    };
    static const struct { const char *what; int file, width, height; const char *says; } block[] =
    {
        { "the Fire relic has a wider block", FIRE, 33, 156, "the disc's gfire.drm is not as expected" },
        { "a relic has a narrow block", 5, 16, 256, "\\kain2\\object\\gwater\\gwater.crm is not as expected" },
        { "a relic has a block without the palette's row", 1, 32, 195, "\\kain2\\object\\gforce\\gforce.crm is not as expected" },
        { "a relic has a low block", 4, 48, 127, "\\kain2\\object\\gsound\\gsound.crm is not as expected" }
    };
    static const int sparks[] = { PARTICLE, MENU, APRIL_PARTICLE };
    Drm d = { 0 };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].what;
        make_files();
        source[row[i].file].size = row[i].size;

        if (row[i].size == 0)
        {
            free(source[row[i].file].data);
            source[row[i].file].data = NULL;
        }

        CHECK(!build(NULL) && (strcmp(report, row[i].says) == 0));
    }

    for (i = 0; i < COUNT(other); i++)
    {
        scenario = other[i].what;
        make_files();
        CHECK(drm_load(&d, source[FIRE_DRM].data, source[FIRE_DRM].size));
        p16(&d, other[i].at, other[i].value);
        save(FIRE_DRM, &d, "gfire", 0);
        CHECK(!build(NULL));
    }

    for (i = 0; i < COUNT(block); i++)
    {
        scenario = block[i].what;
        make_files();
        put16(source[block[i].file].data + HEADER - 8, block[i].width);
        put16(source[block[i].file].data + HEADER - 4, block[i].height);
        CHECK(!build(NULL) && (strcmp(report, block[i].says) == 0));
    }

    for (i = 0; i < COUNT(sparks); i++)
    {
        scenario = "a file of the sparks is cut short, or missing";
        make_files();
        source[sparks[i]].size -= 300;
        CHECK(!build_sparks());
        free(source[sparks[i]].data);
        source[sparks[i]].data = NULL;
        CHECK(!build_sparks());
    }
}

int main(void)
{
    int i;

    make_files();
    test_reader();
    test_signs();
    test_object();
    test_sparks();
    test_refusals();
    forget();

    for (i = 0; i < FILES; i++)
    {
        free(source[i].data);
    }

    puts("PASS spirit relic");

    return 0;
}
