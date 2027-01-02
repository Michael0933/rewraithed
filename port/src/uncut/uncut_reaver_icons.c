/*
 * -uncut: the six Reavers in the pause screen, as in the April 14, 1999 prototype.
 * Each element has a small picture. It has its colours when Raziel has the element,
 * else it is dark grey. Without the wraith blade there are no pictures.
 *
 * April's sreavr.drm has the picture as a second model, a texture (sreavr.crm)
 * and the colours of its corners after the colours of the blades. At start-up
 * the three go into the disc's object, which has none of them.
 *
 * Under the picture is the Spirit Glyph's icon for the glyph menu, the fifth one of
 * April's glphicon.crm. The disc's own sheet is full, and the game keeps the Reaver's
 * object in memory. The two take 16 x 66 of the video memory for objects. Without a
 * place there, or without the April disc, the game does not show them.
 *
 * April's test of the abilities is two bits off, and lights Sunlight for the
 * Spectral Reaver. Here each picture shows its own element.
 *
 * Called from uncut_files.c at start-up, and from HUD_Draw (GLYPH.c) and
 * FX_MakeGlyphIcon (FX.c) through fixups.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/OBTABLE.h"

#include "uncut_reaver.h"
#include "uncut_reaver_icons.h"
#include "port_options.h"

extern GameTracker gameTrackerX;

#define ICONS           (REAVER_LAST - REAVER_FIRST + 1)
#define ICON_WIDTH      24
#define ICON_HEIGHT     32
#define ICON_X          328
#define ICON_Y          20      /* in the pause screen */
#define ICON_AWAY       -64
#define ICON_DARK       0x181818
#define ICON_MODEL      1
#define ICON_TEXTURE    1
#define PAUSE           6       /* gameMode */
#define WRAITH_BLADE    0x8     /* of Raziel's abilities */

/* the texture, in halfwords */
#define BLOCK_WIDTH     16
#define BLOCK_HEIGHT    34
#define TEXTURE_FACES   2
#define FACE_TEXTURES   3

/* April's sheet of icons has the block's width. A palette is one row of it, and the first one is in the last row */
#define ROW_BYTES       (BLOCK_WIDTH * 2)
#define SHEET_ROWS      256
#define GLYPH_ROWS      31
#define GLYPH_SPIRIT    4       /* its place in the sheet */
#define PALETTE_ROW     (BLOCK_HEIGHT + GLYPH_ROWS)
#define BOTH_ROWS       (PALETTE_ROW + 1)

/* --- start-up --- */

static int has_block(Drm *d, int x, int y, int w, int h)
{
    long at = offsetof(Object, vramSize);

    return (g16(d, at) == x) && (g16(d, at + 2) == y) && (g16(d, at + 4) == w) && (g16(d, at + 6) == h);
}

/* a pointer in the copy to the place in it that April's pointer had */
static void copy_ptr(Drm *d, long at, long to)
{
    p32(d, at, to);
    add_reloc(d, at);
}

/* The last texture of the model: the whole icon, in additive colour as the disc's icons. FX_SetupPolyGT4 makes
 * the square from these three corners. */
static void add_glyph_texture(Drm *d)
{
    long at = append(d, sizeof(TextureMT3));
    const int right = BLOCK_WIDTH * 4 - 1, top = BLOCK_HEIGHT << 8, bottom = (PALETTE_ROW - 1) << 8;

    p16(d, at + offsetof(TextureMT3, u0), bottom);
    p16(d, at + offsetof(TextureMT3, u1), right | top);
    p16(d, at + offsetof(TextureMT3, u2), top);
    p16(d, at + offsetof(TextureMT3, clut), (PALETTE_ROW << 6) | (BLOCK_W >> 4));
    p16(d, at + offsetof(TextureMT3, tpage), PAGE_CLEAR | (BLOCK_W >> 6));
    p32(d, at + offsetof(TextureMT3, color), 0x36808080);
}

static int add_picture(Drm *d, Drm *april)
{
    long from, first, bytes, model, faces, textures, models, tune, i;

    if ((g16(d, offsetof(Object, numModels)) != 1) || !has_block(d, -1, -1, -1, -1) ||
        (g16(april, offsetof(Object, numModels)) != ICON_MODEL + 1) || !has_block(april, 0, 0, BLOCK_WIDTH, BLOCK_HEIGHT))
    {
        return 0;
    }

    from = ptr(april, ptr(april, offsetof(Object, modelList)) + ICON_MODEL * 4);
    first = ptr(april, from + offsetof(Model, startTextures));
    bytes = ptr(april, from + offsetof(Model, endTextures)) - first;

    if ((bytes <= 0) || (bytes % (long)sizeof(TextureMT3) != 0) || (g32(april, from + offsetof(Model, numFaces)) != TEXTURE_FACES))
    {
        return 0;
    }

    /* FX_GetTextureObject needs the faces and the textures alone, so the copy has
     * no vertices and no segments */
    model = append(d, sizeof(Model));
    faces = copy_in(d, april, ptr(april, from + offsetof(Model, faceList)), TEXTURE_FACES * (long)sizeof(MFace));
    textures = copy_in(d, april, first, bytes);
    add_glyph_texture(d);
    p32(d, model + offsetof(Model, numFaces), TEXTURE_FACES);
    copy_ptr(d, model + offsetof(Model, faceList), faces);
    copy_ptr(d, model + offsetof(Model, startTextures), textures);
    copy_ptr(d, model + offsetof(Model, endTextures), textures + bytes + (long)sizeof(TextureMT3));

    for (i = 0; i < TEXTURE_FACES; i++)
    {
        long color = i * (long)sizeof(MFace) + offsetof(MFace, color);
        long texture = ptr(april, ptr(april, from + offsetof(Model, faceList)) + color) - first;

        if ((texture < 0) || (texture > bytes - FACE_TEXTURES * (long)sizeof(TextureMT3)))
        {
            return 0;
        }

        copy_ptr(d, faces + color, textures + texture);
    }

    models = move_to_end(d, offsetof(Object, modelList), 4, (ICON_MODEL + 1) * 4);
    add_reloc(d, models);
    copy_ptr(d, models + ICON_MODEL * 4, model);
    p16(d, offsetof(Object, numModels), ICON_MODEL + 1);

    /* the disc's data ends before the colours of the pictures */
    tune = move_to_end(d, offsetof(Object, data), offsetof(ReaverTuneData, icon_colors), sizeof(ReaverTuneData));

    for (i = offsetof(ReaverTuneData, icon_colors); i < (long)sizeof(ReaverTuneData); i += 4)
    {
        p32(d, tune + i, g32(april, ptr(april, offsetof(Object, data)) + i));
    }

    p16(d, offsetof(Object, vramSize), 0);
    p16(d, offsetof(Object, vramSize) + 2, 0);
    p16(d, offsetof(Object, vramSize) + 4, BLOCK_WIDTH);
    p16(d, offsetof(Object, vramSize) + 6, BOTH_ROWS);

    return !d->bad && !april->bad;
}

/* April's picture of the Reaver, and the icon with its palette under it */
static void join_textures(unsigned char *out, const unsigned char *picture, const unsigned char *sheet)
{
    unsigned char *rows = out + CRM_HEADER;

    memcpy(out, picture, CRM_HEADER + BLOCK_HEIGHT * ROW_BYTES);
    out[CRM_HEIGHT] = BOTH_ROWS;
    memcpy(rows + BLOCK_HEIGHT * ROW_BYTES, sheet + CRM_HEADER + GLYPH_SPIRIT * GLYPH_ROWS * ROW_BYTES, GLYPH_ROWS * ROW_BYTES);
    memcpy(rows + PALETTE_ROW * ROW_BYTES, sheet + CRM_HEADER + (SHEET_ROWS - 1 - GLYPH_SPIRIT) * ROW_BYTES, ROW_BYTES);
}

int uncut_reaver_icons(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                       char *report, size_t reportSize)
{
    long mainSize = 0, aprilSize = 0, pictureSize = 0, sheetSize = 0, size;
    unsigned char *mainFile = readMain(ctx, UNCUT_SREAVR_DRM, &mainSize), *aprilFile = readApril(ctx, UNCUT_SREAVR_DRM, &aprilSize);
    unsigned char *picture = readApril(ctx, UNCUT_SREAVR_CRM, &pictureSize), *sheet = readApril(ctx, UNCUT_GLPHICON_CRM, &sheetSize), *out = NULL;
    unsigned char texture[CRM_HEADER + BOTH_ROWS * ROW_BYTES];
    Drm d = { 0 }, april = { 0 };

    if ((picture != NULL) && (pictureSize == CRM_HEADER + BLOCK_HEIGHT * ROW_BYTES) &&
        (sheetSize == CRM_HEADER + SHEET_ROWS * ROW_BYTES) && drm_load(&d, mainFile, mainSize) &&
        drm_load(&april, aprilFile, aprilSize) && add_picture(&d, &april) && ((out = drm_save(&d, &size)) != NULL))
    {
        join_textures(texture, picture, sheet);
        add(ctx, UNCUT_SREAVR_DRM, out, size);
        add(ctx, UNCUT_SREAVR_CRM, texture, sizeof(texture));
    }

    snprintf(report, reportSize, "%s", (out != NULL) ? "the pictures of the Reavers in the pause screen, and the Spirit Glyph's icon" :
        "no pictures of the Reavers and no Spirit Glyph icon: the files of the disc or of the April disc are not as expected");
    free(out);
    drm_free(&d);
    drm_free(&april);
    free(mainFile);
    free(aprilFile);
    free(picture);
    free(sheet);

    return out != NULL;
}

/* --- in play --- */

/* the Reaver's object, when its pictures are in video memory */
static Object *picture(void)
{
    Object *object = (Object *)objectAccess[SREAVR].object;
    int i;

    for (i = 0; (object != NULL) && (object->numModels > ICON_MODEL) && (i < 48); i++)
    {
        ObjectTracker *tracker = &gameTrackerX.GlobalObjects[i];

        if ((tracker->object == object) && (tracker->objectStatus == OBJECTTRACKER_USED) && (tracker->vramBlock != NULL))
        {
            return object;
        }
    }

    return NULL;
}

TextureMT3 *port_uncut_spirit_icon(void)
{
    Object *object = picture();

    return (object != NULL) ? object->modelList[ICON_MODEL]->endTextures - 1 : NULL;
}

void port_uncut_reaver_hud(void)
{
    static short y = ICON_AWAY, speed;
    short accl;
    unsigned long has;
    Object *object;
    int i;

    if (!port_has_flag("-uncut"))
    {
        return;
    }

    CriticalDampValue(5, &y, (gameTrackerX.gameMode == PAUSE) ? ICON_Y : ICON_AWAY, &speed, &accl, 8);

    if ((y <= ICON_AWAY) || ((object = picture()) == NULL))
    {
        return;
    }

    has = INSTANCE_Query(gameTrackerX.playerInstance, queryRazielAbilities);

    if (!(has & WRAITH_BLADE))
    {
        return;
    }

    for (i = 0; i < ICONS; i++)
    {
        const unsigned long *c = &((ReaverTuneData *)object->data)->icon_colors[i * 4];
        int x = ICON_X + i * ICON_WIDTH, lit = (has & REAVER_BIT(REAVER_FIRST + i)) != 0;

        FX_SetupPolyGT4(x, y, x + ICON_WIDTH, y + ICON_HEIGHT, 2, FX_GetTextureObject(object, ICON_MODEL, ICON_TEXTURE),
            lit ? c[0] : ICON_DARK, lit ? c[1] : ICON_DARK, lit ? c[2] : ICON_DARK, lit ? c[3] : ICON_DARK);
    }
}
