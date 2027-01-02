/*
 * -uncut: the pictures in the texture blocks of rooms that are beside each other.
 *
 * Video memory holds the block of one room, that of the room that Raziel is in. The
 * rooms next to it are drawn from the same block. So the images that a doorway shows
 * move to places that are free in the blocks of both rooms, and the texture entries follow.
 *
 * Called from the level builders (uncut_*.c), which change copies of the rooms at
 * start-up. The prototypes are in uncut_link.h.
 */
#include <stdlib.h>
#include <string.h>

#include "area_convert.h"
#include "uncut_link.h"

static unsigned short *block_of(unsigned char *image)
{
    return (unsigned short *)(image + CRM_HEADER);
}

static int page_of(const unsigned char *entry)
{
    return entry[6] | (entry[7] << 8);
}

/* the move that has the image of a texture entry of room `r`, or NULL */
static const ImageMove *find_move(const unsigned char *entry, int r, const ImageMove *move, int moves)
{
    int mode = (page_of(entry) >> 7) & 3, i;
    Tex x;

    read_tex(entry, &x);

    for (i = 0; i < moves; i++, move++)
    {
        if ((mode == move->mode) && ((move->of == 0) || (move->of & (1 << r))) && (x.x0 >= move->x) && (x.x1 <= move->x + (move->w - 1) / (4 >> mode)) &&
            (x.y0 >= move->y) && (x.y1 < move->y + move->h) &&
            ((mode == 2) || ((x.clutX == move->clutX) && (x.clutY == move->clutY))))
        {
            return move;
        }
    }

    return NULL;
}

/* the image's colours: malloc'd, or NULL */
static unsigned short *read_image(const unsigned short *block, const ImageMove *m)
{
    int per = 4 >> m->mode, bits = 4 << m->mode, i;
    const unsigned short *clut = block + m->clutY * BLOCK_W + m->clutX;
    unsigned short *texel = (unsigned short *)malloc((size_t)(m->w * m->h) * sizeof(*texel));

    for (i = 0; (texel != NULL) && (i < m->w * m->h); i++)
    {
        int x = i % m->w, word = block[(m->y + i / m->w) * BLOCK_W + m->x + x / per];

        texel[i] = (unsigned short)((m->mode == 2) ? word : clut[(word >> ((x % per) * bits)) & ((1 << bits) - 1)]);
    }

    return texel;
}

static int new_lines(const ImageMove *m)
{
    return (m->lines != 0) ? m->lines : m->h;
}

/* the entry reads the image at its new place */
static void move_entry(unsigned char *entry, const ImageMove *m)
{
    int page = page_of(entry), clut = ((m->toClutX + BLOCK_W) >> 4) | (m->toClutY << 6), k;
    int u = ((page & 15) * 64 - BLOCK_W - m->x) * (4 >> m->mode) + (m->toX & 63) * 4;

    for (k = 0; k < 3; k++)
    {
        entry[k * 4] = (unsigned char)(entry[k * 4] + u);
        entry[k * 4 + 1] = (unsigned char)(entry[k * 4 + 1] - m->y + m->toY -
            ((entry[k * 4 + 1] - m->y > m->h / 2) ? m->h - new_lines(m) : 0));
    }

    page = (page & 0x60) | ((m->toX + BLOCK_W) >> 6);
    entry[2] = (unsigned char)clut;
    entry[3] = (unsigned char)(clut >> 8);
    entry[6] = (unsigned char)page;
    entry[7] = (unsigned char)(page >> 8);
}

/* the image and its 16 colours, into the block of each room that shows it */
static void write_image(const LinkRoom *room, int rooms, const ImageMove *m, unsigned short *texel)
{
    unsigned short colours[16] = { 0 };
    int gone = m->h - new_lines(m), r, i, k;

    if (gone > 0)
    {
        memmove(texel + (m->h / 2) * m->w, texel + (m->h / 2 + gone) * m->w, (size_t)((m->h - m->h / 2 - gone) * m->w) * sizeof(*texel));
    }

    area_convert_sixteen_colours(texel, m->w, new_lines(m), colours);

    for (r = 0; r < rooms; r++)
    {
        unsigned short *block = block_of(room[r].image);

        if (!(m->rooms & (1 << r)))
        {
            continue;
        }

        for (i = 0; i < m->w * new_lines(m); i++)
        {
            unsigned short *word = &block[(m->toY + i / m->w) * BLOCK_W + m->toX + (i % m->w) / 4];
            int shift = (i % m->w % 4) * 4;

            for (k = 0; colours[k] != texel[i]; k++)
            {
            }

            *word = (unsigned short)((*word & ~(15 << shift)) | (k << shift));
        }

        memcpy(block + m->toClutY * BLOCK_W + m->toClutX, colours, sizeof(colours));
    }
}

/* the room's texture entries, or those of an object's first model: the first,
 * and the size of one */
static long first_entry(const LinkRoom *room, long *end, int *size)
{
    Drm *d = room->level;
    long list = room->object ? ptr(d, ptr(d, FIELD(Object, modelList))) + FIELD(Model, startTextures) : T(d) + T_TEXSTART;

    *end = ptr(d, list + 4);        /* the next field, in a model and in the terrain */
    *size = room->object ? 16 : ENTRY_SIZE;

    return (*end <= d->size) ? ptr(d, list) : 0;
}

int move_images(const LinkRoom *room, int rooms, const ImageMove *move, int moves)
{
    unsigned short **texel = (unsigned short **)calloc((size_t)moves, sizeof(*texel));
    int ok = (texel != NULL), r, i, size;

    /* all images first: a new place can be another image's old one */
    for (r = 0; r < rooms; r++)
    {
        long end = 0, o = (room[r].level != NULL) ? first_entry(&room[r], &end, &size) : 0;

        for (; ok && (o != 0) && (o + ENTRY_SIZE <= end); o += size)
        {
            unsigned char *entry = room[r].level->body + o;
            const ImageMove *m = find_move(entry, r, move, moves);

            if (m == NULL)
            {
                ok = room[r].some && (room[r].base == NULL);
                continue;
            }

            if (texel[m - move] == NULL)
            {
                texel[m - move] = read_image(block_of(room[r].image), m);
                ok = (texel[m - move] != NULL);
            }

            move_entry(entry, m);
        }
    }

    for (i = 0; ok && (i < moves); i++)
    {
        ok = (texel[i] != NULL);
    }

    for (r = 0; ok && (r < rooms); r++)
    {
        if (room[r].base != NULL)
        {
            memcpy(room[r].image + CRM_HEADER, room[r].base + CRM_HEADER, CRM_SIZE - CRM_HEADER);
        }
    }

    for (i = 0; (texel != NULL) && (i < moves); i++)
    {
        if (ok && (texel[i] != NULL))
        {
            write_image(room, rooms, &move[i], texel[i]);
        }

        free(texel[i]);
    }

    free(texel);

    return ok;
}

/* 1 for an entry with 16 colours whose picture and colours are in the block. Some of the game's are not */
static int has_colours(const unsigned char *entry, Tex *x)
{
    read_tex(entry, x);

    return (((page_of(entry) >> 7) & 3) == 0) && (x->x0 >= 0) && (x->x1 < BLOCK_W) && (x->y1 < BLOCK_H) && (x->clutX >= 0) && (x->clutX < BLOCK_W) && (x->clutY < BLOCK_H);
}

/* 1 for one that shows a whole picture of 64 x 64 texels */
static int whole_picture(const unsigned char *entry, Tex *x)
{
    return has_colours(entry, x) && (x->x1 - x->x0 == 15) && (x->y1 - x->y0 == 63);
}

/* 1 if the 64 x 64 texels at the old place of `m` look as those at its new place, in another block */
static int same_picture(const unsigned short *block, const unsigned short *other, const ImageMove *m)
{
    const unsigned short *clut = block + m->clutY * BLOCK_W + m->clutX, *clut2 = other + m->toClutY * BLOCK_W + m->toClutX;
    int same = 1, i;

    for (i = 0; same && (i < 64 * 64); i++)
    {
        const int at = i / 64 * BLOCK_W + i % 64 / 4, shift = i % 4 * 4;

        same = (clut[(block[m->y * BLOCK_W + m->x + at] >> shift) & 15] == clut2[(other[m->toY * BLOCK_W + m->toX + at] >> shift) & 15]);
    }

    return same;
}

void share_pictures(const LinkRoom *from, const LinkRoom *room)
{
    long end, last, size = ENTRY_SIZE, o, r;
    int step;

    for (o = first_entry(from, &end, &step); (o != 0) && (o + size <= end); o += size)
    {
        unsigned char *entry = from->level->body + o;
        Tex x, there;
        ImageMove m;

        if (!has_colours(entry, &x) || (x.x1 > (x.x0 | 15)) || (x.y1 > (x.y0 | 63)))      /* more than one picture's place */
        {
            continue;
        }

        m = (ImageMove){ (short)(x.x0 & ~15), (short)(x.y0 & ~63), 64, 64, 0, (short)x.clutX, (short)x.clutY };

        for (r = first_entry(room, &last, &step); (r != 0) && (r + size <= last); r += size)
        {
            if (whole_picture(room->level->body + r, &there))
            {
                m.toX = (short)there.x0;
                m.toY = (short)there.y0;
                m.toClutX = (short)there.clutX;
                m.toClutY = (short)there.clutY;

                if (same_picture(block_of(from->image), block_of(room->image), &m))
                {
                    move_entry(entry, &m);
                    break;
                }
            }
        }
    }
}

int add_images(const LinkRoom *room, int rooms, const ImageMove *image, int images)
{
    int i, from;

    for (i = 0; i < images; i++, image++)
    {
        unsigned short *texel;

        for (from = 0; !((image->of >> from) & 1); from++)
        {
        }

        texel = read_image(block_of(room[from].image), image);

        if (texel == NULL)
        {
            return 0;
        }

        write_image(room, rooms, image, texel);
        free(texel);
    }

    return 1;
}

void share_images(const LinkRoom *room, const SharedImage *image, int images)
{
    int i, r;

    for (i = 0; i < images; i++, image++)
    {
        const unsigned short *from = block_of(room[image->from].image);

        for (r = 0; (image->rooms >> r) != 0; r++)
        {
            if (image->rooms & (1 << r))
            {
                copy_rect(block_of(room[r].image), image->x, image->y, from, image->x, image->y, image->w, image->h);
                copy_rect(block_of(room[r].image), image->clutX, image->clutY, from, image->clutX, image->clutY, image->colours, 1);
            }
        }
    }
}

void copy_tables(const LinkRoom *room, const ClutCopy *table, int tables)
{
    int i, r;

    for (i = 0; i < tables; i++, table++)
    {
        for (r = 0; (table->rooms >> r) != 0; r++)
        {
            if (table->rooms & (1 << r))
            {
                unsigned short *block = block_of(room[r].image);

                copy_rect(block, table->clutX, table->clutY, block, table->fromX, table->fromY, 16, 1);
            }
        }
    }
}

void flat_images(const LinkRoom *room, const SharedImage *image, int images)
{
    int i, k, r, c;

    for (i = 0; i < images; i++, image++)
    {
        const unsigned short *from = block_of(room[image->from].image);
        const int texels = image->w * image->h * 4;
        long sum[3] = { 0, 0, 0 };
        unsigned short colour = 0;

        for (k = 0; k < texels; k++)
        {
            int word = from[(image->y + k / (image->w * 4)) * BLOCK_W + image->x + k % (image->w * 4) / 4];
            int texel = from[image->clutY * BLOCK_W + image->clutX + ((word >> (k % 4 * 4)) & 15)];

            for (c = 0; c < 3; c++)
            {
                sum[c] += (texel >> (c * 5)) & 31;
            }
        }

        for (c = 0; c < 3; c++)
        {
            colour |= (unsigned short)((sum[c] / texels) << (c * 5));
        }

        colour = (colour == 0) ? 1 : colour;        /* 0 is no colour at all */

        for (r = 0; (image->rooms >> r) != 0; r++)
        {
            for (k = 0; (image->rooms & (1 << r)) && (k < image->colours); k++)
            {
                block_of(room[r].image)[image->clutY * BLOCK_W + image->clutX + k] = colour;
            }
        }
    }
}

int copy_images(Drm *d, const unsigned char *from, unsigned char *to)
{
    const unsigned short *old = (const unsigned short *)(from + CRM_HEADER);
    long o = ptr(d, T(d) + T_TEXSTART), end = ptr(d, T(d) + T_TEXEND);

    for (; o + ENTRY_SIZE <= end; o += ENTRY_SIZE)
    {
        Tex x;

        if (end > d->size)
        {
            return 0;
        }

        read_tex(d->body + o, &x);

        if ((x.x0 < 0) || (x.x1 >= BLOCK_W) || (x.y1 >= BLOCK_H) || (x.clutX < 0) || (x.clutX + x.clutW > BLOCK_W) ||
            (x.clutY >= BLOCK_H))
        {
            return 0;
        }

        copy_rect(block_of(to), x.x0, x.y0, old, x.x0, x.y0, x.x1 - x.x0 + 1, x.y1 - x.y0 + 1);
        copy_rect(block_of(to), x.clutX, x.clutY, old, x.clutX, x.clutY, x.clutW, 1);
    }

    return 1;
}
