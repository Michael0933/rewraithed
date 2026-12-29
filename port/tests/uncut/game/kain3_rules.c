/* The rules of the third Kain fight (uncut_kain3_rules.c) in the game's own code of Kain (kain.c). Time is 33 ms for each
 * frame. His lists have the disc's length and stand at the end of their memory, so a read behind one shows (asan.py). */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/STREAM.h"
#include "Overlays/kain/kain.h"
#include "uncut_kain3_rules.h"
#include "uncut_reaver.h"
#include "../../common/check.h"

#include <math.h>
#include <string.h>

enum { BLOW = 0x100001F, STAB = 0x1000023, BOLT = 0x1000021, CLAWS = 0x1000000, FORCE = 0x1000019, GLYPH = 0x80001, ORDER = 0x1000017 };
enum { BLOCKED, BEATEN, COUNTED };              /* his answer to the script (querySpecialInfo) */
enum { FADES = 0x4000, HERE = 7, OTHER = 8, HITS = 5, MARKERS = 20, FIRST_CLIP = 17 };

extern MonsterStateChoice KAIN_StateChoiceTable[];

GameTracker gameTrackerX;
unsigned long debugRazielFlags2;                /* the blade's element */

static Instance kain, raziel;
static MonsterVars mv;
static KainVars vars;
static MonsterAttributes ma;
static MonsterSubAttributes sub;
static MonsterAttackAttributes attack[5];
static union { MonsterCombatAttributes list; char room[sizeof(MonsterCombatAttributes) + 8]; } combat;
static KainAttributes *attrs;
static char *clips;                             /* his ten clips: 7 to 9 are those of a hit */
static PlanMkr marker[MARKERS];
static Intro intro[3] = { { .name = "marker", .UniqueID = 1, .position = { 0, 3000, 0 } }, { .name = "boldasc", .UniqueID = 2, .position = { 3000, 0, 0 } },
    { .name = "boldasc", .UniqueID = 3, .position = { 0, -3000, 0 } } };
static Level level = { .PlanMarkerList = marker, .NumberOfPlanMarkers = MARKERS, .introList = intro, .numIntros = 3 };
static MATRIX pose[64];
static Object body;
static Model model = { .numSegments = 1 };
static Model *models[1] = { &model };
static int now, clip, clipFrames, fades, returned[4];
static int uncut = 1;

/* --- the game around him, as MONLIB.c and MONAPI.c have it --- */

unsigned long MON_GetTime(Instance *instance)
{
    (void)instance;

    return now;
}

static MonsterStateChoice *choice(int state)
{
    MonsterStateChoice *c = KAIN_StateChoiceTable;

    while ((c->state != state) && (c->state != -1))
    {
        c++;
    }

    CHECK(c->state != -1);

    return c;
}

void MON_SwitchState(Instance *instance, enum MonsterState state)
{
    if (!(mv.mvFlags & 1))
    {
        mv.previousMainState = (char)instance->currentMainState;
    }

    instance->currentMainState = state;
    mv.mvFlags |= 1;
}

void MON_SwitchStateDoEntry(Instance *instance, enum MonsterState state)
{
    MON_SwitchState(instance, state);
    choice(state)->functions.entryFunction(instance);
    mv.mvFlags &= ~1;
}

void MON_PlayAnimFromList(Instance *instance, char *list, int number, int mode)
{
    (void)instance;
    (void)mode;
    clip = (list == clips) ? list[number] : -1;
    clipFrames = 20;
}

int MON_AnimPlayingFromList(Instance *instance, char *list, int number)
{
    (void)instance;

    return clip == list[number];
}

void MON_PlayAnimIfNotPlaying(Instance *instance, enum MonsterAnim number, int mode)
{
    (void)instance;
    (void)number;
    (void)mode;
    clip = -1;
}

int MON_TurnToPosition(Instance *instance, Position *position, short speed)
{
    (void)instance;
    (void)position;
    (void)speed;

    return 1;
}

void MON_StartSpecialFade(Instance *instance, int fade, int time)
{
    (void)instance;
    (void)time;
    fades += (fade != 0);
}

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

Level *STREAM_GetLevelWithID(long id)
{
    level.worldName = (id == HERE) ? "retreat3" : "chrono1";

    return &level;
}

long MATH3D_LengthXY(long x, long y)
{
    return (long)sqrt((double)x * x + (double)y * y);
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    static MATRIX look;

    (void)instance;

    return (query == queryLookatMatrix) ? (uintptr_t)&look : 0;
}

int port_uncut_boulder_returns(const Intro *in)
{
    return in->name[0] == 'b';
}

Instance *INSTANCE_IntroduceInstance(Intro *in, short streamUnitID)
{
    CHECK(streamUnitID == HERE);
    returned[in->UniqueID]++;

    return NULL;
}

/* what the rules do not need */
#define NOTHING(signature)  signature { }
#define ZERO(signature)     signature { return 0; }
NOTHING(void MON_DefaultQueueHandler(Instance *instance))
NOTHING(void MonsterMessage(Instance *instance, unsigned long message, unsigned long data))
NOTHING(void INSTANCE_Post(Instance *instance, int message, intptr_t data))
NOTHING(void FX_EndInstanceEffects(Instance *instance))
NOTHING(void FX_SetLightingPos())
NOTHING(void GAMEPAD_Shock0(int speed, int time))
NOTHING(void GAMEPAD_Shock1(int speed, int time))
NOTHING(void MATH3D_Normalize(Normal *normal))
ZERO(int COLLIDE_NearestPointOnLine_S(SVector *nearest, SVector *start, SVector *end, SVector *point))
ZERO(Object *OBTABLE_FindObject(char *name))
ZERO(long MATH3D_LengthXYZ(long x, long y, long z))
ZERO(void *FX_StartFField())
ZERO(intptr_t SetActionPlayHostAnimationData(Instance *instance, Instance *host, int newAnim, int newFrame, int frames, int mode))
ZERO(intptr_t SetMonsterHitData(Instance *sender, Instance *lastHit, int power, int knockBackDistance, int knockBackDuration))
ZERO(unsigned long SOUND_Play3dSound(Position *position, int sfx, int pitch, int maxVolume, int minVolDist))
ZERO(unsigned long SOUND_Update3dSound(Position *position, unsigned long handle, int pitch, int maxVolume, int minVolDist))
ZERO(unsigned long SndEndLoop(unsigned long handle))
ZERO(unsigned long SndIsPlaying(unsigned long handle))

/* --- the fight --- */

static void frame(void)
{
    now += 33;
    kain.flags2 &= ~0x12;

    if ((clipFrames > 0) && (--clipFrames == 0))
    {
        kain.flags2 |= 0x10;                    /* the clip is over */
    }

    choice(kain.currentMainState)->functions.stateFunction(&kain);

    if (mv.mvFlags & 1)
    {
        choice(kain.currentMainState)->functions.entryFunction(&kain);
    }

    mv.mvFlags &= ~0x41;

    /* the room's script: after a counted hit the orders 1 and 5 */
    if ((KAIN_Query(&kain, querySpecialInfo) == COUNTED) && (vars.teleportState == K_TELEPORT_HOLD))
    {
        KAIN_Message(&kain, ORDER, 1);
        KAIN_Message(&kain, ORDER, 5);
    }
}

static int until(int state)
{
    int frames = 0;

    while (kain.currentMainState != state)
    {
        CHECK(frames < 2000);
        frame();
        frames++;
    }

    return frames;
}

/* a new Kain, in the arena or in another room */
static void begin(int room)
{
    /* three hits, then times and distances, and the charges of the Pillars and the Chronoplast */
    static const short times[] = { 3, 25, 35, 28, 70, 40, 1100, 6000, 11000, 95, 85, 75, 50, 110, 170 };
    int i;

    memset(&mv, 0, sizeof(mv));
    memset(&vars, 0, sizeof(vars));
    memset(&kain, 0, sizeof(kain));
    memset(&raziel, 0, sizeof(raziel));
    memset(returned, 0, sizeof(returned));
    free(attrs);
    free(clips);
    attrs = memcpy(malloc(sizeof(times)), times, sizeof(times));
    clips = malloc(10);

    for (i = 0; i < 10; i++)
    {
        clips[i] = (char)(FIRST_CLIP - 7 + i);
    }

    for (i = 0; i < COUNT(attack); i++)
    {
        attack[i] = (MonsterAttackAttributes){ .numAnims = 1, .sphereOnFrame = 10, .damage = 98 };
        combat.list.attackList[i] = (char)i;
    }

    for (i = 0; i < MARKERS; i++)
    {
        marker[i] = (PlanMkr){ { (short)(1000 * (i % 4) + 50 * (i / 4)), (short)(700 * i), 0 }, (short)(i + 1) };
    }

    sub.combatAttributes = &combat.list;
    mv.subAttr = &sub;
    mv.extraVars = &vars;
    ma.tunData = attrs;
    ma.auxAnimList = clips;
    ma.attackAttributesList = attack;
    body.modelList = models;
    raziel.object = kain.object = &body;
    raziel.matrix = kain.matrix = pose;
    kain.extraData = &mv;
    kain.data = &ma;
    kain.currentMainState = MONSTER_STATE_IDLE;
    kain.currentStreamUnitID = raziel.currentStreamUnitID = room;
    vars.teleportState = K_NO_TELEPORT;
    gameTrackerX.playerInstance = &raziel;
    clip = -1;
    clipFrames = fades = 0;
    debugRazielFlags2 = REAVER_BIT(REAVER_MATERIAL);
}

/* One blow in his charge, and all up to the next charge or his end. His answer. */
static int strike(unsigned long message, unsigned long data)
{
    static evMonsterHitData hit;
    int says;

    until(MONSTER_STATE_COMBAT);
    KAIN_Message(&kain, message, (message == STAB) ? data : (uintptr_t)&hit);
    says = (int)KAIN_Query(&kain, querySpecialInfo);
    CHECK((says == BLOCKED) || ((clip >= FIRST_CLIP) && (clip < FIRST_CLIP + 3)));

    while ((says != BEATEN) && (kain.currentMainState != MONSTER_STATE_PURSUE))
    {
        frame();
    }

    return says;
}

static int blow(int element)
{
    debugRazielFlags2 = REAVER_BIT(element);

    return strike(BLOW, 0);
}

static int stab(int element)
{
    debugRazielFlags2 = REAVER_BIT(element);

    return strike(STAB, (element == REAVER_FIRE) ? 0x20 : 0x1000);
}

static const int element[HITS] = { REAVER_SUNLIGHT, REAVER_WATER, REAVER_STONE, REAVER_FIRE, REAVER_SOUND };

/* the plan marker that he stands on */
static int place(void)
{
    int i;

    for (i = 0; i < MARKERS; i++)
    {
        if ((marker[i].pos.x == kain.position.x) && (marker[i].pos.y == kain.position.y))
        {
            return i;
        }
    }

    return -1;
}

static void check_order(const int order[HITS])
{
    static const unsigned long other[] = { BOLT, CLAWS, GLYPH, FORCE };
    int n, i;

    begin(HERE);

    for (n = 0; n < HITS; n++)
    {
        scenario = "his places are those of the round";
        until(MONSTER_STATE_COMBAT);
        CHECK(place() / 4 == n);

        scenario = "he blocks the plain blade, an element again, and all that is not the blade";
        CHECK((blow(REAVER_MATERIAL) == BLOCKED) && (blow(REAVER_SPIRIT) == BLOCKED));

        for (i = 0; i < n; i++)
        {
            CHECK(blow(element[order[i]]) == BLOCKED);
        }

        debugRazielFlags2 = REAVER_BIT(element[order[n]]);

        for (i = 0; i < COUNT(other); i++)
        {
            CHECK(strike(other[i], 0) == BLOCKED);
        }

        CHECK((vars.numHits == n) && (vars.tier == n));

        scenario = "a new element is a hit, and the fifth one ends the fight";
        CHECK(blow(element[order[n]]) == ((n < HITS - 1) ? COUNTED : BEATEN));
    }

    scenario = "after the last hit he stays, and does not fade";
    fades = 0;
    until(MONSTER_STATE_IDLE);

    for (i = 0; i < 900; i++)
    {
        frame();
    }

    CHECK((kain.currentMainState == MONSTER_STATE_IDLE) && (fades == 0) && (KAIN_Query(&kain, querySpecialInfo) == BEATEN));
}

static void check_all_orders(void)
{
    int order[HITS], n = 0, i, k, code, same;

    for (code = 0; code < 3125; code++)
    {
        for (i = 0, k = code, same = 0; i < HITS; i++, k /= HITS)
        {
            order[i] = k % HITS;
            same |= 1 << order[i];
        }

        if (same == (1 << HITS) - 1)
        {
            check_order(order);
            n++;
        }
    }

    CHECK(n == 120);
}

static void check_charges(void)
{
    static const int retail[] = { 50, 110, 170 };
    int n, frames, last = 1000;

    scenario = "he charges faster after each hit";
    begin(HERE);

    for (n = 0; n < HITS; n++)
    {
        until(MONSTER_STATE_COMBAT);
        frames = until(MONSTER_STATE_ATTACK);
        CHECK((frames < last) && (frames >= 100) && (frames <= 121));
        last = frames;
        blow(element[n]);
    }

    scenario = "in the Chronoplast he has the times of his own data, and any blow is a hit";
    begin(OTHER);

    for (n = 0; n < COUNT(retail); n++)
    {
        until(MONSTER_STATE_COMBAT);
        frames = until(MONSTER_STATE_ATTACK);
        CHECK(abs(frames - retail[n]) <= 1);
        CHECK(stab(REAVER_FIRE) == BLOCKED);            /* but no stab with Fire: the disc's own rule */
        CHECK(((n & 1) ? stab(REAVER_MATERIAL) : blow(REAVER_MATERIAL)) == ((n < 2) ? COUNTED : BEATEN));
    }

    fades = 0;
    until(MONSTER_STATE_IDLE);
    frame();
    CHECK(fades == 1);
    CHECK(returned[2] + returned[3] == 0);

    scenario = "without -uncut the arena has no rules of its own";
    uncut = 0;
    begin(HERE);
    until(MONSTER_STATE_COMBAT);
    CHECK(abs(until(MONSTER_STATE_ATTACK) - retail[0]) <= 1);
    CHECK((blow(REAVER_MATERIAL) == COUNTED) && (returned[2] == 0));
    uncut = 1;
}

static void check_new_fight(void)
{
    int before;

    scenario = "a broken boulder is back each time that he comes to a new place";
    begin(HERE);
    until(MONSTER_STATE_COMBAT);
    before = returned[2];
    CHECK((before > 0) && (returned[2] == returned[3]) && (returned[1] == 0));
    until(MONSTER_STATE_ATTACK);
    until(MONSTER_STATE_COMBAT);
    CHECK((returned[2] == before + 1) && (returned[3] == before + 1));

    scenario = "no boulder comes back where Raziel stands";
    raziel.position = (Position){ 3300, 200, 0 };
    until(MONSTER_STATE_ATTACK);
    until(MONSTER_STATE_COMBAT);
    CHECK((returned[2] == before + 1) && (returned[3] == before + 2));
    raziel.position = (Position){ 0, 0, 0 };

    scenario = "he keeps his hits while Raziel is in the next room, and a new Kain has none";
    CHECK(blow(REAVER_WATER) == COUNTED);
    until(MONSTER_STATE_COMBAT);
    raziel.currentStreamUnitID = OTHER;
    until(MONSTER_STATE_IDLE);
    raziel.currentStreamUnitID = HERE;
    CHECK((blow(REAVER_WATER) == BLOCKED) && (blow(REAVER_FIRE) == COUNTED));
    begin(HERE);
    CHECK((blow(REAVER_WATER) == COUNTED) && (blow(REAVER_FIRE) == COUNTED));
}

int main(void)
{
    check_all_orders();
    check_charges();
    check_new_fight();
    puts("PASS kain3 rules");

    return 0;
}
