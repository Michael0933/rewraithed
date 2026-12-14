/*
 * The Lost Levels (lost_levels.h): finding the Remaster, converting its
 * areas, and the list of levels.
 *
 * The converter is tools/lost_levels/ll_area.py in C, step for step:
 *   - each unit's texture entries point into the Remaster's pages (the clut
 *     field is the page number); the boxes they cover on a page are merged
 *     per unit into regions, and regions with the same pixels are kept once;
 *   - a region is 4-bit if it has up to 16 colours, 8-bit up to 256, else
 *     16-bit; one that doesn't fit gets fewer colours (median cut);
 *   - one layout is made for a group of units: a region goes where it is
 *     free in the block of every unit that uses it (and, where there is
 *     room, of their neighbours, which draw it through a doorway); colour
 *     tables are shared where their colours fit;
 *   - each unit's .drm gets its entries pointing there, its .crm the block.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lost_levels.h"

#define INDEX_NAME      "index.txt"
#define INDEX_VERSION   1

const LostLevel lost_levels[LOST_LEVEL_COUNT] = {
    { "Undercity", "Main Chamber", "undrct1" },
    { "Undercity", "Warp Gate", "undrct23" },
    { "Undercity", "Priestess' Boss Room", "undrct17" },
    { "Smokestack", "Entrance", "mrlock6" },
    { "Smokestack", "Interior", "lair2" },
    { "Smokestack", "Turel's Audience Chamber", "lair9" },
    { "Retreat", "Entrance", "treat14" },
    { "Retreat", "Throne Room", "retreat2" },
    { "Retreat", "Pinnacle", "retreat6" },
    { "Forges", "Water Forge", "aluka13" },
    { "Forges", "Sound Forge", "cathy44" },
    { "Forges", "Sunlight Forge", "forge6" },
    { "Forges", "Fire Forge", "huba12" },
    { "Forges", "Spirit Forge", "city4" },
};

const LostLevel *lost_level_by_unit(const char *unit)
{
    int i;

    for (i = 0; i < LOST_LEVEL_COUNT; i++)
    {
        if (_stricmp(lost_levels[i].unit, unit) == 0)
        {
            return &lost_levels[i];
        }
    }

    return NULL;
}

/* The units converted together (one layout each), as the Remaster's AREA
 * folder has them. The Remaster's city4 is the Spirit Forge's, not the
 * disc's (which it replaces while the Lost Levels are on); its Stone Forge
 * (nightb7) has no unit in the AREA folder. */
static const char *const group_undercity[] = { "UNDRCT\\BIN\\*.PCM", NULL };
static const char *const group_smokestack[] = { "LAIR\\BIN\\*.PCM", "MRLOCK\\BIN\\*.PCM", NULL };
static const char *const group_retreat[] = { "RETREAT\\BIN\\*.PCM", "TREAT\\BIN\\*.PCM", NULL };
static const char *const group_forges[] = { "ALUKA\\BIN\\ALUKA13.PCM", "CATHY\\BIN\\CATHY44.PCM",
    "FORGE\\BIN\\FORGE6.PCM", "HUBA\\BIN\\HUBA12.PCM", "CITY\\BIN\\CITY4.PCM", NULL };

static const struct { const char *name; const char *const *files; } groups[] = {
    { "Undercity", group_undercity },
    { "Smokestack", group_smokestack },
    { "Retreat", group_retreat },
    { "Forges", group_forges },
};

/* a new unit borrows this unit's bigfile directory (units.txt) */
#define BORROWED_UNIT "city4"

/* --- small helpers --- */

static void say(LostLevelsProgress progress, void *ctx, const char *format, ...)
{
    char text[512];
    va_list args;

    if (progress == NULL)
    {
        return;
    }

    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    progress(ctx, text);
}

static void append(char *report, size_t size, const char *format, ...)
{
    size_t used;
    va_list args;

    if ((report == NULL) || (size == 0))
    {
        return;
    }

    used = strlen(report);

    if (used + 1 >= size)
    {
        return;
    }

    va_start(args, format);
    vsnprintf(report + used, size - used, format, args);
    va_end(args);
}

static unsigned char *read_whole(const char *path, long *size)
{
    FILE *f = fopen(path, "rb");
    unsigned char *data;
    long n;

    if (f == NULL)
    {
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = (unsigned char *)malloc((size_t)(n > 0 ? n : 1));

    if ((data != NULL) && (fread(data, 1, (size_t)n, f) != (size_t)n))
    {
        free(data);
        data = NULL;
    }

    fclose(f);
    *size = n;

    return data;
}

static void make_folders(const char *path)
{
    char p[MAX_PATH];
    char *s;

    snprintf(p, sizeof(p), "%s", path);

    for (s = p + 3; *s != '\0'; s++)
    {
        if (*s == '\\')
        {
            *s = '\0';
            CreateDirectoryA(p, NULL);
            *s = '\\';
        }
    }
}

static int write_file(const char *path, const void *a, size_t aSize, const void *b, size_t bSize)
{
    FILE *f;
    int ok;

    make_folders(path);
    f = fopen(path, "wb");

    if (f == NULL)
    {
        return 0;
    }

    ok = (fwrite(a, 1, aSize, f) == aSize) && ((bSize == 0) || (fwrite(b, 1, bSize, f) == bSize));
    ok = (fclose(f) == 0) && ok;

    return ok;
}

static uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int popcount64(uint64_t v)
{
    int n = 0;

    while (v != 0)
    {
        v &= v - 1;
        n++;
    }

    return n;
}

/* --- folders --- */

void lost_levels_folder(char *out, size_t size)
{
    char exe[MAX_PATH];
    char *slash;
    DWORD n = GetModuleFileNameA(NULL, exe, sizeof(exe));

    if ((n == 0) || (n >= sizeof(exe)))
    {
        snprintf(out, size, "lost");
        return;
    }

    slash = strrchr(exe, '\\');

    if (slash != NULL)
    {
        *slash = '\0';
    }

    snprintf(out, size, "%s\\lost", exe);
}

int lost_levels_ready(void)
{
    char path[MAX_PATH];
    char line[64];
    int version = 0;
    FILE *f;

    lost_levels_folder(path, sizeof(path));
    strncat(path, "\\" INDEX_NAME, sizeof(path) - strlen(path) - 1);
    f = fopen(path, "r");

    if (f == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), f) != NULL)
    {
        sscanf(line, "version %d", &version);
    }

    fclose(f);

    return version == INDEX_VERSION;
}

static int has_file(const char *folder, const char *name)
{
    char path[MAX_PATH];

    snprintf(path, sizeof(path), "%s\\%s", folder, name);

    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}

int lost_levels_check_remaster(const char *folder, char *out, size_t size)
{
    char sub[MAX_PATH];

    if (has_file(folder, "TEXTURES.BIG") && has_file(folder, "AREA"))
    {
        snprintf(out, size, "%s", folder);
        return 1;
    }

    snprintf(sub, sizeof(sub), "%s\\1", folder);

    if (has_file(sub, "TEXTURES.BIG") && has_file(sub, "AREA"))
    {
        snprintf(out, size, "%s", sub);
        return 1;
    }

    return 0;
}

/* a Steam library: "<library>\steamapps\common\Soul Reaver I-II\1" */
static int check_library(const char *library, char *out, size_t size)
{
    char folder[MAX_PATH];

    snprintf(folder, sizeof(folder), "%s\\steamapps\\common\\Soul Reaver I-II", library);

    return lost_levels_check_remaster(folder, out, size);
}

int lost_levels_find_remaster(char *out, size_t size)
{
    static const struct { HKEY root; const char *key; const char *value; } places[] = {
        { HKEY_CURRENT_USER, "Software\\Valve\\Steam", "SteamPath" },
        { HKEY_LOCAL_MACHINE, "SOFTWARE\\WOW6432Node\\Valve\\Steam", "InstallPath" },
        { HKEY_LOCAL_MACHINE, "SOFTWARE\\Valve\\Steam", "InstallPath" },
    };
    int p;

    for (p = 0; p < (int)(sizeof(places) / sizeof(places[0])); p++)
    {
        char steam[MAX_PATH];
        char vdf[MAX_PATH];
        char line[1024];
        DWORD n = sizeof(steam);
        FILE *f;
        char *c;

        if (RegGetValueA(places[p].root, places[p].key, places[p].value, RRF_RT_REG_SZ, NULL, steam, &n) != ERROR_SUCCESS)
        {
            continue;
        }

        for (c = steam; *c != '\0'; c++)
        {
            if (*c == '/')
            {
                *c = '\\';
            }
        }

        if (check_library(steam, out, size))
        {
            return 1;
        }

        /* the other libraries: "path"		"D:\\SteamLibrary" */
        snprintf(vdf, sizeof(vdf), "%s\\steamapps\\libraryfolders.vdf", steam);
        f = fopen(vdf, "r");

        while ((f != NULL) && (fgets(line, sizeof(line), f) != NULL))
        {
            char library[MAX_PATH];
            char *q = strstr(line, "\"path\"");
            size_t k = 0;

            if (q == NULL)
            {
                continue;
            }

            q = strchr(q + 6, '"');

            if (q == NULL)
            {
                continue;
            }

            for (q++; (*q != '\0') && (*q != '"') && (k + 1 < sizeof(library)); q++)
            {
                if ((q[0] == '\\') && (q[1] == '\\'))
                {
                    q++;
                }

                library[k++] = *q;
            }

            library[k] = '\0';

            if (check_library(library, out, size))
            {
                fclose(f);
                return 1;
            }
        }

        if (f != NULL)
        {
            fclose(f);
        }
    }

    return 0;
}

/* --- the Remaster's texture pages --- */

#define PAGE_PIXELS     (256 * 256)
#define MAX_PAGES       4096

static const char *const page_files[] = { "TEXTURES.BIG", "MOVIES.BIG", "BONUS.BIG", "E3.BIG" };
static uint16_t *pages[MAX_PAGES];
static char remaster_dir[MAX_PATH];

/* As the Remaster finds a page: through those files in that order, each
 * header's page count (16 bits at +2); past a file, the number drops by its
 * count less 2. Red and blue are swapped: the Remaster's pages have red in
 * the top bits (1-5-5-5), the PSX in the bottom ones. */
static const uint16_t *page(int n)
{
    int i = n;
    int f;

    if ((n < 0) || (n >= MAX_PAGES))
    {
        return NULL;
    }

    if (pages[n] != NULL)
    {
        return pages[n];
    }

    for (f = 0; f < (int)(sizeof(page_files) / sizeof(page_files[0])); f++)
    {
        char path[MAX_PATH];
        unsigned char head[4];
        FILE *file;
        int count;

        snprintf(path, sizeof(path), "%s\\%s", remaster_dir, page_files[f]);
        file = fopen(path, "rb");

        if (file == NULL)
        {
            return NULL;
        }

        if (fread(head, 1, 4, file) != 4)
        {
            fclose(file);
            return NULL;
        }

        count = head[2] | (head[3] << 8);

        if (i < count)
        {
            unsigned char *raw = (unsigned char *)malloc(PAGE_PIXELS * 2);
            uint16_t *px = (uint16_t *)malloc(PAGE_PIXELS * 2);
            int k;

            if ((raw == NULL) || (px == NULL) || (_fseeki64(file, 4096 + (__int64)i * PAGE_PIXELS * 2, SEEK_SET) != 0) ||
                (fread(raw, 1, PAGE_PIXELS * 2, file) != PAGE_PIXELS * 2))
            {
                free(raw);
                free(px);
                fclose(file);
                return NULL;
            }

            for (k = 0; k < PAGE_PIXELS; k++)
            {
                uint16_t c = (uint16_t)(raw[k * 2] | (raw[k * 2 + 1] << 8));

                px[k] = (uint16_t)((c & 0x83E0) | ((c & 31) << 10) | ((c >> 10) & 31));
            }

            free(raw);
            fclose(file);
            pages[n] = px;
            return px;
        }

        fclose(file);
        i -= count - 2;
    }

    return NULL;
}

static void free_pages(void)
{
    int i;

    for (i = 0; i < MAX_PAGES; i++)
    {
        free(pages[i]);
        pages[i] = NULL;
    }
}

/* --- units and regions --- */

#define BLOCK_W         512
#define BLOCK_H         256
#define BLOCK_WORDS     (BLOCK_W / 64)
#define MAX_UNITS       64
#define UNIT_NAME       16

typedef struct Region Region;
typedef struct Table Table;

typedef struct
{
    long off;               /* in the unit's body */
    int page;
    int tpage;
    int us[3];
    int vs[3];
    int box[4];             /* x0 y0 x1 y1 on the page */
    Region *region;
    int regionBox[4];       /* the unit's merged box it is part of */
} Entry;

typedef struct
{
    char name[UNIT_NAME];
    unsigned char *data;
    long size;
    long body;
    uint32_t terrain;
    uint32_t ani;
    uint64_t neighbours;
    uint64_t neighbourOf;   /* the units that have this one as a neighbour */
    Entry *entries;
    int entryCount;
    char path[MAX_PATH];    /* where it goes, from lost\ */
} Unit;

struct Region
{
    uint16_t *pix;          /* tw x th */
    int tw, th, pw;
    int mode;               /* 0 4-bit, 1 8-bit, 2 16-bit */
    uint16_t *colours;      /* sorted */
    int colourCount;
    uint64_t users;
    uint64_t blocks;
    int atX, atY;
    Table *table;
    int clutX, clutY;
    int index;              /* for steady sorting */
    unsigned long hash;
};

struct Table
{
    int mode;
    uint16_t colours[256];
    int count;
    uint64_t blocks;
    uint64_t own;
    int atX, atY;
    int index;
};

typedef struct
{
    Unit units[MAX_UNITS];
    int unitCount;
    Region **regions;
    int regionCount;
    Table *tables;
    int tableCount;
    uint64_t (*occupied)[BLOCK_H][BLOCK_WORDS];
    char error[256];
} Group;

static int compare_u16(const void *a, const void *b)
{
    return (int)*(const uint16_t *)a - (int)*(const uint16_t *)b;
}

/* the region's sorted colours, from its pixels */
static void region_colours(Region *r)
{
    int n = r->tw * r->th;
    uint16_t *s = (uint16_t *)malloc((size_t)n * 2);
    int i;
    int k = 0;

    memcpy(s, r->pix, (size_t)n * 2);
    qsort(s, (size_t)n, 2, compare_u16);

    for (i = 0; i < n; i++)
    {
        if ((k == 0) || (s[k - 1] != s[i]))
        {
            s[k++] = s[i];
        }
    }

    free(r->colours);
    r->colours = s;
    r->colourCount = k;
}

static int per_word(int mode)
{
    return (mode == 0) ? 4 : ((mode == 1) ? 2 : 1);
}

static int load_unit(Group *g, const char *file)
{
    Unit *u = &g->units[g->unitCount];
    const char *base = strrchr(file, '\\');
    uint32_t n, su, texStart, texEnd, off;
    int i;
    size_t len;

    memset(u, 0, sizeof(*u));
    base = (base != NULL) ? base + 1 : file;
    len = strcspn(base, ".");

    if (len >= UNIT_NAME)
    {
        return 0;
    }

    memcpy(u->name, base, len);
    _strlwr(u->name);
    u->data = read_whole(file, &u->size);

    if ((u->data == NULL) || (u->size < 16))
    {
        free(u->data);
        return 0;
    }

    n = le32(u->data);
    u->body = (long)(((n + 512) / 512) * 512 * 4);

    if (u->body + 0x100 > u->size)
    {
        free(u->data);
        return 0;
    }

    u->terrain = le32(u->data + u->body);
    u->ani = le32(u->data + u->body + u->terrain + 0x28);
    su = le32(u->data + u->body + u->terrain + 0x30);
    texStart = le32(u->data + u->body + u->terrain + 0x34);
    texEnd = le32(u->data + u->body + u->terrain + 0x38);

    /* the neighbours come from the StreamUnitPortals, in link_neighbours */
    (void)su;

    u->entryCount = (texEnd > texStart) ? (int)((texEnd - texStart) / 12) : 0;
    u->entries = (Entry *)calloc((size_t)(u->entryCount > 0 ? u->entryCount : 1), sizeof(Entry));

    for (i = 0, off = texStart; i < u->entryCount; i++, off += 12)
    {
        const unsigned char *p = u->data + u->body + off;
        Entry *e = &u->entries[i];
        int k;

        e->off = (long)off;
        e->us[0] = p[0];
        e->vs[0] = p[1];
        e->page = (p[2] | (p[3] << 8)) & 0x1FFF;
        e->us[1] = p[4];
        e->vs[1] = p[5];
        e->tpage = p[6] | (p[7] << 8);
        e->us[2] = p[8];
        e->vs[2] = p[9];
        e->box[0] = e->box[2] = e->us[0];
        e->box[1] = e->box[3] = e->vs[0];

        for (k = 1; k < 3; k++)
        {
            e->box[0] = min(e->box[0], e->us[k]);
            e->box[1] = min(e->box[1], e->vs[k]);
            e->box[2] = max(e->box[2], e->us[k]);
            e->box[3] = max(e->box[3], e->vs[k]);
        }
    }

    {
        const char *area_end = u->name + strcspn(u->name, "0123456789");

        snprintf(u->path, sizeof(u->path), "kain2\\area\\%.*s\\bin\\%s", (int)(area_end - u->name), u->name, u->name);
    }

    g->unitCount++;

    return 1;
}

static void link_neighbours(Group *g)
{
    int a;

    for (a = 0; a < g->unitCount; a++)
    {
        Unit *u = &g->units[a];
        uint32_t su = le32(u->data + u->body + u->terrain + 0x30);
        int count = (int)le32(u->data + u->body + su);
        int i;

        for (i = 0; i < count; i++)
        {
            char name[17];
            const unsigned char *raw = u->data + u->body + su + 4 + i * 0x5C;
            int b;

            if (u->body + (long)su + 4 + (long)(i + 1) * 0x5C > u->size)
            {
                break;
            }

            memcpy(name, raw, 16);
            name[16] = '\0';
            name[strcspn(name, ",")] = '\0';
            _strlwr(name);

            for (b = 0; b < g->unitCount; b++)
            {
                if ((b != a) && (strcmp(g->units[b].name, name) == 0))
                {
                    u->neighbours |= (uint64_t)1 << b;
                }
            }
        }
    }

    for (a = 0; a < g->unitCount; a++)
    {
        int b;

        for (b = 0; b < g->unitCount; b++)
        {
            if (g->units[b].neighbours & ((uint64_t)1 << a))
            {
                g->units[a].neighbourOf |= (uint64_t)1 << b;
            }
        }
    }
}

static unsigned long hash_pixels(const uint16_t *pix, int n, int tw, int th)
{
    unsigned long h = 2166136261u ^ (unsigned long)(tw * 977 + th);
    int i;

    for (i = 0; i < n; i++)
    {
        h = (h ^ pix[i]) * 16777619u;
    }

    return h;
}

/* regions per unit (overlapping boxes on one page merged), the same pixels
 * kept once */
static int make_regions(Group *g)
{
    int capacity = 1024;
    int a;

    g->regions = (Region **)malloc(sizeof(Region *) * (size_t)capacity);

    for (a = 0; a < g->unitCount; a++)
    {
        Unit *u = &g->units[a];
        /* local regions: a box on a page; an entry's box joins every one it
         * overlaps (they become one, the last) */
        typedef struct { int box[4]; int page; int alive; } Local;
        Local *loc = (Local *)malloc(sizeof(Local) * (size_t)(u->entryCount + 1));
        int *of = (int *)malloc(sizeof(int) * (size_t)(u->entryCount + 1));
        int localCount = 0;
        int i, l;

        for (i = 0; i < u->entryCount; i++)
        {
            Entry *e = &u->entries[i];
            int b[4] = { e->box[0], e->box[1], e->box[2], e->box[3] };
            int merged = 1;

            while (merged)
            {
                merged = 0;

                for (l = 0; l < localCount; l++)
                {
                    int *o = loc[l].box;
                    int k;

                    if (!loc[l].alive || (loc[l].page != e->page) || (b[2] < o[0]) || (o[2] < b[0]) || (b[3] < o[1]) || (o[3] < b[1]))
                    {
                        continue;
                    }

                    b[0] = min(b[0], o[0]);
                    b[1] = min(b[1], o[1]);
                    b[2] = max(b[2], o[2]);
                    b[3] = max(b[3], o[3]);
                    loc[l].alive = 0;

                    for (k = 0; k < i; k++)
                    {
                        if (of[k] == l)
                        {
                            of[k] = localCount;
                        }
                    }

                    merged = 1;
                    break;
                }
            }

            memcpy(loc[localCount].box, b, sizeof(b));
            loc[localCount].page = e->page;
            loc[localCount].alive = 1;
            of[i] = localCount++;
        }

        for (l = 0; l < localCount; l++)
        {
            const int *box = loc[l].box;
            const uint16_t *px = loc[l].alive ? page(loc[l].page) : NULL;
            int x0 = box[0], y0 = box[1], x1 = box[2], y1 = box[3];
            int tw = x1 - x0 + 1, th = y1 - y0 + 1;
            uint16_t *pix;
            unsigned long h;
            Region *r = NULL;
            int y, k;

            if (!loc[l].alive)
            {
                continue;
            }

            if (px == NULL)
            {
                snprintf(g->error, sizeof(g->error), "%s: texture page %d is missing", u->name, loc[l].page);
                free(loc);
                free(of);
                return 0;
            }

            pix = (uint16_t *)malloc((size_t)tw * th * 2);

            for (y = 0; y < th; y++)
            {
                memcpy(pix + y * tw, px + (y0 + y) * 256 + x0, (size_t)tw * 2);
            }

            h = hash_pixels(pix, tw * th, tw, th);

            for (k = 0; k < g->regionCount; k++)
            {
                Region *c = g->regions[k];

                if ((c->hash == h) && (c->tw == tw) && (c->th == th) && (memcmp(c->pix, pix, (size_t)tw * th * 2) == 0))
                {
                    r = c;
                    break;
                }
            }

            if (r == NULL)
            {
                r = (Region *)calloc(1, sizeof(Region));
                r->pix = pix;
                r->tw = tw;
                r->th = th;
                r->hash = h;
                region_colours(r);
                r->mode = (r->colourCount <= 16) ? 0 : ((r->colourCount <= 256) ? 1 : 2);
                r->pw = (tw + per_word(r->mode) - 1) / per_word(r->mode);
                r->index = g->regionCount;

                if (g->regionCount == capacity)
                {
                    capacity *= 2;
                    g->regions = (Region **)realloc(g->regions, sizeof(Region *) * (size_t)capacity);
                }

                g->regions[g->regionCount++] = r;
            }
            else
            {
                free(pix);
            }

            r->users |= (uint64_t)1 << a;

            for (i = 0; i < u->entryCount; i++)
            {
                if (of[i] == l)
                {
                    u->entries[i].region = r;
                    memcpy(u->entries[i].regionBox, box, sizeof(int[4]));
                }
            }
        }

        free(loc);
        free(of);
    }

    return 1;
}

/* --- fewer colours: median cut --- */

typedef struct
{
    uint16_t c;
    int count;
} ColourCount;

static int sort_channel;

static int channel(uint16_t c, int ch)
{
    return (c >> (ch * 5)) & 31;
}

static int compare_channel(const void *a, const void *b)
{
    const ColourCount *x = (const ColourCount *)a;
    const ColourCount *y = (const ColourCount *)b;
    int d = channel(x->c, sort_channel) - channel(y->c, sort_channel);

    return (d != 0) ? d : ((int)x->c - (int)y->c);
}

/* the region's colours down to `k` (16 or 256), its mode one step down */
static void reduce(Region *r)
{
    int n = r->tw * r->th;
    int k = (r->mode == 2) ? 256 : 16;
    ColourCount *cols = (ColourCount *)malloc(sizeof(ColourCount) * (size_t)(r->colourCount + 1));
    int colCount = 0;
    int keep0 = 0;
    /* boxes: ranges [start, end) of cols */
    int (*boxes)[2] = (int (*)[2])malloc(sizeof(int[2]) * (size_t)(k + 1));
    int boxCount = 0;
    uint16_t *to_value;
    int i, b;

    for (i = 0; i < r->colourCount; i++)
    {
        if (r->colours[i] == 0)
        {
            keep0 = 1;
            continue;
        }

        cols[colCount].c = r->colours[i];
        cols[colCount].count = 0;
        colCount++;
    }

    for (i = 0; i < n; i++)
    {
        uint16_t c = r->pix[i];
        int lo = 0, hi = colCount - 1;

        if (c == 0)
        {
            continue;
        }

        while (lo < hi)
        {
            int mid = (lo + hi) / 2;

            if (cols[mid].c < c)
            {
                lo = mid + 1;
            }
            else
            {
                hi = mid;
            }
        }

        cols[lo].count++;
    }

    if (keep0)
    {
        k--;
    }

    boxes[0][0] = 0;
    boxes[0][1] = colCount;
    boxCount = 1;

    while (boxCount < k)
    {
        long long bestScore = -1;
        int best = -1;
        int bestCh = 0;

        for (b = 0; b < boxCount; b++)
        {
            int lo[3] = { 31, 31, 31 }, hi[3] = { 0, 0, 0 };
            long long total = 0;
            int ch, range = 0, rangeCh = 0;

            if (boxes[b][1] - boxes[b][0] < 2)
            {
                continue;
            }

            for (i = boxes[b][0]; i < boxes[b][1]; i++)
            {
                for (ch = 0; ch < 3; ch++)
                {
                    lo[ch] = min(lo[ch], channel(cols[i].c, ch));
                    hi[ch] = max(hi[ch], channel(cols[i].c, ch));
                }

                total += cols[i].count;
            }

            for (ch = 0; ch < 3; ch++)
            {
                if (hi[ch] - lo[ch] > range)
                {
                    range = hi[ch] - lo[ch];
                    rangeCh = ch;
                }
            }

            if ((long long)range * total > bestScore)
            {
                bestScore = (long long)range * total;
                best = b;
                bestCh = rangeCh;
            }
        }

        if ((best < 0) || (bestScore == 0))
        {
            break;
        }

        {
            int s = boxes[best][0], e = boxes[best][1];
            long long total = 0, acc = 0;
            int cut;

            sort_channel = bestCh;
            qsort(cols + s, (size_t)(e - s), sizeof(ColourCount), compare_channel);

            for (i = s; i < e; i++)
            {
                total += cols[i].count;
            }

            for (cut = s + 1; cut < e; cut++)
            {
                acc += cols[cut - 1].count;

                if (acc * 2 >= total)
                {
                    break;
                }
            }

            if (cut >= e)
            {
                cut = e - 1;
            }

            boxes[best][1] = cut;
            boxes[boxCount][0] = cut;
            boxes[boxCount][1] = e;
            boxCount++;
        }
    }

    /* each colour's replacement: its box's average, weighted by pixels;
     * to_value is indexed by the colour (all 65536) */
    to_value = (uint16_t *)calloc(65536, sizeof(uint16_t));

    for (b = 0; b < boxCount; b++)
    {
        long long w = 0, sum[3] = { 0, 0, 0 }, stp = 0;
        uint16_t rep;
        int ch;

        for (i = boxes[b][0]; i < boxes[b][1]; i++)
        {
            w += cols[i].count;
            stp += (cols[i].c & 0x8000) ? cols[i].count : 0;

            for (ch = 0; ch < 3; ch++)
            {
                sum[ch] += (long long)channel(cols[i].c, ch) * cols[i].count;
            }
        }

        if (w == 0)
        {
            w = 1;
        }

        rep = (uint16_t)(((stp * 2 > w) ? 0x8000 : 0) |
            (int)((sum[0] + w / 2) / w) | ((int)((sum[1] + w / 2) / w) << 5) | ((int)((sum[2] + w / 2) / w) << 10));

        if (rep == 0)
        {
            rep = 0x8000;       /* black, not transparent */
        }

        for (i = boxes[b][0]; i < boxes[b][1]; i++)
        {
            to_value[cols[i].c] = rep;
        }
    }

    for (i = 0; i < n; i++)
    {
        if (r->pix[i] != 0)
        {
            r->pix[i] = to_value[r->pix[i]];
        }
    }

    free(to_value);
    free(cols);
    free(boxes);

    region_colours(r);
    r->mode--;
    r->pw = (r->tw + per_word(r->mode) - 1) / per_word(r->mode);
}

/* --- layout --- */

static void row_masks(int x, int w, uint64_t masks[BLOCK_WORDS])
{
    int k;

    for (k = 0; k < BLOCK_WORDS; k++)
    {
        int lo = max(x, k * 64), hi = min(x + w, (k + 1) * 64);

        if (hi <= lo)
        {
            masks[k] = 0;
        }
        else if (hi - lo == 64)
        {
            masks[k] = ~(uint64_t)0;
        }
        else
        {
            masks[k] = (((uint64_t)1 << (hi - lo)) - 1) << (lo - k * 64);
        }
    }
}

static int fits(Group *g, uint64_t units, int x, int y, int w, int h)
{
    uint64_t m[BLOCK_WORDS];
    int k0 = x / 64, k1 = (x + w - 1) / 64;
    int n;

    row_masks(x, w, m);

    for (n = 0; n < g->unitCount; n++)
    {
        int yy;

        if (!(units & ((uint64_t)1 << n)))
        {
            continue;
        }

        for (yy = y; yy < y + h; yy++)
        {
            int k;

            for (k = k0; k <= k1; k++)
            {
                if (g->occupied[n][yy][k] & m[k])
                {
                    return 0;
                }
            }
        }
    }

    return 1;
}

static void take(Group *g, uint64_t units, int x, int y, int w, int h)
{
    uint64_t m[BLOCK_WORDS];
    int n;

    row_masks(x, w, m);

    for (n = 0; n < g->unitCount; n++)
    {
        int yy, k;

        if (!(units & ((uint64_t)1 << n)))
        {
            continue;
        }

        for (yy = y; yy < y + h; yy++)
        {
            for (k = 0; k < BLOCK_WORDS; k++)
            {
                g->occupied[n][yy][k] |= m[k];
            }
        }
    }
}

static int fullness(Group *g, int n)
{
    int total = 0, y, k;

    for (y = 0; y < BLOCK_H; y++)
    {
        for (k = 0; k < BLOCK_WORDS; k++)
        {
            total += popcount64(g->occupied[n][y][k]);
        }
    }

    return total;
}

static int fullest(Group *g, uint64_t units)
{
    int best = -1, bestFull = -1, n;

    for (n = 0; n < g->unitCount; n++)
    {
        if ((units & ((uint64_t)1 << n)) && (fullness(g, n) > bestFull))
        {
            bestFull = fullness(g, n);
            best = n;
        }
    }

    return best;
}

static uint64_t blocks_of(Group *g, uint64_t users)
{
    uint64_t b = users;
    int n;

    for (n = 0; n < g->unitCount; n++)
    {
        if (users & ((uint64_t)1 << n))
        {
            b |= g->units[n].neighbourOf;
        }
    }

    return b;
}

static int compare_place(const void *a, const void *b)
{
    const Region *x = *(const Region *const *)a;
    const Region *y = *(const Region *const *)b;
    int d = popcount64(y->users) - popcount64(x->users);

    if (d == 0)
    {
        d = y->pw * y->th - x->pw * x->th;
    }

    return (d != 0) ? d : (x->index - y->index);
}

static int compare_area(const void *a, const void *b)
{
    const Region *x = *(const Region *const *)a;
    const Region *y = *(const Region *const *)b;
    int d = y->pw * y->th - x->pw * x->th;

    return (d != 0) ? d : (x->index - y->index);
}

static int compare_for_tables(const void *a, const void *b)
{
    const Region *x = *(const Region *const *)a;
    const Region *y = *(const Region *const *)b;
    int d = x->mode - y->mode;

    if (d == 0)
    {
        d = y->colourCount - x->colourCount;
    }

    return (d != 0) ? d : (x->index - y->index);
}

static Table **table_order;

static int compare_tables(const void *a, const void *b)
{
    const Table *x = *(const Table *const *)a;
    const Table *y = *(const Table *const *)b;
    int d = x->mode - y->mode;

    if (d == 0)
    {
        d = popcount64(y->own) - popcount64(x->own);
    }

    return (d != 0) ? d : (x->index - y->index);
}

/* how many colours the union of a table's and a region's has */
static int union_count(const uint16_t *a, int na, const uint16_t *b, int nb)
{
    int i = 0, j = 0, n = 0;

    while ((i < na) || (j < nb))
    {
        if ((j >= nb) || ((i < na) && (a[i] < b[j])))
        {
            i++;
        }
        else if ((i >= na) || (b[j] < a[i]))
        {
            j++;
        }
        else
        {
            i++;
            j++;
        }

        n++;
    }

    return n;
}

static void table_add(Table *t, const uint16_t *b, int nb)
{
    uint16_t merged[256 + 256];
    int i = 0, j = 0, n = 0;

    while (((i < t->count) || (j < nb)) && (n < 256))
    {
        if ((j >= nb) || ((i < t->count) && (t->colours[i] < b[j])))
        {
            merged[n++] = t->colours[i++];
        }
        else if ((i >= t->count) || (b[j] < t->colours[i]))
        {
            merged[n++] = b[j++];
        }
        else
        {
            merged[n++] = t->colours[i++];
            j++;
        }
    }

    memcpy(t->colours, merged, sizeof(uint16_t) * (size_t)n);
    t->count = n;
}

/* Places every region and colour table: 1, or 0 with *noRoom the unit
 * whose block ran out (-1: a region too wide to place at all). */
static int layout(Group *g, int *noRoom)
{
    Region **order = (Region **)malloc(sizeof(Region *) * (size_t)g->regionCount);
    int i, n;

    memset(g->occupied, 0, sizeof(*g->occupied) * (size_t)g->unitCount);

    for (i = 0; i < g->regionCount; i++)
    {
        g->regions[i]->blocks = blocks_of(g, g->regions[i]->users);
        g->regions[i]->table = NULL;
        order[i] = g->regions[i];
    }

    /* a unit's own textures in its block; a place free in every block that
     * wants it first */
    qsort(order, (size_t)g->regionCount, sizeof(Region *), compare_place);

    for (i = 0; i < g->regionCount; i++)
    {
        Region *r = order[i];
        int span = (r->mode == 0) ? 64 : ((r->mode == 1) ? 128 : 256);
        int found = 0;
        int pass;

        if (r->pw > span)
        {
            snprintf(g->error, sizeof(g->error), "a texture is too wide (%d pixels)", r->pw);
            *noRoom = -1;
            free(order);
            return 0;
        }

        for (pass = 0; (pass < 2) && !found; pass++)
        {
            uint64_t group = (pass == 0) ? r->blocks : r->users;
            int x, y;

            for (y = 0; (y + r->th <= BLOCK_H) && !found; y++)
            {
                for (x = 0; x + r->pw <= BLOCK_W; x += 4)
                {
                    if ((x % 64) + r->pw > span)
                    {
                        continue;
                    }

                    if (fits(g, group, x, y, r->pw, r->th))
                    {
                        r->atX = x;
                        r->atY = y;
                        found = 1;
                        break;
                    }
                }
            }
        }

        if (!found)
        {
            *noRoom = fullest(g, r->users);
            free(order);
            return 0;
        }

        take(g, r->users, r->atX, r->atY, r->pw, r->th);
    }

    /* then the neighbours' blocks, where the place is still free */
    qsort(order, (size_t)g->regionCount, sizeof(Region *), compare_area);

    for (i = 0; i < g->regionCount; i++)
    {
        Region *r = order[i];
        uint64_t keep = r->users;

        for (n = 0; n < g->unitCount; n++)
        {
            uint64_t bit = (uint64_t)1 << n;

            if ((r->blocks & bit) && !(r->users & bit) && fits(g, bit, r->atX, r->atY, r->pw, r->th))
            {
                take(g, bit, r->atX, r->atY, r->pw, r->th);
                keep |= bit;
            }
        }

        r->blocks = keep;
    }

    /* colour tables, shared where the colours fit (16 for 4-bit, 256 for
     * 8-bit); 4-bit first, the most colours first */
    free(g->tables);
    g->tables = (Table *)calloc((size_t)g->regionCount + 1, sizeof(Table));
    g->tableCount = 0;

    {
        int count = 0;

        for (i = 0; i < g->regionCount; i++)
        {
            if (g->regions[i]->mode < 2)
            {
                order[count++] = g->regions[i];
            }
        }

        qsort(order, (size_t)count, sizeof(Region *), compare_for_tables);

        for (i = 0; i < count; i++)
        {
            Region *r = order[i];
            int cap = (r->mode == 0) ? 16 : 256;
            Table *best = NULL;
            int bestCount = 0;
            int t;

            for (t = 0; t < g->tableCount; t++)
            {
                Table *c = &g->tables[t];
                int u;

                if (c->mode != r->mode)
                {
                    continue;
                }

                u = union_count(c->colours, c->count, r->colours, r->colourCount);

                if ((u <= cap) && ((best == NULL) || (u < bestCount)))
                {
                    best = c;
                    bestCount = u;
                }
            }

            if (best == NULL)
            {
                best = &g->tables[g->tableCount];
                best->mode = r->mode;
                best->index = g->tableCount;
                g->tableCount++;
            }

            table_add(best, r->colours, r->colourCount);
            best->blocks |= r->blocks;
            best->own |= r->users;
            r->table = best;
        }
    }

    table_order = (Table **)malloc(sizeof(Table *) * (size_t)(g->tableCount + 1));

    for (i = 0; i < g->tableCount; i++)
    {
        table_order[i] = &g->tables[i];
    }

    qsort(table_order, (size_t)g->tableCount, sizeof(Table *), compare_tables);

    for (i = 0; i < g->tableCount; i++)
    {
        Table *t = table_order[i];
        int length = (t->mode == 0) ? 16 : 256;
        int found = 0;
        int pass;
        uint64_t keep;

        for (pass = 0; (pass < 2) && !found; pass++)
        {
            uint64_t group = (pass == 0) ? t->blocks : t->own;
            int x, y;

            for (y = BLOCK_H - 1; (y >= 0) && !found; y--)
            {
                for (x = 0; x + length <= BLOCK_W; x += 16)
                {
                    if (fits(g, group, x, y, length, 1))
                    {
                        t->atX = x;
                        t->atY = y;
                        found = 1;
                        break;
                    }
                }
            }
        }

        if (!found)
        {
            *noRoom = fullest(g, t->own);
            free(table_order);
            free(order);
            return 0;
        }

        keep = t->own;
        take(g, keep, t->atX, t->atY, length, 1);

        for (n = 0; n < g->unitCount; n++)
        {
            uint64_t bit = (uint64_t)1 << n;

            if ((t->blocks & bit) && !(t->own & bit) && fits(g, bit, t->atX, t->atY, length, 1))
            {
                take(g, bit, t->atX, t->atY, length, 1);
                keep |= bit;
            }
        }

        t->blocks = keep;
    }

    /* a region's texels show in a block only if its table is there too */
    for (i = 0; i < g->regionCount; i++)
    {
        Region *r = g->regions[i];

        if (r->table != NULL)
        {
            r->clutX = r->table->atX;
            r->clutY = r->table->atY;
            r->blocks &= r->table->blocks | r->users;
        }
    }

    free(table_order);
    free(order);

    return 1;
}

static int compare_names(const void *a, const void *b)
{
    return strcmp(((const Unit *)a)->name, ((const Unit *)b)->name);
}

/* the region of `unit` to give fewer colours: the largest (then the deepest) */
static Region *largest_region(Group *g, uint64_t unitBit, Region *skip[4], int skipCount)
{
    Region *best = NULL;
    int i, k;

    for (i = 0; i < g->regionCount; i++)
    {
        Region *r = g->regions[i];
        int skipped = 0;

        if (!(r->users & unitBit) || (r->mode == 0))
        {
            continue;
        }

        for (k = 0; k < skipCount; k++)
        {
            skipped |= (skip[k] == r);
        }

        if (skipped)
        {
            continue;
        }

        if ((best == NULL) || (r->pw * r->th > best->pw * best->th) ||
            ((r->pw * r->th == best->pw * best->th) && (r->mode > best->mode)))
        {
            best = r;
        }
    }

    return best;
}

/* --- one group: read, lay out, write --- */

/* as every .crm on the disc starts */
static const unsigned char crm_header[36] = {
    0x10, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
};

static int convert_group(Group *g, const char *lost, int *reducedOut)
{
    int reduced = 0;
    int budget = BLOCK_W * BLOCK_H * 70 / 100;
    char order[MAX_UNITS];
    int i, a;

    link_neighbours(g);

    if (!make_regions(g))
    {
        return 0;
    }

    g->occupied = calloc((size_t)g->unitCount, sizeof(*g->occupied));

    /* first without trying: each unit's own textures down to 70% of its
     * block, the units in name order */
    for (a = 0; a < g->unitCount; a++)
    {
        order[a] = (char)a;
    }

    for (a = 0; a < g->unitCount; a++)
    {
        int b;

        for (b = a + 1; b < g->unitCount; b++)
        {
            if (strcmp(g->units[(int)order[b]].name, g->units[(int)order[a]].name) < 0)
            {
                char t = order[a];

                order[a] = order[b];
                order[b] = t;
            }
        }
    }

    for (a = 0; a < g->unitCount; a++)
    {
        uint64_t bit = (uint64_t)1 << order[a];

        for (;;)
        {
            long own = 0;
            Region *r;

            for (i = 0; i < g->regionCount; i++)
            {
                if (g->regions[i]->users & bit)
                {
                    own += g->regions[i]->pw * g->regions[i]->th;
                }
            }

            if (own <= budget)
            {
                break;
            }

            r = largest_region(g, bit, NULL, 0);

            if (r == NULL)
            {
                break;
            }

            reduce(r);
            reduced++;
        }
    }

    for (;;)
    {
        int noRoom = -1;
        Region *done[4];
        int k;

        if (layout(g, &noRoom))
        {
            break;
        }

        if (noRoom < 0)
        {
            return 0;
        }

        for (k = 0; k < 4; k++)
        {
            done[k] = largest_region(g, (uint64_t)1 << noRoom, done, k);

            if (done[k] == NULL)
            {
                break;
            }

            reduce(done[k]);
            reduced++;
        }

        if (k == 0)
        {
            snprintf(g->error, sizeof(g->error), "%s: its textures don't fit even at 16 colours", g->units[noRoom].name);
            return 0;
        }
    }

    *reducedOut = reduced;

    /* each unit's block and entries */
    {
        uint16_t *image = (uint16_t *)malloc(BLOCK_W * BLOCK_H * 2);

        for (a = 0; a < g->unitCount; a++)
        {
            Unit *u = &g->units[a];
            uint64_t bit = (uint64_t)1 << a;
            char path[MAX_PATH];
            int t;

            memset(image, 0, BLOCK_W * BLOCK_H * 2);

            for (i = 0; i < g->regionCount; i++)
            {
                Region *r = g->regions[i];
                int y;

                if (!(r->blocks & bit))
                {
                    continue;
                }

                for (y = 0; y < r->th; y++)
                {
                    uint16_t *line = image + (r->atY + y) * BLOCK_W + r->atX;
                    const uint16_t *row = r->pix + y * r->tw;
                    int px;

                    if (r->mode == 2)
                    {
                        memcpy(line, row, (size_t)r->tw * 2);
                        continue;
                    }

                    for (px = 0; px < r->pw; px++)
                    {
                        int per = per_word(r->mode);
                        int bits = 16 / per;
                        uint16_t w = 0;
                        int k;

                        for (k = 0; k < per; k++)
                        {
                            int tx = px * per + k;

                            if (tx < r->tw)
                            {
                                const uint16_t *found = (const uint16_t *)bsearch(&row[tx], r->table->colours,
                                    (size_t)r->table->count, 2, compare_u16);

                                w |= (uint16_t)((found - r->table->colours) << (k * bits));
                            }
                        }

                        line[px] = w;
                    }
                }
            }

            for (t = 0; t < g->tableCount; t++)
            {
                Table *tb = &g->tables[t];

                if (tb->blocks & bit)
                {
                    memcpy(image + tb->atY * BLOCK_W + tb->atX, tb->colours, (size_t)tb->count * 2);
                }
            }

            /* the entries */
            for (i = 0; i < u->entryCount; i++)
            {
                Entry *e = &u->entries[i];
                Region *r = e->region;
                unsigned char *p = u->data + u->body + e->off;
                int base = (r->atX / 64) * 64;
                int per = per_word(r->mode);
                int texel0 = (r->atX - base) * per;
                int abr = (e->tpage >> 5) & 3;
                int tpage = (r->mode << 7) | (abr << 5) | ((512 + base) >> 6);
                int clut = (r->mode < 2) ? ((r->clutY << 6) | ((512 + r->clutX) >> 4)) : 0;
                int k;

                for (k = 0; k < 3; k++)
                {
                    int uu = e->us[k] - e->regionBox[0] + texel0;
                    int vv = e->vs[k] - e->regionBox[1] + r->atY;

                    if ((uu < 0) || (uu > 255) || (vv < 0) || (vv > 255))
                    {
                        snprintf(g->error, sizeof(g->error), "%s: a texture landed out of its page", u->name);
                        free(image);
                        return 0;
                    }

                    p[k * 4] = (unsigned char)uu;
                    p[k * 4 + 1] = (unsigned char)vv;
                }

                p[2] = (unsigned char)clut;
                p[3] = (unsigned char)(clut >> 8);
                p[6] = (unsigned char)tpage;
                p[7] = (unsigned char)(tpage >> 8);
            }

            /* the unit's VRAM block, and no animated textures for now (they
             * move rectangles in the Remaster's coordinates) */
            {
                unsigned char *h = u->data + u->body + 0x9C;

                memset(h, 0, 4);
                h[4] = BLOCK_W & 0xFF;
                h[5] = BLOCK_W >> 8;
                h[6] = BLOCK_H & 0xFF;
                h[7] = BLOCK_H >> 8;

                if (u->ani != 0)
                {
                    memset(u->data + u->body + u->ani, 0, 4);
                }
            }

            snprintf(path, sizeof(path), "%s\\%s.drm", lost, u->path);

            if (!write_file(path, u->data, (size_t)u->size, NULL, 0))
            {
                snprintf(g->error, sizeof(g->error), "cannot write %s", path);
                free(image);
                return 0;
            }

            snprintf(path, sizeof(path), "%s\\%s.crm", lost, u->path);

            if (!write_file(path, crm_header, sizeof(crm_header), image, BLOCK_W * BLOCK_H * 2))
            {
                snprintf(g->error, sizeof(g->error), "cannot write %s", path);
                free(image);
                return 0;
            }
        }

        free(image);
    }

    return 1;
}

static void free_group(Group *g)
{
    int i;

    for (i = 0; i < g->unitCount; i++)
    {
        free(g->units[i].data);
        free(g->units[i].entries);
    }

    for (i = 0; i < g->regionCount; i++)
    {
        free(g->regions[i]->pix);
        free(g->regions[i]->colours);
        free(g->regions[i]);
    }

    free(g->regions);
    free(g->tables);
    free(g->occupied);
    memset(g, 0, sizeof(*g));
}

/* the files of one pattern of a group ("UNDRCT\BIN\*.PCM") */
static int add_pattern(Group *g, const char *pattern)
{
    char query[MAX_PATH];
    char folder[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE h;
    char *slash;

    snprintf(query, sizeof(query), "%s\\AREA\\%s", remaster_dir, pattern);
    snprintf(folder, sizeof(folder), "%s", query);
    slash = strrchr(folder, '\\');
    *slash = '\0';
    h = FindFirstFileA(query, &found);

    if (h == INVALID_HANDLE_VALUE)
    {
        return 0;
    }

    do
    {
        char file[MAX_PATH];

        if (g->unitCount >= MAX_UNITS)
        {
            break;
        }

        snprintf(file, sizeof(file), "%s\\%s", folder, found.cFileName);

        if (!load_unit(g, file))
        {
            snprintf(g->error, sizeof(g->error), "%s can't be read", found.cFileName);
            FindClose(h);
            return 0;
        }
    } while (FindNextFileA(h, &found));

    FindClose(h);

    /* the units in name order, as the converter reads them */
    return 1;
}

/* The objects the Lost Levels use that the disc lacks: every object of the
 * Remaster's OBJECT folder with a .PCM (the disc has none of them) */
static int copy_objects(const char *lost, int *copied)
{
    char query[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE h;

    *copied = 0;
    snprintf(query, sizeof(query), "%s\\OBJECT\\*", remaster_dir);
    h = FindFirstFileA(query, &found);

    if (h == INVALID_HANDLE_VALUE)
    {
        return 0;
    }

    do
    {
        char name[64];
        char src[MAX_PATH];
        char dst[MAX_PATH];
        unsigned char *data;
        long size = 0;

        if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (found.cFileName[0] == '.') ||
            (strlen(found.cFileName) >= sizeof(name)))
        {
            continue;
        }

        snprintf(name, sizeof(name), "%s", found.cFileName);
        snprintf(src, sizeof(src), "%s\\OBJECT\\%s\\%s.PCM", remaster_dir, name, name);
        data = read_whole(src, &size);

        if (data == NULL)
        {
            continue;
        }

        _strlwr(name);
        snprintf(dst, sizeof(dst), "%s\\kain2\\object\\%s\\%s.drm", lost, name, name);

        if (write_file(dst, data, (size_t)size, NULL, 0))
        {
            (*copied)++;
        }

        free(data);
    } while (FindNextFileA(h, &found));

    FindClose(h);

    return 1;
}

int lost_levels_extract(const char *remaster, LostLevelsProgress progress, void *ctx, char *report, size_t reportSize)
{
    char lost[MAX_PATH];
    char path[MAX_PATH];
    FILE *units;
    int objects = 0;
    int gi;
    int ok = 1;

    if ((report != NULL) && (reportSize > 0))
    {
        report[0] = '\0';
    }

    snprintf(remaster_dir, sizeof(remaster_dir), "%s", remaster);
    lost_levels_folder(lost, sizeof(lost));
    CreateDirectoryA(lost, NULL);

    /* not ready while it works */
    snprintf(path, sizeof(path), "%s\\" INDEX_NAME, lost);
    DeleteFileA(path);

    snprintf(path, sizeof(path), "%s\\units.txt", lost);
    units = fopen(path, "w");

    if (units == NULL)
    {
        append(report, reportSize, "Cannot write to %s.\n", lost);
        return 0;
    }

    fprintf(units, "# The Lost Levels' units the disc lacks borrow %s's bigfile directory\n", BORROWED_UNIT);

    for (gi = 0; (gi < (int)(sizeof(groups) / sizeof(groups[0]))) && ok; gi++)
    {
        Group *g = (Group *)calloc(1, sizeof(Group));
        int reduced = 0;
        int p;

        say(progress, ctx, "Converting the %s (its textures from the Remaster's pages)...", groups[gi].name);

        for (p = 0; groups[gi].files[p] != NULL; p++)
        {
            if (!add_pattern(g, groups[gi].files[p]) && (g->error[0] != '\0'))
            {
                break;
            }
        }

        qsort(g->units, (size_t)g->unitCount, sizeof(Unit), compare_names);

        if ((g->unitCount == 0) || (g->error[0] != '\0') || !convert_group(g, lost, &reduced))
        {
            append(report, reportSize, "%s: %s\n", groups[gi].name,
                (g->error[0] != '\0') ? g->error : "its units weren't found in the Remaster's AREA folder");
            ok = 0;
        }
        else
        {
            int a;

            for (a = 0; a < g->unitCount; a++)
            {
                if (strcmp(g->units[a].name, BORROWED_UNIT) != 0)
                {
                    fprintf(units, "%s = %s\n", g->units[a].name, BORROWED_UNIT);
                }
            }
        }

        free_group(g);
        free(g);
    }

    fclose(units);

    if (ok)
    {
        say(progress, ctx, "Copying the objects the disc lacks...");
        copy_objects(lost, &objects);
    }

    free_pages();

    if (ok)
    {
        FILE *index;

        snprintf(path, sizeof(path), "%s\\" INDEX_NAME, lost);
        index = fopen(path, "w");

        if (index != NULL)
        {
            fprintf(index, "objects %d\nversion %d\n", objects, INDEX_VERSION);
            fclose(index);
        }
        else
        {
            ok = 0;
        }
    }

    return ok;
}
