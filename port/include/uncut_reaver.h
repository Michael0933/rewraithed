#ifndef PORT_UNCUT_REAVER_H
#define PORT_UNCUT_REAVER_H

#include "common.h"

/* -uncut: the elements of the Soul Reaver (port/src/uncut/uncut_reaver.c) */
enum
{
    REAVER_MATERIAL = 2,
    REAVER_SUNLIGHT,
    REAVER_WATER,
    REAVER_STONE,
    REAVER_FIRE,
    REAVER_SPIRIT,
    REAVER_SOUND,
    REAVER_FIRST = REAVER_SUNLIGHT,
    REAVER_LAST = REAVER_SOUND
};
/* the power of a hit by an element, which is its bit in MonsterVars.damageType */
enum
{
    PLAIN_POWER = 0x1000,   /* no element */
    DAMAGE_WATER = 0x10,
    DAMAGE_FIRE = 0x20,
    DAMAGE_SUNLIGHT = 0x40,
    DAMAGE_SOUND = 0x200,
    DAMAGE_STONE = 0x400,
    DAMAGE_SPIRIT = 0x800
};
#define REAVER_BIT(n) (1UL << ((n) + 9)) /* of a reaver in Raziel's abilities and debugRazielFlags2 */
#define BLADE_DAMAGE 12288  /* what one hit of the blade takes from MonsterVars.hitPoints */
#define SREAVR 22           /* objectAccess: the Reaver */
/* MonsterAttributes.whatAmI: all bosses have it, and nobody else */
#define WHAT_BOSS 0x10000
#define ABILITY_REAVER 0x8  /* of Raziel: he holds the Soul Reaver */
/* April's bit of Raziel's abilities. The release has no use for it */
#define ABILITY_AMPLIFIED_REAVER 0x200

/* 1 if Raziel has the amplified Reaver. It is lit at any health, has no element, and is red with a black core */
int port_uncut_reaver_amplifies(void);

/* the Reaver that a source or a script gives him: `type`, or the plain one in place of an element (RAZLIB.c) */
int port_uncut_reaver_type(int type);

/* 1 in the material realm, not during a shift. The Reaver has its spectral type from the start of
 * a shift, and MorphType is the new realm's only at its end. */
int port_uncut_in_material(void);

/* each frame: its colours, also when he has just got the ability */
void port_uncut_reaver_frame(void);

/* A scene takes Raziel: he has his shadow and his blade, also when he hung on a wall (RAZIEL.c) */
void port_uncut_reaver_in_scene(Instance *raziel);

/* Each hit on `target` kills: the amplified Reaver, but not on a boss */
int port_uncut_reaver_amplified(Instance *target);

/* the power of a hit (REAVER.c), and what it does to a monster (MONMSG.c, MONSTER.c, MONLIB.c) */
long port_uncut_reaver_power(long number, long power);
int port_uncut_reaver_hit(Instance *instance, evMonsterHitData *data, int *fatal, int *damage);
int port_uncut_bolt_shatters(Instance *instance, evMonsterHitData *data);

/* what a kill by a hit of this power does to the enemies near (port/src/uncut/uncut_reaver_blast.c) */
void port_uncut_reaver_blast(Instance *victim, long power);
/* the same for the amplified Reaver's execution, which sends no hit */
void port_uncut_reaver_execution(Instance *victim);

/* a death by Sound, from the hit to the shatter */
#define PORT_SOUND_DEATH_MS 1000
int port_uncut_sound_glyph(Instance *instance);
int port_uncut_sound_death(Instance *instance);
void port_uncut_sound_dying(Instance *instance);
int port_uncut_sound_shatters(Instance *instance);
void port_uncut_sound_end(Instance *instance);

/* the body of a victim of the Water Reaver (MON_Dead) */
int port_uncut_water_kill(Instance *instance);
void port_uncut_water_revives(Instance *instance);

/* how near Raziel must be to a source of an element (SENSES.c) */
PhysObInteractProperties *port_uncut_source_reach(PhysObInteractProperties *source);

void port_uncut_reaver_colors(Instance *reaver);

/* The colours of all Reavers, from the loaded object. A bolt can still fly when Raziel has no blade any more. */
ReaverTuneData *port_uncut_reaver_tune(void);

/* the colours of a bolt and of its impact (FX.c, port/src/uncut/uncut_reaver_bolt.c), and of no other object */
void port_uncut_bolt_sprite(Instance *bolt, FXParticle *emitter);
void port_uncut_bolt_ring(Instance *bolt, FXBlastringEffect *ring);

/* elements from the world (port/src/uncut/uncut_imbue.c). port_uncut_imbue does nothing
 * without the ability or a lit blade, or if the blade has the element. */
void port_uncut_imbue(int element);
void port_uncut_imbue_frame(Instance *player);
void port_uncut_imbue_strike(Instance *target);
int port_uncut_boulder_returns(const Intro *intro);

/* the pictures in the pause screen (HUD_Draw, port/src/uncut/uncut_reaver_icons.c) */
void port_uncut_reaver_hud(void);

#endif
