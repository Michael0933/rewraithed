/*
 * -uncut: Turel's death in the flood (uncut_turel.c has the fight). The script
 * of the arena starts its parts (uncut_turel_end.c).
 *
 * Called from the table of states in uncut_turel.c.
 */
#include "uncut_turel_fight.h"
#include "Game/LOAD3D.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "Game/VOICEXA.h"

/* The keys of CLIP_DEATH. From SWIM_POSE to SWIM_END he hangs upright and moves his arms. */
#define FALL_START          75          /* he is flat at key 84 */
#define FALL_END            91
#define SWIM_START          105
#define SWIM_POSE           115
#define SWIM_END            138

#define SWIM_DEPTH          1000        /* the water's height over his feet: up to his shoulders */
#define FALL_BLEND          8
#define FALL_SPEED          2048
#define FALL_RISE           650         /* his hips are so much lower when he is flat */
#define FALL_WAIT           530         /* ms: the blend holds FALL_START */
#define FALL_MS             600         /* from the blend's end to key 84, then he sinks */
#define SINK_SPEED          425         /* units in a second */
#define CORPSE_HEIGHT       80          /* his hand and a foot hang under his flat body */
#define DEATH_SFX           35          /* MON_GeneralDeathEntry's sound for water */
#define BURN_MS             12000       /* MON_GeneralDeathEntry's time for the smoke */
#define CHARRED             0x101010    /* MON_Dead's colour for a burnt body */
#define VOICE_DEATH         212

/* MON_GeneralDeathEntry for the script's death, with his own clip in place
 * of the agony row. It runs two times: for the swim (SETPIECE 2), then for the
 * fall (SETPIECE 0). */
void MORBOSS_GeneralDeathEntry(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    if (mv->damageType != 0x10)
    {
        MON_GeneralDeathEntry(instance);
        return;
    }

    if ((mv->auxFlags & TUREL_DEAD))
    {
        turel_play_clip(instance, CLIP_DEATH, FALL_START, FALL_BLEND, FALL_SPEED);

        vars->sinkTime = MON_GetTime(instance) + FALL_WAIT;
        vars->sinkFrom = instance->position.z;
        return;
    }

    instance->flags2 |= 0x80;

    mv->mvFlags |= 0x202000;
    mv->mvFlags &= ~0x10;

    mv->causeOfDeath = MONSTER_CAUSEOFDEATH_WATER;

    MON_TurnOffAllSpheres(instance);

    instance->xAccl = 0;
    instance->yAccl = 0;
    instance->zAccl = 0;

    turel_stop(instance);

    /* of a throw that the script's death ends */
    instance->checkMask &= ~0x20;

    turel_play_clip(instance, CLIP_DEATH, SWIM_START, CLIP_BLEND, 4096);

    /* the script puts him on the floor first */
    vars->sinkFloor = instance->position.z + CORPSE_HEIGHT;

    mv->effectTimer = MON_GetTime(instance) + BURN_MS;

    MON_DamageEffect(instance, (evFXHitData *)SetFXHitData(NULL, 0, 0, 0x10));

    turel_say(VOICE_SCREAM);

    /* a loop: it ends when he is on the floor */
    mv->effect = (void *)SOUND_Play3dSound(&instance->position, DEATH_SFX, 600, 80, 10000);
}

/* On the floor: no smoke and no sound. The burn stops while he is out of view,
 * so his skin gets its last colour here. */
static void char_corpse(Instance *instance)
{
    MonsterVars *mv;
    int i;

    mv = (MonsterVars *)instance->extraData;

    mv->effectTimer = 0;

    if (mv->effect != NULL)
    {
        SndEndLoop((unsigned long)mv->effect);

        mv->effect = NULL;
    }

    if (instance->perVertexColor != NULL)
    {
        for (i = 0; i < instance->object->modelList[instance->currentModel]->numVertices; i++)
        {
            *(int *)&instance->perVertexColor[i] = CHARRED;
        }
    }
}

/* There is no DEAD state after the script's death: that state fades him and
 * leaves a soul, and the reward scene has its own. */
void MORBOSS_GeneralDeath(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;
    int key;
    int time;
    int z;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    if (mv->damageType != 0x10)
    {
        MON_GeneralDeath(instance);
        return;
    }

    key = G2EmulationInstanceQueryFrame(instance, 0);

    if (!(mv->auxFlags & TUREL_DEAD))
    {
        if (key >= SWIM_END)
        {
            turel_play_clip(instance, CLIP_DEATH, SWIM_POSE, CLIP_BLEND, 4096);
        }

        z = STREAM_GetWaterZLevel(STREAM_GetLevelWithID(instance->currentStreamUnitID), instance) - SWIM_DEPTH;

        if (instance->position.z < z)
        {
            instance->position.z = z;
        }
    }
    else
    {
        if (key >= FALL_END)
        {
            turel_set_speed(instance, 0);
        }

        time = MON_GetTime(instance) - vars->sinkTime;

        /* his origin goes up while his body goes down in the clip */
        if (time < 0)
        {
            z = vars->sinkFrom;
        }
        else if (time < FALL_MS)
        {
            z = vars->sinkFrom + ((FALL_RISE * time) / FALL_MS);
        }
        else
        {
            z = vars->sinkFrom + FALL_RISE - (((time - FALL_MS) * SINK_SPEED) / 1000);
        }

        if (z <= vars->sinkFloor)
        {
            z = vars->sinkFloor;

            char_corpse(instance);
        }

        instance->position.z = z;

        /* after a line that still plays */
        if ((!(mv->auxFlags & TUREL_CRIED)) && (VOICEXA_IsPlaying() == 0))
        {
            mv->auxFlags |= TUREL_CRIED;

            LOAD_PlayXA(VOICE_DEATH);
        }
    }

    while (DeMessageQueue(&mv->messageQueue) != NULL)
    {
    }
}
