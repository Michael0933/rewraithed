/*
 * -uncut: Raziel shoves the Undercity's blocks up a ramp, over its top and down
 * again. All other blocks move as in the retail game.
 *
 * The prototypes up to May 1999 have it (PHYSOBS_CheckForValidMove and
 * ExecuteSlopeSlideToStop). The retail game refuses each of these moves. A ramp
 * has a slope of 1:2. The block moves one tile (640) for each shove, and a clip tilts it. To
 * walk with the block, to pull it or to flip it on a ramp stays refused.
 * Without the clips (uncut_ramp_clips.c) the ramps stay refused too.
 *
 * A block that is not over its first floor does not go up stairs. No block goes up a ramp to a
 * wall, where Raziel cannot get behind it.
 *
 * Raziel also cannot shove or drag a block under a gate that comes down. The game asks only
 * for 160 over the floor, and the block is 640 high.
 *
 * Called from PushPhysOb, FlipPhysOb and ProcessPhysicalObject (PHYSOBS.c), and from
 * UpdateEngagementList (SENSES.c) (fixups).
 */
#include "Game/G2/ANMCTRLR.h"
#include "Game/G2/INSTNCG2.h"
#include "Game/GAMELOOP.h"
#include "Game/PHYSICS.h"
#include "Game/PHYSOBS.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "uncut_ramp.h"
#include "port_options.h"

#include <string.h>

/* PHYSOBS.c, not in its header */
void PHYSOBS_SetNewAnim(Instance *instance, PhysObData *Data, unsigned long modeBits, int path, int resetflg);

#define SHOVE           6       /* PhysObData.PathNumber: a push of one tile, with no hold */
#define ONTO_RAMP       8       /* and the block's clips on a ramp */
#define UP_RAMP         9
#define OVER_TOP        10
#define FROM_TOP        11
#define DOWN_RAMP       12
#define OFF_RAMP        13
#define STUB_KEYS       2       /* the most that a retail clip of these has */

#define MODE_READY      0x1     /* PhysObData.Mode */
#define MODE_FLIPS      0x8
#define MODE_RAMP       0x100
#define MODE_TILTED     0x200
#define MODE_RESTS      0x1000  /* no gravity */
#define MODE_CLIP_DONE  0x100000

#define TILE            640
#define FLAT            4096    /* the z of a floor's normal */
#define STEEPEST        3620    /* undrct12's ramps have 3640 to 3686. A slope of 1:2 has 3663 */
#define STEP            80      /* a step's height, and half its depth */
#define SLOP            16      /* undrct12's steps are up to 5 units off */
#define TILT            301     /* the angle of a ramp, as in ResetOrientation */
#define TILT_OFFSET     110     /* A tilted block is so far down the ramp from the middle of a tile, */
#define TILT_HEIGHT     (-19)   /* and so high over the ramp in the middle. */
#define GATE            560     /* A gate shakes between 600 and 640 over the floor before it comes down. */
#define BELOW           304     /* Half a tile. Less 16, as a clip ends up to 14 units beside its place. */

enum { TERRAIN = 1, ANYTHING = 63 };      /* PCollideInfo.collideType */
enum { NO_FLOOR, LEVEL_FLOOR, RISING, FALLING, ACROSS };

/* the answers of port_uncut_ramp_move (uncut_ramp.h), beside a clip */
#define STAYS           0
#define NO_RAMP         7

/* What the line hits (PCollideInfo.type), or 0. `to` becomes the place of the hit.
 *
 * The line ends at the nearest face, as in the spectral realm. In the material realm it
 * would end at the first leaf of the terrain that it hits (COLLIDE_PointAndTerrainFunc). */
static int line_hits(Instance *block, int what, SVECTOR *from, SVECTOR *to, SVECTOR *normal)
{
    GameTrackerASMData *realm = &gameTrackerX.gameData.asmData;
    int type = realm->MorphType;
    PCollideInfo hit;

    hit.oldPoint = from;
    hit.newPoint = to;
    hit.collideType = (short)what;
    realm->MorphType = 1;
    gameTrackerX.block_collide_override = 1;    /* walls for blocks only, as in PHYSOBS_CheckForValidMove */
    PHYSICS_CheckLineInWorldMask(block, &hit);
    gameTrackerX.block_collide_override = 0;
    realm->MorphType = type;
    *normal = hit.wNormal;

    return hit.type;
}

/* A place on the block's grid of whole tiles: its intro, which goes away with the room that the block comes
 * from. Then it is where the block is, as only a ramp puts a block beside its grid. */
static Position grid_place(const Instance *block)
{
    return (block->intro != NULL) ? block->intro->position : block->position;
}

/* from this place to the middle of the tile, on one axis. `grid` is from grid_place. */
static int to_middle(int place, int grid)
{
    return ((grid - place) % TILE + TILE + TILE / 2) % TILE - TILE / 2;
}

/* The floor of the tile that is `ahead` units in front of the block's tile, for its way. The
 * lines go down in front of the tile's middle, behind it and on both sides. The edge of a
 * step is in the middle. `height` is that of the ramp there, which touches the edges of the steps. */
static int floor_kind(Instance *block, const PhysObData *Data, int ahead, int *height)
{
    static const int place[4][2] = { { STEP, 0 }, { -STEP, 0 }, { 0, STEP }, { 0, -STEP } };
    const Position grid = grid_place(block);
    int x = block->position.x + to_middle(block->position.x, grid.x);
    int y = block->position.y + to_middle(block->position.y, grid.y);
    int z[4], i, rise, lean, steps = 1;

    *height = block->position.z;

    for (i = 0; i < 4; i++)
    {
        int along = ahead + place[i][0], aside = place[i][1];
        SVECTOR from = { .vx = x + Data->xForce * along + Data->yForce * aside, .vy = y + Data->yForce * along + Data->xForce * aside, .vz = block->position.z + TILE };
        SVECTOR to = from, normal;

        to.vz -= 2 * TILE;

        if ((line_hits(block, TERRAIN, &from, &to, &normal) != 3) || (normal.vz < STEEPEST))
        {
            return NO_FLOOR;
        }

        z[i] = to.vz;
        steps = steps && (normal.vz > FLAT - SLOP);
    }

    rise = z[0] - z[1];
    lean = z[2] - z[3];
    *height = (z[0] + z[1] + ((steps && (abs(rise) > SLOP)) ? STEP : 0)) / 2;

    if ((abs(rise) > STEP + SLOP) || (abs(lean) > STEP + SLOP))
    {
        return NO_FLOOR;
    }

    /* The game would put a block on the first steps. A block over its first floor is from an old save, where stairs
     * were a ramp. It must be able to come back. */
    if (steps && (rise > SLOP) && !(Data->Mode & (MODE_TILTED | MODE_RAMP)) && (block->position.z < grid.z + TILE / 2))
    {
        return ACROSS;
    }

    return (rise > SLOP) ? RISING : (rise < -SLOP) ? FALLING : (abs(lean) > SLOP) ? ACROSS : LEVEL_FLOOR;
}

/* a line from the block's middle to that of the next place, and on to its far side. Up a ramp it goes one half of
 * a tile further: Raziel must get behind the block to shove it down again. */
static int is_free(Instance *block, const PhysObData *Data, int height, int up)
{
    int halves = up ? 4 : 3;
    SVECTOR from = { .vx = block->position.x, .vy = block->position.y, .vz = block->position.z + TILE / 2 }, normal;
    SVECTOR to = { .vx = from.vx + Data->xForce * TILE * halves / 2, .vy = from.vy + Data->yForce * TILE * halves / 2, .vz = from.vz + (height - block->position.z) * halves / 2 };

    return line_hits(block, ANYTHING, &from, &to, &normal) == 0;
}

/* the clip for a shove of this block, STAYS or NO_RAMP */
static int ramp_clip(Instance *block, const PhysObData *Data)
{
    /* the six cases of the May prototype, from this floor to the next one */
    static const unsigned char clips[ACROSS + 1][ACROSS + 1] =
    {
        [LEVEL_FLOOR] = { [NO_FLOOR] = NO_RAMP, [LEVEL_FLOOR] = NO_RAMP, [RISING] = ONTO_RAMP, [FALLING] = FROM_TOP },
        [RISING] = { [LEVEL_FLOOR] = OVER_TOP, [RISING] = UP_RAMP },
        [FALLING] = { [LEVEL_FLOOR] = OFF_RAMP, [FALLING] = DOWN_RAMP }
    };
    int height;
    int from = (Data->Mode & MODE_TILTED) ? floor_kind(block, Data, 0, &height) : LEVEL_FLOOR;
    int clip = clips[from][floor_kind(block, Data, TILE, &height)];

    return ((clip < ONTO_RAMP) || is_free(block, Data, height, clip <= UP_RAMP)) ? clip : STAYS;
}

/* a block of the Undercity. No room of the retail game has such a name. */
static int in_undercity(const Instance *block)
{
    const Level *level = STREAM_GetLevelWithID(block->currentStreamUnitID);

    return port_has_flag("-uncut") && (level != NULL) && (level->worldName != NULL) && (_strnicmp(level->worldName, "undrct", 6) == 0);
}

/* the block has April's clips */
static int has_clips(const Instance *block)
{
    return (block->object->numAnims > OFF_RAMP) && (block->object->animList[UP_RAMP]->keyCount > STUB_KEYS);
}

/* a line from over the block's middle to the middle of the next tile */
static int is_low(Instance *block, const PhysObData *Data)
{
    SVECTOR from = { .vx = block->position.x, .vy = block->position.y, .vz = block->position.z + GATE }, normal;
    SVECTOR to = { .vx = from.vx + Data->xForce * TILE, .vy = from.vy + Data->yForce * TILE, .vz = from.vz };

    return line_hits(block, TERRAIN, &from, &to, &normal) != 0;
}

int port_uncut_ramp_move(Instance *block)
{
    PhysObData *Data = (PhysObData *)block->extraData;
    int clip;

    if (!in_undercity(block))
    {
        return NO_RAMP;
    }

    clip = (has_clips(block) && (Data->Mode & MODE_READY)) ? ramp_clip(block, Data) : NO_RAMP;

    if (clip == NO_RAMP)
    {
        /* The game has its own line for a flip. */
        return (!(Data->Mode & MODE_FLIPS) && is_low(block, Data)) ? STAYS : NO_RAMP;
    }

    if ((clip == STAYS) || (Data->PathNumber != SHOVE) || (PHYSOBS_IsAPushBlockAttached(block) != NULL))
    {
        Data->Mode &= ~MODE_FLIPS;      /* set by FlipPhysOb. The game's check clears it too */
        return STAYS;
    }

    PHYSOBS_SetNewAnim(block, Data, MODE_RAMP, clip, 1);

    return 3;
}

int port_uncut_ramp_reach(Instance *block)
{
    /* behind a block on stairs he stands on the edge of one (80) */
    return (((PhysObData *)block->extraData)->Mode & MODE_TILTED) ? 256 + 80 : 256;
}

/* A save does not have the clip, so a loaded block can be anywhere on its way. It goes
 * to the normal place below on the ramp, whole tiles from grid_place. Where the
 * ramp ends there, it is on a level floor. `up` is 1 or -1, as the ramp goes up or down in
 * front of the block. Returns the kind of the floor there. */
static int put_on_ramp(Instance *block, PhysObData *Data, int up, int *height)
{
    int x = up * Data->xForce, y = up * Data->yForce, kind;

    Data->px = (short)(grid_place(block).x - x * TILT_OFFSET);
    Data->py = (short)(grid_place(block).y - y * TILT_OFFSET);
    Data->pz = block->position.z;
    block->position.x -= x * BELOW;
    block->position.y -= y * BELOW;
    ResetOrientation(block);
    kind = floor_kind(block, Data, 0, height);
    block->position.z = *height + TILT_HEIGHT;        /* on a level floor the grid takes this away */

    return kind;
}

void port_uncut_ramp_slide(Instance *block)
{
    PhysObData *Data = (PhysObData *)block->extraData;
    int loaded = block->anim.section[0].keylistID < ONTO_RAMP;      /* it starts with clip 0 */
    int kind, up, height;
    Position grid;

    if (!(Data->Mode & MODE_RAMP))
    {
        return;
    }

    if (!(Data->Mode & MODE_CLIP_DONE))
    {
        G2EmulationInstancePlayAnimation(block);
        return;
    }

    kind = floor_kind(block, Data, 0, &height);
    up = (kind == RISING) - (kind == FALLING);

    if (loaded && (up != 0))
    {
        kind = put_on_ramp(block, Data, up, &height);
    }

    Data->Mode = (Data->Mode & ~(MODE_CLIP_DONE | MODE_RAMP | MODE_TILTED)) | MODE_READY;
    grid = block->position;

    if (kind > LEVEL_FLOOR)
    {
        Data->Mode |= MODE_TILTED;
    }
    else
    {
        Data->Mode &= ~MODE_RESTS;
        grid = grid_place(block);
        grid.z = height;
        up = 0;
    }

    Data->px = grid.x;
    Data->py = grid.y;
    Data->pz = grid.z;
    ResetOrientation(block);

    if (loaded)
    {
        G2SVector3 tilt = { .x = (short)(up * Data->yForce * TILT), .y = (short)(-up * Data->xForce * TILT) };

        G2Anim_SetController_Vector(&block->anim, 2, G2ANIM_CTRLRTYPE_ADD_LOCALROT, &tilt);
        G2Instance_RebuildTransforms(block);
    }

    Data->Force = NULL;
    block->initialPos = block->position;
}
