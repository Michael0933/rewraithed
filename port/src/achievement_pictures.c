/*
 * The pictures of the port's achievements. They are pieces of textures that the game has:
 *
 *  - The silver emblem of each place, from the room of its warp gate.
 *  - The glyphs of the glyph menu, and the medals of the glyphs.
 *  - Faces of monsters, and other objects.
 *  - The April 14, 1999 prototype's picture of the Reaver, in the colours of each element.
 *
 * The main menu has none of these objects in video memory. So the pieces come from the
 * player's discs at start-up. They go into one texture of the port's own (port/textures.h),
 * and the game's video memory stays as it is.
 *
 * Called from add_achievement_pictures (mod_files.c).
 */
#include "common.h"
#include "achievement_pictures.h"
#include "uncut_reaver.h"
#include "uncut_reaver_icons.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAMPLES         4       /* of the piece for each texel of a picture, each way */
#define HALF            (PICTURE_SIZE / 2)

#define ROOM(area, name) "\\kain2\\area\\" area "\\bin\\" name ".crm"
#define OBJECT(name)    "\\kain2\\object\\" name "\\" name ".crm"

/* `x` and `y` are texels of 16 colours in the file's block. The palette is the game's
 * CLUT word, in the video memory that the block belongs to */
typedef struct
{
    unsigned short palette;
    short x, y;
} Corner;

/* the part of the picture that a piece fills. With SHAPE the piece has the outline of the
 * object's faces that show it */
enum { WHOLE, TOP, BOTTOM, SHAPE };

typedef struct
{
    int left, top, width, height, mirrored;
} Part;

static const Part parts[] =
{
    [WHOLE] = { 0, 0, PICTURE_SIZE, PICTURE_SIZE }, [TOP] = { 0, 0, PICTURE_SIZE, HALF },
    [BOTTOM] = { 0, HALF, PICTURE_SIZE, HALF }, [SHAPE] = { 0, 0, PICTURE_SIZE, PICTURE_SIZE }
};

typedef struct
{
    AchievementPicture picture;
    const char *file;
    unsigned short palette;
    short x, y, width, height;
    int part;
} Piece;

static const Piece pieces[] =
{
    { PICTURE_GATE_UNDER3, ROOM("under", "under3"), 0x3fba, 0, 192, 64, 64, TOP },
    { PICTURE_GATE_UNDER3, ROOM("under", "under3"), 0x3f7a, 1088, 128, 64, 64, BOTTOM },
    { PICTURE_GLYPH_FORCE, OBJECT("glphicon"), 0x3fe0, 0, 0, 63, 31, WHOLE },
    { PICTURE_GLYPH_STONE, OBJECT("glphicon"), 0x3fa0, 0, 31, 63, 31, WHOLE },
    { PICTURE_GLYPH_SOUND, OBJECT("glphicon"), 0x3f60, 0, 62, 63, 31, WHOLE },
    { PICTURE_GLYPH_WATER, OBJECT("glphicon"), 0x3f20, 0, 93, 63, 31, WHOLE },
    { PICTURE_GLYPH_FIRE, OBJECT("glphicon"), 0x3ee0, 0, 124, 63, 31, WHOLE },
    { PICTURE_GLYPH_SUNLIGHT, OBJECT("glphicon"), 0x3ea0, 0, 155, 63, 31, WHOLE },
    { PICTURE_GLYPH_BLANK, OBJECT("glphicon"), 0x3e60, 0, 186, 63, 31, WHOLE },
    { PICTURE_GLYPH_SPIRIT, OBJECT("glphicon"), 0x3e20, 0, 217, 63, 31, WHOLE },
    { PICTURE_MEDAL_FIRE, OBJECT("gfire"), 0x2021, 0, 0, 128, 128, SHAPE },
    { PICTURE_MEDAL_SUNLIGHT, OBJECT("gsnlght"), 0x2021, 0, 0, 128, 128, SHAPE },
    { PICTURE_MEDAL_WATER, OBJECT("gwater"), 0x2060, 0, 0, 128, 128, SHAPE },
    { PICTURE_MEDAL_STONE, OBJECT("gstone"), 0x2061, 0, 0, 128, 128, SHAPE },
    { PICTURE_MEDAL_SOUND, OBJECT("gsound"), 0x122, 0, 0, 128, 128, SHAPE },
    { PICTURE_MEDAL_FORCE, OBJECT("gforce"), 0x30e1, 0, 0, 128, 128, SHAPE },
    { PICTURE_MELCHIAH, OBJECT("skinbos"), 0x3ba4, 320, 128, 64, 64, SHAPE },
    { PICTURE_KAIN, OBJECT("kain"), 0x13a4, 0, 128, 64, 64, SHAPE },
    { PICTURE_ZEPHON, OBJECT("walboss"), 0x2367, 260, 158, 56, 80, SHAPE },
    { PICTURE_MORLOCK, OBJECT("morlock"), 0x2863, 194, 96, 60, 32, SHAPE },
    { PICTURE_RAHAB, OBJECT("alukabss"), 0x23e3, 0, 192, 64, 62, SHAPE },
    { PICTURE_DUMAH, OBJECT("roninbss"), 0x30e4, 192, 192, 64, 64, SHAPE },
    { PICTURE_WORSHIPPER, OBJECT("wrshp"), 0x2e0, 33, 16, 30, 32, SHAPE },
    { PICTURE_HEALTH, OBJECT("healthu"), 0x1020, 0, 0, 64, 64, SHAPE },
    { PICTURE_ENERGY, OBJECT("eaggotu"), 0x1020, 0, 0, 64, 64, SHAPE },
    { PICTURE_HUNTER, OBJECT("hunter"), 0x3060, 0, 128, 64, 64, SHAPE },
    { PICTURE_FLAME, OBJECT("flamej"), 0x60, 32, 0, 32, 32, SHAPE },
    { PICTURE_SKINNER, OBJECT("skinner"), 0x4e3, 66, 98, 60, 28, SHAPE },
    { PICTURE_RONIN, OBJECT("ronin"), 0x2e20, 0, 34, 60, 30, SHAPE },
    { PICTURE_SLUAGH, OBJECT("sluagh"), 0x1360, 0, 98, 32, 30, SHAPE }
};

/* The emblems are quarters of 64 x 64: the left ones, then the right ones. With two, the
 * right half is the left one in a mirror. */
#define QUARTER         64

static const struct
{
    AchievementPicture picture;
    const char *room;
    Corner quarter[4];
} emblems[] =
{
    { PICTURE_GATE_OUT10, "out10", { { 0x333a, 640, 0 }, { 0x31a5, 576, 128 }, { 0x34a5, 640, 64 }, { 0x3365, 576, 192 } } },
    { PICTURE_GATE_CATHY58, "cathy58", { { 0x333a, 256, 0 }, { 0x32ba, 192, 128 }, { 0x32fa, 192, 64 }, { 0x327a, 192, 192 } } },
    { PICTURE_GATE_ADD6, "add6", { { 0x3465, 576, 0 }, { 0x3425, 576, 64 } } },
    { PICTURE_GATE_HUBB4, "hubb4", { { 0x333a, 1152, 0 }, { 0x31a5, 1152, 128 }, { 0x3165, 1152, 64 }, { 0x31e5, 1152, 192 } } },
    { PICTURE_GATE_ORACLE1, "oracle1", { { 0x3125, 320, 67 }, { 0x30e5, 320, 131 } } },
    { PICTURE_GATE_CHRONO17, "chrono17", { { 0x10a5, 320, 0 }, { 0x1025, 256, 128 }, { 0x1065, 256, 64 }, { 0x337a, 256, 192 } } },
    { PICTURE_GATE_CLFPIL3, "clfpil3", { { 0x3325, 512, 64 }, { 0x32a5, 448, 192 }, { 0x3365, 512, 0 }, { 0x32e5, 448, 128 } } },
    { PICTURE_GATE_HUBA8, "huba8", { { 0x39fb, 1600, 0 }, { 0x39fb, 1280, 0 }, { 0x39bb, 1600, 64 }, { 0x3a3b, 1344, 128 } } },
    { PICTURE_GATE_STONE15, "stone15", { { 0x333a, 768, 0 }, { 0x35a5, 704, 128 }, { 0x35e5, 768, 64 }, { 0x3565, 704, 192 } } },
    { PICTURE_GATE_FILL3, "fill3", { { 0x3265, 448, 0 }, { 0x3225, 448, 64 } } },
    { PICTURE_GATE_CITY6, "city6", { { 0x33e5, 512, 128 }, { 0x33a5, 512, 192 } } },
    { PICTURE_GATE_CATHY62, "cathy62", { { 0x31fa, 128, 128 }, { 0x31ba, 128, 192 } } }
};

/* April's picture of the Reaver, with the colours that its object has */
static const Piece reaver = { PICTURE_REAVER_SPECTRAL, UNCUT_SREAVR_CRM, 0x20, 0, 2, 31, 32, WHOLE };

static const struct
{
    AchievementPicture picture;
    int element;
} reavers[] =
{
    { PICTURE_REAVER_SUNLIGHT, REAVER_SUNLIGHT }, { PICTURE_REAVER_WATER, REAVER_WATER }, { PICTURE_REAVER_STONE, REAVER_STONE },
    { PICTURE_REAVER_SPIRIT, REAVER_SPIRIT }, { PICTURE_REAVER_SOUND, REAVER_SOUND }
};

#define LENGTH(list)    ((int)(sizeof(list) / sizeof((list)[0])))
#define FIRST_PAGE_X    512     /* the block's place in video memory */

typedef struct
{
    unsigned char *data;
    int width, height;          /* in halfwords */
} Block;

/* The caller frees `data`, which is NULL without the file */
static int load_block(Block *b, UncutReadFile read, void *ctx, const char *path)
{
    long size = 0;
    unsigned char *data = read(ctx, path, &size);

    memset(b, 0, sizeof(*b));

    if ((data == NULL) || (size < CRM_HEADER))
    {
        free(data);
        return 0;
    }

    b->data = data;
    b->width = data[CRM_HEADER - 8] | (data[CRM_HEADER - 7] << 8);
    b->height = data[CRM_HEADER - 4] | (data[CRM_HEADER - 3] << 8);

    if ((long long)b->width * b->height * 2 > size - CRM_HEADER)
    {
        b->width = 0;           /* a damaged file: nothing of it is read */
    }

    return 1;
}

/* a halfword of the block, or 0, which is a clear texel */
static int halfword(const Block *b, int x, int y)
{
    const unsigned char *at = &b->data[CRM_HEADER + (y * b->width + x) * 2];

    return ((x >= 0) && (x < b->width) && (y >= 0) && (y < b->height)) ? (at[0] | (at[1] << 8)) : 0;
}

static int texel(const Block *b, int palette, int x, int y)
{
    int index = (halfword(b, x / 4, y) >> ((x % 4) * 4)) & 15;

    return halfword(b, (palette & 63) * 16 - FIRST_PAGE_X + index, palette >> 6);
}

/* --- the outline --- */

#define MOST_FACES      64

typedef struct
{
    int x[3], y[3];
} Outline;

static Outline faces[MOST_FACES];
static int face_count;          /* 0: the whole piece shows */

/* the faces of the object that show a part of the piece */
static void find_faces(const Piece *p, UncutReadFile read, void *ctx)
{
    char path[64];
    long size = 0, m, f;
    unsigned char *file;
    Drm d = { 0 };

    face_count = 0;

    if (p->part != SHAPE)
    {
        return;
    }

    snprintf(path, sizeof(path), "%.*s.drm", (int)strlen(p->file) - 4, p->file);
    file = read(ctx, path, &size);

    if ((file != NULL) && drm_load(&d, file, size))
    {
        for (m = 0; (m < g16(&d, offsetof(Object, numModels))) && !d.bad; m++)
        {
            long model = ptr(&d, ptr(&d, offsetof(Object, modelList)) + m * 4);

            for (f = 0; (f < g32(&d, model + offsetof(Model, numFaces))) && !d.bad && (face_count < MOST_FACES); f++)
            {
                long t = ptr(&d, ptr(&d, model + offsetof(Model, faceList)) + f * (long)sizeof(MFace) + offsetof(MFace, color));
                Outline *face = &faces[face_count];
                int i, right = 0, below = 0, left = 0, above = 0;

                if ((t == 0) || ((unsigned short)g16(&d, t + offsetof(TextureMT3, clut)) != p->palette))
                {
                    continue;
                }

                for (i = 0; i < 3; i++)
                {
                    int corner = g16(&d, t + i * 4);        /* u, then v */

                    face->x[i] = ((g16(&d, t + offsetof(TextureMT3, tpage)) & 7) * 256) + (corner & 0xFF) - p->x;
                    face->y[i] = ((corner >> 8) & 0xFF) - p->y;
                    left += face->x[i] < 0;
                    right += face->x[i] >= p->width;
                    above += face->y[i] < 0;
                    below += face->y[i] >= p->height;
                }

                face_count += (left < 3) && (right < 3) && (above < 3) && (below < 3);
            }
        }
    }

    drm_free(&d);
    free(file);
}

/* a texel of the piece. A face covers its edges too */
static int is_covered(int x, int y)
{
    int i, k;

    for (i = 0; i < face_count; i++)
    {
        const Outline *f = &faces[i];
        int area = (f->x[1] - f->x[0]) * (f->y[2] - f->y[0]) - (f->x[2] - f->x[0]) * (f->y[1] - f->y[0]);
        int inside = (area != 0);

        for (k = 0; k < 3; k++)
        {
            int n = (k + 1) % 3;
            int side = (f->x[n] - f->x[k]) * (y - f->y[k]) - (x - f->x[k]) * (f->y[n] - f->y[k]);

            inside &= ((area > 0) ? side : -side) >= -abs(area) / 50;
        }

        if (inside)
        {
            return 1;
        }
    }

    return face_count == 0;
}

/* --- the pictures --- */

static unsigned char *pixel(unsigned char *rgba, AchievementPicture picture, int x, int y)
{
    return &rgba[((PICTURE_V(picture) + y) * PICTURE_TEXTURE + PICTURE_U(picture) + x) * 4];
}

/* The piece into a part of its picture: 1 if one of its texels is not clear. The alpha tells
 * how much of a texel the piece covers. */
static int draw_piece(unsigned char *rgba, const Block *b, const Piece *p, const Part *to)
{
    int x, y, i, seen = 0;

    for (y = 0; y < to->height; y++)
    {
        for (x = 0; x < to->width; x++)
        {
            unsigned char *out = pixel(rgba, p->picture, to->left + (to->mirrored ? to->width - 1 - x : x), to->top + y);
            int sum[3] = { 0 }, count = 0;

            for (i = 0; i < SAMPLES * SAMPLES; i++)
            {
                int u = (x * SAMPLES + i % SAMPLES) * p->width / (to->width * SAMPLES);
                int v = (y * SAMPLES + i / SAMPLES) * p->height / (to->height * SAMPLES);
                int c = texel(b, p->palette, p->x + u, p->y + v);

                if ((c != 0) && is_covered(u, v))
                {
                    sum[0] += c & 31;
                    sum[1] += (c >> 5) & 31;
                    sum[2] += (c >> 10) & 31;
                    count++;
                }
            }

            for (i = 0; (i < 3) && (count > 0); i++)
            {
                out[i] = (unsigned char)(sum[i] * 255 / (31 * count));
            }

            out[3] = (unsigned char)(count * 255 / (SAMPLES * SAMPLES));
            seen |= count;
        }
    }

    return seen != 0;
}

static int draw_emblem(unsigned char *rgba, int n, const Block *b)
{
    int i, seen = 0;

    for (i = 0; i < 4; i++)
    {
        int mirrored = (i >= 2) && (emblems[n].quarter[2].palette == 0);
        const Corner *c = &emblems[n].quarter[mirrored ? i - 2 : i];
        Piece p = { .picture = emblems[n].picture, .palette = c->palette, .x = c->x, .y = c->y, .width = QUARTER, .height = QUARTER };
        Part to = { (i / 2) * HALF, (i % 2) * HALF, HALF, HALF, mirrored };

        seen |= draw_piece(rgba, b, &p, &to);
    }

    return seen;
}

/* the colours of the four corners (0x00BBGGRR, 0x80 leaves the texel as it is) over a picture */
static void tint(unsigned char *rgba, AchievementPicture picture, const unsigned long corner[4])
{
    int x, y, i, k;

    for (y = 0; y < PICTURE_SIZE; y++)
    {
        for (x = 0; x < PICTURE_SIZE; x++)
        {
            unsigned char *out = pixel(rgba, picture, x, y);

            for (i = 0; i < 3; i++)
            {
                long sum = 0;

                for (k = 0; k < 4; k++)
                {
                    sum += ((corner[k] >> (i * 8)) & 0xFF) * ((k & 1) ? x : PICTURE_SIZE - 1 - x) * ((k & 2) ? y : PICTURE_SIZE - 1 - y);
                }

                sum = out[i] * (sum / ((PICTURE_SIZE - 1) * (PICTURE_SIZE - 1))) / 128;
                out[i] = (unsigned char)((sum > 255) ? 255 : sum);
            }
        }
    }
}

static int draw_reavers(unsigned char *rgba, UncutReadFile readApril, void *april)
{
    long size = 0, tune, i, k;
    unsigned char *file = readApril(april, UNCUT_SREAVR_DRM, &size);
    unsigned long colour[4];
    Drm object = { 0 };
    Block b;
    int count = 0;

    if (load_block(&b, readApril, april, UNCUT_SREAVR_CRM) && (file != NULL) && drm_load(&object, file, size) &&
        ((tune = ptr(&object, offsetof(Object, data))) != 0))
    {
        for (i = 0; i <= LENGTH(reavers); i++)
        {
            Piece p = reaver;

            if (i < LENGTH(reavers))
            {
                p.picture = reavers[i].picture;
            }

            for (k = 0; k < 4; k++)
            {
                colour[k] = g32(&object, tune + ((i < LENGTH(reavers)) ? (long)offsetof(ReaverTuneData, icon_colors) + ((reavers[i].element - REAVER_FIRST) * 4 + k) * 4
                                                                      : (long)offsetof(ReaverTuneData, spectralInnerGlowColor)));
            }

            if (!object.bad && draw_piece(rgba, &b, &p, &parts[WHOLE]))
            {
                tint(rgba, p.picture, colour);
                count++;
            }
        }
    }

    drm_free(&object);
    free(file);
    free(b.data);

    return count;
}

static void tell_missing(const char *file)
{
    printf("[rewraithed] achievements: no picture from %s\n", file);
}

int port_achievement_pictures(UncutReadFile readMain, UncutReadFile readApril, void *april,
                              unsigned char rgba[PICTURE_TEXTURE * PICTURE_TEXTURE * 4])
{
    const char *open = "";
    char path[64];
    Block b = { 0 };
    int i, count = 0;

    memset(rgba, 0, PICTURE_TEXTURE * PICTURE_TEXTURE * 4);

    for (i = 0; i < LENGTH(pieces); i++)
    {
        const Piece *p = &pieces[i];

        if (strcmp(open, p->file) != 0)
        {
            free(b.data);
            load_block(&b, readMain, NULL, p->file);
            open = p->file;
        }

        find_faces(p, readMain, NULL);

        if ((b.data != NULL) && draw_piece(rgba, &b, p, &parts[p->part]))
        {
            count += (p->part != BOTTOM);
        }
        else
        {
            tell_missing(p->file);
        }
    }

    free(b.data);
    face_count = 0;

    for (i = 0; i < LENGTH(emblems); i++)
    {
        area_path(emblems[i].room, "crm", path, sizeof(path));

        if (load_block(&b, readMain, NULL, path) && draw_emblem(rgba, i, &b))
        {
            count++;
        }
        else
        {
            tell_missing(path);
        }

        free(b.data);
    }

    if (readApril != NULL)
    {
        i = draw_reavers(rgba, readApril, april);
        count += i;

        if (i == 0)
        {
            tell_missing(UNCUT_SREAVR_CRM);
        }
    }

    return count;
}
