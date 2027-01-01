/* One hit of each Reaver on each kind of enemy, by the blade and by the bolt (REAVER.c). Also the last blow of
 * the execution, and the Sound and Sunlight Glyphs. The enemies near a kill are in uncut/game/reaver_blast.c.
 *
 * The enemy's answer is the game's (MONMSG.c, MONSTER.c, MONLIB.c). The tables without -uncut come from the
 * original executable of the release. Those with -uncut come from the April 14, 1999 prototype's, with what
 * -uncut changes on purpose. */
#include "../common/check.h"
#include "uncut_reaver.h"
#include "Game/COLLIDE.h"
#include "Game/FX.h"
#include "Game/G2/ANMG2ILF.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/OBTABLE.h"
#include "Game/PHYSOBS.h"
#include "Game/REAVER.h"
#include "Game/SAVEINFO.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/MONSTER/MONSENSE.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/MONSTER/MONTABLE.h"
#include "Game/MEMPACK.h"
#include "Game/PHYSICS.h"
#include "Game/PLAN/ENMYPLAN.h"
#include "Overlays/aluka/aluka.h"

#include <string.h>

enum { NOW = 100000, HIT_POINTS = 0x5000 };
enum weapon { BLADE, BOLT, EXECUTION, GLYPH, SUNLIGHT };
enum enemy { VAMPIRE, ALUKA, HUMAN, BOSS, ENEMIES };
enum before { FRESH, STUNNED, PETRIFIED, STATES };

GameTracker gameTrackerX;
FXTracker *gFXT;
unsigned long debugRazielFlags2;
ObjectAccess objectAccess[32];      /* no soul: spirit_glyph.c has it */

static Instance raziel, reaver, bolt, victim;
static MonsterVars mv;
static MonsterAttributes attributes;
static int uncut;
static unsigned long abilities;
static int imbued;                  /* the element that the hit gave to the Reaver */

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if (query == queryRazielAbilities)
    {
        CHECK(instance == &raziel);

        return abilities;
    }

    if (query != queryWhatAmI)
    {
        return (instance == &reaver) && (query == queryReaverStatus);
    }

    return (instance == &raziel) ? 1 : (instance == &bolt) ? 0x20 : (instance == &reaver) ? 0x20000 : (unsigned long)attributes.whatAmI;
}

/* the hit on its way: Raziel sends the blade's to the enemy that it names (StateHandlerAttack2) */
static struct { unsigned long id; evMonsterHitData hit; int count, effect; } posted;
static int revivals;                /* messages that bring the soul back to its body */

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if (message == 0x100000D)
    {
        revivals++;
        return;
    }

    if (message == 0x1000011)
    {
        return;                     /* the enemy notices Raziel */
    }

    if (message == 0x400000)
    {
        CHECK(instance == &victim);
        posted.effect = ((evFXHitData *)data)->type;
        return;
    }

    CHECK(((message == 0x100001F) && (instance == &raziel)) || ((message == 0x1000021) && (instance == &victim)));
    posted.id = message;
    posted.hit = *(evMonsterHitData *)data;
    posted.count++;
}

int port_uncut_turel_reaver(Instance *instance)
{
    (void)instance;

    return 0;
}

int port_uncut_is_possessed(Instance *instance)
{
    (void)instance;

    return 0;
}

Level *STREAM_GetLevelWithID(long id)
{
    static Level level = { .waterZLevel = -32767 };

    (void)id;

    return &level;
}

void COLLIDE_SegmentCollisionOff(Instance *instance, int segment)
{
    (void)instance;
    (void)segment;
}

void CollidePhysicalObject(Instance *instance, GameTracker *tracker)
{
    CHECK((instance == &bolt) && (tracker == &gameTrackerX));
}

MonsterIR *MONSENSE_SetEnemy(Instance *instance, Instance *enemy)
{
    CHECK((instance == &victim) && (enemy == &raziel));

    return NULL;
}

static void show_blast(Instance *instance, evFXHitData *data)
{
    CHECK((instance == &victim) && (data->type == 0x200));
}

void *MONTABLE_GetDamageEffectFunc(Instance *instance)
{
    CHECK(instance == &victim);

    return (void *)show_blast;
}

/* the clips, and the end of one */
static enum MonsterAnim clip;
static int clip_mode;

void __wrap_MON_PlayAnim(Instance *instance, enum MonsterAnim anim, int mode)
{
    CHECK(instance == &victim);
    clip = anim;
    clip_mode = mode;
}

int __wrap_MON_AnimPlaying(Instance *instance, enum MonsterAnim anim)
{
    CHECK(instance == &victim);

    return clip == anim;
}

int __wrap_MON_SetUpKnockBack(Instance *instance, Instance *enemy, evMonsterHitData *data)
{
    CHECK((instance == &victim) && (enemy == &raziel) && (data == &posted.hit));

    return 1;
}

FXGlowEffect *FX_DoInstanceTwoSegmentGlow(Instance *instance, long segment, long segmentEnd, long *color, long numColors,
    long atuColorCycleRate, long height)
{
    static FXGlowEffect glow;

    (void)segment;
    (void)segmentEnd;
    (void)color;
    (void)numColors;
    (void)atuColorCycleRate;
    (void)height;
    CHECK(instance == &victim);

    return &glow;
}

/* what the Aluka's own code passes on */
static unsigned long passed;

void __wrap_MonsterMessage(Instance *instance, unsigned long message, unsigned long data)
{
    CHECK((instance == &victim) && (data == (unsigned long)&posted.hit));
    passed = message;
}

static struct { int sfx, at, pitch, volume; } sounds[16];
static int sound_count;

unsigned long SOUND_Play3dSound(Position *position, int sfx, int pitch, int volume, int distance)
{
    (void)distance;
    CHECK((position == &victim.position) && (sound_count < COUNT(sounds)));
    sounds[sound_count].sfx = sfx;
    sounds[sound_count].at = gameTrackerX.currentMaterialTime - NOW;
    sounds[sound_count].pitch = pitch;
    sounds[sound_count++].volume = volume;

    return (sound_count << 16) | sfx;                   /* as createSfxHandle */
}

/* the volume of the last change of each tone of the Sound Glyph, and their changes */
static int tone_volume[2], tone_changes;

unsigned long SOUND_Update3dSound(Position *position, unsigned long handle, int pitch, int volume, int distance)
{
    int right = (handle & 0xFFFF) == 20;

    CHECK((position == &victim.position) && (distance == 3500) && (right || ((handle & 0xFFFF) == 19)));
    CHECK((pitch == (right ? 1030 : 1000)) && (volume < tone_volume[right]));
    tone_volume[right] = volume;
    tone_changes++;

    return (volume != 0) ? handle : 0;
}

/* the ring of a kill that reaches the enemies near. Nobody is near here */
static int rings;

FXBlastringEffect *FX_DoBlastRing(Instance *instance, SVector *position, MATRIX *mat, int segment, int radius, int endRadius, int colorChangeRadius,
    int size1, int size2, int vel, int accl, int height1, int height2, int height3, long startColor, long endColor, int pred_offset, int lifeTime,
    int sortInWorld)
{
    CHECK((void *)position == &victim.position);
    rings++;

    return NULL;
}

/* --- one hit --- */

static void set_enemy(enum enemy who, enum before before)
{
    static MonsterSubAttributes sub;
    static MonsterCombatAttributes combat = { .hitPoints = 3, .stunTime = 5000, .damageTime = 1000 };
    static MonsterIR enemy;
    static Object object;

    enemy = (MonsterIR){ .instance = &raziel };
    object = (Object){ .name = "ronin___" };
    sub = (MonsterSubAttributes){ .combatAttributes = &combat, .fireVuln = 2, .sunVuln = (who == HUMAN) ? 0 : 2,
        .soundVuln = (who == VAMPIRE) || (who == ALUKA), .waterVuln = (who == ALUKA) ? 0 : (who == HUMAN) ? 2 : 3 };
    attributes = (MonsterAttributes){ .whatAmI = (who == HUMAN) ? 0x8 : (who == BOSS) ? 0x10002 : 0x2, .shatterList = &sub };
    mv = (MonsterVars){ .subAttr = &sub, .enemy = &enemy, .soulJuice = 0x1000, .pathSlotID = -1, .hitPoints = HIT_POINTS,
        .messageData = &posted.hit };                   /* an earlier hit */
    mv.mvFlags = 0x2;                                   /* on the ground */
    victim = (Instance){ .object = &object, .data = &attributes, .extraData = &mv, .currentMainState = MONSTER_STATE_COMBAT };
    gameTrackerX.currentMaterialTime = NOW;
    sound_count = 0;

    if (before == STUNNED)
    {
        victim.currentMainState = MONSTER_STATE_STUNNED;
        mv.mvFlags |= 0x110;
        mv.hitPoints = 0;
    }
    else if (before == PETRIFIED)
    {
        victim.currentMainState = MONSTER_STATE_PETRIFIED;
        victim.petrifyValue = 4096;
        mv.mvFlags |= 0x80;
        mv.generalTimer = NOW + 5000;
    }
}

/* The Reaver's sphere touches the enemy's body */
static void strike(int number, enum weapon weapon)
{
    static HSphere blade_sphere = { .id = 9 }, body_sphere = { .id = 8 };
    static ReaverData blade;
    static PhysObData thrown;
    static CollideInfo collide;
    static MATRIX matrix[2], old_matrix[2];

    memset(&posted, 0, sizeof(posted));
    collide = (CollideInfo){ .type0 = 1, .type1 = 1, .prim0 = &blade_sphere, .prim1 = &body_sphere, .inst1 = &victim };
    blade.CurrentReaver = number;
    *(int *)((char *)&thrown + 4) = number + 2;         /* as CollideReaverProjectile reads it */
    reaver = (Instance){ .extraData = &blade, .collideInfo = &collide, .LinkParent = &raziel, .matrix = matrix, .oldMatrix = old_matrix };
    bolt = (Instance){ .extraData = &thrown, .collideInfo = &collide, .matrix = matrix, .oldMatrix = old_matrix };

    if (weapon == BLADE)
    {
        SoulReaverCollide(&reaver, &gameTrackerX);
        CHECK((posted.count == 1) && (posted.id == 0x100001F) && (posted.hit.lastHit == &victim));
    }
    else
    {
        CollideReaverProjectile(&bolt, &gameTrackerX);
        CHECK((posted.count == 0) || (posted.id == 0x1000021));
    }

    CHECK(posted.effect == posted.hit.power);           /* blood, or the burns of Fire and Water */
}

void razReaverImbue(int reaverType)
{
    imbued = reaverType;
}

/* The blade and the bolt touch an object that is not alive */
static void check_bell(void)
{
    enum { BELL_ABILITY = REAVER_BIT(REAVER_SOUND) };
    static const struct { const char *name, *object; int uncut; unsigned long abilities; int gets, before, out; } row[] =
    {
        { "a bell", "bellsc__", 1, BELL_ABILITY, REAVER_SOUND }, { "a bell without the ability", "bellsc__", 1, 0, 0 },
        { "the Sound Reaver on a bell", "bellsc__", 1, BELL_ABILITY, 0, REAVER_SOUND }, { "a bolt that comes after a wound", "bellsc__", 1, BELL_ABILITY, 0, 0, 1 },
        { "a bell without -uncut", "bellsc__", 0, BELL_ABILITY, 0 }, { "another object", "brazier_", 1, BELL_ABILITY, 0 }
    };
    static MATRIX matrix;
    int i, is_bolt;

    gameTrackerX.gameData.asmData.MorphTime = 1000;

    for (i = 0; i < COUNT(row) * 2; i++)
    {
        static HSphere sphere = { .id = 9 };
        ReaverData blade = { .CurrentReaver = 2 };
        PhysObData thrown = { 0 };
        Object object = { .name = (char *)row[i / 2].object };
        Instance target = { .object = &object };
        CollideInfo collide = { .type0 = 1, .type1 = 5, .prim0 = &sphere, .inst1 = &target };

        is_bolt = i & 1;
        scenario = row[i / 2].name;
        uncut = row[i / 2].uncut;
        abilities = row[i / 2].abilities;
        imbued = 0;
        debugRazielFlags2 = REAVER_BIT(row[i / 2].before);
        raziel.LinkChild = row[i / 2].out ? NULL : &reaver;
        *(int *)((char *)&thrown + 4) = 4;
        reaver = (Instance){ .extraData = &blade, .collideInfo = &collide, .LinkParent = &raziel, .matrix = &matrix };
        bolt = (Instance){ .extraData = &thrown, .collideInfo = &collide };
        (is_bolt ? CollideReaverProjectile : SoulReaverCollide)(is_bolt ? &bolt : &reaver, &gameTrackerX);
        CHECK((imbued == row[i / 2].gets) && (target.flags == 0x4));
    }
}

/* The game makes a plain hit of each bolt on an Aluka that swims. The amplified one still kills. */
static void check_swimming_aluka(void)
{
    static int extra, tune;
    int i;

    scenario = "a swimming Aluka";

    for (i = 0; i < 2; i++)
    {
        abilities = i ? ABILITY_AMPLIFIED_REAVER : 0;
        set_enemy(ALUKA, FRESH);
        attributes.tunData = &tune;
        mv.extraVars = &extra;
        mv.mvFlags |= 0x400;
        strike(3, BOLT);
        ALUKA_Message(&victim, posted.id, (unsigned long)&posted.hit);
        CHECK(passed == (i ? 0x1000021 : 0x1000000));
        CHECK(posted.hit.power == (i ? 0x40 : 0x4000));
    }
}

/* its clips have no controllers here */
G2Bool G2Anim_IsControllerActive(G2Anim *anim, int segment, int type)
{
    (void)anim;
    (void)segment;
    (void)type;

    return G2FALSE;
}

/* open water, and nothing on the way. Where it swims is not checked */
void COLLIDE_PointAndWorld(PCollideInfo *info, Level *level)
{
    (void)level;
    info->type = 0;
}

MATRIX *port_RotMatrixX(long angle, MATRIX *matrix)
{
    (void)angle;

    return matrix;
}

MATRIX *port_RotMatrixZ(long angle, MATRIX *matrix)
{
    (void)angle;

    return matrix;
}

static int swim_clip;

void __wrap_MON_PlayAnimFromList(Instance *instance, char *list, int anim, int mode)
{
    CHECK((instance == &victim) && (list == attributes.auxAnimList) && (mode == ((anim == ALUKA_ANIM_SWIMAGONY) ? 2 : 1)));
    swim_clip = anim;
}

static void deliver(unsigned long id, intptr_t data)
{
    if (victim.currentMainState == MONSTER_STATE_PETRIFIED)
    {
        EnMessageQueueData(&mv.messageQueue, id, data);
        MON_Petrified(&victim);
    }
    else
    {
        Message message = { .ID = id, .Data = data };

        MON_DefaultMessageHandler(&victim, &message);
    }
}

/* What the hit did, as a letter: h hurt, s stunned, p petrified, '.' nothing, ' ' no hit at all. A capital is a death: D as from
 * a plain blow, F fire, U sunlight, W water, N sound, G gives its soul, T stone. */
static char hit(int number, enum weapon weapon, enum enemy who, enum before before)
{
    static const char deaths[] = "?FUWNGTD";            /* causeOfDeath */

    set_enemy(who, before);

    if (weapon == EXECUTION)
    {
        deliver((number == 6) ? 0x100000C : 0x1000023, (number == 6) ? 0x20 : 0x1000);
    }
    else if ((weapon == GLYPH) || (weapon == SUNLIGHT))
    {
        deliver((weapon == GLYPH) ? 0x80003 : 0x80006, 0);
    }
    else
    {
        strike(number, weapon);

        if (posted.count == 0)
        {
            return ' ';
        }

        if (who == BOSS)
        {
            posted.hit.power = 4096;                    /* as the message functions of the bosses do */
        }

        deliver(posted.id, (intptr_t)&posted.hit);
    }

    if (!(mv.mvFlags & 0x1))
    {
        CHECK(mv.hitPoints == ((before == STUNNED) ? 0 : HIT_POINTS));

        return '.';
    }

    switch (victim.currentMainState)
    {
    case MONSTER_STATE_HIT:
        CHECK(mv.hitPoints == HIT_POINTS - 0x3000);
        return 'h';
    case MONSTER_STATE_STUNNED:
        CHECK(mv.hitPoints == (((weapon == SUNLIGHT) && (before == FRESH)) ? HIT_POINTS : 0));
        MON_StunnedEntry(&victim);

        if (weapon == SUNLIGHT)
        {
            CHECK((before != FRESH) || ((clip == MONSTER_ANIM_BLIND) && (clip_mode == 2)));
            CHECK(mv.stunTimer == NOW + 2 * 5000);
            return 's';
        }

        CHECK((weapon == GLYPH) || (clip == MONSTER_ANIM_HIT1));
        return 's';
    case MONSTER_STATE_PETRIFIED:
        MON_PetrifiedEntry(&victim);
        CHECK((mv.generalTimer == NOW + 7000) && (victim.petrifyValue == 4096));
        return 'p';
    }

    CHECK(victim.currentMainState == MONSTER_STATE_GENERALDEATH);
    MON_GeneralDeathEntry(&victim);
    CHECK(mv.causeOfDeath < COUNT(deaths) - 1);
    CHECK(port_uncut_water_kill(&victim) == (mv.causeOfDeath == MONSTER_CAUSEOFDEATH_WATER));
    CHECK((mv.causeOfDeath != MONSTER_CAUSEOFDEATH_SOUND) || ((clip == MONSTER_ANIM_DEAF) && (clip_mode == 2)));

    return deaths[mv.causeOfDeath];
}

/* fresh, stunned and petrified, for each enemy: vampire, Aluka, human, boss */
struct row
{
    int reaver;
    const char *blade, *bolt, *execution;
};

static void check_weapon(int number, enum weapon weapon, const char *expected)
{
    char result[ENEMIES * (STATES + 1) + 1];
    int who, before, n = 0;

    /* a boss answers the execution with its own code */
    for (who = 0; who < ((weapon == EXECUTION) ? BOSS : ENEMIES); who++)
    {
        for (before = 0; before < STATES; before++)
        {
            result[n++] = hit(number, weapon, who, before);
        }

        result[n++] = '|';
    }

    result[n - 1] = 0;

    if (strcmp(result, expected) != 0)
    {
        fprintf(stderr, "%s, Reaver %d, weapon %d: %s, not %s\n", scenario, number, weapon, result, expected);
    }

    CHECK(strcmp(result, expected) == 0);
}

static void check_hits(const struct row *rows, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        check_weapon(rows[i].reaver, BLADE, rows[i].blade);
        check_weapon(rows[i].reaver, BOLT, rows[i].bolt);

        if (rows[i].execution != NULL)
        {
            check_weapon(rows[i].reaver, EXECUTION, rows[i].execution);
        }
    }
}

#define NO_BOLT "   |   |   |   "

/* Without -uncut Raziel has only the Spectral, the Material and the Fire Reaver. */
static const struct row release[] =
{
    { 1, "hsT|hsT|hsT|hsT", "hs.|hs.|hs.|hs.", "TTT|TTT|TTT" }, { 2, "hsT|hsT|hsT|hsT", "hs.|hs.|hs.|hs.", "TTT|TTT|TTT" },
    { 6, "ssT|ssT|ssT|hsT", "ss.|ss.|ss.|hs.", "FF.|FF.|FF." },
    { 3, "hsT|hsT|hsT|hsT", NO_BOLT, NULL }, { 4, "hsT|hsT|hsT|hsT", NO_BOLT, NULL }, { 5, "hsT|hsT|hsT|hsT", NO_BOLT, NULL },
    { 7, "hsT|hsT|hsT|hsT", NO_BOLT, NULL }, { 8, "hsT|hsT|hsT|hsT", NO_BOLT, NULL }
};

/* April's, but Stone lasts 7 seconds and any blade shatters stone, as in the release. A bolt shatters it only with an element. */
static const struct row elements[] =
{
    { 1, "hsT|hsT|hsT|hsT", "hs.|hs.|hs.|hs." }, { 2, "hsT|hsT|hsT|hsT", "hs.|hs.|hs.|hs." }, { 3, "hUT|hUT|hUT|hsT", "hUT|hUT|hUT|hs." },
    { 4, "hWT|..T|hWT|hsT", "hWT|..T|hWT|hs." }, { 5, "pTT|pTT|pTT|hsT", "pTT|pTT|pTT|hs." },
    { 6, "FFT|FFT|FFT|hsT", "FFT|FFT|FFT|hs." }, { 7, "GGT|GGT|GGT|hsT", "GGT|GGT|GGT|hs." },
    { 8, "NNT|NNT|..T|hsT", "NNT|NNT|..T|hs." }
};

/* Each hit kills, but not a boss. The plain blade, the only one in play, shatters its victim */
static const struct row amplified[] =
{
    { 1, "TTT|TTT|TTT|hsT", "TTT|TTT|TTT|hs." }, { 2, "TTT|TTT|TTT|hsT", "TTT|TTT|TTT|hs." },
    { 3, "UUT|UUT|UUT|hsT", "UUT|UUT|UUT|hs." }, { 4, "WWT|WWT|WWT|hsT", "WWT|WWT|WWT|hs." },
    { 5, "TTT|TTT|TTT|hsT", "TTT|TTT|TTT|hs." }, { 6, "FFT|FFT|FFT|hsT", "FFT|FFT|FFT|hs." },
    { 7, "GGT|GGT|GGT|hsT", "GGT|GGT|GGT|hs." }, { 8, "NNT|NNT|DDT|hsT", "NNT|NNT|DDT|hs." }
};

/* --- the whole death: its clips, its sounds and its end --- */

static int splinters;

void _FX_BuildSplinters(Instance *instance, SVECTOR *center, SVECTOR *vel, SVECTOR *accel, FXSplinter *splintDef, FXTracker *fxTracker,
    void (*fxSetup)(), void (*fxProcess)(), short shardFlags)
{
    (void)center;
    (void)vel;
    (void)accel;
    (void)splintDef;
    (void)fxTracker;
    (void)fxSetup;
    (void)fxProcess;
    (void)shardFlags;
    CHECK(instance == &victim);
    splinters++;
}

void SAVE_MarkDeadDead(Instance *instance)
{
    CHECK(instance == &victim);
}

void G2Anim_SetNoLooping(G2Anim *anim)
{
    CHECK(anim == &victim.anim);
}

static int ended;

void SndEndLoop(unsigned long handle)
{
    int sfx = handle & 0xFFFF;

    /* the game ends an old handle without effect */
    ended += (sfx == 19) || (sfx == 20) || (sfx == 35);
}

/* The scream that a burning enemy of this type has, 5 frames after the start, and its flames */
static struct
{
    unsigned char head[4];
    ObjectPeriodicSound flames;
    unsigned short flames_sfx[1];
    ObjectPeriodicSound scream;
    unsigned short scream_sfx[1];
} __attribute__((packed)) object_sounds;

enum { SCREAM = 700, FLAMES = 46, SHATTER = 0x30, STEAM = 35, SOUND_GLYPH = 19, STONE_GLYPH = 50 };

enum { SOUL_ID = 77 };
static Instance soul;
static MonsterVars soul_vars;

Instance *INSTANCE_Find(long id)
{
    return (id == SOUL_ID) ? &soul : NULL;
}

static int no_place;                /* the game has no place for the object of its soul */

/* The enemy has the sounds and the model of its object, and the soul `id`, or 0 */
static void prepare(int id)
{
    static Model model;
    static Model *models[1] = { &model };

    victim.object->modelList = models;
    victim.object->soundData = (unsigned char *)&object_sounds;
    victim.object->oflags2 = 0x4;
    soul_vars = (MonsterVars){ .soulID = 1 };
    soul = (Instance){ .extraData = &soul_vars };
    mv.soulID = id;
}

/* 30 frames in a second after the strike, until the enemy is gone or `until` ms */
static void live(int from, int until)
{
    int time;

    for (time = from; (time <= until) && !(victim.flags & 0x20); time += 33)
    {
        gameTrackerX.currentMaterialTime = NOW + time;

        if (time >= 800)
        {
            victim.flags2 |= 0x2;                       /* the loop point of a looped clip */
        }

        if (clip_mode == 1)
        {
            victim.flags2 |= 0x10;                      /* one that plays once is over */
        }

        if (victim.currentMainState == MONSTER_STATE_GENERALDEATH)
        {
            MON_GeneralDeath(&victim);
        }
        else if (victim.currentMainState == MONSTER_STATE_DEAD)
        {
            if (mv.mvFlags & 0x1)
            {
                mv.mvFlags &= ~0x1;
                mv.soulJuice = ((mv.soulID != 0) || no_place) ? mv.soulJuice : 0;
                MON_DeadEntry(&victim);
            }

            MON_Dead(&victim);
        }
    }
}

static void check_sounds(int number, int amplify, const char *name, int first, int scream, int last, int last_at)
{
    int n = 0, i;

    scenario = name;
    abilities = amplify ? ABILITY_AMPLIFIED_REAVER : 0;
    hit(number, (number == 0) ? GLYPH : BLADE, VAMPIRE, ((number == 3) || (number == 4)) ? STUNNED : FRESH);
    prepare(0);
    mv.mvFlags &= ~0x1;
    mv.effectTimer = (number == 0) ? 0x10014 : 0x12345; /* an old time. The first one looks as a tone that sounds */
    ended = tone_changes = 0;
    tone_volume[0] = tone_volume[1] = 120;
    live(0, 2000);

    if (first != 0)
    {
        CHECK((sounds[n].sfx == first) && (sounds[n].at == 0) && (sounds[n].volume == ((first == STEAM) ? 80 : 120)));
        CHECK(sounds[n].pitch == ((first == STEAM) ? 600 : (first == SOUND_GLYPH) ? 1000 : 0));
        n++;
    }

    if (first == SOUND_GLYPH)
    {
        /* the blast of the glyph has two tones. They fade for the second that he holds his ears */
        CHECK((sounds[n].sfx == 20) && (sounds[n].at == 0) && (sounds[n].volume == 120) && (sounds[n].pitch == 1030));
        CHECK((tone_changes >= 2 * 29) && (tone_volume[0] == 0) && (tone_volume[1] == 0) && (ended == 2));
        n++;
    }

    if (scream)
    {
        CHECK((sounds[n].sfx == SCREAM) && (sounds[n].at >= 5 * 1000 / 30) && (sounds[n].at < 5 * 1000 / 30 + 33));
        n++;
    }

    if (last != 0)
    {
        CHECK((sounds[n].sfx == last) && (sounds[n].at >= last_at) && (sounds[n].at <= last_at + 66) && (splinters == 1));
        n++;
    }

    CHECK(sound_count == n);

    /* a sound that loops ends with the enemy */
    ended = 0;
    MON_CleanUp(&victim);
    CHECK(ended == (first == STEAM));

    /* the flames and the scream of a burning enemy come from its object */
    CHECK(((mv.mvFlags & 0x400000) != 0) == ((number == 3) || (number == 6)));

    for (i = 1; i < sound_count; i++)
    {
        CHECK(sounds[i].sfx != sounds[i - 1].sfx);
    }

    splinters = 0;
}

/* The enemy goes away while the tones fade */
static void check_tones_end(void)
{
    scenario = "the enemy goes while the tones fade";
    abilities = 0;
    hit(8, BLADE, VAMPIRE, FRESH);
    mv.mvFlags &= ~0x1;
    tone_volume[0] = tone_volume[1] = 120;
    live(0, 500);
    CHECK((sound_count == 2) && (tone_volume[0] > 0) && (tone_volume[0] < 120));
    ended = 0;
    MON_CleanUp(&victim);
    CHECK((ended == 2) && (mv.effect == NULL) && (mv.effectTimer == 0));
}

/* --- the return of an enemy --- */

static int returns;

void MONAPI_AddToGenerator(Instance *instance)
{
    CHECK(instance == &victim);
    returns++;
}

void SAVE_DeleteInstance(Instance *instance)
{
    CHECK(instance == &victim);
}

/* An enemy who comes back gets one entry in the game's list for each death. The list has 9. */
static void check_one_return(void)
{
    static const struct { const char *name; int number; enum weapon weapon; enum before before; int soul, modes; } row[] =
    {
        { "stone that shatters", 2, BLADE, PETRIFIED, SOUL_ID, 3 }, { "stone that shatters, with no place for the soul", 2, BLADE, PETRIFIED, 0, 3 },
        { "a death by Sound", 8, BLADE, FRESH, SOUL_ID, 2 }, { "a death by Sound, with no place for the soul", 8, BLADE, FRESH, 0, 2 },
        { "a death by Fire, with no place for the soul", 6, BLADE, FRESH, 0, 2 }, { "a death by Spirit, with no place for the soul", 7, BLADE, FRESH, 0, 2 }
    };
    const int shards = splinters;
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        if (!((row[i].modes >> uncut) & 1))
        {
            continue;
        }

        scenario = row[i].name;
        abilities = 0;
        hit(row[i].number, row[i].weapon, VAMPIRE, row[i].before);
        prepare(row[i].soul);
        mv.mvFlags = (mv.mvFlags & ~0x1) | 0x1000000;       /* INI_COMES_BACK */
        mv.regenTime = 20;
        no_place = (row[i].soul == 0);
        tone_volume[0] = tone_volume[1] = 120;
        returns = 0;
        live(0, 10000);
        CHECK((victim.flags & 0x20) && (returns == 1));
    }

    no_place = 0;
    splinters = shards;
}

/* --- a death by water, on dry land --- */

/* no face of water over the body */
void PHYSICS_CheckLineInWorld(Instance *instance, PCollideInfo *info)
{
    (void)info;
    CHECK(instance == &victim);
}

static unsigned long burnt[4];

char *MEMPACK_Malloc(unsigned long size, unsigned char type)
{
    (void)type;
    CHECK(size == 0);

    return (char *)burnt;
}

void MEMPACK_Free(char *address)
{
    CHECK(address == (char *)burnt);
}

static void check_water_death(void)
{
    MonsterSubAttributes *ages[1];
    MonsterSaveInfo save;

    scenario = "the Water Reaver's victim stays dead on dry land";
    abilities = 0;
    revivals = ended = 0;
    hit(4, BLADE, VAMPIRE, STUNNED);
    prepare(SOUL_ID);
    live(0, 2970);
    CHECK(victim.currentMainState == MONSTER_STATE_GENERALDEATH);
    live(3003, 11900);
    CHECK((victim.currentMainState == MONSTER_STATE_DEAD) && (revivals == 0) && (mv.soulID == SOUL_ID));
    CHECK((sound_count == 2) && (sounds[0].sfx == STEAM) && (sounds[1].sfx == SCREAM) && (ended == 0));
    CHECK((sounds[1].at >= 5 * 1000 / 30) && (sounds[1].at < 5 * 1000 / 30 + 33));
    live(11933, 12100);
    CHECK((ended == 1) && (mv.effect == NULL));

    scenario = "it stays dead after a load";
    MON_SetUpSaveInfo(&victim, &save);
    ages[0] = mv.subAttr;
    set_enemy(VAMPIRE, FRESH);
    attributes.subAttributesList = ages;
    MON_GetSaveInfo(&victim, &save);
    prepare(SOUL_ID);
    live(0, 1000);
    CHECK((victim.currentMainState == MONSTER_STATE_DEAD) && (revivals == 0) && (sound_count == 0));

    scenario = "its soul comes back, and the steam ends";
    hit(4, BLADE, VAMPIRE, STUNNED);
    prepare(SOUL_ID);
    live(0, 5000);
    ended = 0;
    EnMessageQueueData(&mv.messageQueue, 0x100000D, 0);
    MON_Dead(&victim);
    CHECK((ended == 1) && (mv.effect == NULL) && (mv.causeOfDeath == 0) && !port_uncut_water_kill(&victim));

    /* the release's own rule, also for an enemy that the Water Reaver only wounded */
    scenario = "a death in water, and the body leaves the water";
    hit(4, BLADE, VAMPIRE, FRESH);
    CHECK(mv.causeOfDeath == 0);
    sound_count = 0;
    mv.damageType = 0x10;
    MON_SwitchState(&victim, MONSTER_STATE_GENERALDEATH);
    MON_GeneralDeathEntry(&victim);
    prepare(SOUL_ID);
    live(0, 5000);
    CHECK((revivals == 1) && (mv.causeOfDeath == MONSTER_CAUSEOFDEATH_DAMAGE));
    CHECK((sound_count == 1) && (sounds[0].sfx == STEAM));                      /* and no scream */
}

/* the sounds of an enemy's object that the execution plays: its cry */
static int cries;

void SOUND_ProcessInstanceSounds(unsigned char *sfxFileData, SoundInstance *soundInstTbl, Position *position, int livesInOnePlace,
    int inSpectral, int hidden, int burning, long *triggerFlags)
{
    CHECK((sfxFileData == (unsigned char *)&object_sounds) && (position == &victim.position) && (triggerFlags == &victim.flags2));
    cries++;
}

/* The victim of the amplified Reaver explodes as that of the release's execution. It goes at once, with its
 * cry, and leaves no body. */
static void check_explosion(void)
{
    static const struct { const char *name; enum weapon weapon; enum enemy who; enum before before; } rows[] =
    {
        { "the amplified blade", BLADE, VAMPIRE, FRESH }, { "the amplified bolt", BOLT, VAMPIRE, FRESH },
        { "the amplified blade on a stunned human", BLADE, HUMAN, STUNNED },
        { "the amplified blade on a statue", BLADE, VAMPIRE, PETRIFIED },
        { "the amplified bolt on a statue", BOLT, HUMAN, PETRIFIED }
    };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        scenario = rows[i].name;
        cries = splinters = rings = 0;
        CHECK(hit(2, rows[i].weapon, rows[i].who, rows[i].before) == 'T');
        prepare(0);
        mv.mvFlags &= ~0x1;
        live(0, 200);
        CHECK((victim.flags & 0x20) && (splinters == 1) && (cries == 2) && (rings == 1));       /* the game asks two times for the cry */
        CHECK((sound_count == 1) && (sounds[0].sfx == SHATTER) && (sounds[0].at == 0) && (sounds[0].pitch == 0) && (sounds[0].volume == 125));
    }

    scenario = "the amplified Reaver on an enemy that has no splinters";
    rings = 0;
    set_enemy(VAMPIRE, FRESH);
    attributes.shatterList = NULL;
    mv.messageData = NULL;                              /* the fall reads this hit (MON_SetUpKnockBack) */
    strike(2, BLADE);
    deliver(posted.id, (intptr_t)&posted.hit);
    MON_GeneralDeathEntry(&victim);
    CHECK((mv.causeOfDeath == MONSTER_CAUSEOFDEATH_DAMAGE) && (rings == 0) && (sound_count == 0) && !(victim.flags2 & 0x1000));
}

/* The glow and the two colours of the blade, for each Reaver */
static void check_colors(void)
{
    ReaverTuneData tune;
    int i;

    scenario = "the colours";
    memset(&tune, 0x5A, sizeof(tune));
    reaver.data = &tune;
    port_uncut_reaver_colors(&reaver);

    for (i = 0; i < 8; i++)
    {
        int ours = uncut && (i >= 2) && (i != 5);

        CHECK(((&tune.spectralGlowColor)[i] != 0x5A5A5A5A) == ours);
        CHECK(((&tune.spectralInnerColor)[i] != 0x5A5A5A5A) == ours);
        CHECK(((&tune.spectralInnerGlowColor)[i] != 0x5A5A5A5A) == ours);
    }
}

/* In water the Aluka has a stun of its own. The release kills it before that, and its stun of this kind is over at once. */
static void check_blind_swimmer(void)
{
    static AlukaVars swim;
    static AlukaAttributes tune;

    scenario = "a swimming Aluka that the sun blinds";
    set_enemy(ALUKA, FRESH);
    attributes.tunData = &tune;
    mv.extraVars = &swim;
    mv.mvFlags |= 0x400;
    deliver(0x80006, 0);
    CHECK(victim.currentMainState == (uncut ? MONSTER_STATE_STUNNED : MONSTER_STATE_GENERALDEATH));
    victim.currentMainState = MONSTER_STATE_STUNNED;
    ALUKA_StunnedEntry(&victim);
    mv.mvFlags &= ~0x1;
    ALUKA_Stunned(&victim);
    CHECK(swim_clip == ALUKA_ANIM_SWIMAGONY);
    CHECK(victim.currentMainState == (uncut ? MONSTER_STATE_STUNNED : MONSTER_STATE_PURSUE));

    if (uncut)
    {
        mv.mvFlags &= ~0x100;                           /* the end of the stun (MON_DoCombatTimers) */
        ALUKA_Stunned(&victim);
        CHECK((victim.currentMainState == MONSTER_STATE_STUNNED) && (swim_clip == ALUKA_ANIM_SWIMRECOVER));
        victim.flags2 |= 0x10;                          /* the end of the clip */
        ALUKA_Stunned(&victim);
        CHECK(victim.currentMainState == MONSTER_STATE_PURSUE);
    }
}

/* The vampires that the game treats in another way. The release kills them all with its white flash. */
static void check_other_vampires(void)
{
    static const struct { const char *name; int glyph, sun, fire, flags, burrow, before, state; } rows[] =
    {
        { "an older vampire, which the sun does not burn", 0x80006, 0, 2, 0, 0, MONSTER_STATE_COMBAT, MONSTER_STATE_STUNNED },
        { "a skinner under the ground", 0x80006, 2, 2, 0x800, 0, MONSTER_STATE_HIDE, MONSTER_STATE_HIDE },
        { "a skinner that digs itself in", 0x80006, 2, 2, 0, 1, MONSTER_STATE_HIDE, MONSTER_STATE_HIDE },
        { "a skinner that something took out of its digging", 0x80006, 0, 2, 0, 1, MONSTER_STATE_COMBAT, MONSTER_STATE_STUNNED },
        { "a skinner that comes out of the ground", 0x80006, 0, 2, 0, 1, MONSTER_STATE_SURPRISEATTACK, MONSTER_STATE_STUNNED },
        { "the Fire Glyph on one that fire does not burn", 0x80005, 2, 0, 0, 0, MONSTER_STATE_COMBAT, MONSTER_STATE_GENERALDEATH }
    };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        int state = uncut ? rows[i].state : MONSTER_STATE_GENERALDEATH;

        scenario = rows[i].name;
        set_enemy(VAMPIRE, FRESH);
        mv.subAttr->sunVuln = rows[i].sun;
        mv.subAttr->fireVuln = rows[i].fire;
        victim.flags = rows[i].flags;
        victim.halvePlane.flags = rows[i].burrow;
        victim.currentMainState = rows[i].before;
        deliver(rows[i].glyph, 0);
        CHECK((victim.currentMainState == state) && (mv.damageType == ((state == rows[i].before) ? 0 : 0x40)));

        if (state == MONSTER_STATE_STUNNED)
        {
            MON_StunnedEntry(&victim);
            CHECK((clip == MONSTER_ANIM_BLIND) && (mv.stunTimer == NOW + 5000));        /* the usual time */
        }
    }
}

/* A blind enemy that fell, for example a wall crawler, lands. The release and the prototypes let it go. */
static void check_blind_landing(void)
{
    static const struct { const char *name; int before, type, stunned, hit_points, blind; } rows[] =
    {
        { "a blind enemy lands", MONSTER_STATE_FALL, 0x40, 0x100, HIT_POINTS, 1 },
        { "a blind enemy that Raziel threw lands", MONSTER_STATE_THROWN, 0x40, 0x100, HIT_POINTS, 0 },
        { "an enemy lands after its blindness", MONSTER_STATE_FALL, 0x40, 0, HIT_POINTS, 0 },
        { "a blind enemy that Raziel hit lands", MONSTER_STATE_FALL, 0x100, 0x100, HIT_POINTS, 0 },
        { "an enemy without health lands", MONSTER_STATE_FALL, 0x100, 0x100, 0, 0 }
    };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        int stunned = (uncut && rows[i].blind) || (rows[i].hit_points == 0);

        scenario = rows[i].name;
        set_enemy(VAMPIRE, FRESH);
        victim.currentMainState = MONSTER_STATE_LANDONFEET;
        victim.flags2 = 0x10;                           /* the end of the clip */
        mv.previousMainState = rows[i].before;
        mv.damageType = rows[i].type;
        mv.mvFlags |= rows[i].stunned;
        mv.hitPoints = rows[i].hit_points;
        MON_LandOnFeet(&victim);
        CHECK(victim.currentMainState == (stunned ? MONSTER_STATE_STUNNED : MONSTER_STATE_COMBAT));

        if (stunned)
        {
            MON_StunnedEntry(&victim);
            CHECK((clip == (rows[i].blind ? MONSTER_ANIM_BLIND : MONSTER_ANIM_STUNNED)) && (clip_mode == 2));
        }
    }
}

/* Raziel starts to circle an enemy: the clip of the glyph, for the usual time. The same in both modes. */
static void check_circled(void)
{
    scenario = "an enemy that Raziel circles";
    set_enemy(VAMPIRE, FRESH);
    deliver(0x40009, 0);
    CHECK(victim.currentMainState == MONSTER_STATE_STUNNED);
    MON_StunnedEntry(&victim);
    CHECK((clip == MONSTER_ANIM_BLIND) && (clip_mode == 2) && (mv.stunTimer == NOW + 5000));
}

/* The release has no death of its own for the damage type of Sound */
static void check_plain_sound(void)
{
    scenario = "a death by Sound without -uncut";
    set_enemy(VAMPIRE, FRESH);
    mv.damageType = 0x200;
    mv.messageData = &posted.hit;
    MON_GeneralDeathEntry(&victim);
    CHECK((mv.causeOfDeath == MONSTER_CAUSEOFDEATH_DAMAGE) && (sound_count == 0));
    mv.causeOfDeath = MONSTER_CAUSEOFDEATH_SOUND;       /* an Aluka in water can have it */
    MON_GeneralDeath(&victim);
    CHECK((victim.currentMainState != MONSTER_STATE_DEAD) && (sound_count == 0));
}

int main(void)
{
    static InstanceList nobody;
    static ReaverTuneData tune;
    static Object colours = { .data = &tune };

    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.instanceList = &nobody;
    objectAccess[SREAVR].object = &colours;

    scenario = "without -uncut";
    check_hits(release, COUNT(release));
    abilities = ABILITY_AMPLIFIED_REAVER;                       /* a save that had it */
    check_hits(release, COUNT(release));
    check_weapon(0, GLYPH, "ss.|ss.|...|...");
    check_weapon(0, SUNLIGHT, "UU.|UU.|...|...");
    check_other_vampires();
    check_blind_landing();
    check_circled();
    check_blind_swimmer();
    check_plain_sound();
    check_colors();
    check_one_return();

    uncut = 1;
    abilities = 0;
    scenario = "with -uncut";
    check_hits(elements, COUNT(elements));
    check_weapon(0, GLYPH, "NN.|NN.|...|...");
    check_weapon(0, SUNLIGHT, "ss.|ss.|...|...");
    check_other_vampires();
    check_blind_landing();
    check_circled();
    check_blind_swimmer();
    abilities = ABILITY_AMPLIFIED_REAVER;
    scenario = "the amplified Reaver";
    check_hits(amplified, COUNT(amplified));

    check_swimming_aluka();
    check_colors();

    object_sounds.head[0] = 190;
    object_sounds.head[1] = 239;
    object_sounds.head[2] = 2;
    object_sounds.flames = (ObjectPeriodicSound){ .numSfxIDs = 1, .flags = 0x80 };
    object_sounds.flames_sfx[0] = FLAMES;
    object_sounds.scream = (ObjectPeriodicSound){ .numSfxIDs = 1, .flags = 0x80, .initialDelay = 5, .maxVolume = 100 };
    object_sounds.scream_sfx[0] = SCREAM;

    check_sounds(3, 0, "the sounds of Sunlight", 0, 0, 0, 0);
    check_sounds(4, 0, "the sounds of Water", STEAM, 1, 0, 0);
    check_sounds(5, 0, "the sound of Stone", STONE_GLYPH, 0, 0, 0);
    check_sounds(5, 1, "the sound of a statue", 0, 0, SHATTER, 0);
    check_sounds(6, 0, "the sounds of Fire", 0, 0, 0, 0);
    check_sounds(7, 0, "the sound of Spirit", 0, 1, 0, 0);
    check_sounds(8, 0, "the sounds of Sound", SOUND_GLYPH, 1, SHATTER, 1000);
    check_sounds(0, 0, "the sounds of a victim of the Sound Glyph", 0, 1, SHATTER, 1000);       /* the glyph has the tones */
    check_tones_end();
    check_one_return();
    abilities = ABILITY_AMPLIFIED_REAVER;
    check_explosion();
    check_water_death();
    check_bell();

    puts("PASS reaver hits");

    return 0;
}
