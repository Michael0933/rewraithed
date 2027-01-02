/*
 * -uncut: the balance of the glyphs (cost, range and energy), and what the
 * Sunlight Glyph does to an enemy.
 *
 * Sunlight only blinds a vampire, so it is cheap and short. Sound and Spirit kill,
 * so they cost the most. The other costs are those of the disc's glphicon.
 *
 * A pickup brings the energy of one cast. Sunlight is the first glyph, so it brings
 * four. The game's limit of 52 stays (UpdateEngagementList).
 *
 * The clip and the time of the blindness are the game's (MON_StunnedEntry,
 * ALUKA_StunnedEntry).
 *
 * Fixups call in from GLYPH.c (the cost and the range), SENSES.c (the pickup) and RAZIEL.c
 * (a loaded save). For Sunlight they call in from MONMSG.c, and from MONSTER.c for a blind
 * enemy that lands. The order of the menu is in uncut_spirit.c.
 */
#include "port_options.h"
#include "uncut_glyphs.h"
#include "uncut_reaver.h"
#include "uncut_spirit.h"

#include "Game/OBTABLE.h"

#define GLYPHS 8
#define SUNLIGHT_GLYPH 6
#define SUNLIGHT_ENERGY 4       /* of four casts */
#define STUNNED 0x100           /* MonsterVars.mvFlags, until the end of the time */

/* Raziel's ability for a glyph (_GlyphIsGlyphSet) */
#define GLYPH_ABILITY(glyph) (1UL << ((glyph) + 17))

/* the numbers of this port. 0: the disc's */
typedef struct
{
    signed char cost;
    short range;
} Balance;

static const Balance balance[GLYPHS] =
{
    {0, 6400},                  /* Force */
    {0, 0},                     /* Stone */
    {10, 9600},                 /* Sound */
    {4, 9600},                  /* Water */
    {0, 0},                     /* Fire */
    {1, 5120},                  /* Sunlight */
    {0, 0},                     /* plane shift */
    {16, PORT_SPIRIT_RADIUS},   /* Spirit */
};

static int choose(int ours, int discs)
{
    return ((ours != 0) && port_has_flag("-uncut")) ? ours : discs;
}

/* `costs` and `ranges` are the disc's, from the first glyph on. They have none for Spirit. */
int port_uncut_glyph_cost(const char *costs, int glyph)
{
    return choose(balance[glyph - 1].cost, costs[glyph - 1]);
}

int port_uncut_glyph_range(const short *ranges, int glyph)
{
    return choose(balance[glyph - 1].range, ranges[glyph - 1]);
}

/* what the pickups of all glyphs in `abilities` bring */
static int energy_of(unsigned long abilities)
{
    const GlyphTuneData *tune = (const GlyphTuneData *)((Object *)objectAccess[GLPHICON].object)->data;
    int sum = 0;
    int glyph;

    for (glyph = 1; glyph <= GLYPHS; glyph++)
    {
        if (abilities & GLYPH_ABILITY(glyph))
        {
            sum += (glyph == SUNLIGHT_GLYPH) ? SUNLIGHT_ENERGY : port_uncut_glyph_cost(tune->glyph_costs, glyph);
        }
    }

    return sum;
}

/* `energy` is what the disc's pickup of the glyph brings. */
int port_uncut_glyph_energy(unsigned long ability, int energy)
{
    return port_has_flag("-uncut") ? energy_of(ability) : energy;
}

/* A save can be older than our numbers: its Spirit Glyph brought nothing. `most`
 * is the save's maximum. It is at least what Raziel's glyphs bring now. */
int port_uncut_glyph_energy_max(unsigned long abilities, int most)
{
    int sum;

    if (!port_has_flag("-uncut"))
    {
        return most;
    }

    sum = energy_of(abilities);

    return (most > sum) ? most : sum;
}

int port_uncut_underground(const Instance *instance)
{
    return (instance->flags & 0x800) ||         /* not drawn */
        ((instance->halvePlane.flags & 1) && (instance->currentMainState == MONSTER_STATE_HIDE));
}

/* The next state of an enemy in the light, or 0: it notices nothing. The Fire Glyph
 * comes here too, for a creature that cannot burn (MON_DefaultMessageHandler). */
int port_uncut_sunlight(const Instance *instance, long message)
{
    if ((message != MSG_SUNLIGHT) || !port_has_flag("-uncut"))
    {
        return MONSTER_STATE_GENERALDEATH;
    }

    return port_uncut_underground(instance) ? 0 : MONSTER_STATE_STUNNED;
}

/* This enemy fell while it was blind, and it still is. The stun starts again on the
 * ground. A thrown one gets no second stun, or one cast could hold it without end. */
int port_uncut_lands_blind(const MonsterVars *mv)
{
    return (mv->previousMainState == MONSTER_STATE_FALL) && (mv->mvFlags & STUNNED) &&
        (mv->damageType == DAMAGE_SUNLIGHT) && port_has_flag("-uncut");
}
