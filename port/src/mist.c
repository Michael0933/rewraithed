/*
 * Drifting mist in the distance, for the levels of a mod. The game draws nothing
 * farther than its ordering table reaches (MAX_DEPTH), and its fog colours what is
 * there but not the sky behind it: the mist hides where the world ends.
 *
 * The mod's mod.ini has a line such as
 *
 *   mist=dust
 *
 * for the units dust1, dust2... It has the colour of the unit's fog in each realm.
 *
 * The puffs are on a grid that the wind moves, each at a place of its own in its
 * square, and face the camera. There are none near it. Their texture is one of the
 * port's own (PsyX_PortSetExtTexture), see-through by its alpha, which a CLUT other
 * than 0 asks for. It has each shape in several strengths, as a polygon has no alpha.
 */
#include "common.h"
#include "port/pgxp.h"
#include "Game/CAMERA.h"
#include "Game/STREAM.h"

#include <math.h>
#include <stdlib.h>

extern GameTracker gameTrackerX;

/* port/psycross/psyx_port.cpp */
void PsyX_PortSetExtTexture(int slot, const unsigned char *rgba, int width, int height);

int port_mist_here(void);       /* skybox.c */

#define SLOT            25      /* before the sky's */
#define TEXTURE_SIZE    256
#define PUFF_SIZE       64      /* in the texture: 4 x 4 of them */
#define SHAPES          2
#define STRENGTHS       8
#define STRONGEST       120     /* alpha in the middle of the strongest, of 255 */

#define SQUARE          2048    /* of the grid */
#define SQUARES         6       /* from the camera, each way */
#define RADIUS          1500    /* and up to half as much more */
#define NEAR_NONE       4500    /* depth where they start to show */
#define NEAR_FULL       8000
#define FAR_FULL        11400
#define FAR_NONE        12200   /* the ordering table ends at 12288 */
#define WIND_X          110     /* units a second */
#define WIND_Y          45
#define SPARE_PRIMS     1024    /* words of the polygon pool left for what comes later */

static unsigned int scramble(int x, int y)
{
    unsigned int h = ((unsigned int)x * 374761393u) + ((unsigned int)y * 668265263u);

    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

/* smooth noise, 0 to 1 */
static float noise(float x, float y, int seed)
{
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;
    float corner[4];
    int i;

    for (i = 0; i < 4; i++)
    {
        corner[i] = (scramble(ix + (i & 1) + (seed * 57), iy + (i >> 1)) & 255) / 255.0f;
    }

    fx = fx * fx * (3.0f - (2.0f * fx));
    fy = fy * fy * (3.0f - (2.0f * fy));

    return ((corner[0] + ((corner[1] - corner[0]) * fx)) * (1.0f - fy)) + ((corner[2] + ((corner[3] - corner[2]) * fx)) * fy);
}

static int make_texture(void)
{
    unsigned char *rgba = (unsigned char *)malloc(TEXTURE_SIZE * TEXTURE_SIZE * 4);
    int x, y;

    if (rgba == NULL)
    {
        return 0;
    }

    for (y = 0; y < TEXTURE_SIZE; y++)
    {
        for (x = 0; x < TEXTURE_SIZE; x++)
        {
            unsigned char *p = rgba + (((y * TEXTURE_SIZE) + x) * 4);
            int cell = ((y / PUFF_SIZE) * (TEXTURE_SIZE / PUFF_SIZE)) + (x / PUFF_SIZE);
            int shape = cell / STRENGTHS, strength = (cell % STRENGTHS) + 1;
            float px = (float)(x % PUFF_SIZE), py = (float)(y % PUFF_SIZE);
            float dx = (px - 31.5f) / 30.5f, dy = (py - 31.5f) / 30.5f;
            float round = 1.0f - ((dx * dx) + (dy * dy));
            float cloud = (noise(px / 16.0f, py / 16.0f, shape) * 0.65f) + (noise(px / 7.0f, py / 7.0f, shape + 9) * 0.35f);
            float alpha = (round > 0.0f) ? round * (0.45f + (cloud * 0.9f)) : 0.0f;

            alpha = (alpha > 1.0f) ? 1.0f : alpha;
            p[0] = p[1] = p[2] = 255;
            p[3] = (unsigned char)(alpha * STRONGEST * strength / STRENGTHS);
        }
    }

    PsyX_PortSetExtTexture(SLOT, rgba, TEXTURE_SIZE, TEXTURE_SIZE);
    free(rgba);
    return 1;
}

/* that of the unit's fog; the texture is white and 128 leaves it as it is */
static unsigned int mist_color(const Level *level)
{
    const unsigned char *material = (const unsigned char *)&level->backColorR;
    const unsigned char *spectral = (const unsigned char *)&level->specturalColorR;
    int time = gameTrackerX.gameData.asmData.MorphTime;     /* up to 1000 */
    int share = (gameTrackerX.gameData.asmData.MorphType == 1) ? time : 1000 - time;
    unsigned int color = 0;
    int k;

    for (k = 0; k < 3; k++)
    {
        color |= (unsigned int)((material[k] + (((spectral[k] - material[k]) * share) / 1000)) / 2) << (k * 8);
    }

    return color;
}

/* a direction of the screen in the world, `length` long */
static void screen_direction(const short row[3], float length, float out[3])
{
    float size = sqrtf(((float)row[0] * row[0]) + ((float)row[1] * row[1]) + ((float)row[2] * row[2]));
    int k;

    for (k = 0; k < 3; k++)
    {
        out[k] = (size > 0.0f) ? row[k] * length / size : 0.0f;
    }
}

static int strength_at(int depth)
{
    if ((depth <= NEAR_NONE) || (depth >= FAR_NONE))
    {
        return 0;
    }

    if (depth < NEAR_FULL)
    {
        return 1 + (((depth - NEAR_NONE) * (STRENGTHS - 1)) / (NEAR_FULL - NEAR_NONE));
    }

    if (depth > FAR_FULL)
    {
        return 1 + (((FAR_NONE - depth) * (STRENGTHS - 1)) / (FAR_NONE - FAR_FULL));
    }

    return STRENGTHS;
}

/* Called before the sky is added, at the end of a frame. */
void port_mist_draw(unsigned long **table)
{
    static int made;
    static float height;
    const Position *eye = &theCamera.core.position;
    StreamUnit *unit;
    MATRIX camera;
    unsigned int color;
    float seconds, windX, windY, playerZ;
    int firstX, firstY, i;

    if (!port_mist_here() || (theCamera.core.wcTransform == NULL))
    {
        return;
    }

    if (!made)
    {
        made = make_texture() ? 1 : -1;
    }

    unit = STREAM_GetStreamUnitWithID(gameTrackerX.playerInstance->currentStreamUnitID);

    if ((made < 0) || (unit == NULL) || (unit->level == NULL))
    {
        return;
    }

    /* it follows Raziel's height slowly, not his jumps */
    playerZ = (float)gameTrackerX.playerInstance->position.z;
    height = (fabsf(playerZ - height) > 3000.0f) ? playerZ : height + ((playerZ - height) / 32.0f);

    color = mist_color(unit->level);
    seconds = (float)(gameTrackerX.currentTime / 1000.0);
    windX = seconds * WIND_X;
    windY = seconds * WIND_Y;
    firstX = (int)floorf((eye->x - windX) / SQUARE) - SQUARES;
    firstY = (int)floorf((eye->y - windY) / SQUARE) - SQUARES;

    camera = *theCamera.core.wcTransform;
    camera.t[0] = camera.t[1] = camera.t[2] = 0;

    PushMatrix();
    SetRotMatrix(&camera);
    SetTransMatrix(&camera);

    for (i = 0; i < ((SQUARES * 2) + 1) * ((SQUARES * 2) + 1); i++)
    {
        int squareX = firstX + (i % ((SQUARES * 2) + 1)), squareY = firstY + (i / ((SQUARES * 2) + 1));
        unsigned int random = scramble(squareX, squareY);
        float radius = RADIUS + ((random & 15) * (RADIUS / 30.0f));
        float middle[3], right[3], down[3];
        POLY_FT4 *poly = (POLY_FT4 *)gameTrackerX.primPool->nextPrim;
        short *place[4];
        SVECTOR v;
        unsigned long **at;
        int depth, strength, cell, u, w, j, k;
        int out[4] = { 0, 0, 0, 0 };

        middle[0] = ((squareX + (((random >> 4) & 255) / 255.0f)) * SQUARE) + windX - eye->x;
        middle[1] = ((squareY + (((random >> 12) & 255) / 255.0f)) * SQUARE) + windY - eye->y;
        middle[2] = height + 300.0f + (((random >> 20) & 255) * 3.0f) - eye->z;

        v.vx = (short)middle[0];
        v.vy = (short)middle[1];
        v.vz = (short)middle[2];
        gte_ldv0(&v);
        gte_rtps();
        gte_stsz(&depth);
        strength = strength_at(depth);

        if (strength == 0)
        {
            continue;
        }

        if ((unsigned long *)(poly + 1) + SPARE_PRIMS > gameTrackerX.primPool->lastPrim)
        {
            break;
        }

        screen_direction(camera.m[0], radius, right);
        screen_direction(camera.m[1], radius, down);
        place[0] = &poly->x0; place[1] = &poly->x1; place[2] = &poly->x2; place[3] = &poly->x3;

        for (j = 0; j < 4; j++)
        {
            float across = (j & 1) ? 1.0f : -1.0f, below = (j >> 1) ? 1.0f : -1.0f;

            v.vx = (short)(middle[0] + (right[0] * across) + (down[0] * below));
            v.vy = (short)(middle[1] + (right[1] * across) + (down[1] * below));
            v.vz = (short)(middle[2] + (right[2] * across) + (down[2] * below));
            gte_ldv0(&v);
            gte_rtps();
            gte_stsxy(place[j]);

            for (k = 0; k < 2; k++)
            {
                out[k * 2] += place[j][k] < 0;
                out[(k * 2) + 1] += place[j][k] > (k ? 240 : 512);
            }
        }

        if ((out[0] == 4) || (out[1] == 4) || (out[2] == 4) || (out[3] == 4))
        {
            continue;
        }

        cell = (((random >> 28) % SHAPES) * STRENGTHS) + strength - 1;
        u = (cell % (TEXTURE_SIZE / PUFF_SIZE)) * PUFF_SIZE;
        w = (cell / (TEXTURE_SIZE / PUFF_SIZE)) * PUFF_SIZE;

        *(unsigned int *)&poly->r0 = color;
        setPolyFT4(poly);
        setSemiTrans(poly, 1);
        setUV4(poly, u, w, u + PUFF_SIZE - 1, w, u, w + PUFF_SIZE - 1, u + PUFF_SIZE - 1, w + PUFF_SIZE - 1);
        poly->clut = 1;
        poly->tpage = (unsigned short)(0x8000 | (2 << 7) | SLOT);

        at = table + (depth >> 2);
        *(unsigned int *)poly = getaddr(at) | 0x9000000;
        *at = (unsigned long *)((uintptr_t)poly & 0xFFFFFF);
        gameTrackerX.primPool->nextPrim = (unsigned long *)(poly + 1);
    }

    PopMatrix();
}
