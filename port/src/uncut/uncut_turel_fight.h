/*
 * -uncut: Turel's fight, what its files share. The game sees port/include/uncut_turel.h only.
 *
 *  - uncut_turel.c: his function table, his messages, and the states without a file of their own
 *  - uncut_turel_shot.c: his projectile, its burst, the Reaver's pull, and his scream
 *  - uncut_turel_throw.c: the charged Reaver, the pillars, and his flight from the hit to the roar
 *  - uncut_turel_death.c: the swim, the fall and the burnt body
 */
#ifndef REWRAITHED_UNCUT_TUREL_FIGHT_H
#define REWRAITHED_UNCUT_TUREL_FIGHT_H

#include "uncut_turel.h"
#include "Game/COLLIDE.h"
#include "Game/MONSTER/MONSTER.h"

#define REAVER_CHARGED      9           /* ReaverData.CurrentReaver with Turel's projectile */
#define VOICE_SCREAM        198
#define DOWN_ON_GROUND      150
#define CHEST               300         /* the height of a line to a wall: a step is higher */
#define TUREL_SOUND_DISTANCE 14000      /* as his clips' (uncut_turel_scene.c) */
#define SHOT_MS             3000        /* between two shots (his data: 3,960) */

/* keylist indices of the clips that have no MonsterAnim row */
#define CLIP_FALL_FLAT      10
#define CLIP_GET_UP         11
#define CLIP_DEATH          12
#define CLIP_BLEND          3           /* frames, as his strike's row */

/* mv->auxFlags */
#define TUREL_SCREAM        1           /* the projectile state is a scream */
#define TUREL_THROWN        2           /* the Reaver threw him: a pillar can break */
#define TUREL_BLIND         4           /* the next stun is the Sunlight Glyph's */
#define TUREL_RECOVER       8           /* from a throw to the end of his roar: no flinch */
#define TUREL_DEAD          16          /* the last part of his death */
#define TUREL_CRIED         32          /* his death cry played */
#define TUREL_DODGE         64          /* his evade is a dodge of a bolt */
#define TUREL_AIMED_AT      128         /* Raziel aimed at him in the last frame */

/* one frame of the tuning data on the monster's clock */
#define FRAME_MS            33

typedef struct TurelVars_
{
    Position lastSeen;
    unsigned long screamTime;
    unsigned long fireTime;
    unsigned long stunEnd;
    unsigned long hitTime;
    unsigned long routeTime;
    int way;
    Position next;
    unsigned long sinkTime;
    int sinkFrom;
    int sinkFloor;
    int flowTime;
    long burnTicks;
    unsigned long pushTime;
    int pushLeft;
    Normal push;
    long boltID;        /* the last bolt that he saw */
    int hips;           /* their place in the clip, to his back */
    unsigned long landTime;
    int slideX;
    int slideY;
    unsigned long blindTime;    /* the Sunlight Glyph does nothing before it */
} TurelVars;

typedef struct TurelTune_
{
    short laughOdds;
    short levelHeight;
    short shotRadius;
    short shotFromHeight;
    short shotToHeight;
    short laughFrames;
    short blindFrames;
    short screamSpeed;
    short screamFrames;
    short screamPower;
    short screamFrame;
    short throwSpeed;
    short throwRise;
    short fireFrames;
} TurelTune;

static inline TurelTune *turel_tune(Instance *instance)
{
    return (TurelTune *)((MonsterAttributes *)instance->data)->tunData;
}

static inline TurelVars *turel_vars(Instance *instance)
{
    return (TurelVars *)((MonsterVars *)instance->extraData)->extraVars;
}

static inline void turel_stop(Instance *instance)
{
    instance->xVel = 0;
    instance->yVel = 0;
    instance->zVel = 0;
}

/* --- uncut_turel.c --- */

/* MON_PlayAnimID for a clip with no row, one time from `key`. Speed 0 holds
 * that key. A blend does not advance at speed 0, so `blend` is 0 then. */
void turel_play_clip(Instance *instance, int clip, int key, int blend, int speed);

void turel_set_speed(Instance *instance, int speed);

/* A line would stop the one that plays, so it is not said then */
void turel_say(int voice);

/* A weapon's sphere is on Raziel's body, as in RONINBSS_Collide */
int turel_hits_raziel(CollideInfo *collideInfo);

/* Raziel goes away from Turel. A Raziel who was just hit takes no hit and no
 * push. */
void turel_start_push(Instance *instance, CollideInfo *collideInfo);

void MORBOSS_Process(Instance *instance, GameTracker *gameTracker);

/* --- uncut_turel_shot.c --- */

/* The newest projectile of `parent` in the air */
Instance *turel_find_in_flight(Instance *parent);

/* SoulReaverPost gives a bolt the look of its Reaver's type and 2 more */
int turel_is_charged(Instance *bolt);

/* His projectile and Raziel's bolt can pass each other in one frame at 30
 * frames a second. The collision sees only the end of the frame, so both go
 * back to where they were nearest, and the collision finds them there. */
void turel_meet_bolt(Instance *missile, Instance *bolt);

/* Nothing is between him and his enemy */
int turel_shot_is_clear(Instance *instance);

void MORBOSS_ProjectileEntry(Instance *instance);
void MORBOSS_Projectile(Instance *instance);

/* --- uncut_turel_throw.c --- */

/* A thrown Turel breaks the pillar that he hits, one in a throw, and drops there */
void turel_hit_pillar(Instance *instance, int bspID);

/* 1 for the floor under a Turel who falls or lies flat, which gets no answer of the game */
int turel_falls_flat(Instance *instance, CollideInfo *collideInfo);

/* the way from `from` to `to`, on the floor */
void turel_throw_along(Instance *instance, Position *from, Position *to);

void MORBOSS_ThrownEntry(Instance *instance);
void MORBOSS_Thrown(Instance *instance);
void MORBOSS_ImpactEntry(Instance *instance);
void MORBOSS_FallEntry(Instance *instance);
void MORBOSS_Fall(Instance *instance);
void MORBOSS_LandOnFeetEntry(Instance *instance);
void MORBOSS_LandOnFeet(Instance *instance);

/* --- uncut_turel_death.c --- */

void MORBOSS_GeneralDeathEntry(Instance *instance);
void MORBOSS_GeneralDeath(Instance *instance);

#endif
