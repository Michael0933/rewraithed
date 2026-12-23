/*
 * Difficulty (difficulty.c): the scaling of Raziel's damage and of the
 * Material Realm's drain, and the damage enemies take through MONLIB.c's own
 * MON_TakeDamage (with its fixup).
 */
#include "common.h"
#include "Game/MONSTER/MONLIB.h"
#include "settings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "%d: %s\n", __LINE__, #expr); \
        abort(); \
    } \
} while (0)

PortSettings port_settings;

int port_difficulty_easier(void);
int port_difficulty_damage(int amount);
int port_difficulty_enemy_damage(int damage);
int port_difficulty_drain(int change);

static Instance monster;
static MonsterVars mv;
static MonsterSubAttributes subAttr;
static MonsterCombatAttributes combat;

/* MON_TakeDamage asks only with the falls' damage type */
uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    return 0;
}

static void set(int damage, int enemy, int drain)
{
    port_settings.damageTaken = damage;
    port_settings.enemyHealth = enemy;
    port_settings.healthDrain = drain;
}

/* the hit points left after one blow of 0x1000 on a monster with 0x3000 */
static int blow(int enemy)
{
    set(100, enemy, 100);
    mv.hitPoints = 0x3000;
    MON_TakeDamage(&monster, 0x1000, 0x100);

    return mv.hitPoints;
}

int main(void)
{
    int i, total;

    /* the original game */
    set(100, 100, 100);
    CHECK(!port_difficulty_easier());
    CHECK(port_difficulty_damage(4096) == 4096);
    CHECK(port_difficulty_drain(-37) == -37);

    /* damage taken */
    set(50, 100, 100);
    CHECK(port_difficulty_easier());
    CHECK(port_difficulty_damage(4096) == 2048);
    CHECK(port_difficulty_damage(-4096) == -4096);      /* healing is left alone */
    set(200, 100, 100);
    CHECK(!port_difficulty_easier());
    CHECK(port_difficulty_damage(40960) == 81920);

    /* the drain: none, and halved without losing the fractions */
    set(100, 100, 0);
    CHECK(port_difficulty_easier());
    CHECK(port_difficulty_drain(-37) == 0);
    CHECK(port_difficulty_drain(25) == 25);             /* a gain passes */
    set(100, 100, 50);
    for (i = 0, total = 0; i < 100; i++)
    {
        total += port_difficulty_drain(-3);
    }
    CHECK(total == -150);
    set(100, 100, 150);
    for (i = 0, total = 0; i < 100; i++)
    {
        total += port_difficulty_drain(-3);
    }
    CHECK(total == -450);

    /* enemy health, through the game's own MON_TakeDamage */
    monster.extraData = &mv;
    mv.subAttr = &subAttr;
    subAttr.combatAttributes = &combat;
    combat.hitPoints = 48;

    CHECK(blow(100) == 0x2000);
    CHECK(blow(200) == 0x2800);
    CHECK(blow(50) == 0x1000);
    CHECK(blow(150) == 0x3000 - 0xAAA);

    set(100, 200, 100);
    CHECK(port_difficulty_enemy_damage(1) == 1);        /* a blow always does something */
    CHECK(port_difficulty_easier() == 0);
    set(100, 50, 100);
    CHECK(port_difficulty_easier());

    /* still stunned at 0 */
    set(100, 50, 100);
    mv.hitPoints = 0x1000;
    CHECK(MON_TakeDamage(&monster, 0x800, 0x100) == 1);
    CHECK(mv.hitPoints == 0);

    puts("difficulty: ok");
    return 0;
}
