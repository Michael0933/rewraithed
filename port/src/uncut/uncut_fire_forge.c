/*
 * -uncut: the Fire Forge as huba12, in huba18's place.
 *
 * With -uncut, aluka47 is the Water Forge (lost_levels.c). The disc's own
 * aluka47, the Fire Forge, comes back as a new unit, huba12, behind
 * huba11's doorway to huba18 (huba18, a dead end, is no longer reached).
 * Everything is made from the disc at start-up:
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
 * Called from uncut_files.c at start-up.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_forges.h"
#include "uncut_link.h"
#include "uncut_script.h"

#define FORGE           "aluka47"
#define FORGE_HOST      "aluka14"
#define NEW_UNIT        "huba12"
#define HOST            "huba11"
#define HOST_NEXT       "huba10"
#define OLD_UNIT        "huba18"

/* --- its name --- */

#define VALID_UNITS     14      /* a command of the intro data: the units that a monster can be in */

/* the unit `oldName` is `newName` now, which is not longer */
static void rename_unit(Drm *d, const char *oldName, const char *newName)
{
    long name = ptr(d, L_NAME), intros = ptr(d, T(d) + T_INTROS), from = g32(d, L_UNIT_ID), to = hash_unit(newName), i, k;
    int others;

    if ((name == 0) || (name + (long)strlen(oldName) + 1 > d->size) || (strcmp((const char *)d->body + name, oldName) != 0))
    {
        d->bad = 1;
        return;
    }

    memset(d->body + name, 0, strlen(oldName) + 1);
    memcpy(d->body + name, newName, strlen(newName));
    p32(d, L_UNIT_ID, to);

    for (i = 0; (i < g32(d, T(d) + T_NUMINTROS)) && !d->bad; i++)
    {
        long p = ptr(d, intros + i * INTRO_SIZE + I_DATA);

        for (; (p != 0) && (g16(d, p) != 0) && !d->bad; p += 4 + 4 * g16(d, p + 2))
        {
            for (k = 0; (g16(d, p) == VALID_UNITS) && (k < g16(d, p + 2)); k++)
            {
                if ((g32(d, p + 4 + 4 * k) & 0xFFFF) == (from & 0xFFFF))
                {
                    p32(d, p + 4 + 4 * k, to);
                }
            }
        }
    }

    move_event_objects(d, ANY, from, to, &others);
}

/* --- the two doorways --- */

/* huba11's doorway. The forge's portal gets its size and its height over the floor. */
typedef struct
{
    int x0, x1, z0, z1;     /* its portal's box, in the plane of the doorway */
    int openX0, openX1, openZ1;     /* the opening: huba11's walls end there */
    int floorZ;
} Doorway;

/* a face that Raziel can stand on: its corners are at one height */
static int is_level(int at[3][3])
{
    return (abs(at[0][2] - at[1][2]) <= 1) && (abs(at[0][2] - at[2][2]) <= 1);
}

/* the corners of face `i`: 1, or 0 for one of a signal */
static int read_face(Drm *d, long i, int at[3][3])
{
    long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
    int k;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at[k]);
    }

    return !(g16(d, face + F_FLAGS) & 0x40);
}

/* 1, or 0 for a doorway without a floor in front of it or an opening */
static int read_doorway(Drm *host, long portal, Doorway *door)
{
    int y = g16(host, portal + P_HIGH + 2), at[3][3], k;
    long i;

    door->x0 = g16(host, portal + P_LOW);
    door->x1 = g16(host, portal + P_HIGH);
    door->z0 = g16(host, portal + P_LOW + 4);
    door->z1 = g16(host, portal + P_HIGH + 4);
    door->openX0 = door->floorZ = 0x7FFF;
    door->openX1 = door->openZ1 = -0x8000;

    for (i = 0; (i < g32(host, T(host) + T_NUMFACES)) && !host->bad; i++)
    {
        int inside = 0;

        if (!read_face(host, i, at))
        {
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            int x = at[k][0], z = at[k][2];

            if ((x < door->x0) || (x > door->x1) || (at[k][1] < y - 640) || (at[k][1] > y))
            {
                continue;
            }

            inside++;

            if ((at[k][1] == y) && (z >= door->z0) && (z <= door->z1))
            {
                door->openX0 = (x < door->openX0) ? x : door->openX0;
                door->openX1 = (x > door->openX1) ? x : door->openX1;
                door->openZ1 = (z > door->openZ1) ? z : door->openZ1;
            }
        }

        if ((inside == 3) && is_level(at) && (at[0][2] >= door->z0) && (at[0][2] < door->floorZ))
        {
            door->floorZ = at[0][2];
        }
    }

    return (door->floorZ != 0x7FFF) && (door->openX0 < door->openX1) && (door->openZ1 > door->floorZ);
}

/* The forge's floor at its doorway: the lowest level face there, or 0x7FFF. Its triangles
 * are wider than the doorway, so their middles count. */
static int forge_floor(Drm *d, long portal)
{
    int x0 = g16(d, portal + P_LOW), x1 = g16(d, portal + P_HIGH), y = g16(d, portal + P_LOW + 2), floorZ = 0x7FFF, at[3][3];
    long i;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        if (read_face(d, i, at) && is_level(at) && (at[0][2] < floorZ))
        {
            int cx = (at[0][0] + at[1][0] + at[2][0]) / 3, cy = (at[0][1] + at[1][1] + at[2][1]) / 3;

            floorZ = ((cx >= x0) && (cx <= x1) && (cy >= y) && (cy <= y + 1500)) ? at[0][2] : floorZ;
        }
    }

    return floorZ;
}

/* The forge's portal gets the size of huba11's. Its middle is the doorway's, which faces -y
 * now. As in huba18's portal to huba11, the far corners are one unit nearer. */
static void set_portal(Drm *d, long portal, const Doorway *host, int floorZ)
{
    int x0 = (g16(d, portal + P_LOW) + g16(d, portal + P_HIGH)) / 2 - (host->x1 - host->x0) / 2, x1 = x0 + host->x1 - host->x0;
    int z0 = floorZ - (host->floorZ - host->z0), z1 = z0 + host->z1 - host->z0, y = g16(d, portal + P_LOW + 2), i;
    const int place[P_PLACES][3] =
    {
        { x0, y - 1, z0 }, { x1, y, z1 },
        { x1, y, z0 }, { x0, y - 1, z0 }, { x0 + 1, y - 1, z1 },
        { x1, y, z1 }, { x1, y, z0 }, { x0 + 1, y - 1, z1 },
    };

    for (i = 0; i < P_PLACES * 3; i++)
    {
        p16(d, portal + P_PLACE(i / 3) + i % 3 * 2, place[i / 3][i % 3]);
    }
}

/* --- the wall around its doorway, facing huba11 --- */

typedef struct
{
    long index;             /* of the face that it copies */
    int at[3][3];
} WallFace;

/* The faces in the doorway's plane that look into the forge, cut to the box from `low` to
 * `high`: malloc'd, or NULL. A face that keeps no area stays out. */
static WallFace *find_wall(Drm *d, const int low[3], const int high[3], int *count)
{
    long nf = g32(d, T(d) + T_NUMFACES), entries = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART), i;
    WallFace *wall = (WallFace *)malloc((size_t)(nf + 1) * sizeof(*wall));
    double n[3];
    int k;

    *count = 0;

    for (i = 0; (wall != NULL) && (i < nf) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        WallFace *w = &wall[*count];

        w->index = i;
        read_face(d, i, w->at);

        if (!is_drawn(d, face) || ((g16(d, face + F_ENTRY) & 0xFFFF) + ENTRY_SIZE > entries) ||
            (w->at[0][1] != low[1]) || (w->at[1][1] != low[1]) || (w->at[2][1] != low[1]))
        {
            continue;
        }

        for (k = 0; k < 9; k++)
        {
            int *c = &w->at[k / 3][k % 3];

            *c = (*c < low[k % 3]) ? low[k % 3] : ((*c > high[k % 3]) ? high[k % 3] : *c);
        }

        corners_normal(w->at, n);
        *count += (n[1] > 0);
    }

    return wall;
}

/* The copy of a face is new face `to`, with the corners from `v` on. It looks the other way. */
static void put_wall_face(Drm *d, const WallFace *w, long to, long v)
{
    static const int order[3] = { 0, 2, 1 };
    long from = ptr(d, T(d) + T_FACES) + w->index * FACE_SIZE, face = ptr(d, T(d) + T_FACES) + to * FACE_SIZE;
    long vertices = ptr(d, T(d) + T_VERTICES), colours = ptr(d, T(d) + T_MORPHCOLOR), normals = ptr(d, T(d) + T_MORPHNORMALS);
    long old = ptr(d, T(d) + T_TEXSTART) + (g16(d, from + F_ENTRY) & 0xFFFF), entry = ptr(d, T(d) + T_TEXEND) - ENTRY_SIZE;
    int k;

    for (k = 0; k < 3; k++, v++)
    {
        long corner = g16(d, from + order[k] * 2) & 0xFFFF;

        memcpy(d->body + vertices + v * VERTEX_SIZE, d->body + vertices + corner * VERTEX_SIZE, VERTEX_SIZE);
        p16(d, vertices + v * VERTEX_SIZE, w->at[order[k]][0]);
        p16(d, vertices + v * VERTEX_SIZE + 4, w->at[order[k]][2]);
        p16(d, face + k * 2, (int)v);

        if (colours != 0)
        {
            p16(d, colours + v * 2, g16(d, colours + corner * 2));
        }
    }

    p16(d, face + F_FLAGS, g16(d, from + F_FLAGS));
    p16(d, face + F_NORMAL, -g16(d, from + F_NORMAL));
    p16(d, face + F_ENTRY, (int)(entry - ptr(d, T(d) + T_TEXSTART)));

    if (normals != 0)
    {
        p16(d, normals + to * 2, -g16(d, normals + w->index * 2));
    }

    memcpy(d->body + entry, d->body + old, ENTRY_SIZE);
    p16(d, entry + TEX_CORNER2, g16(d, old + TEX_CORNER3));
    p16(d, entry + TEX_CORNER3, g16(d, old + TEX_CORNER2));
}

/* The wall from `low` to `high` is a new terrain group, 1: how many faces, or 0 */
static int copy_wall(Drm *d, const int low[3], const int high[3])
{
    long nf = g32(d, T(d) + T_NUMFACES), nv = g32(d, T(d) + T_NUMVERTICES), nt = g32(d, T(d) + T_NUMTREES);
    int box[6] = { 0x7FFF, 0x7FFF, 0x7FFF, -0x8000, -0x8000, -0x8000 }, count, i, k;
    WallFace *wall = find_wall(d, low, high, &count);

    if ((count == 0) || d->bad || (nv + count * 3 > 0x7FFF) || (find_tree(d, 1) != 0))
    {
        free(wall);
        return 0;
    }

    grow_terrain(d, count * 3, count, 1);

    for (i = 0; (i < count) && !d->bad; i++)
    {
        insert(d, ptr(d, T(d) + T_TEXEND), ENTRY_SIZE);
        put_wall_face(d, &wall[i], nf + i, nv + i * 3);

        for (k = 0; k < 9; k++)
        {
            int c = wall[i].at[k / 3][k % 3];

            box[k % 3] = (c < box[k % 3]) ? c : box[k % 3];
            box[3 + k % 3] = (c > box[3 + k % 3]) ? c : box[3 + k % 3];
        }
    }

    put_tree(d, nt, nf, count, box, g16(d, ptr(d, T(d) + T_TREES) + TREE_FLAGS), 1);
    free(wall);

    return d->bad ? 0 : count;
}

/* --- the shared texture block --- */

/* a rectangle of the block */
typedef struct
{
    int x, y, w, h;
} Rect;

static void mark(unsigned char *map, Rect r)
{
    int i, j;

    for (j = (r.y > 0) ? r.y : 0; (j < r.y + r.h) && (j < BLOCK_H); j++)
    {
        for (i = (r.x > 0) ? r.x : 0; (i < r.x + r.w) && (i < BLOCK_W); i++)
        {
            map[j * BLOCK_W + i] = 1;
        }
    }
}

/* the place that a DrMoveAniTexDestInfo or a frame has at `at`, of the size at `size` */
static Rect moving_place(Drm *d, long at, long size)
{
    Rect r = { g16(d, at) - BLOCK_W, g16(d, at + 2), g16(d, size), g16(d, size + 2) };

    return r;
}

static Rect picture_of(const Tex *x)
{
    Rect r = { x->x0, x->y0, x->x1 - x->x0 + 1, x->y1 - x->y0 + 1 };

    return r;
}

static Rect table_of(const Tex *x)
{
    Rect r = { x->clutX, x->clutY, x->clutW, 1 };

    return r;
}

/* the places a unit's textures take in the block */
static void mark_unit(Drm *d, unsigned char *map)
{
    long s = ptr(d, T(d) + T_TEXSTART), e = ptr(d, T(d) + T_TEXEND), lists[2] = { ptr(d, T(d) + T_ANIMATED), ptr(d, L_ANIMATED) }, i, f;
    int a;

    for (; (s != 0) && (s + ENTRY_SIZE <= e) && (s + ENTRY_SIZE <= d->size); s += ENTRY_SIZE)
    {
        Tex x;

        read_tex(d->body + s, &x);
        mark(map, picture_of(&x));
        mark(map, table_of(&x));
    }

    /* moving pictures: the place, the colour table and every frame's */
    for (a = 0; a < 2; a++)
    {
        for (i = 0; (lists[a] != 0) && (i < g32(d, lists[a])); i++)
        {
            long ani = ptr(d, lists[a] + 4 + 4 * i);

            if (ani == 0)
            {
                continue;
            }

            mark(map, moving_place(d, ani, ani + 4));
            mark(map, moving_place(d, ani + 8, ani + 12));

            for (f = 0; f < g32(d, ani + ANI_FRAMES); f++)
            {
                mark(map, moving_place(d, ani + ANI_SIZE + FRAME_SIZE * f, ani + 4));
                mark(map, moving_place(d, ani + ANI_SIZE + FRAME_SIZE * f + 4, ani + 12));
            }
        }
    }
}

/* the forge's textures on their way into huba11's block */
typedef struct
{
    Drm *forge;
    const unsigned short *from;     /* the forge's block */
    unsigned short *block;          /* huba11's, with huba10's textures too */
    unsigned char *taken;           /* what those two need */
    unsigned char *placed;          /* and what has a place by now */
    Tex *tex;                       /* the forge's texture entries */
    Tex *region;                    /* the entries that share texels: the bounds of all, at the number of the first */
    int n;
    int regions, tables;            /* how many moved */
} Share;

/* the forge's image does not fit where it is: another texture has a place of it, with other texels */
static int clashes(const Share *s, Rect r)
{
    int i, j;

    if ((r.x < 0) || (r.x + r.w > BLOCK_W) || (r.y < 0) || (r.y + r.h > BLOCK_H))
    {
        return 1;
    }

    for (j = r.y; j < r.y + r.h; j++)
    {
        for (i = r.x; i < r.x + r.w; i++)
        {
            int at = j * BLOCK_W + i;

            if (s->taken[at] && (s->block[at] != s->from[at]))
            {
                return 1;
            }
        }
    }

    return 0;
}

static int is_free(const unsigned char *map, Rect r)
{
    int i, j;

    for (j = r.y; j < r.y + r.h; j++)
    {
        for (i = r.x; i < r.x + r.w; i++)
        {
            if (map[j * BLOCK_W + i])
            {
                return 0;
            }
        }
    }

    return 1;
}

/* the first free place for the rectangle inside one texture page, at a multiple of `step`: 1, or 0 */
static int find_place(const Share *s, Rect *r, int step)
{
    for (r->y = 0; r->y + r->h <= BLOCK_H; r->y++)
    {
        for (r->x = 0; r->x + r->w <= BLOCK_W; r->x += step)
        {
            if ((r->x / 64 == (r->x + r->w - 1) / 64) && is_free(s->placed, *r))
            {
                return 1;
            }
        }
    }

    return 0;
}

static void place_image(Share *s, Rect from, Rect to)
{
    copy_rect(s->block, to.x, to.y, s->from, from.x, from.y, from.w, from.h);
    mark(s->placed, to);
}

/* 1 if no entry before entry `i` has its colour table */
static int is_first_table(const Share *s, int i)
{
    int j;

    for (j = 0; j < i; j++)
    {
        if ((s->tex[j].clutX == s->tex[i].clutX) && (s->tex[j].clutY == s->tex[i].clutY))
        {
            return 0;
        }
    }

    return 1;
}

static int find_root(Tex *tex, int i)
{
    while (tex[i].region != i)
    {
        i = tex[i].region = tex[tex[i].region].region;
    }

    return i;
}

/* the texture entries, and the regions of those whose texels overlap on one page. 0: one that
 * is not a 4-bit texture in the block, as all of aluka47's are */
static int read_regions(Share *s)
{
    long start = ptr(s->forge, T(s->forge) + T_TEXSTART);
    int i, j;

    for (i = 0; i < s->n; i++)
    {
        Tex *x = &s->tex[i];

        x->off = start + (long)i * ENTRY_SIZE;
        x->region = i;
        read_tex(s->forge->body + x->off, x);

        if ((x->x0 < 0) || (x->y1 >= BLOCK_H) || (x->clutX < 0) || (x->clutY >= BLOCK_H) || ((g16(s->forge, x->off + TEX_PAGE) >> 7) & 3))
        {
            return 0;
        }

        s->region[i] = *x;
    }

    for (i = 0; i < s->n; i++)
    {
        for (j = i + 1; j < s->n; j++)
        {
            const Tex *a = &s->tex[i], *b = &s->tex[j];

            if ((a->x0 / 64 == b->x0 / 64) && (a->x0 <= b->x1) && (b->x0 <= a->x1) && (a->y0 <= b->y1) && (b->y0 <= a->y1))
            {
                s->tex[find_root(s->tex, i)].region = find_root(s->tex, j);
            }
        }
    }

    for (i = 0; i < s->n; i++)
    {
        Tex *x = &s->tex[i], *all;

        x->region = find_root(s->tex, i);
        all = &s->region[x->region];
        all->x0 = (x->x0 < all->x0) ? x->x0 : all->x0;
        all->y0 = (x->y0 < all->y0) ? x->y0 : all->y0;
        all->x1 = (x->x1 > all->x1) ? x->x1 : all->x1;
        all->y1 = (x->y1 > all->y1) ? x->y1 : all->y1;
    }

    return 1;
}

/* the region's entries read it at its new place: u by 4 texels a halfword */
static void move_region(Share *s, int region, Rect from, Rect to)
{
    int j, k;

    for (j = 0; j < s->n; j++)
    {
        unsigned char *entry = s->forge->body + s->tex[j].off;

        if (s->tex[j].region != region)
        {
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            entry[4 * k] = (unsigned char)(entry[4 * k] + (to.x % 64 - from.x % 64) * 4);
            entry[4 * k + 1] = (unsigned char)(entry[4 * k + 1] + to.y - from.y);
        }

        p16(s->forge, s->tex[j].off + TEX_PAGE, (g16(s->forge, s->tex[j].off + TEX_PAGE) & ~0x1F) | ((to.x + BLOCK_W) / 64));
    }
}

/* the entries with the colour table `from` read it at its new place */
static void move_table(Share *s, Rect from, Rect to)
{
    int j;

    for (j = 0; j < s->n; j++)
    {
        if ((s->tex[j].clutX == from.x) && (s->tex[j].clutY == from.y))
        {
            p16(s->forge, s->tex[j].off + 2, ((to.x + BLOCK_W) / 16) | (to.y << 6));
        }
    }
}

/* The images that clash get a free place, or with `stay` those that do not are copied to
 * where they were. The regions come first, then the colour tables. 1, or 0 for no free place. */
static int place_images(Share *s, int stay)
{
    int i;

    for (i = 0; i < s->n * 2; i++)
    {
        int k = i % s->n, table = i / s->n;
        Rect from = table ? table_of(&s->tex[k]) : picture_of(&s->region[k]), to = from;

        if ((table ? !is_first_table(s, k) : (s->tex[k].region != k)) || (clashes(s, from) == stay))
        {
            continue;
        }

        if (!stay && !find_place(s, &to, table ? 16 : 1))
        {
            return 0;
        }

        place_image(s, from, to);

        if (!stay && table)
        {
            move_table(s, from, to);
            s->tables++;
        }
        else if (!stay)
        {
            move_region(s, k, from, to);
            s->regions++;
        }
    }

    return 1;
}

/* huba11's block `block` gets the forge's textures too, from the block `from`. `moved` has how
 * many regions and colour tables got another place. 1, or 0 */
static int share_block(Drm *forge, Drm *host, Drm *next, const unsigned char *from, unsigned char *block, int moved[2])
{
    int n = (int)((ptr(forge, T(forge) + T_TEXEND) - ptr(forge, T(forge) + T_TEXSTART)) / ENTRY_SIZE), ok = 0;
    Share s =
    {
        forge, (const unsigned short *)(from + CRM_HEADER), (unsigned short *)(block + CRM_HEADER),
        (unsigned char *)calloc(BLOCK_W * BLOCK_H, 1), (unsigned char *)malloc(BLOCK_W * BLOCK_H),
        (Tex *)calloc((size_t)n + 1, sizeof(Tex)), (Tex *)calloc((size_t)n + 1, sizeof(Tex)), n, 0, 0
    };

    if ((s.taken != NULL) && (s.placed != NULL) && (s.tex != NULL) && (s.region != NULL) && (g32(forge, L_VRAM_SIZE) == g32(host, L_VRAM_SIZE)))
    {
        mark_unit(host, s.taken);
        mark_unit(next, s.taken);
        memcpy(s.placed, s.taken, BLOCK_W * BLOCK_H);
        ok = read_regions(&s) && place_images(&s, 1) && place_images(&s, 0);
    }

    free(s.taken);
    free(s.placed);
    free(s.tex);
    free(s.region);
    moved[0] = s.regions;
    moved[1] = s.tables;

    return ok;
}

/* --- all of it --- */

/* The forge gets its new name and turns, and the two doorways lead to each other. Returns
 * how many wall faces are new, or 0 with why in `report`. */
static int join_rooms(Drm *forge, Drm *host, char *report, size_t reportSize)
{
    long portal = portal_to(forge, FORGE_HOST), hostPortal = portal_to(host, OLD_UNIT);
    int num = (int)g32(forge, portal + P_NUMBER), hostNum = (int)g32(host, hostPortal + P_NUMBER), floorZ, dx, dz, faces;
    const char *odd;
    Doorway door;

    if ((portal == 0) || (hostPortal == 0) || (g16(host, hostPortal + P_LOW + 2) + 1 != g16(host, hostPortal + P_HIGH + 2)))
    {
        snprintf(report, reportSize, "%s has no doorway to %s, or %s none to %s", HOST, OLD_UNIT, FORGE, FORGE_HOST);
        return 0;
    }

    if (!read_doorway(host, hostPortal, &door))
    {
        snprintf(report, reportSize, "%s has no floor at its doorway to %s", HOST, OLD_UNIT);
        return 0;
    }

    rename_unit(forge, FORGE, NEW_UNIT);
    odd = turn_room(forge);

    if ((odd != NULL) || forge->bad)
    {
        snprintf(report, reportSize, "%s on the disc %s%s", FORGE, (odd != NULL) ? "has " : "isn't laid out as expected", (odd != NULL) ? odd : "");
        return 0;
    }

    if ((floorZ = forge_floor(forge, portal)) == 0x7FFF)
    {
        snprintf(report, reportSize, "%s has no floor at its doorway", FORGE);
        return 0;
    }

    if (g16(forge, portal + P_LOW + 2) != g16(forge, portal + P_HIGH + 2))
    {
        snprintf(report, reportSize, "%s's doorway isn't upright", FORGE);
        return 0;
    }

    set_portal(forge, portal, &door, floorZ);

    if (!link_doorway(forge, num, HOST, hostNum))
    {
        snprintf(report, reportSize, "%s's doorway has no stream signal to %s", FORGE, FORGE_HOST);
        return 0;
    }

    /* huba11's opening where the game puts it, lining the portals' boxes up: the forge is
     * huba11 less huba11's minimum plus its own */
    portal = portal_to(forge, HOST);
    dx = g16(forge, portal + P_LOW) - door.x0;
    dz = g16(forge, portal + P_LOW + 4) - door.z0;

    {
        const int y = g16(forge, portal + P_HIGH + 2), low[3] = { door.openX0 + dx, y, door.floorZ + dz };
        const int high[3] = { door.openX1 + dx, y, door.openZ1 + dz };

        faces = copy_wall(forge, low, high);
    }

    if (faces == 0)
    {
        snprintf(report, reportSize, "%s's wall around its doorway couldn't be copied", FORGE);
        return 0;
    }

    if (!link_doorway(host, hostNum, NEW_UNIT, num))
    {
        snprintf(report, reportSize, "%s's doorway has no stream signal to %s", HOST, OLD_UNIT);
        return 0;
    }

    return faces;
}

int uncut_fire_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    static const char *const unit[3] = { FORGE, HOST, HOST_NEXT }, *const bank[2] = { "snf", "smf" };
    unsigned char *data[3], *image[2], *outForge = NULL, *outHost = NULL;
    long size, imageSize[2], forgeSize = 0, hostSize = 0;
    int ok = 1, wallFaces = 0, moved[2], i;
    Drm room[3], *forge = &room[0], *host = &room[1];

    memset(room, 0, sizeof(room));

    for (i = 0; i < 3; i++)
    {
        data[i] = read_unit_file(read, ctx, unit[i], "drm", &size);
        ok = ok && (data[i] != NULL) && level_load(&room[i], data[i], size);
        free(data[i]);
    }

    for (i = 0; i < 2; i++)
    {
        image[i] = read_unit_file(read, ctx, unit[i], "crm", &imageSize[i]);
        ok = ok && (image[i] != NULL) && (imageSize[i] == CRM_SIZE);
    }

    if (!ok)
    {
        snprintf(report, reportSize, "%s, %s or %s isn't on the disc as expected", FORGE, HOST, HOST_NEXT);
    }
    else if ((wallFaces = join_rooms(forge, host, report, reportSize)) == 0)
    {
        ok = 0;
    }
    else if (!share_block(forge, host, &room[2], image[0], image[1], moved))
    {
        snprintf(report, reportSize, "%s's textures don't fit beside %s's", FORGE, HOST);
        ok = 0;
    }
    else if (((outForge = drm_save(forge, &forgeSize)) == NULL) || ((outHost = drm_save(host, &hostSize)) == NULL) || forge->bad || host->bad)
    {
        snprintf(report, reportSize, "%s or %s isn't laid out as expected", FORGE, HOST);
        ok = 0;
    }

    if (ok)
    {
        memcpy(image[0] + CRM_HEADER, image[1] + CRM_HEADER, CRM_SIZE - CRM_HEADER);
        add_unit_file(add, ctx, NEW_UNIT, "drm", outForge, forgeSize);
        add_unit_file(add, ctx, NEW_UNIT, "crm", image[0], CRM_SIZE);
        add_unit_file(add, ctx, HOST, "drm", outHost, hostSize);
        add_unit_file(add, ctx, HOST, "crm", image[1], CRM_SIZE);

        for (i = 0; i < 2; i++)
        {
            unsigned char *sounds = read_unit_file(read, ctx, FORGE, bank[i], &size);

            if (sounds != NULL)
            {
                add_unit_file(add, ctx, NEW_UNIT, bank[i], sounds, size);
                free(sounds);
            }
        }

        snprintf(report, reportSize, "%s (%s turned, %d wall faces at its doorway, %d texture regions and %d colour tables moved)",
            NEW_UNIT, FORGE, wallFaces, moved[0], moved[1]);
    }

    for (i = 0; i < 3; i++)
    {
        drm_free(&room[i]);
    }

    free(image[0]);
    free(image[1]);
    free(outForge);
    free(outHost);

    return ok;
}
