/* An adult worshipper has two knives, and the game has 62 places for objects. WORSHIP.c and HUMAN.c make the knives when
 * he comes, and try again in each frame until he has them. The same with and without -uncut. */
#include "Game/INSTANCE.h"
#include "Game/OBTABLE.h"
#include "Game/PHYSOBS.h"
#include "Game/STATE.h"
#include "Game/MONSTER/HUMAN.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/MONSTER/MONTABLE.h"
#include "Game/MONSTER/WORSHIP.h"
#include "../common/check.h"

enum { KNIFE = 11, STAFF = 12, LEFT = 4, RIGHT = 7, MOST = 8 };
enum { NOT_DRAWN = 0x800, ASLEEP = 0x20000000 };        /* Instance.flags, flags2 */

GameTracker gameTrackerX;
GlobalSaveTracker *GlobalSave;
ObjectAccess objectAccess[32];
char monVersion[] = "fixture";

static InstancePool pool;
static Instance worshipper, weapon[MOST];
static MonsterVars mv;
static MonsterAttributes attributes;
static MonsterSubAttributes sub;
static MonsterAllegiances allegiances;
static Object body = { .name = "vlgra___" }, knife, staff;
static int weapons;

/* As INSTANCE_NewInstance: a new object needs a place */
Instance *INSTANCE_BirthObject(Instance *parent, Object *object, int model)
{
    CHECK((parent == &worshipper) && (object == ((mv.age == 0) ? &staff : &knife)) && (model == 0));

    if (pool.numFreeInstances == 0)
    {
        return NULL;
    }

    CHECK(weapons < MOST);
    pool.numFreeInstances--;
    weapon[weapons] = (Instance){ .object = object };

    return &weapon[weapons++];
}

intptr_t SetObjectData(int x, int y, int z, Instance *force, int node)
{
    CHECK((x == 0) && (y == 0) && (z == 0) && (force == &worshipper));
    return node;
}

/* PHYSOB's answer: the weapon is in his hand */
void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    CHECK(message == 0x800002);
    instance->ParentLinkNode = data;
    instance->LinkParent = &worshipper;
    instance->LinkSibling = worshipper.LinkChild;
    worshipper.LinkChild = instance;
}

void *MONTABLE_GetInitFunc(Instance *instance)
{
    CHECK(instance == &worshipper);
    return WORSHIP_Init;
}

void MON_DefaultInit(Instance *instance)
{
    CHECK(instance->currentMainState == -1);
    instance->currentMainState = MONSTER_STATE_IDLE;
}

void MON_CombatEntry(Instance *instance)
{
    CHECK(instance == &worshipper);
}

/* As MONAPI.c: it calls the function of his state, so he must have one */
void MonsterProcess(Instance *instance, GameTracker *gameTracker)
{
    (void)gameTracker;
    CHECK(instance->currentMainState != -1);
}

/* He comes into the game (MonsterInit) */
static void comes(int age, int places)
{
    weapons = 0;
    pool.numFreeInstances = places;
    mv = (MonsterVars){ .age = (char)age, .subAttr = &sub };
    worshipper = (Instance){ .object = &body, .data = &attributes, .extraData = &mv, .currentMainState = -1, .processFunc = (void *)MonsterProcess };
    WORSHIP_Init(&worshipper);
}

static void frame(void)
{
    worshipper.processFunc(&worshipper, &gameTrackerX);
}

static int in_hand(int segment)
{
    const Instance *held;
    int count = 0;

    for (held = worshipper.LinkChild; held != NULL; held = held->LinkSibling)
    {
        count += (held->ParentLinkNode == segment);
    }

    return count;
}

/* He is set up, seen, and has all of his weapons. Or he waits, hidden, with none of them */
static void check_him(int ready)
{
    const int adult = (mv.age != 0);

    CHECK((worshipper.currentMainState != -1) == ready);
    CHECK((weapons == (ready ? 1 + adult : 0)) && (in_hand(LEFT) == (ready && adult)) && (in_hand(RIGHT) == ready));
    CHECK((worshipper.processFunc == (void *)MonsterProcess) == ready);
    CHECK(!(worshipper.flags & NOT_DRAWN) == ready);
    CHECK(!(worshipper.flags2 & ASLEEP) == ready);
}

static void check_places(void)
{
    static const struct { const char *name; int age, free, later, needs; } row[] =
    {
        { "an adult, no place", 1, 0, 0, 2 }, { "an adult, one place", 1, 1, 0, 2 }, { "an adult, two places", 1, 2, 0, 2 }, { "an adult, many places", 1, 20, 0, 2 },
        { "an adult, no place, then one", 1, 0, 1, 2 }, { "an adult, one place, then one more", 1, 1, 1, 2 }, { "an adult, no place, then two", 1, 0, 2, 2 },
        { "a young one, no place", 0, 0, 0, 1 }, { "a young one, one place", 0, 1, 0, 1 }, { "a young one, no place, then one", 0, 0, 1, 1 }
    };
    int i, k;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        comes(row[i].age, row[i].free);
        check_him(row[i].free >= row[i].needs);

        for (k = 0; k < 3; k++)
        {
            frame();
            check_him(row[i].free >= row[i].needs);
        }

        pool.numFreeInstances += row[i].later;

        for (k = 0; k < 3; k++)
        {
            frame();
            check_him(row[i].free + row[i].later >= row[i].needs);
        }

        CHECK(pool.numFreeInstances == row[i].free + row[i].later - weapons);
    }
}

/* He lost both knives, and Raziel comes near: he draws one, also from the last place */
static void check_fight(void)
{
    static MonsterCombatAttributes combat = { .combatRange = 1000 };
    static MonsterIR enemy = { .distance = 500 };

    scenario = "a fight with empty hands and one place";
    sub.combatAttributes = &combat;
    comes(1, 2);
    worshipper.LinkChild = NULL;
    weapons = 0;
    pool.numFreeInstances = 1;
    mv.enemy = &enemy;
    WORSHIP_CombatEntry(&worshipper);
    CHECK((weapons == 1) && (in_hand(LEFT) == 1) && (worshipper.processFunc == (void *)MonsterProcess));
}

int main(void)
{
    static GlobalSaveTracker save;

    GlobalSave = &save;
    gameTrackerX.instancePool = &pool;
    objectAccess[KNIFE].object = &knife;
    objectAccess[STAFF].object = &staff;
    attributes.leftWeaponSegment = LEFT;
    attributes.rightWeaponSegment = RIGHT;
    sub.allegiances = &allegiances;
    check_places();
    check_fight();

    puts("PASS worshipper knives");

    return 0;
}
