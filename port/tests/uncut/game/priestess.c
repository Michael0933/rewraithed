/*
 * -uncut: the Priestess' fight (port/src/uncut/uncut_priestess.c). The room's script is
 * builders/priestess_scene.c.
 *
 * The game's code (MONAPI, MONMSG, MONLIB, MONSTER, MONTABLE, HUMAN) has her messages, her
 * states and her fade. It also has the boost and the dots of her servants. The clips, the
 * bolts' flight, the sounds and Raziel are the fixture's. A clip has one frame for each frame of the game.
 */
#include <string.h>

#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/MEMPACK.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/MONSTER/MONTABLE.h"
#include "Game/PHYSOBS.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"

#include "uncut_priestess.h"

#include "../../common/check.h"

/* the fixture's tuning: no two values are the same */
enum
{
    RUN_ENDS = 700, SIGNAL_FRAME = 7, CAST_FRAME = 9,
    CLIP = 20, IDLE_CLIP = 5, FIRST_AUX = 20, RUN_SPEED = 60, HEALTH = 30, THIRD = HEALTH * 256 / 3,
    UNIT = 7, OTHER_UNIT = 8, FLEE_TURN = 200, WALL = 7300, FADE = 30, IS_HIT = 15,
    TELEPORT = IS_HIT + 3 * FADE + 7        /* from the hit to her signal on the next ledge */
};

/* The two galleries: where she appears, and her way. The last place is behind the door. */
static const struct { int ledge, places; short at[4][3]; } gallery[] =
{
    { PRIESTESS_SOUTH, 3, { { 3000, -4000, 3000 }, { 3100, -5000, 3000 }, { 8000, -5100, 3000 } } },
    { PRIESTESS_NORTH, 4, { { 3000, 4000, 3000 }, { 3100, 5000, 3000 }, { 5100, 5000, 3000 }, { 5000, 1000, 3000 } } }
};

/* clips of the auxiliary list: 20 and its place in the list */
enum { HANDS_UP = FIRST_AUX, END_RUN, KNOCK, LOOK_BACK, RUN = FIRST_AUX + 6, SNAP_OUT = FIRST_AUX + 8, SIGNAL, GATHER, CAST, TRANCE, TURNS = 12, TURNED, STUN };

enum { CONTROL = 0x4000E, ORDER = 0x1000017, HIT = 0x1000000, BOOST = 0x100001A, HIT_EFFECT = 0x400000, CLANG = 21, BOLT = 11 };
enum { BOOSTED = 0x20000000, WRAITH = 0x10000000 };
#define RED     0x2828FF        /* blue, green, red */
#define BLUE    0xFF2828

GameTracker gameTrackerX;
char monVersion[] = "fixture";
ObjectAccess objectAccess[30];

enum { FOES = 4, BOLTS = 8 };

static int uncut;
static Object object, foeObject;
static Instance her, foes[FOES], bolts[BOLTS], raziel;
static MonsterVars vars, foeVars[FOES];
static MonsterAttributes attributes, foeAttributes[FOES];
static MonsterSubAttributes sub, foeSub;
static MonsterCombatAttributes combat;
static MATRIX matrices[2], his[42];
static HModel noSpheres;
static PhysObData flights[BOLTS];
static evObjectBirthProjectileData birth;
static InstanceList instances;
static StreamUnit unit;
static int boltCount, noMatrices, clip, clipFrame, clipMode, milliseconds, field, glows, sparks, blood, dots;
static int razielMode;
static TFace floorUnder;
static int home;                            /* where she looks, but for the turned clip */
static int push, blockedAt, lateFrames;     /* a body beside her, one in her way, and a frame that no query sees */
static long dotColour;
static int noPlaces;                        /* the room has no plan markers for her */
static int sounds[600];                     /* how often each sfx started */
static int humWait;
static unsigned long hums, humRequest;      /* the handle of the hum that plays, or 0. The sound thread starts it some frames after the request. */
static int humPitch, humVolume;
static unsigned long cries;                 /* the handle of the last cry */
static int cryEnds;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
int port_hud_ticks(void) { return 1; }
int port_uncut_in_material(void) { return gameTrackerX.gameData.asmData.MorphType == 0; }

char *MEMPACK_Malloc(unsigned long size, unsigned char type)
{
    if (type == MEMORY_TYPE_INSTVTXCOLOR)
    {
        return NULL;        /* the skin does not change where she bleeds */
    }

    CHECK(type == MEMORY_TYPE_PRIESTSDATA);
    return memset(malloc(size), 0xA5, size);        /* as the game's: old bytes */
}

void MEMPACK_Free(char *address) { free(address); }

StreamUnit *STREAM_GetStreamUnitWithID(long id)
{
    CHECK(id == UNIT);
    return &unit;
}

int PLANAPI_FindNodePositionInUnit(StreamUnit *in, Position *pos, int id, int type)
{
    int i;

    CHECK((in == &unit) && (type == 5));

    for (i = 0; i < COUNT(gallery); i++)
    {
        int place = id - PRIESTESS_PLACE(gallery[i].ledge, 0);

        if (!noPlaces && (place >= 0) && (place < gallery[i].places))
        {
            *pos = (Position){ .x = gallery[i].at[place][0], .y = gallery[i].at[place][1], .z = gallery[i].at[place][2] };
            return 1;
        }
    }

    return 0;
}

unsigned long SOUND_Play3dSound(Position *position, int sfxToneID, int pitch, int maxVolume, int minVolDist)
{
    (void)position;
    CHECK((sfxToneID < COUNT(sounds)) && (maxVolume > 0) && (minVolDist >= maxVolume));
    sounds[sfxToneID]++;

    if (sfxToneID == PRIESTESS_HUM_SFX)
    {
        CHECK((hums == 0) && (humRequest == 0));
        humRequest = 77;
        humWait = 0;
        humPitch = pitch;
        humVolume = maxVolume;
        return humRequest;
    }

    if (sfxToneID >= PRIESTESS_CRY_HURT)
    {
        CHECK((milliseconds >= cryEnds) && (hums == 0) && (humRequest == 0));       /* one at a time, and not over the hum */
        cryEnds = milliseconds + 14 * 33;                                           /* the shortest one has 14 ticks */
        return ++cries;
    }

    return 1;
}

int SndIsPlaying(unsigned long handle) { return (handle != 0) && (handle == hums); }
int SndIsPlayingOrRequested(unsigned long handle) { return (handle != 0) && ((handle == hums) || (handle == humRequest) || ((handle == cries) && (milliseconds < cryEnds))); }

unsigned long SOUND_Update3dSound(Position *position, unsigned long handle, int pitch, int maxVolume, int minVolDist)
{
    (void)minVolDist;
    CHECK(position == &her.position);

    if (handle == cries)
    {
        return handle;
    }

    CHECK((handle == hums) || (handle == humRequest));
    humPitch = pitch;
    humVolume = maxVolume;

    return handle;
}

void SndEndLoop(unsigned long handle)
{
    if (handle == cries)
    {
        cryEnds = 0;
        return;
    }

    CHECK((handle == hums) || (handle == humRequest));
    hums = humRequest = 0;
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if (instance == &raziel)
    {
        return (query == queryWhatAmI) ? 1 : (query == queryMode) ? (uintptr_t)(long)razielMode : 0;
    }

    return (instance == &her) ? ((MonsterFunctionTable *)object.relocModule)->queryFunc(instance, query) : MonsterQuery(instance, query);
}

/* a servant reads its messages at once */
void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if (instance == &her)
    {
        ((MonsterFunctionTable *)object.relocModule)->messageFunc(instance, message, data);
    }
    else if ((instance >= foes) && (instance < foes + FOES))
    {
        MonsterMessage(instance, message, data);
        MON_DefaultQueueHandler(instance);
    }
    else
    {
        CHECK((message == 0x800010) && (((evObjectThrowData *)data)->type == THROW_TYPE_TARGET));
    }
}

Instance *INSTANCE_Find(long id)
{
    Instance *i;

    for (i = instances.first; (i != NULL) && (i->introUniqueID != id); i = i->next)
    {
    }

    return i;
}

static void leave(Instance *gone)
{
    Instance **i;

    for (i = &instances.first; *i != NULL; i = &(*i)->next)
    {
        if (*i == gone)
        {
            *i = gone->next;
            return;
        }
    }

    CHECK(!"in the list");
}

void INSTANCE_KillInstance(Instance *instance)
{
    CHECK((instance >= bolts) && (instance < bolts + BOLTS));
    CHECK(!(((PhysObData *)instance->extraData)->Mode & 0x4000));      /* the game would move it to a target that is gone */
    leave(instance);
}

evObjectBirthProjectileData *PHYSOB_BirthProjectile(Instance *parent, int joint, int type)
{
    Instance *bolt = &bolts[boltCount];

    CHECK((parent == &her) && (joint == 1) && (type == 7) && (boltCount < BOLTS));
    flights[boltCount] = (PhysObData){ 0 };
    *bolt = (Instance){ .introUniqueID = 900 + boltCount, .extraData = &flights[boltCount], .next = instances.first };
    instances.first = bolt;
    birth.birthInstance = bolt;
    boltCount++;

    return &birth;
}

PhysObWeaponAttributes *PhysObGetWeapon(Instance *instance)
{
    (void)instance;
    return NULL;
}

/* one step of ExecuteGravitate, which reads both matrices */
void ProcessPhysicalObject(Instance *instance, GameTracker *gameTracker)
{
    PhysObData *Data = (PhysObData *)instance->extraData;

    (void)gameTracker;
    CHECK((Data->Mode & 0x4000) && (instance->matrix != NULL) && (Data->Force->matrix != NULL) && (Data->LinkNode == 1));

    if (++Data->Step >= Data->Steps)
    {
        Data->Mode &= ~0x4000;
        INSTANCE_KillInstance(instance);
    }
}

FXForceFieldEffect *FX_StartFField(Instance *instance, int size, Position *offset, int size_diff, int size_change, int deg_change, long color)
{
    (void)size; (void)offset; (void)size_diff; (void)size_change; (void)deg_change; (void)color;
    CHECK((instance == &her) && !field);
    field = 1;
    return NULL;
}

void FX_EndFField(Instance *instance)
{
    CHECK((instance == &her) && field);
    field = 0;
}

FXGlowEffect *FX_DoInstanceOneSegmentGlow(Instance *instance, long segment, long *color, long numColors, long atuColorCycleRate, long width, long height)
{
    static FXGlowEffect glow;

    (void)segment; (void)color; (void)atuColorCycleRate; (void)width; (void)height;
    CHECK((instance == &her) && (numColors == 1));
    glows++;
    return (glows & 1) ? &glow : NULL;      /* the effects' memory can be full */
}

void FX_MakeHitFX(SVector *position)
{
    CHECK((position->x == 11) && (position->y == 12) && (position->z == 13));
    sparks++;
}

/* MON_DamageEffect with data, which bleeds: its place is 11, 12, 13, and so is Raziel's hand */
void FX_Blood(SVector *location, SVector *vel, SVector *accel, int amount, long color, long size)
{
    (void)vel; (void)accel; (void)amount; (void)color; (void)size;
    CHECK((location->x == 11) && (location->y == 12) && (location->z == 13));
    blood++;
}

FX_PRIM *FX_Dot(SVector *location, SVector *vel, SVector *accel, int scale_speed, long color, long size, int lifetime, int texture_num)
{
    (void)location; (void)vel; (void)accel; (void)scale_speed; (void)size; (void)lifetime; (void)texture_num;
    dots++;
    dotColour = color;
    return NULL;
}

void __wrap_G2EmulationInstanceSwitchAnimationAlpha(Instance *instance, int section, int anim, int frame, int frames, int mode, int alpha)
{
    (void)section; (void)frame; (void)frames; (void)alpha;

    if (instance == &her)
    {
        clip = anim;
        clipMode = mode;
        clipFrame = 0;
        instance->anim.section[0].keylistID = anim;
        instance->anim.section[0].elapsedTime = 0;
    }
}

int __wrap_G2EmulationInstanceQueryPassedFrame(Instance *instance, int section, int frame)
{
    CHECK((instance == &her) && (section == 0));
    return !lateFrames && (clipFrame == frame);
}

/* the clip goes on, and moves her as its root does */
void __wrap_G2EmulationInstancePlayAnimation(Instance *instance)
{
    CHECK(instance == &her);
    instance->anim.section[0].elapsedTime += 100;

    if ((++clipFrame >= CLIP) && (clipMode == 1))
    {
        instance->flags2 |= 0x10;
    }

    if (clip == RUN)
    {
        instance->position.x += (short)((rsin(instance->rotation.z) * RUN_SPEED) >> 12);
        instance->position.y -= (short)((rcos(instance->rotation.z) * RUN_SPEED) >> 12);
    }

    /* the south gallery's way ends in front of a door */
    if ((clip == RUN) && (instance->position.y < 0) && (instance->position.x > 4000))
    {
        instance->position.y += push;
        push = 0;

        if (instance->position.x > ((blockedAt != 0) ? blockedAt : WALL))
        {
            instance->position.x = (blockedAt != 0) ? blockedAt : WALL;
        }
    }
}

#define NOTHING(name, ...) void name(__VA_ARGS__) { }
NOTHING(__wrap_G2EmulationInstanceSetAnimSpeed, Instance *instance, int section, int speed)
NOTHING(G2Anim_SetCallback, G2Anim *anim, long (*callback)(), void *data)
NOTHING(G2Anim_SetLooping, G2Anim *anim)
NOTHING(G2Anim_SetNoLooping, G2Anim *anim)
NOTHING(MONSENSE_DoSenses, Instance *instance)
NOTHING(ENMYPLAN_ReleasePlanningWorkspace, int slotID)
NOTHING(COLLIDE_SegmentCollisionOff, Instance *instance, int segment)
NOTHING(COLLIDE_SegmentCollisionOn, Instance *instance, int segment)
int port_uncut_monster_message(Instance *instance, Message *message) { return 0; }
int port_daylight_sun(void) { return 0; }
void port_uncut_turel_bind(Object *object) { (void)object; }
void port_uncut_sound_end(Instance *instance) { (void)instance; }
void port_uncut_spirit_dying(Instance *instance) { (void)instance; }
int port_uncut_sound_shatters(Instance *instance) { return 0; }
int PhysicsCheckGravity(Instance *instance, intptr_t Data, short Mode) { return 1; }

/* A foe of her room: a vampire (0x2) or a human (0x8) */
static Instance *add_foe(int number, long kind)
{
    Instance *foe = &foes[number];

    foeAttributes[number] = (MonsterAttributes){ .magicnum = 0xACE00065, .whatAmI = kind };
    foeVars[number] = (MonsterVars){ .subAttr = &foeSub, .pathSlotID = -1, .hitPoints = 1000 + number };
    *foe = (Instance){ .object = &foeObject, .data = &foeAttributes[number], .extraData = &foeVars[number], .introUniqueID = PRIESTESS_PRISONERS + number, .matrix = matrices, .hModelList = &noSpheres,
                       .currentStreamUnitID = UNIT, .currentMainState = MONSTER_STATE_PURSUE, .next = instances.first };
    instances.first = foe;

    return foe;
}

static void frame(void);

static void setup(const char *name)
{
    static char aux[13], roles[46];
    static MonsterAnim rows[FIRST_AUX + 13];
    static MonsterIdle idle = { .anim = IDLE_CLIP };
    static MonsterSubAttributes *subs[1] = { &sub };
    static short tune[] = { 2, 1, RUN_ENDS, 90, 450, SIGNAL_FRAME, CAST_FRAME };
    static Model model = { .numSegments = 2 };
    static Model *models[1] = { &model };
    int i;

    scenario = name;
    uncut = 1;
    clip = clipFrame = clipMode = 0;
    boltCount = noMatrices = field = glows = sparks = blood = dots = push = blockedAt = lateFrames = noPlaces = 0;
    hums = humRequest = cryEnds = 0;
    cries = 1000;
    memset(sounds, 0, sizeof(sounds));
    memset(foeVars, 0, sizeof(foeVars));
    milliseconds = 100000;

    for (i = 0; i < COUNT(rows); i++)
    {
        rows[i].index[0] = (char)i;
    }

    for (i = 0; i < COUNT(aux); i++)
    {
        aux[i] = (char)(FIRST_AUX + i);
    }

    memset(roles, IDLE_CLIP, sizeof(roles));
    combat = (MonsterCombatAttributes){ .hitPoints = HEALTH };
    sub = (MonsterSubAttributes){ .animList = roles, .combatAttributes = &combat, .numSections = 1, .grabable = 1, .speedFleeTurn = FLEE_TURN, .fireVuln = 2, .waterVuln = 2, .soundVuln = 1 };
    foeSub = sub;
    attributes = (MonsterAttributes){ .magicnum = 0xACE00065, .whatAmI = 0x12008, .tunData = tune, .auxAnimList = aux, .numSubAttributes = 1, .subAttributesList = subs,
                                      .animList = rows, .idleList = &idle };
    /* 0x8000000: a module that is not there. 0x80000 is for the start only, which looks at the camera without it. */
    object = (Object){ .oflags = 0x8080001, .numAnims = COUNT(rows), .data = &attributes, .modelList = models };
    foeObject = (Object){ .modelList = models };

    MonsterTranslateAnim(&object);

    his[41] = (MATRIX){ .t = { 11, 12, 13 } };
    raziel = (Instance){ .position = { .x = 5000 }, .tface = &floorUnder, .matrix = his, .oldMatrix = his };
    razielMode = 1;
    instances.first = &raziel;
    gameTrackerX = (GameTracker){ .playerInstance = &raziel, .instanceList = &instances, .timeMult = 4096, .currentMaterialTime = milliseconds };

    free(vars.extraVars);
    vars = (MonsterVars){ .subAttr = &sub, .pathSlotID = -1, .hitPoints = HEALTH * 256, .maxHitPoints = HEALTH * 256, .mvFlags = 0x2 };
    /* she looks along x, over the edge */
    her = (Instance){ .object = &object, .data = &attributes, .extraData = &vars, .introUniqueID = 1, .matrix = matrices, .hModelList = &noSpheres, .currentStreamUnitID = UNIT,
                      .position = { .x = 0, .y = 0, .z = 3000 }, .rotation = { .z = 1024 }, .next = &raziel };
    instances.first = &her;

    if (object.relocModule != NULL)
    {
        ((MonsterFunctionTable *)object.relocModule)->initFunc(&her);
        object.oflags &= ~0x80000;
        frame();        /* her first state starts */
    }
}

static void frame(void)
{
    int i;

    for (i = 0; i < FOES; i++)
    {
        foes[i].matrix = noMatrices ? NULL : matrices;
    }

    for (i = 0; i < boltCount; i++)
    {
        if (INSTANCE_Find(bolts[i].introUniqueID) == &bolts[i])
        {
            bolts[i].processFunc(&bolts[i], &gameTrackerX);
            bolts[i].matrix = noMatrices ? NULL : matrices;             /* it is drawn at the end of the frame */
        }
    }

    her.processFunc(&her, &gameTrackerX);

    /* the barrier is there in her trance only, and it comes and goes with it */
    CHECK(field == (clip == TRANCE));

    if ((humRequest != 0) && (++humWait == 2))
    {
        hums = humRequest;
        humRequest = 0;
    }

    milliseconds += 33;
    gameTrackerX.currentMaterialTime = milliseconds;
}

static void frames(int count)
{
    while (count-- > 0)
    {
        frame();
    }
}

static void order(int number) { INSTANCE_Post(&her, ORDER, number); }
/* as the script leads her: she points, and then she casts */
static void cast(void)
{
    order(PRIESTESS_SIGNAL);
    order(PRIESTESS_CAST);
}

static int answers(void) { return INSTANCE_Query(&her, querySpecialInfo) & PRIESTESS_ANSWERS; }
static int ledge(void) { return INSTANCE_Query(&her, querySpecialInfo) & ~PRIESTESS_ANSWERS; }
/* a hit of the Reaver or the claws, as they send it: the damage, then its effect */
static void blow(int power)
{
    evFXHitData effect = { .location = { .x = 11, .y = 12, .z = 13 }, .amount = 1, .type = 256 };

    INSTANCE_Post(&her, HIT, SetMonsterHitData(&raziel, NULL, power, 300, 8));
    INSTANCE_Post(&her, HIT_EFFECT, (intptr_t)&effect);
    frame();
}

static void hit(int power) { INSTANCE_Post(&her, HIT, SetMonsterHitData(&raziel, NULL, power, 300, 8)); frame(); }
static void die(Instance *foe) { ((MonsterVars *)foe->extraData)->mvFlags |= 0x200000; }

static int boosted(void)
{
    int i, count = 0;

    for (i = 0; i < FOES; i++)
    {
        count += (foeVars[i].mvFlags & BOOSTED) != 0;
    }

    return count;
}

static int looks_at_home(void) { return her.rotation.z == ((clip == STUN) ? (home ^ 2048) : home); }

/* She casts at `count` foes and is in her trance. */
static void trance(const char *name, int count)
{
    int i;

    setup(name);

    for (i = 0; i < count; i++)
    {
        add_foe(i, (i & 1) ? 0x2 : 0x8);
    }

    cast();

    for (i = 0; (i < 200) && (clip != TRANCE); i++)
    {
        frame();
    }

    CHECK((clip == TRANCE) && (boosted() == count));
}

/* The wave is dead. She tells it, and stays behind the barrier until the script wakes her. */
static void wake(void)
{
    frames(40);
    CHECK((clip == TRANCE) && (answers() == PRIESTESS_ALONE));
    home = her.rotation.z;
    order(PRIESTESS_WAKE);
    CHECK((clip == STUN) && (clipMode == 2) && !field && (answers() == 0) && looks_at_home());
}

static void awake(const char *name)
{
    trance(name, 1);
    CHECK(!(foes[0].flags2 & 0x20000) && (answers() == 0));
    die(&foes[0]);
    wake();
    frames(2);
    CHECK((foes[0].flags2 & 0x20000) && (hums == 0));       /* no save has his body: the fight starts again */
}

/* the next wave, of one foe, from her signal on until she is stunned */
static void next_wave(int foe)
{
    CHECK(answers() & PRIESTESS_SIGNALLED);
    add_foe(foe, 0x8);
    order(PRIESTESS_CAST);
    CHECK(answers() == 0);
    frames(150);
    die(&foes[foe]);
    wake();
}

/* a hit that counts, and she is on her next ledge */
static void teleport(const char *name)
{
    awake(name);
    hit(256);
    frames(TELEPORT);
    CHECK((ledge() != 0) && (clip == SIGNAL));
}

/* --- the scenarios --- */

static void test_binding(void)
{
    MonsterFunctionTable *table;

    setup("she is bound");
    table = (MonsterFunctionTable *)object.relocModule;
    CHECK((table != NULL) && (object.data == &attributes) && !(object.oflags & 0x8000000));
    CHECK(her.flags2 & 0x80);           /* awake, however far the camera is */
    CHECK(her.flags2 & 0x20000);        /* no save keeps her place: the fight starts again */
    table->cleanUpFunc(&her);
    vars.extraVars = NULL;

    scenario = "without -uncut";
    uncut = 0;
    object = (Object){ .oflags = 0x8000001, .numAnims = 40, .data = &attributes };
    MonsterTranslateAnim(&object);
    CHECK((object.relocModule == NULL) && (object.data == NULL));

    scenario = "another monster";
    uncut = 1;
    attributes.whatAmI = 0x8008;
    object = (Object){ .oflags = 0x8000001, .numAnims = 40, .data = &attributes };
    MonsterTranslateAnim(&object);
    CHECK((object.relocModule == NULL) && (object.data == NULL));
}

static void test_orders(void)
{
    setup("the signal");
    CHECK(clip == IDLE_CLIP);
    order(PRIESTESS_SIGNAL);
    frames(SIGNAL_FRAME - 1);
    CHECK((clip == SIGNAL) && (answers() == 0));
    frame();
    CHECK(answers() == PRIESTESS_SIGNALLED);
    frames(100);
    CHECK((clip == SIGNAL) && (hums == 0) && (sounds[PRIESTESS_SIGN_SFX] == 1));         /* she holds the pose, and there is no barrier yet */
    order(PRIESTESS_CAST);
    CHECK(answers() == 0);

    setup("her walk ends, and she does not wander on");
    MON_SwitchState(&her, MONSTER_STATE_WANDER);
    vars.mvFlags &= ~0x40001;
    vars.generalTimer = milliseconds + 1000;
    frames(2);
    CHECK((her.currentMainState == MONSTER_STATE_IDLE) && (clip == IDLE_CLIP));
}

static void test_spell(void)
{
    int count, i;

    for (count = 1; count <= 3; count++)
    {
        trance("one bolt and one boost for each foe", count);
        frames(3);
        CHECK((boltCount == count) && (boosted() == count) && field && (hums != 0) && (sounds[BOLT] == count));
        CHECK((humPitch < -400) && (humVolume < 36));

        for (i = 0; i < count; i++)
        {
            CHECK((foeVars[i].hitPoints == 2 * (1000 + i)) && port_uncut_priestess_servant(&foes[i]));
        }

        /* the trance lasts as long as the last of them */
        for (i = 0; i < count; i++)
        {
            CHECK((clip == TRANCE) && (answers() == 0));
            die(&foes[i]);
            frames(3);
        }

        frames(30);
        CHECK((humPitch == -200) && (humVolume == 50));         /* it rises for a second */
        wake();
        CHECK(sounds[PRIESTESS_CRY_ALONE] == 1);
    }

    trance("nobody is there", 0);
    CHECK(boltCount == 0);
    wake();

    awake("she holds her head until a hit");
    frames(30 * 60);
    CHECK((clip == STUN) && looks_at_home() && (answers() == 0));

    setup("who gets no bolt");
    die(add_foe(0, 0x8));
    add_foe(1, 0x2)->currentStreamUnitID = OTHER_UNIT;
    add_foe(2, 0x4);                    /* a soul */
    add_foe(3, 0x8)->data = NULL;       /* no monster */
    order(PRIESTESS_CAST);
    frames(100);
    CHECK((boltCount == 0) && (boosted() == 0) && (answers() == PRIESTESS_ALONE));

    trance("a second cast", 1);
    die(&foes[0]);
    wake();
    add_foe(1, 0x2);
    cast();
    frames(120);
    CHECK((boltCount == 2) && field && (foeVars[1].hitPoints == 2 * 1001));

    trance("a servant leaves the game", 1);
    leave(&foes[0]);
    frames(2);
    CHECK(answers() == PRIESTESS_ALONE);
}

/* a cast at two foes, until both bolts are in the air */
static void bolts_fly(const char *name)
{
    setup(name);
    add_foe(0, 0x8);
    add_foe(1, 0x2);
    cast();

    while ((boltCount < 2) || !(flights[1].Mode & 0x4000))
    {
        frame();
    }

    CHECK((flights[0].Steps == 30) && (flights[1].Step < flights[0].Step));
}

static void test_bolts(void)
{
    int i;

    bolts_fly("a foe dies while the bolt flies");
    die(&foes[1]);
    frames(60);
    CHECK((boosted() == 1) && (foeVars[0].mvFlags & BOOSTED) && field && (INSTANCE_Find(bolts[1].introUniqueID) == NULL));

    bolts_fly("both die");
    die(&foes[0]);
    die(&foes[1]);
    frames(3);
    CHECK((boosted() == 0) && (answers() == PRIESTESS_ALONE));

    bolts_fly("he goes to the other realm");
    noMatrices = 1;
    frames(100);
    CHECK((boosted() == 0) && (clip != TRANCE));
    noMatrices = 0;
    frames(60);
    CHECK((boosted() == 2) && field);

    bolts_fly("a scene shows her servants before her trance");
    INSTANCE_Post(&her, CONTROL, 1);
    frames(100);
    CHECK((boosted() == 2) && (clip == CAST) && (answers() == 0));
    INSTANCE_Post(&her, CONTROL, 0);
    frame();
    CHECK(clip == TRANCE);

    setup("her time stands still there");
    add_foe(0, 0x8);
    cast();

    for (i = 0; boltCount == 0; i++)
    {
        frame();
    }

    gameTrackerX.timeMult = 0;
    frames(10);
    CHECK(boosted() == 0);
    gameTrackerX.timeMult = 4096;
    frames(60);
    CHECK(boosted() == 1);

    setup("the bolt starts in one of the short frames of a skipped scene");
    add_foe(0, 0x8);
    cast();

    while (boltCount == 0)
    {
        frame();
    }

    gameTrackerX.timeMult = 100;
    frames(3);
    CHECK((flights[0].Mode & 0x4000) && (boosted() == 0));
    gameTrackerX.timeMult = 4096;
    frames(28);
    CHECK(boosted() == 0);
    frames(4);
    CHECK(boosted() == 1);
}

/* one blow of each weapon, with what it sends */
static void test_hits(void)
{
    static const struct { const char *name; int message; long data; int hurts; } blows[] =
    {
        { "the claws", HIT, 0x300, 1 }, { "a strong blow", HIT, 0x3000, 1 }, { "the plain force", HIT, 0, 0 },
        { "a thrown weapon", 0x1000019, 0, 1 }, { "a torch", 0x100000C, 0x20, 1 }, { "a place in the sun", 0x100000C, 0x40, 0 },
        { "the Reaver", 0x100001F, 0x1000, 1 }, { "its bolt", 0x1000021, 0x1000, 1 }, { "the Fire Reaver", 0x100001F, 0x20, 1 },
        { "the Water Reaver", 0x1000021, 0x10, 1 }, { "the Sound Reaver", 0x100001F, 0x200, 1 }, { "the Sunlight Reaver", 0x1000021, 0x40, 0 },
        { "the Force Glyph", 0x80001, 0, 0 }, { "the Stone Glyph", 0x80002, 0, 0 }, { "the Sound Glyph", 0x80003, 0, 0 }, { "the Water Glyph", 0x80004, 0, 0 },
        { "the Fire Glyph", 0x80005, 0, 0 }, { "the Sunlight Glyph", 0x80006, 0, 0 }, { "a grab", 0x1000002, 1, 0 }, { "a stun", 0x1000023, 1, 0 },
        { "the execution", 0x1000023, 0x1000, 0 },
        { "a feeding", 0x1000014, 1, 0 }, { "a fall", 0x100000B, 0, 0 }, { "an impalement", 0x100001C, 5, 0 }
    };
    static const int ignored[] = { 0x40009, 0x80001, 0x80002, 0x80003, 0x80004, 0x80005, 0x80006, 0x80008 };
    int i, message;

    trance("her barrier takes the blows", 1);
    hit(30000);
    CHECK((vars.hitPoints == HEALTH * 256) && (clip == TRANCE) && (answers() == 0) && (glows == 1) && (sounds[CLANG] == 1));
    hit(30000);
    CHECK((glows == 1) && (sounds[CLANG] == 1));        /* the second message of one blow */
    frames(12);
    hit(30000);
    CHECK((glows == 2) && (sounds[CLANG] == 2) && (vars.hitPoints == HEALTH * 256));
    frames(12);
    hit(0);
    CHECK((glows == 2) && (sounds[CLANG] == 2));        /* the plain force is no blow */

    setup("no blow hurts her while she points and casts, and there is no barrier");
    add_foe(0, 0x8);
    order(PRIESTESS_SIGNAL);

    for (i = 0; clip != TRANCE; i++)
    {
        CHECK(i < 200);
        order((i == 30) ? PRIESTESS_CAST : -1);
        blow(256);
        CHECK((vars.hitPoints == HEALTH * 256) && !(answers() & PRIESTESS_HURT) && (sparks == i + 1) && (blood == 0) && (glows == field));
    }

    CHECK((sounds[CLANG] > 3) && (sounds[PRIESTESS_CRY_HURT] == 0));

    awake("the hit bleeds, and one hears no clang with it");
    blow(256);
    blow(256);
    CHECK((blood == 2) && (sparks == 0) && (sounds[CLANG] == 0) && looks_at_home() && (clip == SNAP_OUT));
    frames(IS_HIT + FADE + 5);

    for (i = 0; i < 10; i++)
    {
        blow(256);
    }

    CHECK((sparks == 0) && (sounds[CLANG] == 0));       /* nobody is there */

    for (i = 0; i < COUNT(blows); i++)
    {
        awake(blows[i].name);
        message = blows[i].message;
        INSTANCE_Post(&her, message, ((message == HIT) || (message == 0x100001F) || (message == 0x1000021)) ? SetMonsterHitData(&raziel, NULL, blows[i].data, 300, 8) : blows[i].data);
        frame();
        CHECK((vars.hitPoints == (blows[i].hurts ? 2 : 3) * THIRD) && (((answers() & PRIESTESS_HURT) != 0) == blows[i].hurts));
        CHECK((sounds[PRIESTESS_CRY_HURT] == blows[i].hurts) && (sounds[PRIESTESS_VANISH_SFX] == 0) && (sounds[CLANG] == 0) && (clip == (blows[i].hurts ? SNAP_OUT : STUN)) && looks_at_home());
        CHECK((her.currentMainState == MONSTER_STATE_IDLE) && (her.position.x == 0) && (her.position.z == 3000) && (her.petrifyValue == 0));
        frames(IS_HIT + 1);
        CHECK(sounds[PRIESTESS_VANISH_SFX] == blows[i].hurts);
    }

    awake("one hit for each wave");
    hit(256);
    hit(256);
    CHECK((vars.hitPoints == 2 * THIRD) && (sounds[PRIESTESS_CRY_HURT] == 1));

    for (i = 1; i >= 0; i--)
    {
        /* in her teleport. Then she signals without an order. */
        frames(100);
        hit(256);
        CHECK((vars.hitPoints == (i + 1) * THIRD) && (ledge() != 0));
        frames(2 * CLIP);
        next_wave(i + 1);
        hit(256);
        CHECK((answers() & PRIESTESS_HURT) && (vars.hitPoints == ((i > 0) ? THIRD : 1)));
    }

    /* she lives until the script ends it, and she stays */
    raziel.position = her.position;
    frames(200);
    CHECK((her.currentMainState == MONSTER_STATE_IDLE) && (vars.hitPoints == 1) && !field && (her.fadeValue == 0) && (sounds[PRIESTESS_VANISH_SFX] == 2) && (clip == IDLE_CLIP) && looks_at_home());

    for (i = 0; i < COUNT(ignored); i++)
    {
        setup("a glyph, or Raziel who circles her, on the walk that a script orders");
        INSTANCE_Post(&her, CONTROL, 1);
        INSTANCE_Post(&her, 0x4000C, SetPositionData(3000, 0, 3000));
        frame();
        CHECK((her.currentMainState == MONSTER_STATE_WANDER) && (vars.mvFlags & 0x4));
        INSTANCE_Post(&her, ignored[i], 0);
        frame();
        CHECK((her.currentMainState == MONSTER_STATE_WANDER) && (vars.hitPoints == HEALTH * 256) && (her.petrifyValue == 0));
    }

    awake("he never finds her stunned");
    CHECK(INSTANCE_Query(&her, queryHitState) == 0);
}

static void test_teleport(void)
{
    static const struct { const char *name; short x, y; int goes; } places[] =
    {
        { "he is south of her", 0, -300, PRIESTESS_NORTH }, { "he is north of her", 0, 300, PRIESTESS_SOUTH },
        { "he is on the south gallery", 3000, -4000, PRIESTESS_NORTH }, { "he is far away in the north", -3000, 9000, PRIESTESS_SOUTH }
    };
    int i, k;

    for (i = 0; i < COUNT(places); i++)
    {
        awake(places[i].name);
        raziel.position = (Position){ .x = places[i].x, .y = places[i].y, .z = 3000 };
        hit(256);
        CHECK((her.fadeValue == 0) && (clip == SNAP_OUT));      /* one sees the hit first */
        frames(IS_HIT + 1);
        CHECK((her.fadeValue > 0) && (her.fadeValue < 1000) && (ledge() == 0));
        frames(FADE);
        CHECK((her.fadeValue == 4096) && (her.position.x == 0));
        frames(FADE - 4);
        CHECK((her.fadeValue == 4096) && (her.position.x == 0) && !field && (sounds[PRIESTESS_APPEAR_SFX] == 0));
        frames(6);
        CHECK((ledge() == places[i].goes) && (her.fadeValue < 4096) && (clip == IDLE_CLIP) && (sounds[PRIESTESS_APPEAR_SFX] == 1));
        CHECK((her.position.x == 3000) && (her.oldPos.y == her.position.y) && (her.position.y == ((places[i].goes == PRIESTESS_NORTH) ? 4000 : -4000)));
        /* she looks at the hall, y 0 */
        CHECK(-rcos(her.rotation.z) * her.position.y < 0);

        frames(FADE + 2);
        CHECK((her.fadeValue == 0) && (clip == SIGNAL) && !(her.flags2 & 0x20000000) && (answers() == PRIESTESS_HURT));

        /* Then the other one, also when a spear comes from there */
        for (k = 0; k < 2; k++)
        {
            int from = ledge();

            frames(2 * CLIP);
            next_wave(k + 1);
            vars.hitPoints = 3 * THIRD;
            raziel.position = (Position){ .x = 3000, .y = (from == PRIESTESS_SOUTH) ? 4000 : -4000, .z = 3000 };
            hit(256);
            frames(TELEPORT);
            CHECK((ledge() != from) && (ledge() != 0));
        }
    }

    teleport("an order cannot break it");
    awake("an order in the fade");
    hit(256);

    for (i = 0; i < IS_HIT + 3 * FADE; i++)
    {
        order((i & 1) ? PRIESTESS_CAST : PRIESTESS_FLEE);
        frame();
    }

    frames(10);
    CHECK((ledge() != 0) && (her.fadeValue == 0) && (clip == SIGNAL));

    awake("a room without the places: she stays, and the fight goes on");
    noPlaces = 1;
    hit(256);
    frames(TELEPORT + 2 * CLIP);
    CHECK((her.position.x == 0) && (her.fadeValue == 0) && (answers() & PRIESTESS_SIGNALLED));

    trance("he goes to the other realm", 1);
    frames(3);
    CHECK(hums != 0);
    gameTrackerX.gameData.asmData.MorphType = 1;
    frame();
    CHECK(hums == 0);
    gameTrackerX.gameData.asmData.MorphType = 0;
    frames(2);
    CHECK((hums != 0) && field);

    scenario = "she leaves the game";
    ((MonsterFunctionTable *)object.relocModule)->cleanUpFunc(&her);
    vars.extraVars = NULL;
    CHECK((hums == 0) && !field);
}

/* after the third hit on that gallery */
static void flee(const char *name, int where)
{
    awake(name);
    raziel.position = (Position){ .x = 0, .y = (where == PRIESTESS_SOUTH) ? 300 : -300, .z = 3000 };
    hit(256);
    frames(TELEPORT + 2 * CLIP);
    CHECK(ledge() == where);
    next_wave(1);
    vars.hitPoints = THIRD;
    hit(256);
    CHECK((vars.hitPoints == 1) && (answers() & PRIESTESS_HURT));
    raziel.position = (Position){ .x = 0, .y = 0, .z = 3000 };
    order(PRIESTESS_FLEE);
}

static void test_escape(void)
{
    int k, i;

    for (k = 0; k < COUNT(gallery); k++)
    {
        const short *door = gallery[k].at[gallery[k].places - 1];
        Position behind = { .x = door[0], .y = door[1], .z = door[2] };
        int corners = 0;

        flee("the escape", gallery[k].ledge);
        vars.mvFlags &= ~0x1;

        for (i = 0; clip != END_RUN; i++)
        {
            order((i & 1) ? PRIESTESS_PLEAD : PRIESTESS_SIGNAL);        /* the first only at the door, and nothing stops her */
            frame();
            CHECK((clip != RUN) || (clipMode == 2));
            CHECK(i < 400);

            if ((corners < gallery[k].places - 1) && (abs(her.position.x - gallery[k].at[corners + 1][0]) < 320) && (abs(her.position.y - gallery[k].at[corners + 1][1]) < 320))
            {
                corners++;
            }
        }

        CHECK(corners == gallery[k].places - 2);        /* each corner, and not through the door */
        CHECK(MATH3D_LengthXY(her.position.x - behind.x, her.position.y - behind.y) < ((k == 0) ? 8000 - WALL + 200 : RUN_ENDS));
        frames(CLIP + 1);
        CHECK((clip == KNOCK) && (abs((short)((her.rotation.z - MATH3D_AngleFromPosToPos(&her.position, &behind)) << 4)) < 64));       /* she looks at the door */
        CHECK((answers() == PRIESTESS_AT_DOOR) && (ledge() == gallery[k].ledge));
        CHECK((sounds[PRIESTESS_CRY_RUNS] == 1) && (sounds[PRIESTESS_CRY_KNOCKS] == 1) && (sounds[PRIESTESS_CRY_KNOCKS_AGAIN] == 0));

        for (i = PRIESTESS_SIGNAL; i <= PRIESTESS_FLEE; i++)
        {
            order(i);
            hit(THIRD);
            CHECK((clip == KNOCK) && (vars.hitPoints == 1));
        }

        frames(300);
        CHECK((clip == KNOCK) && (sounds[PRIESTESS_CRY_KNOCKS] == 2) && (sounds[PRIESTESS_CRY_KNOCKS_AGAIN] > 0));

        order(PRIESTESS_PLEAD);
        frame();
        CHECK((clip == LOOK_BACK) && (sounds[PRIESTESS_CRY_NO] == 1) && (sounds[PRIESTESS_CRY_PLEASE] == 0));
        frames(CLIP);
        CHECK(clip == HANDS_UP);
        order(PRIESTESS_PLEAD);
        frames(200);
        CHECK((clip == HANDS_UP) && (sounds[PRIESTESS_CRY_NO] == 1) && (sounds[PRIESTESS_CRY_PLEASE] == 1));

        vars.soulJuice = 5000;
        blood = 0;
        INSTANCE_Post(&her, 0x40017, 6);
        frames(2);
        CHECK(blood == 1);              /* the script sends no hit */
        CHECK((her.currentMainState == MONSTER_STATE_GENERALDEATH) && (her.position.z == 3000) && (sounds[PRIESTESS_CRY_DIES] == 1));
        CHECK((vars.soulJuice == 0) && (vars.chance >= 25));        /* no soul and no mana of the game's own */
    }

    awake("a room without the places: she knocks where she stands");
    noPlaces = 1;
    order(PRIESTESS_FLEE);
    frames(2 * CLIP);
    CHECK((clip == KNOCK) && (her.position.x == 0));
}

/* something in her way: she knocks all the same */
static void test_way_blocked(void)
{
    static const struct { const char *name; int push, blockedAt; } ways[] =
    {
        { "a body pushes her off the line", 400, 0 }, { "and to the other side", -400, 0 }, { "Raziel stands in her way", 0, 5000 }, { "he stands at the door", 0, 7000 }
    };
    int i;

    for (i = 0; i < COUNT(ways); i++)
    {
        flee(ways[i].name, PRIESTESS_SOUTH);
        push = ways[i].push;
        blockedAt = ways[i].blockedAt;
        frames(320);
        CHECK((clip == KNOCK) && ((blockedAt != 0) || (abs(her.position.y - gallery[0].at[2][1]) < 200)));
        CHECK(answers() == PRIESTESS_AT_DOOR);
    }
}

/* so many frames, and a scene has her for five of them */
static void break_in(int at, int count)
{
    frames(at);
    INSTANCE_Post(&her, CONTROL, 1);
    frames(5);
    INSTANCE_Post(&her, CONTROL, 0);
    frames(count - at - 5);
}

/* a scene, or the other realm, in the middle of a step */
static void test_breaks(void)
{
    int i;

    for (i = 1; i < 200; i += 3)
    {
        setup("a scene takes the control of her in the signal");
        order(PRIESTESS_SIGNAL);
        break_in(i % 20, i % 20 + 5 + CLIP);
        CHECK(answers() == PRIESTESS_SIGNALLED);

        trance("in the trance", 1);
        break_in(0, 10);
        CHECK(clip == TRANCE);

        awake("while she is stunned");
        INSTANCE_Post(&her, CONTROL, 1);
        frames(i % 20);
        INSTANCE_Post(&her, CONTROL, 0);
        frames(5);
        CHECK((clip == STUN) && looks_at_home());

        awake("in her teleport");
        hit(256);

        break_in(i, 200);

        CHECK((ledge() != 0) && (her.fadeValue == 0) && (answers() & PRIESTESS_SIGNALLED));

        setup("in the spell");
        add_foe(0, 0x8);
        cast();

        break_in(i, 200);

        CHECK((answers() == 0) && (clip == TRANCE) && (boosted() == 1));

        flee("in the escape", PRIESTESS_SOUTH);

        break_in(i, 320);

        CHECK((clip == KNOCK) && (answers() == PRIESTESS_AT_DOOR));
    }

    setup("a slow computer never shows the frame of her signal");
    lateFrames = 1;
    order(PRIESTESS_SIGNAL);
    frames(CLIP + 1);
    CHECK(answers() == PRIESTESS_SIGNALLED);
    order(PRIESTESS_CAST);
    frames(3 * CLIP);
    CHECK(clip == TRANCE);
}

/* A short scene follows her signal and the end of a wave. She tells them only while it can hold him. */
static void test_cues(void)
{
    static const struct { const char *name; int mode, floor, waits; } does[] =
    {
        { "he stands", 0x1, 1, 0 }, { "he walks", 0x2, 1, 0 }, { "he runs", 0x4, 1, 0 }, { "he turns", 0x4000, 1, 0 }, { "he sneaks", 0x1000000, 1, 0 }, { "he fights", 0x2000002, 1, 0 },
        { "he runs with a blow", 0x200004, 1, 0 }, { "he falls from a run", 0x4, 0, 1 }, { "he jumps", 0x10, 0, 1 }, { "he glides", 0x2000, 0, 1 },
        { "he glides towards an enemy", 0x2002, 0, 1 }, { "he hangs", 0x100, 0, 1 }, { "he climbs", 0x4000000, 0, 1 }, { "he throws", 0x20000, 1, 1 },
        { "he has grabbed one", 0x20000000, 1, 1 }, { "a blow hits him", 0x208001, 1, 1 }, { "he looks around", 0x80000, 1, 1 }
    };
    int i;

    for (i = 0; i < COUNT(does); i++)
    {
        setup(does[i].name);
        razielMode = does[i].mode;
        raziel.tface = does[i].floor ? &floorUnder : NULL;
        order(PRIESTESS_SIGNAL);
        frames(100);
        CHECK((answers() == (does[i].waits ? 0 : PRIESTESS_SIGNALLED)) && (clip == SIGNAL));
        razielMode = 1;
        raziel.tface = &floorUnder;
        CHECK(answers() == PRIESTESS_SIGNALLED);
    }

    trance("the wave dies while he is in the air", 1);
    die(&foes[0]);
    razielMode = 0x10;
    frames(100);
    CHECK((answers() == 0) && (clip == TRANCE));
    razielMode = 1;
    CHECK(answers() == PRIESTESS_ALONE);

    flee("she is at the door while he is in the air", PRIESTESS_SOUTH);
    razielMode = 0x10;
    frames(320);
    CHECK((answers() == 0) && (clip == KNOCK));
    razielMode = 1;
    CHECK(answers() == PRIESTESS_AT_DOOR);

    scenario = "he is in the other realm, and hears no cry";
    gameTrackerX.gameData.asmData.MorphType = 1;
    i = sounds[PRIESTESS_CRY_KNOCKS] + sounds[PRIESTESS_CRY_KNOCKS_AGAIN];
    frames(400);
    CHECK(i == sounds[PRIESTESS_CRY_KNOCKS] + sounds[PRIESTESS_CRY_KNOCKS_AGAIN]);
    gameTrackerX.gameData.asmData.MorphType = 0;
    frames(400);
    CHECK(i < sounds[PRIESTESS_CRY_KNOCKS] + sounds[PRIESTESS_CRY_KNOCKS_AGAIN]);

    awake("he hits her from the air");
    razielMode = 0x10;
    hit(256);
    CHECK(answers() == PRIESTESS_HURT);
}

/* A scene plays her clips. In three of them her body has a half turn, in the first one of these from its second frame on.
 * What one sees goes on from clip to clip: `half` is her own turn then. */
static void test_clips(void)
{
    static const struct { const char *name; int clip, half; } plays[] =
    {
        { "she stands", IDLE_CLIP, 0 }, { "she turns round to him", TURNS, 0 }, { "she faces him", TURNED, 0 }, { "she holds her head", STUN, 0 },
        { "she stands, and faces him still", IDLE_CLIP, 1 }, { "the next clip has the turn", TURNED, 0 }, { "she stands again", IDLE_CLIP, 1 }
    };
    int i;

    setup("a scene has her");
    home = her.rotation.z;
    INSTANCE_Post(&her, CONTROL, 1);

    for (i = 0; i < COUNT(plays); i++)
    {
        scenario = plays[i].name;
        INSTANCE_Post(&her, 0x8000008, SetAnimationInstanceSwitchData(&her, plays[i].clip, 0, 0, 2));
        frame();
        CHECK((clip == plays[i].clip) && ((her.rotation.z & 4095) == (plays[i].half ? (home ^ 2048) : home)));
        frames(5);
    }
}

static void dots_of(Instance *foe)
{
    dots = 0;
    MON_DamageEffect(foe, NULL);
}

static void test_dots(void)
{
    trance("her servant has red dots", 1);
    dots_of(&foes[0]);
    CHECK((dots == 1) && (dotColour == RED));

    scenario = "another one that a wraith brought back has blue ones";
    add_foe(1, 0x2);
    foeVars[1].mvFlags = WRAITH;
    dots_of(&foes[1]);
    CHECK((dots == 1) && (dotColour == BLUE) && !port_uncut_priestess_servant(&foes[1]));

    scenario = "a boost of the game's own shows nothing";
    foeVars[1].mvFlags = BOOSTED;
    dots_of(&foes[1]);
    CHECK(dots == 0);

    scenario = "a dead servant is free";
    die(&foes[0]);
    dots_of(&foes[0]);
    CHECK((dots == 0) && !port_uncut_priestess_servant(&foes[0]));
}

int main(void)
{
    test_binding();
    test_orders();
    test_spell();
    test_bolts();
    test_hits();
    test_teleport();
    test_escape();
    test_way_blocked();
    test_breaks();
    test_cues();
    test_clips();
    test_dots();
    free(vars.extraVars);

    return 0;
}
