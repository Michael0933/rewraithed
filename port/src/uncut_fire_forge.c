/*
 * -uncut: the Fire Forge as huba12, in huba18's place.
 *
 * With -uncut, aluka47 is the Water Forge (lost_levels.c). The disc's own
 * aluka47, the Fire Forge, comes back as a new unit, huba12, behind
 * huba11's doorway to huba18 (huba18, a dead end, is no longer reached).
 * Everything is made from the disc at start-up (mod_files.c serves it):
 *
 *  huba12.drm  aluka47's, turned a quarter turn (its doorway faces huba11's)
 *              and named huba12: its unit ID, its monsters' valid units and
 *              its scripts' objects follow. Its portal and its doorway's
 *              stream signal lead to huba11; the portal is the size of
 *              huba11's, placed so that the game's lining up of the two
 *              (portal box minimum on portal box minimum) puts the forge's
 *              doorway in the middle of huba11's and its floor on huba11's.
 *              huba11's doorway is a little wider and higher than the
 *              forge's: the forge's wall around its doorway is copied facing
 *              huba11, cut to huba11's doorway, in a BSP tree of its own (one
 *              leaf), so that the gap shows wall, not the inside of the forge.
 *  huba12.crm  a unit next to the main one is drawn with the main one's
 *  huba11.crm  textures, so the two share one block: huba11's (which also
 *              holds huba10's textures, huba11 being drawn from huba10),
 *              with the forge's textures added where they are free, the
 *              others moved to free places (their texture entries follow).
 *  huba11.drm  its portal and stream signal to huba18 lead to huba12.
 *  huba12.snf/.smf  aluka47's sounds.
 *
 * huba12 borrows aluka47's bigfile directory (its objects' files).
 *
 * A level is a relocatable memory image: a table of the body offsets that
 * hold pointers, then the body (Level at 0). Growing a list moves what
 * follows it, and every pointer to the moved data follows (grow()).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_fire_forge.h"

#define FORGE           "aluka47"
#define FORGE_HOST      "aluka14"
#define NEW_UNIT        "huba12"
#define HOST            "huba11"
#define HOST_NEXT       "huba10"
#define OLD_UNIT        "huba18"

#define BLOCK_W         512
#define BLOCK_H         256
#define CRM_HEADER      36
#define CRM_SIZE        (CRM_HEADER + BLOCK_W * BLOCK_H * 2)

#define PORTAL_SIZE     0x5C
#define INTRO_SIZE      0x4C
#define TREE_SIZE       0x24
#define NODE_SIZE       0x2C
#define LEAF_SIZE       0x30
#define FACE_SIZE       12
#define VERTEX_SIZE     12
#define ENTRY_SIZE      12

#define SIGNAL_END      15
#define SIGNAL_STREAM   18

/* payload length in words per signal number (signalInfoList in SIGNAL.c) */
static const int signal_length[27] = { 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 2, 1, 0, 0, 0, 6, 2, 1, 1, 1, 1, 0, 1, 1 };

/* --- the memory image --- */

typedef struct
{
    unsigned char *body;
    long size;
    long *relocs;       /* sorted body offsets of the pointers */
    long count;
    int bad;
} Drm;

static long le32(const unsigned char *p)
{
    return (long)((unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24));
}

static long g32(Drm *d, long off)
{
    if ((off < 0) || (off + 4 > d->size))
    {
        d->bad = 1;
        return 0;
    }

    return le32(d->body + off);
}

static void p32(Drm *d, long off, long v)
{
    if ((off < 0) || (off + 4 > d->size))
    {
        d->bad = 1;
        return;
    }

    d->body[off] = (unsigned char)v;
    d->body[off + 1] = (unsigned char)(v >> 8);
    d->body[off + 2] = (unsigned char)(v >> 16);
    d->body[off + 3] = (unsigned char)(v >> 24);
}

static int g16(Drm *d, long off)
{
    if ((off < 0) || (off + 2 > d->size))
    {
        d->bad = 1;
        return 0;
    }

    return (short)(d->body[off] | (d->body[off + 1] << 8));
}

static void p16(Drm *d, long off, int v)
{
    if ((off < 0) || (off + 2 > d->size))
    {
        d->bad = 1;
        return;
    }

    d->body[off] = (unsigned char)v;
    d->body[off + 1] = (unsigned char)(v >> 8);
}

static int compare_longs(const void *a, const void *b)
{
    long x = *(const long *)a;
    long y = *(const long *)b;

    return (x < y) ? -1 : (x > y);
}

static int is_reloc(Drm *d, long off)
{
    return bsearch(&off, d->relocs, d->count, sizeof(long), compare_longs) != NULL;
}

/* a pointer, or 0 where the word isn't one */
static long ptr(Drm *d, long off)
{
    return is_reloc(d, off) ? g32(d, off) : 0;
}

static int drm_load(Drm *d, const unsigned char *data, long size)
{
    long num, header, i;

    memset(d, 0, sizeof(*d));

    if (size < 4)
    {
        return 0;
    }

    num = le32(data);
    header = ((num + 512) / 512) * 512 * 4;

    if ((num <= 0) || (header > size) || (4 + num * 4 > size))
    {
        return 0;
    }

    d->size = size - header;
    d->body = (unsigned char *)malloc(d->size + 4);
    d->relocs = (long *)malloc((num + 16) * sizeof(long));

    if ((d->body == NULL) || (d->relocs == NULL))
    {
        return 0;
    }

    memcpy(d->body, data + header, d->size);

    for (i = 0; i < num; i++)
    {
        long r = le32(data + 4 + i * 4);

        if ((r < 0) || (r + 4 > d->size) || (r & 3))
        {
            return 0;
        }

        d->relocs[i] = r;
    }

    d->count = num;
    qsort(d->relocs, d->count, sizeof(long), compare_longs);

    return 1;
}

static void drm_free(Drm *d)
{
    free(d->body);
    free(d->relocs);
    memset(d, 0, sizeof(*d));
}

static unsigned char *drm_save(Drm *d, long *outSize)
{
    long words = ((d->count + 512) / 512) * 512;
    long total = words * 4 + d->size;
    unsigned char *out = (unsigned char *)calloc(1, total);
    long i;

    if (out == NULL)
    {
        return NULL;
    }

    out[0] = (unsigned char)d->count;
    out[1] = (unsigned char)(d->count >> 8);
    out[2] = (unsigned char)(d->count >> 16);
    out[3] = (unsigned char)(d->count >> 24);

    for (i = 0; i < d->count; i++)
    {
        unsigned char *p = out + 4 + i * 4;

        p[0] = (unsigned char)d->relocs[i];
        p[1] = (unsigned char)(d->relocs[i] >> 8);
        p[2] = (unsigned char)(d->relocs[i] >> 16);
        p[3] = (unsigned char)(d->relocs[i] >> 24);
    }

    memcpy(out + words * 4, d->body, d->size);
    *outSize = total;

    return out;
}

static void add_reloc(Drm *d, long off)
{
    long *grown;

    if (is_reloc(d, off))
    {
        return;
    }

    if ((grown = (long *)realloc(d->relocs, (d->count + 1) * sizeof(long))) == NULL)
    {
        d->bad = 1;
        return;
    }

    d->relocs = grown;
    d->relocs[d->count++] = off;
    qsort(d->relocs, d->count, sizeof(long), compare_longs);
}

/* `n` zero bytes at `at` (a multiple of 4); pointers to `at` or after follow */
static void insert(Drm *d, long at, long n)
{
    unsigned char *grown;
    long i;

    if ((at < 0) || (at > d->size) || (at & 3) || (n & 3) ||
        ((grown = (unsigned char *)realloc(d->body, d->size + n + 4)) == NULL))
    {
        d->bad = 1;
        return;
    }

    d->body = grown;

    for (i = 0; i < d->count; i++)
    {
        long v = g32(d, d->relocs[i]);

        if (v >= at)
        {
            p32(d, d->relocs[i], v + n);
        }
    }

    memmove(d->body + at + n, d->body + at, d->size - at);
    memset(d->body + at, 0, n);
    d->size += n;

    for (i = 0; i < d->count; i++)
    {
        if (d->relocs[i] >= at)
        {
            d->relocs[i] += n;
        }
    }
}

static long align4(long v)
{
    return (v + 3) & ~3L;
}

/* a list at `start` (4-byte aligned) of `oldBytes` grows to `newBytes`;
 * what follows it moves */
static void grow(Drm *d, long start, long oldBytes, long newBytes)
{
    if (start & 3)
    {
        d->bad = 1;
    }
    else if (align4(newBytes) > align4(oldBytes))
    {
        insert(d, start + align4(oldBytes), align4(newBytes) - align4(oldBytes));
    }
}

/* `n` zero bytes at the end of the body, 4-byte aligned: their offset */
static long append(Drm *d, long n)
{
    long at = align4(d->size);
    unsigned char *grown = (unsigned char *)realloc(d->body, at + align4(n) + 4);

    if (grown == NULL)
    {
        d->bad = 1;
        return 0;
    }

    d->body = grown;
    memset(d->body + d->size, 0, at + align4(n) - d->size);
    d->size = at + align4(n);

    return at;
}

/* a list of 2-byte entries (packed against what follows, so it can't grow
 * where it is) pointed to by the pointer at `field`, from `oldBytes` to
 * `newBytes`: moved to the end of the body; its new place */
static long move_to_end(Drm *d, long field, long oldBytes, long newBytes)
{
    long from = ptr(d, field), at;

    if (from == 0)
    {
        d->bad = 1;
        return 0;
    }

    at = append(d, newBytes);

    if (!d->bad)
    {
        memcpy(d->body + at, d->body + from, (size_t)oldBytes);
        p32(d, field, at);
    }

    return at;
}

/* --- level fields --- */

#define T(d)            g32(d, 0)
#define T_NUMVERTICES   0x10
#define T_NUMFACES      0x14
#define T_NUMNORMALS    0x18
#define T_VERTICES      0x1C
#define T_FACES         0x20
#define T_NORMALS       0x24
#define T_PORTALS       0x30
#define T_TEXSTART      0x34
#define T_TEXEND        0x38
#define T_MORPHDIFF     0x3C
#define T_MORPHCOLOR    0x40
#define T_NUMTREES      0x44
#define T_TREES         0x48
#define T_MORPHNORMALS  0x4C
#define T_SIGNALS       0x50

/* LOAD_HashUnit */
static long hash_unit(const char *name)
{
    int last = 0, hash = 0, num = 0, flag = 0;
    const char *c;

    for (c = name; *c != 0; c++)
    {
        int val = *c;

        if ((val >= '0') && (val <= '9'))
        {
            num = num * 10 + (val - '0');
        }
        else
        {
            val -= ((val >= 'A') && (val <= 'Z')) ? 'A' : 'a';
            hash <<= 2;
            hash += (flag != 0) ? (val - last) << 5 : val - last;
            flag ^= 1;
            last = val;
        }
    }

    return (short)(hash + num);
}

static void area_path(const char *unit, const char *ext, char *out, size_t size)
{
    snprintf(out, size, "\\kain2\\area\\%.*s\\bin\\%s.%s", (int)strcspn(unit, "0123456789"), unit, unit, ext);
}

/* the stream unit portal to `unit` ("<unit>,<n>"), or -1 */
static long find_portal(Drm *d, const char *unit)
{
    long su = ptr(d, T(d) + T_PORTALS), i, n;
    size_t len = strlen(unit);

    if (su == 0)
    {
        return -1;
    }

    n = g32(d, su);

    for (i = 0; (i < n) && !d->bad; i++)
    {
        long o = su + 4 + i * PORTAL_SIZE;

        if ((o + PORTAL_SIZE <= d->size) && (_strnicmp((const char *)d->body + o, unit, len) == 0) && (d->body[o + len] == ','))
        {
            return o;
        }
    }

    return -1;
}

static void set_name16(Drm *d, long off, const char *name)
{
    if ((off < 0) || (off + 16 > d->size))
    {
        d->bad = 1;
        return;
    }

    memset(d->body + off, 0, 16);
    memcpy(d->body + off, name, strlen(name) < 15 ? strlen(name) : 15);
}

/* every stream signal of the signal list that leads to `old` leads to
 * `name` ("<unit>,<n>"), stream ID `id`: how many */
static int retarget_signals(Drm *d, const char *old, const char *name, long id)
{
    long m = ptr(d, 0xD0), end = ptr(d, 0xD4);
    size_t len = strlen(old);
    int n = 0;

    while ((m != 0) && (m + 8 <= end) && !d->bad)
    {
        long count = g32(d, m), k, p = m + 8;

        for (k = 0; k < count; k++)
        {
            long sid = g32(d, p) & 0x7FFFFFFF;

            if ((sid >= (long)(sizeof(signal_length) / sizeof(signal_length[0]))) || d->bad)
            {
                return -1;
            }

            if ((sid == SIGNAL_STREAM) && (p + 28 <= d->size) && (_strnicmp((const char *)d->body + p + 12, old, len) == 0) &&
                ((d->body[p + 12 + len] == ',') || (d->body[p + 12 + len] == 0)))
            {
                p32(d, p + 8, id);
                set_name16(d, p + 12, name);
                n++;
            }

            p += 4 + 4 * signal_length[sid];
        }

        if ((g32(d, p) & 0x7FFFFFFF) != SIGNAL_END)
        {
            return -1;
        }

        m = p + 4;
    }

    return n;
}

/* --- huba12: renaming --- */

static void rename_unit(Drm *d, long oldID, long newID)
{
    long t = T(d), intros = ptr(d, t + 0x0C), wn = ptr(d, 0x98), pi = ptr(d, 0xDC);
    long i, n = g32(d, t + 0x08);

    if ((wn == 0) || (wn + (long)sizeof(FORGE) > d->size) || (strcmp((const char *)d->body + wn, FORGE) != 0))
    {
        d->bad = 1;
        return;
    }

    memset(d->body + wn, 0, sizeof(FORGE));
    memcpy(d->body + wn, NEW_UNIT, strlen(NEW_UNIT));
    p32(d, 0xF8, newID);

    /* monsters' valid units (intro data, command 14) */
    for (i = 0; (i < n) && !d->bad; i++)
    {
        long p = ptr(d, intros + i * INTRO_SIZE + 0x30);

        while ((p != 0) && !d->bad)
        {
            int cmd = g16(d, p), count = g16(d, p + 2), k;

            if (cmd == 0)
            {
                break;
            }

            for (k = 0; (cmd == 14) && (k < count); k++)
            {
                if ((g32(d, p + 4 + 4 * k) & 0xFFFF) == (oldID & 0xFFFF))
                {
                    p32(d, p + 4 + 4 * k, newID);
                }
            }

            p += 4 + 4 * count;
        }
    }

    /* its scripts' objects name their unit too (unitID, after id and a
     * short, in every kind) */
    if (pi != 0)
    {
        long e, count = g32(d, pi);

        for (e = 0; (e < count) && !d->bad; e++)
        {
            long ev = ptr(d, pi + 4 + e * 4), list, k, objects;

            if (ev == 0)
            {
                continue;
            }

            objects = g16(d, ev + 2);
            list = ptr(d, ev + 16);

            for (k = 0; (list != 0) && (k < objects); k++)
            {
                long o = ptr(d, list + k * 4);

                if ((o != 0) && (g32(d, o + 4) == oldID))
                {
                    p32(d, o + 4, newID);
                }
            }
        }
    }
}

/* --- huba12: a quarter turn, (x, y) -> (-y, x), about the origin --- */

static void turn(Drm *d, long off)
{
    int x = g16(d, off), y = g16(d, off + 2);

    p16(d, off, -y);
    p16(d, off + 2, x);
}

static void turn32(Drm *d, long off)
{
    long x = g32(d, off), y = g32(d, off + 4);

    p32(d, off, -y);
    p32(d, off + 4, x);
}

/* a box: min x y z at `lo`, max x y z at `hi` */
static void turn_box(Drm *d, long lo, long hi)
{
    int x0 = g16(d, lo), y0 = g16(d, lo + 2), x1 = g16(d, hi), y1 = g16(d, hi + 2);

    p16(d, lo, -y1);
    p16(d, lo + 2, x0);
    p16(d, hi, -y0);
    p16(d, hi + 2, x1);
}

static void turn_light_list(Drm *d, long list)
{
    long groups, i, r;

    if (list == 0)
    {
        return;
    }

    groups = ptr(d, list + 8);

    for (i = 0; (groups != 0) && (i < g32(d, list + 4)) && !d->bad; i++)
    {
        for (r = 0; r < 3; r++)
        {
            turn(d, groups + i * 0x40 + r * 6);      /* lightMatrix: a light's direction per row */
        }
    }
}

static int turn_level(Drm *d, char *error, size_t errorSize)
{
    long t = T(d), i, k, o, n;

    /* what aluka47 doesn't have isn't turned */
    static const struct { long off; const char *what; } none[] = {
        { 0x10, "spot lights" }, { 0x18, "point lights" }, { 0x20, "spectral spot lights" },
        { 0x28, "spectral point lights" }, { 0x30, "background objects" }, { 0x58, "cameras" },
        { 0x64, "vertex groups" }, { 0x84, "hot spots" }, { 0xE0, "planning markers" }, { 0xE8, "sound markers" },
    };

    for (i = 0; i < (long)(sizeof(none) / sizeof(none[0])); i++)
    {
        if (g32(d, none[i].off) != 0)
        {
            snprintf(error, errorSize, "%s on the disc has %s", FORGE, none[i].what);
            return 0;
        }
    }

    /* terrain vertices, morph data, normals */
    o = ptr(d, t + T_VERTICES);
    for (i = 0; i < g32(d, t + T_NUMVERTICES); i++)
    {
        turn(d, o + i * VERTEX_SIZE);
    }

    o = ptr(d, t + T_MORPHDIFF);
    while ((o != 0) && (g16(d, o + 6) >= 0) && !d->bad)
    {
        turn(d, o);             /* spectral delta */
        turn(d, o + 8);         /* material position */
        o += 14;
    }

    /* normals: stored with x >= 0 (read as x & 0x1FFF) and the dominant
     * axis in x's top 3 bits (0 x, 1 y, 2 z); the other half is reached by
     * a negative index. Turned, x and y swap axes, and a normal whose x
     * turns negative is stored the other way round, the faces (and their
     * spectral normals) using it taking it negated */
    n = g32(d, t + T_NUMNORMALS);
    o = ptr(d, t + T_NORMALS);
    {
        unsigned char *flipped = (unsigned char *)calloc((size_t)(n > 0 ? n : 1), 1);
        long faces = ptr(d, t + T_FACES), morph = ptr(d, t + T_MORPHNORMALS), nf = g32(d, t + T_NUMFACES);

        if ((flipped == NULL) || (o == 0) || (faces == 0))
        {
            free(flipped);
            snprintf(error, errorSize, "no memory");
            return 0;
        }

        for (i = 1; i < n; i++)
        {
            int sx = g16(d, o + i * 6), x = sx & 0x1FFF, axis = (sx >> 13) & 7;
            int nx = -g16(d, o + i * 6 + 2), ny = x, nz = g16(d, o + i * 6 + 4);

            axis = (axis == 0) ? 1 : ((axis == 1) ? 0 : axis);

            if (nx < 0)
            {
                nx = -nx;
                ny = -ny;
                nz = -nz;
                flipped[i] = 1;
            }

            p16(d, o + i * 6, nx | (axis << 13));
            p16(d, o + i * 6 + 2, ny);
            p16(d, o + i * 6 + 4, nz);
        }

        for (i = 0; i < nf; i++)
        {
            int f = g16(d, faces + i * FACE_SIZE + 8);

            if ((f != 0) && (abs(f) < n) && flipped[abs(f)])
            {
                p16(d, faces + i * FACE_SIZE + 8, -f);
            }

            if (morph != 0)
            {
                f = g16(d, morph + i * 2);

                if ((f != 0) && (abs(f) < n) && flipped[abs(f)])
                {
                    p16(d, morph + i * 2, -f);
                }
            }
        }

        free(flipped);
    }

    /* intros (position, spectral position, facing) and their positional
     * splines (aluka47 has no other kind) */
    o = ptr(d, t + 0x0C);
    for (i = 0; i < g32(d, t + 0x08); i++)
    {
        long it = o + i * INTRO_SIZE, ms, rz;

        turn(d, it + 0x20);
        turn(d, it + 0x44);
        rz = (g16(d, it + 0x1C) + 1024) & 4095;
        p16(d, it + 0x1C, (rz >= 2048) ? rz - 4096 : rz);

        if ((ms = ptr(d, it + 0x38)) != 0)
        {
            long spl = ptr(d, ms), keys = (spl != 0) ? ptr(d, spl) : 0;

            for (k = 0; (keys != 0) && (k < g16(d, spl + 4)); k++)
            {
                turn(d, keys + 0x20 * k + 2);
                turn32(d, keys + 0x20 * k + 8);
                turn32(d, keys + 0x20 * k + 0x14);
            }
        }
    }

    /* portals: triangles and box */
    o = ptr(d, t + T_PORTALS);
    for (i = 0; (o != 0) && (i < g32(d, o)); i++)
    {
        long p = o + 4 + i * PORTAL_SIZE;

        for (k = 0; k < 3; k++)
        {
            turn(d, p + 0x2C + 8 * k);
            turn(d, p + 0x44 + 8 * k);
        }

        turn_box(d, p + 0x18, p + 0x20);
    }

    /* VM objects (position, and the offsets of moving ones) */
    n = g32(d, 0x08);
    o = ptr(d, 0x0C);
    for (i = 0; (o != 0) && (i < n); i++)
    {
        long vm = o + 0x3C * i, tl;

        turn(d, vm + 0x10);

        if ((g16(d, vm) & 0x8) && ((tl = ptr(d, vm + 0x20)) != 0))
        {
            for (k = 0; k < g32(d, vm + 0x1C); k++)
            {
                long tab = ptr(d, tl + 4 * k), m;

                for (m = 0; (tab != 0) && (m < g32(d, tab)); m++)
                {
                    turn(d, tab + 4 + 6 * m);
                }
            }
        }
    }

    /* BSP trees: offsets, nodes (spheres and planes) and leaves (spheres
     * and boxes); a plane (a, b, c) . p = d turns with its normal, d stays */
    o = ptr(d, t + T_TREES);
    for (i = 0; i < g32(d, t + T_NUMTREES); i++)
    {
        long tree = o + i * TREE_SIZE;
        long root = ptr(d, tree), leaves = ptr(d, tree + 4), end = ptr(d, tree + 8);

        turn(d, tree + 0x0C);
        turn(d, tree + 0x14);

        for (k = root; (k != 0) && (k < leaves) && !d->bad; k += NODE_SIZE)
        {
            turn(d, k);
            turn(d, k + 8);
            turn(d, k + 0x1C);
        }

        for (k = leaves; (k != 0) && (k < end) && !d->bad; k += LEAF_SIZE)
        {
            turn(d, k);
            turn_box(d, k + 0x10, k + 0x16);
            turn_box(d, k + 0x1C, k + 0x22);
            turn(d, k + 0x28);
        }
    }

    turn_light_list(d, ptr(d, 0x04));
    turn_light_list(d, ptr(d, 0x54));

    if (d->bad)
    {
        snprintf(error, errorSize, "%s on the disc isn't laid out as expected", FORGE);
        return 0;
    }

    return 1;
}

/* --- huba12: the portal --- */

/* huba11's doorway (its portal's box), and its floor there: the forge's
 * portal gets the same size, its doorway centred and its floor on huba11's */
typedef struct
{
    int x0, x1, z0, z1;     /* the doorway in the plane of the portal */
    int y;                  /* the plane */
    int floorZ;
    int ox0, ox1, oz1;      /* the opening (huba11's walls end there) */
} Doorway;

static int set_portal(Drm *d, long portal, const Doorway *host, int hostSignal, long hostID, int *planeY)
{
    int w = host->x1 - host->x0, h = host->z1 - host->z0;
    int fx0 = g16(d, portal + 0x18), fx1 = g16(d, portal + 0x20), fy = g16(d, portal + 0x1A);
    int x0, x1, z0, z1, y, k;
    char name[16];

    if (g16(d, portal + 0x22) != fy)
    {
        return 0;
    }

    /* the forge's doorway faces -y now; its floor (from the walls around
     * it) is set by the caller in planeY's place */
    x0 = (fx0 + fx1) / 2 - w / 2;
    x1 = x0 + w;
    z0 = *planeY - (host->floorZ - host->z0);
    z1 = z0 + h;
    y = fy;

    /* as huba18's portal to huba11: the far corners one unit nearer */
    {
        int t1[3][3] = { { x1, y, z0 }, { x0, y - 1, z0 }, { x0 + 1, y - 1, z1 } };
        int t2[3][3] = { { x1, y, z1 }, { x1, y, z0 }, { x0 + 1, y - 1, z1 } };

        for (k = 0; k < 3; k++)
        {
            p16(d, portal + 0x2C + 8 * k, t1[k][0]);
            p16(d, portal + 0x2E + 8 * k, t1[k][1]);
            p16(d, portal + 0x30 + 8 * k, t1[k][2]);
            p16(d, portal + 0x44 + 8 * k, t2[k][0]);
            p16(d, portal + 0x46 + 8 * k, t2[k][1]);
            p16(d, portal + 0x48 + 8 * k, t2[k][2]);
        }
    }

    p16(d, portal + 0x18, x0);
    p16(d, portal + 0x1A, y - 1);
    p16(d, portal + 0x1C, z0);
    p16(d, portal + 0x20, x1);
    p16(d, portal + 0x22, y);
    p16(d, portal + 0x24, z1);

    snprintf(name, sizeof(name), "%s,%d", HOST, hostSignal);
    set_name16(d, portal, name);
    p32(d, portal + 0x14, hostID);
    *planeY = y;

    return 1;
}

/* --- huba12: the wall around its doorway, facing huba11 --- */

typedef struct
{
    unsigned char vertex[VERTEX_SIZE];
    int morphColour;
} NewVertex;

/* the faces in the doorway's plane facing into the forge (not the portal's
 * trigger faces), copied the other way round with their vertices kept to
 * huba11's doorway, in a new tree of one leaf */
static int add_wall(Drm *d, int planeY, int x0, int x1, int z0, int z1, int *facesOut)
{
    long t = T(d), faces = ptr(d, t + T_FACES), verts = ptr(d, t + T_VERTICES), tex = ptr(d, t + T_TEXSTART);
    long morphNormals = ptr(d, t + T_MORPHNORMALS), morphColours = ptr(d, t + T_MORPHCOLOR);
    long nf = g32(d, t + T_NUMFACES), nv = g32(d, t + T_NUMVERTICES), ntex = (ptr(d, t + T_TEXEND) - tex) / ENTRY_SIZE;
    long i, k, at;
    int count = 0, vcount = 0, leafFlags = -1;
    long firstFace = -1;
    unsigned char (*newFaces)[FACE_SIZE] = (unsigned char (*)[FACE_SIZE])calloc((size_t)nf, FACE_SIZE);
    unsigned char (*newTex)[ENTRY_SIZE] = (unsigned char (*)[ENTRY_SIZE])calloc((size_t)nf, ENTRY_SIZE);
    int *newMorphNormals = (int *)calloc((size_t)nf, sizeof(int));
    NewVertex *newVerts = (NewVertex *)calloc((size_t)nf * 3, sizeof(NewVertex));
    int box[6] = { 0x7FFF, 0x7FFF, 0x7FFF, -0x8000, -0x8000, -0x8000 };

    if ((newFaces == NULL) || (newTex == NULL) || (newMorphNormals == NULL) || (newVerts == NULL) || (faces == 0) || (verts == 0) || (tex == 0))
    {
        free(newFaces);
        free(newTex);
        free(newMorphNormals);
        free(newVerts);
        return 0;
    }

    for (i = 0; (i < nf) && !d->bad; i++)
    {
        long f = faces + i * FACE_SIZE;
        int v[3], p[3][3], m, area, normal = g16(d, f + 8);
        unsigned textoff = (unsigned)g16(d, f + 10) & 0xFFFF;
        long n = ptr(d, t + T_NORMALS) + (long)(normal < 0 ? -normal : normal) * 6;

        if ((d->body[f + 6] & 0xC0) || (textoff == 0xFFFF) || (textoff % ENTRY_SIZE) || ((long)(textoff / ENTRY_SIZE) >= ntex))
        {
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            v[k] = g16(d, f + 2 * k) & 0xFFFF;

            if (v[k] >= nv)
            {
                break;
            }

            p[k][0] = g16(d, verts + v[k] * VERTEX_SIZE);
            p[k][1] = g16(d, verts + v[k] * VERTEX_SIZE + 2);
            p[k][2] = g16(d, verts + v[k] * VERTEX_SIZE + 4);
        }

        if ((k < 3) || (p[0][1] != planeY) || (p[1][1] != planeY) || (p[2][1] != planeY) ||
            ((normal < 0 ? -g16(d, n + 2) : g16(d, n + 2)) <= 0))
        {
            continue;
        }

        /* kept to huba11's doorway; what is left of it */
        for (k = 0; k < 3; k++)
        {
            p[k][0] = (p[k][0] < x0) ? x0 : ((p[k][0] > x1) ? x1 : p[k][0]);
            p[k][2] = (p[k][2] < z0) ? z0 : ((p[k][2] > z1) ? z1 : p[k][2]);
        }

        area = (p[1][0] - p[0][0]) * (p[2][2] - p[0][2]) - (p[2][0] - p[0][0]) * (p[1][2] - p[0][2]);

        if (area == 0)
        {
            continue;
        }

        /* v0 v2 v1: the other way round; its texture corners too */
        for (k = 0; k < 3; k++)
        {
            static const int order[3] = { 0, 2, 1 };
            int from = order[k];
            NewVertex *nvx = &newVerts[vcount];

            memcpy(nvx->vertex, d->body + verts + v[from] * VERTEX_SIZE, VERTEX_SIZE);
            nvx->vertex[0] = (unsigned char)p[from][0];
            nvx->vertex[1] = (unsigned char)(p[from][0] >> 8);
            nvx->vertex[4] = (unsigned char)p[from][2];
            nvx->vertex[5] = (unsigned char)(p[from][2] >> 8);
            nvx->morphColour = (morphColours != 0) ? g16(d, morphColours + v[from] * 2) : 0;

            for (m = 0; m < 3; m++)
            {
                box[m] = (p[from][m] < box[m]) ? p[from][m] : box[m];
                box[3 + m] = (p[from][m] > box[3 + m]) ? p[from][m] : box[3 + m];
            }

            newFaces[count][2 * k] = (unsigned char)(nv + vcount);
            newFaces[count][2 * k + 1] = (unsigned char)((nv + vcount) >> 8);
            vcount++;
        }

        newFaces[count][6] = d->body[f + 6];
        newFaces[count][7] = d->body[f + 7];
        newFaces[count][8] = (unsigned char)(-normal);
        newFaces[count][9] = (unsigned char)((-normal) >> 8);

        {
            const unsigned char *e = d->body + tex + textoff;

            memcpy(newTex[count], e, ENTRY_SIZE);
            newTex[count][4] = e[8];        /* corner 1 <- 2 */
            newTex[count][5] = e[9];
            newTex[count][8] = e[4];        /* corner 2 <- 1 */
            newTex[count][9] = e[5];
        }

        newMorphNormals[count] = (morphNormals != 0) ? -g16(d, morphNormals + i * 2) : 0;
        firstFace = (firstFace < 0) ? i : firstFace;
        count++;
    }

    /* the leaf's flags: those of the leaf the first face was in */
    {
        long trees = ptr(d, t + T_TREES), at0 = faces + firstFace * FACE_SIZE, leaf, tr;

        for (tr = 0; (firstFace >= 0) && (tr < g32(d, t + T_NUMTREES)); tr++)
        {
            for (leaf = ptr(d, trees + tr * TREE_SIZE + 4); (leaf != 0) && (leaf < ptr(d, trees + tr * TREE_SIZE + 8)); leaf += LEAF_SIZE)
            {
                long lf = ptr(d, leaf + 8);

                if ((lf != 0) && (at0 >= lf) && (at0 < lf + g16(d, leaf + 0xC) * FACE_SIZE))
                {
                    leafFlags = g16(d, leaf + 0xE);
                }
            }
        }
    }

    if ((count == 0) || (leafFlags < 0) || !(leafFlags & 2) || (nv + vcount > 0x7FFF))
    {
        free(newFaces);
        free(newTex);
        free(newMorphNormals);
        free(newVerts);
        return 0;
    }

    /* the vertices and their spectral colours */
    grow(d, verts, nv * VERTEX_SIZE, (nv + vcount) * VERTEX_SIZE);
    t = T(d);
    verts = ptr(d, t + T_VERTICES);
    for (k = 0; k < vcount; k++)
    {
        memcpy(d->body + verts + (nv + k) * VERTEX_SIZE, newVerts[k].vertex, VERTEX_SIZE);
    }
    p32(d, t + T_NUMVERTICES, nv + vcount);

    if (ptr(d, t + T_MORPHCOLOR) != 0)
    {
        morphColours = move_to_end(d, t + T_MORPHCOLOR, nv * 2, (nv + vcount) * 2);
        for (k = 0; k < vcount; k++)
        {
            p16(d, morphColours + (nv + k) * 2, newVerts[k].morphColour);
        }
    }

    /* the texture entries */
    tex = ptr(d, t + T_TEXSTART);
    grow(d, tex, ntex * ENTRY_SIZE, (ntex + count) * ENTRY_SIZE);
    t = T(d);
    tex = ptr(d, t + T_TEXSTART);
    for (k = 0; k < count; k++)
    {
        long off = (ntex + k) * ENTRY_SIZE;

        memcpy(d->body + tex + off, newTex[k], ENTRY_SIZE);
        newFaces[k][10] = (unsigned char)off;
        newFaces[k][11] = (unsigned char)(off >> 8);
    }

    if (g32(d, t + T_TEXEND) != tex + (ntex + count) * ENTRY_SIZE)
    {
        d->bad = 1;
    }

    /* the faces and their spectral normals */
    faces = ptr(d, t + T_FACES);
    grow(d, faces, nf * FACE_SIZE, (nf + count) * FACE_SIZE);
    t = T(d);
    faces = ptr(d, t + T_FACES);
    for (k = 0; k < count; k++)
    {
        memcpy(d->body + faces + (nf + k) * FACE_SIZE, newFaces[k], FACE_SIZE);
    }
    p32(d, t + T_NUMFACES, nf + count);

    if (ptr(d, t + T_MORPHNORMALS) != 0)
    {
        morphNormals = move_to_end(d, t + T_MORPHNORMALS, nf * 2, (nf + count) * 2);
        for (k = 0; k < count; k++)
        {
            p16(d, morphNormals + (nf + k) * 2, newMorphNormals[k]);
        }
    }

    /* the leaf: its box and sphere in both realms (the copies don't morph) */
    at = append(d, LEAF_SIZE);
    t = T(d);
    {
        int cx = (box[0] + box[3]) / 2, cy = (box[1] + box[4]) / 2, cz = (box[2] + box[5]) / 2;
        double dx = box[3] - cx + 1, dy = box[4] - cy + 1, dz = box[5] - cz + 1;
        int r = 0;

        while ((double)r * r < dx * dx + dy * dy + dz * dz)
        {
            r++;
        }

        for (k = 0; k < 2; k++)
        {
            long s = at + ((k == 0) ? 0 : 0x28);

            p16(d, s, cx);
            p16(d, s + 2, cy);
            p16(d, s + 4, cz);
            p16(d, s + 6, r);
        }

        for (k = 0; k < 6; k++)
        {
            p16(d, at + 0x10 + 2 * k, box[k]);
            p16(d, at + 0x1C + 2 * k, box[k]);
        }
    }
    p32(d, at + 8, ptr(d, t + T_FACES) + nf * FACE_SIZE);
    add_reloc(d, at + 8);
    p16(d, at + 0xC, count);
    p16(d, at + 0xE, leafFlags);

    /* the tree: the leaf is its root; ID 1 (aluka47 has 0 and -1) */
    {
        long trees = ptr(d, t + T_TREES), numTrees = g32(d, t + T_NUMTREES), tree;

        grow(d, trees, numTrees * TREE_SIZE, (numTrees + 1) * TREE_SIZE);
        t = T(d);
        trees = ptr(d, t + T_TREES);
        at += TREE_SIZE;        /* the leaf, at the end, moved with the rest */

        for (k = 0; k < numTrees; k++)
        {
            if (g16(d, trees + k * TREE_SIZE + 0x1A) >= 1)
            {
                d->bad = 1;
            }
        }

        tree = trees + numTrees * TREE_SIZE;
        p32(d, tree, at);
        p32(d, tree + 4, at);
        p32(d, tree + 8, at + LEAF_SIZE);
        add_reloc(d, tree);
        add_reloc(d, tree + 4);
        add_reloc(d, tree + 8);
        p16(d, tree + 0x12, g16(d, trees + 0x12));
        p16(d, tree + 0x1A, 1);
        p32(d, t + T_NUMTREES, numTrees + 1);
    }

    free(newFaces);
    free(newTex);
    free(newMorphNormals);
    free(newVerts);
    *facesOut = count;

    return !d->bad;
}

/* --- the shared texture block --- */

typedef struct
{
    long off;               /* in the unit's body */
    int x0, y0, x1, y1;     /* its texels in the block, inclusive */
    int clutX, clutY, clutW;
    int region;
} Tex;

static void mark(unsigned char *map, int x, int y, int w, int h)
{
    int i, j;

    for (j = y; j < y + h; j++)
    {
        for (i = x; i < x + w; i++)
        {
            if ((i >= 0) && (i < BLOCK_W) && (j >= 0) && (j < BLOCK_H))
            {
                map[j * BLOCK_W + i] = 1;
            }
        }
    }
}

/* a texture entry's texels and colour table, in the block (x - 512) */
static void read_tex(const unsigned char *e, Tex *x)
{
    int clut = e[2] | (e[3] << 8), tpage = e[6] | (e[7] << 8);
    int mode = (tpage >> 7) & 3, per = (mode == 0) ? 4 : ((mode == 1) ? 2 : 1);
    int px = (tpage & 15) * 64 - BLOCK_W, py = ((tpage >> 4) & 1) * 256;
    int umin = e[0], umax = e[0], vmin = e[1], vmax = e[1], k;

    for (k = 1; k < 3; k++)
    {
        umin = (e[4 * k] < umin) ? e[4 * k] : umin;
        umax = (e[4 * k] > umax) ? e[4 * k] : umax;
        vmin = (e[4 * k + 1] < vmin) ? e[4 * k + 1] : vmin;
        vmax = (e[4 * k + 1] > vmax) ? e[4 * k + 1] : vmax;
    }

    x->x0 = px + umin / per;
    x->x1 = px + umax / per;
    x->y0 = py + vmin;
    x->y1 = py + vmax;
    x->clutX = (clut & 63) * 16 - BLOCK_W;
    x->clutY = clut >> 6;
    x->clutW = (mode == 0) ? 16 : 256;
}

/* the places a unit's textures take in the block */
static void mark_unit(Drm *d, unsigned char *map)
{
    long t = T(d), s = ptr(d, t + T_TEXSTART), e = ptr(d, t + T_TEXEND), o;
    long anis[2], a, i;

    for (o = s; (s != 0) && (o + ENTRY_SIZE <= e) && (o + ENTRY_SIZE <= d->size); o += ENTRY_SIZE)
    {
        Tex x;

        read_tex(d->body + o, &x);
        mark(map, x.x0, x.y0, x.x1 - x.x0 + 1, x.y1 - x.y0 + 1);
        mark(map, x.clutX, x.clutY, x.clutW, 1);
    }

    /* animated textures: the place, the colour table and every frame's */
    anis[0] = ptr(d, t + 0x28);
    anis[1] = ptr(d, 0x80);

    for (a = 0; a < 2; a++)
    {
        for (i = 0; (anis[a] != 0) && (i < g32(d, anis[a])); i++)
        {
            long ani = ptr(d, anis[a] + 4 + 4 * i), f;
            int w, h, cw, ch;

            if (ani == 0)
            {
                continue;
            }

            w = g16(d, ani + 4);
            h = g16(d, ani + 6);
            cw = g16(d, ani + 12);
            ch = g16(d, ani + 14);
            mark(map, g16(d, ani) - BLOCK_W, g16(d, ani + 2), w, h);
            mark(map, g16(d, ani + 8) - BLOCK_W, g16(d, ani + 10), cw, ch);

            for (f = 0; f < g32(d, ani + 0x18); f++)
            {
                mark(map, g16(d, ani + 0x20 + 8 * f) - BLOCK_W, g16(d, ani + 0x22 + 8 * f), w, h);
                mark(map, g16(d, ani + 0x24 + 8 * f) - BLOCK_W, g16(d, ani + 0x26 + 8 * f), cw, ch);
            }
        }
    }
}

/* places of `forge`'s image that differ from `block` where `taken` */
static int clashes(const unsigned char *taken, const unsigned short *block, const unsigned short *forge, int x0, int y0, int x1, int y1)
{
    int i, j;

    for (j = y0; j <= y1; j++)
    {
        for (i = x0; i <= x1; i++)
        {
            if ((i < 0) || (i >= BLOCK_W) || (j < 0) || (j >= BLOCK_H))
            {
                return 1;
            }

            if (taken[j * BLOCK_W + i] && (block[j * BLOCK_W + i] != forge[j * BLOCK_W + i]))
            {
                return 1;
            }
        }
    }

    return 0;
}

static int is_free(const unsigned char *taken, int x, int y, int w, int h)
{
    int i, j;

    for (j = y; j < y + h; j++)
    {
        for (i = x; i < x + w; i++)
        {
            if (taken[j * BLOCK_W + i])
            {
                return 0;
            }
        }
    }

    return 1;
}

static void copy_rect(unsigned short *to, int tx, int ty, const unsigned short *from, int fx, int fy, int w, int h)
{
    int j;

    for (j = 0; j < h; j++)
    {
        memcpy(to + (ty + j) * BLOCK_W + tx, from + (fy + j) * BLOCK_W + fx, (size_t)w * 2);
    }
}

static int find_root(int *parent, int i)
{
    while (parent[i] != i)
    {
        i = parent[i] = parent[parent[i]];
    }

    return i;
}

/* the forge's textures into `block` (huba11's, holding huba10's too):
 * where they are free or the same, as they are; else moved, with their
 * entries */
static int share_block(Drm *forge, const unsigned short *forgeImage, unsigned short *block, unsigned char *taken, int *movedOut, int *tablesOut)
{
    long t = T(forge), s = ptr(forge, t + T_TEXSTART), e = ptr(forge, t + T_TEXEND);
    int n = (int)((e - s) / ENTRY_SIZE), i, j, moved = 0, tables = 0, ok = 1;
    Tex *tex = (Tex *)calloc((size_t)(n > 0 ? n : 1), sizeof(Tex));
    int *parent = (int *)calloc((size_t)(n > 0 ? n : 1), sizeof(int));
    int *box = (int *)calloc((size_t)(n > 0 ? n : 1) * 4, sizeof(int));
    unsigned char *clash = (unsigned char *)calloc((size_t)(n > 0 ? n : 1), 1);
    unsigned char *placed = (unsigned char *)malloc(BLOCK_W * BLOCK_H);

    if ((tex == NULL) || (parent == NULL) || (box == NULL) || (clash == NULL) || (placed == NULL) || (s == 0))
    {
        ok = 0;
        goto done;
    }

    memcpy(placed, taken, BLOCK_W * BLOCK_H);

    for (i = 0; i < n; i++)
    {
        tex[i].off = s + (long)i * ENTRY_SIZE;
        read_tex(forge->body + tex[i].off, &tex[i]);
        parent[i] = i;

        if ((tex[i].x0 < 0) || (tex[i].clutX < 0) || (((forge->body[tex[i].off + 7] >> 7) & 3) != 0))
        {
            ok = 0;         /* 4-bit textures in the block only, as aluka47's */
            goto done;
        }
    }

    /* regions: entries whose texels overlap on one page */
    for (i = 0; i < n; i++)
    {
        for (j = i + 1; j < n; j++)
        {
            if ((tex[i].x0 / 64 == tex[j].x0 / 64) && (tex[i].x0 <= tex[j].x1) && (tex[j].x0 <= tex[i].x1) &&
                (tex[i].y0 <= tex[j].y1) && (tex[j].y0 <= tex[i].y1))
            {
                parent[find_root(parent, i)] = find_root(parent, j);
            }
        }
    }

    for (i = 0; i < n; i++)
    {
        box[i * 4] = box[i * 4 + 1] = 0x7FFF;
        box[i * 4 + 2] = box[i * 4 + 3] = -1;
    }

    for (i = 0; i < n; i++)
    {
        int r = tex[i].region = find_root(parent, i);

        box[r * 4] = (tex[i].x0 < box[r * 4]) ? tex[i].x0 : box[r * 4];
        box[r * 4 + 1] = (tex[i].y0 < box[r * 4 + 1]) ? tex[i].y0 : box[r * 4 + 1];
        box[r * 4 + 2] = (tex[i].x1 > box[r * 4 + 2]) ? tex[i].x1 : box[r * 4 + 2];
        box[r * 4 + 3] = (tex[i].y1 > box[r * 4 + 3]) ? tex[i].y1 : box[r * 4 + 3];
    }

    for (i = 0; i < n; i++)
    {
        int r = tex[i].region;

        if ((r == i) && clashes(taken, block, forgeImage, box[r * 4], box[r * 4 + 1], box[r * 4 + 2], box[r * 4 + 3]))
        {
            clash[r] = 1;
        }
    }

    /* the ones that stay: copied, and taken */
    for (i = 0; i < n; i++)
    {
        int r = tex[i].region;

        if ((r == i) && !clash[r])
        {
            int w = box[r * 4 + 2] - box[r * 4] + 1, h = box[r * 4 + 3] - box[r * 4 + 1] + 1;

            copy_rect(block, box[r * 4], box[r * 4 + 1], forgeImage, box[r * 4], box[r * 4 + 1], w, h);
            mark(placed, box[r * 4], box[r * 4 + 1], w, h);
        }
    }

    for (i = 0; i < n; i++)
    {
        int seen = 0;

        for (j = 0; j < i; j++)
        {
            seen |= (tex[j].clutX == tex[i].clutX) && (tex[j].clutY == tex[i].clutY);
        }

        if (!seen && !clashes(taken, block, forgeImage, tex[i].clutX, tex[i].clutY, tex[i].clutX + 15, tex[i].clutY))
        {
            copy_rect(block, tex[i].clutX, tex[i].clutY, forgeImage, tex[i].clutX, tex[i].clutY, 16, 1);
            mark(placed, tex[i].clutX, tex[i].clutY, 16, 1);
        }
    }

    /* the others: to a free place inside one texture page, their entries
     * following (u by 4 texels a halfword) */
    for (i = 0; i < n; i++)
    {
        int r = tex[i].region, w, h, x = 0, y, found = 0;

        if ((r != i) || !clash[r])
        {
            continue;
        }

        w = box[r * 4 + 2] - box[r * 4] + 1;
        h = box[r * 4 + 3] - box[r * 4 + 1] + 1;

        for (y = 0; (y + h <= BLOCK_H) && !found; y++)
        {
            for (x = 0; (x + w <= BLOCK_W) && !found; x++)
            {
                if ((x / 64 == (x + w - 1) / 64) && is_free(placed, x, y, w, h))
                {
                    found = 1;
                    break;
                }
            }

            if (found)
            {
                break;
            }
        }

        if (!found)
        {
            ok = 0;
            goto done;
        }

        copy_rect(block, x, y, forgeImage, box[r * 4], box[r * 4 + 1], w, h);
        mark(placed, x, y, w, h);
        moved++;

        for (j = 0; j < n; j++)
        {
            unsigned char *b = forge->body + tex[j].off;
            int du = ((x % 64) - (box[r * 4] % 64)) * 4, dv = y - box[r * 4 + 1], k, tpage;

            if (tex[j].region != r)
            {
                continue;
            }

            for (k = 0; k < 3; k++)
            {
                b[4 * k] = (unsigned char)(b[4 * k] + du);
                b[4 * k + 1] = (unsigned char)(b[4 * k + 1] + dv);
            }

            tpage = (b[6] | (b[7] << 8)) & ~0x1F;
            tpage |= (x + BLOCK_W) / 64;
            b[6] = (unsigned char)tpage;
            b[7] = (unsigned char)(tpage >> 8);
        }
    }

    /* the colour tables that clash: to a free place, x a multiple of 16 */
    for (i = 0; i < n; i++)
    {
        int seen = 0, x = 0, y = 0, found = 0, cx = tex[i].clutX, cy = tex[i].clutY, clut;

        for (j = 0; j < i; j++)
        {
            seen |= (tex[j].clutX == cx) && (tex[j].clutY == cy);
        }

        if (seen || !clashes(taken, block, forgeImage, cx, cy, cx + 15, cy))
        {
            continue;
        }

        for (y = 0; (y < BLOCK_H) && !found; y++)
        {
            for (x = 0; x + 16 <= BLOCK_W; x += 16)
            {
                if (is_free(placed, x, y, 16, 1))
                {
                    found = 1;
                    break;
                }
            }

            if (found)
            {
                break;
            }
        }

        if (!found)
        {
            ok = 0;
            goto done;
        }

        copy_rect(block, x, y, forgeImage, cx, cy, 16, 1);
        mark(placed, x, y, 16, 1);
        tables++;
        clut = ((x + BLOCK_W) / 16) | (y << 6);

        for (j = 0; j < n; j++)
        {
            if ((tex[j].clutX == cx) && (tex[j].clutY == cy))
            {
                forge->body[tex[j].off + 2] = (unsigned char)clut;
                forge->body[tex[j].off + 3] = (unsigned char)(clut >> 8);
            }
        }
    }

done:
    free(tex);
    free(parent);
    free(box);
    free(clash);
    free(placed);
    *movedOut = moved;
    *tablesOut = tables;
    return ok;
}

/* --- all of it --- */

static unsigned char *read_unit(UncutReadFile read, void *ctx, const char *unit, const char *ext, long *size)
{
    char path[64];

    area_path(unit, ext, path, sizeof(path));
    *size = 0;
    return read(ctx, path, size);
}

static void add_unit(UncutAddFile add, void *ctx, const char *unit, const char *ext, const unsigned char *data, long size)
{
    char path[64];

    area_path(unit, ext, path, sizeof(path));
    add(ctx, path, data, size);
}

int uncut_fire_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    unsigned char *fd = NULL, *fc = NULL, *hd = NULL, *hc = NULL, *nd = NULL, *snf = NULL, *smf = NULL;
    unsigned char *outForge = NULL, *outHost = NULL, *outCrm = NULL;
    long fds, fcs, hds, hcs, nds, snfs, smfs, outForgeSize = 0, outHostSize = 0;
    Drm forge, host, next;
    long portal, hostPortal, hostID, forgeID, newID;
    int hostSignal, forgeSignal, planeY, wallFaces = 0, moved = 0, tables = 0, ok = 0, k;
    Doorway door;
    unsigned char *taken = NULL;
    unsigned short *block = NULL, *forgeImage = NULL;
    char name[16];

    memset(&forge, 0, sizeof(forge));
    memset(&host, 0, sizeof(host));
    memset(&next, 0, sizeof(next));

    fd = read_unit(read, ctx, FORGE, "drm", &fds);
    fc = read_unit(read, ctx, FORGE, "crm", &fcs);
    hd = read_unit(read, ctx, HOST, "drm", &hds);
    hc = read_unit(read, ctx, HOST, "crm", &hcs);
    nd = read_unit(read, ctx, HOST_NEXT, "drm", &nds);
    snf = read_unit(read, ctx, FORGE, "snf", &snfs);
    smf = read_unit(read, ctx, FORGE, "smf", &smfs);

    if ((fd == NULL) || (fc == NULL) || (hd == NULL) || (hc == NULL) || (nd == NULL) || (fcs != CRM_SIZE) || (hcs != CRM_SIZE) ||
        !drm_load(&forge, fd, fds) || !drm_load(&host, hd, hds) || !drm_load(&next, nd, nds))
    {
        snprintf(report, reportSize, "%s, %s or %s isn't on the disc as expected", FORGE, HOST, HOST_NEXT);
        goto done;
    }

    /* huba11's doorway to huba18 and its floor there (the lowest point of
     * the faces touching it from inside) */
    hostPortal = find_portal(&host, OLD_UNIT);
    portal = find_portal(&forge, FORGE_HOST);

    if ((hostPortal < 0) || (portal < 0) || (g16(&host, hostPortal + 0x1A) + 1 != g16(&host, hostPortal + 0x22)))
    {
        snprintf(report, reportSize, "%s has no doorway to %s, or %s none to %s", HOST, OLD_UNIT, FORGE, FORGE_HOST);
        goto done;
    }

    hostSignal = (int)g32(&host, hostPortal + 0x10);
    forgeSignal = (int)g32(&forge, portal + 0x10);
    hostID = g32(&host, 0xF8);
    forgeID = g32(&forge, 0xF8);
    newID = hash_unit(NEW_UNIT);
    door.x0 = g16(&host, hostPortal + 0x18);
    door.x1 = g16(&host, hostPortal + 0x20);
    door.z0 = g16(&host, hostPortal + 0x1C);
    door.z1 = g16(&host, hostPortal + 0x24);
    door.y = g16(&host, hostPortal + 0x22);
    door.floorZ = 0x7FFF;
    door.ox0 = 0x7FFF;
    door.ox1 = -0x8000;
    door.oz1 = -0x8000;

    {
        long t = T(&host), v = ptr(&host, t + T_VERTICES), f = ptr(&host, t + T_FACES), i;

        for (i = 0; (v != 0) && (f != 0) && (i < g32(&host, t + T_NUMFACES)); i++)
        {
            int z[3], inside = 0, j;

            if (host.body[f + i * FACE_SIZE + 6] & 0x40)
            {
                continue;
            }

            for (j = 0; j < 3; j++)
            {
                long vx = v + (long)(g16(&host, f + i * FACE_SIZE + 2 * j) & 0xFFFF) * VERTEX_SIZE;
                int x = g16(&host, vx), y = g16(&host, vx + 2);

                z[j] = g16(&host, vx + 4);
                inside += (x >= door.x0) && (x <= door.x1) && (y >= door.y - 640) && (y <= door.y);

                /* the walls' corners in the doorway's plane */
                if ((y == door.y) && (x >= door.x0) && (x <= door.x1) && (z[j] >= door.z0) && (z[j] <= door.z1))
                {
                    door.ox0 = (x < door.ox0) ? x : door.ox0;
                    door.ox1 = (x > door.ox1) ? x : door.ox1;
                    door.oz1 = (z[j] > door.oz1) ? z[j] : door.oz1;
                }
            }

            /* a floor: level */
            if ((inside == 3) && (abs(z[0] - z[1]) <= 1) && (abs(z[0] - z[2]) <= 1) && (z[0] >= door.z0) && (z[0] < door.floorZ))
            {
                door.floorZ = z[0];
            }
        }
    }

    if ((door.floorZ == 0x7FFF) || (door.ox0 >= door.ox1) || (door.oz1 <= door.floorZ))
    {
        snprintf(report, reportSize, "%s has no floor at its doorway to %s", HOST, OLD_UNIT);
        goto done;
    }

    /* huba12 */
    rename_unit(&forge, forgeID, newID);

    if (forge.bad || !turn_level(&forge, report, reportSize))
    {
        if (forge.bad)
        {
            snprintf(report, reportSize, "%s on the disc isn't laid out as expected", FORGE);
        }

        goto done;
    }

    /* the forge's floor at its doorway: the lowest level face in the
     * doorway's plane band, as huba11's */
    {
        long t = T(&forge), v = ptr(&forge, t + T_VERTICES), f = ptr(&forge, t + T_FACES), i;
        int fx0 = g16(&forge, portal + 0x18), fx1 = g16(&forge, portal + 0x20), fy = g16(&forge, portal + 0x1A);

        planeY = 0x7FFF;

        for (i = 0; (v != 0) && (f != 0) && (i < g32(&forge, t + T_NUMFACES)); i++)
        {
            int z[3], inside, j, cx = 0, cy = 0;

            if (forge.body[f + i * FACE_SIZE + 6] & 0x40)
            {
                continue;
            }

            for (j = 0; j < 3; j++)
            {
                long vx = v + (long)(g16(&forge, f + i * FACE_SIZE + 2 * j) & 0xFFFF) * VERTEX_SIZE;

                cx += g16(&forge, vx);
                cy += g16(&forge, vx + 2);
                z[j] = g16(&forge, vx + 4);
            }

            /* its floor's triangles are wider than the doorway: their middles */
            cx /= 3;
            cy /= 3;
            inside = (cx >= fx0) && (cx <= fx1) && (cy >= fy) && (cy <= fy + 1500);

            if (inside && (abs(z[0] - z[1]) <= 1) && (abs(z[0] - z[2]) <= 1) && (z[0] < planeY))
            {
                planeY = z[0];
            }
        }

        if (planeY == 0x7FFF)
        {
            snprintf(report, reportSize, "%s has no floor at its doorway", FORGE);
            goto done;
        }

        /* set_portal takes the floor in, gives the plane back */
        if (!set_portal(&forge, portal, &door, hostSignal, hostID, &planeY))
        {
            snprintf(report, reportSize, "%s's doorway isn't upright", FORGE);
            goto done;
        }

        snprintf(name, sizeof(name), "%s,%d", HOST, hostSignal);

        if (retarget_signals(&forge, FORGE_HOST, name, hostID) != 1)
        {
            snprintf(report, reportSize, "%s's doorway has no stream signal to %s", FORGE, FORGE_HOST);
            goto done;
        }

        /* huba11's opening where the game puts it, lining the portals'
         * boxes up: forge = huba11 - (huba11's minimum - the forge's) */
        {
            int dx = door.x0 - g16(&forge, portal + 0x18), dz = door.z0 - g16(&forge, portal + 0x1C);

            if (!add_wall(&forge, planeY, door.ox0 - dx, door.ox1 - dx, door.floorZ - dz, door.oz1 - dz, &wallFaces))
            {
                snprintf(report, reportSize, "%s's wall around its doorway couldn't be copied", FORGE);
                goto done;
            }
        }
    }

    /* huba11 leads to huba12 */
    snprintf(name, sizeof(name), "%s,%d", NEW_UNIT, forgeSignal);
    set_name16(&host, hostPortal, name);
    p32(&host, hostPortal + 0x14, newID);

    if (retarget_signals(&host, OLD_UNIT, name, newID) != 1)
    {
        snprintf(report, reportSize, "%s's doorway has no stream signal to %s", HOST, OLD_UNIT);
        goto done;
    }

    /* the shared block */
    taken = (unsigned char *)calloc(BLOCK_W * BLOCK_H, 1);
    block = (unsigned short *)malloc(BLOCK_W * BLOCK_H * 2);
    forgeImage = (unsigned short *)malloc(BLOCK_W * BLOCK_H * 2);

    if ((taken == NULL) || (block == NULL) || (forgeImage == NULL))
    {
        snprintf(report, reportSize, "no memory");
        goto done;
    }

    for (k = 0; k < BLOCK_W * BLOCK_H; k++)
    {
        block[k] = (unsigned short)(hc[CRM_HEADER + 2 * k] | (hc[CRM_HEADER + 2 * k + 1] << 8));
        forgeImage[k] = (unsigned short)(fc[CRM_HEADER + 2 * k] | (fc[CRM_HEADER + 2 * k + 1] << 8));
    }

    mark_unit(&host, taken);
    mark_unit(&next, taken);

    if ((g16(&forge, 0x9C) != g16(&host, 0x9C)) || (g16(&forge, 0x9E) != g16(&host, 0x9E)) ||
        !share_block(&forge, forgeImage, block, taken, &moved, &tables))
    {
        snprintf(report, reportSize, "%s's textures don't fit beside %s's", FORGE, HOST);
        goto done;
    }

    if (forge.bad || host.bad)
    {
        snprintf(report, reportSize, "%s or %s isn't laid out as expected", FORGE, HOST);
        goto done;
    }

    outForge = drm_save(&forge, &outForgeSize);
    outHost = drm_save(&host, &outHostSize);
    outCrm = (unsigned char *)malloc(CRM_SIZE);

    if ((outForge == NULL) || (outHost == NULL) || (outCrm == NULL))
    {
        snprintf(report, reportSize, "no memory");
        goto done;
    }

    for (k = 0; k < BLOCK_W * BLOCK_H; k++)
    {
        outCrm[CRM_HEADER + 2 * k] = (unsigned char)block[k];
        outCrm[CRM_HEADER + 2 * k + 1] = (unsigned char)(block[k] >> 8);
    }

    add_unit(add, ctx, NEW_UNIT, "drm", outForge, outForgeSize);
    memcpy(outCrm, fc, CRM_HEADER);
    add_unit(add, ctx, NEW_UNIT, "crm", outCrm, CRM_SIZE);
    add_unit(add, ctx, HOST, "drm", outHost, outHostSize);
    memcpy(outCrm, hc, CRM_HEADER);
    add_unit(add, ctx, HOST, "crm", outCrm, CRM_SIZE);

    if (snf != NULL)
    {
        add_unit(add, ctx, NEW_UNIT, "snf", snf, snfs);
    }

    if (smf != NULL)
    {
        add_unit(add, ctx, NEW_UNIT, "smf", smf, smfs);
    }

    snprintf(report, reportSize, "%s (%s turned, %d wall faces at its doorway, %d texture regions and %d colour tables moved)",
        NEW_UNIT, FORGE, wallFaces, moved, tables);
    ok = 1;

done:
    drm_free(&forge);
    drm_free(&host);
    drm_free(&next);
    free(fd);
    free(fc);
    free(hd);
    free(hc);
    free(nd);
    free(snf);
    free(smf);
    free(outForge);
    free(outHost);
    free(outCrm);
    free(taken);
    free(block);
    free(forgeImage);
    return ok;
}
