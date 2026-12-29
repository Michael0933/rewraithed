/*
 * -uncut: the Soul Reaver with Turel's projectile, and Turel's flight, fall and
 * get-up (uncut_turel.c has the fight).
 *
 * For one use the Reaver can throw Turel or break a pillar, and a thrown Turel
 * breaks the pillar that he hits. The fourth broken pillar starts the flood
 * that drowns him (uncut_turel_end.c).
 *
 * Called from SoulReaverCollide and CollideReaverProjectile (REAVER.c, fixups),
 * and his states from the table in uncut_turel.c.
 */
#include "uncut_turel_fight.h"
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/G2/ANIMG2.h"
#include "Game/GAMEPAD.h"
#include "Game/INSTANCE.h"
#include "Game/LIST.h"
#include "Game/MATH3D.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/PHYSICS.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"

#include <stdlib.h>

extern GameTracker gameTrackerX;
extern FXTracker *gFXT;

/* FX.c, with no prototype in FX.h */
FX_MATRIX *FX_GetMatrix(FXTracker *fxTracker);
void FX_ShatterProcess(FX_PRIM *fxPrim, FXTracker *fxTracker);

#define REAVER_MATERIAL     2
#define PILLAR              0x200       /* BSPTree.flags */
#define FLIGHT_SPEED        58          /* his data: 50. In 17.5 frames he flies 1,020, and then he slides 220 */
#define FLIGHT_RISE         70          /* his data: 100. The clip has his body 675 over his origin */
#define FLIGHT_CLIP_SPEED   1870        /* LAND_KEY at the end of the 17.5 frames, with the blend */
#define LAND_KEY            7           /* of CLIP_FALL_FLAT: his body is as low as his origin */
#define SLIDE_MS            250
#define TURN_SPEED          410         /* in 1/30 s: half a turn in 5 frames */
#define HIPS                1           /* the segment */
#define PLACE_Y             0x200       /* the channel */
#define FOOT                50          /* over the floor that he lands on */
#define BODY_ROOM           200         /* behind his origin */

/* the Turelim's cry when they hit a wall, 200 lower for his size */
#define CRY_SFX             81
#define CRY_PITCH           -300
#define CRY_VOLUME          124
#define CRY_2_PITCH         -380
#define CRY_2_VOLUME        118
#define VOICE_CRY           131

/* a pillar's shards */
#define SHARD_SPEED         60
#define SHARD_SPREAD        30
#define SHARD_RISE          40
#define SHARD_GRAVITY       -6
#define SHARD_LIFE          60          /* frames, or 6 after the floor */

/* The tree's faces fly out from its middle as shards. The form of
 * _FX_BuildNonSegmentedSplinters, which takes a model's faces only. */
static void burst_pillar(Terrain *terrain, BSPTree *bsp)
{
    FX_MATRIX *fxMatrix[4];
    Sphere_noSq *sphere;
    SVector centre;
    BSPLeaf *leaf;
    int i;
    int count;

    sphere = &bsp->bspRoot->sphere;

    ADD_SVEC(SVector, &centre, Position, &sphere->position, Position, &bsp->globalOffset);

    FX_DoBlastRing(NULL, &centre, NULL, -1, sphere->radius / 4, sphere->radius * 2, sphere->radius, 640, 832, 0x100000, 0, 0, 0, 0, 0x808080, 0, 20, 30, 0);

    SOUND_Play3dSound((Position *)&centre, 48, 0, 127, 20000);

    CAMERA_SetShake(&theCamera, 20, 4096);

    GAMEPAD_Shock(1, 15 << 12, 200, 20 << 12);

    /* the shards of a group turn with its matrix (FX_ShatterProcess) */
    for (i = 0; i < 4; i++)
    {
        fxMatrix[i] = FX_GetMatrix(gFXT);

        if (fxMatrix[i] == NULL)
        {
            if (i == 0)
            {
                return;
            }

            fxMatrix[i] = fxMatrix[0];
        }
        else
        {
            MATH3D_SetUnityMatrix((MATRIX *)&fxMatrix[i]->lwTransform);
        }
    }

    count = 0;

    for (leaf = bsp->startLeaves; leaf < bsp->endLeaves; leaf++)
    {
        for (i = 0; i < leaf->numFaces; i++, count++)
        {
            TFace *face;
            TVertex *vertex[3];
            FX_PRIM *fxPrim;
            Position middle;
            long length;

            face = &leaf->faceList[i];

            fxPrim = FX_GetPrim(gFXT);

            if (fxPrim == NULL)
            {
                return;
            }

            vertex[0] = &terrain->vertexList[face->face.v0];
            vertex[1] = &terrain->vertexList[face->face.v1];
            vertex[2] = &terrain->vertexList[face->face.v2];

            middle.x = (vertex[0]->vertex.x + vertex[1]->vertex.x + vertex[2]->vertex.x) / 3;
            middle.y = (vertex[0]->vertex.y + vertex[1]->vertex.y + vertex[2]->vertex.y) / 3;
            middle.z = (vertex[0]->vertex.z + vertex[1]->vertex.z + vertex[2]->vertex.z) / 3;

            SUB_SVEC(Position, &fxPrim->v0, Vertex, &vertex[0]->vertex, Position, &middle);
            SUB_SVEC(Position, &fxPrim->v1, Vertex, &vertex[1]->vertex, Position, &middle);
            SUB_SVEC(Position, &fxPrim->v2, Vertex, &vertex[2]->vertex, Position, &middle);

            ADD_SVEC(Position, &fxPrim->position, Position, &middle, Position, &bsp->globalOffset);

            fxPrim->matrix = fxMatrix[count & 3];

            fxPrim->color = (vertex[0]->b0 << 16) | (vertex[0]->g0 << 8) | vertex[0]->r0;

            if (face->textoff != 0xFFFF)
            {
                /* the draw reads the UVs, the CLUT and the page, which a
                 * terrain texture has at a model texture's offsets */
                fxPrim->flags |= 0x1;

                fxPrim->texture = (TextureMT3 *)((char *)terrain->StartTextureList + face->textoff);

                fxPrim->color |= 0x24000000;
            }
            else
            {
                fxPrim->color |= 0x20000000;
            }

            fxPrim->process = FX_ShatterProcess;

            length = MATH3D_LengthXY(fxPrim->position.x - centre.x, fxPrim->position.y - centre.y);

            if (length == 0)
            {
                length = 1;
            }

            fxPrim->duo.phys.xVel = (((fxPrim->position.x - centre.x) * SHARD_SPEED) / length) + (rand() % SHARD_SPREAD) - (SHARD_SPREAD / 2);
            fxPrim->duo.phys.yVel = (((fxPrim->position.y - centre.y) * SHARD_SPEED) / length) + (rand() % SHARD_SPREAD) - (SHARD_SPREAD / 2);
            fxPrim->duo.phys.zVel = rand() % SHARD_RISE;

            fxPrim->duo.phys.xAccl = 0;
            fxPrim->duo.phys.yAccl = 0;
            fxPrim->duo.phys.zAccl = SHARD_GRAVITY;

            fxPrim->work0 = centre.z - sphere->radius;
            fxPrim->work1 = 4096;
            fxPrim->work3 = (rand() % 8) - 4;

            fxPrim->timeToLive = SHARD_LIFE;

            LIST_InsertFunc(&gFXT->usedPrimList, (NodeType *)fxPrim);
        }
    }
}

/* 1 for a pillar that breaks now */
static int break_pillar(Level *level, int bspID)
{
    BSPTree *bsp;
    int i;

    bsp = level->terrain->BSPTreeArray;

    for (i = 0; i < level->terrain->numBSPTrees; i++, bsp++)
    {
        if ((bsp->ID == bspID) && ((bsp->flags & PILLAR)))
        {
            if ((bsp->flags & 0x3) == 0x3)
            {
                return 0;
            }

            bsp->flags |= 0x3;

            /* a save keeps the trees of a unit with this flag only */
            level->terrain->UnitChangeFlags |= 0x2;

            burst_pillar(level->terrain, bsp);

            return 1;
        }
    }

    return 0;
}

void turel_hit_pillar(Instance *instance, int bspID)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    if (((mv->auxFlags & TUREL_THROWN)) && (break_pillar(STREAM_GetLevelWithID(instance->currentStreamUnitID), bspID) != 0))
    {
        mv->auxFlags &= ~TUREL_THROWN;

        instance->xVel = 0;
        instance->yVel = 0;
    }
}

int port_uncut_turel_reaver(Instance *instance)
{
    CollideInfo *collideInfo;
    ReaverData *reaverData;
    int blade;

    collideInfo = (CollideInfo *)instance->collideInfo;

    blade = INSTANCE_Query(instance, queryWhatAmI) == 0x20000;

    reaverData = (ReaverData *)instance->extraData;

    if (collideInfo->type0 != 1)
    {
        return 0;
    }

    if (blade != 0)
    {
        if (reaverData->CurrentReaver != REAVER_CHARGED)
        {
            return 0;
        }
    }
    else if (turel_is_charged(instance) == 0)
    {
        return 0;
    }

    if (collideInfo->type1 == 3)
    {
        if ((break_pillar(STREAM_GetLevelWithID(instance->currentStreamUnitID), collideInfo->bspID) != 0) && (blade != 0))
        {
            COLLIDE_SegmentCollisionOff(instance, 0);

            reaverData->CurrentReaver = REAVER_MATERIAL;
        }

        return 0;
    }

    if (collideInfo->type1 != 1)
    {
        return 0;
    }

    if (blade == 0)
    {
        INSTANCE_Post((Instance *)collideInfo->inst1, 0x100001E, (intptr_t)instance);

        return 1;
    }

    if ((((HSphere *)collideInfo->prim0)->id == 9) && (((HSphere *)collideInfo->prim1)->id == 8))
    {
        COLLIDE_SegmentCollisionOff(instance, 0);

        INSTANCE_Post((Instance *)collideInfo->inst1, 0x100001D, (intptr_t)instance);

        reaverData->CurrentReaver = REAVER_MATERIAL;
    }

    return 1;
}

/* His flat pose is in the floor. The game's answer lifts him over it, so he would stand up in
 * the air and fall again. It also takes a floor for a wall that ends his flight. */
int turel_falls_flat(Instance *instance, CollideInfo *collideInfo)
{
    Normal normal;

    if (collideInfo->type1 != 3)
    {
        return 0;
    }

    if (instance->currentMainState == MONSTER_STATE_LANDONFEET)
    {
        return 1;
    }

    return ((instance->currentMainState == MONSTER_STATE_THROWN) || (instance->currentMainState == MONSTER_STATE_FALL)) &&
           (COLLIDE_FindCollisionFaceNormal(collideInfo, &normal) != 0) && (normal.z > 2048);
}

void turel_throw_along(Instance *instance, Position *from, Position *to)
{
    PhysicsSetVelFromZRot(instance, MATH3D_AngleFromPosToPos(from, to), FLIGHT_SPEED);

    instance->zVel = FLIGHT_RISE;
}

/* Where the pose of this frame has his hips, along his own y: more is to his back */
static int hips_place(Instance *instance)
{
    unsigned short place;

    G2Anim_GetSegChannelValue(&instance->anim, HIPS, &place, PLACE_Y);

    return (short)place;
}

/* The wall on his way by x and y, or NULL. The line goes down to his feet: he falls through a
 * slope that is no ground. */
static BSPTree *wall_on_way(Instance *instance, int x, int y)
{
    Position from;
    Position to;

    from = instance->position;
    from.z += CHEST;

    to = from;
    to.x += x;
    to.y += y;
    to.z = instance->position.z + FOOT;

    return port_uncut_turel_wall(STREAM_GetLevelWithID(instance->currentStreamUnitID), &from, &to);
}

/* The clip takes his body 1,060 to his front, which is back to the one who threw him. His
 * origin goes the other way by as much, so his body flies on. The game sees only his body hit a
 * wall, and not his origin or the legs that are then behind him. There his flight ends, a pillar
 * breaks, and he falls forward, as the clip has it. */
static void keep_hips(Instance *instance)
{
    TurelVars *vars;
    BSPTree *wall;
    int x;
    int y;
    int way;
    int look;

    vars = turel_vars(instance);

    x = rcos(instance->rotation.z - 1024);
    y = rsin(instance->rotation.z - 1024);

    way = vars->hips;

    vars->hips = hips_place(instance);

    way -= vars->hips;

    look = way + FLIGHT_SPEED + ((vars->hips < 0) ? BODY_ROOM : 0);

    wall = wall_on_way(instance, -(x * look) / 4096, -(y * look) / 4096);

    if (wall != NULL)
    {
        instance->xVel = 0;
        instance->yVel = 0;

        turel_hit_pillar(instance, wall->ID);

        return;
    }

    instance->position.x -= (x * way) / 4096;
    instance->position.y -= (y * way) / 4096;
}

/* From curled up to flat, for as long as the flight over a flat floor */
void MORBOSS_ThrownEntry(Instance *instance)
{
    turel_vars(instance)->hips = hips_place(instance);

    MON_ThrownEntry(instance);

    /* MON_OnGround puts all that is less than 100 over the floor on it. He rises by less in a
     * frame, so he would never leave it. */
    ((MonsterVars *)instance->extraData)->subAttr->downOnGroundOffset = -100;

    /* the speed is that of the blend too */
    turel_play_clip(instance, CLIP_FALL_FLAT, 0, 1, FLIGHT_CLIP_SPEED);

    SOUND_Play3dSound(&instance->position, CRY_SFX, CRY_PITCH, CRY_VOLUME, TUREL_SOUND_DISTANCE);
    SOUND_Play3dSound(&instance->position, CRY_SFX, CRY_2_PITCH, CRY_2_VOLUME, TUREL_SOUND_DISTANCE);
}

/* The rest of the clip is on the floor */
static void hold_last_pose(Instance *instance)
{
    if ((G2EmulationInstanceQueryAnimation(instance, 0) == CLIP_FALL_FLAT) && (G2EmulationInstanceQueryFrame(instance, 0) >= LAND_KEY))
    {
        turel_set_speed(instance, 0);
    }
}

/* He looks at the one who threw him, as each monster that the game throws (MON_LaunchMonster) */
void MORBOSS_Thrown(Instance *instance)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    if ((instance->xVel != 0) || (instance->yVel != 0))
    {
        AngleMoveToward(&instance->rotation.z, (short)(ratan2(-instance->yVel, -instance->xVel) + 1024), (short)((TURN_SPEED * gameTrackerX.timeMult) / 4096));
    }

    hold_last_pose(instance);

    keep_hips(instance);

    /* MON_Thrown lands him when this says ground, also on his way up */
    if (instance->zVel > 0)
    {
        mv->mvFlags &= ~0x2;
    }

    MON_Thrown(instance);
}

/* MON_ImpactEntry with no damage: the pillars are the fight */
void MORBOSS_ImpactEntry(Instance *instance)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    MON_PlayAnim(instance, MONSTER_ANIM_IMPACT, 1);

    turel_say(VOICE_CRY);

    turel_stop(instance);

    mv->mode = 0x8000;

    instance->checkMask &= ~0x20;
}

void MORBOSS_FallEntry(Instance *instance)
{
    MON_FallEntry(instance);

    turel_play_clip(instance, CLIP_FALL_FLAT, 0, CLIP_BLEND, 4096);
}

void MORBOSS_Fall(Instance *instance)
{
    hold_last_pose(instance);

    MON_Fall(instance);
}

/* Slower and slower, up to a wall */
static void slide(Instance *instance)
{
    TurelVars *vars;
    int left;

    vars = turel_vars(instance);

    left = SLIDE_MS - (int)(MON_GetTime(instance) - vars->landTime);

    if ((left > 0) && ((vars->slideX != 0) || (vars->slideY != 0)) &&
        (wall_on_way(instance, (vars->slideX * BODY_ROOM) / FLIGHT_SPEED, (vars->slideY * BODY_ROOM) / FLIGHT_SPEED) == NULL))
    {
        instance->xVel = (vars->slideX * left) / SLIDE_MS;
        instance->yVel = (vars->slideY * left) / SLIDE_MS;

        MON_ApplyPhysics(instance);

        turel_stop(instance);
    }
}

/* MON_LandOnFeetEntry with no damage. The clip of the flight goes on, and he slides. */
void MORBOSS_LandOnFeetEntry(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    mv->auxFlags &= ~TUREL_THROWN;

    mv->subAttr->downOnGroundOffset = DOWN_ON_GROUND;

    vars->landTime = MON_GetTime(instance);
    vars->slideX = instance->xVel;
    vars->slideY = instance->yVel;

    instance->xAccl = 0;
    instance->yAccl = 0;
    instance->zAccl = 0;

    turel_stop(instance);

    instance->checkMask &= ~0x20;

    turel_set_speed(instance, 4096);

    slide(instance);
}

/* Flat, then the get-up, then the roar */
void MORBOSS_LandOnFeet(Instance *instance)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    slide(instance);

    if ((instance->flags2 & 0x10))
    {
        if (G2EmulationInstanceQueryAnimation(instance, 0) != CLIP_GET_UP)
        {
            turel_play_clip(instance, CLIP_GET_UP, 0, CLIP_BLEND, 4096);
        }
        else
        {
            mv->auxFlags |= TUREL_SCREAM;

            MON_SwitchState(instance, MONSTER_STATE_PROJECTILE);
        }
    }

    MON_DefaultQueueHandler(instance);
}
