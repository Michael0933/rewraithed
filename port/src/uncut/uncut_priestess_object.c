/*
 * -uncut: the Priestess walks to the edge of her balcony, and one hears her steps, her barrier, her teleport and her
 * cries.
 *
 *  - Her object has no walk. It gets the first clip of the disc's human.drm, with which all humans of the disc walk.
 *    She has their skeleton. The clip's three sections follow each other, so her one section reads them all. The row
 *    of the clip becomes her role MONSTER_ANIM_WALK, which the entrance uses (uncut_priestess_scene.c).
 *  - Her steps are the worshipper's, from the lists of events in human.drm. INSTANCE_DefaultAnimCallback (INSTANCE.c)
 *    plays them with sounds of Raziel's bank, which is always there.
 *  - No build has a sound of hers. Her bank gets Kain's barrier and teleport, the Water Forge for her hand sign, and
 *    parts of the disc's voices (uncut_voice_sound.c). All of Kain's bank would not fit in the sound memory in the
 *    fight.
 *
 * Called from uncut_files.c at start-up.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

#include "uncut_priestess.h"            /* PRIESTESS_*_SFX */
#include "uncut_priestess_object.h"
#include "uncut_script.h"               /* Bank */
#include "uncut_spirit_cast.h"          /* copy_keylist */
#include "uncut_voice_sound.h"

/* clips of the human */
#define HUMAN_WALK      0
#define HUMAN_RUN       24
/* and hers */
#define RUN_CLIP        7
#define RUN_LATER       4       /* ticks. In her run, the body is at its lowest so long after the human's */

#define STAND_ROW       0       /* the row that the role has in the Lost Levels */
#define HAS_BANK        0x800000    /* Object.oflags2: a bank loads with the object (STREAM.c) */

/* The events of the human's clip `from` go to her clip at `to`, each one `later` ticks after its place. A step is
 * there for each kind of human, and the game plays the one of her kind (HUMAN_TypeOfHuman), which is the
 * worshipper's. 1, or 0 for a clip without a list. */
static int add_steps(Drm *d, long to, Drm *human, int from, int later)
{
    const long first = ptr(human, ptr(human, ptr(human, ANIM_LIST) + from * 4) + KEYLIST_FX);
    long end = first, list, at;
    int size;

    while ((size = event_size(human, end)) != 0)
    {
        end += size;
    }

    list = copy_in(d, human, first, end - first + SIZE(G2AnimFxHeader));        /* with its end */

    for (at = list; (size = event_size(d, at)) != 0; at += size)
    {
        const long tick = at + FIELD(G2AnimFxHeader, keyframeID);

        p16(d, tick, g16(d, tick) + later);
    }

    p32(d, to + KEYLIST_FX, list);
    add_reloc(d, to + KEYLIST_FX);

    return !d->bad;
}

/* The clip at `clip` becomes her walk: 1, or 0 for an object that is not as expected */
static int add_walk(Drm *d, long clip)
{
    long attributes = ptr(d, O_DATA), rows, row, roles;
    int count;

    if ((attributes <= 0) || (attributes > d->size - (long)sizeof(MonsterAttributes)))
    {
        return 0;
    }

    count = d->body[attributes + offsetof(MonsterAttributes, numAnims)];
    roles = ptr(d, ptr(d, ptr(d, attributes + offsetof(MonsterAttributes, subAttributesList))) +
        offsetof(MonsterSubAttributes, animList));

    if ((count == 0) || (count >= 127) || (g16(d, NUM_ANIMS) >= 127) || (roles <= 0) ||
        (roles >= d->size - MONSTER_ANIM_WALK) || (d->body[roles + MONSTER_ANIM_WALK] != STAND_ROW))
    {
        return 0;
    }

    rows = move_to_end(d, attributes + offsetof(MonsterAttributes, animList), count * (long)sizeof(MonsterAnim),
        (count + 1) * (long)sizeof(MonsterAnim));
    row = rows + count * (long)sizeof(MonsterAnim);

    if (d->bad)
    {
        return 0;
    }

    memcpy(d->body + row, d->body + rows + STAND_ROW * sizeof(MonsterAnim), sizeof(MonsterAnim));
    d->body[row + offsetof(MonsterAnim, index)] = (unsigned char)list_keylist(d, clip);
    d->body[attributes + offsetof(MonsterAttributes, numAnims)] = (unsigned char)(count + 1);
    d->body[roles + MONSTER_ANIM_WALK] = (unsigned char)count;

    return !d->bad;
}

/* her cries, in samples of 12,600 in a second */
static const VoiceCut cries[] =
{
    { PRIESTESS_CRY_HURT, 74, 1134, 11340 },
    { PRIESTESS_CRY_ALONE, 122, 126, 13734 },
    { PRIESTESS_CRY_RUNS, 414, 103320, 114912 },
    { PRIESTESS_CRY_KNOCKS, 414, 45108, 56952 },
    { PRIESTESS_CRY_KNOCKS_AGAIN, 414, 64512, 76482 },
    { PRIESTESS_CRY_NO, 168, 126, 5796 },
    { PRIESTESS_CRY_PLEASE, 168, 18648, 29358 },
    { PRIESTESS_CRY_DIES, 102, 252, 14364 }
};

int uncut_priestess_object(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    enum { PRIESTS, HUMAN, KAIN_SNF, KAIN_SMF, FORGE_SNF, FORGE_SMF, FILES };
    static const char *const path[FILES] =
    {
        UNCUT_PRIESTS_DRM, UNCUT_HUMAN_DRM, "\\kain2\\sfx\\object\\kain\\kain.snf", "\\kain2\\sfx\\object\\kain\\kain.smf",
        "\\kain2\\area\\aluka\\bin\\aluka47.snf", "\\kain2\\area\\aluka\\bin\\aluka47.smf"
    };
    unsigned char *in[FILES], *out = NULL;
    long size[FILES], outSize = 0, walk = 0, run = 0;
    Drm d = { 0 }, human = { 0 };
    Bank bank = { NULL, NULL, 0, 0 };
    const char *wrong = NULL;
    int i;

    for (i = 0; i < FILES; i++)
    {
        size[i] = 0;
        in[i] = read(ctx, path[i], &size[i]);
        wrong = ((wrong == NULL) && (in[i] == NULL)) ? path[i] : wrong;
    }

    if (wrong == NULL)
    {
        const Bank kain = { in[KAIN_SNF], in[KAIN_SMF], size[KAIN_SNF], size[KAIN_SMF] };
        const Bank forge = { in[FORGE_SNF], in[FORGE_SMF], size[FORGE_SNF], size[FORGE_SMF] };

        if (!drm_load(&d, in[PRIESTS], size[PRIESTS]) || ((run = ptr(&d, ptr(&d, ANIM_LIST) + RUN_CLIP * 4)) == 0))
        {
            wrong = path[PRIESTS];
        }
        else if (!drm_load(&human, in[HUMAN], size[HUMAN]) || ((walk = copy_keylist(&d, &human, HUMAN_WALK)) == 0) ||
            !add_steps(&d, walk, &human, HUMAN_WALK, 0) || !add_steps(&d, run, &human, HUMAN_RUN, RUN_LATER))
        {
            wrong = path[HUMAN];
        }
        else if (!add_walk(&d, walk))
        {
            wrong = path[PRIESTS];
        }
        else if (!bank_seed(&bank, &kain))
        {
            wrong = path[KAIN_SNF];
        }
        else if (!bank_add(&bank, &kain, PRIESTESS_HUM_SFX) || !bank_add(&bank, &kain, PRIESTESS_APPEAR_SFX) ||
            !bank_add(&bank, &kain, PRIESTESS_VANISH_SFX))
        {
            wrong = path[KAIN_SMF];
        }
        else if (!bank_add(&bank, &forge, PRIESTESS_SIGN_SFX))
        {
            wrong = path[FORGE_SMF];
        }
        else if (!voice_sounds(&bank, cries, COUNT(cries)))
        {
            wrong = "one of the voices";
        }
    }

    if (wrong == NULL)
    {
        p32(&d, offsetof(Object, oflags2), g32(&d, offsetof(Object, oflags2)) | HAS_BANK);
        out = drm_save(&d, &outSize);
        wrong = (out == NULL) ? path[PRIESTS] : NULL;
    }

    if (wrong == NULL)
    {
        add(ctx, UNCUT_PRIESTS_DRM, out, outSize);
        add(ctx, UNCUT_PRIESTS_SNF, bank.snf, bank.snfSize);
        add(ctx, UNCUT_PRIESTS_SMF, bank.smf, bank.smfSize);
    }

    snprintf(report, reportSize, (wrong == NULL) ? "the Priestess walks and has sounds" :
        "the Priestess stands still and is silent: %s is missing or not as expected", wrong);
    free(out);
    free(bank.snf);
    free(bank.smf);
    drm_free(&d);
    drm_free(&human);

    for (i = 0; i < FILES; i++)
    {
        free(in[i]);
    }

    return wrong == NULL;
}
