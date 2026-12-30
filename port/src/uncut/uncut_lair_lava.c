/*
 * -uncut: the lava at the bottom of the Smokestack (lair1) sends Raziel to the spectral
 * realm when he touches it, also when he can swim. Two souls and two sluagh are there. As a
 * spirit he can walk in it, and jump up to the gangway.
 *
 * No build of the game has this. The lava is water for the game, which kills vampires in it.
 *
 * Called from ProcessHealth (HEALTH.c, fixup), and from uncut_lair_light.c.
 */
#include "common.h"
#include "Game/STREAM.h"
#include "uncut_lava.h"
#include "uncut_possession.h"
#include "port_options.h"

#include "uncut_routes.h"
#include "uncut_script.h"

#include <string.h>

/* --- the touch --- */

#define SPIRIT_HEALTH   100000  /* with less, ProcessHealth shifts him */

void port_uncut_lava(Instance *instance, Player *player)
{
    const Level *level;

    /* A shift that starts while another one runs leaves him a spirit in the material world */
    if (!port_has_flag("-uncut") || (instance->waterFace == NULL) || (player->CurrentPlane != 1) || port_uncut_raziel_away() || STREAM_IsMorphInProgress())
    {
        return;
    }

    level = STREAM_GetLevelWithID(instance->currentStreamUnitID);

    if ((level != NULL) && (_stricmp(level->worldName, "lair1") == 0))
    {
        player->invincibleTimer = 0;        /* a blow protects him from the next one, but not from this */
        player->HitPoints = SPIRIT_HEALTH - 1;
    }
}

/* --- who is there --- */

/* The last UniqueIDs that a save can remember as dead (6652 to 6655) */
static const struct
{
    const char *name;
    short num, id;
    short at[3];
    short turn;                 /* of 4096 */
} creature[] =
{
    { "soul", 1, 6652, { -9300, -3100, -500 }, 0 },     /* beside the way out */
    { "soul", 2, 6653, { -12000, -300, -500 }, 0 },     /* under the wall that he climbs to lair3 */
    { "sluagh", 1, 6654, { -10700, -3700, -770 }, 0 },  /* in the lava */
    { "sluagh", 2, 6655, { -8700, -5100, 640 }, 3072 }  /* on the gangway */
};

void lava_creatures(Drm *d)
{
    /* as some souls and sluagh of the disc. The numbers are longs, and the unit's is negative */
    static const short soul[] = { INI_COMES_BACK, 1, 15, 0, 0, 0 };
    const short sluagh[] = { INI_HEALTH, 1, 64, 0, INI_COMES_BACK, 1, 120, 0, INI_VALID_UNITS, 1, (short)hash_unit("lair1"), -1, 0, 0 };
    const long count = g32(d, T(d) + T_NUMINTROS);
    long it = grow_intros(d, COUNT(creature)) + count * INTRO_SIZE;
    int i;

    add_object_name(d, "sluagh");       /* the game has the souls in each room */

    for (i = 0; (i < COUNT(creature)) && !d->bad; i++, it += INTRO_SIZE)
    {
        const int isSoul = (strcmp(creature[i].name, "soul") == 0);

        put_intro(d, it, creature[i].name, creature[i].num, creature[i].id, creature[i].at);
        p16(d, it + I_TURN, creature[i].turn);
        put_data(d, it, isSoul ? soul : sluagh, isSoul ? COUNT(soul) : COUNT(sluagh));
    }
}
