/*
 * -uncut: the balance of the glyphs (cost, range and energy), and what the
 * Sunlight Glyph does to an enemy.
 *
 * Sunlight only blinds a vampire, so it is cheap and short. Sound and Spirit kill,
 * so they cost the most. The energy of a pickup is enough for one cast. The game's
 * limit of 52 stays (UpdateEngagementList).
 *
 * The clip and the time of the blindness are the game's (MON_StunnedEntry,
 * ALUKA_StunnedEntry).
 *
 * Fixups call in from GLYPH.c (the cost and the range), SENSES.c (the pickup), RAZIEL.c (a
 * loaded save), MONMSG.c (Sunlight) and MONSTER.c (a blind enemy that lands).
 * uncut_files.c calls port_uncut_glyph_pickups at start-up. The order of the menu is
 * in uncut_spirit.c.
 */
#include "port_options.h"
#include "uncut_glyphs.h"
#include "uncut_image.h"
#include "uncut_spirit.h"

#include <stdio.h>
#include <stdlib.h>

#define GLYPHS 8
#define MSG_SUNLIGHT 0x80006    /* the glyph's message to the enemies near Raziel */
#define DAMAGE_SUNLIGHT 0x40    /* MonsterVars.damageType */
#define STUNNED 0x100           /* MonsterVars.mvFlags, until the end of the time */

/* Raziel's ability for a glyph (_GlyphIsGlyphSet) */
#define GLYPH_ABILITY(glyph) (1UL << ((glyph) + 17))

/* the numbers of this port. 0: the disc's */
typedef struct
{
    signed char cost, energy;
    short range;
} Balance;

static const Balance balance[GLYPHS] =
{
    {0, 0, 6400},                       /* Force */
    {0, 0, 0},                          /* Stone */
    {10, 10, 9600},                     /* Sound */
    {4, 0, 9600},                       /* Water */
    {0, 0, 0},                          /* Fire */
    {1, 4, 5120},                       /* Sunlight */
    {0, 0, 0},                          /* plane shift */
    {16, 16, PORT_SPIRIT_RADIUS},       /* Spirit */
};

/* what the disc's pickup of each glyph brings */
static unsigned char disc_energy[GLYPHS];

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

/* `energy` is what the disc's pickup of the glyph brings. */
int port_uncut_glyph_energy(unsigned long ability, int energy)
{
    int glyph;

    for (glyph = 1; glyph <= GLYPHS; glyph++)
    {
        if (ability == GLYPH_ABILITY(glyph))
        {
            return choose(balance[glyph - 1].energy, energy);
        }
    }

    return energy;
}

int port_uncut_glyph_pickups(unsigned char *(*read)(void *ctx, const char *path, long *size), void *ctx)
{
    /* by the glyph's number */
    static const char *const pickups[] = { "gforce", "gstone", "gsound", "gwater", "gfire", "gsnlght" };
    int all = 1;
    int i;

    for (i = 0; i < (int)(sizeof(pickups) / sizeof(pickups[0])); i++)
    {
        char path[64];
        long size = 0, data;
        unsigned char *file;
        Drm d;

        snprintf(path, sizeof(path), "\\kain2\\object\\%s\\%s.drm", pickups[i], pickups[i]);
        file = read(ctx, path, &size);
        disc_energy[i] = 0;

        if (drm_load(&d, file, size) && ((data = ptr(&d, offsetof(Object, data))) != 0))
        {
            /* the high byte, as UpdateEngagementList reads it */
            disc_energy[i] = g16(&d, data + offsetof(PhysObCollectibleProperties, collectValue)) >> 8;
        }

        all &= (disc_energy[i] != 0);
        drm_free(&d);
        free(file);
    }

    return all;
}

/* A save can be older than our numbers: its Spirit Glyph brought nothing. `most`
 * is the save's maximum. It is at least what Raziel's glyphs bring now. */
int port_uncut_glyph_energy_max(unsigned long abilities, int most)
{
    int sum = 0;
    int glyph;

    if (!port_has_flag("-uncut"))
    {
        return most;
    }

    for (glyph = 1; glyph <= GLYPHS; glyph++)
    {
        if (abilities & GLYPH_ABILITY(glyph))
        {
            sum += choose(balance[glyph - 1].energy, disc_energy[glyph - 1]);
        }
    }

    return (most > sum) ? most : sum;
}

/* The next state of an enemy in the light, or 0: it notices nothing. The Fire Glyph
 * comes here too, for a creature that cannot burn (MON_DefaultMessageHandler). */
int port_uncut_sunlight(const Instance *instance, long message)
{
    if ((message != MSG_SUNLIGHT) || !port_has_flag("-uncut"))
    {
        return MONSTER_STATE_GENERALDEATH;
    }

    /* A skinner under the ground (0x800: not drawn), or on its way there. A stun would
     * leave it invisible, or cut off at the ground (halvePlane) and out of Raziel's reach. */
    if ((instance->flags & 0x800) ||
        ((instance->halvePlane.flags & 1) && (instance->currentMainState == MONSTER_STATE_HIDE)))
    {
        return 0;
    }

    return MONSTER_STATE_STUNNED;
}

/* This enemy fell while it was blind, and it still is. The stun starts again on the
 * ground. A thrown one gets no second stun, or one cast could hold it without end. */
int port_uncut_lands_blind(const MonsterVars *mv)
{
    return (mv->previousMainState == MONSTER_STATE_FALL) && (mv->mvFlags & STUNNED) &&
        (mv->damageType == DAMAGE_SUNLIGHT) && port_has_flag("-uncut");
}
