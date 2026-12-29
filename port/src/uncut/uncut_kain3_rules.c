/*
 * -uncut: the rules of the third Kain fight, in the arena of uncut_kain3.c. Kain feels each of the five
 * elements one time. The fifth ends the fight. All else is a blow that he blocks, as in the Chronoplast.
 *
 *  - He charges for a shorter time after each hit. The disc's table ends after three hits.
 *  - After the last hit he does not fade, because the end scene goes on with him.
 *  - Each time he comes to a new place, a broken boulder is back. Raziel loses the element with
 *    a wound, and Stone has only the boulders. None comes back where Raziel stands.
 *
 * Called from kain.c (fixups).
 */
#include "port_options.h"
#include "uncut_kain3_rules.h"
#include "uncut_reaver.h"
#include "Game/DEBUG.h"
#include "Game/GAMELOOP.h"
#include "Game/MATH3D.h"
#include "Game/INSTANCE.h"
#include "Game/STREAM.h"
#include "Overlays/kain/kain.h"

#define ELEMENTS (REAVER_BIT(REAVER_SUNLIGHT) | REAVER_BIT(REAVER_WATER) | REAVER_BIT(REAVER_STONE) | \
                  REAVER_BIT(REAVER_FIRE) | REAVER_BIT(REAVER_SOUND))

#define NEAR_BOULDER    600     /* from its middle: its own size and his, and a step */

static unsigned long felt;      /* the elements of the hits. A new Kain has had none */

static const KainVars *vars_of(const Instance *kain)
{
    return (const KainVars *)((const MonsterVars *)kain->extraData)->extraVars;
}

/* the arena, or NULL if he is in another room */
static const Level *arena_of(const Instance *kain)
{
    const Level *level = port_has_flag("-uncut") ? STREAM_GetLevelWithID(kain->currentStreamUnitID) : NULL;

    return ((level != NULL) && (_stricmp(level->worldName, KAIN3_ARENA) == 0)) ? level : NULL;
}

int port_kain3_counts(const Instance *kain)
{
    unsigned long element = debugRazielFlags2 & ELEMENTS;

    if (arena_of(kain) == NULL)
    {
        return 1;
    }

    if (vars_of(kain)->numHits == 0)
    {
        felt = 0;
    }

    if ((element & ~felt) == 0)
    {
        return 0;
    }

    felt |= element;

    return 1;
}

int port_kain3_charge(const Instance *kain)
{
    /* measured: a player who waits at the pool has at least 19 frames to spare */
    static const short frames[] = {120, 115, 110, 105, 100};
    const KainAttributes *attrs = (const KainAttributes *)((const MonsterAttributes *)kain->data)->tunData;
    int hits = vars_of(kain)->numHits;

    if (arena_of(kain) == NULL)
    {
        return attrs->timeToBolt[hits + attrs->maxHits];
    }

    return frames[(hits < 4) ? hits : 4];
}

int port_kain3_beaten(const Instance *kain, int retail)
{
    return (arena_of(kain) != NULL) ? (felt == ELEMENTS) : retail;
}

void port_kain3_moves(const Instance *kain)
{
    const Position *raziel = &gameTrackerX.playerInstance->position;
    const Level *level = arena_of(kain);
    int i;

    for (i = 0; (level != NULL) && (i < level->numIntros); i++)
    {
        Intro *intro = &level->introList[i];

        if (port_uncut_boulder_returns(intro) &&
            (MATH3D_LengthXY(intro->position.x - raziel->x, intro->position.y - raziel->y) > NEAR_BOULDER))
        {
            INSTANCE_IntroduceInstance(intro, (short)kain->currentStreamUnitID);     /* does nothing for one that is there */
        }
    }
}
