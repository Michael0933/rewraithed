/*
 * -uncut: the Spirit Glyph's pickup as the seventh of the disc's relics.
 *
 * No disc has this relic. The prototypes have a simple pickup for the glyph, and the disc
 * has relics for the six others. They differ only in the sign and in the effects. So at start-up:
 *
 *  - The object is the disc's Fire relic with the name of April's pickup (ispirit), which
 *    uncut_spirit.c and the map know. It has no flame and no sound.
 *  - The stone comes from all six relics: for each pixel, those that have no sign near it.
 *    April's icons of the glyph menu tell where the signs are.
 *  - The sign goes into it in the same way as the six. The light comes from above, so the upper
 *    edges have a dark line, and the lower ones have a white line outside.
 *  - The sparks are April's, in April's green for this glyph. They start at the relic's rim. They
 *    take two records of the shared effects (particle.drm) that no object and no code starts.
 *
 * Called from uncut_files.c at start-up.
 */
#include "common.h"

#include "uncut_spirit_relic.h"
#include "uncut_reaver_icons.h"     /* April's icons */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIRE_RELIC      "gfire"
#define FIRST_SPARKS    254             /* of the shared effects, and the next one */

/* --- the picture --- */

#define RELIC           128             /* texels each way */
#define PALETTE_ROW     RELIC           /* of the Fire relic's texture */
#define PALETTE_X       16              /* in halfwords. The flame's is before it */
#define WIDTH           32
#define COLOURS         16
#define ICON_WIDTH      64
#define ICON_HEIGHT     31
#define NEAR            5               /* texels from a sign to clean stone */

#define FINE            4               /* the sign is this much larger */
#define LARGE           (RELIC * FINE)
#define MIDDLE_X        (LARGE / 2)     /* of the sign. The relic's ring is a little over the picture's middle */
#define MIDDLE_Y        (LARGE / 2 - 6)
#define RING            158             /* the radius inside the ring */
#define EDGE            7               /* the width of the lines */
#define DARK_LINE       -62
#define WHITE_LINE      125
#define FLOOR           -17

/* `palette` is the game's CLUT word. `icon` is the sign's place in April's glyph menu */
static const struct
{
    const char *name;
    int palette, icon;
} relics[] =
{
    { FIRE_RELIC, 0x2021, 2 }, { "gforce", 0x30E1, 5 }, { "gsnlght", 0x2021, 0 }, { "gstone", 0x2061, 3 },
    { "gsound", 0x0122, 6 }, { "gwater", 0x2060, 1 }
};

#define RELICS          COUNT(relics)
#define SPIRIT_ICON     4

/* A picture that shows a sign. The sign is darker than `level`, or brighter */
typedef struct
{
    const unsigned char *pixels;
    int bytes, width, height;
    int size;                           /* of the whole picture on the large relic */
    int level, dark;
    int blur;                           /* smaller parts than this go */
} Source;

/* A picture of 16 colours at the left of a block, from the row `top`, as RGB */
static int read_rgb(const CrmBlock *b, int palette, int top, int width, int height, unsigned char *rgb)
{
    int x, y, k;

    if ((width > b->width * 4) || (top + height > b->height) || ((palette & 63) * 16 - BLOCK_W + COLOURS > b->width) || ((palette >> 6) >= b->height))
    {
        return 0;
    }

    for (y = 0; y < height; y++)
    {
        for (x = 0; x < width; x++, rgb += 3)
        {
            const int colour = crm_texel(b, palette, x, top + y);

            for (k = 0; k < 3; k++)
            {
                rgb[k] = (unsigned char)(((colour >> (k * 5)) & 31) * 255 / 31);
            }
        }
    }

    return 1;
}

/* the brightness of a source between its pixels, 0 to 255 */
static double brightness(const Source *s, double x, double y)
{
    const int left = (int)x, top = (int)y;
    double sum = 0;
    int i, k;

    for (i = 0; i < 4; i++)
    {
        const int column = left + (i & 1), row = top + (i >> 1);
        const double share = ((i & 1) ? x - left : 1 - (x - left)) * ((i >> 1) ? y - top : 1 - (y - top));

        for (k = 0; (k < 3) && (column < s->width) && (row < s->height); k++)
        {
            sum += share * s->pixels[(row * s->width + column) * s->bytes + k] / 3;
        }
    }

    return sum;
}

/* the middle of 2 * reach + 1 values around each one, for rows (step 1) or columns (step LARGE) */
static void blur_lines(const float *in, float *out, int step, int reach)
{
    const int next = (step == 1) ? LARGE : 1;
    int line, i;

    for (line = 0; line < LARGE; line++)
    {
        const float *from = in + line * next;
        float sum = 0;

        for (i = 0; i < LARGE + reach; i++)
        {
            sum += (i < LARGE) ? from[i * step] : 0;
            sum -= (i > 2 * reach) ? from[(i - 2 * reach - 1) * step] : 0;

            if (i >= reach)
            {
                out[line * next + (i - reach) * step] = sum / (2 * reach + 1);
            }
        }
    }
}

/* 1 where the sign is, inside the relic's ring */
static void make_sign(const Source *s, unsigned char *sign)
{
    static float a[LARGE * LARGE], b[LARGE * LARGE];
    int x, y, i;

    for (y = 0; y < LARGE; y++)
    {
        for (x = 0; x < LARGE; x++)
        {
            const double u = s->width * (0.5 + (x + 0.5 - MIDDLE_X) / s->size) - 0.5, v = s->height * (0.5 + (y + 0.5 - MIDDLE_Y) / s->size) - 0.5;
            const int inside = (u >= 0) && (v >= 0) && (u < s->width) && (v < s->height);

            a[y * LARGE + x] = (float)(inside && ((brightness(s, u, v) < s->level) == s->dark));
        }
    }

    for (i = 0; i < 2; i++)
    {
        blur_lines(a, b, 1, s->blur);
        blur_lines(b, a, LARGE, s->blur);
    }

    for (i = 0; i < LARGE * LARGE; i++)
    {
        x = i % LARGE - MIDDLE_X;
        y = i / LARGE - MIDDLE_Y;
        sign[i] = (a[i] > 0.5f) && (x * x + y * y < RING * RING);
    }
}

/* the sign at a place of April's glyph menu */
static int april_sign(const CrmBlock *sheet, int place, unsigned char *sign)
{
    static unsigned char icon[ICON_WIDTH * ICON_HEIGHT * 3];
    const Source s = { icon, 3, ICON_WIDTH, ICON_HEIGHT, 352, 150, 0, 3 };

    if (!read_rgb(sheet, ((BLOCK_H - 1 - place) << 6) | (BLOCK_W >> 4), place * ICON_HEIGHT, ICON_WIDTH, ICON_HEIGHT, icon))
    {
        return 0;
    }

    make_sign(&s, sign);

    return 1;
}

/* 1 where the sign, or its line, can be in the picture */
static void mark_near(const unsigned char *sign, unsigned char *marked)
{
    int i, x, y;

    memset(marked, 0, RELIC * RELIC);

    for (i = 0; i < LARGE * LARGE; i++)
    {
        for (y = -NEAR; sign[i] && (y <= NEAR); y++)
        {
            for (x = -NEAR; x <= NEAR; x++)
            {
                marked[(i / LARGE / FINE + y) * RELIC + i % LARGE / FINE + x] = 1;
            }
        }
    }
}

static int compare(const void *a, const void *b)
{
    return *(const unsigned char *)a - *(const unsigned char *)b;
}

/* The middle value of the relics that have no sign near the pixel, or of all */
static void make_stone(unsigned char (*picture)[RELIC * RELIC * 3], unsigned char (*marked)[RELIC * RELIC], unsigned char *stone)
{
    unsigned char value[COUNT(relics)];
    int i, r, n, all;

    for (i = 0; i < RELIC * RELIC * 3; i++)
    {
        for (r = 0, all = 1; r < RELICS; r++)
        {
            all &= marked[r][i / 3];
        }

        for (r = 0, n = 0; r < RELICS; r++)
        {
            if (all || !marked[r][i / 3])
            {
                value[n++] = picture[r][i];
            }
        }

        qsort(value, n, 1, compare);
        stone[i] = (unsigned char)((value[(n - 1) / 2] + value[n / 2]) / 2);
    }
}

/* what the sign adds to the stone at a texel */
static int cut(const unsigned char *sign, int x, int y)
{
    int sum = 0, i;

    for (i = 0; i < FINE * FINE; i++)
    {
        const int row = y * FINE + i / FINE, at = row * LARGE + x * FINE + i % FINE;
        const int above = (row >= EDGE) && sign[at - EDGE * LARGE];

        sum += sign[at] ? FLOOR + (above ? 0 : DARK_LINE) : (above ? WHITE_LINE : 0);
    }

    return sum / (FINE * FINE);
}

/* the nearest colour of the relic's palette */
static int nearest(const CrmBlock *texture, const int colour[3])
{
    int best = 0, least = 0x7FFFFFFF, i, k;

    for (i = 0; i < COLOURS; i++)
    {
        int distance = 0;

        for (k = 0; k < 3; k++)
        {
            const int step = ((crm_word(texture, PALETTE_X + i, PALETTE_ROW) >> (k * 5)) & 31) * 255 / 31 - colour[k];

            distance += step * step;
        }

        if (distance < least)
        {
            least = distance;
            best = i;
        }
    }

    return best;
}

/* The Fire relic's texture without its flame gets the stone with the sign */
static void draw_relic(CrmBlock *texture, const unsigned char *stone, const unsigned char *sign)
{
    int x, y, k;

    for (y = 0; y < RELIC; y++)
    {
        for (x = 0; x < RELIC; x++)
        {
            unsigned char *at = texture->data + CRM_HEADER + y * WIDTH * 2 + x / 2;
            const int add = cut(sign, x, y);
            int colour[3], index;

            for (k = 0; k < 3; k++)
            {
                const int sum = stone[(y * RELIC + x) * 3 + k] + add;

                colour[k] = (sum < 0) ? 0 : (sum > 255) ? 255 : sum;
            }

            index = nearest(texture, colour);
            *at = (unsigned char)((x & 1) ? (*at & 0x0F) | (index << 4) : (*at & 0xF0) | index);
        }
    }

    texture->data[CRM_HEIGHT] = PALETTE_ROW + 1;
}

/* --- the object --- */

#define TEXTURE_SIZE    (CRM_HEADER + (PALETTE_ROW + 1) * WIDTH * 2)
#define FLAG_SOUNDS     0x4             /* oflags2: it has sounds (INSTANCE.c) */
#define PARTICLE        5               /* ObjectEffect.effectNumber (FX_StartInstanceEffect) */
#define EFFECTS         3

/* The Fire relic becomes the Spirit Glyph's */
static int change_object_data(Drm *d)
{
    const long name = ptr(d, FIELD(Object, name)), data = ptr(d, FIELD(Object, data)), effects = ptr(d, FIELD(Object, effectList));
    int i;

    if ((name == 0) || (name + 8 > d->size) || (memcmp(d->body + name, "gfire___", 8) != 0) || (data == 0) ||
        (g16(d, FIELD(Object, vramSize.w)) != WIDTH) || (g16(d, FIELD(Object, vramSize.h)) <= PALETTE_ROW) ||
        (effects == 0) || (g16(d, FIELD(Object, numberOfEffects)) != EFFECTS) || (effects + EFFECTS * SIZE(ObjectEffect) > d->size))
    {
        return 0;
    }

    memcpy(d->body + name, "ispirit_", 8);
    p16(d, FIELD(Object, numModels), 1);                    /* the flame is the second one */
    p32(d, FIELD(Object, oflags2), g32(d, FIELD(Object, oflags2)) & ~FLAG_SOUNDS);
    p16(d, FIELD(Object, vramSize.h), PALETTE_ROW + 1);
    p16(d, data + FIELD(PhysObCollectibleProperties, collectValue), 0);     /* uncut_spirit.c and uncut_glyphs.c answer for it */

    for (i = 0; i < EFFECTS; i++)
    {
        ObjectEffect *effect = (ObjectEffect *)(d->body + effects) + i;

        memset(effect, 0, sizeof(*effect));
        effect->effectNumber = PARTICLE;
        effect->modifierList[0] = FIRST_SPARKS + (i > 0);   /* the second sparks come two times */
    }

    return !d->bad;
}

/* The Fire relic's texture becomes the Spirit Glyph's: NULL, or the file that is not as expected */
static const char *make_picture(UncutReadFile readMain, UncutReadFile readApril, void *ctx, const unsigned char *skin, CrmBlock *texture)
{
    static unsigned char picture[COUNT(relics)][RELIC * RELIC * 3], marked[COUNT(relics)][RELIC * RELIC];
    static unsigned char stone[RELIC * RELIC * 3], sign[LARGE * LARGE];
    static char path[64];
    const Source own = { skin, 4, SPIRIT_SKIN_SIDE, SPIRIT_SKIN_SIDE, 625, 38, 1, 5 };
    const char *wrong = NULL;
    CrmBlock sheet, b;
    int r;

    crm_load(&sheet, readApril, ctx, UNCUT_GLPHICON_CRM);

    for (r = 0; (r < RELICS) && (wrong == NULL); r++)
    {
        snprintf(path, sizeof(path), "\\kain2\\object\\%s\\%s.crm", relics[r].name, relics[r].name);
        crm_load(&b, readMain, ctx, path);

        if (!read_rgb(&b, relics[r].palette, 0, RELIC, RELIC, picture[r]))
        {
            wrong = path;
        }
        else if (!april_sign(&sheet, relics[r].icon, sign))
        {
            wrong = "April's " UNCUT_GLPHICON_CRM;
        }
        else
        {
            mark_near(sign, marked[r]);
        }

        free(b.data);
    }

    if (wrong == NULL)
    {
        if (skin != NULL)
        {
            make_sign(&own, sign);
        }
        else
        {
            april_sign(&sheet, SPIRIT_ICON, sign);      /* the last one in it is the Water Glyph's */
        }

        make_stone(picture, marked, stone);
        draw_relic(texture, stone, sign);
    }

    free(sheet.data);

    return wrong;
}

int uncut_spirit_relic(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                       const unsigned char *skin, char *report, size_t reportSize)
{
    long size = 0, outSize = 0;
    unsigned char *file = readMain(ctx, "\\kain2\\object\\" FIRE_RELIC "\\" FIRE_RELIC ".drm", &size), *out = NULL;
    const char *wrong = "the disc's " FIRE_RELIC ".drm";
    CrmBlock texture;
    Drm d = { 0 };

    if (crm_load(&texture, readMain, ctx, "\\kain2\\object\\" FIRE_RELIC "\\" FIRE_RELIC ".crm") &&
        (texture.width == WIDTH) && drm_load(&d, file, size) && change_object_data(&d) &&
        ((wrong = make_picture(readMain, readApril, ctx, skin, &texture)) == NULL) && ((out = drm_save(&d, &outSize)) != NULL))
    {
        add(ctx, UNCUT_ISPIRIT_DRM, out, outSize);
        add(ctx, UNCUT_ISPIRIT_CRM, texture.data, TEXTURE_SIZE);
    }

    snprintf(report, reportSize, (out != NULL) ? "the Spirit Glyph's relic, with the sign of %s" : "%s is not as expected",
        (out == NULL) ? wrong : (skin != NULL) ? "the Remaster" : "April's menu");
    free(out);
    drm_free(&d);
    free(texture.data);
    free(file);

    return out != NULL;
}

/* --- the sparks --- */

/* A record in April: a word, then the disc's fields. There the values from `accx` to the colours are shorts */
#define APRIL_WORD      4
#define ACCX            FIELD(GenericParticleParams, accx)
#define COLOUR          FIELD(GenericParticleParams, startColor_red)
#define APRIL_COLOUR    (ACCX + (COLOUR - ACCX) * 2)
#define APRIL_SPARKS    (APRIL_WORD + APRIL_COLOUR + SIZE(GenericParticleParams) - COLOUR)

/* a record of April's effects at `to`, in the disc's form. It starts at the relic's rim */
static void copy_sparks(Drm *d, long to, Drm *april, int number, int radius, long colour)
{
    const long list = ptr(april, ptr(april, FIELD(Object, data)) + FIELD(GenericFXObject, ParticleList)), from = list + number * APRIL_SPARKS;
    unsigned char *out = d->body + to;
    const unsigned char *in = april->body + from + APRIL_WORD;
    int k;

    if ((list == 0) || (from + APRIL_SPARKS > april->size) || (to + SIZE(GenericParticleParams) > d->size))
    {
        d->bad = 1;
        return;
    }

    memcpy(out, in, ACCX);

    for (k = ACCX; k < COLOUR; k++)
    {
        out[k] = in[ACCX + (k - ACCX) * 2];
    }

    memcpy(out + COLOUR, in + APRIL_COLOUR, SIZE(GenericParticleParams) - COLOUR);
    p16(d, to + FIELD(GenericParticleParams, birthRadius), radius);
    p16(d, to + FIELD(GenericParticleParams, startSegment), 0);     /* and the end. The relic has one */
    p16(d, to + COLOUR, colour);
    out[FIELD(GenericParticleParams, startColor_blue)] = (unsigned char)(colour >> 16);
}

/* April's glphicon has four corner colours for each glyph, after two numbers and the costs. The upper ones are dark */
#define MENU_COLOURS   12
#define CORNER_COLOURS  16

int uncut_spirit_sparks(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                        char *report, size_t reportSize)
{
    long size[3] = { 0 }, outSize = 0;
    unsigned char *file[3] = { readMain(ctx, UNCUT_PARTICLE_DRM, &size[0]), readApril(ctx, UNCUT_PARTICLE_DRM, &size[1]),
        readApril(ctx, "\\kain2\\object\\glphicon\\glphicon.drm", &size[2]) }, *out = NULL;
    Drm d[3] = { { 0 } };
    int i;

    if (drm_load(&d[0], file[0], size[0]) && drm_load(&d[1], file[1], size[1]) && drm_load(&d[2], file[2], size[2]))
    {
        const long list = ptr(&d[0], ptr(&d[0], FIELD(Object, data)) + FIELD(GenericFXObject, ParticleList));
        const long colours = ptr(&d[2], FIELD(Object, data)) + MENU_COLOURS + SPIRIT_ICON * CORNER_COLOURS;

        copy_sparks(&d[0], list + FIRST_SPARKS * SIZE(GenericParticleParams), &d[1], 24, 150, g32(&d[2], colours));
        copy_sparks(&d[0], list + (FIRST_SPARKS + 1) * SIZE(GenericParticleParams), &d[1], 5, 190, g32(&d[2], colours + 8));

        if ((list != 0) && !d[0].bad && !d[1].bad && !d[2].bad && ((out = drm_save(&d[0], &outSize)) != NULL))
        {
            add(ctx, UNCUT_PARTICLE_DRM, out, outSize);
        }
    }

    snprintf(report, reportSize, "%s", (out != NULL) ? "the sparks of the Spirit Glyph's relic" :
        "no sparks for the Spirit Glyph's relic: the effects of the disc or of the April disc are not as expected");
    free(out);

    for (i = 0; i < 3; i++)
    {
        drm_free(&d[i]);
        free(file[i]);
    }

    return out != NULL;
}
