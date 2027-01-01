/*
 * -uncut: Turel's evade (port/src/uncut/uncut_turel.c) over its whole length.
 *
 * The combat, the choice of the evade, the clip and the move are the game's
 * code (MONSTER, MONLIB, ANIMG2 and PHYSICS). turel_boss.c has fixtures for
 * them, so it can't see an evade that starts in the frame that ends the one
 * before. The clips have the length of his side jumps and no root motion, so
 * his way is the slide alone. The test does the steps of MonsterProcess
 * without the senses, which need a level.
 *
 * Also his way when the Reaver throws him (uncut_turel_throw.c), and a save of the fight.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Game/COLLIDE.h"
#include "Game/G2/ANIMG2.h"
#include "Game/G2/ANMG2ILF.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"

#include "uncut_turel.h"

enum
{
    IDLE, LEFT, RIGHT, CLIPS = 13,          /* the rows, and the clips of his object */
    KEYS = 24, FIRST_KEY = 3, BLEND = 3,    /* his side jumps, and their rows */
    FULL = 4096, FAST = 8192,
    FPS_60 = 2048,                          /* GameTracker.timeMult */
    RUNS = 0x1, NEAR = 0x8, ATTACKS = 0x800,    /* MonsterIR.mirConditions */
    DODGE = 0x40,                           /* MonsterVars.auxFlags */
    BOLT_SPEED = 344,                       /* units in 1/30 s */
    TOUCH = 236 + 105,                      /* his body and the bolt */
    DODGE_LEAST = 1700, DODGE_TURN = 682,
    PIVOT = 64,                             /* his turn in 1/30 s */
    EVADES = 0x40000000,
    RANGE = 700,                            /* his combat range */
    LONGEST = 80
};

/* His side jumps move him 288 from FIRST_KEY on, which these clips do not. With
 * the slide his evade is about 900. */
enum { SLIDE_LEAST = 590, SLIDE_MOST = 630 };

typedef struct
{
    int frames;
    int way;
    int step[LONGEST];
    int speed;
} Evade;

static struct
{
    G2AnimKeylist keylist;
    unsigned char *channels;
    unsigned char noChannels[4];
} clip;

static G2AnimKeylist *clips[CLIPS];
static G2AnimInterpInfo blend;
static Segment segment;
static Model model = {.numSegments = 1, .segmentList = &segment};
static Model *models[1] = {&model};
static MonsterAnim rows[3];
static char roles[46];
static MonsterAttackAttributes strike;
static MonsterCombatAttributes combat;
static MonsterSubAttributes sub;
static MonsterSubAttributes other;     /* memory behind his list, which has one entry */
static MonsterSubAttributes *subs[4] = {&sub, &other, &other, &other};
static short tune[14];     /* only the shot after a dodge reads it */
static MonsterAttributes attributes;
static Object object;
static Instance boss, raziel;
static MonsterIR enemy;
static MonsterVars mv;
static short facing;
static Level level;
static int wall;       /* a wall across x at this place, from the floor to 320, or 0 */
static void (*combatState)(Instance *instance);

char monVersion[] = "fixture";

void port_daylight_free(Instance *instance)
{
    (void)instance;
}

int port_has_flag(const char *name)
{
    return strcmp(name, "-uncut") == 0;
}

/* the pools of G2Anim_Install */
char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    (void)memType;
    return calloc(1, allocSize);
}

Level *STREAM_GetLevelWithID(long id)
{
    assert(id == boss.currentStreamUnitID);
    return &level;
}

void COLLIDE_PointAndWorld(PCollideInfo *pcollideInfo, Level *at)
{
    assert(at == &level);

    /* the line of a shot, which is not in this test */
    if (pcollideInfo->collideType == 3)
    {
        pcollideInfo->type = 3;
        return;
    }

    assert(pcollideInfo->collideType == 1);
    pcollideInfo->type = ((wall != 0) && (pcollideInfo->newPoint->vz < 320) &&
        ((pcollideInfo->oldPoint->vx < wall) != (pcollideInfo->newPoint->vx < wall))) ? 3 : 0;
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    assert((instance == &raziel) && (query == queryMode));
    return 0;
}

/* his init and his process are his own, without the game's part */
void __wrap_MON_DefaultInit(Instance *instance)
{
    assert(instance == &boss);
}

void RAZIEL_SetInteractiveMusic(int modifier, int action)
{
    (void)modifier; (void)action;
}

void __wrap_MonsterProcess(Instance *instance, GameTracker *gameTracker)
{
    assert((instance == &boss) && (gameTracker == &gameTrackerX));
    boss.flags2 &= ~0x12;
    G2EmulationInstancePlayAnimation(&boss);
    combatState(&boss);
}

/* the only projectile here is Raziel's bolt. The test does the touch. */
int CheckPhysObFamily(Instance *instance, unsigned short family)
{
    assert(family == 7);
    return instance->parent == &raziel;
}

/* nothing in this test impales him */
Intro *__wrap_MON_TestForTerrainImpale(Instance *instance, Terrain *terrain)
{
    assert((instance == &boss) && (terrain == level.terrain));
    return NULL;
}

void MON_DefaultQueueHandler(Instance *instance)
{
    assert(instance == &boss);
}

int port_fps_locked(void)
{
    return 0;
}

unsigned long SOUND_Play3dSound(Position *position, int sfxToneID, int pitch, int maxVolume, int minVolDist)
{
    (void)position; (void)sfxToneID; (void)pitch; (void)maxVolume; (void)minVolDist;
    return 0;
}

/* the best number for each roll of the dodge */
int __wrap_port_psx_rand(void)
{
    return 0;
}

/* no message comes to him */
void MON_IdleQueueHandler(Instance *instance)
{
    assert(instance == &boss);
}

/* the end of a blend comes here */
unsigned long INSTANCE_DefaultAnimCallback(G2Anim *anim, int sectionID, G2AnimCallbackMsg message, long messageDataA, long messageDataB, Instance *instance)
{
    (void)sectionID; (void)messageDataB;
    assert((anim == &boss.anim) && (instance == &boss) && (message == G2ANIM_MSG_SECTION_INTERPDONE));
    return messageDataA;
}

/* Turel at the origin in COMBAT, with Raziel 500 in front of him. Raziel looks
 * a bit past him, so that he evades to his right (`side` 1) or left (-1). */
static void setup(int side)
{
    MonsterStateChoice *choice;
    int i;

    gameTrackerX.playerInstance = NULL;
    clip.keylist = (G2AnimKeylist){.sectionCount = 1, .s0TailTime = 100, .keyCount = KEYS, .timePerKey = 100};

    for (i = 0; i < CLIPS; i++)
    {
        clips[i] = &clip.keylist;
    }

    for (i = 0; i < 3; i++)
    {
        rows[i] = (MonsterAnim){.playSpeed = FULL, .interpFrames = BLEND, .startFrame = FIRST_KEY, .index = {(char)i, -1, -1}};
    }

    memset(roles, IDLE, sizeof(roles));
    roles[MONSTER_ANIM_EVADELEFT] = LEFT;
    roles[MONSTER_ANIM_EVADERIGHT] = RIGHT;

    /* the builder gives him evade weights and a range (uncut_turel_scene.c) */
    combat = (MonsterCombatAttributes){.combatRange = RANGE, .preferredCombatRange = 500, .enemyAttackRange = 700,
                                       .evadeProbability = {[0] = 100, [5] = 100, [11] = 100}};
    sub = (MonsterSubAttributes){.animList = roles, .combatAttributes = &combat, .numSections = 1};
    attributes = (MonsterAttributes){.whatAmI = 0x10402, .tunData = tune, .numSubAttributes = 1, .subAttributesList = subs, .attackAttributesList = &strike, .animList = rows};
    object = (Object){.oflags = 0x8000000, .numAnims = CLIPS, .animList = clips, .modelList = models, .data = &attributes};
    port_uncut_turel_bind(&object);
    assert(object.relocModule != NULL);

    facing = (short)(2048 - (side * 200));
    raziel = (Instance){.position = {0, -500, 0}};
    wall = 0;
    enemy = (MonsterIR){.instance = &raziel, .distance = 500, .relativePosition = {0, -600, 0}};
    mv = (MonsterVars){.subAttr = &sub, .enemy = &enemy, .pathSlotID = -1};
    boss = (Instance){.object = &object, .data = &attributes, .extraData = &mv, .currentMainState = MONSTER_STATE_COMBAT, .maxXVel = 1000, .maxYVel = 1000, .maxZVel = 1000};

    G2Anim_Install();
    G2Anim_Init(&boss.anim, &model);
    blend.stateBlockList = NULL;
    boss.anim.section[0].interpInfo = &blend;
    G2Anim_SwitchToKeylist(&boss.anim, &clip.keylist, IDLE);

    gameTrackerX.timeMult = FPS_60;

    for (choice = ((MonsterFunctionTable *)object.relocModule)->stateFuncs; choice->state != MONSTER_STATE_COMBAT; choice++)
    {
        assert(choice->state != -1);
    }

    combatState = choice->functions.stateFunction;
}

/* One frame, with what the senses tell him of Raziel, who stays in front of
 * him. With no conditions Raziel looks away, and Turel stands. Returns his way
 * in the frame. */
static int frame(int conditions)
{
    Position old = boss.position;

    raziel.position.x = old.x;
    raziel.rotation.z = (conditions != 0) ? facing : 0;
    enemy.mirConditions = (unsigned short)conditions;
    boss.flags2 &= ~0x12;
    G2EmulationInstancePlayAnimation(&boss);
    combatState(&boss);

    /* he looks along y and slides along x */
    assert((boss.position.y == old.y) && (boss.position.z == old.z));

    return boss.position.x - old.x;
}

/* The evade that started in the last frame, whose way was `step`. It ends when
 * he evades no more or its clip starts again. `next` gets the way of that
 * frame, for the evade after it. */
static Evade follow(int step, int conditions, int *next)
{
    Evade evade = {.speed = boss.anim.section[0].speedAdjustment};
    int key = FIRST_KEY;

    assert(mv.mvFlags & EVADES);

    for (;;)
    {
        assert(evade.frames < LONGEST);
        evade.step[evade.frames++] = abs(step);
        evade.way += step;

        step = frame(conditions);

        if (!(mv.mvFlags & EVADES) || (G2EmulationInstanceQueryFrame(&boss, 0) < key))
        {
            *next = step;
            return evade;
        }

        key = G2EmulationInstanceQueryFrame(&boss, 0);
        assert(boss.anim.section[0].speedAdjustment == evade.speed);
    }
}

/* Raziel starts one attack: one evade, fast at its start and slow at its end */
static void test_one_evade(int side)
{
    Evade evade;
    int rest, third, i;

    setup(side);
    assert(frame(0) == 0);

    evade = follow(frame(ATTACKS), 0, &rest);

    assert(evade.speed == FAST);
    assert(!(mv.mvFlags & EVADES) && (rest == 0));

    /* he looks along -y, so his right is -x */
    assert((evade.way * -side >= SLIDE_LEAST) && (evade.way * -side <= SLIDE_MOST));

    for (i = 1; i < evade.frames; i++)
    {
        assert(evade.step[i] <= evade.step[i - 1]);
    }

    for (i = third = 0; i < evade.frames / 3; i++)
    {
        third += evade.step[i];
    }

    assert(third * 2 >= abs(evade.way));
    assert(evade.step[evade.frames - 1] * 8 < evade.step[0]);
}

/* Raziel keeps running at him: a new evade starts in the frame that ends the
 * one before. It is as fast and as long. Its blend gets the rest of the time of
 * the clip before, so it can be one frame shorter. */
static void test_chained_evades(void)
{
    Evade first, next;
    int step, i;

    setup(1);

    first = follow(frame(RUNS), RUNS, &step);

    for (i = 0; i < 3; i++)
    {
        next = follow(step, RUNS, &step);

        assert(next.speed == FAST);
        assert(next.step[0] == first.step[0]);
        assert((next.frames == first.frames) || (next.frames == first.frames - 1));
        assert(abs(first.way - next.way) <= first.step[0]);
    }
}

/* The evade takes him out of his combat range. He finishes it, and only then
 * goes after Raziel. */
static void test_out_of_range(void)
{
    Evade near, far;
    int step;

    setup(1);
    near = follow(frame(ATTACKS), 0, &step);
    assert(boss.currentMainState == MONSTER_STATE_COMBAT);

    setup(1);
    step = frame(ATTACKS);
    enemy.distance = RANGE;
    far = follow(step, 0, &step);

    assert((far.frames == near.frames) && (far.way == near.way));
    assert((boss.currentMainState == MONSTER_STATE_PURSUE) && (step == 0));
    assert(combat.combatRange == RANGE);
}

/* He slides up to a wall and no more: his body is 236 wide from its middle. A
 * wall on his other side is nothing to him. */
static void test_wall(void)
{
    static const int rates[] = {FPS_60 / 2, FPS_60, FPS_60 * 2, FPS_60 * 4};
    Evade evade, open;
    int rest, i;

    for (i = 0; i < 4; i++)
    {
        setup(1);
        gameTrackerX.timeMult = rates[i];
        wall = -500;
        evade = follow(frame(ATTACKS), 0, &rest);
        assert((boss.position.x - wall >= 150) && (boss.position.x - wall <= 350));

        /* from there no evade moves him */
        assert(follow(frame(ATTACKS), 0, &rest).way == 0);
        assert(evade.speed == FAST);
    }

    setup(1);
    open = follow(frame(ATTACKS), 0, &rest);

    setup(1);
    wall = 100;
    assert(follow(frame(ATTACKS), 0, &rest).way == open.way);
}

/* The way is the same at 120, 30 and 20 frames a second. The rounding of the
 * game's move and the frame that starts the evade give a small difference. */
static void test_frame_rates(void)
{
    static const int rates[] = {FPS_60 / 2, FPS_60 * 2, FPS_60 * 3};
    int rest, i;

    for (i = 0; i < 3; i++)
    {
        Evade evade;

        setup(1);
        gameTrackerX.timeMult = rates[i];
        evade = follow(frame(ATTACKS), 0, &rest);
        assert((abs(evade.way) >= SLIDE_LEAST * 9 / 10) && (abs(evade.way) <= SLIDE_MOST * 11 / 10));
    }
}

/* A bolt that starts `away` from him at the place where he is. He sees it in
 * the frame of its first step, `turned` away from Raziel, and goes to `side`.
 * His process function finds the bolt. Returns 1 when it does not touch him. */
static int dodges(int rate, int away, int turned, int side)
{
    static Terrain terrain;
    static PhysObData boltData = {.Mode = 0x10};
    static InstanceList list;
    static Instance shot = {.extraData = &boltData, .parent = &raziel, .instanceID = 7};
    Position before;
    int bolt, step, i;

    setup(side);
    gameTrackerX.timeMult = rate;
    gameTrackerX.instanceList = &list;
    gameTrackerX.playerInstance = &raziel;
    list.first = &shot;
    level.terrain = &terrain;
    ((MonsterFunctionTable *)object.relocModule)->initFunc(&boss);
    boss.currentMainState = MONSTER_STATE_PURSUE;
    /* he also dodges a bolt from nearer here, so the test can find the least way */
    enemy.distance = (away < DODGE_LEAST) ? DODGE_LEAST : away;
    raziel.position.y = -away;
    raziel.rotation.z = facing;
    boss.rotation.z = turned;
    sub.speedPivotTurn = PIVOT;

    for (bolt = -away; bolt < away; bolt += step)
    {
        step = (BOLT_SPEED * rate) / FULL;
        before = boss.position;
        boss.processFunc(&boss, &gameTrackerX);
        assert((bolt > -away) || (mv.auxFlags & DODGE));

        /* the collision looks at the whole way of a frame */
        for (i = 0; i <= 16; i++)
        {
            int x = before.x + (((boss.position.x - before.x) * i) / 16);
            int y = before.y + (((boss.position.y - before.y) * i) / 16) - (bolt + ((step * i) / 16));

            if ((x * x) + (y * y) < TOUCH * TOUCH)
            {
                return 0;
            }
        }

        if (!(mv.mvFlags & EVADES))
        {
            break;
        }
    }

    return 1;
}

/* The dodge is this evade, from far out of his combat range. It is fast
 * enough for a bolt from DODGE_LEAST on, also when he looks DODGE_TURN past
 * Raziel at its start. */
static void test_dodge(void)
{
    static const int rates[] = {FPS_60 / 2, FPS_60, FPS_60 * 2}, turns[] = {0, DODGE_TURN, -DODGE_TURN};
    int i, k, side, away, least;

    for (i = 0; i < 3; i++)
    {
        for (k = 0, least = 0; k < 3; k++)
        {
            for (side = -1; side <= 1; side += 2)
            {
                for (away = 4000; (away > 0) && (dodges(rates[i], away, turns[k], side) != 0); away -= 20)
                {
                }

                least = (away + 20 > least) ? away + 20 : least;
            }

            printf("timeMult %d turned %d: he clears a bolt from %d on\n", rates[i], turns[k], least);
        }

        assert(least <= DODGE_LEAST);
    }
}

/* The Reaver throws him over a flat floor, with the game's own flight. From the hit to where he
 * lies he goes about 1,250, at each frame rate. He leaves the floor, and lands one time. */
static void test_throw(int rate)
{
    static Instance bolt = {.oldPos = {0, -900, 0}};
    static Terrain terrain;
    int landed = 0, high = 0, frames;

    setup(1);
    level.terrain = &terrain;
    gameTrackerX.timeMult = rate;
    ((MonsterFunctionTable *)object.relocModule)->initFunc(&boss);
    boss.rotation.z = 1000;
    boss.instanceID = 1;
    gameTrackerX.currentMaterialTime = 1000;
    bolt.position = (Position){0, 0, 0};
    ((MonsterFunctionTable *)object.relocModule)->messageFunc(&boss, 0x100001E, (intptr_t)&bolt);

    for (frames = 0; (boss.currentMainState != MONSTER_STATE_PROJECTILE) && (frames < 2000); frames++)
    {
        MonsterStateChoice *choice = ((MonsterFunctionTable *)object.relocModule)->stateFuncs;

        while (choice->state != boss.currentMainState)
        {
            assert((++choice)->state != -1);
        }

        gameTrackerX.currentMaterialTime += (rate * 33) / 4096;
        boss.oldPos = boss.position;
        mv.mvFlags &= ~0x1;
        boss.flags2 &= ~0x12;
        G2EmulationInstancePlayAnimation(&boss);
        choice->functions.stateFunction(&boss);

        if ((mv.mvFlags & 0x1) && (boss.currentMainState != MONSTER_STATE_PROJECTILE))
        {
            for (choice = ((MonsterFunctionTable *)object.relocModule)->stateFuncs; choice->state != boss.currentMainState; choice++)
            {
            }

            landed += boss.currentMainState == MONSTER_STATE_LANDONFEET;
            choice->functions.entryFunction(&boss);
        }

        /* MON_OnGround: the floor at 0 catches what is less than 100 over it, and his offset more */
        mv.mvFlags &= ~0x2;

        if (boss.position.z <= 100 + sub.downOnGroundOffset)
        {
            boss.position.z = 0;
            mv.mvFlags |= 0x2;
        }

        high = (boss.position.z > high) ? boss.position.z : high;
    }

    printf("timeMult %d: thrown %d, %d high, up again after %d frames\n", rate, boss.position.y, high, frames);
    assert((boss.position.x == 0) && (boss.position.y >= 1150) && (boss.position.y <= 1350));
    assert((landed == 1) && (high > 250) && (boss.rotation.z == 0));
}

/* A save of the fight in `state`, with the age of an older build or not. He comes back with his
 * own data, in a state that goes on, and with nothing left of a throw. The clip of a fall or of a
 * get-up is not in a save. */
static void test_load(int age, int state, int then)
{
    MonsterFunctionTable *table;
    MonsterSaveInfo saved;

    setup(1);
    table = (MonsterFunctionTable *)object.relocModule;
    table->initFunc(&boss);
    MON_SetUpSaveInfo(&boss, &saved);

    saved.age = age;
    saved.state = state;
    saved.auxFlags = 0x1 | 0x2 | 0x8;

    setup(1);
    table->initFunc(&boss);
    table->messageFunc(&boss, 0x100007, SetControlSaveDataData(sizeof(saved), &saved));

    assert(mv.subAttr == &sub);
    assert(boss.currentMainState == then);
    assert((mv.auxFlags & (0x1 | 0x2 | 0x8)) == 0x1);
}

int main(void)
{
    test_throw(FPS_60 * 2);
    test_throw(FPS_60);
    test_throw(FPS_60 / 2);
    test_load(0, MONSTER_STATE_COMBAT, MONSTER_STATE_COMBAT);
    test_load(3, MONSTER_STATE_LANDONFEET, MONSTER_STATE_COMBAT);
    test_load(0, MONSTER_STATE_FALL, MONSTER_STATE_COMBAT);
    test_load(0, MONSTER_STATE_THROWN, MONSTER_STATE_IDLE);
    test_dodge();
    test_chained_evades();
    test_one_evade(1);
    test_one_evade(-1);
    test_out_of_range();
    test_wall();
    test_frame_rates();

    return 0;
}
