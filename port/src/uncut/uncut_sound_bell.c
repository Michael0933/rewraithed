/*
 * -uncut: the bell of the Sound Forge. In the February 16 prototype it hangs at the end of
 * the hall (cathy44). It hangs from a ring on six legs, over a bowl on a step. April's hall
 * is empty there. This file puts the bell into April's hall:
 *
 *  - The shape and its shading are February's. That room shows one plain colour, so the
 *    pictures are April's stone, and on the bell the bronze of the Cathedral's other bells.
 *  - It has the light of the hall round it, in both realms.
 *  - April's hall has niches where four of the legs end. Those legs go on to the back of them.
 *  - The hall's floor ends at the step, and the step's top ends at the bowl. Raziel can walk
 *    up to the bell.
 *
 * Called from uncut_sound_forge.c, which has the pictures.
 */
#define _USE_MATH_DEFINES       /* M_PI, with Visual Studio */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_routes.h"

#define FLOOR           10955   /* April's. February's is up to 6 higher */
#define FOOT            (FLOOR + 10)
#define WALL            1250    /* a corner this far from the axis is at the end of a leg */

#define away_from_axis(x, y)    hypot((x) - BELL_X, (y) - BELL_Y)

/* --- its parts, and what they show --- */

/* A part's faces have all corners in its box. The picture lies round the axis, `turns` times
 * on each half, and turns round each time, so no line shows. A part without `turns` is a leg. */
typedef struct
{
    short low, high;            /* the height */
    short near, far;            /* the distance from the axis */
    short picture;              /* BELL_* */
    short turns;
    short flat;                 /* 1: the picture's rows go outwards. 0: upwards */
    short first, last;          /* its rows at `near` and `far`, or at `low` and `high` */
} BellPart;

static const BellPart parts[] =
{
    { 11220, 11443, 0, 80, BELL_BAND, 1, 0, 63, 8 }, { 11443, 12010, 60, 140, BELL_BRONZE, 1, 0, 63, 0 },
    { 11222, 11222, 0, 300, BELL_SLAB, 3, 1, 0, 63 }, { 11111, 11296, 290, 315, BELL_STONE, 3, 0, 30, 4 },      /* the bowl, inside */
    { 11211, 11296, 300, 530, BELL_STONE, 3, 1, 4, 34 }, { 11111, 11211, 500, 530, BELL_MOULDING, 3, 0, 22, 0 },
    { 11117, 11117, 0, 760, BELL_STONE, 7, 1, 0, 63 }, { 11037, 11117, 590, 760, BELL_MOULDING, 7, 0, 20, 0 },  /* the step */
    { 10950, 11037, 600, 880, BELL_STONE, 7, 0, 22, 6 },
    { 12131, 12131, 180, 380, BELL_STONE, 2, 1, 8, 34 }, { 11940, 12131, 310, 380, BELL_STONE, 2, 0, 58, 34 },  /* the ring */
    { 11980, 12131, 130, 195, BELL_STONE, 2, 0, 54, 34 }, { 11940, 12060, 130, 380, BELL_STONE, 2, 1, 2, 34 },
    { 10950, 12131, 310, 1290, BELL_STONE, 0, 0, 0, 0 }
};

/* the part of a face, or -1 for one of the hall */
static int part_of(Drm *d, long face)
{
    int low = 0x7FFF, high = -0x7FFF, near = 0x7FFF, far = 0, i, k;

    for (k = 0; k < 3; k++)
    {
        int at[3], r;

        face_corner(d, face, k, at);
        r = (int)away_from_axis(at[0], at[1]);
        low = MIN(low, at[2]);
        high = MAX(high, at[2]);
        near = MIN(near, r);
        far = MAX(far, r);
    }

    for (i = 0; (i < COUNT(parts)) && (high > FOOT) && (near < WALL); i++)
    {
        if ((low >= parts[i].low) && (high <= parts[i].high) && (near >= parts[i].near) && (far <= parts[i].far))
        {
            return i;
        }
    }

    return -1;
}

/* the column and the row of the picture at a corner of a part that goes round the axis */
static void lay_round(const BellPart *p, const int at[3], double uv[2])
{
    double r = away_from_axis(at[0], at[1]), turn = fabs(atan2(at[1] - BELL_Y, at[0] - BELL_X)) / M_PI * p->turns;
    double part = p->flat ? (r - p->near) / (p->far - p->near) : (double)(at[2] - p->low) / (p->high - p->low);

    turn = fmod(turn, 2);
    uv[0] = (r < 20) ? 31.5 : 63 * ((turn > 1) ? 2 - turn : turn);
    uv[1] = p->first + (p->last - p->first) * part;
}

/* The legs bend one time, and the picture turns round there. Their sides show it from the
 * upper edge down, and the rest from side to side. */
#define KNEE            600
#define LEG_TEXELS      0.1     /* for each unit across the leg */

/* the highest corner of the leg over this one */
static int leg_top(Drm *d, const char *part, const int at[3])
{
    long corner = ptr(d, T(d) + T_VERTICES), v;
    int top = at[2];

    for (v = 0; v < g32(d, T(d) + T_NUMVERTICES); v++, corner += VERTEX_SIZE)
    {
        if ((part[v] == COUNT(parts)) && (hypot(g16(d, corner) - at[0], g16(d, corner + 2) - at[1]) < 100))
        {
            top = MAX(top, g16(d, corner + 4));
        }
    }

    return top;
}

static void lay_along(Drm *d, const char *part, long face, const int at[3], double uv[2])
{
    int c[3][3], k;
    double x = 0, y = 0, way, n[3], r = away_from_axis(at[0], at[1]);

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, c[k]);
        x += c[k][0] - BELL_X;
        y += c[k][1] - BELL_Y;
    }

    way = (rint((atan2(y, x) * 180 / M_PI - 31) / 23.2) * 23.2 + 31) * M_PI / 180;      /* the legs are 23.2 degrees apart */
    corners_normal(c, n);

    if (fabs(n[1] * cos(way) - n[0] * sin(way)) > 0.5 * hypot(hypot(n[0], n[1]), n[2]))      /* it looks to the side */
    {
        uv[0] = (leg_top(d, part, at) - at[2]) * LEG_TEXELS;
    }
    else
    {
        uv[0] = 32 + ((at[1] - BELL_Y) * cos(way) - (at[0] - BELL_X) * sin(way)) * LEG_TEXELS;
    }

    uv[1] = ((r > KNEE) && (r < WALL)) ? 63 : 0;
}

/* the face shows its part's picture, by a texture entry of its own */
static void show_picture(Drm *d, const char *part, long face, const BellPart *p, long entry, const ImageMove *picture)
{
    int k, at[3];
    double uv[2];

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);

        if (p->turns != 0)
        {
            lay_round(p, at, uv);
        }
        else
        {
            lay_along(d, part, face, at, uv);
        }

        /* the stone's pictures have 63 lines at their new place */
        d->body[entry + k * 4] = (unsigned char)((picture->toX & 63) * 4 + rint(fmax(0, fmin(63, uv[0]))));
        d->body[entry + k * 4 + 1] = (unsigned char)(picture->toY + rint(fmax(0, fmin(62, uv[1]))));
    }

    p16(d, entry + TEX_CLUT, ((picture->toClutX + BLOCK_W) >> 4) | (picture->toClutY << 6));
    p16(d, entry + TEX_PAGE, (picture->toX + BLOCK_W) >> 6);
    p16(d, face + F_ENTRY, (int)(entry - ptr(d, T(d) + T_TEXSTART)));
}

/* Only the bell stays in its room, with its pictures. `part` gets the part of each corner, from 1 on. 1, or 0 for a part that is not there. */
static int keep_bell(Drm *d, char *part, const ImageMove *picture)
{
    long tree = find_tree(d, 0), leaf, entry = ptr(d, T(d) + T_TEXSTART);
    int faces[COUNT(parts)] = { 0 }, all = 1, i, k, p;

    for (leaf = ptr(d, tree + TREE_LEAVES); (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = g16(d, leaf + LEAF_COUNT) - 1; (i >= 0) && !d->bad; i--)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;

            p = part_of(d, face);

            if (p < 0)
            {
                drop_face(d, leaf, i);
                continue;
            }

            faces[p]++;

            for (k = 0; k < 3; k++)
            {
                part[g16(d, face + k * 2) & 0xFFFF] = (char)(p + 1);
            }
        }
    }

    for (leaf = ptr(d, tree + TREE_LEAVES); (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + LEAF_COUNT)) && (entry + ENTRY_SIZE <= ptr(d, T(d) + T_TEXEND)); i++, entry += ENTRY_SIZE)
        {
            long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE;

            p = part_of(d, face);

            if (p < 0)
            {
                return 0;       /* the list of pictures lies over the shape */
            }

            show_picture(d, part, face, &parts[p], entry, &picture[parts[p].picture]);
        }

        all = all && (i == g16(d, leaf + LEAF_COUNT));
    }

    for (i = 0; i < COUNT(parts); i++)
    {
        all = all && (faces[i] > 0);
    }

    return all && !d->bad;
}

/* --- its light --- */

#define BRIGHTEST       0.3     /* of the full light: else the step is white */
#define BRONZE_LIGHT    1.6     /* its picture is darker than the stone */

/* the mean light of the hall's corners. A near one counts more, and an unlit one is the doorway's. */
static void light_there(Drm *hall, const int at[3], double light[6])
{
    long corner = ptr(hall, T(hall) + T_VERTICES), v;
    double all = 0;
    int k;

    memset(light, 0, 6 * sizeof(light[0]));

    for (v = 0; (v < g32(hall, T(hall) + T_NUMVERTICES)) && !hall->bad; v++, corner += VERTEX_SIZE)
    {
        int own[6];
        double far = 100 + hypot(hypot(g16(hall, corner) - at[0], g16(hall, corner + 2) - at[1]), g16(hall, corner + 4) - at[2]);

        get_light(hall, v, own);

        if (own[0] + own[1] + own[2] == 0)
        {
            continue;
        }

        far = 1 / (far * far * far * far);
        all += far;

        for (k = 0; k < 6; k++)
        {
            light[k] += far * own[k];
        }
    }

    for (k = 0; (k < 6) && (all > 0); k++)
    {
        light[k] /= all;
    }
}

/* The hall's light, brighter and darker by February's shading. That room has light in the material realm only. */
static void light_bell(Drm *d, const char *part, Drm *hall)
{
    long count = g32(d, T(d) + T_NUMVERTICES), corners = ptr(d, T(d) + T_VERTICES), v;
    double mean = 0;
    int n = 0, k;

    p32(d, T(d) + T_MORPHCOLOR, append(d, count * 2));
    add_reloc(d, T(d) + T_MORPHCOLOR);

    for (v = 0; v < count * 3; v++)
    {
        mean += (part[v / 3] != 0) ? d->body[corners + v / 3 * VERTEX_SIZE + 8 + v % 3] : 0;
        n += (part[v / 3] != 0);
    }

    mean /= n;

    for (v = 0; (v < count) && !d->bad; v++)
    {
        long corner = corners + v * VERTEX_SIZE;
        const int at[3] = { g16(d, corner), g16(d, corner + 2), g16(d, corner + 4) };
        double light[6], shade;
        int own[6];

        if (part[v] == 0)
        {
            continue;
        }

        light_there(hall, at, light);
        shade = 0.3 + 0.7 * fmin(1.5, (d->body[corner + 8] + d->body[corner + 9] + d->body[corner + 10]) / 3 / mean);
        shade *= (parts[part[v] - 1].picture >= BELL_BRONZE) ? BRONZE_LIGHT : 1;

        for (k = 0; k < 6; k++)
        {
            const double *realm = &light[k / 3 * 3];
            double most = fmax(fmax(realm[0], realm[1]), realm[2]) / ((k < 3) ? 255 : 31);

            own[k] = (int)rint(light[k] * shade * ((most > BRIGHTEST) ? BRIGHTEST / most : 1));
        }

        put_light(d, v, own);
    }
}

/* --- its place in the hall --- */

/* Raziel walks up. In a frame he goes up to 128 high, and he slides down from 45 degrees on
 * (PhysicsCheckGravity). February's step is upright and 80 high after a slope, and he would go
 * under it. So the step gets wider at its foot, and the bowl's rim is lower. */
#define STEP_FOOT       11037
#define BOWL_FOOT       11111
#define BOWL_RIM        11211
#define BOWL_FLOOR      11222
#define WIDER           100
#define LOWER           20
#define GAP             8       /* between the bowl's floor and its side, which goes on under it. He falls into it */

/* The slope from the step to the floor goes on under the floor, just as steep */
#define DEEP            10
#define FURTHER         1.027

/* April's hall has a pillar where the two legs in the middle end, and niches for the others.
 * Those go on to the back of the niche, which has its own direction. The angles are from the
 * plane between the legs. */
#define INTO_PILLAR     15
#define INTO_NICHE      330
static const struct { int most; double way, further; } ends[] = { { 20, 0, INTO_PILLAR }, { 45, 23, INTO_NICHE }, { 180, 64, INTO_NICHE } };

/* what stands on a floor: its corners there, in their order round the axis */
typedef struct
{
    short corner[OUTLINE_CORNERS][2];
    double turn[OUTLINE_CORNERS];
    int corners;
} Outline;

static void add_corner(Drm *d, Outline *o, int x, int y)
{
    double turn = atan2(y, x);
    int i;

    for (i = 0; i < o->corners; i++)
    {
        if (fabs(o->turn[i] - turn) < 0.01)
        {
            return;
        }
    }

    if (i == OUTLINE_CORNERS)
    {
        d->bad = 1;
        return;
    }

    for (o->corners++; (i > 0) && (o->turn[i - 1] > turn); i--)
    {
        o->turn[i] = o->turn[i - 1];
        memcpy(o->corner[i], o->corner[i - 1], sizeof(o->corner[0]));
    }

    o->turn[i] = turn;
    o->corner[i][0] = (short)(BELL_X + x * 0.985);      /* where it comes out of the floor */
    o->corner[i][1] = (short)(BELL_Y + y * 0.985);
}

/* The corner goes away from the axis, `times` as far and by `more` */
static void move_out(Drm *d, long corner, double times, double more)
{
    int x = g16(d, corner) - BELL_X, y = g16(d, corner + 2) - BELL_Y;

    times += more / hypot(x, y);
    p16(d, corner, BELL_X + (int)rint(x * times));
    p16(d, corner + 2, BELL_Y + (int)rint(y * times));
}

static void fit_shape(Drm *d, const char *part, Outline *step, Outline *bowl)
{
    long v, corner = ptr(d, T(d) + T_VERTICES);
    int i;

    for (v = 0; v < g32(d, T(d) + T_NUMVERTICES); v++, corner += VERTEX_SIZE)
    {
        int x = g16(d, corner) - BELL_X, y = g16(d, corner + 2) - BELL_Y, z = g16(d, corner + 4);
        double r = hypot(x, y), way = atan2(abs(x), y) * 180 / M_PI;

        if (part[v] == 0)
        {
            continue;
        }

        if (z < FOOT)
        {
            p16(d, corner + 4, FLOOR - DEEP);
        }

        if (r > WALL)
        {
            for (i = 0; way > ends[i].most; i++)
            {
            }

            way = ends[i].way * M_PI / 180;
            p16(d, corner, BELL_X + x + (int)rint(((x < 0) ? -1 : 1) * sin(way) * ends[i].further));
            p16(d, corner + 2, BELL_Y + y + (int)rint(cos(way) * ends[i].further));
        }
        else if (z < FOOT)
        {
            move_out(d, corner, FURTHER, WIDER);
            add_corner(d, step, g16(d, corner) - BELL_X, g16(d, corner + 2) - BELL_Y);
        }
        else if (z == STEP_FOOT)
        {
            move_out(d, corner, 1, WIDER);
        }
        else if (z == BOWL_RIM)
        {
            p16(d, corner + 4, BOWL_RIM - LOWER);
        }
        else if ((z == BOWL_FLOOR) && (r > 200))
        {
            move_out(d, corner, 1, GAP);
        }
        else if ((z == BOWL_FOOT) && (r > 400))     /* the outer one */
        {
            add_corner(d, bowl, x, y);
        }
        else if (z == BOWL_FOOT)
        {
            p16(d, corner + 4, BOWL_FLOOR - 3);
        }
    }
}

/* April's hall has a low half disc in the step's place */
static const short disc_low[3] = { -3760, 29340, FLOOR - 5 }, disc_high[3] = { -2460, 30000, 11040 };

int sound_bell(Drm *forge, Drm *february, const ImageMove *picture)
{
    static const short all[3] = { 0 };
    static const int same[3] = { 0 };
    char *part = (char *)calloc(0x10000, 1);        /* of each corner */
    Outline step = { .corners = 0 }, bowl = { .corners = 0 };
    int done = (part != NULL) && (g32(february, T(february) + T_NUMVERTICES) <= 0x10000) && keep_bell(february, part, picture);

    if (done)
    {
        light_bell(february, part, forge);
        fit_shape(february, part, &step, &bowl);
    }

    free(part);

    return done && !february->bad && take_group(forge, february, 0, all, all, same) && (drop_faces(forge, disc_low, disc_high) > 0) &&
        cut_floor(forge, february, step.corner, step.corners, FLOOR) && cut_floor(forge, february, bowl.corner, bowl.corners, BELL_STEP);
}
