/*
 * -uncut: a walk and a sound bank for the Priestess' object.
 *
 *  - The room's entrance scene (uncut_priestess_scene.c) tells her to walk to the edge of
 *    her balcony, but her object has no walk. Its role MONSTER_ANIM_WALK is the clip in
 *    which she stands. All humans of the disc walk with the first clip of human.drm. She
 *    has their skeleton, but that file has none. The clip goes to the end of her
 *    priests.drm, with one more row of the animation table. Its three sections follow
 *    each other, so her one section reads them all.
 *  - No build has a sound of hers. Her barrier and her teleport sound as Kain's, and she
 *    cries out as the disc's women do. A bank with these sounds loads with her object.
 *    Not all of Kain's bank: the sound memory has no room for it in the fight.
 *
 * Called from add_uncut_priestess (mod_files.c) at start-up.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "Game/MONSTER/MONSTER.h"

#include "uncut_priestess.h"            /* PRIESTESS_*_SFX */
#include "uncut_priestess_object.h"
#include "uncut_script.h"               /* Bank */
#include "uncut_spirit_cast.h"          /* copy_keylist */

#define O_DATA          0x1C    /* Object */
#define HUMAN_WALK      0
#define STAND_ROW       0       /* the row that the role has in the Lost Levels */
#define HAS_BANK        0x800000    /* Object.oflags2: a bank loads with the object (STREAM.c) */

/* 1, or 0 for an object that is not as expected */
static int add_walk(Drm *d, Drm *human)
{
    long attributes = ptr(d, O_DATA), clip, rows, row, roles;
    int count;

    if ((attributes <= 0) || (attributes > d->size - (long)sizeof(MonsterAttributes)))
    {
        return 0;
    }

    count = d->body[attributes + offsetof(MonsterAttributes, numAnims)];
    roles = ptr(d, ptr(d, ptr(d, attributes + offsetof(MonsterAttributes, subAttributesList))) + offsetof(MonsterSubAttributes, animList));

    if ((count == 0) || (count >= 127) || (g16(d, NUM_ANIMS) >= 127) || (roles <= 0) || (roles >= d->size - MONSTER_ANIM_WALK) ||
        (d->body[roles + MONSTER_ANIM_WALK] != STAND_ROW) || ((clip = copy_keylist(d, human, HUMAN_WALK)) == 0))
    {
        return 0;
    }

    p32(d, clip + KEYLIST_FX, 0);       /* its footsteps are sounds that she does not have */

    rows = move_to_end(d, attributes + offsetof(MonsterAttributes, animList), count * (long)sizeof(MonsterAnim), (count + 1) * (long)sizeof(MonsterAnim));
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

/* 1, or 0 for a bank of the disc without one of the sounds */
static int make_bank(Bank *to, const Bank *kain, const Bank *woman)
{
    static const short kains[] = { PRIESTESS_HUM_SFX, PRIESTESS_APPEAR_SFX, PRIESTESS_VANISH_SFX };
    static const short womans[] = { PRIESTESS_HURT_SFX, PRIESTESS_DEATH_SFX };
    int ok = bank_seed(to, kain), i;

    for (i = 0; ok && (i < COUNT(kains)); i++)
    {
        ok = bank_add(to, kain, kains[i]);
    }

    for (i = 0; ok && (i < COUNT(womans)); i++)
    {
        ok = bank_add(to, woman, womans[i]);
    }

    return ok;
}

int uncut_priestess_object(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    enum { PRIESTS, HUMAN, KAIN_SNF, KAIN_SMF, WOMAN_SNF, WOMAN_SMF, FILES };
    static const char *const path[FILES] =
    {
        UNCUT_PRIESTS_DRM, UNCUT_HUMAN_DRM, "\\kain2\\sfx\\object\\kain\\kain.snf", "\\kain2\\sfx\\object\\kain\\kain.smf",
        "\\kain2\\sfx\\object\\vlgrb\\vlgrb.snf", "\\kain2\\sfx\\object\\vlgrb\\vlgrb.smf"
    };
    unsigned char *in[FILES], *out = NULL;
    long size[FILES], outSize = 0;
    Drm d = { 0 }, human = { 0 };
    Bank bank = { NULL, NULL, 0, 0 };
    int ok = 1, i;

    for (i = 0; i < FILES; i++)
    {
        size[i] = 0;
        in[i] = read(ctx, path[i], &size[i]);
        ok &= (in[i] != NULL);
    }

    if (ok)
    {
        const Bank kain = { in[KAIN_SNF], in[KAIN_SMF], size[KAIN_SNF], size[KAIN_SMF] };
        const Bank woman = { in[WOMAN_SNF], in[WOMAN_SMF], size[WOMAN_SNF], size[WOMAN_SMF] };

        ok = drm_load(&d, in[PRIESTS], size[PRIESTS]) && drm_load(&human, in[HUMAN], size[HUMAN]) && add_walk(&d, &human) && make_bank(&bank, &kain, &woman);
    }

    if (ok)
    {
        p32(&d, offsetof(Object, oflags2), g32(&d, offsetof(Object, oflags2)) | HAS_BANK);
        out = drm_save(&d, &outSize);
    }

    if (out != NULL)
    {
        add(ctx, UNCUT_PRIESTS_DRM, out, outSize);
        add(ctx, UNCUT_PRIESTS_SNF, bank.snf, bank.snfSize);
        add(ctx, UNCUT_PRIESTS_SMF, bank.smf, bank.smfSize);
    }

    snprintf(report, reportSize, "%s", (out != NULL) ? "the Priestess walks and has sounds" :
             "the Priestess stands still and is silent: her object, or the human, Kain's sounds or a woman's on the disc, are not as expected");
    free(out);
    free(bank.snf);
    free(bank.smf);
    drm_free(&d);
    drm_free(&human);

    for (i = 0; i < FILES; i++)
    {
        free(in[i]);
    }

    return out != NULL;
}
