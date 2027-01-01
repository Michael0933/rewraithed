/*
 * -uncut: Raziel gives the Soul Reaver an element from the world. He needs the
 * element's ability, the material realm and a lit blade, which is full health.
 *
 *  - Water:    his hand or the tip of the blade is under water.
 *  - Sunlight: the blade is in a ray of light, but not at night. The third Kain fight has
 *              rays at each hour.
 *  - Stone:    he lifts a boulder. A broken one returns when its room loads again.
 *  - Spirit:   the blade touches a free soul, which flies in (uncut_spirit.c).
 *  - Sound:    the blade or its bolt strikes a bell.
 *
 * The last source replaces each other element, also Fire. Only a new contact counts,
 * so a source that he stays in does not take the element of the next one. The amplified
 * Reaver takes none.
 *
 * Called from SetStates (RAZIEL.c), from SoulReaverCollide and CollideReaverProjectile
 * (REAVER.c), and from INSTANCE_Introduced (INSTANCE.c). All are fixups.
 */
#include "daylight.h"
#include "uncut_reaver.h"
#include "uncut_spirit.h"
#include "Game/DEBUG.h"
#include "Game/INSTANCE.h"
#include "Game/STREAM.h"
#include "Game/RAZIEL/RAZLIB.h"
#include "port_options.h"

#include <math.h>
#include <string.h>

extern GameTracker gameTrackerX;
extern ObjectAccess objectAccess[];

#define BLADE_LENGTH 400    /* where a bolt starts (SoulReaverPost) */
#define SOUL_REACH   200
#define RAY_SIDES    64

#define POINT(p)     ((Point){(p).x, (p).y, (p).z})

typedef struct Point
{
    double x, y, z;
} Point;

static Point minus(Point a, Point b)
{
    return (Point){a.x - b.x, a.y - b.y, a.z - b.z};
}

static Point cross(Point a, Point b)
{
    return (Point){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static double dot(Point a, Point b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static int able(int element)
{
    return (INSTANCE_Query(gameTrackerX.playerInstance, queryRazielAbilities) & REAVER_BIT(element)) != 0;
}

void port_uncut_imbue(int element)
{
    if (port_has_flag("-uncut") && able(element) && !port_uncut_reaver_amplifies() && (debugRazielFlags2 != REAVER_BIT(element)) &&
        (port_uncut_lit_blade() != NULL))
    {
        razReaverImbue(element);
    }
}

/* --- Sunlight --- */

/* Where the line from `from` along `way` meets a face, as a part of `way`. Below 0: it does not */
static double meets(Point from, Point way, const TVertex *vertices, const Face *face)
{
    Point corner = POINT(vertices[face->v0].vertex);
    Point side0 = minus(POINT(vertices[face->v1].vertex), corner);
    Point side1 = minus(POINT(vertices[face->v2].vertex), corner);
    Point start = minus(from, corner);
    Point p = cross(way, side1);
    Point q = cross(start, side0);
    double area = dot(side0, p);
    double u = dot(start, p) / area;
    double v = dot(way, q) / area;
    double part = dot(side1, q) / area;

    /* a line along the face has the area 0, and fails each test */
    return ((u >= 0) && (v >= 0) && (u + v <= 1) && (part <= 1)) ? part : -1;
}

/* How many sides of the ray the line meets. Most sides have two faces, one for each way that they look. */
static int sides(const Terrain *terrain, const BSPTree *ray, Point from, Point to)
{
    double met[RAY_SIDES];
    Point way = minus(to, from);
    double same = 0.01 / sqrt(dot(way, way) + 1);
    const BSPLeaf *leaf;
    int count = 0;
    int i, j;

    from = minus(from, POINT(ray->globalOffset));

    for (leaf = ray->startLeaves; leaf < ray->endLeaves; leaf++)
    {
        for (i = 0; i < leaf->numFaces; i++)
        {
            double part = meets(from, way, terrain->vertexList, &leaf->faceList[i].face);

            for (j = 0; (j < count) && (fabs(met[j] - part) > same); j++)
            {
            }

            if ((part >= 0) && (j == count) && (count < RAY_SIDES))
            {
                met[count++] = part;
            }
        }
    }

    return count;
}

/* A ray is a column with no side where it meets a wall. Thus a point is inside when
 * three of the four ways out meet an odd number of sides. */
static int inside(const Terrain *terrain, const BSPTree *ray, Point p)
{
    static const Point out[4] = {{32000, 487, 0}, {-32000, -311, 0}, {487, 32000, 0}, {300, -32000, 0}};
    int odd = 0;
    int i;

    for (i = 0; i < 4; i++)
    {
        odd += sides(terrain, ray, p, (Point){p.x + out[i].x, p.y + out[i].y, p.z}) & 1;
    }

    return odd >= 3;
}

/* The blade is in a ray of the room, or its tip went through one since the last frame (`last`, or NULL) */
static int in_ray(const Terrain *terrain, Point hand, Point tip, const Point *last)
{
    int i;

    for (i = 0; i < terrain->numBSPTrees; i++)
    {
        const BSPTree *ray = &terrain->BSPTreeArray[i];

        /* the flags of a light group, and of one that is not drawn (StreamRenderLevel) */
        if ((ray->ID >= 0) && ((ray->flags & 0x41) == 0x40) &&
            (sides(terrain, ray, hand, tip) || ((last != NULL) && sides(terrain, ray, *last, tip)) || inside(terrain, ray, tip)))
        {
            return 1;
        }
    }

    return 0;
}

/* --- the other sources --- */

/* The water of ProcessSpecialAbilities, which puts Fire out */
static int in_water(const Instance *player, const Level *level, Point hand, Point tip)
{
    return fmin(hand.z, tip.z) < ((player->waterFace != NULL) ? player->splitPoint.z : level->waterZLevel);
}

static int is_boulder(const char *name)
{
    return strncmp(name, "boldas", 6) == 0;
}

static void touch_souls(Point hand, Point tip)
{
    Point blade = minus(tip, hand);
    Instance *instance;

    for (instance = gameTrackerX.instanceList->first; instance != NULL; instance = instance->next)
    {
        if (instance->object == objectAccess[SOUL_OBJECT].object)
        {
            Point soul = minus(POINT(instance->position), hand);
            double part = fmax(0, fmin(1, dot(soul, blade) / dot(blade, blade)));

            soul = minus(soul, (Point){blade.x * part, blade.y * part, blade.z * part});

            if (dot(soul, soul) < SOUL_REACH * SOUL_REACH)
            {
                port_uncut_spirit_touch(instance);
            }
        }
    }
}

/* Each frame, after ProcessSpecialAbilities */
void port_uncut_imbue_frame(Instance *player)
{
    static unsigned long before;    /* the sources of the last frame */
    static long room;               /* the room of `last`, or 0 */
    static Position origin;         /* and where the room was then: the world moves with him */
    static Point last;              /* the tip */
    const Instance *blade = port_has_flag("-uncut") ? port_uncut_lit_blade() : NULL;
    unsigned long now = 0;
    unsigned long fresh;

    port_uncut_reaver_frame();

    if (blade != NULL)
    {
        const MATRIX *m = blade->matrix;
        const Level *level = STREAM_GetLevelWithID(player->currentStreamUnitID);
        const Position *offset = &level->terrain->BSPTreeArray[0].globalOffset;
        int same = (room == player->currentStreamUnitID) && (memcmp(&origin, offset, sizeof(origin)) == 0);
        Point hand = {m->t[0], m->t[1], m->t[2]};
        Point tip = {hand.x + m->m[0][2] * BLADE_LENGTH / 4096.0, hand.y + m->m[1][2] * BLADE_LENGTH / 4096.0,
                     hand.z + m->m[2][2] * BLADE_LENGTH / 4096.0};
        const Instance *held = razGetHeldItem();

        if (in_water(player, level, hand, tip))
        {
            now |= REAVER_BIT(REAVER_WATER);
        }

        if (able(REAVER_SUNLIGHT) && (port_daylight_sun() || port_daylight_always(level)) && in_ray(level->terrain, hand, tip, same ? &last : NULL))
        {
            now |= REAVER_BIT(REAVER_SUNLIGHT);
        }

        last = tip;
        origin = *offset;

        if ((held != NULL) && is_boulder(held->object->name))
        {
            now |= REAVER_BIT(REAVER_STONE);
        }

        /* a soul that the amplified Reaver does not take still heals him */
        if (able(REAVER_SPIRIT) && !port_uncut_reaver_amplifies() && (debugRazielFlags2 != REAVER_BIT(REAVER_SPIRIT)))
        {
            touch_souls(hand, tip);
        }
    }

    room = (blade != NULL) ? player->currentStreamUnitID : 0;
    fresh = now & ~before;
    before = now;

    if (fresh != 0)
    {
        port_uncut_imbue((fresh & REAVER_BIT(REAVER_STONE)) ? REAVER_STONE :
                         (fresh & REAVER_BIT(REAVER_SUNLIGHT)) ? REAVER_SUNLIGHT : REAVER_WATER);
    }
}

/* The blade or its bolt struck `target` */
void port_uncut_imbue_strike(Instance *target)
{
    if (strncmp(target->object->name, "bellsc", 6) == 0)
    {
        port_uncut_imbue(REAVER_SOUND);
    }
}

/* A throw breaks a boulder for good, and the save keeps that mark. A game without -uncut
 * does not make it again. But when a boulder returned and Raziel moved it, the save has
 * its new place, and each game shows it. */
int port_uncut_boulder_returns(const Intro *intro)
{
    return is_boulder(intro->name) && port_has_flag("-uncut");
}
