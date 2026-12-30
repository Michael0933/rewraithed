/*
 * -uncut: the elements of the Soul Reaver, from the April 14, 1999 prototype.
 *
 * The release has the numbers and the debug flags of all eight Reavers, but only
 * Spectral (1), Material (2) and Fire (6) do anything. Here each element has its own
 * hit, the same for the blade and the bolt:
 *
 *  - Sunlight (3): burns a stunned monster to death. Else a hard hit.
 *  - Water (4):    the same, for monsters that water hurts. Nothing to others.
 *                  The body stays dead on dry land. The release's own death by water
 *                  needs water for that.
 *  - Stone (5):    turns a monster to stone. A stunned one shatters.
 *  - Fire (6):     burns a monster to death.
 *  - Spirit (7):   kills in agony. The soul flies into the blade (uncut_spirit.c).
 *  - Sound (8):    a vampire holds its ears until it shatters. Nothing to humans.
 *
 * The Sound Glyph kills as the Sound Reaver does.
 *
 * With the "Amplified" ability of April's debug menu each hit kills, but not a boss.
 * The victim explodes (uncut_reaver_blast.c, also for the enemies near a kill by Sunlight and Stone).
 * Triangle is the release's execution again (StateHandlerDecodeHold, ATTACK.c).
 * April lost the ability in a hit that also hurts. Here Raziel has it for good after the
 * third Kain fight (uncut_kain3_scene.c). The blade is then red with a black core, as the disc
 * still has it. It is lit at any health and takes no other element. The spectral blade stays.
 *
 * April's models for the bolts of Water and Stone are not on the disc. Their bolts
 * look like the plain force. uncut_reaver_bolt.c has the colours of the others.
 *
 * Called from SoulReaverInit, SoulReaverCollide and CollideReaverProjectile
 * (REAVER.c), MON_DefaultMessageHandler (MONMSG.c), MON_Petrified,
 * MON_GeneralDeathEntry, MON_GeneralDeath, MON_Dead and MON_CleanUp (MONSTER.c),
 * MON_KillMonster (MONLIB.c) and ALUKA_Message (aluka.c).
 * Raziel's side is UpdateEngagementList (SENSES.c), razReaverOn and razReaverImbue (RAZLIB.c),
 * the health (HEALTH.c), and RazielPost (RAZIEL.c). All are fixups. uncut_imbue.c has each frame of it.
 */
#include "uncut_reaver.h"
#include "uncut_spirit.h"
#include "Game/DEBUG.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/OBTABLE.h"
#include "Game/SOUND.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/RAZIEL/RAZLIB.h"
#include "port_options.h"

#define SOURCE_ELEMENTS 0x1B8   /* 1 << number, without Fire (6) */
/* an unused MonsterVars.auxFlags bit. A save keeps it, and a revival clears it */
#define WATER_KILL      0x00200000UL

int port_uncut_reaver_amplifies(void)
{
    return port_has_flag("-uncut") && (INSTANCE_Query(gameTrackerX.playerInstance, queryRazielAbilities) & ABILITY_AMPLIFIED_REAVER);
}

int port_uncut_in_material(void)
{
    return (gameTrackerX.gameData.asmData.MorphType == 0) && (gameTrackerX.gameData.asmData.MorphTime == 1000);
}

int port_uncut_reaver_type(int type)
{
    return ((type > REAVER_MATERIAL) && port_uncut_reaver_amplifies()) ? REAVER_MATERIAL : type;
}

int port_uncut_reaver_amplified(Instance *target)
{
    return port_uncut_reaver_amplifies() && !(INSTANCE_Query(target, queryWhatAmI) & WHAT_BOSS);
}

/* `power` is the release's, which has only the plain and the Fire Reaver */
long port_uncut_reaver_power(long number, long power)
{
    static const short elements[REAVER_LAST + 1] =
    {
        [REAVER_SUNLIGHT] = DAMAGE_SUNLIGHT, [REAVER_WATER] = DAMAGE_WATER, [REAVER_STONE] = DAMAGE_STONE,
        [REAVER_SPIRIT] = DAMAGE_SPIRIT, [REAVER_SOUND] = DAMAGE_SOUND
    };

    if (port_has_flag("-uncut") && (number <= REAVER_LAST) && (elements[number] != 0))
    {
        return elements[number];
    }

    return power;
}

/* A monster's answer to a hit (0x100001F, 0x1000021), as in April. The power is the
 * element. Returns 0 for the release's own answer. */
int port_uncut_reaver_hit(Instance *instance, evMonsterHitData *data, int *fatal, int *damage)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    MonsterAttributes *ma = (MonsterAttributes *)instance->data;
    int stunned = (mv->mvFlags & 0x10) != 0;

    if (!port_has_flag("-uncut"))
    {
        return 0;
    }

    *fatal = port_uncut_reaver_amplified(instance);

    switch (data->power)
    {
    case DAMAGE_WATER:
        if (mv->subAttr->waterVuln == 0)
        {
            break;          /* only an amplified hit kills it */
        }
        /* fall through */
    case DAMAGE_SUNLIGHT:
        *fatal |= stunned;

        if (!*fatal)
        {
            *damage = BLADE_DAMAGE;
        }

        break;
    case DAMAGE_STONE:
        *fatal |= stunned;

        if (!*fatal && (instance->petrifyValue == 0))
        {
            MON_SwitchState(instance, MONSTER_STATE_PETRIFIED);

            instance->petrifyValue = 4096;

            /* the last blow of the Stone Glyph's cast (Raziel's keylist 113) */
            SOUND_Play3dSound(&instance->position, 50, 0, 120, 3500);
        }

        break;
    case DAMAGE_SPIRIT:     /* the blade takes its soul */
        port_uncut_spirit_reaver(instance);
        /* fall through */
    case DAMAGE_FIRE:
        *fatal = 1;
        break;
    case DAMAGE_SOUND:
        *fatal |= (ma->whatAmI & 0x2) != 0;
        break;
    default:
        if (!*fatal)
        {
            return 0;
        }
    }

    /* the death's knockback reads the hit */
    if (*fatal)
    {
        mv->messageData = data;

        if (data->power == DAMAGE_WATER)
        {
            mv->auxFlags |= WATER_KILL;
        }

        port_uncut_reaver_blast(instance, data->power);
    }

    return 1;
}

/* The Water Reaver killed this enemy. The release revives a death by water when the body is
 * not in water (MON_Dead). April had no such rule. */
int port_uncut_water_kill(Instance *instance)
{
    return (((MonsterVars *)instance->extraData)->auxFlags & WATER_KILL) != 0;
}

/* Its soul comes back to the body (MON_Dead): the steam is a loop, and would not end */
void port_uncut_water_revives(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;

    if (port_uncut_water_kill(instance) && (mv->effect != NULL))
    {
        SndEndLoop((unsigned long)mv->effect);

        mv->effect = NULL;
    }
}

int port_uncut_bolt_shatters(Instance *instance, evMonsterHitData *data)
{
    return port_uncut_reaver_amplified(instance) || (port_has_flag("-uncut") && (data->power != PLAIN_POWER));
}

/* April's death by Sound (MON_GeneralDeathEntry). Humans have no clip for it, and
 * die as from a plain blow. */
int port_uncut_sound_death(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;

    if (!port_has_flag("-uncut") || !(((MonsterAttributes *)instance->data)->whatAmI & 0x2))
    {
        return 0;
    }

    MON_PlayAnim(instance, MONSTER_ANIM_DEAF, 2);

    mv->causeOfDeath = MONSTER_CAUSEOFDEATH_SOUND;
    mv->generalTimer = MON_GetTime(instance) + PORT_SOUND_DEATH_MS;

    instance->xAccl = 0;
    instance->yAccl = 0;
    instance->xVel = 0;
    instance->yVel = 0;

    return 1;
}

/* The Sound Glyph kills each monster that is weak to it, as in April
 * (MON_DefaultMessageHandler). Only vampires are, and the Priestess, who ignores it.
 * The glyph's own tones sound, so its victim has no hit, and thus no tones. */
int port_uncut_sound_glyph(Instance *instance)
{
    if (!port_has_flag("-uncut"))
    {
        return 0;
    }

    ((MonsterVars *)instance->extraData)->messageData = NULL;

    return 1;
}

/* One tone of the Sound Glyph's blast: its handle, or 0. The low half of a handle is
 * the number of its sound, so an old value in the field is not one. */
static unsigned long tone(Instance *instance, unsigned long handle, int sfx, int pitch, int volume)
{
    if ((handle & 0xFFFF) != (unsigned long)sfx)
    {
        return SOUND_Play3dSound(&instance->position, sfx, pitch, volume, 3500);
    }

    if (SOUND_Update3dSound(&instance->position, handle, pitch, volume, 3500) == 0)
    {
        SndEndLoop(handle);

        return 0;
    }

    return handle;
}

/* Each frame of a death by Sound: the two tones of the glyph's blast (ProcessEffects,
 * RAZIEL.c) fade until the shatter. They are loops. `effect` and `effectTimer`,
 * which this death does not use, have their handles. */
void port_uncut_sound_dying(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    int left = (int)(mv->generalTimer - MON_GetTime(instance));
    int volume = (left > 0) ? 120 * left / PORT_SOUND_DEATH_MS : 0;

    if (mv->messageData == NULL)
    {
        return;     /* the glyph killed it */
    }

    mv->effect = (void *)tone(instance, (unsigned long)mv->effect, 19, 1000, volume);
    mv->effectTimer = tone(instance, mv->effectTimer, 20, 1030, volume);
}

/* The enemy goes (MON_CleanUp) */
void port_uncut_sound_end(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;

    if ((mv->causeOfDeath == MONSTER_CAUSEOFDEATH_SOUND) && (mv->messageData != NULL) && port_has_flag("-uncut"))
    {
        SndEndLoop((unsigned long)mv->effect);
        SndEndLoop(mv->effectTimer);

        mv->effect = NULL;
        mv->effectTimer = 0;
    }
}

int port_uncut_sound_shatters(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;

    return (mv->causeOfDeath == MONSTER_CAUSEOFDEATH_SOUND) && port_has_flag("-uncut") && (mv->generalTimer < MON_GetTime(instance));
}

/* The release still has a source of Water (tower1) and one of Sunlight (skinnr1).
 * They are 159 and 609 above the floor, but their reach is 128. Raziel gets the reach
 * of the release's fires, and more height. The object keeps its own numbers, because
 * a monster in that zone dies (MONSENSE_SenseInstance). */
PhysObInteractProperties *port_uncut_source_reach(PhysObInteractProperties *source)
{
    static PhysObInteractProperties own;

    if (!(source->conditions & SOURCE_ELEMENTS) || !port_has_flag("-uncut"))
    {
        return source;
    }

    own = *source;
    own.engageXYDistance = 500;
    own.engageZMinDelta = -640;
    own.engageZMaxDelta = 640;
    own.engageYCone = 120;
    own.engageZCone = 90;

    return &own;
}

ReaverTuneData *port_uncut_reaver_tune(void)
{
    return ((Object *)objectAccess[SREAVR].object)->data;
}

static unsigned long *color(Instance *reaver, int part, int number)
{
    ReaverTuneData *tune = (ReaverTuneData *)reaver->data;

    /* the glow, the blade, and the glow of the blade */
    return &((part == 0) ? &tune->spectralGlowColor : (part == 1) ? &tune->spectralInnerColor : &tune->spectralInnerGlowColor)[number - 1];
}

/* the disc's colours of the plain blade, and of the enhanced one, which is the Spirit Reaver's number */
static unsigned long disc_color[2][3];

/* The release has a dark red placeholder for each of these elements in the Reaver's
 * tune data (0xBBGGRR). The glow is April's. April's blade was blue for each Reaver.
 * Here it has a pale core and a glow of its own colour, as the Fire Reaver has. The
 * lightning around Raziel's arm has the colours of the blade. */
void port_uncut_reaver_colors(Instance *reaver)
{
    static const unsigned long april[REAVER_LAST + 1][3] = {
        /*      glow      blade     blade glow */
        [REAVER_SUNLIGHT] = {0x089691, 0xE0F0F0, 0x10F0F0},     /* yellow */
        [REAVER_WATER]    = {0x721F18, 0xF0D0C0, 0xF04030},     /* blue */
        [REAVER_STONE]    = {0x808080, 0xE0E0E0, 0xA0A0A0},     /* grey */
        [REAVER_SPIRIT]   = {0x2D852F, 0xD0F0D0, 0x40F040},     /* green */
        [REAVER_SOUND]    = {0x721050, 0xF0C0E0, 0xF020A0},     /* purple */
    };
    int n, k;

    if (!port_has_flag("-uncut") || (reaver == NULL) || (reaver->data == NULL))
    {
        return;
    }

    /* the object can be the one that has April's colours already */
    for (k = 0; (k < 3) && (*color(reaver, 0, REAVER_SPIRIT) != april[REAVER_SPIRIT][0]); k++)
    {
        disc_color[0][k] = *color(reaver, k, REAVER_MATERIAL);
        disc_color[1][k] = *color(reaver, k, REAVER_SPIRIT);
    }

    for (n = REAVER_FIRST; n <= REAVER_LAST; n++)
    {
        for (k = 0; (k < 3) && (n != REAVER_FIRE); k++)     /* the Fire Reaver has its own */
        {
            *color(reaver, k, n) = april[n][k];
        }
    }
}

void port_uncut_reaver_frame(void)
{
    Instance *blade = port_uncut_blade();
    int amplifies = port_uncut_reaver_amplifies(), k;

    if (!port_has_flag("-uncut") || (blade == NULL) || (blade->data == NULL))
    {
        return;
    }

    for (k = 0; k < 3; k++)
    {
        *color(blade, k, REAVER_MATERIAL) = disc_color[amplifies][k];
    }

    if (amplifies && (debugRazielFlags2 > REAVER_BIT(REAVER_MATERIAL)))
    {
        razReaverImbue(REAVER_MATERIAL);
    }
}

#define HAS_SHADOW      0x40    /* Instance.flags2 */

/* On a wall the game takes both away, and gives them back only when he leaves it himself (SPIDER.c) */
void port_uncut_reaver_in_scene(Instance *raziel)
{
    if (port_has_flag("-uncut") && !(raziel->flags2 & HAS_SHADOW))
    {
        raziel->flags2 |= HAS_SHADOW;
        razReaverBladeOn();
    }
}
