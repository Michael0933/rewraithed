/*
 * -uncut: Turel's fight in the Lost Levels' Smokestack (mrlock6).
 *
 * Turel strikes, fires a projectile, screams, evades and laughs. No hit hurts
 * him. He fires back at a Raziel who aims at him, or dodges the bolt. A burst
 * of his projectile charges the Soul Reaver (uncut_turel_shot.c), which then
 * throws him or breaks a pillar (uncut_turel_throw.c). The fourth broken pillar
 * starts the flood (uncut_turel_end.c) that drowns him (uncut_turel_death.c).
 *
 * The retail game has no code for his object, morboss. His states are those of
 * the February 4, 1999 prototype's module, with deadlines in place of its frame
 * counts. The rest repairs his data, which is not finished there. Three rules
 * are this port's own. He fires at a Raziel on his level. He answers an aim and
 * a bolt. Only a burst near Raziel heals him and charges the Reaver.
 *
 * Called from MonsterTranslateAnim (MONAPI.c, fixups).
 */
#include "uncut_turel_fight.h"
#include "port_options.h"
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/MATH3D.h"
#include "Game/MEMPACK.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/PHYSICS.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/SAVEINFO.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "Game/VOICEXA.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern GameTracker gameTrackerX;

int port_game_ticks(long *accumulator);     /* gpu_hooks.c */

#define TUREL_TYPE          0x10402     /* MonsterAttributes.whatAmI */
#define STRIKE_HEIGHT       300         /* morlock's attackHeight for its attack of range 700 */
#define STRIKE_RANGE        500         /* his weapon sphere reaches 550 to 640 ahead */
#define STRIKE_NEAR         275         /* roninbss's attackRange. A strike can start 150 nearer or farther */
/* 1 is 1,250 of Raziel's health, and one health unit is 100,000 */
#define STRIKE_DAMAGE       60          /* his data: 5 */
#define STRIKE_NEAR_DAMAGE  45          /* nearer than STRIKE_FAR */
#define STRIKE_FAR          350
#define PUSH                260         /* the root motion of Raziel's clip 125, the light hit */
#define PUSH_MS             300         /* the length of his clip 56, the heavy hit */
#define PUSH_ROOM           200         /* his body and one step of the push */
#define STRIKE_TURN         8           /* frames: the sphere opens at frame 10 */
#define EVADE_SPEED         8192        /* the side jump at two times its speed */
#define EVADE_SLIDE         88          /* units a frame at EVADE_START: with the clip's, 900 in an evade */
#define EVADE_START         3           /* the keys of the side jumps: their rows' first, */
#define EVADE_END           24          /* and their end */
#define EVADE_ROOM          350         /* his body (236) and a slide at 30 frames a second */
#define HIT_INTERVAL        4950        /* ms between two reactions, as RONINBSS_Message, and after a blindness */
#define FALL_DISTANCE       300         /* less than a step of the arena (320) */
#define DOWN_A_STEP         300         /* and the shared 100: more than a step */
#define MARKER_RANGE        300         /* he is at a marker */
#define FIRE_CHANCE         50          /* morlock's fireChance */
#define SHOT_NEAR           1000        /* on his level: nearer, and it bursts beside Raziel at once */
#define LOOKS_AT            682         /* 60 degrees, as in MON_ShouldIEvade: one of the two sees the other */
#define DODGE_NEAR          1700        /* a bolt from nearer hits him before he is out of its way */
#define DODGE_CHANCE        90
#define DODGE_SHOT_CHANCE   50          /* the shot after a dodge */
#define AIR_HEIGHT          300         /* over the floor: more than this is in the air */
#define ROUTE_MS            200         /* between two looks for his way */
#define ROUTE_TURN          512         /* 45 degrees: more, and he turns on the spot */

#define VOICE_LAUGH         231

/* The keys of CLIP_DEATH where he stands with his arms spread */
#define TURN_POSE           40
#define TURN_END            65

/* mv->mvFlags */
#define EVADES              0x40000000

/* The pictures of the arena's falling water (terrain group CHUTE) and of its
 * surface, at the top of video memory. Each repeats after FLOW_ROWS rows. The
 * scratch place is the one that no unit and no part of Turel uses. */
#define CHUTE               9
#define FLOW_WIDTH          16
#define FLOW_ROWS           63
#define FLOW_SCRATCH_X      544
#define FLOW_SCRATCH_Y      189

static const struct
{
    short x;
    short speed;        /* rows in a second */
} flow[] = { { 528, 60 }, { 544, 60 }, { 512, 15 } };

int turel_hits_raziel(CollideInfo *collideInfo)
{
    return (((HSphere *)collideInfo->prim0)->id == 9) && (collideInfo->type1 == 1) && (collideInfo->inst1 == gameTrackerX.playerInstance) &&
           (((HSphere *)collideInfo->prim1)->id == 8);
}

void turel_start_push(Instance *instance, CollideInfo *collideInfo)
{
    TurelVars *vars;
    Instance *raziel;

    vars = turel_vars(instance);

    raziel = gameTrackerX.playerInstance;

    if ((turel_hits_raziel(collideInfo) != 0) && (INSTANCE_Query(raziel, queryInvincible) == 0))
    {
        vars->push.x = raziel->position.x - instance->position.x;
        vars->push.y = raziel->position.y - instance->position.y;
        vars->push.z = 0;

        MATH3D_Normalize(&vars->push);

        vars->pushTime = MON_GetTime(instance);
        vars->pushLeft = PUSH;
    }
}

static int can_fire(Instance *instance)
{
    return turel_vars(instance)->fireTime <= MON_GetTime(instance);
}

static int on_his_level(Instance *instance)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    if (mv->enemy == NULL)
    {
        return 1;
    }

    return abs(mv->enemy->instance->position.z - instance->position.z) <= turel_tune(instance)->levelHeight;
}

static int enemy_keeps_moving(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;
    TurelTune *tune;
    Instance *enemy;
    long dist;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    tune = turel_tune(instance);

    if (mv->enemy == NULL)
    {
        return 0;
    }

    enemy = mv->enemy->instance;

    dist = MATH3D_LengthXY(enemy->position.x - vars->lastSeen.x, enemy->position.y - vars->lastSeen.y);

    vars->lastSeen = enemy->position;

    if ((dist << 12) <= (tune->screamSpeed * gameTrackerX.timeMult))
    {
        vars->screamTime = MON_GetTime(instance) + (tune->screamFrames * FRAME_MS);
    }

    return vars->screamTime <= MON_GetTime(instance);
}

/* A gliding or jumping Raziel, over the floor under him */
static int enemy_in_air(Instance *instance)
{
    MonsterVars *mv;
    Position from;
    Position to;

    mv = (MonsterVars *)instance->extraData;

    if (mv->enemy == NULL)
    {
        return 0;
    }

    from = mv->enemy->instance->position;
    to = from;

    from.z += AIR_HEIGHT;
    to.z -= AIR_HEIGHT;

    return port_uncut_turel_line(STREAM_GetLevelWithID(instance->currentStreamUnitID), &from, &to, 1) == 0;
}

void turel_play_clip(Instance *instance, int clip, int key, int blend, int speed)
{
    MonsterVars *mv;
    int i;

    mv = (MonsterVars *)instance->extraData;

    for (i = 0; i < mv->subAttr->numSections; i++)
    {
        G2EmulationInstanceSwitchAnimationAlpha(instance, i, clip, key, blend, 1, 0);
        G2EmulationInstanceSetAnimSpeed(instance, i, speed);
    }

    mv->anim = NULL;

    mv->mvFlags |= 0x4000000;

    instance->anim.section[0].callback = MON_AnimCallback;
    instance->anim.section[0].callbackData = instance;
}

void turel_set_speed(Instance *instance, int speed)
{
    int i;

    for (i = 0; i < ((MonsterVars *)instance->extraData)->subAttr->numSections; i++)
    {
        G2EmulationInstanceSetAnimSpeed(instance, i, speed);
    }
}

void turel_say(int voice)
{
    if (VOICEXA_IsPlaying() == 0)
    {
        LOAD_PlayXA(voice);
    }
}

/* The water falls while it shows, as the disc's waterfalls: 2 rows in a
 * frame. The disc moves such a picture with copies of it in video memory
 * (PIPE3D_AnimateTerrainTextures), and Turel's textures leave no place for
 * those here. So the picture turns in its own place. */
static void flow_water(Instance *instance, TurelVars *vars)
{
    Terrain *terrain;
    RECT rect;
    int now;
    int rows;
    int i;

    terrain = STREAM_GetLevelWithID(instance->currentStreamUnitID)->terrain;

    now = MON_GetTime(instance);

    for (i = 0; (i < terrain->numBSPTrees) && (terrain->BSPTreeArray[i].ID != CHUTE); i++)
    {
    }

    if ((i < terrain->numBSPTrees) && (!(terrain->BSPTreeArray[i].flags & 0x1)))
    {
        for (i = 0; i < (int)(sizeof(flow) / sizeof(flow[0])); i++)
        {
            rows = (((now * flow[i].speed) / 1000) - ((vars->flowTime * flow[i].speed) / 1000)) % FLOW_ROWS;

            if (rows > 0)
            {
                setRECT(&rect, flow[i].x, 0, FLOW_WIDTH, FLOW_ROWS);
                MoveImage(&rect, FLOW_SCRATCH_X, FLOW_SCRATCH_Y);

                setRECT(&rect, FLOW_SCRATCH_X, FLOW_SCRATCH_Y + rows, FLOW_WIDTH, FLOW_ROWS - rows);
                MoveImage(&rect, flow[i].x, 0);

                setRECT(&rect, FLOW_SCRATCH_X, FLOW_SCRATCH_Y, FLOW_WIDTH, rows);
                MoveImage(&rect, flow[i].x, FLOW_ROWS - rows);
            }
        }
    }

    vars->flowTime = now;
}

/* How far he looks past a place. MON_FacingOffset does not wrap at heading 0,
 * which is along the pit. */
static int turned_from(Instance *instance, Position *place)
{
    return abs(AngleDiff(instance->rotation.z, MATH3D_AngleFromPosToPos(&instance->position, place)));
}

/* A plain bolt can make Turel dodge: one roll for each. A charged one never
 * does, or nothing could beat him. */
static void dodge_bolt(Instance *instance, Instance *bolt)
{
    MonsterVars *mv;
    TurelVars *vars;
    Instance *raziel;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    if ((bolt == NULL) || (bolt->instanceID == vars->boltID))
    {
        return;
    }

    vars->boltID = bolt->instanceID;

    raziel = mv->enemy->instance;

    if ((turned_from(raziel, &instance->position) <= LOOKS_AT) && (turned_from(instance, &raziel->position) <= LOOKS_AT) && (turel_is_charged(bolt) == 0) &&
        (mv->enemy->distance >= DODGE_NEAR) && (!(mv->mvFlags & (EVADES | 0x4))) &&
        ((instance->currentMainState == MONSTER_STATE_PURSUE) || (instance->currentMainState == MONSTER_STATE_COMBAT)) && ((rand() % 100) < DODGE_CHANCE))
    {
        /* the evade of MON_Combat, which starts it only near Raziel */
        MON_SwitchStateDoEntry(instance, MONSTER_STATE_COMBAT);

        MON_PlayAnim(instance, MON_ChooseEvadeMove(instance), 1);

        mv->mvFlags |= EVADES | 0x20000;

        mv->auxFlags |= TUREL_DODGE;
    }
}

/* What Raziel does with his bolts. In the frame in which he starts to aim at
 * Turel, the number that decides on a shot, a strike and an evade is new. */
static void answer_raziel(Instance *instance, Instance *bolt)
{
    MonsterVars *mv;
    Instance *raziel;

    mv = (MonsterVars *)instance->extraData;

    /* a hit, a throw or a script ended the evade */
    if ((!(mv->mvFlags & EVADES)) || ((mv->mvFlags & 0x4)))
    {
        mv->auxFlags &= ~TUREL_DODGE;
    }

    if (mv->enemy == NULL)
    {
        return;
    }

    raziel = mv->enemy->instance;

    if ((turned_from(raziel, &instance->position) > LOOKS_AT) || (!(INSTANCE_Query(raziel, queryMode) & 0x20000)))
    {
        mv->auxFlags &= ~TUREL_AIMED_AT;
    }
    else if (!(mv->auxFlags & TUREL_AIMED_AT))
    {
        mv->auxFlags |= TUREL_AIMED_AT;

        mv->chance = rand() % 100;
    }

    dodge_bolt(instance, bolt);
}

/* A push that is fast at first and then slower, as MON_SetUpKnockBack gives a
 * monster. Not into a wall. */
static void push_raziel(Instance *instance, TurelVars *vars)
{
    Instance *raziel;
    Position from;
    Position to;
    int time;
    int step;

    raziel = gameTrackerX.playerInstance;

    time = PUSH_MS - (MON_GetTime(instance) - vars->pushTime);

    if (time < 0)
    {
        time = 0;
    }

    step = vars->pushLeft;

    vars->pushLeft = (PUSH * time * time) / (PUSH_MS * PUSH_MS);

    step -= vars->pushLeft;

    from = raziel->position;
    from.z += CHEST;

    to = from;
    to.x += (vars->push.x * PUSH_ROOM) / 4096;
    to.y += (vars->push.y * PUSH_ROOM) / 4096;

    if (port_uncut_turel_line(STREAM_GetLevelWithID(raziel->currentStreamUnitID), &from, &to, 1) != 0)
    {
        vars->pushLeft = 0;
        return;
    }

    raziel->position.x += (vars->push.x * step) / 4096;
    raziel->position.y += (vars->push.y * step) / 4096;
}

void MORBOSS_Process(Instance *instance, GameTracker *gameTracker)
{
    MonsterVars *mv;
    TurelVars *vars;
    Instance *bolt;

    /* both are newer than Turel, so they moved before him in this frame */
    bolt = turel_find_in_flight(gameTrackerX.playerInstance);

    turel_meet_bolt(turel_find_in_flight(instance), bolt);

    answer_raziel(instance, bolt);

    MonsterProcess(instance, gameTracker);

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    flow_water(instance, vars);

    if (vars->pushLeft != 0)
    {
        push_raziel(instance, vars);
    }

    /* the script's first part, in the state that it holds him in */
    if ((!(mv->mvFlags & 0x200000)) && (G2EmulationInstanceQueryAnimation(instance, 0) == CLIP_DEATH) && (G2EmulationInstanceQueryFrame(instance, 0) >= TURN_END))
    {
        turel_play_clip(instance, CLIP_DEATH, TURN_POSE, CLIP_BLEND, 4096);
    }
}

static void MORBOSS_Collide(Instance *instance, GameTracker *gameTracker)
{
    CollideInfo *collideInfo;

    collideInfo = (CollideInfo *)instance->collideInfo;

    turel_start_push(instance, collideInfo);

    if (collideInfo->type1 == 3)
    {
        turel_hit_pillar(instance, collideInfo->bspID);
    }

    if (turel_falls_flat(instance, collideInfo) != 0)
    {
        return;
    }

    MonsterCollide(instance, gameTracker);
}

static void MORBOSS_Init(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;
    TurelTune *tune;

    MON_DefaultInit(instance);

    mv = (MonsterVars *)instance->extraData;

    /* a throw that did not end leaves its own in his object */
    mv->subAttr->downOnGroundOffset = DOWN_ON_GROUND;

    tune = turel_tune(instance);

    instance->collideFunc = MORBOSS_Collide;
    instance->processFunc = MORBOSS_Process;

    vars = (TurelVars *)MEMPACK_Malloc(sizeof(TurelVars), MEMORY_TYPE_MORBOSSDATA);

    mv->extraVars = vars;

    memset(vars, 0, sizeof(*vars));

    vars->screamTime = MON_GetTime(instance) + (tune->screamFrames * FRAME_MS);
    vars->fireTime = MON_GetTime(instance) + SHOT_MS;

    mv->guardRange = 0;

    /* the reward scene's soul is his only one */
    mv->soulJuice = 0;

    RAZIEL_SetInteractiveMusic(SOUND_MODIFIER_BOSS_LOADED, 1);
}

static void MORBOSS_CleanUp(Instance *instance)
{
    MEMPACK_Free((char *)turel_vars(instance));

    RAZIEL_SetInteractiveMusic(SOUND_MODIFIER_BOSS_LOADED, 0);

    MON_CleanUp(instance);
}

/* The retail bosses' answer to a hit that does no damage. MonsterProcess
 * calls it with no hit in each frame. In the water that makes the smoke and
 * darkens his skin, at the pace of the PSX's frames. */
static void MORBOSS_DamageEffect(Instance *instance, evFXHitData *data)
{
    SVector location;
    int ticks;

    if (data != NULL)
    {
        location = data->location;

        FX_MakeHitFX(&location);

        SOUND_Play3dSound(&instance->position, 21, 650, 80, 15500);
    }
    else if (((MonsterVars *)instance->extraData)->causeOfDeath == MONSTER_CAUSEOFDEATH_WATER)
    {
        for (ticks = port_game_ticks(&turel_vars(instance)->burnTicks); ticks > 0; ticks--)
        {
            MON_DamageEffect(instance, NULL);
        }
    }
}

/* Raziel can lock on to him while he lives, and never finds him stunned or
 * grabbable */
static unsigned long MORBOSS_Query(Instance *instance, unsigned long query)
{
    MonsterVars *mv;
    unsigned long ret;

    mv = (MonsterVars *)instance->extraData;

    ret = MonsterQuery(instance, query);

    if ((query == queryHitState) && (ret != 0x40000000) && (!(mv->mvFlags & 0x200000)))
    {
        ret = 0x1000000;
    }

    return ret;
}

static void MORBOSS_Message(Instance *instance, unsigned long message, unsigned long data)
{
    MonsterVars *mv;
    TurelVars *vars;
    MonsterSaveInfo *saved;
    Instance *source;
    int laughs;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    /* nothing takes him out of his death, but he swims before he dies */
    if (((mv->mvFlags & 0x200000)) && ((message != 0x1000017) || (data != 0) || ((mv->auxFlags & TUREL_DEAD))))
    {
        MonsterMessage(instance, message, data);
        return;
    }

    switch (message)
    {
    case 0x100007:
        saved = (MonsterSaveInfo *)((evControlSaveDataData *)data)->data;

        /* the age is an index in his data, which has one entry. Old saves have 3 */
        saved->age = 0;

        saved->auxFlags &= ~(TUREL_THROWN | TUREL_RECOVER);

        /* the clip that ends these states is not in a save */
        if ((saved->state == MONSTER_STATE_FALL) || (saved->state == MONSTER_STATE_LANDONFEET))
        {
            saved->state = MONSTER_STATE_COMBAT;
        }

        break;
    case 0x1000019:
        return;
    case 0x1000002:
    case 0x100000A:
        /* with data it is the grab or the impale itself */
        if (data != 0)
        {
            return;
        }

        break;
    case 0x1000023:
        if (data != 0x1000)
        {
            return;
        }

    case 0x1000000:
    case 0x100001F:
    case 0x1000021:
        /* a plain bolt sends both of these, the plain force the second. They do not stop his shot */
        if ((instance->currentMainState == MONSTER_STATE_PROJECTILE) && (!(mv->auxFlags & TUREL_SCREAM)) &&
            ((message == 0x1000021) || ((message == 0x1000000) && (((evMonsterHitData *)data)->power == 0))))
        {
            return;
        }

        /* his health is gone in one hit of the Reaver or of a constrict */
        laughs = (message != 0x1000000) || (((evMonsterHitData *)data)->power >= mv->maxHitPoints);

        if (laughs != 0)
        {
            instance->constrictAngle = 0;
        }

        if (((mv->auxFlags & TUREL_RECOVER)) || (MON_GetTime(instance) < vars->hitTime))
        {
            return;
        }

        vars->hitTime = MON_GetTime(instance) + HIT_INTERVAL;

        if (laughs != 0)
        {
            /* not blind, and no scream in place of his next shot */
            mv->auxFlags &= ~(TUREL_BLIND | TUREL_SCREAM);

            MON_SwitchStateDoEntry(instance, MONSTER_STATE_STUNNED);
            return;
        }

        /* no damage: the flinch only */
        ((evMonsterHitData *)data)->power = 0;
        break;
    case 0x40009:
    case 0x80001:
    case 0x80002:
    case 0x80003:
    case 0x80004:
    case 0x80005:
    case 0x80008:
        return;
    case 0x80006:
        /* one cast after the other would keep him blind */
        if (MON_GetTime(instance) < vars->blindTime)
        {
            return;
        }

        /* he would stay in the air */
        if ((instance->currentMainState == MONSTER_STATE_THROWN) || (instance->currentMainState == MONSTER_STATE_IMPACT) ||
            (instance->currentMainState == MONSTER_STATE_FALL))
        {
            return;
        }

        MON_MonsterGlow(instance, 0xFFFFFF, 70, 10, 20);

        mv->auxFlags |= TUREL_BLIND;

        MON_SwitchStateDoEntry(instance, MONSTER_STATE_STUNNED);
        return;
    case 0x1000017:
        if (data == 1)
        {
            turel_play_clip(instance, CLIP_DEATH, 0, CLIP_BLEND, 4096);
            return;
        }

        if ((data == 2) || ((mv->mvFlags & 0x200000)))
        {
            mv->damageType = 0x10;

            mv->auxFlags &= ~(TUREL_THROWN | TUREL_RECOVER | TUREL_SCREAM);

            if (data == 0)
            {
                mv->auxFlags |= TUREL_DEAD;
            }

            MON_SwitchStateDoEntry(instance, MONSTER_STATE_GENERALDEATH);
        }

        break;
    case 0x100001D:
    case 0x100001E:
        source = (Instance *)data;

        if (message == 0x100001E)
        {
            turel_throw_along(instance, &source->oldPos, &source->position);
        }
        else if (source->LinkParent != NULL)
        {
            /* away from the one who holds the Reaver */
            turel_throw_along(instance, &source->LinkParent->position, &instance->position);
        }

        mv->auxFlags |= TUREL_THROWN | TUREL_RECOVER;

        MON_SwitchStateDoEntry(instance, MONSTER_STATE_THROWN);
        return;
    }

    MonsterMessage(instance, message, data);
}

static void MORBOSS_Idle(Instance *instance)
{
    MonsterVars *mv;
    int timeToFire;
    int movesTooMuch;

    mv = (MonsterVars *)instance->extraData;

    /* A script holds him (STOPCONTROL) until its camera ends and Raziel has
     * control. The fight's last scene stops him one frame before its camera. */
    if (((mv->mvFlags & 0x4)) && (theCamera.mode != 5) && (!(gameTrackerX.gameFlags & 0x10)))
    {
        mv->mvFlags &= ~0x4;
    }

    if ((mv->mvFlags & 0x4))
    {
        MON_Idle(instance);
        return;
    }

    timeToFire = can_fire(instance);

    movesTooMuch = enemy_keeps_moving(instance);

    if (((mv->behaviorState == 7) && ((mv->guardRange + 100) < MATH3D_LengthXYZ(instance->position.x - instance->intro->position.x, instance->position.y - instance->intro->position.y, instance->position.z - instance->intro->position.z))) || (on_his_level(instance) != 0) || (turel_shot_is_clear(instance) != 0))
    {
        mv->behaviorState = 0;

        MON_SwitchState(instance, MONSTER_STATE_PURSUE);
    }
    else if ((movesTooMuch != 0) && (timeToFire != 0) && (enemy_in_air(instance) == 0))
    {
        mv->auxFlags |= TUREL_SCREAM;

        MON_SwitchState(instance, MONSTER_STATE_PROJECTILE);
    }
    else
    {
        MON_Idle(instance);
        return;
    }

    MON_DefaultQueueHandler(instance);
}

/* Raziel is so far in front of him that a shot can fly, and nothing is between them */
static int in_shot_range(Instance *instance)
{
    MonsterIR *enemy;

    enemy = ((MonsterVars *)instance->extraData)->enemy;

    return (enemy != NULL) && (enemy->distance >= SHOT_NEAR) && (abs(enemy->relativePosition.x) <= -enemy->relativePosition.y) && (turel_shot_is_clear(instance) != 0);
}

/* MON_Pursue with his own way in place of the shared planner's. Returns 0
 * when he has none. */
static int chase(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;
    Position *target;
    long range;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    if (mv->enemy == NULL)
    {
        return 0;
    }

    if (vars->routeTime <= MON_GetTime(instance))
    {
        vars->routeTime = MON_GetTime(instance) + ROUTE_MS;

        vars->way = port_uncut_turel_route(instance, mv->enemy->instance, &vars->next);
    }

    mv->subAttr->downOnGroundOffset = DOWN_ON_GROUND;

    if (vars->way == TUREL_NO_WAY)
    {
        return 0;
    }

    if (MON_ShouldIFireAtTarget(instance, mv->enemy) != 0)
    {
        MON_SwitchState(instance, MONSTER_STATE_PROJECTILE);

        MON_DefaultQueueHandler(instance);
        return 1;
    }

    /* It tells of a step in front of him, also when the ramp goes up there.
     * His way has none, and fallDistance keeps him from walking off one. */
    MON_GroundMoveQueueHandler(instance);

    /* a message changed his state */
    if ((mv->mvFlags & 0x1))
    {
        return 1;
    }

    target = &mv->enemy->instance->position;

    mv->lookAtPos = target;

    range = mv->subAttr->combatAttributes->combatRange - 200;

    if (mv->enemy->distance < range)
    {
        MON_SwitchState(instance, MONSTER_STATE_COMBAT);
    }
    else if ((MATH3D_LengthXY(target->x - instance->position.x, target->y - instance->position.y) < range) ||
             ((vars->way == TUREL_WAY_NEAR) && (MATH3D_LengthXY(vars->next.x - instance->position.x, vars->next.y - instance->position.y) < MARKER_RANGE)))
    {
        /* Raziel is over him, or where he can't go */
        MON_PlayCombatIdle(instance, 2);

        MON_TurnToPosition(instance, target, mv->subAttr->speedPivotTurn);
    }
    else if (turned_from(instance, &vars->next) > ROUTE_TURN)
    {
        MON_PlayCombatIdle(instance, 2);

        MON_TurnToPosition(instance, &vars->next, mv->subAttr->speedPivotTurn);
    }
    else
    {
        if (vars->way == TUREL_WAY_DOWN)
        {
            mv->subAttr->downOnGroundOffset = DOWN_A_STEP;
        }

        MON_PlayAnimIfNotPlaying(instance, MONSTER_ANIM_RUN, 2);

        MON_MoveToPosition(instance, &vars->next, mv->subAttr->speedRunTurn);
    }

    return 1;
}

static void MORBOSS_Pursue(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;
    int movesTooMuch;
    int inAir;
    int outOfReach;

    mv = (MonsterVars *)instance->extraData;

    vars = turel_vars(instance);

    if (!(mv->mvFlags & 0x4))
    {
        movesTooMuch = enemy_keeps_moving(instance);

        inAir = enemy_in_air(instance);

        mv->behaviorState = 0;

        mv->mvFlags &= ~0x20;

        outOfReach = (inAir != 0) || (vars->way == TUREL_WAY_NEAR) || (on_his_level(instance) == 0);

        if ((can_fire(instance) != 0) && ((outOfReach != 0) || (in_shot_range(instance) != 0)))
        {
            if ((outOfReach != 0) && (movesTooMuch != 0) && (inAir == 0))
            {
                mv->auxFlags |= TUREL_SCREAM;

                MON_SwitchState(instance, MONSTER_STATE_PROJECTILE);

                MON_DefaultQueueHandler(instance);
                return;
            }

            /* MON_ShouldIFireAtTarget reads this */
            mv->mvFlags |= 0x20;
        }

        if (chase(instance) != 0)
        {
            return;
        }
    }

    MON_Pursue(instance);
}

static void MORBOSS_StunnedEntry(Instance *instance)
{
    MonsterVars *mv;
    TurelVars *vars;
    TurelTune *tune;
    MonsterAttributes *ma;

    mv = (MonsterVars *)instance->extraData;

    ma = (MonsterAttributes *)instance->data;

    vars = turel_vars(instance);

    tune = turel_tune(instance);

    if (!(mv->auxFlags & TUREL_BLIND))
    {
        vars->stunEnd = MON_GetTime(instance) + (tune->laughFrames * FRAME_MS);

        MON_PlayAnimFromList(instance, ma->auxAnimList, 1, 2);

        turel_say(VOICE_LAUGH);
    }
    else
    {
        vars->stunEnd = MON_GetTime(instance) + (tune->blindFrames * FRAME_MS);

        vars->blindTime = vars->stunEnd + HIT_INTERVAL;

        MON_PlayAnimFromList(instance, ma->auxAnimList, 0, 1);

        mv->auxFlags &= ~TUREL_BLIND;
    }
}

static void MORBOSS_Stunned(Instance *instance)
{
    if (turel_vars(instance)->stunEnd <= MON_GetTime(instance))
    {
        MON_SwitchState(instance, MONSTER_STATE_COMBAT);
    }

    MON_DefaultQueueHandler(instance);
}

/* MON_HitEntry with no knock-back, as RONINBSS_HitEntry */
static void MORBOSS_HitEntry(Instance *instance)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    if (mv->enemy != NULL)
    {
        mv->enemy->mirConditions |= 0x400;
    }

    mv->mvFlags |= 0x10000;

    MON_PlayAnim(instance, MONSTER_ANIM_HIT1, 1);

    mv->mode = 0x8000;
}

/* Until the hit animation ends nothing runs, not even the message queue */
static void MORBOSS_Hit(Instance *instance)
{
    if ((instance->flags2 & 0x10))
    {
        if (rand() < (0x7FFF / turel_tune(instance)->laughOdds))
        {
            MON_SwitchState(instance, MONSTER_STATE_STUNNED);
        }
        else
        {
            MON_SwitchState(instance, MONSTER_STATE_COMBAT);
        }

        MON_DefaultQueueHandler(instance);
    }
}

/* The side jump moves him 311 units in 0.77 s. His body is 236 wide from
 * its middle, so that evades nothing. It plays at two times its speed, and
 * he slides to the same side while it plays. The slide is fast at first and
 * then slower, as the Turelim's evade. An evade can start in the frame that
 * ends the one before, so each frame sets the speed, and the slide follows the
 * clip. There is no slide into a wall: it can carry him through a pillar. */
static void MORBOSS_Combat(Instance *instance)
{
    MonsterVars *mv;
    MonsterCombatAttributes *combat;
    MonsterAttackAttributes *strike;
    Position from;
    Position to;
    int slide;
    int clipEnds;
    short range;
    short heading;

    mv = (MonsterVars *)instance->extraData;

    combat = mv->subAttr->combatAttributes;

    /* a hit can end a scream, and then his next shot is not one */
    mv->auxFlags &= ~(TUREL_RECOVER | TUREL_SCREAM);

    range = combat->combatRange;

    clipEnds = (instance->flags2 & 0x12) != 0;

    /* the end of a dodge */
    if (((mv->auxFlags & TUREL_DODGE)) && (clipEnds != 0))
    {
        mv->auxFlags &= ~TUREL_DODGE;

        if (((rand() % 100) < DODGE_SHOT_CHANCE) && (turel_shot_is_clear(instance) != 0))
        {
            MON_SwitchState(instance, MONSTER_STATE_PROJECTILE);

            MON_DefaultQueueHandler(instance);
            return;
        }
    }

    /* an evade takes him out of his range, and MON_Combat ends it there */
    if (((mv->mvFlags & EVADES)) && (clipEnds == 0))
    {
        combat->combatRange = 0x7FFF;
    }

    if (mv->enemy != NULL)
    {
        strike = &((MonsterAttributes *)instance->data)->attackAttributesList[(int)combat->attackList[0]];

        strike->attackRange = STRIKE_RANGE;

        if (mv->enemy->distance < STRIKE_RANGE)
        {
            strike->attackRange = (mv->enemy->distance > STRIKE_NEAR) ? (short)mv->enemy->distance : STRIKE_NEAR;
        }

        strike->damage = (mv->enemy->distance < STRIKE_FAR) ? STRIKE_NEAR_DAMAGE : STRIKE_DAMAGE;
    }

    MON_Combat(instance);

    combat->combatRange = range;

    if (!(mv->mvFlags & EVADES))
    {
        return;
    }

    turel_set_speed(instance, EVADE_SPEED);

    slide = (EVADE_SLIDE * (EVADE_END - G2EmulationInstanceQueryFrame(instance, 0))) / (EVADE_END - EVADE_START);

    heading = instance->rotation.z;

    /* out of the way of a bolt, also when he does not look straight at Raziel yet */
    if (((mv->auxFlags & TUREL_DODGE)) && (mv->enemy != NULL))
    {
        instance->rotation.z = MATH3D_AngleFromPosToPos(&instance->position, &mv->enemy->instance->position);
    }

    /* to his left or right, as MON_ChooseCombatMove turns for a jump */
    instance->rotation.z += (MON_AnimPlaying(instance, MONSTER_ANIM_EVADELEFT) != 0) ? 1024 : -1024;

    PhysicsSetVelFromRot(instance, &instance->rotation, EVADE_ROOM);

    from = instance->position;
    from.z += CHEST;

    to = from;
    to.x += instance->xVel;
    to.y += instance->yVel;

    if (port_uncut_turel_line(STREAM_GetLevelWithID(instance->currentStreamUnitID), &from, &to, 1) != 0)
    {
        slide = 0;
    }

    PhysicsSetVelFromRot(instance, &instance->rotation, slide);

    instance->rotation.z = heading;

    instance->xAccl = 0;
    instance->yAccl = 0;
    instance->zAccl = 0;

    MON_ApplyPhysics(instance);

    turel_stop(instance);
}

static MonsterStateChoice MORBOSS_StateChoiceTable[] =
{
    {MONSTER_STATE_IDLE, {MON_IdleEntry, MORBOSS_Idle}},
    {MONSTER_STATE_PURSUE, {MON_PursueEntry, MORBOSS_Pursue}},
    {MONSTER_STATE_COMBAT, {MON_CombatEntry, MORBOSS_Combat}},
    {MONSTER_STATE_PROJECTILE, {MORBOSS_ProjectileEntry, MORBOSS_Projectile}},
    {MONSTER_STATE_STUNNED, {MORBOSS_StunnedEntry, MORBOSS_Stunned}},
    {MONSTER_STATE_HIT, {MORBOSS_HitEntry, MORBOSS_Hit}},
    {MONSTER_STATE_MISSILEHIT, {MORBOSS_HitEntry, MORBOSS_Hit}},
    {MONSTER_STATE_THROWN, {MORBOSS_ThrownEntry, MORBOSS_Thrown}},
    {MONSTER_STATE_IMPACT, {MORBOSS_ImpactEntry, MON_Impact}},
    {MONSTER_STATE_FALL, {MORBOSS_FallEntry, MORBOSS_Fall}},
    {MONSTER_STATE_LANDONFEET, {MORBOSS_LandOnFeetEntry, MORBOSS_LandOnFeet}},
    {MONSTER_STATE_GENERALDEATH, {MORBOSS_GeneralDeathEntry, MORBOSS_GeneralDeath}},
    {-1, {NULL, NULL}}
};

static MonsterFunctionTable MORBOSS_FunctionTable =
{
    MORBOSS_Init,
    MORBOSS_CleanUp,
    MORBOSS_DamageEffect,
    MORBOSS_Query,
    MORBOSS_Message,
    MORBOSS_StateChoiceTable,
    monVersion,
    OVERLAY_BUILD_DATE
};

void port_uncut_turel_bind(Object *object)
{
    MonsterAttributes *attributes;
    int i;

    attributes = (MonsterAttributes *)object->data;

    if ((attributes == NULL) || (attributes->whatAmI != TUREL_TYPE) || (attributes->tunData == NULL) || (object->numAnims <= CLIP_DEATH) || (object->relocModule != NULL) || (!port_has_flag("-uncut")))
    {
        return;
    }

    /* The Lost Levels' object has the module flag and no module. With the
     * flag, MonsterTranslateAnim drops the object's data, and MEMPACK moves
     * the module pointer with the object. Without it the table is resident,
     * as those of functionChoiceTable are. */
    object->oflags &= ~0x8000000;

    object->relocModule = &MORBOSS_FunctionTable;

    /* the game then loads the sound bank of his object's name */
    object->oflags2 |= 0x800000;

    for (i = 0; i < attributes->numAttackAttributes; i++)
    {
        if (attributes->attackAttributesList[i].attackHeight == 0)
        {
            attributes->attackAttributesList[i].attackHeight = STRIKE_HEIGHT;
            attributes->attackAttributesList[i].attackRange = STRIKE_RANGE;
            attributes->attackAttributesList[i].turnFrames = STRIKE_TURN;
        }
    }

    for (i = 0; i < attributes->numMissiles; i++)
    {
        attributes->missileList[i].fireChance = FIRE_CHANCE;
    }

    for (i = 0; i < attributes->numSubAttributes; i++)
    {
        attributes->subAttributesList[i]->fallDistance = FALL_DISTANCE;
        attributes->subAttributesList[i]->downOnGroundOffset = DOWN_ON_GROUND;
    }

    printf("[rewraithed] -uncut: Turel (morboss) bound to C\n");
}
