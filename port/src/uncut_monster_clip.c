/*
 * -uncut: a possessed Turelim or worshipper moves his arms when he works a lever
 * (uncut_possession.c).
 *
 * The February prototype has an animation for a possessed monster at a switch,
 * MONSTER_ANIM_FLIPSWITCH (MON_DoEntry). The disc's monsters have none. April's
 * Turelim and worshipper still have it. The Turelim's is his swipe with the claws, so he
 * gets his clip with both arms, for MONSTER_ANIM_SHOVE. The worshipper has no such clip.
 * Both have the disc's skeleton. The clip goes to the end of the disc's object. Its row of
 * the animation table goes to a row that the disc leaves empty.
 *
 * Called from add_uncut_april_clips (mod_files.c) at start-up.
 */
#include <string.h>

#include "common.h"
#include "Game/MONSTER/MONSTER.h"

#include "uncut_monster_clip.h"
#include "uncut_spirit_cast.h"  /* copy_keylist, change_object */

#define O_DATA          0x1C    /* Object */
#define NO_ANIM         -1

/* April's MonsterAttributes: a number more in front of these */
#define APRIL_SUB       0x34
#define APRIL_ROWS      0x44

static int number(Drm *d, long at)
{
    if ((at < 0) || (at >= d->size))
    {
        d->bad = 1;
        return NO_ANIM;
    }

    return (signed char)d->body[at];
}

/* the list that names an animation row for each role, of the monster's kind `sub` (a child, an adult) */
static long roles_of(Drm *d, long subField, int sub)
{
    return ptr(d, ptr(d, ptr(d, ptr(d, O_DATA) + subField) + sub * 4) + offsetof(MonsterSubAttributes, animList));
}

/* the clip of April's role at the end of the disc's object, and its row: 1, or 0 */
static int add_clip(Drm *d, Drm *april)
{
    const long subs = offsetof(MonsterAttributes, subAttributesList);
    long roles = roles_of(d, subs, 0), aprilRoles = roles_of(april, APRIL_SUB, 0), rows = ptr(d, ptr(d, O_DATA) + offsetof(MonsterAttributes, animList));
    long aprilRow = ptr(april, ptr(april, O_DATA) + APRIL_ROWS), row = 0, clip, role;
    int kinds = number(d, ptr(d, O_DATA) + offsetof(MonsterAttributes, numSubAttributes));
    int count = number(d, ptr(d, O_DATA) + offsetof(MonsterAttributes, numAnims)), clips = g16(d, NUM_ANIMS), i;

    role = aprilRoles + ((number(april, aprilRoles + MONSTER_ANIM_SHOVE) != NO_ANIM) ? MONSTER_ANIM_SHOVE : MONSTER_ANIM_FLIPSWITCH);
    aprilRow += number(april, role) * (long)sizeof(MonsterAnim);

    for (i = 0; (i < count) && (row == 0); i++)
    {
        if (number(d, rows + i * (long)sizeof(MonsterAnim) + offsetof(MonsterAnim, index)) == NO_ANIM)
        {
            row = rows + i * (long)sizeof(MonsterAnim);
        }
    }

    if (!same_skeleton(d, april) || d->bad || (rows == 0) || (roles == 0) || (aprilRoles == 0) || (row == 0) || (clips < 0) || (clips >= 127) ||
        (number(d, roles + MONSTER_ANIM_FLIPSWITCH) != NO_ANIM) || (number(april, role) == NO_ANIM) ||
        ((clip = copy_keylist(d, april, number(april, aprilRow + offsetof(MonsterAnim, index)))) == 0))
    {
        return 0;
    }

    p32(d, clip + KEYLIST_FX, 0);       /* April's sounds. The switch has its own */
    list_keylist(d, clip);
    memcpy(d->body + row, april->body + aprilRow, sizeof(MonsterAnim));
    d->body[row + offsetof(MonsterAnim, index)] = (unsigned char)clips;

    for (i = 0; i < kinds; i++)
    {
        roles = roles_of(d, subs, i) + MONSTER_ANIM_FLIPSWITCH;

        /* two kinds can have one list */
        if (number(d, roles) == NO_ANIM)
        {
            d->body[roles] = (unsigned char)((row - rows) / (long)sizeof(MonsterAnim));
        }
    }

    return !d->bad;
}

int uncut_monster_clip(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                       char *report, size_t reportSize)
{
    return change_object(readMain, readApril, add, ctx, UNCUT_MORLOCK_DRM, add_clip, "a possessed Turelim's arms at a lever",
                         "the Turelim of the disc or of the April disc is not as expected", report, reportSize);
}

int uncut_worshipper_clip(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                          char *report, size_t reportSize)
{
    return change_object(readMain, readApril, add, ctx, UNCUT_WRSHP_DRM, add_clip, "a possessed worshipper's arms at a lever",
                         "the worshipper of the disc or of the April disc is not as expected", report, reportSize);
}
