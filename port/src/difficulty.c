/*
 * Difficulty (the launcher's QoLs window, "Difficulty" group): three
 * percentages, each 100 for the game as it was.
 *
 * "Damage taken" (damageTaken): every hit Raziel takes, in either realm
 * (LoseHealth: the attacks of enemies, from ATTACK.c, SWIM.c and SPIDER.c),
 * and every drain (DrainHealth: water in the Material Realm, and the 0x40006
 * messages of sunlight, fire and the like) is scaled. Called at the start of
 * both (fixups); healing through them, a negative amount, is left alone.
 *
 * "Enemy health" (enemyHealth): instead of the enemies' hit points, which are
 * kept in a short at 8.8 fixed point and set from their combat attributes in
 * several places (MON_ProcessIntro, MON_SetDefaults, the 0x1000016 message),
 * the damage they take is scaled by its inverse, at the one place they take
 * it (MON_TakeDamage, fixup): at 200% every enemy needs twice the blows to be
 * stunned. What kills outright (sunlight, water, impaling, devouring) sets
 * their hit points directly and is not changed.
 *
 * "Health drain" (healthDrain): the slow loss of health in the Material
 * Realm (ProcessHealth, PlayerData->healthMaterialRate), 0 for none. The
 * per-frame amount is small, so the remainder is carried to the next frame.
 *
 * An easier setting (below 100%) keeps achievements off (achievements.c).
 */
#include "common.h"

#include "settings.h"

int port_difficulty_easier(void)
{
    return (port_settings.damageTaken < 100) || (port_settings.enemyHealth < 100) || (port_settings.healthDrain < 100);
}

/* HEALTH.c's LoseHealth and DrainHealth, before anything else */
int port_difficulty_damage(int amount)
{
    if ((amount <= 0) || (port_settings.damageTaken == 100))
    {
        return amount;
    }

    return (int)(((long long)amount * port_settings.damageTaken) / 100);
}

/* MONLIB.c's MON_TakeDamage, before the hit points are lowered */
int port_difficulty_enemy_damage(int damage)
{
    int scaled;

    if ((damage <= 0) || (port_settings.enemyHealth == 100) || (port_settings.enemyHealth <= 0))
    {
        return damage;
    }

    scaled = (int)(((long long)damage * 100) / port_settings.enemyHealth);

    /* a blow always does something */
    return (scaled > 0) ? scaled : 1;
}

/* HEALTH.c's ProcessHealth: the Material Realm's drain for this frame (a
 * negative change of health; anything else passes as it is) */
int port_difficulty_drain(int change)
{
    static int remainder;
    int total;

    if ((change >= 0) || (port_settings.healthDrain == 100))
    {
        remainder = 0;
        return change;
    }

    total = change * port_settings.healthDrain + remainder;
    remainder = total % 100;

    return total / 100;
}
