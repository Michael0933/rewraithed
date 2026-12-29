/*
 * -uncut: Turel's projectile and his scream (uncut_turel.c has the fight).
 *
 * A bolt that meets the projectile bursts it. Near Raziel the burst stays in
 * the air for a short time. When he touches it, it gives him full health, and
 * the Soul Reaver takes it in. A Raziel who lost the Reaver to a hit has the
 * plain force, and its bolt bursts the projectile too. An aim alone does not
 * stop the projectile.
 *
 * Called from uncut_turel.c: its table of states and MORBOSS_Process.
 */
#include "uncut_turel_fight.h"
#include "uncut_force.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/MATH3D.h"
#include "Game/MONSTER/MISSILE.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/PHYSOBS.h"
#include "Game/RAZIEL/RAZLIB.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"

#include <stdlib.h>

extern GameTracker gameTrackerX;

void GainHealth(int data);              /* HEALTH.c, with no prototype */

#define SHOT_DAMAGE         30          /* the data: 16 */
#define SCREAM_DAMAGE       8           /* nothing evades it (his data: about 5) */
#define PULL_TIME           (10 * 2048) /* 10 frames at 60 a second, in GameTracker.timeMult */
#define CLASH_NEAR          700         /* to Raziel's hips: a burst so near stays in the air */
#define REMNANT_MS          1500
#define REMNANT_HEIGHT      350         /* over Raziel's feet: he cannot touch a higher one */
#define REMNANT_RISE        24          /* units in 1/30 s */
#define REMNANT_REACH       212         /* its sphere and those of his body */
#define FULL_HEALTH         (20 * 4096) /* 4 health units, the most that he can lack */

/* The Turelim's sounds of the same attack, 200 lower for his size. His clip has none, as the
 * scream and the roar play it too. */
#define GROWL_SFX           79
#define GROWL_PITCH         -575
#define GROWL_VOLUME        100
#define LAUNCH_SFX          11
#define LAUNCH_PITCH        -340
#define LAUNCH_2_PITCH      -400
#define LAUNCH_VOLUME       118

/* not when it bursts, and not in the pull of the Reaver */
static int in_flight(Instance *instance)
{
    return (((PhysObData *)instance->extraData)->Mode & 0x10) != 0;
}

int turel_is_charged(Instance *bolt)
{
    return ((evObjectBirthProjectileData *)bolt->extraData)->joint == (REAVER_CHARGED + 2);
}

/* the Soul Reaver in Raziel's hand, when it is on */
static Instance *held_reaver(void)
{
    Instance *held;

    held = razGetHeldWeapon();

    if ((held != NULL) && (INSTANCE_Query(held, 1) == 0x20000) && (((ReaverData *)held->extraData)->ReaverOn != 0))
    {
        return held;
    }

    return NULL;
}

/* The Reaver has its spectral type from the start of a shift, and MorphType is
 * the new realm's only at its end. */
static int in_material_realm(void)
{
    return (gameTrackerX.gameData.asmData.MorphType == 0) && (gameTrackerX.gameData.asmData.MorphTime == 1000);
}

/* from Raziel's hips, where Turel aims */
static int from_raziel(Instance *missile)
{
    MATRIX *hips;

    hips = &gameTrackerX.playerInstance->matrix[1];

    return MATH3D_LengthXYZ(missile->position.x - hips->t[0], missile->position.y - hips->t[1], missile->position.z - hips->t[2]);
}

/* The burst clip repeats, and its end does not remove the projectile. work2 is
 * the time limit, as in MISSILE_Process. */
static void leave_remnant(Instance *instance)
{
    ((PhysObData *)instance->extraData)->Mode &= ~0x80000;

    G2EmulationInstanceSetMode(instance, 0, 2);

    instance->work2 = MON_GetTime(instance) + REMNANT_MS;
}

/* It goes to the height of Raziel's body, also when he drops from a step */
static void process_remnant(Instance *instance)
{
    Instance *reaver;
    int up;
    int step;

    up = gameTrackerX.playerInstance->position.z + REMNANT_HEIGHT - instance->position.z;

    step = (REMNANT_RISE * gameTrackerX.timeMult) / 4096;

    if (abs(up) > step)
    {
        up = (up > 0) ? step : -step;
    }

    instance->position.z += up;

    if ((in_material_realm() == 0) || ((unsigned)instance->work2 < MON_GetTime(instance)))
    {
        /* the clip plays to its end, which removes it */
        ((PhysObData *)instance->extraData)->Mode |= 0x80000;

        G2EmulationInstanceSetMode(instance, 0, 1);

        return;
    }

    if (from_raziel(instance) > REMNANT_REACH)
    {
        return;
    }

    /* with full health the Reaver is on again */
    GainHealth(FULL_HEALTH);

    reaver = held_reaver();

    if (reaver != NULL)
    {
        port_uncut_absorb(instance, PULL_TIME, reaver, 0);
    }
}

static void missile_process(Instance *instance, GameTracker *gameTracker)
{
    PhysObData *Data;
    Instance *Force;
    int last;

    Data = (PhysObData *)instance->extraData;

    /* it does not fly, no Reaver draws it in, and its clip does not end */
    if (!(Data->Mode & (0x10 | 0x4000 | 0x80000)))
    {
        process_remnant(instance);
    }

    /* read before the step: the last one removes the missile */
    Force = Data->Force;

    last = (Data->Step + 1) == Data->Steps;

    ProcessPhysicalObject(instance, gameTracker);

    if ((last != 0) && (INSTANCE_Query(Force, 1) == 0x20000) && (in_material_realm() != 0))
    {
        INSTANCE_Post(Force, 0x800103, REAVER_CHARGED);
    }
}

/* Takes back `part` of 256 of its way in this frame. It keeps one unit or more,
 * so two that do not touch never stand still. */
static void fly_back(Instance *instance, int part)
{
    instance->position.x -= ((instance->position.x - instance->oldPos.x) * part) / 256;
    instance->position.y -= ((instance->position.y - instance->oldPos.y) * part) / 256;
    instance->position.z -= ((instance->position.z - instance->oldPos.z) * part) / 256;
}

Instance *turel_find_in_flight(Instance *parent)
{
    Instance *instance;

    for (instance = gameTrackerX.instanceList->first; instance != NULL; instance = instance->next)
    {
        if ((instance->parent == parent) && (CheckPhysObFamily(instance, 7) != 0) && (in_flight(instance) != 0))
        {
            return instance;
        }
    }

    return NULL;
}

/* The Reaver, when Raziel let go of the aim and nothing can touch his bolt yet.
 * The bolt starts some frames after the key, and the collision needs its matrix
 * of the frame before. */
static Instance *let_go(void)
{
    Instance *raziel;
    Instance *reaver;
    Instance *bolt;

    raziel = gameTrackerX.playerInstance;

    reaver = held_reaver();

    if ((reaver != NULL) && (G2EmulationInstanceQueryAnimation(raziel, 1) == ((RazielData *)raziel->data)->throwList[5]->throwAnim))
    {
        bolt = turel_find_in_flight(raziel);

        if ((((ReaverData *)reaver->extraData)->ReaverChargeTime != 0) || ((bolt != NULL) && (bolt->oldMatrix == NULL)))
        {
            return reaver;
        }
    }

    return NULL;
}

void turel_meet_bolt(Instance *missile, Instance *bolt)
{
    Position gap;
    Position step;
    int length;
    int passed;

    if ((missile == NULL) || (bolt == NULL))
    {
        return;
    }

    SUB_SVEC(Position, &gap, Position, &bolt->oldPos, Position, &missile->oldPos);

    SUB_SVEC(Position, &step, Position, &bolt->position, Position, &missile->position);
    SUB_SVEC(Position, &step, Position, &step, Position, &gap);

    length = (step.x * step.x) + (step.y * step.y) + (step.z * step.z);

    passed = -((gap.x * step.x) + (gap.y * step.y) + (gap.z * step.z));

    if ((passed > 0) && (passed < length))
    {
        fly_back(missile, ((length - passed) * 256) / length);
        fly_back(bolt, ((length - passed) * 256) / length);
    }
}

int turel_shot_is_clear(Instance *instance)
{
    MonsterVars *mv;
    TurelTune *tune;
    Level *level;
    Instance *enemy;
    Position from;
    Position to;

    mv = (MonsterVars *)instance->extraData;

    tune = turel_tune(instance);

    level = STREAM_GetLevelWithID(instance->currentStreamUnitID);

    if (mv->enemy == NULL)
    {
        return 0;
    }

    enemy = mv->enemy->instance;

    from = instance->position;
    to = enemy->position;

    from.z += tune->shotRadius + tune->shotFromHeight;
    to.z += tune->shotRadius + tune->shotToHeight;

    if (port_uncut_turel_line(level, &from, &to, 3) != 0)
    {
        return 0;
    }

    from.z -= tune->shotRadius * 2;
    to.z -= tune->shotRadius * 2;

    return port_uncut_turel_line(level, &from, &to, 3) == 0;
}

static void missile_collide(Instance *instance, GameTracker *gameTracker)
{
    CollideInfo *collideInfo;
    Instance *turel;
    Instance *reaver;
    PhysObWeaponAttributes *weapon;
    long damage;
    int bolt;

    /* It can touch the two spheres of Raziel's body, or his bolt and his body, in one
     * frame. After the first GetPhysObCollisionType would still do the damage. */
    if (in_flight(instance) == 0)
    {
        return;
    }

    collideInfo = (CollideInfo *)instance->collideInfo;

    bolt = (collideInfo->type1 == 1) && (CheckPhysObFamily((Instance *)collideInfo->inst1, 7) != 0);

    /* only Raziel's projectiles stop this one */
    if ((bolt != 0) && (((Instance *)collideInfo->inst1)->parent != gameTrackerX.playerInstance))
    {
        return;
    }

    reaver = (turel_hits_raziel(collideInfo) != 0) ? let_go() : NULL;

    if (reaver != NULL)
    {
        port_uncut_absorb(instance, PULL_TIME, reaver, 0);
        return;
    }

    turel = instance->parent;

    /* the game does not clear `parent` when it removes him */
    if ((turel != NULL) && (turel->instanceID != 0) && (turel->processFunc == MORBOSS_Process))
    {
        turel_start_push(turel, collideInfo);
    }

    weapon = PhysObGetWeapon(instance);

    /* the Turelim's have the same record */
    damage = weapon->Damage;

    weapon->Damage = SHOT_DAMAGE * 256;

    CollidePhysicalObject(instance, gameTracker);

    weapon->Damage = damage;

    if ((bolt != 0) && (from_raziel(instance) <= CLASH_NEAR))
    {
        leave_remnant(instance);
    }
}

static void scream_hit(Instance *instance)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    if (mv->enemy != NULL)
    {
        INSTANCE_Post(mv->enemy->instance, 0x1000000, SetMonsterHitData(instance, NULL, SCREAM_DAMAGE * 256, 0, 0));
    }
}

static MonsterMissile *turel_missile(Instance *instance)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    return &((MonsterAttributes *)instance->data)->missileList[(int)mv->subAttr->combatAttributes->missileAttack];
}

void MORBOSS_ProjectileEntry(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;
    TurelTune *tune;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    tune = turel_tune(instance);

    if (!(mv->auxFlags & TUREL_SCREAM))
    {
        vars->fireTime = MON_GetTime(instance) + SHOT_MS;

        MON_ProjectileEntry(instance);

        SOUND_Play3dSound(&instance->position, GROWL_SFX, GROWL_PITCH, GROWL_VOLUME, TUREL_SOUND_DISTANCE);
    }
    else
    {
        vars->fireTime = MON_GetTime(instance) + (tune->fireFrames * FRAME_MS);

        MON_PlayAnimFromList(instance, turel_missile(instance)->animList, 0, 1);

        turel_say(VOICE_SCREAM);
    }

    vars->screamTime = MON_GetTime(instance) + (tune->screamFrames * FRAME_MS);
}

void MORBOSS_Projectile(Instance *instance)
{
    MonsterVars *mv;
    TurelTune *tune;
    MonsterMissile *missileDef;
    Instance *missile;

    mv = (MonsterVars *)instance->extraData;

    tune = turel_tune(instance);

    if ((mv->auxFlags & TUREL_SCREAM))
    {
        if ((instance->flags2 & 0x10))
        {
            mv->auxFlags &= ~TUREL_SCREAM;

            MON_SwitchState(instance, MONSTER_STATE_COMBAT);
        }
        else if ((!(mv->auxFlags & TUREL_RECOVER)) && (G2EmulationInstanceQueryPassedFrame(instance, 0, tune->screamFrame) != 0))
        {
            scream_hit(instance);

            /* 7680: the 30 frames at 256 units that the ring lives. With a
             * smaller end radius FX_ContinueBlastRing removes it earlier. */
            FX_DoBlastRing(NULL, (SVector *)&instance->position, instance->matrix, -1, 1, 7680, 7196, 640, 832, 0x100000, 0, 0, 0, 0, 0xFFFFFF, 0, 20, 30, 0);
        }
    }
    else
    {
        missileDef = turel_missile(instance);

        if (mv->enemy == NULL)
        {
            MON_SwitchState(instance, MONSTER_STATE_COMBAT);
        }
        else if ((instance->flags2 & 0x10))
        {
            mv->attackState++;

            if (mv->attackState < missileDef->numAnims)
            {
                MON_PlayAnimFromList(instance, missileDef->animList, mv->attackState, 1);
            }
            else
            {
                MON_SwitchState(instance, MONSTER_STATE_COMBAT);
            }
        }
        else
        {
            if ((MON_AnimPlayingFromList(instance, missileDef->animList, missileDef->anim) != 0) && (G2EmulationInstanceQueryPassedFrame(instance, 0, missileDef->frame) != 0))
            {
                missile = MISSILE_FireAtInstance(instance, missileDef, mv->enemy->instance);

                if (missile != NULL)
                {
                    missile->processFunc = missile_process;
                    missile->collideFunc = missile_collide;

                    SOUND_Play3dSound(&instance->position, LAUNCH_SFX, LAUNCH_PITCH, LAUNCH_VOLUME, TUREL_SOUND_DISTANCE);
                    SOUND_Play3dSound(&instance->position, LAUNCH_SFX, LAUNCH_2_PITCH, LAUNCH_VOLUME, TUREL_SOUND_DISTANCE);
                }

                if (missileDef->reload != 0)
                {
                    mv->mvFlags &= ~0x20;
                }
            }

            MON_TurnToPosition(instance, &mv->enemy->instance->position, mv->subAttr->speedPivotTurn);
        }
    }

    MON_DefaultQueueHandler(instance);
}
