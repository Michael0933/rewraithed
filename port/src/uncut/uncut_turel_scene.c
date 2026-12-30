/*
 * -uncut: the level files of Turel's fight (uncut_turel.c has the fight).
 *
 * The arena (mrlock6) and the Lost Levels' rooms beside it get the
 * Turelim music. Turel's object gets the sounds and the evade weights of the
 * disc's Turelim. The arena is a boss's room for the music: his theme (uncut_boss_music.c).
 * The scene that brings him in is in uncut_turel_intro.c. The arena also gets markers for his ways
 * (uncut_turel_route.c), and water that looks like water (uncut_turel_water.c). The arena and mrlock11
 * have whole stones, and the planks of the door between them are upright (uncut_tiles.c).
 *
 * The Lost Levels' arena has nothing in the spectral realm. A Raziel who falls
 * there gets no health, and he needs all of it to shift at will. So it gets the two wraiths
 * of Zephon's room (cathy55), from the player's disc. His banners are in uncut_turel_banners.c.
 *
 * The end of the fight, from the fourth broken pillar to the reward, is in uncut_turel_end.c.
 *
 * The builder adds all of its files or none.
 *
 * Called from uncut_files.c at start-up.
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "Game/MONSTER/MONSTER.h"

#include "uncut_february_water.h"
#include "uncut_link.h"
#include "uncut_script.h"
#include "uncut_spirit_cast.h"  /* the fields of an object */
#include "uncut_turel_banners.h"
#include "uncut_turel_end.h"
#include "uncut_turel_intro.h"
#include "uncut_turel_scene.h"
#include "uncut_turel_stand.h"
#include "uncut_turel_water.h"

#define SOUND_SIZE      12      /* a G2AnimFxHeader, then an AnimSoundData */
#define SOUND_HEADER    0x30    /* its size in units of 4, and section 0. Type 0: a sound */
#define SOUND_DISTANCE  14000

/* The sounds of the Turelim's walk, strike, hit and landing clips, for his
 * clips: sound `sound` of the Turelim's clip `from`. A footfall is a key
 * where a foot comes down in his walk (clip 0), side jumps (4, 5) and upright walk (13). His
 * rows start their clips at key 3, so only the walk, which loops, gets to an
 * earlier key. The clips are in order. */
static const struct
{
    short clip;
    short key;
    short from;
    short sound;
} clip_sounds[] =
{
    { 0, 1, 0, 1 }, { 0, 1, 0, 0 }, { 0, 20, 0, 3 }, { 0, 20, 0, 2 },
    { 2, 9, 14, 1 }, { 2, 9, 14, 0 },
    { 4, 8, 4, 1 },
    { 5, 8, 4, 1 },
    { 8, 4, 19, 0 },
    { 10, 8, 28, 0 }, { 10, 8, 28, 1 },
    { 11, 4, 30, 0 }, { 11, 21, 30, 1 }, { 11, 45, 30, 2 },
    { 13, 21, 0, 3 }, { 13, 21, 0, 2 }, { 13, 53, 0, 1 }, { 13, 53, 0, 0 }
};

/* 1 for the G2AnimFxHeader of a sound, of any section */
static int is_sound(Drm *object, long at)
{
    return (at != 0) && ((g16(object, at) & ~0xF) == SOUND_HEADER) && (at <= object->size - SOUND_SIZE);
}

/* sound `n` of an object's clip: its G2AnimFxHeader, or 0 */
static long clip_sound(Drm *object, int clip, int n)
{
    long at = (clip < g16(object, NUM_ANIMS)) ? ptr(object, ptr(object, ptr(object, ANIM_LIST) + clip * 4) + KEYLIST_FX) : 0;

    for (; is_sound(object, at) && (n > 0); n--)
    {
        at += SOUND_SIZE;
    }

    return is_sound(object, at) ? at : 0;
}

/* Turel's object: his clips get their sounds. 1, or 0 for an object that
 * is not as expected. */
static int put_sounds(Drm *d, Drm *turelim)
{
    long list = ptr(d, ANIM_LIST), clip, at, from;
    int first, last, i;

    if (g16(d, NUM_ANIMS) <= clip_sounds[COUNT(clip_sounds) - 1].clip)
    {
        return 0;
    }

    for (first = 0; (first < COUNT(clip_sounds)) && !d->bad; first = last)
    {
        clip = ptr(d, list + clip_sounds[first].clip * 4);

        for (last = first; (last < COUNT(clip_sounds)) && (clip_sounds[last].clip == clip_sounds[first].clip); last++)
        {
        }

        at = append(d, (last - first) * SOUND_SIZE + 2);
        p32(d, clip + KEYLIST_FX, at);
        add_reloc(d, clip + KEYLIST_FX);

        for (i = first; i < last; i++, at += SOUND_SIZE)
        {
            from = clip_sound(turelim, clip_sounds[i].from, clip_sounds[i].sound);

            if ((from == 0) || d->bad)
            {
                return 0;
            }

            memcpy(d->body + at, turelim->body + from, SOUND_SIZE);
            p16(d, at, SOUND_HEADER);
            p16(d, at + 2, clip_sounds[i].key);
            p16(d, at + 10, SOUND_DISTANCE);
        }

        p16(d, at, 0xFF00);             /* type -1 ends the list */
    }

    return !d->bad;
}

#define C_RANGE         offsetof(MonsterCombatAttributes, enemyAttackRange)
#define C_EVADE         (long)offsetof(MonsterCombatAttributes, evadeProbability)
#define EVADE_SIZE      (long)sizeof(((MonsterCombatAttributes *)0)->evadeProbability)
#define ADULT           1       /* the Turelim's sub attributes: 0 is the fledgling */

/* the combat data of a monster's sub attributes `k`, or 0 */
static long combat_data(Drm *object, int k)
{
    long data = ptr(object, O_DATA), sub;

    if ((data == 0) || (k >= (g16(object, data + offsetof(MonsterAttributes, numSubAttributes)) & 0xFF)))
    {
        return 0;
    }

    sub = ptr(object, ptr(object, data + offsetof(MonsterAttributes, subAttributesList)) + k * 4);

    return ptr(object, sub + offsetof(MonsterSubAttributes, combatAttributes));
}

/* Turel's object: combat data with no evade weight gets the Turelim's and
 * their range. 1, or 0 for an object that is not as expected. */
static int put_evade(Drm *d, Drm *turelim)
{
    static const unsigned char none[EVADE_SIZE];
    long from = combat_data(turelim, ADULT), at;
    int k, found = 0;

    if ((from <= 0) || (from > turelim->size - C_EVADE - EVADE_SIZE))
    {
        return 0;
    }

    for (k = 0; (k < 256) && !d->bad; k++)
    {
        at = combat_data(d, k);

        if ((at <= 0) || (at > d->size - C_EVADE - EVADE_SIZE))
        {
            continue;
        }

        found = 1;

        if (memcmp(d->body + at + C_EVADE, none, EVADE_SIZE) == 0)
        {
            memcpy(d->body + at + C_EVADE, turelim->body + from + C_EVADE, EVADE_SIZE);
            p16(d, at + C_RANGE, g16(turelim, from + C_RANGE));
        }
    }

    return found && !d->bad && !turelim->bad;
}

#define MARKER_SIZE     SIZE(PlanMkr)                   /* x, y, z, then its number */
#define BOSS_MARKER     0x1000

/* Turel's ways through the arena (uncut_turel_route.c): a place, and the
 * marker after it on the way to the first one. Each way between the two has no
 * step, and goes through the middle of a gap. */
static const short ways[][4] =
{
    { -8800, 19800, 814, 0 },   /* the ramp */
    { -7300, 20200, -2, 0 },    /* its foot */
    { -8950, 20620, 837, 0 }, { -8850, 21350, 957, 2 },     /* the gap to the north shelf */
    { -8330, 18770, 840, 0 }, { -7950, 18250, 957, 4 },     /* the gap to the south shelf */
    { -6600, 21900, -2, 1 }, { -6000, 19300, -2, 1 },       /* the pit under the two shelves */
    { -6300, 23400, -2, 6 }, { -4600, 23400, -2, 8 }        /* behind the north pillars */
};

static void put_ways(Drm *d)
{
    long at = append(d, COUNT(ways) * MARKER_SIZE);
    int i, k;

    p32(d, L_PLAN_MARKERS, COUNT(ways));
    p32(d, L_MARKER_LIST, at);
    add_reloc(d, L_MARKER_LIST);

    for (i = 0; i < COUNT(ways); i++, at += MARKER_SIZE)
    {
        for (k = 0; k < 3; k++)
        {
            p16(d, at + k * 2, ways[i][k]);
        }

        p16(d, at + 6, BOSS_MARKER | ways[i][3]);
    }
}

/* What Zephon's room has in the spectral realm. The wraiths come back 60 and 45
 * seconds after their death (their own data). They wait in the pit. */
#define WRAITH_ID       6645    /* the first of two: they can die, so a save must know them */

static int spectral_realm(Drm *d, Drm *zephon)
{
    static const ObjectCopy object[] =
    {
        { "vwraith", 1, 0, WRAITH_ID, { -6000, 19500, -2 } }, { "vwraith", 2, 0, WRAITH_ID + 1, { -5600, 22700, -2 } }
    };

    add_object_name(d, "vwraith");

    if (!copy_objects(d, zephon, object, COUNT(object), NULL))
    {
        return 0;
    }

    /* flag 0x8 lets an object wait for a script, as Zephon's scene has it */
    p32(d, intro_of(d, WRAITH_ID) + I_FLAGS, 0);
    p32(d, intro_of(d, WRAITH_ID + 1) + I_FLAGS, 0);

    return !d->bad;
}

/* `ok`. Without it, `report` tells why. */
static int expect(int ok, char *report, size_t reportSize, const char *why)
{
    if (!ok)
    {
        snprintf(report, reportSize, "%s", why);
    }

    return ok;
}

int uncut_turel_scene(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    static const char *const bankTo[] = { UNCUT_TUREL_SNF, UNCUT_TUREL_SMF };
    /* the four rooms of the Lost Levels and Turel's object. Then the disc's
     * files: the Turelim's bank and object, and a unit with its bank for each
     * donor. Then Zephon's room and the one with the banners, and the blocks of
     * the arena and the rooms beside it. */
    enum { ARENA, BELOW, MRLOCK11, MRLOCK5, OBJECT, TURELIM, TURELIM_OBJECT = TURELIM + COUNT(bankTo), DONOR, ZEPHON = DONOR + DONORS * 3, PILLARS9, BLOCK, FILES = BLOCK + 4 };
    static const char *const path[FILES] =
    {
        UNCUT_TUREL_MRLOCK6, UNCUT_TUREL_MRLOCK13, UNCUT_TUREL_MRLOCK11, UNCUT_TUREL_MRLOCK5, UNCUT_TUREL_MORBOSS,
        UNCUT_TUREL_TURELIM_SNF, UNCUT_TUREL_TURELIM_SMF, UNCUT_MORLOCK_DRM,
        UNCUT_NIGHTA4, UNCUT_NIGHTA4_SNF, UNCUT_NIGHTA4_SMF,
        UNCUT_TUREL_SKINNR1, UNCUT_TUREL_SKINNR1_SNF, UNCUT_TUREL_SKINNR1_SMF,
        UNCUT_TUREL_NIGHTA5, UNCUT_TUREL_NIGHTA5_SNF, UNCUT_TUREL_NIGHTA5_SMF,
        UNCUT_TUREL_CATHY36, UNCUT_TUREL_CATHY36_SNF, UNCUT_TUREL_CATHY36_SMF,
        UNCUT_TUREL_CATHY55, UNCUT_TUREL_PILLARS9,
        UNCUT_TUREL_BLOCK5, UNCUT_TUREL_BLOCK6, UNCUT_TUREL_BLOCK11, UNCUT_TUREL_BLOCK13
    };
    unsigned char *in[FILES] = { NULL }, *out[TURELIM] = { NULL };
    long size[FILES] = { 0 }, outSize[TURELIM];
    Drm level[FILES] = { { NULL } };        /* not for a bank or a block */
    Donor donor[DONORS];
    Bank bank = { NULL, NULL, 0, 0 };
    int ok = 1, i;

    for (i = 0; (i < FILES) && ok; i++)
    {
        const int isObject = (i == OBJECT) || (i == TURELIM_OBJECT);
        const int isRoom = (i < OBJECT) || (i == ZEPHON) || (i == PILLARS9) || ((i >= DONOR) && (i < ZEPHON) && ((i - DONOR) % 3 == 0));

        in[i] = read(ctx, path[i], &size[i]);
        ok = (in[i] != NULL) && (size[i] > 0) && (!isObject || drm_load(&level[i], in[i], size[i])) && (!isRoom || level_load(&level[i], in[i], size[i])) &&
            ((i < BLOCK) || ((size[i] == CRM_SIZE) && february_pictures(in[i])));

        if (ok && (i < OBJECT))
        {
            ok = (g32(&level[i], L_MUSIC) == 0) && ((i != ARENA) || uncut_turel_intro(&level[i]));
        }

        if (ok && (i < OBJECT))
        {
            name_music(&level[i], "ml");
            ok = !level[i].bad;
        }

        if (!ok)
        {
            snprintf(report, reportSize, ((i < TURELIM) || (i >= BLOCK)) ? "%s isn't in the Lost Levels as expected" : "%s isn't on the disc as expected", path[i]);
        }
    }

    ok = ok && expect(put_sounds(&level[OBJECT], &level[TURELIM_OBJECT]) && put_evade(&level[OBJECT], &level[TURELIM_OBJECT]) && uncut_turel_stand(&level[OBJECT]),
                      report, reportSize, "the clips or the combat data of morboss or morlock aren't as expected");

    if (ok)
    {
        for (i = 0; i < DONORS; i++)
        {
            const int file = DONOR + i * 3;

            donor[i].level = &level[file];
            donor[i].bank = (Bank){ in[file + 1], in[file + 2], size[file + 1], size[file + 2] };
        }

        p32(&level[ARENA], L_UNIT_FLAGS, g32(&level[ARENA], L_UNIT_FLAGS) | FLAG_BATTLE);

        /* before the scene adds to the unit: each vertex must be the disc's */
        ok = expect(uncut_turel_water(&level[ARENA]), report, reportSize, "the water of mrlock6 isn't as expected") &&
            expect((straighten_tiles(&level[ARENA], NULL) == 104) && (straighten_tiles(&level[MRLOCK11], NULL) == 44), report, reportSize,
                   "the tiles of mrlock6 or mrlock11 aren't as expected");
    }

    if (ok)
    {
        put_ways(&level[ARENA]);
        ok = expect(uncut_turel_end(&level[ARENA], &level[BELOW], donor, &bank), report, reportSize,
                    "the scripts of mrlock6 or the scene's sounds and souls on the disc aren't as expected");
    }

    ok = ok && expect(spectral_realm(&level[ARENA], &level[ZEPHON]), report, reportSize, "the wraiths of cathy55 aren't as expected") &&
        expect(uncut_turel_banners(&level[ARENA], &level[PILLARS9]), report, reportSize,
               "the banners or the briefing of pillars9 or the events of mrlock6 aren't as expected");

    for (i = 0; (i < TURELIM) && ok; i++)
    {
        out[i] = drm_save(&level[i], &outSize[i]);
        ok = expect(out[i] != NULL, report, reportSize, "no memory");
    }

    if (ok)
    {
        for (i = 0; i < TURELIM; i++)
        {
            add(ctx, path[i], out[i], outSize[i]);
        }

        /* the ways to the Smokestack gave theirs before. They have these copies too */
        for (i = BLOCK; i < FILES; i++)
        {
            add(ctx, path[i], in[i], size[i]);
        }

        for (i = 0; i < COUNT(bankTo); i++)
        {
            add(ctx, bankTo[i], in[TURELIM + i], size[TURELIM + i]);
        }

        add(ctx, UNCUT_TUREL_MRLOCK6_SNF, bank.snf, bank.snfSize);
        add(ctx, UNCUT_TUREL_MRLOCK6_SMF, bank.smf, bank.smfSize);
        snprintf(report, reportSize, "the Turelim music in mrlock6 and the three rooms beside it, the theme, sounds, a line and a camera for his scene, two wraiths, his banners, the Turelim's sounds for Turel, his ways through mrlock6, the fight's end there with its water and sounds");
    }

    for (i = 0; i < TURELIM; i++)
    {
        free(out[i]);
    }

    for (i = 0; i < FILES; i++)
    {
        drm_free(&level[i]);
        free(in[i]);
    }

    free(bank.snf);
    free(bank.smf);

    return ok;
}
