/*
 * -uncut: a kill by the Reaver reaches the enemies near (port/src/uncut/uncut_reaver_blast.c).
 *
 * The messages, the enemies' answers and their states are the game's code. The victim's own death
 * is in game/reaver_hits.c.
 */
#include <string.h>

#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/OBTABLE.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/MONSTER/MONSTER.h"

#include "uncut_reaver.h"
#include "../../common/check.h"

enum { NOW = 100000, HEALTH = 0x5000, HIT = 0x3000, STUN = 5000, STONE = 7000 };
enum { VAMPIRE = 0x2, HUMAN = 0x8, BOSS = 0x10002, CRATE = 0x20 };              /* whatAmI */
enum { BLADE = 0x100001F, BOLT = 0x1000021, EXECUTION = 0x1000023 };
enum { TWO_REALMS = 0x2000000, SPECTRAL = 0x8000000 };                          /* Object.oflags2, Instance.flags2 */
enum { NOT_DRAWN = 0x800, CAN_DIE = 0x2000 };                                   /* Instance.flags, mvFlags */
enum { RED = 0x2030A0 };

GameTracker gameTrackerX;
ObjectAccess objectAccess[32];
char monVersion[] = "fixture";

typedef struct
{
    Instance instance;
    MonsterVars vars;
    MonsterIR known[2];
    MonsterAttributes attributes;
    MonsterSubAttributes sub;
    Object object;
    MATRIX matrix;
    int clip;
    long glow;
} Enemy;

/* who stands around the victim, which is at 100, 200, 300 */
static const struct place { const char *name; int x, y, z, kind, state, reached; } places[] =
{
    { "at its side", 300, 0, 0, VAMPIRE, MONSTER_STATE_COMBAT, 1 },
    { "a human", 0, -1500, 0, HUMAN, MONSTER_STATE_COMBAT, 1 },
    { "at the edge", 0, 2550, 0, VAMPIRE, MONSTER_STATE_IDLE, 1 },
    { "behind the edge", -2700, 0, 0, VAMPIRE, MONSTER_STATE_COMBAT, 0 },
    { "in the corner of a square", 2000, 2000, 0, VAMPIRE, MONSTER_STATE_COMBAT, 0 },
    { "above", 0, 0, 2230, VAMPIRE, MONSTER_STATE_COMBAT, 1 },
    { "too high", 0, 0, 2250, VAMPIRE, MONSTER_STATE_COMBAT, 0 },
    { "too low", 0, 0, -2250, VAMPIRE, MONSTER_STATE_COMBAT, 0 },
    { "a boss", 400, 0, 0, BOSS, MONSTER_STATE_COMBAT, 0 },
    { "a statue", 500, 0, 0, VAMPIRE, MONSTER_STATE_PETRIFIED, 0 },
    { "a corpse", 600, 0, 0, VAMPIRE, MONSTER_STATE_DEAD, 0 },
    { "no enemy", 700, 0, 0, CRATE, MONSTER_STATE_COMBAT, 0 },
    { "in the other realm", 800, 0, 0, VAMPIRE, MONSTER_STATE_COMBAT, 0 },
    { "under the ground", 900, 0, 0, VAMPIRE, MONSTER_STATE_HIDE, 0 },
    { "on its way under the ground", 1000, 0, 0, VAMPIRE, MONSTER_STATE_HIDE, 0 },
    { "not in play", 1100, 0, 0, VAMPIRE, MONSTER_STATE_COMBAT, 0 },
    { "a weak human", 0, 700, 0, HUMAN, MONSTER_STATE_COMBAT, 1 }
};
enum { OTHER_REALM = 12, HIDDEN, DIGS, NO_MATRIX, WEAK, CROWD };

static Instance raziel, blade;
static Enemy victim, crowd[CROWD];
static InstanceList list;
static unsigned long abilities;
static int uncut;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

static uintptr_t ask_raziel(Instance *instance, unsigned long query)
{
    return (query == queryWhatAmI) ? 0x1 : (query == queryRazielAbilities) ? abilities : 0;
}

static uintptr_t ask_blade(Instance *instance, unsigned long query)
{
    return (query == queryWhatAmI) ? 0x20000 : (query == queryReaverStatus);
}

static Enemy *enemy_of(Instance *instance)
{
    CHECK(instance != &raziel);

    return (Enemy *)instance;
}

/* --- what the player sees and hears --- */

static struct { int count, end, speed, lives; long color; Position at; } ring;

FXBlastringEffect *FX_DoBlastRing(Instance *instance, SVector *position, MATRIX *mat, int segment, int radius, int endRadius, int colorChangeRadius,
    int size1, int size2, int vel, int accl, int height1, int height2, int height3, long startColor, long endColor, int pred_offset, int lifeTime,
    int sortInWorld)
{
    ring.count++;
    ring.end = endRadius;
    ring.speed = vel;
    ring.lives = lifeTime;
    ring.color = startColor;
    ring.at = *(Position *)position;
    CHECK((colorChangeRadius > radius) && (colorChangeRadius < endRadius));

    return NULL;
}

static int explosions;

unsigned long SOUND_Play3dSound(Position *position, int sfx, int pitch, int volume, int distance)
{
    CHECK((sfx != 48) || (position == &victim.instance.position));
    explosions += (sfx == 48);

    return 0;
}

void __wrap_MON_PlayAnim(Instance *instance, enum MonsterAnim anim, int mode)
{
    enemy_of(instance)->clip = anim;
}

int __wrap_MON_AnimPlaying(Instance *instance, enum MonsterAnim anim)
{
    return enemy_of(instance)->clip == (int)anim;
}

int __wrap_MON_SetUpKnockBack(Instance *instance, Instance *enemy, evMonsterHitData *data)
{
    CHECK((enemy == &raziel) && (data->sender == &raziel));

    return 1;
}

FXGlowEffect *FX_DoInstanceTwoSegmentGlow(Instance *instance, long segment, long segmentEnd, long *color, long numColors,
    long atuColorCycleRate, long height)
{
    static FXGlowEffect glow;

    enemy_of(instance)->glow = *color;

    return &glow;
}

/* --- the scene --- */

static void put(Enemy *enemy, int x, int y, int z, int kind, int state)
{
    static MonsterCombatAttributes combat = { .hitPoints = 3, .stunTime = STUN, .damageTime = 1000 };
    static MonsterAllegiances allegiances;
    static MonsterSenses senses;

    memset(enemy, 0, sizeof(*enemy));
    enemy->sub = (MonsterSubAttributes){ .combatAttributes = &combat, .allegiances = &allegiances, .senses = &senses, .waterVuln = 2, .fireVuln = 2,
                                         .soundVuln = (kind != HUMAN), .sunVuln = (kind != HUMAN) };
    enemy->attributes = (MonsterAttributes){ .whatAmI = kind, .shatterList = &combat };
    enemy->object = (Object){ .name = "ronin___", .data = &enemy->attributes };
    enemy->vars = (MonsterVars){ .subAttr = &enemy->sub, .pathSlotID = -1, .hitPoints = HEALTH, .freeIRs = enemy->known, .mvFlags = 0x2,
                                 .generalTimer = NOW + STUN };      /* no soul */
    enemy->known[0].next = &enemy->known[1];
    enemy->instance = (Instance){ .object = &enemy->object, .data = &enemy->attributes, .extraData = &enemy->vars, .currentMainState = state,
                                  .position = { 100 + x, 200 + y, 300 + z }, .matrix = &enemy->matrix, .oldMatrix = &enemy->matrix,
                                  .messageFunc = (void *)MonsterMessage, .queryFunc = (void *)MonsterQuery };
    enemy->instance.petrifyValue = (state == MONSTER_STATE_PETRIFIED) ? 4096 : 0;
    enemy->instance.next = list.first;
    list.first = &enemy->instance;
}

static void set_scene(int victim_state)
{
    static ReaverTuneData tune = { .materialInnerGlowColor = RED };
    static Object reaver = { .data = &tune };
    int i;

    list.first = NULL;

    for (i = 0; i < CROWD; i++)
    {
        put(&crowd[i], places[i].x, places[i].y, places[i].z, places[i].kind, places[i].state);
    }

    crowd[OTHER_REALM].object.oflags2 = TWO_REALMS;
    crowd[OTHER_REALM].instance.flags2 = SPECTRAL;
    crowd[HIDDEN].instance.flags = NOT_DRAWN;
    crowd[DIGS].instance.halvePlane.flags = 1;
    crowd[NO_MATRIX].instance.matrix = NULL;
    crowd[WEAK].vars.hitPoints = HIT;
    crowd[WEAK].vars.mvFlags |= CAN_DIE;

    put(&victim, 0, 0, 0, VAMPIRE, victim_state);

    if (victim_state == MONSTER_STATE_STUNNED)
    {
        victim.vars.mvFlags |= 0x110;
        victim.vars.hitPoints = 0;
    }

    objectAccess[SREAVR].object = &reaver;
    blade = (Instance){ .queryFunc = (void *)ask_blade };
    raziel = (Instance){ .LinkChild = &blade, .queryFunc = (void *)ask_raziel, .next = list.first };
    list.first = &raziel;
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.instanceList = &list;
    gameTrackerX.currentMaterialTime = NOW;
    gameTrackerX.timeMult = 4096;
    memset(&ring, 0, sizeof(ring));
    explosions = 0;
}

/* An enemy reads its messages, as its state's function does */
static void answer(Enemy *enemy)
{
    Instance *instance = &enemy->instance;

    switch (instance->currentMainState)
    {
    case MONSTER_STATE_PETRIFIED:
        MON_Petrified(instance);
        break;
    case MONSTER_STATE_GENERALDEATH:
        MON_GeneralDeath(instance);
        break;
    case MONSTER_STATE_DEAD:
        MON_Dead(instance);
        break;
    default:
        MON_DefaultQueueHandler(instance);
    }

    if (enemy->vars.mvFlags & 0x1)
    {
        switch (instance->currentMainState)
        {
        case MONSTER_STATE_STUNNED:
            MON_StunnedEntry(instance);
            break;
        case MONSTER_STATE_PETRIFIED:
            MON_PetrifiedEntry(instance);
            break;
        case MONSTER_STATE_GENERALDEATH:
            MON_GeneralDeathEntry(instance);
            break;
        }

        enemy->vars.mvFlags &= ~0x1;
    }
}

/* Two contacts of one blow in one frame, then the crowd's answer. The crowd's posts, if any, are read too. */
static void strike(int message, int power)
{
    int i, times;

    for (i = 0; i < 2; i++)
    {
        INSTANCE_Post(&victim.instance, message, (message == EXECUTION) ? 0x1000 : SetMonsterHitData(&raziel, NULL, power, 0, 0));
    }

    answer(&victim);

    for (times = 0; times < 2; times++)
    {
        for (i = 0; i < CROWD; i++)
        {
            answer(&crowd[i]);
        }
    }
}

static void check_untouched(const Enemy *enemy, const struct place *place)
{
    CHECK(enemy->instance.currentMainState == place->state);
    CHECK((enemy->vars.hitPoints == HEALTH) && !(enemy->vars.mvFlags & 0x110));
}

static void check_nothing(void)
{
    int i;

    CHECK((ring.count == 0) && (explosions == 0));

    for (i = 0; i < CROWD - 1; i++)
    {
        check_untouched(&crowd[i], &places[i]);
    }
}

/* --- the three blasts --- */

static const struct blast { const char *name; int message, power, before; long color; } blasts[] =
{
    { "Sunlight's blade on a stunned enemy", BLADE, DAMAGE_SUNLIGHT, MONSTER_STATE_STUNNED, 0xFFFFFF },
    { "Sunlight's bolt on a stunned enemy", BOLT, DAMAGE_SUNLIGHT, MONSTER_STATE_STUNNED, 0xFFFFFF },
    { "Stone's blade on a stunned enemy", BLADE, DAMAGE_STONE, MONSTER_STATE_STUNNED, 0xA0A0A0 },
    { "Stone's bolt on a stunned enemy", BOLT, DAMAGE_STONE, MONSTER_STATE_STUNNED, 0xA0A0A0 },
    { "Stone's blade on a statue", BLADE, DAMAGE_STONE, MONSTER_STATE_PETRIFIED, 0xA0A0A0 },
    { "Stone's bolt on a statue", BOLT, DAMAGE_STONE, MONSTER_STATE_PETRIFIED, 0xA0A0A0 },
    { "the amplified blade", BLADE, PLAIN_POWER, MONSTER_STATE_COMBAT, RED },
    { "the amplified bolt", BOLT, PLAIN_POWER, MONSTER_STATE_COMBAT, RED },
    { "the amplified blade on a stunned enemy", BLADE, PLAIN_POWER, MONSTER_STATE_STUNNED, RED },
    { "the amplified bolt on a stunned enemy", BOLT, PLAIN_POWER, MONSTER_STATE_STUNNED, RED },
    { "the amplified blade on a statue", BLADE, PLAIN_POWER, MONSTER_STATE_PETRIFIED, RED },
    { "the amplified bolt on a statue", BOLT, PLAIN_POWER, MONSTER_STATE_PETRIFIED, RED },
    { "the execution", EXECUTION, PLAIN_POWER, MONSTER_STATE_STUNNED, RED },
    { "the execution of a statue", EXECUTION, PLAIN_POWER, MONSTER_STATE_PETRIFIED, RED }
};

static void check_reached(const Enemy *enemy, const struct place *place, const struct blast *blast)
{
    int damage = (blast->power == PLAIN_POWER) ? HIT : 0;
    int start = (enemy == &crowd[WEAK]) ? HIT : HEALTH;

    if ((blast->power == DAMAGE_SUNLIGHT) && (place->kind == HUMAN))
    {
        CHECK((enemy->instance.currentMainState != MONSTER_STATE_STUNNED) && (enemy->vars.hitPoints == start));
        return;
    }

    if (blast->power == DAMAGE_STONE)
    {
        CHECK((enemy->instance.currentMainState == MONSTER_STATE_PETRIFIED) && (enemy->instance.petrifyValue == 4096));
        CHECK((enemy->vars.generalTimer == NOW + STONE) && (enemy->vars.hitPoints == start) && !(enemy->vars.mvFlags & 0x110));
        return;
    }

    if (damage == start)
    {
        /* it falls, and does not explode */
        CHECK((enemy->instance.currentMainState == MONSTER_STATE_GENERALDEATH) && (enemy->vars.causeOfDeath == MONSTER_CAUSEOFDEATH_DAMAGE));
        return;
    }

    CHECK((enemy->instance.currentMainState == MONSTER_STATE_STUNNED) && ((enemy->vars.mvFlags & 0x110) == 0x110));
    CHECK(enemy->vars.hitPoints == start - damage);

    if (blast->power == DAMAGE_SUNLIGHT)
    {
        CHECK((enemy->clip == MONSTER_ANIM_BLIND) && (enemy->vars.stunTimer == NOW + 2 * STUN) && (enemy->glow == 0xFFFFFF));
    }
    else
    {
        CHECK((enemy->clip == (damage ? MONSTER_ANIM_HIT1 : MONSTER_ANIM_STUNNED)) && (enemy->vars.stunTimer == NOW + STUN));
        CHECK((damage == 0) || (enemy->vars.enemy->instance == &raziel));
    }
}

static void check_blasts(void)
{
    char name[128];
    int i, k;

    for (i = 0; i < COUNT(blasts); i++)
    {
        const struct blast *blast = &blasts[i];
        int amplified = (blast->power == PLAIN_POWER);

        scenario = blast->name;
        abilities = amplified ? ABILITY_AMPLIFIED_REAVER : 0;
        set_scene(blast->before);
        strike(blast->message, blast->power);
        CHECK(victim.instance.currentMainState == MONSTER_STATE_GENERALDEATH);
        CHECK((ring.count == 1) && (ring.color == blast->color) && (ring.end == 2560));
        CHECK((ring.speed > 0) && (ring.lives == -1));                          /* the ring ends by itself */
        CHECK(memcmp(&ring.at, &victim.instance.position, sizeof(ring.at)) == 0);
        CHECK(explosions == (amplified && (blast->message != EXECUTION)));      /* Raziel's clip has the execution's */

        for (k = 0; k < CROWD; k++)
        {
            snprintf(name, sizeof(name), "%s: %s", blast->name, places[k].name);
            scenario = name;

            if (places[k].reached)
            {
                check_reached(&crowd[k], &places[k], blast);
            }
            else
            {
                check_untouched(&crowd[k], &places[k]);
            }
        }
    }

    scenario = "Stone's statues wake up";
    abilities = 0;
    set_scene(MONSTER_STATE_STUNNED);
    strike(BLADE, DAMAGE_STONE);
    gameTrackerX.currentMaterialTime = NOW + STONE + 1;
    answer(&crowd[0]);
    CHECK((crowd[0].instance.currentMainState == MONSTER_STATE_IDLE) && (crowd[0].instance.petrifyValue == 0));

    /* the game takes the blade away when Raziel loses the Reaver, and his bolt flies on */
    scenario = "the amplified bolt after the blade is gone";
    abilities = ABILITY_AMPLIFIED_REAVER;
    set_scene(MONSTER_STATE_COMBAT);
    raziel.LinkChild = NULL;
    strike(BOLT, PLAIN_POWER);
    CHECK((ring.count == 1) && (ring.color == RED) && (crowd[0].vars.hitPoints == HEALTH - HIT));

    /* in the spectral realm it reaches those that are there */
    scenario = "the amplified Reaver in the spectral realm";
    abilities = ABILITY_AMPLIFIED_REAVER;
    set_scene(MONSTER_STATE_COMBAT);
    gameTrackerX.gameData.asmData.MorphType = 1;
    crowd[0].object.oflags2 = TWO_REALMS;
    strike(BLADE, PLAIN_POWER);
    gameTrackerX.gameData.asmData.MorphType = 0;
    CHECK(crowd[OTHER_REALM].vars.hitPoints == HEALTH - HIT);
    check_untouched(&crowd[0], &places[0]);
}

/* --- no blast --- */

static void check_others(void)
{
    static const struct { const char *name; int message, power, amplified, before, kind; } rows[] =
    {
        { "a plain hit", BLADE, PLAIN_POWER, 0, MONSTER_STATE_COMBAT, VAMPIRE },
        { "a plain blade on a statue", BLADE, PLAIN_POWER, 0, MONSTER_STATE_PETRIFIED, VAMPIRE },
        { "Sunlight wounds", BLADE, DAMAGE_SUNLIGHT, 0, MONSTER_STATE_COMBAT, VAMPIRE },
        { "Stone petrifies", BLADE, DAMAGE_STONE, 0, MONSTER_STATE_COMBAT, VAMPIRE },
        { "Fire", BLADE, DAMAGE_FIRE, 0, MONSTER_STATE_STUNNED, VAMPIRE },
        { "Water", BLADE, DAMAGE_WATER, 0, MONSTER_STATE_STUNNED, VAMPIRE },
        { "Spirit", BLADE, DAMAGE_SPIRIT, 0, MONSTER_STATE_STUNNED, VAMPIRE },
        { "Sound", BLADE, DAMAGE_SOUND, 0, MONSTER_STATE_STUNNED, VAMPIRE },
        { "the amplified Reaver on a boss", BLADE, PLAIN_POWER, 1, MONSTER_STATE_COMBAT, BOSS },
        { "the execution of a boss", EXECUTION, 0, 1, MONSTER_STATE_STUNNED, BOSS },
        { "the execution by a plain blade", EXECUTION, 0, 0, MONSTER_STATE_STUNNED, VAMPIRE },
        { "a statue's by a plain blade", EXECUTION, 0, 0, MONSTER_STATE_PETRIFIED, VAMPIRE }
    };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        scenario = rows[i].name;
        abilities = rows[i].amplified ? ABILITY_AMPLIFIED_REAVER : 0;
        set_scene(rows[i].before);
        victim.attributes.whatAmI = rows[i].kind;
        strike(rows[i].message, rows[i].power);
        check_nothing();
    }
}

static void check_release(void)
{
    static const int states[] = { MONSTER_STATE_COMBAT, MONSTER_STATE_STUNNED, MONSTER_STATE_PETRIFIED };
    static const struct { int message, power; } blows[] = { { BLADE, PLAIN_POWER }, { BLADE, DAMAGE_FIRE }, { BLADE, DAMAGE_STONE }, { EXECUTION } };
    int i;

    abilities = ABILITY_AMPLIFIED_REAVER;       /* a save that had it */

    for (i = 0; i < COUNT(states) * COUNT(blows); i++)
    {
        scenario = "without -uncut";
        set_scene(states[i / COUNT(blows)]);
        strike(blows[i % COUNT(blows)].message, blows[i % COUNT(blows)].power);
        check_nothing();
    }
}

int main(void)
{
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    check_release();
    uncut = 1;
    check_blasts();
    check_others();
    puts("PASS reaver blast");

    return 0;
}
