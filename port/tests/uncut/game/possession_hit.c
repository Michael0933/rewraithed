/*
 * -uncut: a possessed monster hits another one
 * (port/src/uncut/uncut_possession.c).
 *
 * Far from Raziel it has no enemy, and the game's own AI never attacks without
 * one. The pad's command, the messages, the states and the hits are the game's
 * code. A weapon touches its bearer's target while its sphere is on.
 */
#include <string.h>

#include "Game/CAMERA.h"
#include "Game/COLLIDE.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONSENSE.h"
#include "Game/MONSTER/MONTABLE.h"

#include "uncut_possession.h"
#include "../../common/check.h"

enum { UP = 0x1, ATTACK = 0x20 };                       /* the pad's commands */
enum { VAMPIRE = 0x2, SLUAGH = 0x802, OBJECT = 0x20 };  /* whatAmI */
enum { POWER = 4, DAMAGE = POWER << 8, HEALTH = 5 * DAMAGE };
enum { CLIP = 10, SPHERE_ON = 3, SPHERE_OFF = 7 };      /* frames */
enum { SWING = 45, CLIPS };                             /* clips */
enum { EMBRACES = 0x10000000 };                         /* mvFlags: it embraces who it hits */
enum { DRAWS_SOUL = 0x4 };                              /* auxFlags of a sluagh */
enum { FOOD = 0x8, MARKED = 0x1000 };                   /* mirFlags */
enum { WAS_HIT = 0x100 };                               /* mirConditions */

typedef struct
{
    Instance instance;
    MonsterVars vars;
    MonsterIR known[4];
    MonsterAttributes attributes;
    MonsterSubAttributes sub;
    Object object;
    HModel model;
    HPrim weapon;
    HSphere sphere;
    MATRIX bones[2];
    int clip, frame, loops;
    Instance *target;                                   /* who its weapon can touch */
} Monster;

GameTracker gameTrackerX;
MainTracker mainTrackerX;
Camera theCamera;
char monVersion[] = "fixture";

static Instance raziel, soul;
static Monster his, other;
static InstanceList list;
static Level level;

void port_daylight_free(Instance *instance)
{
    (void)instance;
}

int port_has_flag(const char *name)
{
    return strcmp(name, "-uncut") == 0;
}

static Monster *monster_of(Instance *instance)
{
    return (instance == &his.instance) ? &his : (instance == &other.instance) ? &other : NULL;
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if (monster_of(instance) != NULL)
    {
        return MonsterQuery(instance, query);
    }

    return (query == queryRazielAbilities) ? ABILITY_POSSESSION : (query == queryWhatAmI) ? OBJECT : 0;
}

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if (monster_of(instance) != NULL)
    {
        MonsterMessage(instance, message, data);
    }
}

Instance *INSTANCE_Find(long id)
{
    return (id == his.instance.introUniqueID) ? &his.instance : (id == other.instance.introUniqueID) ? &other.instance : NULL;
}

/* A clip ends after CLIP frames, or starts again (mode 2) */
void __wrap_G2EmulationInstanceSwitchAnimationAlpha(Instance *instance, int section, int anim, int frame, int frames, int mode, int alpha)
{
    Monster *monster = monster_of(instance);

    monster->clip = anim;
    monster->frame = 0;
    monster->loops = (mode == 2);
}

void __wrap_G2EmulationInstancePlayAnimation(Instance *instance)
{
    Monster *monster = monster_of(instance);

    if (++monster->frame == CLIP)
    {
        instance->flags2 |= monster->loops ? 0x2 : 0x10;
        monster->frame = monster->loops ? 0 : CLIP;
    }
}

int __wrap_G2EmulationInstanceQueryPassedFrame(Instance *instance, int section, int frame)
{
    return monster_of(instance)->frame == frame;
}

/* between its attacks the other one stands */
int __wrap_MON_ChooseCombatMove(Instance *instance, int reason)
{
    return MONSTER_ANIM_HIT1;
}

Level *STREAM_GetLevelWithID(long id)
{
    return &level;
}

/* open ground */
void COLLIDE_PointAndWorld(PCollideInfo *pcollideInfo, Level *at)
{
    pcollideInfo->type = 0;
}

void port_uncut_possession_hint(int possesses)
{
    (void)possesses;
}

void port_hint_scene(void)
{
}

int port_uncut_sacrifice(Instance *monster, int pressed)
{
    return 0;       /* no altar here */
}

/* no bolt */
int port_uncut_bolt_frame(long held, long pressed)
{
    return BOLT_NONE;
}

FXForceFieldEffect *FX_StartFField(Instance *instance, int size, Position *offset, int size_diff, int size_change, int deg_change, long color)
{
    return NULL;
}

#define NOTHING(name, ...) void name(__VA_ARGS__) { }
NOTHING(INSTANCE_Broadcast, Instance *sender, long whatAmI, int message, intptr_t data)
NOTHING(CAMERA_SetInstanceFocus, Camera *camera, Instance *instance)
NOTHING(port_uncut_bolt_drop, void)
NOTHING(FX_EndFField, Instance *instance)
NOTHING(G2Anim_SetCallback, G2Anim *anim, long (*callback)(), void *data)
NOTHING(G2Anim_SetLooping, G2Anim *anim)
NOTHING(port_cut_content_frame, void)
NOTHING(port_kain3_lights, void)
static void no_blood(Instance *instance, evFXHitData *data) { }

/* A monster of this kind, on the ground, at y */
static void put(Monster *monster, int id, int kind, int y)
{
    static MonsterStateChoice none = {.state = -1};
    static MonsterFunctionTable plain = {.stateFuncs = &none, .damageEffectFunc = no_blood};
    static MonsterAttackAttributes strike = {.attackHeight = 256, .knockBackDuration = 4, .damage = POWER,
                                             .sphereSegment = 1, .sphereOnFrame = SPHERE_ON, .sphereOffFrame = SPHERE_OFF, .animList = {SWING}};
    static MonsterCombatAttributes combat = {.hitPoints = 1, .numAttacks = 1, .combatRange = 700};
    static MonsterAllegiances allegiances;
    static MonsterAnim clips[CLIPS];
    static char roles[CLIPS];
    static MonsterIdle idle;
    int i;

    for (i = 0; i < CLIPS; i++)
    {
        roles[i] = i;
        clips[i].index[0] = i;
    }

    memset(monster, 0, sizeof(*monster));
    monster->sub = (MonsterSubAttributes){.animList = roles, .combatAttributes = &combat, .allegiances = &allegiances, .numSections = 1};
    monster->attributes = (MonsterAttributes){.magicnum = MAGIC_MONSTER, .whatAmI = kind, .attackAttributesList = &strike, .animList = clips, .idleList = &idle};
    monster->object = (Object){.data = &monster->attributes, .relocModule = &plain};
    monster->sphere.id = 9;
    monster->bones[1].t[2] = 256;                       /* in reach of the strike */
    monster->weapon = (HPrim){.type = 1, .segment = 1, .data.hsphere = &monster->sphere};
    monster->model = (HModel){.numHPrims = 1, .hPrimList = &monster->weapon};
    monster->instance = (Instance){.object = &monster->object, .data = &monster->attributes, .extraData = &monster->vars, .introUniqueID = id, .position = {.y = y},
                                   .hModelList = &monster->model, .matrix = monster->bones, .oldMatrix = monster->bones};
    monster->vars = (MonsterVars){.subAttr = &monster->sub, .pathSlotID = -1, .hitPoints = HEALTH, .freeIRs = monster->known};

    for (i = 1; i < COUNT(monster->known); i++)
    {
        monster->known[i - 1].next = &monster->known[i];
    }

    MONTABLE_SetupTablePointer(&monster->object);
}

static void weapon_touches(Monster *monster)
{
    static HSphere body = {.id = 8};
    CollideInfo collide = {.type0 = 1, .prim0 = &monster->sphere, .type1 = 1, .prim1 = &body, .inst1 = monster->target};

    if ((monster->target != NULL) && (monster->weapon.hpFlags & 0x1))
    {
        monster->instance.collideInfo = &collide;
        MonsterCollide(&monster->instance, &gameTrackerX);
        monster->instance.collideInfo = NULL;
    }
}

/* A frame has the game's order: the pad, the monsters, then what touches */
static void frame(long held)
{
    gameTrackerX.controlCommand[0][0] = held;
    port_uncut_frame(&gameTrackerX);
    INSTANCE_Post(&his.instance, 0x200000, 0);          /* a new list of who is near */
    INSTANCE_Post(&other.instance, 0x200000, 0);
    MonsterProcess(&his.instance, &gameTrackerX);
    MonsterProcess(&other.instance, &gameTrackerX);
    weapon_touches(&his);
    weapon_touches(&other);

    gameTrackerX.currentMaterialTime += 33;
    gameTrackerX.frameCount++;
}

static void frames(int count)
{
    while (count-- > 0)
    {
        frame(0);
    }
}

/* Raziel is far away, in a monster of this kind. Another one is in reach. */
static void start(const char *name, int kind)
{
    scenario = name;

    if (list.first != NULL)
    {
        frame(CMD_FEED);                                /* he leaves the last one */
        CHECK(!port_uncut_is_possessed(&his.instance));
    }

    raziel = (Instance){.position = {.y = 5000}};
    put(&his, 11, kind, 0);
    put(&other, 12, VAMPIRE, -400);
    his.target = &other.instance;
    raziel.next = &his.instance;
    his.instance.next = &other.instance;
    list.first = &raziel;

    gameTrackerX = (GameTracker){.playerInstance = &raziel, .instanceList = &list, .timeMult = 4096, .gameData.asmData.MorphTime = 1000};
    mainTrackerX.mainState = 1;
    theCamera.lagZ = 2048;                              /* Up is the way that he looks */

    port_uncut_possess(&his.instance);
    frame(0);
    CHECK((his.vars.enemy == NULL) && port_uncut_is_possessed(&his.instance));
}

/* One attack by the pad, to its end */
static void attack(void)
{
    frame(ATTACK);
    CHECK((his.instance.currentMainState == MONSTER_STATE_ATTACK) && (his.clip == SWING));
    frames(CLIP + 2);
    CHECK(his.instance.currentMainState == MONSTER_STATE_IDLE);
}

/* The pad still moves it */
static void obeys(void)
{
    frame(UP);
    CHECK(his.instance.currentMainState == MONSTER_STATE_PURSUE);
    frames(1);
    CHECK(his.instance.currentMainState == MONSTER_STATE_IDLE);
}

static void test_hit(void)
{
    enum { NOBODY, THE_OTHER, RAZIEL };
    static const struct { const char *name; int kind, enemy, embraces; } rows[] =
    {
        {"no enemy", VAMPIRE, NOBODY, 0},
        {"no enemy, and it embraces", VAMPIRE, NOBODY, EMBRACES},
        {"its enemy is who it hits", VAMPIRE, THE_OTHER, 0},
        {"its enemy is who it hits, and it embraces", VAMPIRE, THE_OTHER, EMBRACES},
        {"its enemy is Raziel", VAMPIRE, RAZIEL, EMBRACES},
        {"a sluagh with no enemy", SLUAGH, NOBODY, 0},
        {"a sluagh, its enemy is who it hits", SLUAGH, THE_OTHER, 0},
    };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        MonsterIR *enemy = NULL;

        start(rows[i].name, rows[i].kind);
        his.vars.mvFlags |= rows[i].embraces;

        if (rows[i].enemy != NOBODY)
        {
            enemy = MONSENSE_SetEnemy(&his.instance, (rows[i].enemy == RAZIEL) ? &raziel : &other.instance);
        }

        attack();
        CHECK(his.vars.enemy == enemy);
        CHECK((other.vars.hitPoints == HEALTH - DAMAGE) && (other.vars.enemy->instance == &his.instance));

        if (enemy != NULL)
        {
            CHECK(!!(enemy->mirConditions & WAS_HIT) == (rows[i].enemy == THE_OTHER));
            CHECK(!!(enemy->mirFlags & MARKED) == ((rows[i].enemy == THE_OTHER) && rows[i].embraces));
        }

        obeys();
    }
}

static void test_miss(void)
{
    start("no enemy, and it hits nothing", VAMPIRE);
    his.target = NULL;
    attack();
    CHECK(other.vars.hitPoints == HEALTH);
    obeys();
}

/* A sluagh draws in what it eats, and does not strike it. */
static void test_soul(void)
{
    start("a sluagh and its food", SLUAGH);
    MONSENSE_SetEnemy(&his.instance, &soul)->mirFlags |= FOOD;
    frame(ATTACK);
    CHECK((his.clip == MONSTER_ANIM_SOULSUCK) && (his.vars.auxFlags & DRAWS_SOUL));
}

static void test_hit_back(void)
{
    start("the victim hits back", VAMPIRE);
    attack();
    other.target = &his.instance;
    MON_ChooseAttack(&other.instance, other.vars.enemy);
    MON_SwitchStateDoEntry(&other.instance, MONSTER_STATE_ATTACK);

    while (his.vars.hitPoints == HEALTH)
    {
        frame(0);
    }

    frames(1);
    CHECK((his.instance.currentMainState == MONSTER_STATE_HIT) && (his.vars.hitPoints == HEALTH - DAMAGE));
    CHECK(his.vars.enemy->instance == &other.instance);
}

int main(void)
{
    test_hit();
    test_miss();
    test_soul();
    test_hit_back();

    return 0;
}
