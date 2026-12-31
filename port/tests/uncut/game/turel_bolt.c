/*
 * -uncut: Turel's projectile (port/src/uncut/uncut_turel_shot.c) from the shot to its end.
 *
 * The moves, the touches and the bursts are the game's code (PHYSOBS, PHYSICS,
 * COLLIDE and REAVER). The test does the steps of a frame in the game's order.
 * First come the process functions, from the newest instance to the oldest.
 * Then come the matrices and COLLIDE_InstanceList. The speeds, the heights,
 * the spheres of the projectiles and of Raziel's body and the collision groups
 * are those of the fight. The claws, the blade, Turel's spheres and the times
 * of a swing are the test's own. Each case runs at 120, 60, 30 and 22 frames a
 * second.
 */
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "Game/COLLIDE.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/MATH3D.h"
#include "Game/MONSTER/MISSILE.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/PHYSOBS.h"
#include "Game/REAVER.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"

#include "uncut_turel.h"

enum
{
    FLIES = 0x10, PULLED = 0x4000, BURST = 0x80000,     /* PhysObData.Mode */
    FORCE = 1, SHOT = 3, BOLT = 4, CHARGED = 11,        /* evObjectBirthProjectileData.joint */
    SHOT_SPEED = 100, BOLT_SPEED = 343,                 /* units in 1/30 s */
    SHOT_HEIGHT = 482, BODY_HEIGHT = 250,               /* he fires at Raziel's hips. Raziel's feet are at 0 */
    THROW_CLIP = 72, OTHER_CLIP = 3,                    /* Raziel's clips. The first is of an aim that he let go */
    REST_MS = 2000, REST_HEIGHT = 350, REACH = 212,
    BOLT_START = 28, BOLT_HEIGHT = 340,
    BLADE_START = 432, BLADE_HEIGHT = 376,              /* the blade of an aiming Raziel */
    LEAST = 700, MOST = 2600,                           /* the way of his projectile to Raziel */
    FREE_SWING = 250, SWING = 150, NEXT_SWING = 500,    /* ms: to the frame that turns the blade on, to the one that turns it off, and to the next */
    TWO_FRAMES = 100,                                   /* ms, at the lowest rate */
    ATTACK_MODE = 0x200000, THROW_MODE = 0x20000,       /* Raziel's mode */
    WALL = 0,                                           /* the pillar's tree, also its place in the list */
    NEVER = 9999,
    UNIT = 12
};

static const int rates[] = {1024, 2048, 4096, 5585};    /* GameTracker.timeMult */

/* one body of the game, with its matrices of this frame and of the one before */
typedef struct
{
    Instance instance;
    PhysObData data;
    MATRIX matrices[2][4];
    HPrim prims[4];
    HModel collision;
    int up;             /* its matrices are so much over its place */
} Body;

/* what came of one shot */
typedef struct
{
    int end;            /* the frame of its burst, or in which the pull starts */
    int hits;
    int damage;
    int pull;           /* frames of its way into the blade */
    int from;           /* its distance from the blade when the pull starts */
    int left;           /* and at the last step */
    int charges;
    int clash;          /* the two bolts burst, in the same frame */
    int flies;          /* Raziel's bolt still flies */
    int burst;          /* or it burst */
    int late;           /* it is so far behind its own way */
    int stays;          /* the burst stays in the air */
} Shot;

static Body turel, raziel, reaver, sword, shot, bolt, oldBolt;
static ReaverData reaverData;
static HSphere weaponSphere = {.id = 9, .radius = 105, .radiusSquared = 105 * 105};
static HSphere bodySpheres[2] = {{.id = 8, .radius = 107, .radiusSquared = 107 * 107}, {.id = 8, .position = {0, 0, 90}, .radius = 108, .radiusSquared = 108 * 108}};
static HSphere wristSpheres[2] = {{.id = 9, .radius = 40, .radiusSquared = 40 * 40}, {.id = 9, .radius = 40, .radiusSquared = 40 * 40}};
static HSphere bladeSphere = {.id = 9, .radius = 90, .radiusSquared = 90 * 90};
static HSphere turelSpheres[2] = {{.id = 8, .radius = 250, .radiusSquared = 250 * 250}, {.id = 9, .radius = 150, .radiusSquared = 150 * 150}};
static PhysObWeaponAttributes weapon = {.Damage = 4096, .Class = 16};
static PhysObProjData looks[CHARGED + 1] = {[8] = {.model = 1, .weapon = &weapon}, [FORCE] = {.weapon = &weapon}, [SHOT] = {.weapon = &weapon}, [BOLT] = {.weapon = &weapon}, [CHARGED] = {.model = 1, .weapon = &weapon}};
static PhysObProjectileProperties properties = {.Properties = {.ID = 0xB00B, .family = 7}, .data = looks};
static Segment segments[4];
static Model small = {.numSegments = 4, .segmentList = segments, .maxRad = 110};
static Model large = {.numSegments = 4, .segmentList = segments, .maxRad = 600};
static Model *smallModels[1] = {&small};
static Model *largeModels[1] = {&large};
static Object force = {.modelList = smallModels};
static Object player = {.modelList = largeModels};
static short tune[16];
static MonsterMissile missileDef = {.numAnims = 1};
static MonsterCombatAttributes combat;
static MonsterSubAttributes sub = {.combatAttributes = &combat};
static MonsterSubAttributes *subs[1] = {&sub};
static MonsterAttributes attributes = {.whatAmI = 0x10402, .tunData = tune, .missileList = &missileDef, .numMissiles = 1, .numSubAttributes = 1, .subAttributesList = subs};
static Object morboss = {.oflags = 0x8000000, .modelList = largeModels, .numAnims = 13, .data = &attributes};
static MonsterIR enemy = {.instance = &raziel.instance};
static MonsterVars mv = {.subAttr = &sub, .mvFlags = 0x200000};
static int extraVars[64];
static InstanceList list;
ObjectAccess objectAccess[20];     /* 19 is the projectiles' object */
static void (*fire)(Instance *instance);
static int rise;            /* Turel is so much higher than on Raziel's floor */
static int early;           /* Raziel lets go so many frames before his bolt starts */
static int clipMode;        /* of the shot: 1 plays to its end, 2 repeats */
static int razielClip;
static int razielMode;
static int bladeIsOn;       /* from the first frame on */
static int thrown;          /* of Turel by the charged blade */
static int now;             /* ms */
static Instance *held;      /* the weapon in Raziel's hand */
static Body *owner = &raziel;       /* of the bolt */
static int heals;
static int reaverOn = 1;
static ThrowItem aim = {.throwAnim = THROW_CLIP};
static ThrowItem *throws[6] = {[5] = &aim};
static RazielData razielData = {.throwList = throws};
static BSPNode pillarRoot;
static BSPTree pillar;
static Shot seen;

char monVersion[] = "fixture";

int port_has_flag(const char *name)
{
    return strcmp(name, "-uncut") == 0;
}

/* No hit here is on a bell: reaver_hits.c has them */
void port_uncut_imbue_strike(Instance *target)
{
    (void)target;
}

char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    (void)memType;
    assert(allocSize <= sizeof(extraVars));
    return (char *)extraVars;
}

/* Only Turel and the blade are in a level. Its terrain has no groups, so no water flows. */
Level *STREAM_GetLevelWithID(long id)
{
    static Terrain terrain = {.numBSPTrees = 1, .BSPTreeArray = &pillar};
    static Level level = {.terrain = &terrain};

    return (id == UNIT) ? &level : NULL;
}

Instance *razGetHeldWeapon()
{
    return held;
}

/* Full health gives him the Reaver again, but not when he holds a thing */
void GainHealth(int data)
{
    assert((data * 20000) / 4096 == 400000);
    heals++;

    if (held != &sword.instance)
    {
        held = &reaver.instance;
        reaverData.ReaverOn = 1;
    }
}

int __wrap_G2EmulationInstanceQueryAnimation(Instance *instance, int CurrentSection)
{
    assert((instance == &raziel.instance) && (CurrentSection == 1));
    return razielClip;
}

void __wrap_G2EmulationInstanceSetMode(Instance *instance, int CurrentSection, int Mode)
{
    (void)CurrentSection;

    if (instance == &shot.instance)
    {
        clipMode = Mode;
    }
}

Instance *MISSILE_FireAtInstance(Instance *instance, MonsterMissile *missiledef, Instance *target)
{
    assert((instance == &turel.instance) && (missiledef == &missileDef) && (target == &raziel.instance));
    return &shot.instance;
}

/* the sounds of the shot are turel_boss.c's */
unsigned long SOUND_Play3dSound(Position *position, int sfxToneID, int pitch, int maxVolume, int minVolDist)
{
    (void)position; (void)sfxToneID; (void)pitch; (void)maxVolume; (void)minVolDist;
    return 0;
}

int MON_AnimPlayingFromList(Instance *instance, char *animList, int animtype)
{
    (void)instance; (void)animList; (void)animtype;
    return 1;
}

int __wrap_G2EmulationInstanceQueryPassedFrame(Instance *instance, int CurrentSection, int frame)
{
    (void)instance; (void)CurrentSection; (void)frame;
    return 1;
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if ((instance == &raziel.instance) && (query == queryMode))
    {
        return razielMode;
    }

    return (instance->queryFunc != NULL) ? instance->queryFunc(instance, query) : 0;
}

int INSTANCE_Linked(Instance *instance1, Instance *instance2)
{
    return instance1 == instance2;
}

static int from_blade(void)
{
    Position *at = &shot.instance.position, *to = &reaver.instance.position;

    return MATH3D_LengthXYZ(at->x - to->x, at->y - to->y, at->z - to->z);
}

/* the last step of the pull */
void INSTANCE_KillInstance(Instance *instance)
{
    assert(instance == &shot.instance);
    seen.left = from_blade();
    instance->flags |= 0x20;
}

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if ((instance == &raziel.instance) && (message == 0x1000000))
    {
        seen.hits++;
        seen.damage += ((evMonsterHitData *)data)->power;
    }
    else if ((instance == &reaver.instance) && (message == 0x800103))
    {
        assert(data == 9);

        /* a blade that is on would spend it at once */
        assert((reaver.instance.flags2 & 0x40000));

        reaverData.CurrentReaver = data;
        seen.charges++;
    }
    else if ((instance == &turel.instance) && (message == 0x100001D))
    {
        thrown++;
    }
}

/* the bolt that the Reaver fires, or none when the game has no place for it */
Instance *INSTANCE_BirthObject(Instance *parent, Object *object, int modelNum)
{
    (void)modelNum;
    assert((parent == &raziel.instance) && (object == &force));
    return (bolt.instance.object != NULL) ? &bolt.instance : NULL;
}

/* drawing, sound and the monster's own frame, which these cases do without */
#define NOTHING(name, ...) void name(__VA_ARGS__) { }
NOTHING(MON_DefaultQueueHandler) NOTHING(RAZIEL_SetInteractiveMusic)
NOTHING(port_qol_reaver_projectile_light) NOTHING(FX_EndInstanceEffects) NOTHING(G2EulerAngles_FromMatrix)
NOTHING(GAMEPAD_Shock1) NOTHING(GAMEPAD_Shock) NOTHING(CAMERA_SetShake) NOTHING(FX_DoBlastRing)
FX_MATRIX *FX_GetMatrix(FXTracker *fxTracker) { return NULL; }
int MON_TurnToPosition(Instance *instance, Position *position, short turnspeed) { return 0; }
NOTHING(INSTANCE_LinkToParent, Instance *instance, Instance *parent, int node)
NOTHING(MON_DefaultInit, Instance *instance)
NOTHING(MonsterProcess, Instance *instance, GameTracker *gameTracker)
NOTHING(__wrap_G2EmulationInstanceSetAnimation, Instance *instance, int CurrentSection, int NewAnim, int NewFrame, int Frames)

unsigned long MON_GetTime(Instance *instance)
{
    (void)instance;
    return now;
}

/* `ahead` of Raziel to Turel and `side` of that line, which is on no axis */
static void place(Body *body, Object *object, int ahead, int side, int z)
{
    memset(body, 0, sizeof(*body));
    body->instance.object = object;
    body->instance.position = body->instance.oldPos = (Position){((ahead * 3) - (side * 4)) / 5, ((ahead * 4) + (side * 3)) / 5, z};
}

/* It keeps those that the body has */
static void add_spheres(Body *body, HSphere *spheres, int count, int segment)
{
    int i;

    for (i = 0; i < count; i++)
    {
        body->prims[body->collision.numHPrims + i] = (HPrim){.hpFlags = 0x2f, .withFlags = 0x76, .type = 1, .segment = segment, .data.hsphere = &spheres[i]};
    }

    body->collision = (HModel){.hPrimList = body->prims, .numHPrims = body->collision.numHPrims + count};
    body->instance.hModelList = &body->collision;
}

/* a projectile in the air, as ThrowPhysOb leaves it */
static void throw(Body *body, Body *from, int look, int speed, int zVel)
{
    body->data = (PhysObData){.Mode = 0x1010, .physObTimer = 614400, .throwingInstance = &from->instance};
    ((evObjectBirthProjectileData *)&body->data)->joint = look;
    add_spheres(body, &weaponSphere, 1, 0);
    body->instance.data = &properties;
    body->instance.extraData = &body->data;
    body->instance.parent = &from->instance;
    body->instance.processFunc = ProcessPhysicalObject;
    body->instance.collideFunc = CollidePhysicalObject;
    body->instance.xVel = (speed * 3) / 5;
    body->instance.yVel = (speed * 4) / 5;
    body->instance.zVel = zVel;
    body->instance.maxXVel = body->instance.maxYVel = body->instance.maxZVel = 1000;
}

/* the matrices of G2Instance_BuildTransforms: the first time there is no old one */
static void build(Body *body)
{
    MATRIX *matrix;
    int i;

    matrix = body->matrices[body->instance.matrix == body->matrices[0]];

    for (i = 0; i < 4; i++)
    {
        matrix[i] = (MATRIX){.m = {{4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096}}, .t = {body->instance.position.x, body->instance.position.y, body->instance.position.z + body->up}};
    }

    body->instance.oldMatrix = body->instance.matrix;
    body->instance.matrix = matrix;
}

/* Two times: the collision needs the matrix of the frame before too */
static void put(Body *body, int x, int y, int z)
{
    body->instance.position = (Position){x, y, z};
    build(body);
    build(body);
}

static void process(Body *body)
{
    if (body->instance.object != NULL)
    {
        body->instance.oldPos = body->instance.position;

        if (body->instance.processFunc != NULL)
        {
            body->instance.processFunc(&body->instance, &gameTrackerX);
        }
    }
}

/* The lists of the game. The process goes from the newest to the oldest. In the
 * collision groups the projectiles are in 15, Raziel in 7, Turel and the blade in 31. */
static void link_all(void)
{
    static Body *const order[] = {&bolt, &shot, &oldBolt, &turel, &raziel};
    static Body *const last31[] = {&turel, &reaver};
    Instance **next;
    NodeType *last;
    int i;

    memset(&list, 0, sizeof(list));
    next = &list.first;
    last = &list.group[15];

    for (i = 0; i < 5; i++)
    {
        if (order[i]->instance.object == NULL)
        {
            continue;
        }

        *next = &order[i]->instance;
        next = &order[i]->instance.next;
        *next = NULL;

        order[i]->instance.node.next = NULL;

        if (i < 2)
        {
            last->next = &order[i]->instance.node;
            last = last->next;
        }
    }

    list.group[7].next = &raziel.instance.node;

    /* a body with no matrix yet touches nothing */
    last = &list.group[31];

    for (i = 0; i < 2; i++)
    {
        last31[i]->instance.node.next = NULL;
        last->next = &last31[i]->instance.node;
        last = last->next;
    }
}

static int from_hips(void)
{
    Position *at = &shot.instance.position, *to = &raziel.instance.position;

    return MATH3D_LengthXYZ(at->x - to->x, at->y - to->y, at->z - to->z - BODY_HEIGHT);
}

/* One shot from `way` units before Raziel. His own bolt `look` starts in the
 * frame `start`, `side` units off the line. With 0 he has none. He lets go of the
 * aim `early` frames before. */
static Shot run(int rate, int way, int start, int look, int side)
{
    int frame, wasShot, wasBolt;

    seen = (Shot){.end = NEVER};
    gameTrackerX.timeMult = rate;
    gameTrackerX.instanceList = &list;
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    gameTrackerX.gameData.asmData.MorphType = 0;
    clipMode = now = heals = razielMode = thrown = 0;
    held = &reaver.instance;

    place(&turel, &morboss, way, 0, 0);
    place(&raziel, &player, 0, 0, 0);
    raziel.up = BODY_HEIGHT;
    raziel.instance.data = &razielData;
    place(&reaver, &player, BLADE_START, 0, BLADE_HEIGHT);
    place(&shot, &force, way, 0, SHOT_HEIGHT + rise);
    place(&bolt, NULL, 0, 0, 0);

    /* a bolt that he fired before, which still bursts */
    place(&oldBolt, &force, way, 1000, BOLT_HEIGHT);
    throw(&oldBolt, &raziel, BOLT, 0, 0);
    oldBolt.instance.collideFunc = CollideReaverProjectile;
    oldBolt.data.Mode = BURST | 0x1001;

    add_spheres(&raziel, bodySpheres, 2, 1);
    add_spheres(&raziel, &wristSpheres[0], 1, 2);
    add_spheres(&raziel, &wristSpheres[1], 1, 3);
    COLLIDE_SegmentCollisionOff(&raziel.instance, 2);
    COLLIDE_SegmentCollisionOff(&raziel.instance, 3);

    add_spheres(&reaver, &bladeSphere, 1, 0);
    ((bladeIsOn != 0) ? COLLIDE_SegmentCollisionOn : COLLIDE_SegmentCollisionOff)(&reaver.instance, 0);
    reaver.instance.collideFunc = SoulReaverCollide;
    reaver.instance.LinkParent = &raziel.instance;
    reaver.instance.currentStreamUnitID = UNIT;
    build(&reaver);
    build(&reaver);

    reaverData = (ReaverData){.CurrentReaver = 2, .ReaverOn = reaverOn, .ReaverChargeTime = 61440};
    reaver.instance.extraData = &reaverData;
    reaver.instance.queryFunc = SoulReaverQuery;

    turel.instance.data = &attributes;
    turel.instance.extraData = &mv;
    turel.instance.instanceID = 1;
    turel.instance.currentStreamUnitID = UNIT;
    ((MonsterFunctionTable *)morboss.relocModule)->initFunc(&turel.instance);

    /* what a touch does to him is turel_boss.c's */
    turel.instance.collideFunc = NULL;

    throw(&shot, &turel, SHOT, -SHOT_SPEED, ((BODY_HEIGHT - SHOT_HEIGHT - rise) * SHOT_SPEED) / way);
    shot.instance.work2 = 5000;     /* MISSILE_Fire */
    mv.enemy = &enemy;
    mv.auxFlags = 0;
    fire(&turel.instance);

    for (frame = 0; frame < 240; frame++)
    {
        now = (frame * rate * 33) / 4096;
        razielClip = (frame >= start - early) ? THROW_CLIP : OTHER_CLIP;

        if (frame > 0)
        {
            process(&bolt);
            process(&shot);
            process(&turel);
        }

        if (frame == start)
        {
            reaverData.ReaverChargeTime = 0;

            if (look != 0)
            {
                place(&bolt, &force, BOLT_START, side, BOLT_HEIGHT);
                throw(&bolt, &raziel, look, BOLT_SPEED, (rise * BOLT_SPEED) / way);
                bolt.instance.parent = &owner->instance;

                if (look != FORCE)
                {
                    bolt.instance.collideFunc = CollideReaverProjectile;
                }
            }
        }

        if ((shot.instance.flags & 0x20))
        {
            seen.pull = frame - seen.end;
            break;
        }

        build(&raziel);
        build(&shot);

        if (bolt.instance.object != NULL)
        {
            build(&bolt);
        }

        /* a waiting burst's rules are not for a shot in the air */
        assert((!(shot.data.Mode & FLIES)) || (!(shot.data.Mode & BURST)));

        link_all();

        wasShot = shot.data.Mode & FLIES;
        wasBolt = bolt.data.Mode & FLIES;

        COLLIDE_InstanceList(&list);

        if ((wasShot != 0) && (!(shot.data.Mode & FLIES)))
        {
            seen.end = frame;
            seen.from = from_blade();
            seen.clash = (wasBolt != 0) && (!(shot.data.Mode & PULLED)) && ((bolt.data.Mode & BURST) != 0);
        }

        if (!(shot.data.Mode & (FLIES | PULLED)))
        {
            break;
        }
    }

    seen.stays = !(shot.data.Mode & (FLIES | PULLED | BURST));
    seen.flies = (bolt.data.Mode & FLIES) != 0;
    seen.burst = (bolt.data.Mode & BURST) != 0;
    seen.late = ((BOLT_START * 3) / 5) + ((frame - start) * ((bolt.instance.xVel * rate) / 4096)) - bolt.instance.position.x;

    return seen;
}

/* It touches him while he aims, or in the frame in which he starts to let go
 * too late, or when he has no bolt: a hit, and no charge */
static void test_hit(int rate)
{
    Shot result;
    int contact, way, start;

    for (way = LEAST; way <= MOST; way += 7)
    {
        result = run(rate, way, NEVER, 0, 0);
        assert((result.hits == 1) && (result.damage == 30 * 256) && (result.charges == 0) && (result.stays == 0));

        /* at the contact, not before: the spheres reach 212 */
        assert(abs((way * 4096) / (SHOT_SPEED * rate) - result.end) * rate * SHOT_SPEED <= 4096 * 260);
    }

    for (way = LEAST; way <= MOST; way += 95)
    {
        contact = run(rate, way, NEVER, 0, 0).end;

        for (start = 0; start <= contact + 1; start++)
        {
            result = run(rate, way, start, 0, 0);
            assert((result.hits == 1) && (result.damage == 30 * 256) && (result.charges == 0) && (result.end == contact));
        }

        early = 2;
        result = run(rate, way, contact + 3, BOLT, 0);
        assert((result.hits == 1) && (result.charges == 0) && (result.end == contact));

        /* in time, but the Reaver is off */
        reaverOn = 0;
        result = run(rate, way, contact + 1, BOLT, 0);
        assert((result.hits == 1) && (result.charges == 0) && (result.end == contact));
        reaverOn = 1;
        early = 0;
    }
}

/* He let go in time, but his bolt starts in the frame of the contact or later:
 * the Reaver takes the shot, in the same time at each rate. His bolt flies on. */
static void test_grace(int rate)
{
    Shot result;
    int contact, way, late;

    early = 2;

    for (way = LEAST; way <= MOST; way += 7)
    {
        contact = run(rate, way, NEVER, 0, 0).end;

        for (late = 0; late <= early; late++)
        {
            result = run(rate, way, contact + late, BOLT, 0);

            assert((result.hits == 0) && (result.charges == 1) && (result.end == contact));

            /* 1/6 s, or 10 of the 1/60 s, to one step before the blade */
            assert(abs((result.pull * rate) - (10 * 2048)) < rate);
            assert(abs((result.left * result.pull) - result.from) <= 2 * result.pull + result.from / 8);

            assert((late == 0) || ((result.flies != 0) && (result.late == 0)));
        }
    }

    early = 0;
}

/* He fires in each frame of the flight, also with the two lines apart. `first`
 * is the least way. Each bolt of his bursts with the shot, also the plain force,
 * and the burst stays, near him and far away. The shot flies on through another's bolt. */
static void test_clash(int rate, int first, int look)
{
    static const int sides[] = {0, 75, -75, 170, -170};
    Shot result;
    int contact, way, start, i;

    for (way = first; way <= MOST; way += (rise == 0) ? 83 : 171)
    {
        contact = run(rate, way, NEVER, 0, 0).end;

        for (start = 0; start < contact; start++)
        {
            /* 170 is the most that two flat lines can be apart, and a steep one is apart in height too */
            for (i = 0; i < ((rise == 0) ? 5 : 3); i++)
            {
                result = run(rate, way, start, look, sides[i]);
                assert(result.charges == 0);

                if (owner == &raziel)
                {
                    assert((result.clash != 0) && (result.hits == 0));
                    assert((result.stays != 0) && (clipMode == 2));
                    continue;
                }

                assert((result.hits == 1) && (result.damage == 30 * 256));
                assert((result.end >= contact) && (result.end <= contact + 1));

                /* nothing stops the other bolt where it passes the shot in one frame */
                assert((result.burst != 0) || (rate > 1024));
            }
        }
    }
}

/* what comes of a burst that stays. Raziel is at a place with the burst's
 * `away` units before him, and does one thing after `at` ms. */
typedef struct
{
    int end;            /* ms to the end of its time, or to the pull */
    int taken;
    int z;              /* its height then, over the floor */
    int pull;           /* ms of its way into the blade */
    int charges;
    int heals;
} Rest;

enum { WAITS, COMES, DROPS, SHIFTS, SHIFTS_IN_THE_PULL, LOSES_THE_REAVER, HOLDS_ANOTHER, REAVER_OFF, FIRES, FIRES_FROM_A_SWING,
       LEFT_CLAW, RIGHT_CLAW, CLAW_OFF, HURT_CLAW, BLADE, BLADE_OFF, OTHER_BLADE, TURELS_CLAW };

/* The swing's weapon is `gap` from the middle of the burst */
static int gap;

static void swing(int what)
{
    Position *at = &shot.instance.position, *hips = &raziel.instance.position;
    HSphere *wrist = &wristSpheres[what == RIGHT_CLAW];

    razielMode = ATTACK_MODE;

    switch (what)
    {
    case HURT_CLAW:
        held = NULL;
        /* fall through */
    case LEFT_CLAW: case RIGHT_CLAW: case CLAW_OFF:
        wrist->position = (Position){at->x - hips->x + gap, at->y - hips->y, at->z - hips->z - BODY_HEIGHT};

        if (what != CLAW_OFF)
        {
            COLLIDE_SegmentCollisionOn(&raziel.instance, (what == RIGHT_CLAW) ? 3 : 2);
        }

        break;
    case OTHER_BLADE:
        held = &sword.instance;
        sword.instance.extraData = &reaverData;
        /* fall through */
    case BLADE: case BLADE_OFF:
        put(&reaver, at->x + gap, at->y, at->z);

        if (what != BLADE_OFF)
        {
            COLLIDE_SegmentCollisionOn(&reaver.instance, 0);
        }

        break;
    case TURELS_CLAW:
        add_spheres(&turel, &turelSpheres[1], 1, 0);
        put(&turel, at->x + gap, at->y, at->z);
        break;
    }
}

static void end_swing(void)
{
    razielMode = 0;
    COLLIDE_SegmentCollisionOff(&raziel.instance, 2);
    COLLIDE_SegmentCollisionOff(&raziel.instance, 3);
    COLLIDE_SegmentCollisionOff(&reaver.instance, 0);
}

static Rest rest(int rate, int height, int away, int at, int what)
{
    Rest result = {.end = NEVER};
    int i, begin, from, swingEnd = NEVER;

    run(rate, 1500, 0, BOLT, 0);
    assert(seen.stays != 0);

    /* a bolt can follow a swing, and the mode can stay */
    razielMode = ((what == FIRES) || (what == FIRES_FROM_A_SWING)) ? ATTACK_MODE : 0;

    begin = now;
    shot.instance.position = shot.instance.oldPos = (Position){(away * 3) / 5, (away * 4) / 5, height};

    for (i = 1; i < (3000 * 4096) / (33 * rate); i++)
    {
        now = begin + ((i * rate * 33) / 4096);
        from = shot.instance.position.z;

        if (now - begin >= swingEnd)
        {
            swingEnd = NEVER;
            end_swing();
        }

        if ((now - begin >= at) && (at >= 0))
        {
            at = -1;

            switch (what)
            {
            case COMES:
                raziel.instance.position.x = shot.instance.position.x;
                raziel.instance.position.y = shot.instance.position.y;
                build(&raziel);
                break;
            case DROPS:
                raziel.instance.position.z = -320;
                build(&raziel);
                break;
            case SHIFTS:
                /* the game changes MorphType at the end of the shift */
                gameTrackerX.gameData.asmData.MorphTime = 0;
                break;
            case LOSES_THE_REAVER:
                /* the hit came in a swing of the blade */
                held = NULL;
                COLLIDE_SegmentCollisionOn(&reaver.instance, 0);
                break;
            case HOLDS_ANOTHER:
                sword.instance.extraData = &reaverData;
                held = &sword.instance;
                break;
            case REAVER_OFF:
                reaverData.ReaverOn = 0;
                break;
            case FIRES: case FIRES_FROM_A_SWING:
                razielMode = (what == FIRES) ? 0 : (ATTACK_MODE | THROW_MODE);
                place(&bolt, &force, BOLT_START, 0, height);
                throw(&bolt, &raziel, BOLT, BOLT_SPEED, 0);
                bolt.instance.collideFunc = CollideReaverProjectile;
                break;
            case WAITS: case SHIFTS_IN_THE_PULL:
                break;
            default:
                swing(what);
                swingEnd = now - begin + SWING;
                break;
            }
        }

        process(&bolt);
        process(&shot);

        if ((result.end == NEVER) && ((shot.data.Mode & (PULLED | BURST))))
        {
            result.end = now - begin;
            result.taken = (shot.data.Mode & PULLED) != 0;
            result.z = from;
            assert(clipMode == ((result.taken != 0) ? 2 : 1));

            if (what == SHIFTS_IN_THE_PULL)
            {
                gameTrackerX.gameData.asmData.MorphTime = 0;
            }
        }

        assert((result.end != NEVER) || (abs(shot.instance.position.z - from) <= ((24 * rate) / 4096)));

        if ((shot.instance.flags & 0x20))
        {
            result.pull = now - begin - result.end;
            break;
        }

        build(&shot);

        if ((what == FIRES) || (what == FIRES_FROM_A_SWING))
        {
            build(&bolt);
        }

        link_all();
        COLLIDE_InstanceList(&list);
    }

    result.charges = seen.charges;
    result.heals = heals;
    assert(seen.hits == 0);

    return result;
}

/* The burst of a hit ends: nothing to take, also where he stands */
static void test_nothing_left(int rate)
{
    int frame;

    run(rate, MOST, NEVER, BOLT, 0);
    assert((seen.clash == 0) && (seen.stays == 0));

    shot.instance.position = (Position){0, 0, BODY_HEIGHT};

    for (frame = 0; frame < 30; frame++)
    {
        process(&shot);
        assert((shot.data.Mode & BURST) && (!(shot.data.Mode & PULLED)));
    }

    assert(seen.charges == 0);
}

/* A claw or the blade takes the burst where his body does not reach it */
static void test_strike(int rate)
{
    static const struct { int what, gap, taken; } rows[] =
    {
        {LEFT_CLAW, 100, 1}, {RIGHT_CLAW, 100, 1}, {CLAW_OFF, 100, 0}, {HURT_CLAW, 100, 1},
        {BLADE, 100, 1}, {BLADE_OFF, 100, 0}, {OTHER_BLADE, 100, 0}, {TURELS_CLAW, 100, 0},
        /* the reach is that of the two spheres */
        {LEFT_CLAW, 105 + 40 - 1, 1}, {LEFT_CLAW, 105 + 40 + 1, 0}, {BLADE, 105 + 90 - 1, 1}, {BLADE, 105 + 90 + 1, 0},
    };
    int frame = (33 * rate) / 4096 + 1;
    Rest result;
    int i, at;

    for (i = 0; i < (int)(sizeof(rows) / sizeof(rows[0])); i++)
    {
        gap = rows[i].gap;

        for (at = 0; at < REST_MS - SWING - frame; at += 300)
        {
            result = rest(rate, REST_HEIGHT, 400, at, rows[i].what);
            assert((result.taken == rows[i].taken) && (result.charges == rows[i].taken) && (result.heals == rows[i].taken));
            assert((shot.instance.flags & 0x20) || (rows[i].taken == 0));
            assert(abs(result.end - ((rows[i].taken != 0) ? at : REST_MS)) <= 2 * frame);
        }
    }

    /* its time is over, and the clip still plays */
    gap = 100;
    result = rest(rate, REST_HEIGHT, 400, REST_MS + 2 * frame, BLADE);
    assert((result.taken == 0) && (result.charges == 0));

    /* a blade in the way of the projectile stops it, and gets nothing */
    bladeIsOn = 1;
    run(rate, 1500, NEVER, 0, 0);
    bladeIsOn = 0;
    assert((seen.end != NEVER) && (seen.hits == 0) && (seen.stays == 0) && (!(shot.data.Mode & PULLED)) && (heals == 0));
}

enum { AIR, TUREL, PILLAR };

/* He swings again and again. With `at` NEVER his blade takes the burst, else his
 * body touches it after `at` ms. The blade also meets `target`. */
static void swing_on(int rate, int at, int target)
{
    CollideInfo touch = {.type0 = 1, .type1 = 3, .level = STREAM_GetLevelWithID(UNIT), .bspID = WALL};
    int i, begin, time, on, was, charged, spent;

    run(rate, 1500, 0, BOLT, 0);
    pillar = (BSPTree){.bspRoot = &pillarRoot, .flags = 0x200, .ID = WALL};

    begin = now;
    was = charged = spent = 0;

    shot.instance.position = shot.instance.oldPos = (Position){400, 0, REST_HEIGHT};
    put(&reaver, (at == NEVER) ? 500 : 1000, 0, REST_HEIGHT);

    if (target == TUREL)
    {
        add_spheres(&turel, turelSpheres, 1, 0);
        put(&turel, reaver.instance.position.x + 200, 0, REST_HEIGHT);
    }

    for (i = 1; i < (2600 * 4096) / (33 * rate); i++)
    {
        now = begin + ((i * rate * 33) / 4096);
        time = now - begin;

        razielMode = ATTACK_MODE;
        on = (time >= FREE_SWING) && (((time - FREE_SWING) % NEXT_SWING) < SWING);

        if (on != was)
        {
            ((on != 0) ? COLLIDE_SegmentCollisionOn : COLLIDE_SegmentCollisionOff)(&reaver.instance, 0);

            /* one swing after the charge is enough */
            assert((on == 0) || (charged == 0) || (spent != 0) || (target == AIR) || (time < charged + NEXT_SWING + TWO_FRAMES));
        }

        if ((time >= at) && (!(shot.data.Mode & PULLED)))
        {
            raziel.instance.position.x = shot.instance.position.x;
            build(&raziel);
        }

        if (!(shot.instance.flags & 0x20))
        {
            process(&shot);
            build(&shot);
        }

        if ((seen.charges != 0) && (charged == 0))
        {
            charged = time;
        }

        was = on;

        link_all();
        COLLIDE_InstanceList(&list);

        if ((target == PILLAR) && (!(reaver.instance.flags2 & 0x40000)))
        {
            reaver.instance.collideInfo = &touch;
            reaver.instance.collideFunc(&reaver.instance, &gameTrackerX);
        }

        if ((spent == 0) && ((thrown != 0) || ((pillar.flags & 0x3))))
        {
            spent = time;
            assert((on != 0) && (charged != 0));
        }
    }

    /* one charge. It is there after the swing that took it, and a later one uses it */
    assert((seen.charges == 1) && (shot.instance.flags & 0x20));
    assert((spent != 0) == (target != AIR));
    assert((spent == 0) || (reaverData.CurrentReaver == 2));
    assert((at != NEVER) || (charged >= FREE_SWING + SWING));
    assert((at != NEVER) || (spent == 0) || (spent >= FREE_SWING + NEXT_SWING));
    assert((thrown == (target == TUREL)) && (((pillar.flags & 0x3) == 0x3) == (target == PILLAR)));
}

/* A hit ends the swing and takes the Reaver, and the blade's collision stays on: the burst still ends */
static void test_hit_in_swing(int rate)
{
    int i;

    run(rate, 1500, 0, BOLT, 0);

    razielMode = ATTACK_MODE;
    COLLIDE_SegmentCollisionOn(&reaver.instance, 0);
    shot.instance.position = (Position){0, 0, REST_HEIGHT};

    for (i = 0; i < (300 * 4096) / (33 * rate); i++)
    {
        process(&shot);
        build(&shot);
        assert((shot.data.Mode & PULLED) && (!(shot.instance.flags & 0x20)) && (seen.charges == 0));
    }

    razielMode = 0;
    reaverData.ReaverOn = 0;
    process(&shot);
    assert((shot.instance.flags & 0x20) && (seen.charges == 1));
}

/* The swing that takes the burst does not spend its charge, on Turel or on a pillar. The next one does. */
static void test_swing(int rate)
{
    int target, at;

    for (target = AIR; target <= PILLAR; target++)
    {
        swing_on(rate, NEVER, target);

        for (at = 0; at < 900; at += 11)
        {
            swing_on(rate, at, target);
        }
    }
}

static void test_rest(int rate)
{
    static const int hurt[] = {LOSES_THE_REAVER, REAVER_OFF};
    int frame = (33 * rate) / 4096 + 1;
    Rest result;
    int i;

    /* he does not come: it waits, and ends. From below and from above it goes to his chest */
    for (i = 147; i <= 552; i += 405)
    {
        result = rest(rate, i, 600, 0, WAITS);
        assert((result.taken == 0) && (result.charges == 0) && (abs(result.end - REST_MS) <= frame) && (result.z == REST_HEIGHT) && (result.heals == 0));
    }

    /* he comes: one charge, whenever it is in the time */
    for (i = 0; i < REST_MS - frame; i += 100)
    {
        result = rest(rate, REST_HEIGHT, 600, i, COMES);
        assert((result.taken == 1) && (result.charges == 1) && (abs(result.end - i) <= 2 * frame));
        assert(abs(result.pull - 165) <= 2 * frame);
    }

    result = rest(rate, REST_HEIGHT, 600, REST_MS + 2 * frame, COMES);
    assert((result.taken == 0) && (result.charges == 0));

    /* at 552 it is out of his reach. Then it comes down to him */
    result = rest(rate, 552, 0, 0, COMES);
    assert((result.charges == 1) && (result.end > 100) && (result.end < 200) && (result.z > 460));

    /* he drops from a step, and it goes after him */
    result = rest(rate, REST_HEIGHT, 600, 300, DROPS);
    assert((result.taken == 0) && (result.z == REST_HEIGHT - 320));

    /* the reach. The burst is at the end of its way, 100 over his hips */
    for (i = 150; i < 230; i++)
    {
        result = rest(rate, REST_HEIGHT, i, 0, WAITS);
        shot.instance.position = (Position){(i * 3) / 5, (i * 4) / 5, REST_HEIGHT};
        raziel.instance.position = (Position){0, 0, 0};
        assert(result.taken == (from_hips() <= REACH));
        assert(result.charges == result.taken);
    }

    /* a hit took the Reaver: the burst heals him, and the Reaver is back for the charge */
    for (i = 0; i < 2; i++)
    {
        result = rest(rate, REST_HEIGHT, 0, 0, hurt[i]);
        assert((result.heals == 1) && (result.taken == 1) && (result.charges == 1) && (result.end <= 2 * frame));
    }

    /* with another weapon in his hand it heals him and charges nothing, and it still ends */
    result = rest(rate, REST_HEIGHT, 0, 0, HOLDS_ANOTHER);
    assert((result.heals > 0) && (result.taken == 0) && (result.charges == 0) && (abs(result.end - REST_MS) <= frame));

    /* the spectral realm: it ends at once, and a pull charges nothing */
    result = rest(rate, REST_HEIGHT, 0, 0, SHIFTS);
    assert((result.heals == 0) && (result.taken == 0) && (result.end <= 2 * frame));
    result = rest(rate, REST_HEIGHT, 0, 0, SHIFTS_IN_THE_PULL);
    assert((result.taken == 1) && (result.charges == 0) && ((shot.instance.flags & 0x20)));

    /* his next bolt flies through it */
    for (i = FIRES; i <= FIRES_FROM_A_SWING; i++)
    {
        result = rest(rate, REST_HEIGHT, 600, 100, i);
        assert((result.taken == 0) && (abs(result.end - REST_MS) <= frame) && ((bolt.data.Mode & FLIES)));
    }
}

/* Two lines that are farther apart than the two spheres reach */
static void test_miss(int rate)
{
    Shot result;
    int contact, way, start;

    for (way = LEAST; way <= MOST; way += 95)
    {
        contact = run(rate, way, NEVER, 0, 0).end;

        for (start = 0; start < contact; start++)
        {
            result = run(rate, way, start, CHARGED, 300);
            assert((result.clash == 0) && (result.flies != 0) && (result.hits == 1) && (result.damage == 30 * 256));
            assert((result.end >= contact) && (result.end <= contact + 1));
        }
    }
}

/* The charged Reaver fires one bolt with Turel's projectile in it, and is
 * the Material Reaver again. No bolt, no loss. The Fire Reaver stays. */
static void test_launch(void)
{
    static const int cases[][4] = {{9, 1, CHARGED, 2}, {9, 0, 0, 9}, {6, 1, 8, 6}};
    int i;

    objectAccess[19].object = &force;

    for (i = 0; i < 3; i++)
    {
        place(&raziel, &player, 0, 0, BODY_HEIGHT);
        place(&reaver, &player, BLADE_START, 0, BLADE_HEIGHT);
        place(&bolt, (cases[i][1] != 0) ? &force : NULL, 0, 0, 0);
        build(&reaver);
        reaverData = (ReaverData){.CurrentReaver = cases[i][0], .ReaverOn = 1, .ReaverChargeTime = 61440};
        reaver.instance.extraData = &reaverData;
        reaver.instance.LinkParent = &raziel.instance;
        bolt.instance.data = &properties;
        bolt.instance.extraData = &bolt.data;

        SoulReaverPost(&reaver.instance, 0x800010, 0);

        assert(((evObjectBirthProjectileData *)&bolt.data)->joint == cases[i][2]);
        assert((reaverData.CurrentReaver == cases[i][3]) && (reaverData.ReaverChargeTime == 0));
    }
}

int main(void)
{
    MonsterStateChoice *choice;
    int i;

    port_uncut_turel_bind(&morboss);

    for (choice = ((MonsterFunctionTable *)morboss.relocModule)->stateFuncs; choice->state != MONSTER_STATE_PROJECTILE; choice++)
    {
        assert(choice->state != -1);
    }

    fire = choice->functions.stateFunction;

    gameTrackerX.playerInstance = &raziel.instance;
    test_launch();

    for (i = 0; i < 4; i++)
    {
        test_hit(rates[i]);
        test_grace(rates[i]);
        test_clash(rates[i], LEAST, CHARGED);
        test_clash(rates[i], LEAST, BOLT);
        test_clash(rates[i], LEAST, FORCE);
        owner = &sword;
        test_clash(rates[i], LEAST, FORCE);
        owner = &raziel;
        test_rest(rates[i]);
        test_nothing_left(rates[i]);
        test_strike(rates[i]);
        test_swing(rates[i]);
        test_hit_in_swing(rates[i]);
        test_miss(rates[i]);

        /* he is on another level: the shot and the bolt are steep */
        for (rise = -600; rise <= 600; rise += 1200)
        {
            test_clash(rates[i], 1300, CHARGED);
            test_clash(rates[i], 1300, BOLT);
        }

        rise = 0;
    }

    return 0;
}
