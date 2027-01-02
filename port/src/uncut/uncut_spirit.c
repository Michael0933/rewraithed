/*
 * -uncut: the Spirit Glyph of the April 14, 1999 prototype, and the order of the
 * glyph menu.
 *
 * Raziel gets it at the altar beyond the snow canyon (uncut_morlock_caves.c), as
 * in the February 16, 1999 prototype. Its green ring starts 6400 units away
 * and closes in on him. The first sweep strikes each monster and human
 * inside it. A victim flashes green, writhes and screams, then falls at the first
 * AGONY loop point, as in the February 4, 1999 prototype. A human falls at once, as
 * from the Fire Glyph. When the ring passes a victim, its soul flies to Raziel.
 * The soul of a victim of the Spirit Reaver (uncut_reaver.c) flies into the blade.
 * So does a free soul that the blade touches (uncut_imbue.c), and each soul of the
 * hunt in the Cathedral (uncut_last_rush.c), or it rises. A boss answers the glyph in his own code,
 * and gives no soul. The scripts of the Spirit Glyph's altar and the Spirit Forge use
 * the death and the flight too (port_uncut_spirit_script).
 *
 * Fixups call in from GLYPH.c (the menu and the ring), SENSES.c (the pickup)
 * and RAZIEL.c (the cast). MONMSG.c, MON_GeneralDeath and ALUKA_GeneralDeath (in
 * water) call in for the strike, the soul and the scream. SOUL_SoulSuck calls in
 * for the flight, and SOUL_Fade for a soul that nobody ate in the Priestess' hall.
 * MON_DeadEntry, MON_Dead and MON_GetSaveInfo call in for the corpse.
 * Glyph numbers are July's. The Spirit Glyph is 8, and its cast and ring post
 * 0x80008.
 */
#include "uncut_spirit.h"
#include "uncut_priestess.h"
#include "uncut_reaver.h"
#include "Game/FX.h"
#include "Game/G2/ANMG2ILF.h"
#include "Game/G2/INSTNCG2.h"
#include "Game/INSTANCE.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/GAMEPAD.h"
#include "Game/RAZIEL/RAZLIB.h"
#include "Game/SAVEINFO.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern GameTracker gameTrackerX;
void GainHealth(int data);

int port_has_flag(const char *name);  /* pc_main.c */

#define SPIRIT_GLYPH    8

/* April's cast, added to raziel.drm by uncut_spirit_cast.c */
#define SPIRIT_CAST_KEYLIST 230

static int spirit_enabled(void)
{
    static int told;
    Instance *player = gameTrackerX.playerInstance;
    int has_cast;

    if (!port_has_flag("-uncut") || player == NULL || player->object == NULL)
    {
        return 0;
    }

    has_cast = player->object->numAnims > SPIRIT_CAST_KEYLIST;

    if (!told)
    {
        told = 1;

        if (has_cast)
        {
            printf("[rewraithed] -uncut: the Spirit Glyph (glyph menu, after the Sound Glyph)\n");
        }
        else
        {
            printf("[rewraithed] -uncut: the Spirit Glyph is off: Raziel's object has no keylist %d\n", SPIRIT_CAST_KEYLIST);
        }
    }

    return has_cast;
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

/* The glyph of each menu slot, from right to left, in the order in which Raziel can
 * get them: Sunlight, Stone, Water, Fire, Force, Sound, Spirit. Then the plane
 * shift. Only the slots change: the glyphs keep July's numbers, bits and messages. */
static const signed char spirit_menu[SPIRIT_GLYPH] = {6, 2, 4, 5, 1, 3, SPIRIT_GLYPH, 7};

int port_uncut_slot_glyph(int slot)
{
    return spirit_enabled() ? spirit_menu[slot] : slot + 1;
}

static int glyph_slot(int glyph)
{
    int slot;

    for (slot = 0; spirit_enabled() && slot < SPIRIT_GLYPH; slot++)
    {
        if (spirit_menu[slot] == glyph)
        {
            return slot;
        }
    }

    return glyph - 1;
}

int port_uncut_glyph_rotation(int glyph)
{
    return glyph_slot(glyph) * port_uncut_glyph_step();
}

/* the glyph of the next slot to the left (way 1) or right (way -1) */
int port_uncut_glyph_turn(int glyph, int way)
{
    int slots = port_uncut_glyphs();

    return port_uncut_slot_glyph((glyph_slot(glyph) + way + slots) % slots);
}

long port_uncut_spirit_ability(void)
{
    return spirit_enabled() ? (INSTANCE_Query(gameTrackerX.playerInstance, queryRazielAbilities) & ABILITY_SPIRIT_GLYPH) : 0;
}

/* The prototype's pickup has the number of the first glyph. The game reads only 8
 * bits of a number, which are too few for an eighth glyph. */
unsigned long port_uncut_spirit_pickup(Instance *instance, unsigned long ability)
{
    return (port_has_flag("-uncut") && (strncmp(instance->object->name, "ispirit", 7) == 0)) ? ABILITY_SPIRIT_GLYPH : ability;
}

/* Material milliseconds from the ring trigger, the clock of monster timers.
 * The souls arrive two 30 Hz ticks after the ring closes. */
enum
{
    SPIRIT_RING_SPEED = 256,
    SPIRIT_RING_SLOWING_HALVES = 1,
    SPIRIT_RING_TIME = 854,     /* from PORT_SPIRIT_RADIUS to 0 (port_uncut_spirit_radius) */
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
#define SPIRIT_SCREAMED  0x01000000UL
#define SPIRIT_KEPT      0x00100000UL  /* the soul waits for a script */
#define SPIRIT_TOUCHED   0x00400000UL  /* the soul gives the blade its element */
#define SPIRIT_RISES     0x00200000UL  /* the soul flies up, to nobody */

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
        !spirit_enabled() || !port_uncut_in_material() || elapsed > SPIRIT_END_TIME)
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
    if (!spirit_enabled())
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
 * tick, 0.5 less each tick. After n ticks the radius is 6400 - 256n +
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

static void release_soul(Instance *instance, unsigned long serial, int elapsed);

static int is_dying(const Instance *instance)
{
    return (((const MonsterVars *)instance->extraData)->mvFlags & 0x200) || instance->currentMainState == MONSTER_STATE_GENERALDEATH ||
           instance->currentMainState == MONSTER_STATE_DEAD || instance->currentMainState == MONSTER_STATE_IMPALEDEATH ||
           instance->currentMainState == MONSTER_STATE_TERRAINIMPALEDEATH;
}

/* The ring's 0x80008 to a monster or human. A strike starts its death state.
 * An extraction births its linked soul, which flies to Raziel. */
void port_uncut_spirit_hit(Instance *instance, long data)
{
    /* No knockback, but SLUAGH_DeathEntry reads the last hit. */
    static evMonsterHitData hit = {NULL, NULL, 100, 10, 0};
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    int elapsed = spirit_time();

    if (elapsed < 0 || ((unsigned long)data >> 2) != cast.serial || mv == NULL || (instance->flags & 0x20))
    {
        return;
    }

    if (!is_dying(instance))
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

    if (data & SPIRIT_EXTRACT)
    {
        release_soul(instance, cast.serial, elapsed);
    }
}

/* A hit of the Spirit Reaver, which kills. */
void port_uncut_spirit_reaver(Instance *instance)
{
    MON_MonsterGlow(instance, PORT_SPIRIT_COLOR, 70, 10, 20);
    release_soul(instance, 0, 0);
}

/* `serial` is that of the cast, and `elapsed` its time. The serial 0 is the Reaver: the
 * soul flies to the blade. */
static void start_flight(Instance *soul, unsigned long serial, int elapsed)
{
    MonsterVars *soul_vars = (MonsterVars *)soul->extraData;

    MON_SwitchState(soul, MONSTER_STATE_GRABBED);
    /* Its body sphere would push Raziel away when it reaches him. */
    MON_TurnOffBodySpheres(soul);
    soul_vars->auxFlags |= SPIRIT_FLIGHT;
    soul_vars->generalTimer = serial;
    soul_vars->generalTimer2 = elapsed;
    soul_vars->effectTimer = gameTrackerX.currentMaterialTime;
    soul->flags2 |= 0x80;  /* a far soul keeps flying */
}

/* The body that a soul came from, or NULL when it is gone */
static Instance *soul_body(const Instance *soul)
{
    Instance *body = INSTANCE_Find(((MonsterVars *)soul->extraData)->soulID);

    return ((body != NULL) && !(body->flags & 0x20) && (body->extraData != NULL) &&
            (((MonsterVars *)body->extraData)->soulID == soul->introUniqueID)) ? body : NULL;
}

/* The soul leaves the body and flies to Raziel or to the blade (start_flight). */
static void release_soul(Instance *instance, unsigned long serial, int elapsed)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    Instance *soul;
    MonsterVars *soul_vars;

    /* Scripted links and failed allocations take the normal death path. */
    if (mv->soulID != 0 || mv->soulJuice <= 0 || (spirit_human(instance) && mv->soulJuice < 4))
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

    start_flight(soul, serial, elapsed);
}

/* A soul that Raziel or a Sluagh draws in is not free, nor is one that goes back to its
 * body (SOUL_Reanimate). */
static int is_free(const Instance *soul)
{
    return (soul->currentMainState != MONSTER_STATE_GRABBED) && (soul->currentMainState != MONSTER_STATE_DEAD) && !(soul->flags & 0x20);
}

/* The Reaver touched a soul. A soul whose body is gone is not taken, nor is one that only
 * the spectral realm shows (0x8000000). */
void port_uncut_spirit_touch(Instance *soul)
{
    if (is_free(soul) && !(soul->flags2 & 0x8000000) && (soul_body(soul) != NULL))
    {
        start_flight(soul, 0, 0);
        ((MonsterVars *)soul->extraData)->auxFlags |= SPIRIT_TOUCHED;
    }
}

void port_uncut_spirit_draw(Instance *soul)
{
    if (is_free(soul) && (port_uncut_lit_blade() != NULL))
    {
        soul->flags2 &= ~0x8000000;
        MORPH_SetupInstanceFlags(soul);
        start_flight(soul, 0, 0);
    }
}

void port_uncut_spirit_rise(Instance *soul)
{
    MonsterVars *mv = (MonsterVars *)soul->extraData;
    Instance *body;

    if (!is_free(soul))
    {
        return;
    }

    body = soul_body(soul);

    if (body != NULL)
    {
        MonsterVars *body_vars = (MonsterVars *)body->extraData;

        body_vars->soulJuice = 0;
        body_vars->soulID = 0;
        body_vars->damageTimer = MON_GetTime(body);     /* it dissolves now */
    }

    soul->flags2 &= ~0x8000000;
    MORPH_SetupInstanceFlags(soul);
    start_flight(soul, 0, 0);
    mv->auxFlags |= SPIRIT_RISES;
    mv->soulJuice = 0;
    soul->fadeValue = 0;
}

/* Each frame of a soul that rises, faster and faster. A shift ends it */
static void go_up(Instance *soul)
{
    enum { TIME = 2000, HEIGHT = 2600, FADES_FROM = 500 };
    MonsterVars *mv = (MonsterVars *)soul->extraData;
    const int elapsed = (int)(gameTrackerX.currentMaterialTime - mv->effectTimer), before = (int)mv->generalTimer2;

    if ((elapsed > TIME) || (elapsed < before) || !port_uncut_in_material())
    {
        MON_KillMonster(soul);
        return;
    }

    /* the heights of both frames are rounded, so no part is lost */
    soul->position.z += (short)((long long)HEIGHT * elapsed * elapsed / (TIME * TIME) - (long long)HEIGHT * before * before / (TIME * TIME));
    soul->fadeValue = (short)(MAX(elapsed - FADES_FROM, 0) * 4096 / (TIME - FADES_FROM));
    mv->generalTimer2 = elapsed;
}

/* A ring from `radius` that closes on the place, 14 units in each tick. The rings of the shared effects, which a
 * script can start, are too large for a camera near the altar. */
static void close_ring(const Position *place, int radius, short tilt_x, short tilt_y)
{
    SVECTOR tilt = { tilt_x, tilt_y, 0, 0 };
    MATRIX turn = { 0 };

    RotMatrix(&tilt, &turn);
    FX_DoBlastRing(NULL, (SVector *)place, &turn, -1, radius, 0, 240, 12, 24, -14 * 4096, 0, 0, 14, 28, 0x40FF40, 0, 0, -1, 1);
}

int port_uncut_spirit_script(Instance *instance, long number)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    const MonsterAttributes *attributes = (const MonsterAttributes *)instance->data;

    if (!port_has_flag("-uncut"))
    {
        return 0;
    }

    switch (number)
    {
    case SPIRIT_DEATH:
        if (!is_dying(instance))
        {
            MON_MonsterGlow(instance, PORT_SPIRIT_COLOR, -1, 0, 0);

            mv->soulJuice = 0;
            mv->damageType = 0x800;
            MON_SwitchState(instance, MONSTER_STATE_GENERALDEATH);
        }

        return 1;
    case SPIRIT_WAITS:
        if ((mv->auxFlags & SPIRIT_KEPT) && !(instance->flags2 & 0x8000000))
        {
            return 1;
        }

        /* a soul of a room starts in the spectral realm, also after a load (SOUL_Init) */
        instance->flags2 &= ~0x8000000;
        MORPH_SetupInstanceFlags(instance);
        MON_TurnOffBodySpheres(instance);

        /* The room can have hidden it in the spectral realm. That pauses its process
         * (message 0x40013), and .UNHIDE does not reach it in the material realm. */
        mv->mvFlags &= ~0x80000;

        /* The state in which something draws a soul in. Here nothing does
         * (port_uncut_spirit_soul), so it does not wander or fade. */
        mv->auxFlags |= SPIRIT_KEPT;
        MON_SwitchState(instance, MONSTER_STATE_GRABBED);
        return 1;
    case SPIRIT_TO_BLADE:
        mv->auxFlags &= ~SPIRIT_KEPT;

        if (port_uncut_lit_blade() != NULL)
        {
            start_flight(instance, 0, 0);
        }
        else
        {
            MON_KillMonster(instance);
        }

        return 1;
    case SPIRIT_GONE:
        if (!(mv->auxFlags & (SPIRIT_KEPT | SPIRIT_FLIGHT)))
        {
            MON_KillMonster(instance);
        }

        return 1;
    case SPIRIT_PRAYS:
        /* His own idle clip starts first. Then a human's is that of HUMAN_Idle near a Raziel whom he reveres.
         * The third idle clip of the Skinner is a crouch. */
        MON_SwitchStateDoEntry(instance, MONSTER_STATE_IDLE);
        MON_PlayAnimID(instance, spirit_human(instance) ? attributes->auxAnimList[0] : attributes->idleList[2].anim, 2);
        return 1;
    case SPIRIT_RINGS:
        close_ring(&instance->position, 330, -260, 220);
        close_ring(&instance->position, 420, 330, -120);
        return 1;
    }

    return 0;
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

/* --- the scream ---
 * INSTANCE.c reads mvFlags as PhysObData.Mode. Thus the burn flag (0x400000)
 * plays a victim's burning-only object sounds: the flames (sfx 46) and a
 * scream. A victim of Spirit, or of the Water or the Sound Reaver, plays the scream only.
 * Humans have no object sounds. */
#define FLAME_SFX      46
#define WATER_AGONY_MS 3000    /* MON_GeneralDeathEntry */

/* the object's burning-only periodic sound that is not the flames, or NULL */
static const ObjectPeriodicSound *spirit_scream(const Instance *instance)
{
    const unsigned char *data = instance->object->soundData;
    int count;
    int i;

    if (!(instance->object->oflags2 & 0x4) || data == NULL || data[0] != 190 || data[1] != 239)
    {
        return NULL;
    }

    count = data[2];
    data += 4;

    for (i = 0; i < count; i++)
    {
        int size = (data[0] == 0) ? 18 : 14;
        const ObjectPeriodicSound *sound = (const ObjectPeriodicSound *)data;

        if (data[0] == 0 && (sound->flags & 0x80) && sound->numSfxIDs != 0 &&
            ((const unsigned short *)(data + size))[0] != FLAME_SFX)
        {
            return sound;
        }

        data += size + 2 * data[1];
    }

    return NULL;
}

/* Each frame of MON_GeneralDeath. generalTimer holds the time of the strike, or
 * the end of a death by Sound or of the agony in water. */
void port_uncut_spirit_dying(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    const ObjectPeriodicSound *sound;
    const unsigned short *sfx;
    unsigned long strike = mv->generalTimer;
    int pitch;
    int volume;

    if (mv->causeOfDeath == MONSTER_CAUSEOFDEATH_SOUND && port_has_flag("-uncut"))
    {
        strike -= PORT_SOUND_DEATH_MS;
        port_uncut_sound_dying(instance);
    }
    else if (mv->causeOfDeath == MONSTER_CAUSEOFDEATH_WATER && port_uncut_water_kill(instance))
    {
        strike -= WATER_AGONY_MS;
    }
    else if (mv->causeOfDeath != MONSTER_CAUSEOFDEATH_SPIRIT)
    {
        return;
    }
    else if (spirit_human(instance) && (instance->flags2 & 0x10) && (spirit_time() >= 0))
    {
        /* His fall ends before the ring closes. He gives his soul now, as HUMAN_DeadEntry
         * would leave an ordinary one for the spectral realm. */
        release_soul(instance, cast.serial, spirit_time());
    }

    if (mv->auxFlags & SPIRIT_SCREAMED)
    {
        return;
    }

    sound = spirit_scream(instance);
    if (sound != NULL && MON_GetTime(instance) < strike + sound->initialDelay * 1000 / 30)
    {
        return;
    }

    mv->auxFlags |= SPIRIT_SCREAMED;
    if (sound == NULL)
    {
        return;
    }

    /* the variations of processPeriodicSound */
    sfx = (const unsigned short *)&sound[1];
    pitch = sound->pitch;
    volume = sound->maxVolume;
    if (sound->pitchVariation != 0)
    {
        pitch += sound->pitchVariation - rand() % (sound->pitchVariation * 2);
    }
    if (sound->maxVolVariation != 0)
    {
        volume += sound->maxVolVariation - rand() % (sound->maxVolVariation * 2);
    }

    SOUND_Play3dSound(&instance->position, sfx[(sound->numSfxIDs >= 2) ? rand() % sound->numSfxIDs : 0], pitch,
                      volume, sound->minVolDistance);
}

static short spirit_advance_axis(short from, short to, int step, int remaining)
{
    return (short)(from + ((long long)(to - from) * step) / remaining);
}

#define BLADE_SOUL_TIME   700
#define BLADE_SOUL_HEIGHT 200  /* along the blade, from Raziel's hand */

Instance *port_uncut_blade(void)
{
    Instance *held = (gameTrackerX.playerInstance != NULL) ? gameTrackerX.playerInstance->LinkChild : NULL;

    while (held != NULL && !(INSTANCE_Query(held, queryWhatAmI) & 0x20000))
    {
        held = held->LinkSibling;
    }

    return held;
}

const Instance *port_uncut_lit_blade(void)
{
    Instance *blade = port_uncut_blade();

    return (blade != NULL && blade->matrix != NULL && port_uncut_in_material() && (INSTANCE_Query(blade, queryReaverStatus) & 1)) ? blade : NULL;
}

/* A soul goes out of the game, and the body that it came from dissolves */
static void end_soul(Instance *soul, Instance *body)
{
    if (body != NULL)
    {
        MonsterVars *body_vars = (MonsterVars *)body->extraData;

        body_vars->soulJuice = 0;
        body_vars->soulID = 0;
        body_vars->auxFlags |= SPIRIT_COLLECTED;
        port_uncut_spirit_body_cleanup(body);
    }

    SAVE_DeleteInstance(soul);
    MON_KillMonster(soul);
}

/* The game has places for 62 objects. In the Priestess' hall each soul that nobody ate kept one, and a vampire's body
 * another. In the third wave the bolt of possession then had no place. */
int port_uncut_soul_ends(Instance *soul)
{
    Instance *body;

    if (!port_uncut_in_priestess_hall(soul))
    {
        return 0;
    }

    body = soul_body(soul);

    if (body != NULL)
    {
        ((MonsterVars *)body->extraData)->chance = 100;     /* no pickup (MON_BirthMana) */
    }

    end_soul(soul, body);
    return 1;
}

int port_uncut_spirit_soul(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    Instance *player = gameTrackerX.playerInstance;
    Instance *body;
    const Instance *blade = NULL;
    int to_blade = (mv->generalTimer == 0);
    int touched = (mv->auxFlags & SPIRIT_TOUCHED) != 0;
    int elapsed;
    int previous;
    Position destination;

    /* Each frame of SOUL_SoulSuck. Other souls, such as Sluagh, use the
     * engine's suction. */
    if (!(mv->auxFlags & SPIRIT_FLIGHT))
    {
        if (mv->auxFlags & SPIRIT_KEPT)
        {
            PurgeMessageQueue(&mv->messageQueue);
            return 1;
        }

        return 0;
    }

    PurgeMessageQueue(&mv->messageQueue);
    if (gameTrackerX.timeMult == 0 || gameTrackerX.gameMode == 6 || (gameTrackerX.streamFlags & 0x100000))
    {
        return 1;
    }

    if (mv->auxFlags & SPIRIT_RISES)
    {
        go_up(instance);
        return 1;
    }

    elapsed = spirit_time();
    previous = (int)mv->generalTimer2;
    if (to_blade)
    {
        blade = port_uncut_lit_blade();
        elapsed = (blade != NULL) ? (int)(gameTrackerX.currentMaterialTime - mv->effectTimer) : -1;
    }
    else if (mv->generalTimer != cast.serial)
    {
        elapsed = -1;
    }
    if (elapsed >= previous)
    {
        int remaining = (to_blade ? BLADE_SOUL_TIME : SPIRIT_SOUL_TIME) - previous;
        int step = elapsed - previous;

        destination = player->position;
        if (to_blade)
        {
            const MATRIX *hand = blade->matrix;
            destination.x = (short)(hand->t[0] + hand->m[0][2] * BLADE_SOUL_HEIGHT / 4096);
            destination.y = (short)(hand->t[1] + hand->m[1][2] * BLADE_SOUL_HEIGHT / 4096);
            destination.z = (short)(hand->t[2] + hand->m[2][2] * BLADE_SOUL_HEIGHT / 4096);
        }
        else if (player->matrix != NULL && player->anim.modelData != NULL &&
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
    mv->auxFlags &= ~(SPIRIT_FLIGHT | SPIRIT_TOUCHED);
    mv->generalTimer = 0;
    body = soul_body(instance);
    if ((elapsed < previous) && (to_blade || (body != NULL)))
    {
        /* The cast ended, or the blade is gone: the soul becomes a normal soul. */
        MON_TurnOnBodySpheres(instance);
        MON_SwitchState(instance, MONSTER_STATE_IDLE);
        return 1;
    }

    if (to_blade)
    {
        /* Raziel has nothing of it. The body of a human can be gone by now. The soul of a
         * victim gives no element: the blade can have a newer one. */
        SOUND_Play3dSound(&instance->position, 8, -0x1C2, 0x50, 0xDAC);
        if (touched)
        {
            port_uncut_imbue(REAVER_SPIRIT);
        }
    }

    if ((body != NULL) && !to_blade)
    {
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

    end_soul(instance, body);
    return 1;
}

/* --- the cast ---
 * Keylist 230 blends in over April's 4 frames (StateHandlerGlyphs). The
 * Sunlight Glyph's last step (keylist 37) ends it, as for the Fire and
 * Water Glyphs. */
#define APRIL_CAST_FRAMES 4

static VAnim cast_pose;
static SAnim cast_step;

SAnim *port_uncut_spirit_cast(Instance *player, SAnim *sound, SAnim *sunlight)
{
    SAnim *first = sound;
    SAnim *end = sunlight;
    int i;

    if (spirit_enabled() && player == gameTrackerX.playerInstance && sound != NULL && sound->anim != NULL &&
        end != NULL)
    {
        while (end->nextAnim != NULL)
        {
            end = end->nextAnim;
        }

        if (G2Instance_GetKeylist(player, SPIRIT_CAST_KEYLIST) != NULL)
        {
            cast_pose = *sound->anim;
            cast_pose.anim0 = cast_pose.anim1 = cast_pose.anim2 = SPIRIT_CAST_KEYLIST;
            cast_pose.frames = APRIL_CAST_FRAMES;

            cast_step = *sound;
            cast_step.anim = &cast_pose;
            cast_step.nextAnim = end;
            first = &cast_step;
        }
    }

    /* as razSwitchStringAnimation */
    if (player != NULL && first != NULL && first->anim != NULL)
    {
        for (i = 0; i < 3; i++)
        {
            razSwitchVAnim(player, i, first->anim, -1, -1);
        }

        G2Anim_SetSpeedAdjustment(&player->anim, first->speedAdjust);
    }

    return first;
}
