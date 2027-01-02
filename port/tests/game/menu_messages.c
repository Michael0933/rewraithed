/* The open glyph menu stops the monsters, and Raziel goes on. What a monster was told as the menu opened is still right when
 * it shuts (port/src/menu_messages.c). The game's real messages, their ring, and the loop over the instances. */
#include "../common/check.h"
#include "Game/INSTANCE.h"
#include "Game/STATE.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/MONSTER/MONSENSE.h"

#include <string.h>

GameTracker gameTrackerX;

enum { MENU_OPEN = 0x100000, GOES_ON = 0x40000 /* Object.oflags */, ALARM = 0x1000011, HIT = 0x1000000, SOUL_SUCK = 0x1000009, POWER = 20000, RING = 4096 };

static Instance raziel, glyph, monster, caller;
static InstanceList list = { .first = &monster };
static MonsterVars vars;
static long told;               /* the message of this scenario */
static int opens, shuts, tells; /* frames */
static int feet;                /* frames from one step of Raziel to the next */
static int reads;
static Instance *enemy;
static int damage, state;

int port_game_ticks(long *accumulator)
{
    (void)accumulator;
    return 1;
}

int VOICEXA_IsPlayingOrPaused(void)
{
    return 0;
}

MonsterIR *MONSENSE_FindIR(MonsterVars *mv, Instance *instance)
{
    CHECK((mv == &vars) && (instance == &raziel));
    return NULL;
}

MonsterIR *MONSENSE_SetEnemy(Instance *instance, Instance *newenemy)
{
    CHECK(instance == &monster);
    enemy = newenemy;
    return NULL;
}

int MON_TakeDamage(Instance *instance, int damageAmount, int type)
{
    CHECK((instance == &monster) && (type == 256));
    damage = damageAmount;
    return 0;
}

void MON_SwitchState(Instance *instance, enum MonsterState newState)
{
    CHECK(instance == &monster);
    state = newState;
}

static uintptr_t is_raziel(Instance *instance, unsigned long query)
{
    (void)instance;
    return (query == queryWhatAmI) ? 1 : 0;
}

static void tell(void)
{
    if ((int)gameTrackerX.frameCount != tells)
    {
        return;
    }

    switch (told)
    {
    case ALARM:
        INSTANCE_Post(&monster, ALARM, SetMonsterAlarmData(&raziel, &raziel.position, 2));
        break;
    case HIT:
        INSTANCE_Post(&monster, HIT, SetMonsterHitData(&raziel, NULL, POWER, 0, 0));
        break;
    case SOUL_SUCK:
        INSTANCE_Post(&monster, SOUL_SUCK, SetMonsterSoulSuckData(&raziel, 100, 200, 300));
        break;
    }
}

static void process_caller(Instance *instance, GameTracker *gameTracker)
{
    (void)instance, (void)gameTracker;

    if (told == ALARM)
    {
        tell();
    }
}

/* MonsterProcess, without the monster's state */
static void process_monster(Instance *instance, GameTracker *gameTracker)
{
    (void)gameTracker;

    reads += (vars.messageQueue.Head != vars.messageQueue.Tail);
    MON_DefaultQueueHandler(instance);
    vars.mvFlags &= ~0x41;
}

/* EnlargeGlyphMenu and ShrinkGlyphMenu */
static void process_glyph(Instance *instance, GameTracker *gameTracker)
{
    const int frame = (int)gameTrackerX.frameCount;

    (void)instance, (void)gameTracker;

    gameTrackerX.streamFlags = ((frame >= opens) && (frame < shuts)) ? MENU_OPEN : 0;
}

/* What he makes as he stands: his ground test in each frame, and the ends of his clips */
static void process_raziel(Instance *instance, GameTracker *gameTracker)
{
    int i;

    (void)gameTracker;

    SetPhysicsGravityData(288, 128, 0, 0, 0, 2896);

    for (i = 0; ((gameTrackerX.frameCount % feet) == 0) && (i < 6); i++)
    {
        SetAnimationControllerDoneData(instance, 51 + i, 8, 2);
    }
}

static void frames_until(int end)
{
    while ((int)gameTrackerX.frameCount <= end)
    {
        INSTANCE_ProcessFunctions(&list);

        if (told != ALARM)
        {
            tell();             /* a collision comes after the instances */
        }

        gameTrackerX.frameCount++;
    }
}

static void heard(void)
{
    CHECK(reads == 1);
    CHECK((told == SOUL_SUCK) ? (state == MONSTER_STATE_GRABBED) : (enemy == &raziel));
    CHECK((told != HIT) || ((damage == POWER) && (state == MONSTER_STATE_HIT)));
}

static void forget(void)
{
    enemy = NULL;
    reads = damage = 0;
    state = -1;
}

/* The message comes in frame `at` of the menu, which is open for `frames`. The monster reads it when the menu shuts. */
static void menu_opens(const char *name, long message, int at, int frames, int rate)
{
    scenario = name;
    told = message;
    feet = (rate == 60) ? 24 : 12;
    opens = (int)gameTrackerX.frameCount + 3;
    tells = opens + at;
    shuts = opens + frames;
    forget();

    frames_until(shuts - 1);
    CHECK(reads == 0);

    frames_until(shuts + 1);
    heard();
}

static void waits_in_the_menu(void)
{
    static const struct { const char *name; long id; } messages[] = { { "an alarm", ALARM }, { "a hit", HIT }, { "a drawn soul", SOUL_SUCK } };
    static const int times[] = { 2, 300, 20000 };
    int i, j, rate, start;

    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            for (rate = 30; rate <= 60; rate += 30)
            {
                for (start = 0; start < 9; start++)
                {
                    /* each time the game's ring is at another place, and the menu opens again soon */
                    menu_opens(messages[i].name, messages[i].id, 0, times[j], rate);
                }
            }
        }
    }
}

static void comes_in_the_last_frame(void)
{
    menu_opens("a hit in the last frame", HIT, 299, 300, 60);
    menu_opens("a soul in the last frame", SOUL_SUCK, 299, 300, 30);
}

/* Blocks of an odd size that do not fit at the end: each one is whole, and the last ones stay as they were */
static void end_of_the_ring(void)
{
    enum { BLOCKS = 200, SIZE = 301, KEPT = RING / 304 - 1 };
    char *block[BLOCKS];
    char *low;
    int i, j;

    scenario = "the end of the ring";
    gameTrackerX.streamFlags = MENU_OPEN;
    gameTrackerX.frameCount++;
    CIRC_Alloc(4);
    gameTrackerX.frameCount++;

    for (i = 0; i < BLOCKS; i++)
    {
        block[i] = CIRC_Alloc(SIZE);
        CHECK(((uintptr_t)block[i] % 4) == 0);
        memset(block[i], i, SIZE);

        for (j = (i < KEPT) ? 0 : i - KEPT + 1; j <= i; j++)
        {
            CHECK((block[j][0] == (char)j) && (block[j][SIZE - 1] == (char)j));
        }
    }

    for (low = block[0], i = 0; i < BLOCKS; i++)
    {
        low = (block[i] < low) ? block[i] : low;
    }

    for (i = 0; i < BLOCKS; i++)
    {
        CHECK((block[i] + SIZE) <= (low + RING));
    }

    gameTrackerX.streamFlags = 0;
}

int main(void)
{
    static Object hero = { .oflags = GOES_ON }, other;
    static MonsterAllegiances allegiances;
    static MonsterSenses senses = { .alarmRadius = 30000 };
    static MonsterSubAttributes sub = { .allegiances = &allegiances, .senses = &senses };
    static MonsterAttributes attributes = { .whatAmI = 8 };

    vars.subAttr = &sub;
    monster = (Instance){ .flags = 0x100000, .object = &other, .data = &attributes, .extraData = &vars, .messageFunc = (void *)MonsterMessage, .processFunc = (void *)process_monster, .next = &caller };
    caller = (Instance){ .flags = 0x100000, .object = &other, .processFunc = (void *)process_caller, .next = &glyph };
    glyph = (Instance){ .flags = 0x100000, .object = &hero, .processFunc = (void *)process_glyph, .next = &raziel };
    raziel = (Instance){ .flags = 0x100000, .object = &hero, .queryFunc = (void *)is_raziel, .processFunc = (void *)process_raziel };
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.instanceList = &list;
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    gameTrackerX.frameCount = 1;

    waits_in_the_menu();
    comes_in_the_last_frame();
    end_of_the_ring();

    return 0;
}
