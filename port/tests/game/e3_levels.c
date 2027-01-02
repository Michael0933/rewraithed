/*
 * The conversion of the E3 demo's rooms (e3_levels.c, area_convert.c), from an invented Remaster. Its rooms are in a
 * row, and each has a picture of its own on the Remaster's page. The writer of the rooms is this file's own.
 */
#include "area_convert.h"
#include "e3_levels.h"
#include "../common/game_folder.h"

#include <stdint.h>

/* places in a room's body. The offsets in Level and Terrain are the game's (Game/TYPES.h) */
enum
{
    HEAD = 2048, TERRAIN = 0x200, FACES = 0x300, DOORWAYS = 0x400, SIGNALS = 0x600, INTROS = 0x700, TREES = 0xA00, LEAVES = 0xB00,
    NAMES = 0xC00, AFTER_NAMES = NAMES + 4 * 16 + 1, BODY = 0xD00,
    L_INTRO_COUNT = 0x78, L_INTROS = 0x7C, L_NAMES = 0x8C, L_SIGNALS = 0xD0, L_SIGNALS_END = 0xD4, L_UNIT = 0xF8,
    T_INTRO_COUNT = 0x08, T_INTROS = 0x0C, T_MOVING = 0x28, T_DOORWAYS = 0x30, T_ENTRIES = 0x34, T_ENTRIES_END = 0x38, T_TREE_COUNT = 0x44, T_TREES = 0x48,
    DOORWAY = 0x5C, INTRO = 0x4C, LEAF = 0x30,
    SIDE = 8, ROW = 256 / SIDE,         /* pictures of 8x8 on a page of 256x256 */
    CRM_HEAD = 36
};

typedef struct
{
    unsigned char bytes[HEAD + BODY];
    int signalsEnd, intros;
} Room;

static const char *const remaster = "remaster";

static void put16(unsigned char *p, int v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void put32(unsigned char *p, long v) { put16(p, (int)v); put16(p + 2, (int)(v >> 16)); }
static int get16(const unsigned char *p) { return (short)(p[0] | (p[1] << 8)); }
static long get32(const unsigned char *p) { return (long)((unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24)); }

static void save(const char *name, const void *bytes, size_t size)
{
    char path[200];
    FILE *f;

    snprintf(path, sizeof(path), "%s", name);
    *strrchr(path, '/') = '\0';
    make_folders(path);
    f = __real_port_fopen(in_folder(name), "wb");
    CHECK((f != NULL) && (fwrite(bytes, 1, size, f) == size) && (fclose(f) == 0));
}

/* the files that a scenario read, until the next one */
static unsigned char *loaded[200];
static int loadedCount;

static unsigned char *load(const char *name, long *size)
{
    FILE *f = __real_port_fopen(in_folder(name), "rb");
    unsigned char *bytes;

    CHECK((f != NULL) && (fseek(f, 0, SEEK_END) == 0));
    *size = ftell(f);
    rewind(f);
    bytes = malloc((size_t)*size + 1);
    CHECK(fread(bytes, 1, (size_t)*size, f) == (size_t)*size);
    bytes[*size] = '\0';
    fclose(f);
    CHECK(loadedCount < COUNT(loaded));
    loaded[loadedCount++] = bytes;

    return bytes;
}

/* the PSX's colour of a texel: each picture has colours that no other one has. Not 0, which is transparent */
static int colour(int picture, int x, int y)
{
    return 0x8000 | (picture << 4) | (((x + y) & 15) ^ 1);
}

static void write_pages(void)
{
    static unsigned char big[4096 + 256 * 256 * 2];
    int x, y;

    big[2] = 1;

    for (y = 0; y < 256; y++)
    {
        for (x = 0; x < 256; x++)
        {
            int c = colour((y / SIDE) * ROW + x / SIDE, x % SIDE, y % SIDE);

            put16(big + 4096 + (y * 256 + x) * 2, (c & 0x83E0) | ((c & 31) << 10) | ((c >> 10) & 31));     /* red and blue are swapped there */
        }
    }

    save("remaster/TEXTURES.BIG", big, sizeof(big));
}

static unsigned char *body(Room *r) { return r->bytes + HEAD; }

/* a texture entry: the corners of a picture */
static void put_entry(unsigned char *p, int picture)
{
    int u = picture % ROW * SIDE, v = picture / ROW * SIDE;

    p[0] = (unsigned char)u, p[1] = (unsigned char)v;
    p[4] = (unsigned char)(u + SIDE - 1), p[5] = (unsigned char)v;
    p[8] = (unsigned char)u, p[9] = (unsigned char)(v + SIDE - 1);
}

static void new_room(Room *r, int picture)
{
    unsigned char *b = body(r), *t = b + TERRAIN;

    memset(r, 0, sizeof(*r));
    put32(b, TERRAIN);
    put32(b + L_NAMES, NAMES);
    b[NAMES] = 0xFF;
    put32(b + L_SIGNALS, SIGNALS);
    put32(b + L_UNIT, 77);
    put32(b + L_INTROS, INTROS);
    put32(t + T_INTROS, INTROS);
    put32(t + T_DOORWAYS, DOORWAYS);
    put32(t + T_ENTRIES, FACES);
    put32(t + T_ENTRIES_END, FACES + 12);
    put32(t + T_TREES, TREES);
    put_entry(b + FACES, picture);
    r->signalsEnd = SIGNALS;
    put32(b + L_SIGNALS_END, SIGNALS);
}

/* a doorway, and the trigger in front of it: a camera, the demo's own "start spline" and then the next room */
static void add_doorway(Room *r, const char *to)
{
    unsigned char *b = body(r), *list = b + DOORWAYS, *s = b + r->signalsEnd;
    long n = get32(list);
    static const long before[] = { 3, 0, 6, 1, 2, 13, 3, 10, 27, 0x123 };
    int i;

    put32(list, n + 1);
    strcpy((char *)list + 4 + n * DOORWAY, to);
    put32(list + 4 + n * DOORWAY + 0x14, 99);
    put32(s, 5);

    for (i = 0; i < COUNT(before); i++)
    {
        put32(s + 8 + i * 4, before[i]);
    }

    s += 8 + i * 4;
    put32(s, 18);
    put32(s + 4, 55);
    put32(s + 8, 99);
    strcpy((char *)s + 12, to);
    put32(s + 28, 15);
    r->signalsEnd = (int)(s + 32 - b);
    put32(b + L_SIGNALS_END, r->signalsEnd);
}

static void add_intro(Room *r, const char *name, long id)
{
    unsigned char *at = body(r) + INTROS + r->intros * INTRO;

    strcpy((char *)at, name);
    put32(at + 0x14, id);
    r->intros++;
    put32(body(r) + TERRAIN + T_INTRO_COUNT, r->intros);
    put32(body(r) + L_INTRO_COUNT, r->intros);
}

static void save_room(const Room *r, const char *name)
{
    char path[100], area[20];
    int i;

    snprintf(area, sizeof(area), "%.*s", (int)strcspn(name, "0123456789"), name);

    for (i = 0; area[i] != '\0'; i++)
    {
        area[i] -= 'a' - 'A';
    }

    snprintf(path, sizeof(path), "%s/AREA_E3/%s/BIN/%s%s.PCM", remaster, area, area, name + strlen(area));
    save(path, r->bytes, sizeof(r->bytes));
}

/* a new game folder, with a Remaster that has no rooms yet */
static void new_game(const char *name)
{
    char command[100];

    scenario = name;

    while (loadedCount > 0)
    {
        free(loaded[--loadedCount]);
    }

    snprintf(command, sizeof(command), "rm -rf %s/*", folder);
    CHECK(system(command) == 0);
    make_folders("remaster/OBJECT_E3");
    write_pages();
}

static char report[300];

static int convert(void)
{
    char path[100];

    snprintf(path, sizeof(path), "\\tmp\\%s\\%s", folder + strlen("/tmp/"), remaster);

    return e3_levels_extract(path, NULL, NULL, report, sizeof(report));
}

/* a converted file: the level's body, or the texture block */
static unsigned char *converted(const char *room, const char *ext)
{
    char path[100];
    unsigned char *bytes;
    long size;

    snprintf(path, sizeof(path), "e3/kain2/area/%.*s/bin/%s.%s", (int)strcspn(room, "0123456789"), room, room, ext);
    bytes = load(path, &size);
    CHECK(size == ((ext[0] == 'd') ? HEAD + BODY : CRM_HEAD + 512 * 256 * 2));

    return bytes + ((ext[0] == 'd') ? HEAD : CRM_HEAD);
}

/* 1 if an entry (4-bit, as 16 colours are enough) finds its picture in a texture block */
static int shows(const unsigned char *entry, const unsigned char *block, int picture)
{
    int clut = get16(entry + 2) & 0xFFFF, page = get16(entry + 6) & 0xFFFF, x, y;
    const unsigned char *colours = block + (((clut >> 6) * 512) + (clut & 63) * 16 - 512) * 2;

    CHECK(((page >> 7) & 3) == 0);

    for (y = 0; y < SIDE; y++)
    {
        for (x = 0; x < SIDE; x++)
        {
            int u = entry[0] + x, v = entry[1] + y;
            int word = get16(block + (v * 512 + (page & 15) * 64 - 512 + u / 4) * 2) & 0xFFFF;

            if ((get16(colours + ((word >> (u % 4 * 4)) & 15) * 2) & 0xFFFF) != colour(picture, x, y))
            {
                return 0;
            }
        }
    }

    return 1;
}

/* More rooms than a word has bits. Each one finds its picture in its own block, and also in that of a room next to it, which
 * draws it through the doorway. Not in both: the two rooms beside a third one can want the same place in its block */
static void many_rooms(void)
{
    enum { ROOMS = 74 };
    unsigned char *level[ROOMS + 1], *block[ROOMS + 1], *index;
    char name[20], line[200];
    long size;
    int i, lines = 0;

    new_game("74 rooms in a row");

    for (i = 1; i <= ROOMS; i++)
    {
        Room r;

        new_room(&r, i);

        if (i > 1)
        {
            snprintf(name, sizeof(name), "stone%d,1", i - 1);
            add_doorway(&r, name);
        }

        if (i < ROOMS)
        {
            snprintf(name, sizeof(name), "Stone%d,2", i + 1);
            add_doorway(&r, name);
        }

        snprintf(name, sizeof(name), "stone%d", i);
        save_room(&r, name);
    }

    CHECK(!e3_levels_ready() && convert() && (report[0] == '\0') && e3_levels_ready());
    index = load("e3/index.txt", &size);

    for (i = 1; i <= ROOMS; i++)
    {
        snprintf(name, sizeof(name), "stone%d", i);
        level[i] = converted(name, "drm");
        block[i] = converted(name, "crm");
        snprintf(line, sizeof(line), "unit %s\nfile \\kain2\\area\\stone\\bin\\%s.drm %d ", name, name, HEAD + BODY);
        CHECK(strstr((char *)index, line) != NULL);
    }

    for (i = 0; i < size; i++)
    {
        lines += (index[i] == '\n');
    }

    CHECK((lines == 3 * ROOMS + 2) && (strcmp((char *)index + size - 9, "format 1\n") == 0));

    for (i = 1; i <= ROOMS; i++)
    {
        CHECK(shows(level[i] + FACES, block[i], i));
        CHECK((i == 1) || (i == ROOMS) || shows(level[i] + FACES, block[i - 1], i) || shows(level[i] + FACES, block[i + 1], i));
    }

    CHECK(!shows(level[70] + FACES, block[60], 70));
}

/* the numbers are those of the real game's log (LOAD_HashUnit) */
static void room_numbers(void)
{
    Room r;
    unsigned char *b;
    long signal;

    new_game("rooms whose number is no hash of their name");
    new_room(&r, 1);
    add_doorway(&r, "aluka12,5");
    add_doorway(&r, "HUB1,2");
    save_room(&r, "aluka13");
    CHECK(convert());
    b = converted("aluka13", "drm");
    CHECK(get32(b + L_UNIT) == 21395);
    CHECK((get32(b + DOORWAYS + 4 + 0x14) == 21394) && (get32(b + DOORWAYS + 4 + DOORWAY + 0x14) == 1758));
    CHECK(strcmp((char *)b + DOORWAYS + 4, "aluka12,5") == 0);

    for (signal = SIGNALS + 8 + 10 * 4; signal < r.signalsEnd; signal += 8 + 10 * 4 + 32)
    {
        CHECK((get32(b + signal) == 18) && (get32(b + signal + 4) == 55));
        CHECK(get32(b + signal + 8) == ((signal < SIGNALS + 80) ? 21394 : 1758));
        CHECK((get32(b + signal - 8) == 27) && (get32(b + signal - 4) == 0x123));       /* the demo's own signal stays */
    }
}

static void boxes(void)
{
    static const struct { short from, to, newFrom, newTo; } edge[] =
    {
        { 24197, -31921, 24197, 32767 }, { 30345, -15619, -32768, -15619 }, { -100, 200, -100, 200 }, { 50, 50, 50, 50 }
    };
    Room r;
    unsigned char *b, *tree;
    int i, axis, box;

    new_game("boxes past 16 bits");
    new_room(&r, 1);
    b = body(&r);
    put32(b + TERRAIN + T_TREE_COUNT, 2);
    tree = b + TREES + 0x24;        /* the first one has no leaves */
    put32(tree + 4, LEAVES);
    put32(tree + 8, LEAVES + 2 * LEAF);

    for (i = 0; i < 2 * 2 * 3; i++)
    {
        axis = i % 3, box = (i / 6) * LEAF + 0x10 + (i / 3 % 2) * 12;
        put16(b + LEAVES + box + axis * 2, edge[i % COUNT(edge)].from);
        put16(b + LEAVES + box + axis * 2 + 6, edge[i % COUNT(edge)].to);
    }

    save_room(&r, "skinnr9");
    CHECK(convert());
    b = converted("skinnr9", "drm");

    for (i = 0; i < 2 * 2 * 3; i++)
    {
        axis = i % 3, box = (i / 6) * LEAF + 0x10 + (i / 3 % 2) * 12;
        CHECK(get16(b + LEAVES + box + axis * 2) == edge[i % COUNT(edge)].newFrom);
        CHECK(get16(b + LEAVES + box + axis * 2 + 6) == edge[i % COUNT(edge)].newTo);
    }
}

/* the list ends with one byte, and the next one is another thing's */
static void missing_object(void)
{
    static const char *const names[] = { "raziel", "dflame", "torcha", "dflame" };
    Room r;
    unsigned char *b;
    int i;

    new_game("an object that no file has");
    new_room(&r, 1);
    b = body(&r);

    for (i = 0; i < COUNT(names); i++)
    {
        strcpy((char *)b + NAMES + i * 16, names[i]);
    }

    b[NAMES] = 'r';
    b[AFTER_NAMES - 1] = 0xFF;
    b[AFTER_NAMES] = 123;
    save_room(&r, "stone9");
    CHECK(convert());
    b = converted("stone9", "drm");
    CHECK((strcmp((char *)b + NAMES, "raziel") == 0) && (strcmp((char *)b + NAMES + 16, "torcha") == 0) && (b[NAMES + 32] == 0xFF));
    CHECK(b[AFTER_NAMES] == 123);
}

/* a save keeps the dead only up to 6655 */
static void enemies(void)
{
    Room r;
    unsigned char *b;
    char name[20];
    int i;

    new_game("enemies");
    new_room(&r, 1);
    add_intro(&r, "raziel", 7001);
    add_intro(&r, "skinner", 7002);
    add_intro(&r, "staff", 7003);
    add_intro(&r, "aluka", 7004);
    save_room(&r, "aluka2");

    for (i = 10; i < 15; i++)       /* 30 more: one and two are left over */
    {
        int k;

        new_room(&r, i);

        for (k = 0; k < 6; k++)
        {
            add_intro(&r, "aluka", 7100 + k);
        }

        snprintf(name, sizeof(name), "boss%d", i);
        save_room(&r, name);
    }

    CHECK(convert());
    b = converted("aluka2", "drm") + INTROS + 0x14;
    CHECK((get32(b) == 7001) && (get32(b + INTRO) == 6591) && (get32(b + 2 * INTRO) == 7003) && (get32(b + 3 * INTRO) == 6592));
    b = converted("boss14", "drm") + INTROS + 0x14;
    CHECK((get32(b) == 6617) && (get32(b + 2 * INTRO) == 6619) && (get32(b + 3 * INTRO) == 7103) && (get32(b + 5 * INTRO) == 7105));
}

/* an object with one model and one texture entry, or with textures of its own */
static void save_object(const char *in, const char *name, int picture, int own)
{
    enum { MODELS = 0x80, MODEL = 0x90, ENTRIES = 0xE0, SIZE = 0x100 };
    static unsigned char bytes[HEAD + SIZE];
    unsigned char *b = bytes + HEAD;
    char path[100];

    memset(bytes, 0, sizeof(bytes));
    put16(b + 8, 1);
    put32(b + 0xC, MODELS);
    put32(b + MODELS, MODEL);
    put32(b + MODEL + 0x30, ENTRIES);
    put32(b + MODEL + 0x34, ENTRIES + 16);
    put32(b + 0x44, own ? 64 : 0xFFFF);
    put_entry(b + ENTRIES, picture);
    snprintf(path, sizeof(path), "%s/%s/%s/%s.PCM", remaster, in, name, name);
    save(path, bytes, sizeof(bytes));
}

/* they draw from the block of the room that they stand in. The demo's own comes before the Remaster's */
static void objects(void)
{
    static const struct { const char *name; int picture; } placed[] = { { "floor", 40 }, { "funnel", 41 } };
    unsigned char *block, *bytes, *index;
    Room r;
    long size;
    int i;

    new_game("objects");
    save_object("OBJECT_E3", "FLOOR", 40, 0);
    save_object("OBJECT", "FLOOR", 50, 0);
    save_object("OBJECT", "FUNNEL", 41, 0);
    save_object("OBJECT", "UNUSED", 42, 0);
    save_object("OBJECT_E3", "TORCH", 43, 1);
    new_room(&r, 1);
    add_intro(&r, "floor", 7001);
    add_intro(&r, "FUNNEL", 7002);
    add_intro(&r, "nofile", 7003);
    save_room(&r, "aluka13");
    CHECK(convert());
    block = converted("aluka13", "crm");
    index = load("e3/index.txt", &size);

    for (i = 0; i < COUNT(placed); i++)
    {
        char name[100];

        snprintf(name, sizeof(name), "e3/kain2/object/%s/%s.drm", placed[i].name, placed[i].name);
        bytes = load(name, &size);
        CHECK(shows(bytes + HEAD + 0xE0, block, placed[i].picture));
        snprintf(name, sizeof(name), "file \\kain2\\object\\%s\\%s.drm ", placed[i].name, placed[i].name);
        CHECK(strstr((char *)index, name) != NULL);
    }

    CHECK(has("e3/kain2/object/torch/torch.drm") && !has("e3/kain2/object/unused/unused.drm"));
}

/* a damaged file: nothing is read outside of it, the report names the room, and an old conversion does not stay */
static void damaged(void)
{
    static const struct { const char *what; int at; long value; } spoiled[] =
    {
        { "terrain", 0, BODY }, { "terrain past the end", 0, 0x7FFFFFF0 }, { "doorways", TERRAIN + T_DOORWAYS, 0x7FFFFFFF },
        { "number of doorways", DOORWAYS, 1000000 }, { "a signal", SIGNALS + 8, 28 }, { "signals past the end", L_SIGNALS_END, BODY + 400 },
        { "names with no end", L_NAMES, BODY - 40 }, { "names past the end", L_NAMES, -1 }, { "number of trees", TERRAIN + T_TREE_COUNT, 1000000 },
        { "leaves", TREES + 8, 0x7FFFFFFF }, { "number of objects", TERRAIN + T_INTRO_COUNT, 1000000 }, { "entries", TERRAIN + T_ENTRIES_END, BODY + 12 },
        { "moving pictures", TERRAIN + T_MOVING, BODY }, { "size of the head", -HEAD, 100000 }
    };
    Room r;
    int i;

    for (i = 0; i < COUNT(spoiled); i++)
    {
        new_game(spoiled[i].what);
        new_room(&r, 1);
        put32(body(&r) + TERRAIN + T_TREE_COUNT, 1);
        add_doorway(&r, "stone2,1");
        save_room(&r, "stone1");
        CHECK(convert() && e3_levels_ready());
        put32(body(&r) + spoiled[i].at, spoiled[i].value);
        save_room(&r, "stone1");
        CHECK(!convert() && !e3_levels_ready());
        CHECK((strcmp(report, "stone1 is damaged.") == 0) || (strcmp(report, "STONE1.PCM can't be read") == 0));
    }
}

static void save_first_room(void)
{
    Room r;

    new_room(&r, 1);
    save_room(&r, "hub1");
}

static void no_rooms(void)
{
    new_game("a Remaster without the demo");
    CHECK(!convert() && (strcmp(report, "This Remaster doesn't have the E3 demo's levels (its folder AREA_E3).") == 0));
    save_first_room();
    CHECK(rmdir(in_folder("remaster/OBJECT_E3")) == 0);
    CHECK(!convert() && (strcmp(report, "The demo's objects (the Remaster's folder OBJECT_E3) can't be copied.") == 0));
    make_folders("e3");
    write_text("e3/index.txt", "version 1\n");
    CHECK(e3_levels_ready());
    write_text("e3/index.txt", "version 2\nformat 1\n");
    CHECK(!e3_levels_ready());
}

int main(void)
{
    CHECK(mkdtemp(folder) != NULL);
    many_rooms();
    room_numbers();
    boxes();
    missing_object();
    enemies();
    objects();
    damaged();
    no_rooms();
    new_game("the end");
    snprintf(report, sizeof(report), "rm -r %s", folder);
    CHECK(system(report) == 0);
    printf("PASS e3_levels " VARIANT "\n");

    return 0;
}
