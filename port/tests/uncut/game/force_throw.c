/*
 * -uncut: the way of an enemy that the force or a bolt of the Reaver hits, and
 * its health (port/src/uncut/uncut_force.c).
 *
 * The hit, the messages, the states, the move and the gravity are the game's
 * code. The world is a floor and one wall. force_projectile.c checks the
 * numbers that the hit sends.
 */
#include <string.h>

#include "Game/COLLIDE.h"
#include "Game/FX.h"
#include "Game/G2/ANMG2ILF.h"
#include "Game/INSTANCE.h"
#include "Game/REAVER.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONSENSE.h"

#include "../../common/check.h"
#include "../common/projectile.h"

enum { RETAIL_RULES, RETAIL_ABILITY, PLAIN, AMPLIFIED };
enum { FRESH, STUNNED };
enum { FPS_30 = 4096, FPS_60 = 2048 };                  /* GameTracker.timeMult */
enum { FORCE = 0, BOLT = 4 };                           /* evObjectBirthProjectileData.joint. 4 is the plain Reaver's. */
enum { HEALTH = 0x5000, WOUNDED = 0x2000, HIT_DAMAGE = 0x1000, BOLT_DAMAGE = 0x3000, WALL_DAMAGE = 0x3000 };
enum { RECOVERY = 50, PAUSE = 7000 };                   /* how he heals, and for how long a wall stops it */
enum { START = 500, BODY = 150, CLIP = 10 };            /* the enemy's place, its half width, and the length of a clip */
enum { ON_GROUND = 0x2, COMBAT_MOVE = 0x20000 };        /* MonsterVars.mvFlags. In a combat move it chooses no other one. */
enum { VULNERABLE = 0x90000000 };                        /* queryHitState: Raziel can grab or impale him */
enum { GLYPH_THROW = 0x80001, GRAB = 0x1000002, HAND_THROW = 0x1000003 };

GameTracker gameTrackerX;
char monVersion[] = "fixture";

static int uncut;
static unsigned long abilities;
static Instance raziel, victim;
static MonsterVars mv;
static MonsterIR enemy;
static MonsterAttributes attributes;
static BSPTree tree;
static TFace face = {.textoff = 0xFFFF};
static Terrain terrain = {.BSPTreeArray = &tree, .numBSPTrees = 1, .faceList = &face};
static Level level = {.terrain = &terrain};
static int wall;        /* a wall across x at this place, or 0 */
static int milliseconds;
static int clipFrames;
static int impacts;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if (instance == &victim)
    {
        return MonsterQuery(instance, query);
    }

    return (query == queryRazielAbilities) ? abilities : (query == queryWhatAmI) ? ((instance == &raziel) ? 1 : 0x20) : 0;
}

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if (instance == &victim)
    {
        MonsterMessage(instance, message, data);
    }
}

void INSTANCE_LinkToParent(Instance *instance, Instance *parent, int node)
{
    (void)node;
    instance->LinkParent = parent;
}

void INSTANCE_UnlinkFromParent(Instance *instance)
{
    instance->LinkParent = NULL;
}

MonsterIR *MONSENSE_SetEnemy(Instance *instance, Instance *newenemy)
{
    CHECK((instance == &victim) && (newenemy == &raziel));
    mv.enemy = &enemy;
    return &enemy;
}

Level *STREAM_GetLevelWithID(long id)
{
    (void)id;
    return &level;
}

/* no water */
long STREAM_GetWaterZLevel(Level *at, Instance *instance)
{
    (void)at;
    (void)instance;
    return -32767;
}

/* the floor is at 0 */
void COLLIDE_PointAndWorld(PCollideInfo *pcollideInfo, Level *at)
{
    CHECK(at == &level);
    pcollideInfo->type = 0;

    if ((pcollideInfo->oldPoint->vz >= 0) && (pcollideInfo->newPoint->vz <= 0))
    {
        pcollideInfo->type = 3;
        pcollideInfo->segment = 0;
        pcollideInfo->prim = &face;
        pcollideInfo->inst = (Instance *)&level;
        pcollideInfo->wNormal = (SVECTOR){.vz = 4096};
        pcollideInfo->newPoint->vz = 0;
    }
}

/* each ground check looks at the whole world */
int COLLIDE_PointAndTfaceFunc(Terrain *in, BSPTree *bsp, SVector *orgNewPos, SVector *orgOldPos, TFace *tface, long ignoreAttr, long flags)
{
    return 0;
}

/* the wall looks at Raziel */
long COLLIDE_FindCollisionFaceNormal(CollideInfo *collideInfo, Normal *normal)
{
    (void)collideInfo;
    *normal = (Normal){.x = -4096};
    return 1;
}

/* A clip ends after CLIP frames. A loop has no end. */
void __wrap_G2EmulationInstanceSwitchAnimationAlpha(Instance *instance, int section, int anim, int frame, int frames, int mode, int alpha)
{
    CHECK(instance == &victim);
    clipFrames = (mode == 1) ? CLIP : -1;
}

void __wrap_G2EmulationInstancePlayAnimation(Instance *instance)
{
    CHECK(instance == &victim);

    if ((clipFrames > 0) && (--clipFrames == 0))
    {
        instance->flags2 |= 0x10;
    }
}

#define NOTHING(name, ...) void name(__VA_ARGS__) { }
NOTHING(__wrap_G2EmulationInstanceSetAnimSpeed, Instance *instance, int section, int speed)
NOTHING(G2Anim_SetCallback, G2Anim *anim, long (*callback)(), void *data)
NOTHING(G2Anim_SetLooping, G2Anim *anim)
NOTHING(MONSENSE_DoSenses, Instance *instance)
NOTHING(FX_UpdateInstanceWaterSplit, Instance *instance)
NOTHING(COLLIDE_SegmentCollisionOff, Instance *instance, int segment)
NOTHING(COLLIDE_UpdateAllTransforms, Instance *instance, SVECTOR *offset)
NOTHING(INSTANCE_KillInstance, Instance *instance)
static void no_blood(Instance *instance, evFXHitData *data) { }

/* no possession, and no sun in the room */
int port_uncut_monster_message(Instance *instance, Message *message) { return 0; }
int port_uncut_is_possessed(Instance *instance) { return 0; }
int port_daylight_sun(void) { return 0; }
void port_daylight_free(Instance *instance) { (void)instance; }

/* no bell, and no Reaver that Turel's projectile fills */
void port_uncut_imbue_strike(Instance *target) { (void)target; }
int port_uncut_turel_reaver(Instance *instance) { return 0; }

/* Raziel at the origin, and a vampire that looks at him and fights, or is stunned */
static void setup(int rules, int before)
{
    static MonsterStateChoice none = {.state = -1};
    static MonsterFunctionTable functions = {.damageEffectFunc = no_blood, .stateFuncs = &none};
    static MonsterAnim rows[46];
    static char roles[46];
    static MonsterAttackAttributes strike;
    static MonsterCombatAttributes combat = {.hitPoints = 5, .combatRange = 700, .preferredCombatRange = 500, .enemyAttackRange = 700,
                                             .stunTime = 30000, .damageTime = PAUSE, .recovery = RECOVERY, .grabTime = 5000};
    static MonsterSubAttributes sub = {.animList = roles, .combatAttributes = &combat, .numSections = 1, .grabable = 1};
    static MonsterSubAttributes *subs[1] = {&sub};
    static Object object = {.relocModule = &functions, .modelList = models, .numAnims = COUNT(rows)};
    static short tune;
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        roles[i] = i;
        rows[i].index[0] = i;
    }

    uncut = (rules == PLAIN) || (rules == AMPLIFIED);
    abilities = 0x4 | (((rules == RETAIL_ABILITY) || (rules == AMPLIFIED)) ? 0x100 : 0);
    wall = impacts = 0;
    clipFrames = -1;
    milliseconds = 100000;

    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.timeMult = FPS_60;
    gameTrackerX.currentMaterialTime = milliseconds;

    raziel = (Instance){.rotation = {.z = 1024}};       /* he looks at the enemy */
    enemy = (MonsterIR){.instance = &raziel, .distance = START};
    attributes = (MonsterAttributes){.whatAmI = 0x2, .tunData = &tune, .numSubAttributes = 1, .subAttributesList = subs, .attackAttributesList = &strike, .animList = rows};
    mv = (MonsterVars){.subAttr = &sub, .enemy = &enemy, .pathSlotID = -1, .hitPoints = HEALTH, .mvFlags = ON_GROUND | COMBAT_MOVE};
    victim = (Instance){.object = &object, .data = &attributes, .extraData = &mv, .currentMainState = MONSTER_STATE_COMBAT, .matrix = matrices,
                        .position = {.x = START}, .rotation = {.z = 3072}, .maxXVel = 400, .maxYVel = 400, .maxZVel = 400, .cachedTFace = -1};

    if (before == STUNNED)
    {
        victim.currentMainState = MONSTER_STATE_STUNNED;
        mv.hitPoints = 0;
        mv.damageType = 0x100;
        mv.mvFlags |= 0x110;
        mv.stunTimer = mv.damageTimer = milliseconds + 30000;
    }
}

/* the parts of a frame that INSTANCE.c starts for a monster */
static void frame(void)
{
    static HSphere body = {.id = 8};
    CollideInfo collide = {.type0 = 1, .prim0 = &body, .inst0 = &victim, .type1 = 3, .prim1 = &face, .inst1 = &tree, .level = &level};
    int state = victim.currentMainState;

    victim.oldPos = victim.position;
    MonsterProcess(&victim, &gameTrackerX);

    if ((wall != 0) && ((victim.position.x + BODY) > wall))
    {
        collide.offset.x = wall - BODY - victim.position.x;
        victim.collideInfo = &collide;
        MonsterCollide(&victim, &gameTrackerX);
        victim.collideInfo = NULL;
    }

    MonsterAdditionalCollide(&victim, &gameTrackerX);
    impacts += (victim.currentMainState == MONSTER_STATE_IMPACT) && (state != MONSTER_STATE_IMPACT);

    milliseconds += (gameTrackerX.timeMult * 100) / (3 * 4096);
    gameTrackerX.currentMaterialTime = milliseconds;
}

/* Runs frames until the enemy fights on, lies stunned or dies. Returns its way. */
static int settle(void)
{
    int start = victim.position.x, frames = 0;

    do
    {
        frame();
        CHECK(++frames < 400);
    } while ((victim.currentMainState != MONSTER_STATE_COMBAT) && (victim.currentMainState != MONSTER_STATE_GENERALDEATH) &&
             ((victim.currentMainState != MONSTER_STATE_STUNNED) || (victim.xVel != 0) || (frames < 5)));

    CHECK((abs(victim.position.y) < 20) && (victim.position.z == 0));

    return victim.position.x - start;
}

static int shoot(int look)
{
    touch(&raziel, look, &victim, &level);

    if (look == BOLT)
    {
        CollideReaverProjectile(&shot, &gameTrackerX);
    }
    else
    {
        CollidePhysicalObject(&shot, &gameTrackerX);
    }

    return settle();
}

static void test_open_room(void)
{
    static const struct { const char *name; int rules, before, look, health; } rows[] =
    {
        {"the retail force", RETAIL_RULES, FRESH, FORCE, HEALTH - HIT_DAMAGE},
        {"the retail force with the ability", RETAIL_ABILITY, FRESH, FORCE, HEALTH - HIT_DAMAGE},
        {"the retail force on a stunned enemy", RETAIL_RULES, STUNNED, FORCE, 0},
        {"the retail bolt", RETAIL_RULES, FRESH, BOLT, HEALTH - BOLT_DAMAGE},
        {"the amplified force", AMPLIFIED, FRESH, FORCE, HEALTH - HIT_DAMAGE},
        {"a bolt with the amplified force", AMPLIFIED, FRESH, BOLT, HEALTH - BOLT_DAMAGE},
        {"the plain force", PLAIN, FRESH, FORCE, HEALTH},
        {"the plain force on a stunned enemy", PLAIN, STUNNED, FORCE, 0},
        {"a bolt with the plain force", PLAIN, FRESH, BOLT, HEALTH - BOLT_DAMAGE},
    };
    int i, way;

    /* The game's throw: 120 up, then 70 up and 100 along x in each 1/30 s, with a gravity of 8. The plain force: 50 up. */
    for (i = 0; i < COUNT(rows); i++)
    {
        scenario = rows[i].name;
        setup(rows[i].rules, rows[i].before);
        way = shoot(rows[i].look);
        CHECK((rows[i].rules == PLAIN) ? ((way >= 1250) && (way <= 1450)) : ((way >= 1800) && (way <= 2000)));
        CHECK((mv.hitPoints == rows[i].health) && (impacts == 0));
        CHECK(victim.currentMainState == ((rows[i].before == STUNNED) ? MONSTER_STATE_STUNNED : MONSTER_STATE_COMBAT));
    }
}

static void test_wall(void)
{
    static const struct { const char *name; int rules, look, health, pause; } rows[] =
    {
        {"the retail force, a wall", RETAIL_RULES, FORCE, HEALTH - HIT_DAMAGE - WALL_DAMAGE, 0},
        {"the retail force with the ability, a wall", RETAIL_ABILITY, FORCE, HEALTH - HIT_DAMAGE - WALL_DAMAGE, 0},
        {"the retail bolt, a wall", RETAIL_RULES, BOLT, 0, 1},
        {"the plain force, a wall", PLAIN, FORCE, HEALTH, 1},
        {"a bolt with the plain force, a wall", PLAIN, BOLT, HEALTH - BOLT_DAMAGE, 1},
        {"the amplified force, a wall", AMPLIFIED, FORCE, HEALTH - HIT_DAMAGE - WALL_DAMAGE, 0},
        {"a bolt with the amplified force, a wall", AMPLIFIED, BOLT, 0, 1},
    };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        scenario = rows[i].name;
        setup(rows[i].rules, FRESH);
        wall = 1200;
        shoot(rows[i].look);
        CHECK((impacts == 1) && (abs(victim.position.x - (wall - BODY)) < 20));
        CHECK((mv.hitPoints == rows[i].health) && (victim.currentMainState == (rows[i].health ? MONSTER_STATE_COMBAT : MONSTER_STATE_STUNNED)));
        CHECK(((INSTANCE_Query(&victim, queryHitState) & VULNERABLE) == VULNERABLE) == rows[i].pause);
    }
}

/* A wall does not hurt an enemy of the plain force, but it stops his healing for the time in his data. */
static void test_healing(void)
{
    int health, until;

    scenario = "the plain force throws a wounded vampire at a wall";
    setup(PLAIN, FRESH);
    wall = 1200;
    mv.maxHitPoints = HEALTH;
    mv.hitPoints = WOUNDED;
    shoot(FORCE);
    health = mv.hitPoints;
    CHECK((health >= WOUNDED) && (health < (WOUNDED + HIT_DAMAGE)));

    /* he flew and landed in that time too */
    until = milliseconds + PAUSE - 2000;

    while (milliseconds < until)
    {
        mv.mvFlags |= COMBAT_MOVE;
        frame();
        CHECK((mv.hitPoints == health) && (INSTANCE_Query(&victim, queryHitState) & VULNERABLE));
    }

    scenario = "he heals again when that time is over";

    for (until = milliseconds + 2500; milliseconds < until;)
    {
        mv.mvFlags |= COMBAT_MOVE;
        frame();
    }

    CHECK((mv.hitPoints > health) && !(INSTANCE_Query(&victim, queryHitState) & VULNERABLE));
}

/* One bolt after the other at a vampire that heals. In the open he heals in the flight, as in the retail game. */
static void test_bolts(void)
{
    static const struct { const char *name; int rules, wall, bolts; } rows[] =
    {
        {"bolts with the plain force, a wall", PLAIN, 1200, 2},
        {"bolts with the plain force, no wall", PLAIN, 0, 0},
        {"bolts with the amplified force, a wall", AMPLIFIED, 1200, 1},
        {"retail bolts, a wall", RETAIL_RULES, 1200, 1},
        {"retail bolts, no wall", RETAIL_RULES, 0, 0},
    };
    int i, bolts;

    for (i = 0; i < COUNT(rows); i++)
    {
        scenario = rows[i].name;
        setup(rows[i].rules, FRESH);
        wall = rows[i].wall;
        mv.maxHitPoints = HEALTH;

        for (bolts = 0; (bolts < 5) && (victim.currentMainState == MONSTER_STATE_COMBAT); bolts++)
        {
            victim.position.x = START;
            mv.mvFlags |= COMBAT_MOVE;
            shoot(BOLT);
        }

        CHECK(bolts == (rows[i].bolts ? rows[i].bolts : 5));
        CHECK((victim.currentMainState == MONSTER_STATE_STUNNED) == (rows[i].bolts != 0));
    }
}

/* A human falls from the wall to his feet, and a fast fall hurts him. */
static void test_human(void)
{
    int fps, hits = 0;

    scenario = "the plain force throws a human at a wall";

    for (fps = FPS_60; fps <= FPS_30; fps += FPS_60)
    {
        int at;

        for (at = START + BODY + 50; at < 2100; at += 25)
        {
            setup(PLAIN, FRESH);
            gameTrackerX.timeMult = fps;
            attributes.whatAmI = 0x4008;
            mv.mvFlags |= 0x2000;                       /* HUMAN_Init */
            wall = at;
            shoot(FORCE);
            CHECK((mv.hitPoints == HEALTH) && (victim.currentMainState == MONSTER_STATE_COMBAT));
            hits += impacts;
        }
    }

    CHECK(hits > 80);
}

/* An enemy that fights Raziel near a wall. The plain force threw it at the wall before, or not. */
static void setup_near_wall(int shotBefore)
{
    setup(PLAIN, FRESH);
    wall = 1200;

    if (shotBefore)
    {
        shoot(FORCE);
        CHECK((mv.hitPoints == HEALTH) && (impacts == 1));
        victim.position.x = START;
        mv.mvFlags |= COMBAT_MOVE;
        impacts = 0;
    }
}

/* What else throws an enemy hurts it at the wall. */
static void test_other_throws(void)
{
    int shotBefore;

    for (shotBefore = 0; shotBefore < 2; shotBefore++)
    {
        scenario = shotBefore ? "a throw by hand after the plain force" : "a throw by hand";
        setup_near_wall(shotBefore);
        INSTANCE_Post(&victim, GRAB, 1);
        frame();
        CHECK(victim.LinkParent == &raziel);
        victim.position.z = 200;                        /* he holds it up */
        INSTANCE_Post(&victim, HAND_THROW, SetMonsterThrownData(&raziel, &raziel.rotation, 100));
        settle();
        CHECK((mv.hitPoints == HEALTH - WALL_DAMAGE) && (impacts == 1));

        scenario = shotBefore ? "the Force Glyph after the plain force" : "the Force Glyph";
        setup_near_wall(shotBefore);
        INSTANCE_Post(&victim, GLYPH_THROW, 0);
        settle();
        CHECK((mv.hitPoints == HEALTH - WALL_DAMAGE) && (impacts == 1));
    }
}

static void test_frame_rates(void)
{
    int rules, way;

    scenario = "30 frames a second";

    for (rules = RETAIL_RULES; rules <= AMPLIFIED; rules++)
    {
        setup(rules, FRESH);
        way = shoot(FORCE);
        setup(rules, FRESH);
        gameTrackerX.timeMult = FPS_30;
        CHECK(abs(shoot(FORCE) - way) <= 100);               /* one step */
    }
}

int main(void)
{
    test_open_room();
    test_wall();
    test_healing();
    test_bolts();
    test_human();
    test_other_throws();
    test_frame_rates();

    return 0;
}
