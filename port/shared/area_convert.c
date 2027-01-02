/*
 * The converter of the Remaster's areas (area_convert.h). It is
 * tools/lost_levels/ll_area.py in C, step for step:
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "area_convert.h"
#include "lost_levels.h"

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

/* --- sets of units --- */

static int has(const UnitSet *s, int unit)
{
    return (s->bits[unit / 64] >> (unit % 64)) & 1;
}

static void add(UnitSet *s, int unit)
{
    s->bits[unit / 64] |= (uint64_t)1 << (unit % 64);
}

static void join(UnitSet *s, const UnitSet *other)
{
    int i;

    for (i = 0; i < MAX_UNITS / 64; i++)
    {
        s->bits[i] |= other->bits[i];
    }
}

static int size_of(const UnitSet *s)
{
    int i, n = 0;

    for (i = 0; i < MAX_UNITS / 64; i++)
    {
        n += popcount64(s->bits[i]);
    }

    return n;
}

static UnitSet only(int unit)
{
    UnitSet s = { 0 };

    add(&s, unit);

    return s;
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
const uint16_t *area_convert_page(int n)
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

void area_convert_open(const char *remaster)
{
    snprintf(remaster_dir, sizeof(remaster_dir), "%s", remaster);
}

void area_convert_close(void)
{
    int i;

    for (i = 0; i < MAX_PAGES; i++)
    {
        free(pages[i]);
        pages[i] = NULL;
    }
}

/* --- units and regions --- */

struct Region
{
    uint16_t *pix;          /* tw x th */
    int tw, th, pw;
    int mode;               /* 0 4-bit, 1 8-bit, 2 16-bit */
    uint16_t *colours;      /* sorted */
    int colourCount;
    UnitSet users;
    UnitSet blocks;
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
    UnitSet blocks;
    UnitSet own;
    int atX, atY;
    int index;
};

int area_convert_colour_order(const void *a, const void *b)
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
    qsort(s, (size_t)n, 2, area_convert_colour_order);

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

/* a texture entry (TextureFT3, or an object's TextureMT3: the same first
 * 12 bytes): its corners and the box they cover on their page */
static void read_entry(Entry *e, const unsigned char *p)
{
    int k;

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

/* one more unit in the group: 1, or 0 for a file that is no unit */
static int load_unit(Group *g, const char *file)
{
    Unit *u = &g->units[g->unitCount];
    const char *base = strrchr(file, '\\');
    uint32_t n, length, su, texStart, texEnd, off;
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
    u->data = lost_levels_read_file(file, &u->size);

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
    length = (uint32_t)(u->size - u->body);

    if (u->terrain > length - 0x3C)
    {
        free(u->data);
        return 0;
    }

    u->ani = le32(u->data + u->body + u->terrain + 0x28);
    su = le32(u->data + u->body + u->terrain + 0x30);
    texStart = le32(u->data + u->body + u->terrain + 0x34);
    texEnd = le32(u->data + u->body + u->terrain + 0x38);

    /* `su`: the StreamUnitPortals, for link_neighbours */
    if ((su > length - 4) || (u->ani > length - 4) || (texEnd > length))
    {
        free(u->data);
        return 0;
    }

    u->entryCount = (texEnd > texStart) ? (int)((texEnd - texStart) / 12) : 0;
    u->entries = (Entry *)calloc((size_t)(u->entryCount > 0 ? u->entryCount : 1), sizeof(Entry));

    for (i = 0, off = texStart; i < u->entryCount; i++, off += 12)
    {
        u->entries[i].off = (long)off;
        read_entry(&u->entries[i], u->data + u->body + off);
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
                    add(&u->neighbours, b);
                }
            }
        }
    }

    for (a = 0; a < g->unitCount; a++)
    {
        int b;

        for (b = 0; b < g->unitCount; b++)
        {
            if (has(&g->units[b].neighbours, a))
            {
                add(&g->units[a].neighbourOf, b);
            }
        }
    }
}

static unsigned long hash_pixels(const uint16_t *pix, int n, int tw, int th)
{
    uint32_t h = 2166136261u ^ (unsigned long)(tw * 977 + th);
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

            if (e->done)
            {
                of[i] = -1;
                continue;
            }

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
            const uint16_t *px = loc[l].alive ? area_convert_page(loc[l].page) : NULL;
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

            add(&r->users, a);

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

int area_convert_sixteen_colours(uint16_t *pix, int w, int h, uint16_t colours[16])
{
    Region r = { 0 };

    r.pix = pix;
    r.tw = w;
    r.th = h;
    r.mode = 1;
    region_colours(&r);

    if (r.colourCount > 16)
    {
        reduce(&r);
    }

    memcpy(colours, r.colours, (size_t)r.colourCount * sizeof(*colours));
    free(r.colours);

    return r.colourCount;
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

static int fits(Group *g, const UnitSet *units, int x, int y, int w, int h)
{
    uint64_t m[BLOCK_WORDS];
    int k0 = x / 64, k1 = (x + w - 1) / 64;
    int n;

    row_masks(x, w, m);

    for (n = 0; n < g->unitCount; n++)
    {
        int yy;

        if (!has(units, n))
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

static void take(Group *g, const UnitSet *units, int x, int y, int w, int h)
{
    uint64_t m[BLOCK_WORDS];
    int n;

    row_masks(x, w, m);

    for (n = 0; n < g->unitCount; n++)
    {
        int yy, k;

        if (!has(units, n))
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

static int fullest(Group *g, const UnitSet *units)
{
    int best = -1, bestFull = -1, n;

    for (n = 0; n < g->unitCount; n++)
    {
        if (has(units, n) && (fullness(g, n) > bestFull))
        {
            bestFull = fullness(g, n);
            best = n;
        }
    }

    return best;
}

/* the units whose blocks want it: those that use it, and those that show one of these through a doorway */
static UnitSet blocks_of(Group *g, const UnitSet *users)
{
    UnitSet b = *users;
    int n;

    for (n = 0; n < g->unitCount; n++)
    {
        if (has(users, n))
        {
            join(&b, &g->units[n].neighbourOf);
        }
    }

    return b;
}

static int compare_place(const void *a, const void *b)
{
    const Region *x = *(const Region *const *)a;
    const Region *y = *(const Region *const *)b;
    int d = size_of(&y->users) - size_of(&x->users);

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
        d = size_of(&y->own) - size_of(&x->own);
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

    if (g->preset != NULL)
    {
        memcpy(g->occupied, g->preset, sizeof(*g->occupied) * (size_t)g->unitCount);
    }
    else
    {
        memset(g->occupied, 0, sizeof(*g->occupied) * (size_t)g->unitCount);
    }

    for (i = 0; i < g->regionCount; i++)
    {
        g->regions[i]->blocks = blocks_of(g, &g->regions[i]->users);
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
            const UnitSet *group = (pass == 0) ? &r->blocks : &r->users;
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
            *noRoom = fullest(g, &r->users);
            free(order);
            return 0;
        }

        take(g, &r->users, r->atX, r->atY, r->pw, r->th);
    }

    /* then the neighbours' blocks, where the place is still free */
    qsort(order, (size_t)g->regionCount, sizeof(Region *), compare_area);

    for (i = 0; i < g->regionCount; i++)
    {
        Region *r = order[i];
        UnitSet keep = r->users;

        for (n = 0; n < g->unitCount; n++)
        {
            UnitSet one = only(n);

            if (has(&r->blocks, n) && !has(&r->users, n) && fits(g, &one, r->atX, r->atY, r->pw, r->th))
            {
                take(g, &one, r->atX, r->atY, r->pw, r->th);
                add(&keep, n);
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
            join(&best->blocks, &r->blocks);
            join(&best->own, &r->users);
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
        UnitSet keep;

        for (pass = 0; (pass < 2) && !found; pass++)
        {
            const UnitSet *group = (pass == 0) ? &t->blocks : &t->own;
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
            *noRoom = fullest(g, &t->own);
            free(table_order);
            free(order);
            return 0;
        }

        keep = t->own;
        take(g, &keep, t->atX, t->atY, length, 1);

        for (n = 0; n < g->unitCount; n++)
        {
            UnitSet one = only(n);

            if (has(&t->blocks, n) && !has(&t->own, n) && fits(g, &one, t->atX, t->atY, length, 1))
            {
                take(g, &one, t->atX, t->atY, length, 1);
                add(&keep, n);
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

            for (n = 0; n < MAX_UNITS / 64; n++)
            {
                r->blocks.bits[n] &= r->table->blocks.bits[n] | r->users.bits[n];
            }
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
static Region *largest_region(Group *g, int unit, Region *skip[4], int skipCount)
{
    Region *best = NULL;
    int i, k;

    for (i = 0; i < g->regionCount; i++)
    {
        Region *r = g->regions[i];
        int skipped = 0;

        if (!has(&r->users, unit) || (r->mode == 0))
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

/* How a .crm starts: as a TIM of 16-bit pixels, with the size of the block at its end */
static const uint32_t crm_header[9] = { 0x10, 2, 0x80004, 0, 0x2000200, 0, 0, BLOCK_W, BLOCK_H };

int area_convert_group(Group *g, const char *out)
{
    int budget = BLOCK_W * BLOCK_H * 70 / 100;
    int i, a;

    link_neighbours(g);

    if (g->image == NULL)
    {
        g->started = -1;
    }

    if (!make_regions(g))
    {
        return 0;
    }

    /* The started block has no row for a table of 256 colours, so what shows through its
     * unit's doorways gets 16 */
    for (a = 0; (g->started >= 0) && (a < g->unitCount); a++)
    {
        for (i = 0; has(&g->units[g->started].neighbours, a) && (i < g->regionCount); i++)
        {
            while ((g->regions[i]->mode > 0) && has(&g->regions[i]->users, a))
            {
                reduce(g->regions[i]);
            }
        }
    }

    g->occupied = calloc(MAX_UNITS, sizeof(*g->occupied));

    /* first without trying: each unit's own textures down to 70% of its block */
    for (a = 0; a < g->unitCount; a++)
    {
        for (;;)
        {
            long own = 0;
            Region *r;

            for (i = 0; i < g->regionCount; i++)
            {
                if (has(&g->regions[i]->users, a))
                {
                    own += g->regions[i]->pw * g->regions[i]->th;
                }
            }

            if (own <= budget)
            {
                break;
            }

            r = largest_region(g, a, NULL, 0);

            if (r == NULL)
            {
                break;
            }

            reduce(r);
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
            done[k] = largest_region(g, noRoom, done, k);

            if (done[k] == NULL)
            {
                break;
            }

            reduce(done[k]);
        }

        if (k == 0)
        {
            snprintf(g->error, sizeof(g->error), "%s: its textures don't fit even at 16 colours", g->units[noRoom].name);
            return 0;
        }
    }

    /* each unit's block and entries */
    {
        uint16_t *image = (uint16_t *)malloc(BLOCK_W * BLOCK_H * 2);

        for (a = 0; a < g->unitCount; a++)
        {
            Unit *u = &g->units[a];
            char path[MAX_PATH];
            int t;

            if (a == g->started)
            {
                memcpy(image, g->image, BLOCK_W * BLOCK_H * 2);
            }
            else
            {
                memset(image, 0, BLOCK_W * BLOCK_H * 2);
            }

            for (i = 0; i < g->regionCount; i++)
            {
                Region *r = g->regions[i];
                int y;

                if (!has(&r->blocks, a))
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
                                    (size_t)r->table->count, 2, area_convert_colour_order);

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

                if (has(&tb->blocks, a))
                {
                    memcpy(image + tb->atY * BLOCK_W + tb->atX, tb->colours, (size_t)tb->count * 2);
                }
            }

            /* the entries */
            for (i = 0; i < u->entryCount; i++)
            {
                if (u->entries[i].done)
                {
                    continue;
                }

                Entry *e = &u->entries[i];
                Region *r = e->region;
                unsigned char *p = entry_bytes(u, e);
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

            snprintf(path, sizeof(path), "%s\\%s.drm", out, u->path);

            if (!lost_levels_write_file(path, u->data, (size_t)u->size, NULL, 0))
            {
                snprintf(g->error, sizeof(g->error), "cannot write %s", path);
                free(image);
                return 0;
            }

            snprintf(path, sizeof(path), "%s\\%s.crm", out, u->path);

            if (!lost_levels_write_file(path, crm_header, sizeof(crm_header), image, BLOCK_W * BLOCK_H * 2))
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

/* The Remaster's objects with no textures of their own (no .crm): their
 * faces draw from the unit they are in, at the Remaster's places. Each unit
 * that places one gets its texture entries as entries of its own, so they
 * are laid out with the unit's; the object is written with them pointing
 * there (area_convert_write_objects). An object in several units of a group points the
 * same way in each: its pages are its own, so its regions are the same. */
int area_convert_objects(Group *g, const char *const *folders)
{
    int a;

    for (a = 0; a < g->unitCount; a++)
    {
        Unit *u = &g->units[a];
        const unsigned char *t = u->data + u->body + u->terrain;
        int count = (int)le32(t + 8), i;
        uint32_t list = le32(t + 0xC);

        for (i = 0; (i < count) && (u->body + (long)list + (i + 1) * 0x4C <= u->size); i++)
        {
            char name[UNIT_NAME + 1], file[MAX_PATH];
            unsigned char *d;
            long size = 0, body;
            int f, o, m, models, total = 0;
            Entry *grown;

            memcpy(name, u->data + u->body + list + i * 0x4C, UNIT_NAME);
            name[UNIT_NAME] = '\0';

            for (o = 0; (o < g->objectCount) && (_stricmp(g->objects[o].name, name) != 0); o++)
            {
            }

            if (o == g->objectCount)
            {
                for (f = 0, d = NULL; (folders[f] != NULL) && (d == NULL); f++)
                {
                    snprintf(file, sizeof(file), "%s\\%s\\%s\\%s.PCM", remaster_dir, folders[f], name, name);
                    d = lost_levels_read_file(file, &size);
                }

                if (d == NULL)
                {
                    continue;
                }

                body = (long)(((le32(d) + 512) / 512) * 512 * 4);

                /* its own textures (vramSize.x isn't -1), or room for no more */
                if ((body + 0x48 > size) || ((le32(d + body + 0x44) & 0xFFFF) != 0xFFFF) ||
                    (g->objectCount == (int)(sizeof(g->objects) / sizeof(g->objects[0]))))
                {
                    free(d);
                    continue;
                }

                snprintf(g->objects[o].name, sizeof(g->objects[o].name), "%s", name);
                _strlwr(g->objects[o].name);
                g->objects[o].data = d;
                g->objects[o].size = size;
                g->objectCount++;
            }
            else
            {
                /* once per unit */
                int seen = 0, j;

                for (j = 0; j < i; j++)
                {
                    seen |= (_strnicmp((const char *)u->data + u->body + list + j * 0x4C, name, UNIT_NAME) == 0);
                }

                if (seen)
                {
                    continue;
                }
            }

            d = g->objects[o].data;
            size = g->objects[o].size;
            body = (long)(((le32(d) + 512) / 512) * 512 * 4);
            models = (int)(int16_t)(d[body + 8] | (d[body + 9] << 8));

            for (m = 0; m < models; m++)
            {
                uint32_t model = le32(d + body + le32(d + body + 0xC) + m * 4);
                uint32_t start = le32(d + body + model + 0x30), end = le32(d + body + model + 0x34);

                total += ((start != 0) && (end > start) && (body + (long)end <= size)) ? (int)((end - start) / 16) : 0;
            }

            if (total == 0)
            {
                continue;
            }

            grown = (Entry *)realloc(u->entries, (size_t)(u->entryCount + total) * sizeof(Entry));

            if (grown == NULL)
            {
                snprintf(g->error, sizeof(g->error), "no memory for %s's objects", u->name);
                return 0;
            }

            u->entries = grown;

            for (m = 0; m < models; m++)
            {
                uint32_t model = le32(d + body + le32(d + body + 0xC) + m * 4);
                uint32_t start = le32(d + body + model + 0x30), end = le32(d + body + model + 0x34), off;

                if ((start == 0) || (end <= start) || (body + (long)end > size))
                {
                    continue;
                }

                for (off = start; off < end; off += 16)
                {
                    Entry *e = &u->entries[u->entryCount++];

                    memset(e, 0, sizeof(*e));
                    e->at = d + body + off;
                    read_entry(e, e->at);
                }
            }
        }
    }

    return 1;
}

int area_convert_write_objects(Group *g, const char *out)
{
    int o;

    for (o = 0; o < g->objectCount; o++)
    {
        char path[MAX_PATH];

        snprintf(path, sizeof(path), "%s\\kain2\\object\\%s\\%s.drm", out, g->objects[o].name, g->objects[o].name);

        if (!lost_levels_write_file(path, g->objects[o].data, (size_t)g->objects[o].size, NULL, 0))
        {
            snprintf(g->error, sizeof(g->error), "cannot write %s", path);
            return 0;
        }
    }

    return 1;
}

void area_convert_free(Group *g)
{
    int i;

    for (i = 0; i < g->objectCount; i++)
    {
        free(g->objects[i].data);
    }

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
    free(g->image);
    free(g->preset);
    memset(g, 0, sizeof(*g));
}

int area_convert_units(Group *g, const char *pattern)
{
    char query[MAX_PATH];
    char folder[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE h;
    char *slash;

    snprintf(query, sizeof(query), "%s\\%s", remaster_dir, pattern);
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

        if (g->unitCount == MAX_UNITS)
        {
            snprintf(g->error, sizeof(g->error), "there are more than %d units", MAX_UNITS);
            FindClose(h);
            return 0;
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

    qsort(g->units, (size_t)g->unitCount, sizeof(Unit), compare_names);

    return 1;
}

int area_convert_copy_objects(const char *folder, const char *out, int *copied)
{
    char query[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE h;
    int ok = 1;

    *copied = 0;
    snprintf(query, sizeof(query), "%s\\%s\\*", remaster_dir, folder);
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
        snprintf(src, sizeof(src), "%s\\%s\\%s\\%s.PCM", remaster_dir, folder, name, name);
        data = lost_levels_read_file(src, &size);

        if (data == NULL)
        {
            continue;
        }

        _strlwr(name);
        snprintf(dst, sizeof(dst), "%s\\kain2\\object\\%s\\%s.drm", out, name, name);

        if (lost_levels_write_file(dst, data, (size_t)size, NULL, 0))
        {
            (*copied)++;
        }
        else
        {
            ok = 0;
        }

        free(data);
    } while (FindNextFileA(h, &found));

    FindClose(h);

    return ok;
}
