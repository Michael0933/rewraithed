/*
 * -uncut: the falling water and the rock of Turel's arena (mrlock6).
 *
 * The Lost Levels' water chute stands still, and it looks like grey stone. Each of
 * its clear faces has an opaque twin at the same place, and its corners have
 * little light. Now all of its faces are clear and have more light, and it moves as in
 * February (uncut_february_water.c).
 * Two pieces of the ceiling's rock have no light either, and they get the
 * light of the rock around them.
 *
 * Called from uncut_turel_scene.c.
 */
#include "uncut_february_water.h"
#include "uncut_link.h"
#include "uncut_turel_water.h"

#define CHUTE           9       /* the terrain groups */
#define ROCK            16      /* and 17 */
#define CHUTE_PAGE      0x28    /* the texture page of the pictures that move, for a clear face */
#define NO_LIGHT        39
#define CHUTE_LIGHT     50
#define CHUTE_SORT      (-30)   /* the upper byte of F_FLAGS, as the retail waterfalls (-25 to -40) */

/* The chute is drawn before the rock. 1, or 0 for one with another picture. Call it after clear_group. */
static int sort_chute(Drm *d)
{
    long face[GROUP_FACES];
    const int faces = list_group_faces(d, CHUTE, face, GROUP_FACES);
    int i;

    for (i = 0; (i < faces) && !d->bad; i++)
    {
        const long at = ptr(d, T(d) + T_FACES) + face[i] * FACE_SIZE;

        if (g16(d, ptr(d, T(d) + T_TEXSTART) + (g16(d, at + F_ENTRY) & 0xFFFF) + TEX_PAGE) != CHUTE_PAGE)
        {
            return 0;
        }

        p16(d, at + F_FLAGS, (g16(d, at + F_FLAGS) & 0xFF) | (CHUTE_SORT * 256));
    }

    return (faces > 0) && !d->bad;
}

int uncut_turel_water(Drm *arena)
{
    static const int water[3] = { CHUTE_LIGHT, CHUTE_LIGHT, CHUTE_LIGHT };
    static const int rock[3] = { 72, 78, 72 };          /* the ceiling around them */

    return clear_group(arena, CHUTE) && sort_chute(arena) && february_water(arena) && light_group(arena, CHUTE, 0, water) &&
        light_group(arena, ROCK, NO_LIGHT, rock) && light_group(arena, ROCK + 1, NO_LIGHT, rock);
}
