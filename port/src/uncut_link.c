/*
 * -uncut: a way between two rooms that their data no longer has. The doorways
 * get their stream portals and signals. Both rooms show the right textures
 * through them.
 *
 * Video memory holds the textures of one room (the .crm of the room that
 * Raziel is in). The rooms next to it are drawn from the same block, so it
 * must have their images where their texture entries look. Rooms that were
 * not converted as neighbours (lost_levels.c) do not have this.
 *
 * The callers change copies of the rooms at start-up (uncut_lair_retreat.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lost_levels.h"
#include "uncut_link.h"

/* --- doorways --- */

long signal_face(Drm *d, int num)
{
    long faces = ptr(d, T(d) + T_FACES), signals = ptr(d, T(d) + T_SIGNALS), i;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES) - 1) && !d->bad; i++)
    {
        long f = faces + i * FACE_SIZE;
        long off = g16(d, f + 10) & 0xFFFF;

        if ((d->body[f + 6] & 0xC0) && (off != 0xFFFF) && (g16(d, signals + off + 4) == num))
        {
            return f;
        }
    }

    return 0;
}

int add_signal(Drm *d, int num, int stream)
{
    long end = ptr(d, 0xD4);

    insert(d, end, stream ? 40 : 12);
    p16(d, end + 4, num);

    if (stream)
    {
        p32(d, end, 1);
        p32(d, end + 8, SIGNAL_STREAM);
        p32(d, end + 12, num);
    }

    p32(d, end + (stream ? 36 : 8), SIGNAL_END);

    return (int)(end - ptr(d, T(d) + T_SIGNALS));
}

/* the portal of doorway `num`, or 0 */
static long find_portal(Drm *d, int num)
{
    long units = ptr(d, T(d) + T_PORTALS), i;

    for (i = 0; (i < g32(d, units)) && !d->bad; i++)
    {
        if (g32(d, units + 4 + i * PORTAL_SIZE + 0x10) == num)
        {
            return units + 4 + i * PORTAL_SIZE;
        }
    }

    return 0;
}

/* a new portal with the shape of the trigger's two faces */
static long add_portal(Drm *d, int num)
{
    long units = ptr(d, T(d) + T_PORTALS), count = g32(d, units), portal = units + 4 + count * PORTAL_SIZE, face, vertices;
    int low[3] = { 0x7FFF, 0x7FFF, 0x7FFF }, high[3] = { -0x8000, -0x8000, -0x8000 }, i, k;

    insert(d, portal, PORTAL_SIZE);
    p32(d, units, count + 1);
    p32(d, portal + 0x10, num);
    face = signal_face(d, num);
    vertices = ptr(d, T(d) + T_VERTICES);

    /* the two triangles at 0x2C and 0x44, three corners of 8 bytes each */
    for (i = 0; i < 6; i++)
    {
        long v = vertices + (g16(d, face + (i / 3) * FACE_SIZE + (i % 3) * 2) & 0xFFFF) * VERTEX_SIZE;

        for (k = 0; k < 3; k++)
        {
            int c = g16(d, v + k * 2);

            p16(d, portal + 0x2C + i * 8 + k * 2, c);
            low[k] = (c < low[k]) ? c : low[k];
            high[k] = (c > high[k]) ? c : high[k];
        }
    }

    for (k = 0; k < 3; k++)
    {
        p16(d, portal + 0x18 + k * 2, low[k]);
        p16(d, portal + 0x20 + k * 2, high[k]);
    }

    return portal;
}

int link_doorway(Drm *d, int num, const char *target, int there)
{
    long face = signal_face(d, num), portal, signal;
    char name[16];
    int off;

    if ((ptr(d, T(d) + T_PORTALS) == 0) || (face == 0) || (g16(d, face + 10) != g16(d, face + FACE_SIZE + 10)))
    {
        return 0;
    }

    snprintf(name, sizeof(name), "%s,%d", target, there);

    if ((portal = find_portal(d, num)) == 0)
    {
        portal = add_portal(d, num);
    }

    set_name16(d, portal, name);
    p32(d, portal + 0x14, hash_unit(target));
    face = signal_face(d, num);
    signal = ptr(d, T(d) + T_SIGNALS) + (g16(d, face + 10) & 0xFFFF);

    if (g32(d, signal + 8) != SIGNAL_STREAM)
    {
        off = add_signal(d, num, 1);
        face = signal_face(d, num);
        p16(d, face + 10, off);
        p16(d, face + FACE_SIZE + 10, off);
        signal = ptr(d, T(d) + T_SIGNALS) + off;
    }

    p32(d, signal + 16, hash_unit(target));
    set_name16(d, signal + 20, name);

    return !d->bad;
}

/* --- textures --- */

static unsigned short *block_of(unsigned char *image)
{
    return (unsigned short *)(image + CRM_HEADER);
}

static int page_of(const unsigned char *entry)
{
    return entry[6] | (entry[7] << 8);
}

/* the move that has the image of a texture entry, or NULL */
static const ImageMove *find_move(const unsigned char *entry, const ImageMove *move, int moves)
{
    int mode = (page_of(entry) >> 7) & 3, i;
    Tex x;

    read_tex(entry, &x);

    for (i = 0; i < moves; i++, move++)
    {
        if ((mode == move->mode) && (x.x0 >= move->x) && (x.x1 <= move->x + (move->w - 1) / (4 >> mode)) &&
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

/* the entry reads the image at its new place */
static void move_entry(unsigned char *entry, const ImageMove *m)
{
    int page = page_of(entry), clut = ((m->toClutX + BLOCK_W) >> 4) | (m->toClutY << 6), k;
    int u = ((page & 15) * 64 - BLOCK_W - m->x) * (4 >> m->mode) + (m->toX & 63) * 4;

    for (k = 0; k < 3; k++)
    {
        entry[k * 4] = (unsigned char)(entry[k * 4] + u);
        entry[k * 4 + 1] = (unsigned char)(entry[k * 4 + 1] - m->y + m->toY);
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
    int r, i, k;

    lost_levels_sixteen_colours(texel, m->w, m->h, colours);

    for (r = 0; r < rooms; r++)
    {
        unsigned short *block = block_of(room[r].image);

        if (!(m->rooms & (1 << r)))
        {
            continue;
        }

        for (i = 0; i < m->w * m->h; i++)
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

int move_images(const LinkRoom *room, int rooms, const ImageMove *move, int moves)
{
    unsigned short **texel = (unsigned short **)calloc((size_t)moves, sizeof(*texel));
    int ok = (texel != NULL), r, i;

    /* all images first: a new place can be another image's old one */
    for (r = 0; r < rooms; r++)
    {
        Drm *d = room[r].level;
        long o = (d != NULL) ? ptr(d, T(d) + T_TEXSTART) : 0, end = (d != NULL) ? ptr(d, T(d) + T_TEXEND) : 0;

        for (; ok && (o + ENTRY_SIZE <= end); o += ENTRY_SIZE)
        {
            const ImageMove *m = (end <= d->size) ? find_move(d->body + o, move, moves) : NULL;

            if ((ok = (m != NULL)) != 0)
            {
                if (texel[m - move] == NULL)
                {
                    texel[m - move] = read_image(block_of(room[r].image), m);
                    ok = (texel[m - move] != NULL);
                }

                move_entry(d->body + o, m);
            }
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
