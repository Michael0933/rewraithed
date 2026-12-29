/*
 * One cast of each glyph near each kind of monster, with and without -uncut.
 *
 * The ring (GLYPH.c), the messages (MONMSG.c) and the bosses are the game's
 * code. A boss answers the Spirit Glyph as he answers the release's glyphs, and
 * no glyph hurts him.
 */
#include <string.h>

#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/GLYPH.h"
#include "Game/INSTANCE.h"
#include "Game/OBTABLE.h"
#include "Game/PHYSICS.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/MONSTER/MONSTER.h"

#include "uncut_priestess.h"
#include "uncut_spirit.h"
#include "uncut_turel.h"
#include "../../common/check.h"

enum { GLYPHS = 7, SPIRIT = 8, HEALTH = 0x3000, NEAR_HIM = 3000, NOW = 100000 };
enum { NOTICES = 0x1000011, LAUGH_SFX = 385 };
enum { KAIN = 9 };                                      /* his row */
enum { VAMPIRE = 0x202, HUMAN = 0x4008, TUREL = 0x10402, PRIESTESS = 0x12008 };

GameTracker gameTrackerX;
Camera theCamera;
char monVersion[] = "fixture";

extern FXBlastringEffect *fx_blastring;
extern const MonsterFunctionTable KAIN_FunctionTable, RONINBSS_FunctionTable, ALUKABSS_FunctionTable;
extern const MonsterFunctionTable WALBOSS_FunctionTable, WALBOSB_FunctionTable, SKINBOS_FunctionTable;

typedef struct
{
    Instance instance;
    Object object;
    MonsterAttributes attributes;
    MonsterSubAttributes sub;
    MonsterVars vars;
    MATRIX matrix[2];
    int glyphs, notices, laughs, states;                /* what came to him, and his answers */
    unsigned long answered;                             /* the time of his last new state */
} Monster;

static Monster his, other;
static Instance raziel, glyph;
static InstanceList list;
static GlyphData menu;
static FXBlastringEffect ring;
static int uncut;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

static Monster *monster_of(const Instance *instance)
{
    CHECK((instance == &his.instance) || (instance == &other.instance));

    return (instance == &his.instance) ? &his : &other;
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    return (instance == &raziel) ? (query == queryWhatAmI) : instance->queryFunc(instance, query);
}

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if (instance == &raziel)
    {
        CHECK(message == 0x40008);                      /* what the cast costs */
    }
    else if (message == NOTICES)
    {
        monster_of(instance)->notices++;
    }
    else
    {
        monster_of(instance)->glyphs++;
        instance->messageFunc(instance, message, data);
    }
}

int INSTANCE_InPlane(Instance *instance, int plane)
{
    (void)instance;

    return plane == 0;
}

/* The new state, without its clips and its end. So this test does not show that Kain's
 * block (KAIN_HitEntry) lasts longer than the ring. */
void __wrap_MON_SwitchStateDoEntry(Instance *instance, enum MonsterState state)
{
    instance->currentMainState = state;
    monster_of(instance)->states++;
    monster_of(instance)->answered = gameTrackerX.currentMaterialTime;
}

unsigned long SOUND_Play3dSound(Position *position, int sfx, int pitch, int volume, int distance)
{
    (void)pitch; (void)volume; (void)distance;

    CHECK((sfx == LAUGH_SFX) && (position == &his.instance.position));
    his.laughs++;

    return 0;
}

Level *STREAM_GetLevelWithID(long id)
{
    static Terrain terrain;
    static Level level = { .terrain = &terrain };

    (void)id;

    return &level;
}

FXBlastringEffect *FX_DoBlastRing(Instance *instance, SVector *position, MATRIX *mat, int segment, int radius, int endRadius, int colorChangeRadius,
    int size1, int size2, int vel, int accl, int height1, int height2, int height3, long startColor, long endColor, int pred_offset, int lifeTime, int sortInWorld)
{
    (void)instance; (void)mat; (void)segment; (void)endRadius; (void)colorChangeRadius; (void)size1; (void)size2; (void)height1; (void)height2;
    (void)height3; (void)startColor; (void)endColor; (void)pred_offset; (void)lifeTime; (void)sortInWorld;
    ring = (FXBlastringEffect){ .position = *position, .radius = radius * 4096, .vel = vel, .accl = accl };

    return &ring;
}

#define NOTHING(name, ...) void name(__VA_ARGS__) { }
NOTHING(MON_MonsterGlow, Instance *instance, long color, int time, int in, int fade)
NOTHING(CriticalDampValue, long mode, short *source, short target, short *vel, short *accl, int smooth)
NOTHING(CAMERA_SetShake, Camera *camera, long shake, long scale)
NOTHING(PhysicsSetVelFromZRot, Instance *instance, short angle, long magnitude)
NOTHING(port_uncut_force_mark, Instance *instance, int speed)
static NOTHING(no_blood, Instance *instance, evFXHitData *data)

static const MonsterFunctionTable plain = { .damageEffectFunc = no_blood, .queryFunc = MonsterQuery, .messageFunc = MonsterMessage };

/* A letter for each glyph: Force, Stone, Sound, Water, Fire, Sunlight, and Spirit with -uncut. t thrown, p petrified, s stunned
 * or blind, D dies, b blocks, l laughs, n notices Raziel, '.' nothing. NULL: he is not in the game without -uncut. */
static const struct
{
    const char *name;
    const MonsterFunctionTable *table;                  /* NULL: the port's own */
    long whatAmI;
    unsigned char sun, fire, water, sound;              /* 1: weak to it */
    const char *answers[2];                             /* without and with -uncut */
} kind[] =
{
    { "a young vampire", &plain, VAMPIRE, 1, 1, 1, 1, { "tpssDD", "tpDsDsD" } },
    { "an older vampire", &plain, VAMPIRE, 0, 1, 1, 1, { "tpssDD", "tpDsDsD" } },
    { "an Aluka on land", &plain, 0x82, 1, 1, 0, 1, { "tpsnDD", "tpDnDsD" } },
    { "a human", &plain, HUMAN, 0, 1, 1, 0, { "tpnnDn", "tpnnDnD" } },
    { "Melchiah", &SKINBOS_FunctionTable, 0x10042, 0, 0, 0, 0, { "......", "......." } },
    { "Zephon", &WALBOSS_FunctionTable, 0x10102, 0, 0, 0, 0, { "......", "......." } },
    { "Zephon's legs", &WALBOSB_FunctionTable, 0x410002, 0, 0, 0, 0, { "......", "......." } },
    { "Rahab", &ALUKABSS_FunctionTable, 0x10082, 0, 0, 0, 0, { "llllll", "lllllll" } },
    { "Dumah", &RONINBSS_FunctionTable, 0x10202, 0, 0, 0, 0, { "......", "......." } },
    { "Kain", &KAIN_FunctionTable, 0x10002, 0, 0, 0, 0, { "bbbbbb", "bbbbbbb" } },
    { "Turel", NULL, TUREL, 0, 0, 0, 0, { NULL, ".....s." } },
    { "the Priestess", NULL, PRIESTESS, 0, 1, 1, 1, { NULL, "......." } }
};

static void put(Monster *monster, int row, int distance)
{
    static short tune[64];
    static long own[2][256];

    memset(monster, 0, sizeof(*monster));
    memset(own, 0, sizeof(own));
    monster->attributes = (MonsterAttributes){ .whatAmI = kind[row].whatAmI, .tunData = tune };
    monster->sub = (MonsterSubAttributes){ .sunVuln = kind[row].sun, .fireVuln = kind[row].fire, .waterVuln = kind[row].water, .soundVuln = kind[row].sound };
    monster->vars = (MonsterVars){ .subAttr = &monster->sub, .extraVars = own[monster == &other], .pathSlotID = -1, .hitPoints = HEALTH, .maxHitPoints = HEALTH };
    monster->object = (Object){ .data = &monster->attributes, .numAnims = 100, .relocModule = (void *)kind[row].table };

    if (kind[row].table == NULL)
    {
        port_uncut_turel_bind(&monster->object);
        port_uncut_priestess_bind(&monster->object);
        CHECK(monster->object.relocModule != NULL);
    }

    monster->instance = (Instance){ .object = &monster->object, .data = &monster->attributes, .extraData = &monster->vars, .matrix = monster->matrix,
        .oldMatrix = monster->matrix, .currentMainState = MONSTER_STATE_COMBAT, .position = { .x = distance }, .next = list.first };
    monster->instance.queryFunc = ((MonsterFunctionTable *)monster->object.relocModule)->queryFunc;
    monster->instance.messageFunc = ((MonsterFunctionTable *)monster->object.relocModule)->messageFunc;
    monster->matrix[0].t[0] = distance;
    list.first = &monster->instance;
}

/* from the cast until the ring is gone, 30 frames in a second */
static void cast(int number)
{
    int frame;

    menu.selectedGlyph = number;
    GlyphTrigger();

    for (frame = 0; (frame == 0) || (fx_blastring != NULL); frame++)
    {
        CHECK(frame < 100);
        _GlyphGenericProcess(&glyph, 0, 0);

        if (number != SPIRIT)
        {
            ring.vel += ring.accl;
            ring.radius += ring.vel;
        }

        /* the monsters' states read their messages so, also Kain's fight and the Priestess' walk */
        MON_DefaultQueueHandler(&his.instance);
        MON_DefaultQueueHandler(&other.instance);
        gameTrackerX.currentMaterialTime += 33;
    }
}

static char answer(const Monster *monster)
{
    switch (monster->instance.currentMainState)
    {
    case MONSTER_STATE_COMBAT:
        return (monster->laughs != 0) ? 'l' : (monster->notices != 0) ? 'n' : '.';
    case MONSTER_STATE_HIT:
        return 'b';
    case MONSTER_STATE_STUNNED:
        return 's';
    case MONSTER_STATE_PETRIFIED:
        return 'p';
    case MONSTER_STATE_THROWN:
        return 't';
    }

    CHECK(monster->instance.currentMainState == MONSTER_STATE_GENERALDEATH);

    return 'D';
}

static void start(void)
{
    static Object object = { .numAnims = 231 }, menuObject;     /* 231: April's cast is there */
    static GlyphTuneData tune;
    int i;

    for (i = 0; i < COUNT(tune.glyph_range); i++)
    {
        tune.glyph_range[i] = 6000;
    }

    menuObject.data = &tune;
    raziel = (Instance){ .instanceID = 1, .object = &object };
    glyph = (Instance){ .object = &menuObject, .extraData = &menu, .parent = &raziel };
    list = (InstanceList){ 0 };
    gameTrackerX = (GameTracker){ .playerInstance = &raziel, .instanceList = &list, .timeMult = 4096, .currentMaterialTime = NOW };
    gameTrackerX.gameData.asmData.MorphTime = 1000;
}

static void test_each(void)
{
    static const int numbers[GLYPHS] = { 1, 2, 3, 4, 5, 6, SPIRIT };
    int row, i;

    for (row = 0; row < COUNT(kind) * 2; row++)
    {
        const char *expected = kind[row / 2].answers[row & 1];

        uncut = row & 1;
        scenario = kind[row / 2].name;

        for (i = 0; (expected != NULL) && (expected[i] != 0); i++)
        {
            start();
            put(&other, 0, -NEAR_HIM);                  /* a vampire on Raziel's other side */
            put(&his, row / 2, NEAR_HIM);
            cast(numbers[i]);

            if (answer(&his) != expected[i])
            {
                fprintf(stderr, "glyph %d, uncut %d: '%c', not '%c'\n", numbers[i], uncut, answer(&his), expected[i]);
            }

            CHECK((answer(&his) == expected[i]) && (answer(&other) == kind[0].answers[uncut][i]));

            if (kind[row / 2].whatAmI & 0x10000)
            {
                /* the Spirit Glyph's ring comes to him two times: as it starts, and as it passes him */
                CHECK((his.glyphs == ((numbers[i] == SPIRIT) ? 2 : 1)) && (his.states <= 1) && (his.laughs <= 1));
                CHECK((his.vars.hitPoints == HEALTH) && (his.instance.petrifyValue == 0) && (his.instance.position.z == 0));
            }
        }
    }
}

/* The Spirit Glyph's ring starts at its range and closes in. A boss answers one time, wherever he is in it, and as it starts. */
static void test_ring(void)
{
    static const struct { const char *name; int away, height; char answer; } at[] =
    {
        { "Kain beside Raziel", 200, 0, 'b' }, { "at the edge of the ring", 6650, 0, 'b' }, { "outside", 6670, 0, '.' },
        { "as high as it goes", NEAR_HIM, 5599, 'b' }, { "too high", NEAR_HIM, 5600, '.' }
    };
    int i;

    uncut = 1;

    for (i = 0; i < COUNT(at); i++)
    {
        scenario = at[i].name;
        start();
        put(&other, 0, -NEAR_HIM);
        put(&his, KAIN, at[i].away);
        his.matrix[0].t[2] = at[i].height;
        cast(SPIRIT);
        CHECK((answer(&his) == at[i].answer) && (his.states == (at[i].answer == 'b')) && (his.vars.hitPoints == HEALTH));
        CHECK((his.states == 0) || (his.answered == NOW));
        CHECK(answer(&other) == 'D');
    }
}

int main(void)
{
    test_each();
    test_ring();
    puts("PASS boss_glyphs");

    return 0;
}
