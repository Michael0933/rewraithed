/*
 * The collectible tracker (port/src/collectibles.c): what it counts, with
 * and without -uncut's Fire Forge and huba16 upgrade, what the pause screen
 * shows, and the note as something is found in play (and none for what a
 * loaded save brings).
 *
 * The save's dead dead bits, Raziel's abilities, the regions, the font and
 * the corner note are fixtures.
 */
#include "common.h"

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "collectibles.h"
#include "settings.h"

GameTracker gameTrackerX;
MainTracker mainTrackerX;
PortSettings port_settings;

static unsigned char dead[8192];
static unsigned long abilities;
static int forge_built, huba16_built, earlier;
static char drawn[16][32];
static int drawn_count;
static char note[64];
static Instance player;

long SAVE_IsUniqueIDDeadDead(long uniqueID)
{
    return dead[uniqueID];
}

uintptr_t INSTANCE_Query(Instance *Inst, int Query)
{
    assert((Inst == &player) && (Query == queryRazielAbilities));

    return abilities;
}

int port_earlier_areas_on(void)
{
    return earlier;
}

int port_uncut_fire_forge_built(void)
{
    return forge_built;
}

int port_uncut_huba16_built(void)
{
    return huba16_built;
}

/* discord_presence.c's, for the units here */
const char *port_region_of(const char *unit)
{
    if (strncmp(unit, "huba", 4) == 0)
    {
        return "Hub A";
    }

    if (strncmp(unit, "city", 4) == 0)
    {
        return "City";
    }

    return (strncmp(unit, "under", 5) == 0) ? "Underworld" : NULL;
}

void port_osd_note(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(note, sizeof(note), fmt, ap);
    va_end(ap);
}

FontTracker fontTracker;

void FONT_SetColorIndex(int color)
{
    fontTracker.color_global = color;
}

void FONT_SetCursor(short x, short y)
{
    (void)x, (void)y;
}

void FONT_Print(const char *fmt, ...)
{
    va_list ap;

    assert(drawn_count < 16);
    va_start(ap, fmt);
    vsnprintf(drawn[drawn_count++], sizeof(drawn[0]), fmt, ap);
    va_end(ap);
}

static int was_drawn(const char *text)
{
    int i;

    for (i = 0; i < drawn_count; i++)
    {
        if (strcmp(drawn[i], text) == 0)
        {
            return 1;
        }
    }

    return 0;
}

static void frame(int gameMode, const char *unit)
{
    gameTrackerX.gameMode = (short)gameMode;
    snprintf(gameTrackerX.baseAreaName, sizeof(gameTrackerX.baseAreaName), "%s", unit);
    drawn_count = 0;
    note[0] = '\0';
    port_collectibles_draw();
}

int main(void)
{
    CollectCounts c;

    port_settings.collectibleTracker = 1;
    mainTrackerX.mainState = 1;
    gameTrackerX.playerInstance = &player;

    /* the disc's: 15 health upgrades, 5 energy upgrades, 6 glyphs */
    port_collectibles_count(&c, NULL);
    assert((c.total[COLLECT_HEALTH] == 15) && (c.total[COLLECT_ENERGY] == 5) && (c.total[COLLECT_GLYPH] == 6));
    assert((c.found[COLLECT_HEALTH] == 0) && (c.found[COLLECT_ENERGY] == 0) && (c.found[COLLECT_GLYPH] == 0));

    /* found: huba4's and huba18's health upgrades, city4's energy upgrade;
     * the Force and Sunlight glyphs, and the plane shift glyph (not counted) */
    dead[1607] = dead[4192] = dead[2217] = 1;
    abilities = (1UL << 18) | (1UL << 23) | (1UL << 24);
    port_collectibles_count(&c, "Hub A");
    assert((c.found[COLLECT_HEALTH] == 2) && (c.found[COLLECT_ENERGY] == 1) && (c.found[COLLECT_GLYPH] == 2));
    assert((c.regionTotal[COLLECT_HEALTH] == 2) && (c.regionFound[COLLECT_HEALTH] == 2));
    assert((c.regionTotal[COLLECT_ENERGY] == 1) && (c.regionFound[COLLECT_ENERGY] == 0));

    /* -uncut: huba18 is the Fire Forge's place, huba16 has an upgrade */
    forge_built = 1;
    port_collectibles_count(&c, "Hub A");
    assert((c.total[COLLECT_HEALTH] == 14) && (c.found[COLLECT_HEALTH] == 1) && (c.regionTotal[COLLECT_HEALTH] == 1));
    huba16_built = 1;
    dead[6453] = 1;
    port_collectibles_count(&c, "Hub A");
    assert((c.total[COLLECT_HEALTH] == 15) && (c.found[COLLECT_HEALTH] == 2) && (c.regionTotal[COLLECT_HEALTH] == 2));
    forge_built = huba16_built = 0;

    /* the pause screen: the totals, and the upgrades of the region */
    frame(6, "huba5");
    assert(was_drawn("health 2/15") && was_drawn("energy 1/5") && was_drawn("glyphs 2/6"));
    assert(was_drawn("here") && was_drawn("health 2/2") && was_drawn("energy 0/1"));

    /* a region without upgrades: the totals only */
    frame(6, "under1");
    assert(was_drawn("glyphs 2/6") && !was_drawn("here"));

    /* in play: nothing drawn; a note for what is found from one frame to
     * the next, none for the first frame (a loaded save) */
    frame(0, "huba5");
    assert((drawn_count == 0) && (note[0] == '\0'));
    dead[4200] = 1;
    frame(0, "huba5");
    assert(strcmp(note, "Energy upgrade 2 of 5") == 0);
    frame(0, "huba5");
    assert(note[0] == '\0');

    /* what a pause brings (a loaded save) makes no note */
    dead[789] = 1;
    frame(6, "huba5");
    frame(0, "huba5");
    assert(note[0] == '\0');

    /* off: in the launcher, or with Earlier Areas */
    port_settings.collectibleTracker = 0;
    frame(6, "huba5");
    assert(drawn_count == 0);
    port_settings.collectibleTracker = 1;
    earlier = 1;
    frame(6, "huba5");
    assert(drawn_count == 0);

    return 0;
}
