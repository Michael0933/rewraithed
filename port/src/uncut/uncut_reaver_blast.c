/*
 * -uncut: what a kill by the Reaver does to the enemies near.
 *
 *  - Sunlight:      the flash blinds vampires, as the Sunlight Glyph does. Humans notice Raziel.
 *  - Stone:         the shatter turns them to stone, as the Stone Glyph does.
 *  - The amplified: the victim explodes, as in the release's execution. That hurts as much as one
 *                   hit of the blade, and stuns. The execution itself does the same.
 *
 * No prototype has the first two. A magazine of March 1999 describes them.
 *
 * Each enemy near gets the game's own messages (MON_DefaultMessageHandler). The blast never
 * sends a hit of the Reaver, so it cannot start another blast.
 *
 * Called from port_uncut_reaver_hit (uncut_reaver.c), MON_Petrified (MONSTER.c, fixup) and
 * MON_DefaultMessageHandler (MONMSG.c, fixup).
 */
#include "uncut_glyphs.h"
#include "uncut_reaver.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/MATH3D.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "port_options.h"

#include <stdlib.h>

#define BLAST_RADIUS    2560                    /* four crates, half the Sunlight Glyph's */
#define BLAST_HEIGHT    (BLAST_RADIUS * 7 / 8)  /* the glyphs' rule (Glyph_Broadcast) */
#define RING_SPEED      (256 << 12)             /* in a frame of 30 in a second, as the glyphs' */
#define EXPLOSION_SFX   48                      /* a shatter, as loud as in Raziel's execution clip */
#define EXPLOSION_VOLUME 125

#define ENEMIES         0xA                     /* whatAmI: vampires and humans */
#define EXECUTED        0x1000                  /* Instance.flags2: its own cry in place of the shatter's sound (MON_KillMonster) */

static int is_near(Instance *enemy, const Instance *victim)
{
    long what = INSTANCE_Query(enemy, queryWhatAmI);

    return (enemy != victim) && (what & ENEMIES) && !(what & WHAT_BOSS) && (enemy->matrix != NULL) &&
        INSTANCE_InPlane(enemy, gameTrackerX.gameData.asmData.MorphType) && !port_uncut_underground(enemy) &&
        (abs(enemy->position.z - victim->position.z) < BLAST_HEIGHT) &&
        (MATH3D_veclen2(enemy->position.x - victim->position.x, enemy->position.y - victim->position.y) <= BLAST_RADIUS);
}

static void blast(Instance *victim, long power, long color)
{
    Instance *enemy;
    MATRIX mat;

    MATH3D_SetUnityMatrix(&mat);
    FX_DoBlastRing(NULL, (SVector *)&victim->position, &mat, -1, 1, BLAST_RADIUS, BLAST_RADIUS * 3 / 4, 320, 416, RING_SPEED, 0,
                   -256, 0, 256, color, 0, 0, -1, 0);

    for (enemy = gameTrackerX.instanceList->first; enemy != NULL; enemy = enemy->next)
    {
        if (!is_near(enemy, victim))
        {
            continue;
        }

        switch (power)
        {
        case DAMAGE_SUNLIGHT:
            INSTANCE_Post(enemy, MSG_SUNLIGHT, 0);
            break;
        case DAMAGE_STONE:
            INSTANCE_Post(enemy, MSG_STONE, 0);
            break;
        default:
            INSTANCE_Post(enemy, 0x1000000, SetMonsterHitData(gameTrackerX.playerInstance, NULL, BLADE_DAMAGE, 0, 0));
            INSTANCE_Post(enemy, 0x1000023, 1);     /* a stun */
        }
    }
}

/* Raziel's clip has the sound, and the game gives the victim its cry */
void port_uncut_reaver_execution(Instance *victim)
{
    if (port_uncut_reaver_amplified(victim))
    {
        blast(victim, PLAIN_POWER, port_uncut_reaver_tune()->materialInnerGlowColor);   /* its red edge */
    }
}

/* `power` is that of the hit that killed `victim` */
void port_uncut_reaver_blast(Instance *victim, long power)
{
    if (!port_has_flag("-uncut"))
    {
        return;
    }

    switch (power)
    {
    case DAMAGE_SUNLIGHT:
        blast(victim, power, 0xFFFFFF);
        break;
    case DAMAGE_STONE:
        blast(victim, power, 0xA0A0A0);
        break;
    case PLAIN_POWER:
        if (!port_uncut_reaver_amplified(victim) || (((MonsterAttributes *)victim->data)->shatterList == NULL))
        {
            break;
        }

        ((MonsterVars *)victim->extraData)->damageType = DAMAGE_STONE;
        victim->flags2 |= EXECUTED;
        SOUND_Play3dSound(&victim->position, EXPLOSION_SFX, 0, EXPLOSION_VOLUME, 16000);
        port_uncut_reaver_execution(victim);
    }
}
