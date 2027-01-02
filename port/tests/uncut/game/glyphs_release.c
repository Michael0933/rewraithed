/* Without -uncut each hook of uncut_glyphs.c gives the release's own answer, for every input that the game can have.
 * What -uncut changes is in spirit_glyph.c (costs), spirit_pickup.c (energy) and reaver_hits.c (Sunlight). */
#include "uncut_glyphs.h"
#include "Game/OBTABLE.h"
#include "../../common/check.h"

#include <string.h>

ObjectAccess objectAccess[GLPHICON + 1];     /* empty: without -uncut no hook reads it */

int port_has_flag(const char *name)
{
    CHECK(strcmp(name, "-uncut") == 0);

    return 0;
}

static void check_costs_and_energy(void)
{
    char costs[8];
    short ranges[8];
    int glyph, i;

    scenario = "the costs, the ranges and the pickups are the disc's";

    for (glyph = 1; glyph <= COUNT(costs); glyph++)
    {
        for (i = 0; i <= 127; i++)
        {
            memset(costs, i ^ 1, sizeof(costs));
            costs[glyph - 1] = i;
            CHECK(port_uncut_glyph_cost(costs, glyph) == i);
        }

        for (i = 0; i <= 0x7FFF; i += 0x1F)
        {
            memset(ranges, 0, sizeof(ranges));
            ranges[glyph - 1] = i;
            CHECK(port_uncut_glyph_range(ranges, glyph) == i);
        }
    }

    for (i = 0; i < 32 * 256; i++)
    {
        CHECK(port_uncut_glyph_energy(1UL << (i / 256), i % 256) == i % 256);
    }

    scenario = "a loaded save keeps its energy";

    for (i = 0; i < 0x10000; i++)       /* a save has a short, with each set of the glyphs from the first to the Spirit Glyph */
    {
        CHECK(port_uncut_glyph_energy_max((unsigned long)(i & 0xFF) << 18, (short)i) == (short)i);
    }
}

static void check_sunlight(void)
{
    MonsterVars mv = { 0 };
    int state, bit;

    scenario = "Sunlight and Fire kill in each state";

    for (state = MONSTER_STATE_BIRTH; state <= MONSTER_STATE_PETRIFIED; state++)
    {
        for (bit = 0; bit < 32; bit++)
        {
            Instance enemy = { .currentMainState = state, .flags = 1UL << bit, .halvePlane.flags = 1UL << bit };

            CHECK(port_uncut_sunlight(&enemy, 0x80006) == MONSTER_STATE_GENERALDEATH);
            CHECK(port_uncut_sunlight(&enemy, 0x80005) == MONSTER_STATE_GENERALDEATH);
        }

        scenario = "no enemy is stunned again when it lands";
        mv.previousMainState = state;
        mv.mvFlags = ~0;

        for (bit = 0; bit < 16; bit++)
        {
            mv.damageType = 1 << bit;
            CHECK(!port_uncut_lands_blind(&mv));
        }
    }
}

int main(void)
{
    check_costs_and_energy();
    check_sunlight();
    puts("PASS glyphs release");

    return 0;
}
