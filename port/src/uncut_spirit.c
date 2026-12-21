/*
 * -uncut: the Spirit Glyph of the April 14, 1999 prototype, the eighth glyph
 * of the menu, after the plane shift glyph.
 *
 * It is always known and costs nothing, as April's glyphs. Its green ring
 * starts 10752 units away and closes in on him. The first sweep strikes each
 * monster and human inside it. A victim flashes green, writhes, then falls at
 * the first AGONY loop point, as in the February 4, 1999 prototype. When the
 * ring passes a victim, its soul flies to Raziel.
 *
 * Fixups call in from GLYPH.c (the menu and the ring). MONMSG.c and
 * MON_GeneralDeath call in for the strike and the soul. SOUL_SoulSuck calls
 * in for the flight. MON_DeadEntry, MON_Dead and MON_GetSaveInfo call in for
 * the corpse. Glyph numbers are July's. The Spirit Glyph is 8, and its cast
 * and ring post 0x80008.
 */
#include "uncut_spirit.h"
#include "Game/INSTANCE.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/GAMEPAD.h"
#include "Game/RAZIEL/RAZLIB.h"
#include "Game/SAVEINFO.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"

#include <stdio.h>

extern GameTracker gameTrackerX;
void GainHealth(int data);

int port_has_flag(const char *name);  /* pc_main.c */

#define SPIRIT_GLYPH    8
#define SPIRIT_ABILITY  (1 << (SPIRIT_GLYPH + 17))

int port_cut_spirit_on(void);  /* uncut_content.c: the debug menu's switch */

static int uncut = -1;

static int uncut_flag(void)
{
    if (uncut < 0)
    {
        uncut = port_has_flag("-uncut");

        if (uncut)
        {
            printf("[rewraithed] -uncut: the Spirit Glyph (glyph menu, after the plane shift glyph)\n");
        }
    }

    return uncut;
}

static int spirit_enabled(void)
{
    return uncut_flag() && port_cut_spirit_on();
}

/* glyphs in the menu, and the turn from one to the next */
int port_uncut_glyphs(void)
{
    return spirit_enabled() ? SPIRIT_GLYPH : 7;
}

int port_uncut_glyph_step(void)
{
    return spirit_enabled() ? (4096 / SPIRIT_GLYPH) : 585;
}

/* the Spirit Glyph's bit among Raziel's glyphs: known (_GlyphIsGlyphSet)
 * and usable (queryGlyphStatus) */
long port_uncut_spirit_ability(void)
{
    return spirit_enabled() ? SPIRIT_ABILITY : 0;
}

/* Material milliseconds from the ring trigger, the clock of monster timers.
 * The souls arrive two 30 Hz ticks after the ring closes. */
enum
{
    SPIRIT_RING_SPEED = 256,
    SPIRIT_RING_SLOWING_HALVES = 1,
    SPIRIT_RING_TIME = 1462,
    SPIRIT_SOUL_TIME = SPIRIT_RING_TIME + 67,
    SPIRIT_END_TIME = SPIRIT_RING_TIME + 134,
    SPIRIT_SUCTION_SEGMENT = 15,
};

/* The ring's message data: the cast serial, shifted, and what the ring does. */
#define SPIRIT_STRIKE    1
#define SPIRIT_EXTRACT   2
#define SPIRIT_SERIALS   (1UL << 29)

/* Unused MonsterVars.auxFlags bits. A save keeps SPIRIT_COLLECTED, set on a
 * body whose soul arrived before the body was dead. */
#define SPIRIT_COLLECTED 0x04000000UL
#define SPIRIT_FLIGHT    0x02000000UL

static struct
{
    unsigned long serial;
    long player_id;
    unsigned long start;
    int feedback;
} cast;

/* Milliseconds since the trigger, or -1 when no Spirit cast is live. */
static int spirit_time(void)
{
    Instance *player = gameTrackerX.playerInstance;
    unsigned long elapsed = gameTrackerX.currentMaterialTime - cast.start;

    if (cast.player_id == 0 || player == NULL || player->instanceID != cast.player_id ||
        !spirit_enabled() || gameTrackerX.gameData.asmData.MorphType != 0 ||
        gameTrackerX.gameData.asmData.MorphTime != 1000 || elapsed > SPIRIT_END_TIME)
    {
        return -1;
    }

    return (int)elapsed;
}

/* A new cast ends the last one. */
void port_uncut_spirit_begin(void)
{
    Instance *player = gameTrackerX.playerInstance;

    cast.player_id = 0;
    if (player == NULL || !spirit_enabled())
    {
        return;
    }

    if (++cast.serial >= SPIRIT_SERIALS)
    {
        cast.serial = 1;
    }

    cast.player_id = player->instanceID;
    cast.start = gameTrackerX.currentMaterialTime;
    cast.feedback = 0;
}

/* The other glyphs' ring speed (FX_ContinueBlastRing): 256 units per 30 Hz
 * tick, 0.5 less each tick. After n ticks the radius is 10752 - 256n +
 * n(n - 1)/4. Material time gives it, so the frame rate does not change it.
 * -1: no live cast. */
int port_uncut_spirit_radius(void)
{
    int elapsed = spirit_time();
    long long ticks;
    long long radius;

    if (elapsed < 0)
    {
        return -1;
    }

    ticks = (long long)elapsed * 30 * 4096 / 1000;
    radius = (long long)PORT_SPIRIT_RADIUS * 4096 - SPIRIT_RING_SPEED * ticks +
             SPIRIT_RING_SLOWING_HALVES * ticks * (ticks - 4096) / (4 * 4096);
    return radius > 0 ? (int)radius : 0;
}

/* The message data for a monster or human `dist` from the centre, or 0. The
 * first sweep strikes each one inside the ring. Then the ring strikes and
 * extracts each one it passes. */
long port_uncut_spirit_broadcast(int dist, int old_dist, int radius, int radius_old)
{
    long data = 0;

    if (radius_old > PORT_SPIRIT_RADIUS && dist < radius_old)
    {
        data = SPIRIT_STRIKE;
    }
    if (dist >= radius && old_dist < radius_old)
    {
        data = SPIRIT_STRIKE | SPIRIT_EXTRACT;
    }

    return (data != 0) ? (long)(cast.serial << 2) | data : 0;
}

static int spirit_human(const Instance *instance)
{
    return ((const MonsterAttributes *)instance->data)->whatAmI & 0x8;
}

/* The ring's 0x80008 to a monster or human. A strike starts its death state.
 * An extraction births its linked soul, which flies to Raziel. */
void port_uncut_spirit_hit(Instance *instance, long data)
{
    /* No knockback, but SLUAGH_DeathEntry reads the last hit. */
    static evMonsterHitData hit = {NULL, NULL, 100, 10, 0};
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    Instance *soul;
    MonsterVars *soul_vars;
    int elapsed = spirit_time();

    if (elapsed < 0 || ((unsigned long)data >> 2) != cast.serial || mv == NULL || (instance->flags & 0x20))
    {
        return;
    }

    if (!(mv->mvFlags & 0x200) && instance->currentMainState != MONSTER_STATE_GENERALDEATH &&
        instance->currentMainState != MONSTER_STATE_DEAD &&
        instance->currentMainState != MONSTER_STATE_IMPALEDEATH &&
        instance->currentMainState != MONSTER_STATE_TERRAINIMPALEDEATH)
    {
        hit.sender = gameTrackerX.playerInstance;
        /* The Sunlight Glyph's flash (MONMSG.c, 0x80006) in green. No blood,
         * and no burning: that comes with damage type 0x40. */
        MON_MonsterGlow(instance, PORT_SPIRIT_COLOR, 70, 10, 20);

        mv->damageType = 0x800;
        mv->messageData = &hit;
        MON_SwitchState(instance, MONSTER_STATE_GENERALDEATH);
    }
    else if (instance->currentMainState != MONSTER_STATE_GENERALDEATH || mv->damageType != 0x800)
    {
        return;
    }

    /* Scripted links and failed allocations take the normal death path. */
    if (!(data & SPIRIT_EXTRACT) || mv->soulID != 0 || mv->soulJuice <= 0 ||
        (spirit_human(instance) && mv->soulJuice < 4))
    {
        return;
    }

    MON_BirthSoul(instance, 1);
    if (mv->soulID == 0)
    {
        return;
    }

    soul = INSTANCE_Find(mv->soulID);
    if (soul == NULL)
    {
        mv->soulID = 0;
        return;
    }

    soul_vars = (MonsterVars *)soul->extraData;
    if (spirit_human(instance))  /* HUMAN_DeadEntry's soul energy */
    {
        soul_vars->soulJuice /= 4;
        if (soul_vars->soulJuice > 4096)
        {
            soul_vars->soulJuice = 4096;
        }
    }

    MON_SwitchState(soul, MONSTER_STATE_GRABBED);
    /* Its body sphere would push Raziel away when it reaches him. */
    MON_TurnOffBodySpheres(soul);
    soul_vars->auxFlags |= SPIRIT_FLIGHT;
    soul_vars->generalTimer = cast.serial;
    soul_vars->generalTimer2 = elapsed;
    soul->flags2 |= 0x80;  /* a far soul keeps flying */
}

int port_uncut_spirit_body_collected(Instance *instance)
{
    return (((MonsterVars *)instance->extraData)->auxFlags & SPIRIT_COLLECTED) != 0;
}

void port_uncut_spirit_body_cleanup(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;

    if ((mv->auxFlags & SPIRIT_COLLECTED) && (mv->mvFlags & 0x200))
    {
        mv->auxFlags &= ~SPIRIT_COLLECTED;

        /* HUMAN_DeadEntry fades a human and births its mana. */
        if (!spirit_human(instance))
        {
            MON_SoulSucked(instance);
        }
    }
}

static short spirit_advance_axis(short from, short to, int step, int remaining)
{
    return (short)(from + ((long long)(to - from) * step) / remaining);
}

int port_uncut_spirit_soul(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    Instance *player = gameTrackerX.playerInstance;
    Instance *body;
    int elapsed;
    int previous;
    Position destination;

    /* Each frame of SOUL_SoulSuck. Other souls, such as Sluagh, use the
     * engine's suction. */
    if (!(mv->auxFlags & SPIRIT_FLIGHT))
    {
        return 0;
    }

    PurgeMessageQueue(&mv->messageQueue);
    if (gameTrackerX.timeMult == 0 || gameTrackerX.gameMode == 6 || (gameTrackerX.streamFlags & 0x100000))
    {
        return 1;
    }

    elapsed = spirit_time();
    previous = (int)mv->generalTimer2;
    if (mv->generalTimer != cast.serial)
    {
        elapsed = -1;
    }
    if (elapsed >= previous)
    {
        int remaining = SPIRIT_SOUL_TIME - previous;
        int step = elapsed - previous;

        destination = player->position;
        if (player->matrix != NULL && player->anim.modelData != NULL &&
            player->anim.modelData->numSegments > SPIRIT_SUCTION_SEGMENT)
        {
            const MATRIX *mouth = &player->matrix[SPIRIT_SUCTION_SEGMENT];
            destination.x = (short)mouth->t[0];
            destination.y = (short)mouth->t[1];
            destination.z = (short)mouth->t[2];
        }

        /* Move by the fraction of the time left. The last step lands exactly. */
        if (remaining > step)
        {
            instance->position.x = spirit_advance_axis(instance->position.x, destination.x, step, remaining);
            instance->position.y = spirit_advance_axis(instance->position.y, destination.y, step, remaining);
            instance->position.z = spirit_advance_axis(instance->position.z, destination.z, step, remaining);
            mv->generalTimer2 = elapsed;
            return 1;
        }

        instance->position = destination;
    }

    instance->flags2 &= ~0x80;
    mv->auxFlags &= ~SPIRIT_FLIGHT;
    mv->generalTimer = 0;
    body = INSTANCE_Find(mv->soulID);
    if (body != NULL && !(body->flags & 0x20) && body->extraData != NULL &&
        ((MonsterVars *)body->extraData)->soulID == instance->introUniqueID)
    {
        MonsterVars *body_vars = (MonsterVars *)body->extraData;

        if (elapsed < previous)
        {
            /* The cast ended: the soul becomes a normal linked soul. */
            MON_TurnOnBodySpheres(instance);
            MON_SwitchState(instance, MONSTER_STATE_IDLE);
            return 1;
        }

        body_vars->soulJuice = 0;
        body_vars->soulID = 0;
        body_vars->auxFlags |= SPIRIT_COLLECTED;
        port_uncut_spirit_body_cleanup(body);

        /* The devour messages need Raziel's devour state. */
        if (gameTrackerX.debugFlags2 & 0x800)
        {
            GainHealth(mv->soulJuice);
            razSetPlayerEventHistory(0x1000);
        }

        if (!cast.feedback)
        {
            cast.feedback = 1;
            SOUND_Play3dSound(&instance->position, 8, -0x1C2, 0x50, 0xDAC);
            GAMEPAD_Shock1(0x80, 0x5000);
        }
    }

    SAVE_DeleteInstance(instance);
    MON_KillMonster(instance);
    return 1;
}
