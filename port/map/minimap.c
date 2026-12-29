/* North-up, player-centred view of the same terrain as the DS map. */
#include <SDL.h>
#include <math.h>
#include "common.h"
#include "settings.h"
#include "room_map.h"
#include "port/minimap.h"

extern MainTracker mainTrackerX;
extern GameTracker gameTrackerX;
extern void *port_ra_raziel(void);

enum { N = MAP_SIZE, R = N / 2 };
static int unitsPerPixel;

typedef unsigned int Ink;
#define RGBA(r,g,b,a) ((Ink)(r) | ((Ink)(g)<<8) | ((Ink)(b)<<16) | ((Ink)(a)<<24))
#define DARK RGBA(6,18,22,234)
#define GOLD RGBA(237,202,137,255)
#define MINT RGBA(172,255,226,255)
static Ink image[N*N];
static unsigned short depth[N*N];

static int lower(int a, int b) { return a < b ? a : b; }
static int upper(int a, int b) { return a > b ? a : b; }

static void dot(int x, int y, int radius, Ink color)
{
    for (int j = -radius; j <= radius; j++)
        for (int i = -radius; i <= radius; i++)
            if (abs(i) + abs(j) <= radius && (unsigned)(x+i) < N && (unsigned)(y+j) < N)
                image[(y+j)*N+x+i] = color;
}

/* Slice walls at chest height, so caves and bridges don't obscure paths. */
static void wall(const int *f, int *x, int *y, int z)
{
    int ax = 0, ay = 0, found = 0;
    for (int i = 0; i < 3; i++)
    {
        int j = (i+1)%3, a = f[6+i], b = f[6+j];
        if ((a < z) == (b < z)) continue;
        int bx = x[i] + (x[j]-x[i])*(z-a)/(b-a);
        int by = y[i] + (y[j]-y[i])*(z-a)/(b-a);
        if (found)
        {
            int steps = upper(1, upper(abs(bx-ax), abs(by-ay)));
            for (int k = 0; k <= steps; k++)
                dot(ax+(bx-ax)*k/steps, ay+(by-ay)*k/steps, 1, GOLD);
            return;
        }
        ax = bx;
        ay = by;
        found = 1;
    }
}

static void terrain(const int *f, const MapPosition *p, int adjacent, int walls)
{
    if ((f[9] < 0) != walls) return;
    int x[3], y[3];
    for (int i = 0; i < 3; i++)
    {
        x[i] = R + (f[i*2]-p->x) / unitsPerPixel;
        y[i] = R - (f[i*2+1]-p->y) / unitsPerPixel;
    }
    int left = upper(0, lower(x[0], lower(x[1],x[2])));
    int right = lower(N-1, upper(x[0], upper(x[1],x[2])));
    int top = upper(0, lower(y[0], lower(y[1],y[2])));
    int bottom = lower(N-1, upper(y[0], upper(y[1],y[2])));
    if (left > right || top > bottom) return;
    if (walls)
    {
        wall(f, x, y, p->z+380);
        return;
    }

    /* Barycentric floor height and baked lighting. Prefer the floor
     * nearest Raziel's feet when several storeys overlap. */
    int ux = x[1]-x[0], uy = y[1]-y[0], vx = x[2]-x[0], vy = y[2]-y[0];
    int area = vx*uy - vy*ux;
    if (area <= 0) return;
    float inv = 1.0f / area;
    int a = f[9]&255, b = (f[9]>>8)&255, c = (f[9]>>16)&255;
    for (int j = top; j <= bottom; j++)
    {
        int u = vx*(j-y[0]) - vy*(left-x[0]);
        int v = uy*(left-x[0]) - ux*(j-y[0]);
        for (int i = left; i <= right; i++, u -= vy, v += uy)
        {
            if (u < 0 || v < 0 || u+v > area) continue;
            float s = u*inv, t = v*inv;
            int dz = (int)(f[6]-p->z + s*(f[7]-f[6]) + t*(f[8]-f[6]));
            int at = j*N+i;
            if (dz > 1350 || dz < -2300 || abs(dz) >= depth[at]) continue;
            depth[at] = (unsigned short)abs(dz);
            int l = (int)(a+s*(b-a)+t*(c-a))/3;
            image[at] = adjacent ? RGBA(46+l,57+l,59+l,210) :
                dz < -600 ? RGBA(22+l,51+l,68+l,210) :
                dz > 600 ? RGBA(77+l,95+l,75+l,225) : RGBA(30+l,100+l,95+l,224);
        }
    }
}

static MapPickups pickups;

static void draw_pickups(const MapPosition *p)
{
    static const Ink colors[] = { RGBA(255,97,104,255), RGBA(100,211,255,255), RGBA(235,152,255,255) };
    for (int i = 0; i < pickups.count; ++i)
    {
        const MapPickup *m = &pickups.markers[i];
        if (m->taken) continue;
        int dx = (m->x-p->x) / unitsPerPixel, dy = (p->y-m->y) / unitsPerPixel;
        if (dx*dx + dy*dy > 108*108) continue;
        int x = R+dx, y = R+dy;
        Ink color = colors[lower(m->type, MAP_FIRST_GLYPH)];
        dot(x,y,13,DARK);
        if (m->type == MAP_HEALTH_PIECE)
        {
            dot(x,y,7,color);
            dot(x-4,y-3,4,color);
            dot(x+4,y-3,4,color);
            dot(x,y-7,2,DARK);
        }
        else if (m->type == MAP_ENERGY_UPGRADE)
        {
            for (int k = -9; k <= 9; ++k)
                dot(x,y+k,(10-abs(k))/2,color);
            dot(x-1,y-2,2,MINT);
        }
        else
        {
            for (int k = -9; k <= 9; ++k)
            {
                dot(x+k,y,1,color);
                dot(x,y+k,1,color);
            }
            dot(x,y,6,color);
            dot(x,y,2,MINT);
        }
        if (abs(m->z-p->z) > 1200)
        {
            int dir = m->z > p->z ? 1 : -1;
            for (int k = -4; k <= 4; ++k)
                dot(x+k,y-dir*(17-abs(k)),1,GOLD);
        }
    }
}

static void draw_map(const int *data, int length, const MapPosition *p)
{
    memset(depth, 255, sizeof(depth));
    for (int i = 0; i < N*N; i++)
        image[i] = ((i%N+p->x / unitsPerPixel)%32 && (i/N-p->y / unitsPerPixel)%32) ?
            RGBA(5,16,21,166) : RGBA(32,59,61,170);
    int start = 5+7*data[3];
    for (int i = start; i < length; i += 10)
        terrain(data+i, p, i >= data[4], 0);
    for (int i = start; i < data[4]; i += 10)
        terrain(data+i, p, 0, 1);
    for (int i = 5; i < start; i += 7)
    {
        int x = R+(data[i]-p->x) / unitsPerPixel, y = R-(data[i+1]-p->y) / unitsPerPixel;
        dot(x,y,10,DARK);
        dot(x,y,8,GOLD);
        dot(x,y,5,DARK);
        dot(x,y,2,MINT);
    }

    if (port_settings.minimapCollectibles) draw_pickups(p);

    /* Antique brass rim, cardinal marks and a bright north point. */
    for (int y = -R; y < R; y++)
        for (int x = -R; x < R; x++)
        {
            int d = x*x+y*y;
            Ink *pixel = &image[(R+y)*N+R+x];
            if (d >= 127*127) *pixel = 0;
            else if (d >= 118*118)
                *pixel = d >= 125*125 || d < 120*120 ? DARK :
                    d >= 123*123 ? GOLD : RGBA(105,79,49,245);
            else if (d >= 108*108 && (abs(x) <= 1 || abs(y) <= 1)) *pixel = GOLD;
        }
    dot(R,8,7,DARK);
    dot(R,8,5,MINT);

    float angle = p->heading * (6.2831853f / 4096);
    float dx = sinf(angle), dy = cosf(angle);
    for (int y = -22; y <= 22; y++)
        for (int x = -22; x <= 22; x++)
        {
            float along = dx*x+dy*y, side = fabsf(dy*x-dx*y);
            float edge = (16-along)*0.43f-side;
            if (edge >= -2 && along >= -8-side*0.45f)
                image[(R+y)*N+R+x] = edge < 0 || along < -5-side*0.45f ? DARK :
                    (along > 0 ? RGBA(244,255,234,255) : MINT);
        }
}

void port_minimap_update(void)
{
    static int length;
    static const int *data;
    static const Terrain *previous;
    static MapPosition last;
    MapPosition pos;
    port_minimap_pixels = NULL;
    if (!port_settings.minimap) return;
    int playing = mainTrackerX.mainState == 1 && gameTrackerX.gameMode == 0 &&
        !(gameTrackerX.gameFlags & 0x10) && gameTrackerX.playerInstance;
    int oldScale = unitsPerPixel;
    unitsPerPixel = port_minimap_input(playing, SDL_GetTicks());
    if (!unitsPerPixel)
    {
        data = NULL;
        return;
    }
    StreamUnit *unit = STREAM_GetStreamUnitWithID(gameTrackerX.StreamUnitID);
    if (!port_map_track(unit, &pos))
    {
        data = NULL;
        return;
    }
    const Player *player = port_ra_raziel();
    int plane = player->CurrentPlane;
    int changed = !data || previous != unit->level->terrain || data[0] != unit->StreamUnitID ||
        data[1] != plane || last.streams != pos.streams;
    if (changed)
    {
        data = port_map_survey(unit, plane, 0, &length, port_settings.minimapCollectibles ? &pickups : NULL);
        previous = unit->level->terrain;
    }
    if (port_settings.minimapCollectibles)
        changed |= port_map_refresh_pickups(&pickups, player->Abilities);
    if (changed || unitsPerPixel != oldScale || last.x != pos.x || last.y != pos.y || last.z != pos.z || last.heading != pos.heading)
    {
        draw_map(data, length, &pos);
        last = pos;
    }
    port_minimap_pixels = image;
}
