/*
 * -uncut: the plain and the amplified force (port/src/uncut/uncut_force.c).
 *
 * The hit, the enemies' answer, the marks on the terrain and the script's read
 * are the game's code. The ripples and the rings of the Reaver's aim are too. A
 * case runs without -uncut and with it, each time without the ability and with
 * it. Without -uncut the ability must change nothing: an unmarked save
 * (saved_room.c) can have it.
 */
#include <string.h>

#include "Game/COLLIDE.h"
#include "Game/EVENT.h"
#include "Game/FX.h"
#include "Game/GAMEPAD.h"
#include "Game/INSTANCE.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/OBTABLE.h"
#include "Game/PHYSOBS.h"
#include "Game/REAVER.h"
#include "Game/STATE.h"
#include "Overlays/roninbss/roninbss.h"
#include "uncut_turel.h"

#include "../../common/check.h"
#include "../common/projectile.h"

enum { RETAIL_RULES, RETAIL_ABILITY, PLAIN, AMPLIFIED, RULES };
enum { FORCE = 0, RETAIL_AMPLIFIED = 1, MATERIAL = 4, WATER = 6, FIRE = 8, TURELIM = 11 };       /* evObjectBirthProjectileData.joint */
enum { HIT = 0x1000000, REAVER_HIT = 0x1000021, THROW = 0x80001 };

/* EVENT.c, with no prototype in EVENT.h */
long EVENT_GetTGroupValue(TGroupObject *terrainGroup);

/* REAVER.c, with no prototype in REAVER.h */
void SoulReaverCharge(Instance *instance, ReaverData *data);

GameTracker gameTrackerX;

static int uncut;
static unsigned long abilities;
static Instance raziel, enemy;
static BSPTree trees[3];
static Normal normals[1];
static Terrain terrain = {.BSPTreeArray = trees, .numBSPTrees = 3, .normalList = normals};
static Level level = {.terrain = &terrain};
static GenericBlastringParams ring;
static GenericFXObject effects = {.BlastList = &ring};
static Object particle = {.data = &effects};
static int rings;
static int ticks;          /* of 1/30 s in a frame */
static PrimPool pool;

/* what the enemy gets */
static struct
{
    int hits, power, push, frames;
    int reaverHits, reaverPower;
    int throws, plain;
} got;

ObjectAccess objectAccess[27];

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

/* No hit here is on a bell: reaver_hits.c has them */
void port_uncut_imbue_strike(Instance *target)
{
    (void)target;
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    CHECK((instance == &raziel) || (query != queryRazielAbilities));

    return (instance != &raziel) ? 0 : (query == queryRazielAbilities) ? abilities : 1;
}

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if (instance != &enemy)
    {
        return;
    }

    if (message == HIT)
    {
        got.hits++;
        got.power = ((evMonsterHitData *)data)->power;
        got.push = ((evMonsterHitData *)data)->knockBackDistance;
        got.frames = ((evMonsterHitData *)data)->knockBackDuration;
    }
    else if (message == REAVER_HIT)
    {
        got.reaverHits++;
        got.reaverPower = ((evMonsterHitData *)data)->power;
    }
    else if (message == THROW)
    {
        got.throws++;
        got.plain = data;
    }
}

Level *STREAM_GetLevelWithID(long id)
{
    (void)id;
    return &level;
}

/* no Reaver here holds Turel's projectile */
int port_uncut_turel_reaver(Instance *instance)
{
    (void)instance;
    return 0;
}

char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    static long memory[256];

    (void)memType;
    CHECK(allocSize <= sizeof(memory));
    rings++;
    return (char *)memory;
}

#define NOTHING(name, ...) void name(__VA_ARGS__) { }
NOTHING(GAMEPAD_Shock1, int motor1_speed, int motor1_time)
NOTHING(INSTANCE_KillInstance, Instance *instance)
NOTHING(COLLIDE_SegmentCollisionOff, Instance *instance, int segment)
NOTHING(COLLIDE_SegmentCollisionOn, Instance *instance, int segment)
NOTHING(COLLIDE_UpdateAllTransforms, Instance *instance, SVECTOR *offset)
long COLLIDE_GetNormal(short nNum, short *nrmlArray, SVector *nrml) { return 0; }

/* COLLIDE.c */
void COLLIDE_SetBSPTreeFlag(CollideInfo *collideInfo, short flag)
{
    ((Level *)collideInfo->level)->terrain->BSPTreeArray[collideInfo->bspID].flags |= flag;
}

static void set_rules(int rules)
{
    static const char *const names[] = {"without -uncut", "without -uncut, with the ability", "plain", "amplified"};

    scenario = names[rules];
    uncut = (rules == PLAIN) || (rules == AMPLIFIED);
    abilities = 0x4 | (((rules == RETAIL_ABILITY) || (rules == AMPLIFIED)) ? 0x100 : 0);
}

/* `look` flies from `from` and touches the enemy, or the terrain's group 1 */
static void hit(Instance *from, int look, int terrainToo)
{
    memset(&got, 0, sizeof(got));
    memset(&enemy, 0, sizeof(enemy));
    memset(trees, 0, sizeof(trees));
    touch(from, look, &enemy, &level);

    if (terrainToo)
    {
        static TFace face = {.textoff = 0xFFFF};

        contact.type1 = 3;
        contact.prim1 = &face;
        contact.inst1 = &trees[1];
        contact.bspID = 1;
    }
}

static long read_group(long attribute)
{
    StreamUnit unit = {0};
    TGroupObject object = {.bspTree = &trees[1], .streamUnit = &unit, .attribute = attribute};

    return EVENT_GetTGroupValue(&object);
}

/* what the script reads of the enemy, which can be an obelisk as well */
static long read_object(long attribute)
{
    StackType object = {.data.instanceObject.instance = &enemy};

    CHECK(EVENT_TransformInstanceAttribute(NULL, &object, attribute, NULL) == 1);

    return object.data.Number.currentNumber;
}

static void test_hit(int rules)
{
    static const struct { int power, push, frames; } expected[RULES] = {{4096, 200, 4}, {4096, 200, 4}, {0, 200, 4}, {4096, 600, 6}};

    set_rules(rules);
    hit(&raziel, FORCE, 0);
    CollidePhysicalObject(&shot, &gameTrackerX);

    CHECK((got.hits == 1) && (got.power == expected[rules].power));
    CHECK((got.push == expected[rules].push) && (got.frames == expected[rules].frames));
    CHECK((got.throws == 1) && (got.plain == (rules == PLAIN)));

    /* each of them opens what .FORCED opens, one time */
    CHECK(read_object(ATTR_FORCED) == 1);
    CHECK((read_object(ATTR_FORCED) == 0) && (enemy.flags == 0));
}

/* The retail game's own amplified projectile has no data: it marks the enemy
 * and does nothing else. */
static void test_retail_amplified(void)
{
    set_rules(RETAIL_ABILITY);
    hit(&raziel, RETAIL_AMPLIFIED, 0);
    looks[RETAIL_AMPLIFIED].weapon = NULL;
    CollidePhysicalObject(&shot, &gameTrackerX);

    CHECK((got.hits == 0) && (got.throws == 0));
    CHECK((enemy.flags == 0) && (enemy.flags2 == 0x10000));
}

/* The bolt hurts as the blade does. The force gives the push and the throw. */
static void test_reaver(int rules)
{
    set_rules(rules);
    hit(&raziel, MATERIAL, 0);
    CollideReaverProjectile(&shot, &gameTrackerX);

    CHECK((got.reaverHits == 1) && (got.reaverPower == 4096));
    CHECK((got.hits == 1) && (got.power == ((rules == PLAIN) ? 0 : 4096)) && (got.push == ((rules == AMPLIFIED) ? 600 : 200)));
    CHECK((got.throws == 1) && (got.plain == (rules == PLAIN)));

    /* fire still burns */
    hit(&raziel, FIRE, 0);
    CollideReaverProjectile(&shot, &gameTrackerX);
    CHECK((got.reaverHits == 1) && (got.reaverPower == 0x20));

    /* the disc has no record for the Water Reaver's, which is only in -uncut */
    hit(&raziel, WATER, 0);
    looks[WATER].weapon = NULL;
    CollideReaverProjectile(&shot, &gameTrackerX);
    CHECK((got.reaverHits == uncut) && (got.reaverPower == (uncut ? 0x10 : 0)) && (got.hits == 0));
}

static void test_enemies_shot(int rules)
{
    static Instance turelim;

    set_rules(rules);
    hit(&turelim, TURELIM, 0);
    CollidePhysicalObject(&shot, &gameTrackerX);

    CHECK((got.hits == 1) && (got.power == 4096) && (got.push == 200) && (got.throws == 0));
    CHECK((weapon.Damage == 4096) && (weapon.knockBackDistance == 200) && (weapon.knockBackFrames == 4));
}

static void test_door(int rules)
{
    set_rules(rules);
    hit(&raziel, FORCE, 1);
    CollidePhysicalObject(&shot, &gameTrackerX);

    CHECK((trees[0].flags == 0) && (trees[2].flags == 0));
    CHECK(read_group(ATTR_AMPLIFIEDFORCED) == (rules == AMPLIFIED));
    CHECK(read_group(ATTR_AMPLIFIEDFORCED) == 0);
    CHECK(read_group(ATTR_FORCED) == 1);
    CHECK((read_group(ATTR_FORCED) == 0) && (trees[1].flags == 0));
}

/* Bars have a mark in their texture: a projectile flies through them. It stops at those of undrct12. */
static void test_bars(int rules)
{
    static const struct { const char *room; int attr, stops; } row[] = {{"undrct12", 0x9001, 1}, {"UNDRCT12", 0x9001, 1}, {"undrct1", 0x9001, 0}, {"undrct1", 0x8001, 1}};
    static TextureFT3 picture;
    static TFace face;
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        set_rules(rules);
        hit(&raziel, FORCE, 1);
        contact.prim1 = &face;
        terrain.StartTextureList = &picture;
        level.worldName = (char *)row[i].room;
        picture.attr = (unsigned short)row[i].attr;
        shot.xVel = 200;
        CollidePhysicalObject(&shot, &gameTrackerX);
        CHECK((shot.xVel == 0) == (row[i].stops && (uncut || (row[i].attr == 0x8001))));
    }
}

static void test_ripples(int rules)
{
    ObjectEffect effect = {.effectNumber = 15};

    set_rules(rules);
    objectAccess[10].object = &particle;

    hit(&raziel, FORCE, 0);
    rings = 0;
    FX_StartInstanceEffect(&shot, &effect, 0);
    CHECK(rings == (rules != PLAIN));

    /* the Reaver's burst, a Turelim's shot, and an object that is no projectile */
    hit(&raziel, MATERIAL, 0);
    FX_StartInstanceEffect(&shot, &effect, 0);
    hit(&enemy, FORCE, 0);
    FX_StartInstanceEffect(&shot, &effect, 0);
    enemy.parent = &raziel;
    FX_StartInstanceEffect(&enemy, &effect, 0);
    CHECK(rings == ((rules != PLAIN) + 3));
}

/* Raziel aims the Reaver, and its charge ends in this frame. The next charge starts,
 * with a ring or with none: Turel's projectile reads the timer. */
static void test_aim_rings(int rules)
{
    static ReaverTuneData colors;
    Instance reaver = {.data = &colors, .matrix = matrices};
    ReaverData data = {.CurrentReaver = 2, .ReaverChargeTime = 1};

    set_rules(rules);
    gameTrackerX.timeMult = 4096;
    rings = 0;
    SoulReaverCharge(&reaver, &data);
    CHECK(rings == (rules != PLAIN));
    CHECK(data.ReaverChargeTime == 1 - 4096 + 61440);
}

static int thrown, loft;

void MON_LaunchMonster(Instance *instance, int zDirection, int power, int up)
{
    (void)zDirection;
    CHECK(instance == &enemy);
    thrown = power;
    loft = up;
}

/* The plain force sends 1 and throws lower. The Force Glyph sends 0, as the retail game's force does. */
static void test_throw(void)
{
    static MonsterVars vars;
    Message message = {.ID = THROW};

    scenario = "throw";

    for (message.Data = 0; message.Data < 2; message.Data++)
    {
        memset(&enemy, 0, sizeof(enemy));
        enemy.extraData = &vars;
        MON_DefaultMessageHandler(&enemy, &message);
        CHECK((thrown == 100) && (loft == (message.Data ? 50 : 70)));
        CHECK((enemy.position.z == 120) && (enemy.oldPos.z == 120));
    }
}

static int dumahPower;

void MonsterMessage(Instance *instance, unsigned long message, unsigned long data)
{
    CHECK((instance == &enemy) && ((message == HIT) || (message == REAVER_HIT)));
    dumahPower = ((evMonsterHitData *)data)->power;
}

unsigned long MON_GetTime(Instance *instance)
{
    (void)instance;
    return 10000;
}

/* Dumah takes 4096 from each hit, but nothing from the plain projectile. The
 * Reaver's bolt sends its own hit first, and that one counts. */
static void test_dumah(int rules)
{
    RoninbssVars extra = {0};
    MonsterVars vars = {.extraVars = &extra};
    evMonsterHitData push = {.power = 0}, claw = {.power = 1}, bolt = {.power = 4096};

    set_rules(rules);
    memset(&enemy, 0, sizeof(enemy));
    enemy.extraData = &vars;
    dumahPower = 0;
    RONINBSS_Message(&enemy, HIT, (unsigned long)&push);
    CHECK((dumahPower == ((rules == PLAIN) ? 0 : 4096)) && ((extra.hit_timer != 0) == (rules != PLAIN)));

    extra.hit_timer = dumahPower = 0;
    RONINBSS_Message(&enemy, HIT, (unsigned long)&claw);
    CHECK((dumahPower == 4096) && (extra.hit_timer > 10000));

    extra.hit_timer = dumahPower = 0;
    RONINBSS_Message(&enemy, REAVER_HIT, (unsigned long)&bolt);
    CHECK(dumahPower == 4096);
    dumahPower = 0;
    RONINBSS_Message(&enemy, HIT, (unsigned long)&push);
    CHECK(dumahPower == 0);
}

/* The ring of a projectile and Raziel's shield: 4096 / 128 steps to fade in, whatever
 * the frame rate. Without -uncut each frame is a step. The pool is full, so
 * nothing is drawn. */
static void test_field(void)
{
    static const int in_frame[] = {1, 0, 1, 2};
    int i;

    for (uncut = 0; uncut < 2; uncut++)
    {
        FXForceFieldEffect field = {.instance = &shot, .size = 100, .deg_change = 64, .start_fade = 4096, .color = 0x802020};
        int all = 0;

        scenario = uncut ? "the pulse and the fade of a force field" : "a force field without -uncut";

        for (i = 0; i < COUNT(in_frame); i++)
        {
            ticks = in_frame[i];
            all += uncut ? ticks : 1;
            FX_DrawFField(&matrices[0], &field);
            CHECK((field.deg == (all * 64)) && (field.start_fade == 4096 - (all * 128)));
        }

        field.start_fade = 0;
        field.end_fade = 4096;

        for (i = 0; i < 2; i++)
        {
            ticks = i * 2;
            FX_DrawFField(&matrices[0], &field);
            CHECK(field.end_fade == 4096 - (512 * (uncut ? ticks : i + 1)));
        }
    }
}

int main(void)
{
    int rules;

    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.primPool = &pool;
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    ring.lifeTime = 10;

    for (rules = 0; rules < RULES; rules++)
    {
        test_hit(rules);
        test_reaver(rules);
        test_enemies_shot(rules);
        test_door(rules);
        test_bars(rules);
        test_ripples(rules);
        test_aim_rings(rules);
        test_dumah(rules);
    }

    test_retail_amplified();
    test_throw();
    test_field();

    return 0;
}

int port_hud_ticks(void)
{
    return ticks;
}

/* how the ring is turned, coloured and how large it is does not matter here */
int rcos(int a)
{
    (void)a;
    return 0;
}

MATRIX *RotMatrixX(long r, MATRIX *m)
{
    (void)r;
    return m;
}

MATRIX *RotMatrixZ(long r, MATRIX *m)
{
    (void)r;
    return m;
}

void LoadAverageCol(unsigned char *v0, unsigned char *v1, long p0, long p1, unsigned char *v2)
{
    (void)v0;
    (void)v1;
    (void)p0;
    (void)p1;
    (void)v2;
}
