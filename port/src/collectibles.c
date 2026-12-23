/*
 * Collectible tracker (the launcher's QoLs window): how many of the game's
 * health upgrades, energy upgrades and glyphs Raziel has found, on the pause
 * screen, with those of the region he is in; and a note in the corner as he
 * picks an upgrade up.
 *
 * The US release has 15 health upgrades (healthu, collectClass 1), 5 energy
 * upgrades (eaggotu, collectClass 5: 4 more energy each) and 6 glyphs to
 * find (the plane shift glyph is not found). collectibles_table.h lists the
 * upgrades by unit and intro UniqueID, made from the disc by
 * tools/collectibles/collectibles.py. A collected upgrade dies "dead dead"
 * (INSTANCE_PlainDeath, INSTANCE_KillInstance, then
 * SAVE_DoInstanceDeadDead): the bit of its UniqueID is set for good and the
 * save keeps it, so SAVE_IsUniqueIDDeadDead says which are found, in a game
 * started now or loaded. Glyphs come from Raziel's abilities (1 << 18 Force
 * ... 1 << 23 Sunlight), as each glyph room places its glyph more than once.
 *
 * With -uncut, huba18 is no longer reached once the Fire Forge takes its
 * place behind huba11 (uncut_forges.c), and huba16 has a health upgrade of
 * its own (UniqueID 6453); the table follows what was built. The July 14
 * prototype and Earlier Areas have other units: no tracker there.
 *
 * Drawn at the start of FONT_Flush (port_osd_draw, osd.c), with the text the
 * game buffered for the frame: the pause menu's own comes first.
 */
#include "common.h"
#include "Game/FONT.h"
#include "Game/INSTANCE.h"
#include "Game/SAVEINFO.h"

#include <stdio.h>
#include <string.h>

#include "collectibles.h"
#include "settings.h"

extern GameTracker gameTrackerX;
extern MainTracker mainTrackerX;

int port_earlier_areas_on(void);                    /* mod_files.c */
int port_uncut_fire_forge_built(void);              /* mod_files.c */
int port_uncut_huba16_built(void);                  /* mod_files.c */
const char *port_region_of(const char *unit);       /* discord_presence.c */
void port_osd_note(const char *fmt, ...);           /* osd.c */

typedef struct
{
    const char *unit;
    long uniqueID;
    int kind;
} Collectible;

static const Collectible port_collectibles[] = {
#include "collectibles_table.h"
};

#define COLLECTIBLE_COUNT   ((int)(sizeof(port_collectibles) / sizeof(port_collectibles[0])))

/* -uncut's changes to the table */
#define UNCUT_FORGE_UNIT    "huba18"    /* behind huba11: the Fire Forge's place */
static const Collectible port_huba16_upgrade = { "huba16", 6453, COLLECT_HEALTH };

#define GLYPH_FIRST_BIT     18          /* Force: 1 << (1 + 17) */
#define GLYPHS_FOUND        6           /* Force ... Sunlight */

static const char *const kind_names[COLLECT_KINDS] = { "Health upgrade", "Energy upgrade", "Glyph" };

/* the kinds as the pause screen's short lines put them */
static const char *const kind_short[COLLECT_KINDS] = { "health", "energy", "glyphs" };

static int last_found[COLLECT_KINDS];
static int last_valid;              /* last_found holds the frame before's */

static int port_collectibles_on(void)
{
#if PORT_RETAIL
    return port_settings.collectibleTracker && !port_earlier_areas_on();
#else
    return 0;
#endif
}

static void tally(CollectCounts *c, const Collectible *item, const char *region)
{
    int found = SAVE_IsUniqueIDDeadDead(item->uniqueID) != 0;
    const char *itemRegion = port_region_of(item->unit);

    c->total[item->kind]++;
    c->found[item->kind] += found;

    if ((region != NULL) && (itemRegion != NULL) && (strcmp(itemRegion, region) == 0))
    {
        c->regionTotal[item->kind]++;
        c->regionFound[item->kind] += found;
    }
}

void port_collectibles_count(CollectCounts *c, const char *region)
{
    unsigned long abilities = 0;
    int forge = port_uncut_fire_forge_built();
    int i;

    memset(c, 0, sizeof(*c));

    for (i = 0; i < COLLECTIBLE_COUNT; i++)
    {
        if (forge && (strcmp(port_collectibles[i].unit, UNCUT_FORGE_UNIT) == 0))
        {
            continue;
        }

        tally(c, &port_collectibles[i], region);
    }

    if (port_uncut_huba16_built())
    {
        tally(c, &port_huba16_upgrade, region);
    }

    if (gameTrackerX.playerInstance != NULL)
    {
        abilities = INSTANCE_Query(gameTrackerX.playerInstance, queryRazielAbilities);
    }

    c->total[COLLECT_GLYPH] = GLYPHS_FOUND;

    for (i = 0; i < GLYPHS_FOUND; i++)
    {
        c->found[COLLECT_GLYPH] += (abilities >> (GLYPH_FIRST_BIT + i)) & 1;
    }
}

/* the region of the unit Raziel is in, or NULL */
static const char *current_region(void)
{
    char unit[16];
    size_t i;

    for (i = 0; i < sizeof(unit) - 1; i++)
    {
        char c = gameTrackerX.baseAreaName[i];

        if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9'))))
        {
            break;
        }

        unit[i] = c;
    }

    unit[i] = '\0';

    return port_region_of(unit);
}

/* a note as an upgrade or a glyph is found in play; none for what a loaded
 * save or a new game brings (the count starts again outside of play) */
static void note_new(const CollectCounts *c)
{
    int k;

    for (k = 0; k < COLLECT_KINDS; k++)
    {
        if (last_valid && (c->found[k] > last_found[k]))
        {
            port_osd_note("%s %d of %d", kind_names[k], c->found[k], c->total[k]);
        }

        last_found[k] = c->found[k];
    }

    last_valid = 1;
}

/* the pause screen's lines, in the lower left corner */
static void draw_paused(const CollectCounts *c, const char *region)
{
    long color = fontTracker.color_global;
    int k;
    int y = 186;

    FONT_SetColorIndex(0);
    FONT_SetCursor(14, y);
    FONT_Print("found");

    for (k = 0; k < COLLECT_KINDS; k++)
    {
        FONT_SetCursor(14, y + 12 * (k + 1));
        FONT_Print("%s %d/%d", kind_short[k], c->found[k], c->total[k]);
    }

    if ((region != NULL) && ((c->regionTotal[COLLECT_HEALTH] + c->regionTotal[COLLECT_ENERGY]) != 0))
    {
        FONT_SetCursor(130, y + 12);
        FONT_Print("here");

        for (k = COLLECT_HEALTH; k <= COLLECT_ENERGY; k++)
        {
            if (c->regionTotal[k] != 0)
            {
                FONT_SetCursor(130, y + 12 * (k + 2));
                FONT_Print("%s %d/%d", kind_short[k], c->regionFound[k], c->regionTotal[k]);
            }
        }
    }

    fontTracker.color_global = color;
}

/* the start of FONT_Flush (port_osd_draw): each frame the game draws text */
void port_collectibles_draw(void)
{
    CollectCounts counts;
    const char *region;

    if (!port_collectibles_on() || (mainTrackerX.mainState != 1) || (gameTrackerX.playerInstance == NULL))
    {
        last_valid = 0;
        return;
    }

    region = current_region();
    port_collectibles_count(&counts, region);

    if (gameTrackerX.gameMode == 0)
    {
        note_new(&counts);
    }
    else
    {
        last_valid = 0;

        if (gameTrackerX.gameMode == 6)
        {
            draw_paused(&counts, region);
        }
    }
}
