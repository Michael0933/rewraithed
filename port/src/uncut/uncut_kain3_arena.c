/*
 * -uncut: the arena of the third Kain fight, retreat3. Kain feels each element one time, so all five
 * have a source here:
 *
 *  - Sunlight: the force or a bolt of the Reaver breaks one of the six windows, as in Rahab's hall
 *    (aluka6). Each lets a ray in.
 *  - Water: the fountain of the disc's Morlock cave (mrlock8) stands in the middle, in the place of the star.
 *  - Fire: the flames of the two bowls can light the blade, as in the cathedral.
 *  - Sound: the two bells beside the door.
 *  - Stone: three boulders. A broken one comes back (uncut_kain3_rules.c).
 *
 * The door of the disc's cathy3 is in the doorway to retreat5 (uncut_reaver_door.c). The fight shuts it, and after that
 * only the amplified Reaver opens it.
 *
 * As in the Chronoplast there is health for Raziel, and a portal and two wraiths for the spectral realm.
 * The places are this port's, and so are the rays, the surface of the water and the stone over the door.
 *
 * Called from uncut_kain3.c.
 */
#define _USE_MATH_DEFINES       /* M_PI, with Visual Studio */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_kain3.h"

#define MIDDLE          KAIN3_MIDDLE
#define GROUND          KAIN3_GROUND

/* The game marks the group that a hit strikes by its number (COLLIDE_GetBSPTreeFlag). So the number of
 * a solid group is its place in the list. 0 is the room, and 1 has the doorway. */
enum { GLASS = 2, BELLS = 8, WATER = 10, RAYS, POOL = 17, GROUPS, LEAVES = GROUPS };
#define WINDOWS         6

/* --- terrain that no build has. It is collected first, so that the lists grow one time --- */

#define MOST_CORNERS    800
#define MOST_FACES      1400

#define SOLID_FACE      0x34            /* the drawing command, in the last byte of a corner */
#define CLEAR_FACE      0x36            /* see-through */

typedef struct
{
    short at[3], code;
    int light[6];
} NewCorner;

typedef struct
{
    int corner[3];              /* numbers of the room's list, or of the new ones after it */
    int flags, entry;
} NewFace;

typedef struct
{
    long first;                 /* the number of the first new corner */
    NewCorner corner[MOST_CORNERS];
    NewFace face[MOST_FACES];
    int end[GROUPS - WATER], flags[GROUPS - WATER];     /* the group's end in the list of faces */
    int corners, faces, groups, bad;
} Mesh;

static int add_corner(Mesh *m, const int at[3], const int light[6], int code)
{
    NewCorner c = { { (short)at[0], (short)at[1], (short)at[2] }, (short)code, { 0 } };
    int i;

    memcpy(c.light, light, sizeof(c.light));

    for (i = 0; (i < m->corners) && (memcmp(&m->corner[i], &c, sizeof(c)) != 0); i++)
    {
    }

    if (i == MOST_CORNERS)
    {
        m->bad = 1;
        return 0;
    }

    m->corner[i] = c;
    m->corners += (i == m->corners);

    return (int)m->first + i;
}

static void add_face(Mesh *m, int a, int b, int c, int flags, int entry)
{
    const NewFace f = { { a, b, c }, flags, entry };

    if (m->faces == MOST_FACES)
    {
        m->bad = 1;
        return;
    }

    m->face[m->faces++] = f;
}

/* the faces since the last call are the group with the next number */
static void end_group(Mesh *m, int flags)
{
    m->end[m->groups] = m->faces;
    m->flags[m->groups++] = flags;
}

static int add_mesh(Drm *d, const Mesh *m)
{
    long faces = g32(d, T(d) + T_NUMFACES), i;
    int g, k, n;

    if (m->bad)
    {
        return 0;
    }

    grow_terrain(d, m->corners, m->faces, m->groups);

    for (i = 0; i < m->corners; i++)
    {
        long at = ptr(d, T(d) + T_VERTICES) + (m->first + i) * VERTEX_SIZE;

        for (k = 0; k < 3; k++)
        {
            p16(d, at + k * 2, m->corner[i].at[k]);
        }

        put_light(d, m->first + i, m->corner[i].light);
        p16(d, at + 10, (g16(d, at + 10) & 0xFF) | (m->corner[i].code << 8));
    }

    /* all faces before the first group, as the list of normals can grow in its place only at the end of the file */
    for (n = 0; (n < m->faces) && !d->bad; n++)
    {
        const NewFace *f = &m->face[n];
        long face = ptr(d, T(d) + T_FACES) + (faces + n) * FACE_SIZE;

        for (k = 0; k < 3; k++)
        {
            p16(d, face + k * 2, f->corner[k]);
        }

        p16(d, face + F_FLAGS, f->flags);
        p16(d, face + F_ENTRY, f->entry);
        set_normal(d, faces + n);
    }

    for (g = 0, n = 0; g < m->groups; g++)
    {
        int box[6] = { 32000, 32000, 32000, -32000, -32000, -32000 }, first = n, at[3];

        for (; (n < m->end[g]) && !d->bad; n++)
        {
            for (k = 0; k < 9; k++)
            {
                face_corner(d, ptr(d, T(d) + T_FACES) + (faces + n) * FACE_SIZE, k / 3, at);
                box[k % 3] = MIN(box[k % 3], at[k % 3]);
                box[3 + k % 3] = MAX(box[3 + k % 3], at[k % 3]);
            }
        }

        append(d, 4);       /* else the end of the group before it moves with this one, when take_some lets it grow */
        put_tree(d, WATER + g, faces + first, n - first, box, m->flags[g], WATER + g);
    }

    return !d->bad;
}

/* `count` texture entries at the end of the list: the first one's offset */
static int add_entries(Drm *d, const unsigned char (*entry)[ENTRY_SIZE], int count)
{
    long at = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART);

    insert(d, ptr(d, T(d) + T_TEXEND), count * ENTRY_SIZE);

    if (d->bad || (at + count * ENTRY_SIZE > 0xFFFF))
    {
        d->bad = 1;
        return 0;
    }

    memcpy(d->body + ptr(d, T(d) + T_TEXSTART) + at, entry, (size_t)count * ENTRY_SIZE);

    return (int)at;
}

/* --- pictures --- */

/* The pictures of the pool and the door go to free places in the blocks of the arena and of retreat5, which shows it.
 * The door has two for its front, and the plain stone of its edges. */
enum { CAVE_BLOCK = 1, IN_BLOCKS = 6, CATHEDRAL_BLOCK = 8 };            /* bits of the rooms in kain3_pictures */
#define STONE(x, y, clutX, clutY, toX, n)   { x, y, 64, 64, 0, clutX, clutY, toX, 190, 448, 190 + (n), IN_BLOCKS, CAVE_BLOCK }
#define DOOR(x, y, clutY, toX, toY, n, l)   { x, y, 64, 64, 0, 80, clutY, toX, toY, 448, 199 + (n), IN_BLOCKS, CATHEDRAL_BLOCK, l }
static const ImageMove pictures[] =
{
    STONE(448, 192, 80, 195, 32, 0), STONE(464, 128, 0, 228, 48, 1), STONE(320, 128, 80, 209, 64, 2), STONE(0, 0, 80, 203, 96, 3), STONE(48, 64, 80, 206, 112, 4),
    STONE(48, 128, 80, 205, 144, 5), STONE(48, 0, 80, 207, 320, 6), STONE(304, 192, 80, 203, 336, 7), STONE(112, 64, 416, 213, 368, 8),
    DOOR(352, 64, 219, 176, 190, 0, 0), DOOR(112, 64, 212, 464, 0, 1, 0), DOOR(352, 0, 220, 464, 64, 2, 63)
};

/* a picture of a room that gives nothing else: 64 x 64 texels, and its 16 colours */
typedef struct
{
    short x, y, clutX, clutY;
} Picture;

static const Picture water_there = { 112, 64, 416, 250 }, water_here = { 0, 190, 416, 253 };       /* tower2 */
static const Picture light_there = { 112, 192, 256, 93 }, light_here = { 16, 190, 432, 253 };      /* skinnr13 */

static void copy_picture(unsigned char *to, const Picture *here, const unsigned char *from, const Picture *there)
{
    unsigned short *out = (unsigned short *)(to + CRM_HEADER);
    const unsigned short *in = (const unsigned short *)(from + CRM_HEADER);

    copy_rect(out, here->x, here->y, in, there->x, there->y, 16, 64);
    copy_rect(out, here->clutX, here->clutY, in, there->clutX, there->clutY, 16, 1);
}

int kain3_pictures(unsigned char *const block[2], const LinkRoom *cave, const LinkRoom *cathedral, const unsigned char *water, const unsigned char *light)
{
    const LinkRoom room[] = { *cave, { .image = block[0] }, { .image = block[1] }, *cathedral };
    int i;

    for (i = 0; i < 2; i++)
    {
        copy_picture(block[i], &water_here, water, &water_there);
        copy_picture(block[i], &light_here, light, &light_there);
    }

    return move_images(room, COUNT(room), pictures, COUNT(pictures));
}

/* The entry shows a part of the picture `p`: `uv` has its three corners. `mode` is the way that it is added
 * to what is behind it, and `flags` are the entry's. */
static void put_entry(unsigned char e[ENTRY_SIZE], const Picture *p, const unsigned char uv[3][2], int mode, int flags)
{
    int clut = (p->clutY << 6) | ((BLOCK_W + p->clutX) / 16), k;

    memset(e, 0, ENTRY_SIZE);

    for (k = 0; k < 3; k++)
    {
        e[k * 4] = (unsigned char)((p->x % 64) * 4 + uv[k][0]);
        e[k * 4 + 1] = (unsigned char)(p->y + uv[k][1]);
    }

    e[2] = (unsigned char)clut;
    e[3] = (unsigned char)(clut >> 8);
    e[6] = (unsigned char)(((BLOCK_W + p->x) / 64) | (mode << 5));
    e[10] = (unsigned char)flags;
}

/* The entries of a tube of tiles: the two halves of a tile, then the same for who looks from the
 * other side. Each second tile has the picture the other way round, so that the edges fit. */
#define TILE_ENTRIES    8
static void put_tiles(unsigned char (*e)[ENTRY_SIZE], const Picture *p, int mode, int flags)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        const unsigned char u = (unsigned char)(i * 63), v = (unsigned char)(63 - u);
        const unsigned char half[4][3][2] =
        {
            { { u, 63 }, { v, 63 }, { v, 0 } }, { { u, 63 }, { v, 0 }, { u, 0 } }, { { u, 63 }, { v, 0 }, { v, 63 } }, { { u, 63 }, { u, 0 }, { v, 0 } }
        };
        int k;

        for (k = 0; k < 4; k++)
        {
            put_entry(e[i * 4 + k], p, half[k], mode, flags);
        }
    }
}

/* The tiles between `rings` rings of `sides` corners each. `ways` is 1 for a surface, and 2 for one that both sides show */
static void add_tube(Mesh *m, const int *corner, int rings, int sides, int ways, int flags, int entries)
{
    int i, k;

    for (i = 0; i < (rings - 1) * sides; i++)
    {
        int next = i / sides * sides + (i + 1) % sides, a = corner[i], b = corner[next], c = corner[next + sides], z = corner[i + sides];
        const int half[4][3] = { { a, b, c }, { a, c, z }, { a, c, b }, { a, z, c } };

        for (k = 0; k < 2 * ways; k++)
        {
            add_face(m, half[k][0], half[k][1], half[k][2], flags, entries + ((i & 1) * 4 + k) * ENTRY_SIZE);
        }
    }
}

static void colour(int light[6], double r, double g, double b)
{
    const double c[3] = { r, g, b };
    int k;

    for (k = 0; k < 3; k++)
    {
        light[k] = (int)c[k];
        light[3 + k] = light[k] / 8;
    }
}

/* --- Sunlight --- */

typedef struct
{
    int angle;                  /* degrees round the middle */
    short low[3], high[3];
} Window;

static const Window window[WINDOWS] =
{
    { -45, { 17000, -3448, 5262 }, { 18515, -1811, 7193 } }, { -90, { 14284, -4720, 5341 }, { 15469, -3361, 7282 } },
    { 35, { 17072, 1869, 5339 }, { 18635, 3505, 7271 } }, { 90, { 14274, 3286, 5286 }, { 15466, 4645, 7212 } },
    { 140, { 11152, 1925, 5228 }, { 12360, 3169, 7154 } }, { -145, { 11091, -3162, 5253 }, { 12375, -2006, 7179 } }
};

#define RAY_REACH       2300            /* from the middle to where it falls. Kain's places are between the rays */
#define RAY_SIDES       8
#define RAY_RINGS       5

/* a pane: its middle, the way into the room, the two ways along it (level, and up), and half its size */
typedef struct
{
    double mid[3], in[3], along[2][3], half[2];
} Pane;

static int is_glass(Drm *d, long face)
{
    static const short clut[] = { 16168, 16355, 16290, 16375, 16373, 16374, 16368, 16369, 16370, 16255, 16291, 16292 };
    int entry = g16(d, face + F_ENTRY) & 0xFFFF, i;

    for (i = 0; (i < COUNT(clut)) && is_drawn(d, face); i++)
    {
        if (g16(d, ptr(d, T(d) + T_TEXSTART) + entry + TEX_CLUT) == clut[i])
        {
            return 1;
        }
    }

    return 0;
}

/* the pane of a window, whose glass is the group `id` */
static void measure(Drm *d, int id, Pane *p)
{
    double low[2] = { 1e9, 1e9 }, high[2] = { -1e9, -1e9 }, length;
    long leaf = ptr(d, find_tree(d, id) + TREE_LEAVES), faces = ptr(d, leaf + LEAF_FACES);
    int corners = g16(d, leaf + LEAF_COUNT) * 3, at[3][3], i, k, j;

    memset(p, 0, sizeof(*p));

    /* a pane is not quite flat. Its first face gives the direction */
    for (i = corners - 1; i >= 0; i--)
    {
        face_corner(d, faces + i / 3 * FACE_SIZE, i % 3, at[i % 3]);

        for (k = 0; k < 3; k++)
        {
            p->mid[k] += at[i % 3][k] / (double)corners;
        }
    }

    corners_normal(at, p->in);
    length = sqrt(p->in[0] * p->in[0] + p->in[1] * p->in[1] + p->in[2] * p->in[2]);
    length = (p->in[0] * (MIDDLE - at[0][0]) - p->in[1] * at[0][1] < 0) ? -length : length;

    for (k = 0; k < 3; k++)
    {
        p->in[k] /= length;
    }

    length = hypot(p->in[0], p->in[1]);
    p->along[0][0] = -p->in[1] / length;
    p->along[0][1] = p->in[0] / length;
    p->along[1][0] = -p->along[0][1] * p->in[2];
    p->along[1][1] = p->along[0][0] * p->in[2];
    p->along[1][2] = length;

    for (i = 0; i < corners; i++)
    {
        face_corner(d, faces + i / 3 * FACE_SIZE, i % 3, at[0]);

        for (j = 0; j < 2; j++)
        {
            double far = 0;

            for (k = 0; k < 3; k++)
            {
                far += (at[0][k] - p->mid[k]) * p->along[j][k];
            }

            low[j] = MIN(low[j], far);
            high[j] = MAX(high[j], far);
        }
    }

    for (j = 0; j < 2; j++)
    {
        p->half[j] = (high[j] - low[j]) / 2;

        for (k = 0; k < 3; k++)
        {
            p->mid[k] += p->along[j][k] * (high[j] + low[j]) / 2;
        }
    }
}

/* A place of the opening: `in` before the glass, and `x` and `y` half sizes from the middle */
static void at_pane(const Pane *p, double in, double x, double y, double out[3])
{
    int k;

    for (k = 0; k < 3; k++)
    {
        out[k] = p->mid[k] + p->in[k] * in + p->along[0][k] * p->half[0] * x + p->along[1][k] * p->half[1] * y;
    }
}

/* the ray of a window, from the floor up. Rahab's have a picture that looks the same */
static void add_ray(Mesh *m, const Window *w, const Pane *p, int entries)
{
    /* The opening is a rectangle. The light starts softly there, else its upper edge would show on the wall */
    static const double x[RAY_SIDES] = { 1, 1, 0, -1, -1, -1, 0, 1 }, y[RAY_SIDES] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    static const double strength[RAY_RINGS] = { .5, .75, 1, .6, .25 };
    static const double sky[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
    double wide = MAX(p->half[0] * .72, 300), flat = hypot(p->in[0], p->in[1]), way = w->angle * M_PI / 180, top[3];
    int corner[RAY_RINGS * RAY_SIDES], light[6], at[3], i, k;

    for (i = 0; i < RAY_RINGS * RAY_SIDES; i++)
    {
        int s = i % RAY_SIDES, r = i / RAY_SIDES;
        double up = r / (RAY_RINGS - 1.0);
        const double foot[3] =
        {
            MIDDLE + RAY_REACH * cos(way) + p->along[0][0] * wide * x[s] + p->in[0] / flat * 480 * y[s],
            RAY_REACH * sin(way) + p->along[0][1] * wide * x[s] + p->in[1] / flat * 480 * y[s], GROUND - 20
        };

        at_pane(p, 40, x[s] * .9, y[s] * .9, top);
        colour(light, 130 * strength[r], 122 * strength[r], 88 * strength[r]);

        for (k = 0; k < 3; k++)
        {
            at[k] = stage_round(foot[k] * (1 - up) + top[k] * up);
        }

        corner[i] = add_corner(m, at, light, CLEAR_FACE);
    }

    add_tube(m, corner, RAY_RINGS, RAY_SIDES, 2, 0, entries);

    /* The sky: behind the pane is nothing, and a hole would show the empty background. This face comes with the ray, as
     * the game would draw one behind the pane over it. */
    for (i = 0; i < 4; i++)
    {
        at_pane(p, -60, sky[i][0] * 1.06, sky[i][1] * ((i < 2) ? 1.06 : 1.25), top);
        colour(light, (i < 2) ? 116 : 88, (i < 2) ? 114 : 104, (i < 2) ? 100 : 122);

        for (k = 0; k < 3; k++)
        {
            at[k] = stage_round(top[k]);
        }

        corner[i] = add_corner(m, at, light, SOLID_FACE);
    }

    add_face(m, corner[0], corner[1], corner[2], 0, entries + TILE_ENTRIES * ENTRY_SIZE);
    add_face(m, corner[0], corner[2], corner[3], 0, entries + (TILE_ENTRIES + 1) * ENTRY_SIZE);
}

/* --- Water: the fountain --- */

#define CAVE_X          5131            /* the middle of the pool in mrlock8 */
#define CAVE_Y          (-5920)
#define CAVE_Z          1935
#define POOL_EDGE       160             /* so high over the pool's zero is its edge, which is level with our floor */
#define POOL_WATER      84              /* our water. The step inside is at 58, and the nozzle's top at 78 */
#define POOL_CORNERS    24
#define POOL_REACH      840             /* from the middle to the edge's corners */

static const int from_cave[3] = { MIDDLE - CAVE_X, -CAVE_Y, GROUND - POOL_EDGE - CAVE_Z };

static double from_middle(const int at[3], int x, int y)
{
    return hypot(at[0] - x, at[1] - y);
}

/* the star in the floor, its dish and the slope round it */
static const short dish_low[3] = { MIDDLE - 960, -960, 3000 }, dish_high[3] = { MIDDLE + 960, 960, 3300 };

static int in_dish(Drm *d, long face)
{
    int at[3], k, in = is_drawn(d, face);

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);
        in = in && (from_middle(at, MIDDLE, 0) <= 960);
    }

    return in;
}

static int is_pool(Drm *cave, long face)
{
    int at[3], k, in = is_drawn(cave, face);

    for (k = 0; k < 3; k++)
    {
        face_corner(cave, face, k, at);
        in = in && (from_middle(at, CAVE_X, CAVE_Y) < 900) && (at[2] < 2300);
    }

    return in;
}

/* The slope round the dish comes back level, as the floor between the old one and the pool's edge. That edge has
 * 24 sides, and a corner of the slope goes to it along its own way from the middle. */
static int add_ring(Drm *d, Mesh *m)
{
    const double side = 2 * M_PI / POOL_CORNERS;
    int added = 0;
    long i;

    for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int at[3][3], light[6], corner[3], k, level = 0;

        if (!face_in_box(d, face, dish_low, dish_high) || !in_dish(d, face))
        {
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            face_corner(d, face, k, at[k]);
            level += (at[k][2] == GROUND);
        }

        if ((level == 0) || (level == 3))
        {
            continue;       /* only the slope reaches from the floor down */
        }

        for (k = 0; k < 3; k++)
        {
            if (from_middle(at[k], MIDDLE, 0) < 900)
            {
                double way = atan2(at[k][1], at[k][0] - MIDDLE), off = way - floor(way / side) * side - side / 2;
                double reach = POOL_REACH * cos(side / 2) / cos(off);

                at[k][0] = MIDDLE + stage_round(reach * cos(way));
                at[k][1] = stage_round(reach * sin(way));
            }

            at[k][2] = GROUND;
            get_light(d, g16(d, face + k * 2) & 0xFFFF, light);
            corner[k] = add_corner(m, at[k], light, SOLID_FACE);
        }

        add_face(m, corner[0], corner[1], corner[2], 0, g16(d, face + F_ENTRY) & 0xFFFF);
        added++;
    }

    return added;
}

/* The surface of the water, up to the pool's wall. The game marks a face with 8 as water. 1, or 0 for another pool */
static int add_water(Mesh *m, Drm *cave, int entries)
{
    double wall[POOL_CORNERS][2];
    int corner[2 * POOL_CORNERS], light[2][6], count = 0, i, j;
    long v;

    for (v = 0; v < g32(cave, T(cave) + T_NUMVERTICES); v++)
    {
        long at = ptr(cave, T(cave) + T_VERTICES) + v * VERTEX_SIZE;
        double x = g16(cave, at) - CAVE_X, y = g16(cave, at + 2) - CAVE_Y;

        if ((g16(cave, at + 4) - CAVE_Z != POOL_EDGE) || (hypot(x, y) > 700))
        {
            continue;
        }

        for (i = 0; (i < count) && (hypot(wall[i][0] - x, wall[i][1] - y) >= 20); i++)
        {
        }

        if (i < count)
        {
            continue;
        }

        if (count == POOL_CORNERS)
        {
            return 0;
        }

        /* round the middle, clockwise */
        for (j = count++; (j > 0) && (atan2(wall[j - 1][1], wall[j - 1][0]) < atan2(y, x)); j--)
        {
            memcpy(wall[j], wall[j - 1], sizeof(wall[j]));
        }

        wall[j][0] = x;
        wall[j][1] = y;
    }

    if (count != POOL_CORNERS)
    {
        return 0;
    }

    colour(light[0], 70, 150, 215);
    colour(light[1], 90, 190, 255);

    for (i = 0; i < 2 * POOL_CORNERS; i++)
    {
        const double *w = wall[i % POOL_CORNERS], far = (i < POOL_CORNERS) ? .08 : 1;
        const int at[3] = { stage_round(MIDDLE + w[0] * far), stage_round(w[1] * far), GROUND - POOL_EDGE + POOL_WATER };

        corner[i] = add_corner(m, at, light[i / POOL_CORNERS], CLEAR_FACE);
    }

    add_tube(m, corner, 2, POOL_CORNERS, 1, 8, entries);

    return 1;
}

/* --- all terrain --- */

static const short bell_box[2][2][3] = { { { 10660, 1150, 3390 }, { 10870, 1350, 3740 } }, { { 10660, -1350, 3390 }, { 10870, -1150, 3740 } } };

/* 1, or 0 for a room that is not as expected. `pane` gets the windows */
static int change_terrain(Drm *d, Drm *cave, Pane pane[WINDOWS], Mesh *m)
{
    static const unsigned char half[2][3][2] = { { { 0, 63 }, { 63, 63 }, { 63, 0 } }, { { 0, 63 }, { 63, 0 }, { 0, 0 } } };
    unsigned char e[2 * TILE_ENTRIES + 2][ENTRY_SIZE];
    int entries, i, ok = (g32(d, T(d) + T_NUMTREES) == GLASS);
    long first, last;

    for (i = 0; (i < WINDOWS) && ok; i++)
    {
        ok = (faces_to_group(d, GLASS + i, window[i].low, window[i].high, is_glass, 0) >= 6);
        measure(d, GLASS + i, &pane[i]);
    }

    for (i = 0; (i < 2) && ok; i++)
    {
        ok = (faces_to_group(d, BELLS + i, bell_box[i][0], bell_box[i][1], NULL, 0) > 0);
    }

    m->first = g32(d, T(d) + T_NUMVERTICES);
    put_tiles(e, &light_here, 3, 0x40);
    put_entry(e[TILE_ENTRIES], &light_here, half[0], 0, 0);
    put_entry(e[TILE_ENTRIES + 1], &light_here, half[1], 0, 0);
    put_tiles(e + TILE_ENTRIES + 2, &water_here, 0, 0x40);
    entries = add_entries(d, (const unsigned char (*)[ENTRY_SIZE])e, COUNT(e));
    ok = ok && add_water(m, cave, entries + (TILE_ENTRIES + 2) * ENTRY_SIZE);
    end_group(m, 0);

    for (i = 0; (i < WINDOWS) && ok; i++)
    {
        add_ray(m, &window[i], &pane[i], entries);
        end_group(m, 0x43);             /* light that is not drawn yet, and never solid */
    }

    ok = ok && (add_ring(d, m) > 0);
    end_group(m, 0);

    ok = ok && add_mesh(d, m);
    first = g32(d, T(d) + T_NUMFACES);

    /* the pool and its nozzle are two groups of the cave */
    if (!ok || !take_some(d, POOL, cave, 0, from_cave, is_pool) || !take_some(d, POOL, cave, 2, from_cave, is_pool))
    {
        return 0;
    }

    /* The cave's flags name the second half of a tile. Here each half is a face of its own */
    for (last = g32(d, T(d) + T_NUMFACES); first < last; first++)
    {
        p16(d, ptr(d, T(d) + T_FACES) + first * FACE_SIZE + F_FLAGS, 0);
    }

    drop_some(d, dish_low, dish_high, in_dish);

    /* The game takes the height of the water's faces as that of the whole room (STREAM.c). The tip of his blade dips under
     * the floor, and would be in water everywhere */
    p32(d, L_WATER, NO_WATER);

    return 1;
}

/* --- the door --- */

/* The passage is 1,280 wide and 1,602 high, from x 8,920 to 9,615. The leaves are as wide, and lower */
#define HALF            640
#define DOOR_FRONT      9420
#define DOOR_BACK       (DOOR_FRONT - REAVER_DOOR_THICK)
#define DOOR_TOP        (GROUND + REAVER_DOOR_HIGH)
#define PASSAGE_TOP     4801
#define WALL_STONE      160, 126, 63    /* a picture of the arena's own walls, and its lines */
#define LEAVES_FARTHER  12      /* TFace.sortPush: the open leaves are drawn before the walls beside them */

const ReaverDoor kain3_door =
{
    .foot = { DOOR_FRONT, 0, GROUND }, .turned = 1, .width = HALF, .group = LEAVES, .slams = 1, .id = KAIN3_DOOR, .event = KAIN3_FIGHT, .open = 4
};

/* The game sorts a face by its farthest corner. So a wall or a floor from one side of the door to the other would change
 * places with the leaves. This divides them at both faces of the leaves. 1, or 0. */
static int divide_passage(Drm *d, Drm *scratch)
{
    static const short low[3] = { 8919, -HALF - 1, GROUND - 1 }, high[3] = { 9745, HALF + 1, PASSAGE_TOP + 1 };
    static const short at[2] = { DOOR_FRONT, DOOR_BACK };
    int i;

    for (i = 0; i < 2; i++)
    {
        const short line[2][2] = { { at[i], -HALF }, { at[i], HALF } };

        if (!cut_tiles(d, scratch, low, high, line[0], line[1]))
        {
            return 0;
        }
    }

    return 1;
}

/* the stone over the door. 1, or 0 */
static int add_lintel(Drm *d)
{
    static const short corner[][3] =
    {
        { 9615, -HALF, GROUND },        /* a corner of the room */
        { DOOR_FRONT, -HALF, DOOR_TOP }, { DOOR_FRONT, 0, DOOR_TOP }, { DOOR_FRONT, HALF, DOOR_TOP },
        { DOOR_FRONT, HALF, PASSAGE_TOP }, { DOOR_FRONT, 0, PASSAGE_TOP }, { DOOR_FRONT, -HALF, PASSAGE_TOP },
        { DOOR_BACK, -HALF, DOOR_TOP }, { DOOR_BACK, 0, DOOR_TOP }, { DOOR_BACK, HALF, DOOR_TOP },
        { DOOR_BACK, HALF, PASSAGE_TOP }, { DOOR_BACK, 0, PASSAGE_TOP }, { DOOR_BACK, -HALF, PASSAGE_TOP }
    };
    /* its front, its back, and its lower side */
    static const Quad quad[] =
    {
        { { 1, 2, 5, 6 }, WALL_STONE }, { { 2, 3, 4, 5 }, WALL_STONE }, { { 8, 7, 12, 11 }, WALL_STONE }, { { 9, 8, 11, 10 }, WALL_STONE },
        { { 7, 8, 2, 1 }, WALL_STONE }, { { 8, 9, 3, 2 }, WALL_STONE }
    };
    long faces = g32(d, T(d) + T_NUMFACES), corners = g32(d, T(d) + T_NUMVERTICES);

    if (!add_quads(d, corner, COUNT(corner), quad, COUNT(quad)))
    {
        return 0;
    }

    light_new(d, corners, faces);

    return 1;
}

/* pillars2 gives its sounds, and then its lists hold the pieces of the walls. 1, or 0 */
static int add_door(Stage *s, const Kain3Sources *from)
{
    static const short middle[3] = { DOOR_FRONT, 0, GROUND + 600 };
    Drm *d = s->d;

    if (!reaver_door_sounds(d, from->cathedral, &kain3_door, from->bank, from->cathedralSounds) ||
        !add_sounds(d, KAIN3_SLAM, middle, from->pillars2, SLAM_SOUNDS, from->bank, from->pillars2Sounds) || !add_lintel(d) || !divide_passage(d, from->pillars2) ||
        !reaver_door_hang(d, from->cathedral, &kain3_door, LEAVES_FARTHER))
    {
        return 0;
    }

    reaver_door_objects(s, from->cathedral, &kain3_door);

    return 1;
}

/* --- objects and scripts --- */

#define GLASS_SOUNDS    4751            /* aluka6's sound marker of a window */

static void add_objects(Stage *s, const Pane pane[WINDOWS], const Kain3Sources *from)
{
    static const struct { short at[3], turn; } stone[KAIN3_STONES] =
    {
        { { 14720, 3650, GROUND + 80 }, 0 }, { { 13900, -3700, GROUND + 80 }, 700 }, { { 15600, -3650, GROUND + 80 }, 1500 }
    };
    static const short bell[2][3] = { { 10765, 1270, 3560 }, { 10765, -1270, 3560 } };
    static const short health[3] = { 10600, 0, GROUND }, wraith[2][3] = { { 17600, -2900, GROUND }, { 11800, 2900, GROUND } };
    static const char *const name[] = { "walfire", "msound", "boldasc", "expldc", "ftain", "mealthr", "portal", "vwraith" };
    Drm *d = s->d;
    short at[3];
    long it;
    int i, k;

    for (i = 0; i < COUNT(name); i++)
    {
        add_object_name(d, name[i]);
    }

    /* the cathedral's flame looks like the bowls' own one */
    for (i = 0; i < 2; i++)
    {
        it = find_intro(d, "flameb", i);
        intro_place(d, it, at);

        if ((it == 0) || !copy_object(d, it, from->fire, "walfire", 1, at))
        {
            d->bad = 1;
            return;
        }

        p32(d, it + I_NUMBER, i + 1);
        p32(d, it + I_ID, KAIN3_FIRE + i);
    }

    for (i = 0; i < 2; i++)
    {
        stage_take(s, from->sound, "msound", 0, KAIN3_BELL + i, i + 1, bell[i], 0);
        stage_take(s, from->chrono, "vwraith", i + 1, KAIN3_WRAITH + i, i + 1, wraith[i], 0);
    }

    for (i = 0; i < KAIN3_STONES; i++)
    {
        stage_take(s, from->stone, "boldasc", 1, KAIN3_STONE + i, i + 1, stone[i].at, stone[i].turn);
    }

    for (i = 0; i < WINDOWS; i++)
    {
        for (k = 0; k < 3; k++)
        {
            at[k] = (short)(pane[i].mid[k] + pane[i].in[k] * 20);
        }

        stage_take(s, from->windows, "expldc", 1, KAIN3_SHARDS + i, i + 1, at, (window[i].angle - 90) * 4096 / 360);

        if (!add_sounds(d, KAIN3_CRASH + i, at, from->windows, GLASS_SOUNDS, from->bank, from->windowSounds))
        {
            d->bad = 1;
        }
    }

    stage_take(s, from->chrono, "mealthr", 1, KAIN3_HEALTH, 1, health, 0);
    stage_take(s, from->chrono, "portal", 1, KAIN3_PORTAL, 1, health, 0);

    intro_place(from->fountain, find_intro(from->fountain, "ftain", 1), at);

    for (k = 0; k < 3; k++)
    {
        at[k] = (short)(at[k] + from_cave[k]);
    }

    stage_take(s, from->fountain, "ftain", 1, KAIN3_JETS, 1, at, 0);
}

#define WINDOW_STATE    VARIABLE(EVENT_NO(KAIN3_WINDOWS), 0)   /* 0: the panes have to come back */

/* The shards of a window fly as those of the first one in Rahab's hall (aluka6 event 1). There a pane is an object */
static void break_window(Stage *s, Drm *hall, int i)
{
    const Part part[] =
    {
        { EVENT_ID_INSTANCE, "expldc", 1, (short)(KAIN3_SHARDS + i), 0 }, { EVENT_ID_INSTANCE, NULL, GLASS_SOUNDS, (short)(KAIN3_CRASH + i), 0 }
    };
    const short no_pane[] = { OBJ(GROUP_NO(GLASS + i)), ATTR(ATTR_HIDE), NUM(1), SET }, ray[] = { OBJ(GROUP_NO(RAYS + i)), ATTR(ATTR_NODRAW), NUM(0), SET };
    static const short fly[] = { TIMER(15) };
    const Piece piece[] =
    {
        { OWN(no_pane), 4, ATTR_UNHIDE, 5, ATTR_DESTROY }, { OWN(ray), 7, ATTR_SOUND, 9, ATTR_SOUND }, { OWN(fly), 12, ATTR_HIDE, 12, ATTR_HIDE }
    };

    stage_pieces(s, hall, 1, 10, part, COUNT(part), piece, COUNT(piece));
}

/* A new start of the fight has whole windows and no rays. A hit breaks one */
static void add_scripts(Stage *s, Drm *hall)
{
    int i;

    stage_event(s, KAIN3_WINDOWS);
    WORDS(s, BECOMES(WINDOW_STATE, 0));
    ACTION_IF(s, ROOM_LOADED);
    WORDS(s, BECOMES(WINDOW_STATE, 1));

    for (i = 0; i < WINDOWS; i++)
    {
        WORDS(s, OBJ(GROUP_NO(GLASS + i)), ATTR(ATTR_UNHIDE), NUM(1), SET, OBJ(GROUP_NO(RAYS + i)), ATTR(ATTR_NODRAW), NUM(1), SET,
            OBJ(KAIN3_SHARDS + i), ATTR(ATTR_DESTROY), NUM(0), SET, OBJ(KAIN3_SHARDS + i), ATTR(ATTR_INTRO), NUM(1), SET, GONE(KAIN3_SHARDS + i));
    }

    ACTION_IF(s, IS(WINDOW_STATE, 0));

    for (i = 0; i < 2 * WINDOWS; i++)
    {
        break_window(s, hall, i / 2);
        ACTION_IF(s, OBJ(GROUP_NO(GLASS + i / 2)), ATTR((i & 1) ? ATTR_ATTACKED : ATTR_FORCED), NUM(1), AND);
    }
}

int kain3_arena(Stage *s, const Kain3Sources *from)
{
    Mesh *m = (Mesh *)calloc(1, sizeof(*m));
    Pane pane[WINDOWS];
    int made = (m != NULL) && bank_seed(from->bank, from->windowSounds) && change_terrain(s->d, from->fountain, pane, m);

    free(m);

    if (!made)
    {
        return 0;
    }

    add_objects(s, pane, from);
    add_scripts(s, from->windows);

    return add_door(s, from) && !s->d->bad;
}
