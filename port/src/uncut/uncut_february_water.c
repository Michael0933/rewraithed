/*
 * -uncut: the water of mrlock4 and of Turel's arena (mrlock6) moves as in the
 * February prototype.
 *
 * There a list in the room moves the pictures of the water (Terrain.aniList, and
 * PIPE3D_AnimateTerrainTextures draws it), as the disc's waterfalls do. The Lost
 * Levels have the pictures, but no list. The surface moves its height in 70
 * frames, and the falling water in 32. February has a solid layer behind the
 * falling water. It looks like stone, so here all of it is clear.
 *
 * A picture moves over itself, so the game needs a copy of it in the texture
 * block. The free places in the blocks of all rooms that show the water are only
 * 54 lines high, so a copy has two columns. Both rooms have one table, because
 * the room between them shows the water of both.
 *
 * Called from uncut_morlock_water.c and uncut_turel_water.c, and for the blocks from
 * uncut_smokestack.c, uncut_lair_light.c and uncut_turel_scene.c.
 */
#include <string.h>

#include "uncut_february_water.h"
#include "uncut_link.h"

#define LINES           63      /* of a picture. It is 16 words wide, at the top of the block */
#define WIDTH           16
#define COLOURS_Y       255     /* its colours are below it */

#define COPY_Y          189
#define COPY_LINES      54
#define PART            21      /* a picture moves in three parts */
#define SECOND          (COPY_LINES - PART + 1) /* the first line of the second column: each part is whole in one of them */

typedef struct
{
    short x, frames;
    short copy[2];              /* x of its two columns */
} Picture;

static const Picture picture[] = { { 0, 70, { 256, 272 } }, { 16, 32, { 320, 336 } }, { 32, 32, { 352, 384 } } };

/* Line `y` of the place at `x` is line `from` of the picture. 1, or 0 if something is there. */
static int copy_line(unsigned char *image, const Picture *p, int x, int y, int from)
{
    unsigned short *block = (unsigned short *)(image + CRM_HEADER), *to = &block[(COPY_Y + y) * BLOCK_W + x];
    int i;

    for (i = 0; i < WIDTH; i++)
    {
        if (to[i] != 0)
        {
            return 0;
        }
    }

    memcpy(to, &block[(from % LINES) * BLOCK_W + p->x], WIDTH * sizeof(*to));

    return 1;
}

int february_pictures(unsigned char *image)
{
    int i, y;

    for (i = 0; i < COUNT(picture); i++)
    {
        const Picture *p = &picture[i];

        for (y = 0; y < COPY_LINES; y++)
        {
            if (!copy_line(image, p, p->copy[0], y, y) || !copy_line(image, p, p->copy[1], y, SECOND + y))
            {
                return 0;
            }
        }
    }

    return 1;
}

/* The part of the picture from its line `y` on moves */
static void add_part(Drm *d, long slot, const Picture *p, int y)
{
    const long part = append(d, ANI_SIZE + p->frames * FRAME_SIZE);
    /* the colours are drawn over themselves */
    const short place[8] = { p->x + BLOCK_W, y, WIDTH, PART, p->x + BLOCK_W, COLOURS_Y, WIDTH, 1 };
    int f, i;

    p32(d, slot, part);
    add_reloc(d, slot);

    for (i = 0; i < 8; i++)
    {
        p16(d, part + i * 2, place[i]);
    }

    p32(d, part + ANI_FRAMES, p->frames);
    p32(d, part + FIELD(DrMoveAniTexDestInfo, speed), 1);

    for (f = 0; f < p->frames; f++)
    {
        const int from = (y + f * LINES / p->frames) % LINES, second = (from + PART > COPY_LINES);
        const long frame = part + ANI_SIZE + f * FRAME_SIZE;

        p16(d, frame, p->copy[second] + BLOCK_W);
        p16(d, frame + 2, COPY_Y + from - second * SECOND);
        p16(d, frame + 4, place[4]);
        p16(d, frame + 6, COLOURS_Y);
    }
}

int february_water(Drm *d)
{
    const int parts = COUNT(picture) * (LINES / PART);
    long list = ptr(d, T(d) + T_ANIMATED);
    int i;

    if ((list != 0) && (g32(d, list) != 0))
    {
        return 0;               /* it has moving pictures */
    }

    list = append(d, ANI_LIST + parts * 4);
    p32(d, list, parts);
    p32(d, T(d) + T_ANIMATED, list);
    add_reloc(d, T(d) + T_ANIMATED);

    for (i = 0; i < parts; i++)
    {
        add_part(d, list + ANI_LIST + i * 4, &picture[i / (LINES / PART)], i % (LINES / PART) * PART);
    }

    return !d->bad;
}
