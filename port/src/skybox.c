/*
 * A sky for the levels of a mod, around the camera and behind everything. The
 * game has none: where a level is open there is only its fog's colour.
 *
 * The mod's mod.ini has a line such as
 *
 *   sky=dust, sky.tga
 *
 * for the units dust1, dust2...: a picture in the mod's folder, 256 x 1536,
 * with the six sides one above the other: +x, -x, +y, -y (z up), above, below;
 * each as seen from inside, laid out as in Quake and Half-Life. Each mod turned
 * on can have its own, and its own terrain textures and mist: those of the units
 * Raziel is in are used.
 *
 * Each side is a grid of textured polygons at the back of the ordering table,
 * drawn from the port's own textures (PsyX_PortSetExtTexture), so that it takes
 * no video memory. In the spectral realm it has that realm's colour.
 */
#include "common.h"
#include "port/pgxp.h"
#include "port/textures.h"
#include "mod_folders.h"
#include "settings.h"
#include "Game/CAMERA.h"
#include "Game/STREAM.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern GameTracker gameTrackerX;

/* port/psycross/psyx_port.cpp */
void PsyX_PortSetExtTexture(int slot, const unsigned char *rgba, int width, int height);

#define SIDES           6
#define SIDE_SIZE       256
#define FIRST_SLOT      26      /* the last ones: dc_models.c has those before */
#define CELLS           8       /* of a side, each way */
#define SIDE_FAR        16000   /* how far a side is, within the GTE's 16 bits */
#define NEAREST         (SIDE_FAR / 8)      /* what is nearer is beside the picture */
#define SPARE_PRIMS     1024    /* words of the polygon pool left for what comes later */
#define BACK            3071    /* of the ordering table */

/* What a mod turned on has for its units: their names without their numbers, "" for none. */
typedef struct
{
    char skyUnits[16];
    char mistUnits[16];
    char depthUnits[16];
    char sheetUnits[16];
    unsigned char *sky;         /* RGBA: the six sides */
    unsigned char *sheet;       /* RGBA: the terrain's textures */
    int sheetHeight;
} Look;

static Look looks[MAX_FOLDER_MODS];
static int look_count;

/* A .tga of 24 or 32 bits as RGBA, or NULL. One of 24 is solid. */
static unsigned char *read_tga(const char *path, int width, int *height)
{
    FILE *f = fopen(path, "rb");
    unsigned char head[18];
    unsigned char *rows = NULL, *rgba = NULL;
    int bytes, i, ok = 0;

    if (f == NULL)
    {
        return NULL;
    }

    if ((fread(head, 1, sizeof(head), f) == sizeof(head)) && (head[1] == 0) && (head[2] == 2) &&
        ((head[12] | (head[13] << 8)) == width) && ((head[16] == 24) || (head[16] == 32)) &&
        (fseek(f, head[0], SEEK_CUR) == 0))
    {
        bytes = head[16] / 8;
        *height = head[14] | (head[15] << 8);
        rows = (unsigned char *)malloc((size_t)width * *height * bytes);
        rgba = (unsigned char *)malloc((size_t)width * *height * 4);
        ok = (rows != NULL) && (rgba != NULL) && (fread(rows, (size_t)width * bytes, *height, f) == (size_t)*height);

        for (i = 0; ok && (i < width * *height); i++)
        {
            int y = i / width;
            const unsigned char *p;

            /* from the bottom up, unless it says otherwise */
            y = (head[17] & 0x20) ? y : *height - 1 - y;
            p = rows + (((y * width) + (i % width)) * bytes);
            rgba[(i * 4) + 0] = p[2];
            rgba[(i * 4) + 1] = p[1];
            rgba[(i * 4) + 2] = p[0];
            rgba[(i * 4) + 3] = (bytes == 4) ? p[3] : 255;
        }
    }

    free(rows);
    fclose(f);

    if (!ok)
    {
        free(rgba);
        return NULL;
    }

    return rgba;
}

static unsigned char *read_sky(const char *path)
{
    int height;
    unsigned char *rgba = read_tga(path, SIDE_SIZE, &height);
    int i;

    if ((rgba != NULL) && (height != SIDE_SIZE * SIDES))
    {
        free(rgba);
        return NULL;
    }

    /* nothing is behind it */
    for (i = 0; (rgba != NULL) && (i < SIDE_SIZE * SIDE_SIZE * SIDES); i++)
    {
        rgba[(i * 4) + 3] = 255;
    }

    return rgba;
}

/* The textures of the mod's terrain, which its polygons take by the page (port/textures.h):
 * video memory has too little room for a large level's. 1024 wide, and up to 2048 high. Where
 * one has holes, the picture's alpha is 0. */
static unsigned char *read_sheet(const char *path, int *height)
{
    unsigned char *rgba = read_tga(path, PORT_SHEET_WIDTH, height);

    if ((rgba != NULL) && ((*height <= 0) || (*height > PORT_SHEET_TILE * PORT_SHEET_MOST_ROWS)))
    {
        free(rgba);
        return NULL;
    }

    return rgba;
}

static void mod_path(char *path, size_t size, const FolderMod *mod, const char *file)
{
    mod_folders_root(path, size);
    snprintf(path + strlen(path), size - strlen(path), "/%s/%s", mod->folder, file);
}

static void find_mods(void)
{
    static FolderMod mods[MAX_FOLDER_MODS];
    int count = mod_folders_list(mods, MAX_FOLDER_MODS);
    int i, k;

    for (i = 0; i < count; i++)
    {
        char path[1024];
        Look *look;

        for (k = 0; (k < port_settings.folderModCount) && (_stricmp(port_settings.folderMods[k], mods[i].folder) != 0); k++)
        {
        }

        if (k == port_settings.folderModCount)
        {
            continue;
        }

        look = &looks[look_count++];
        snprintf(look->mistUnits, sizeof(look->mistUnits), "%s", mods[i].mistUnits);
        snprintf(look->depthUnits, sizeof(look->depthUnits), "%s", mods[i].depthUnits);

        if (mods[i].textureUnits[0] != '\0')
        {
            mod_path(path, sizeof(path), &mods[i], mods[i].texturePicture);
            look->sheet = read_sheet(path, &look->sheetHeight);

            if (look->sheet != NULL)
            {
                snprintf(look->sheetUnits, sizeof(look->sheetUnits), "%s", mods[i].textureUnits);
            }
            else
            {
                printf("[rewraithed] textures: %s is not a .tga of 24 or 32 bits, 1024 wide and up to 2048 high\n", path);
            }
        }

        if (mods[i].skyUnits[0] != '\0')
        {
            mod_path(path, sizeof(path), &mods[i], mods[i].skyPicture);
            look->sky = read_sky(path);

            if (look->sky != NULL)
            {
                snprintf(look->skyUnits, sizeof(look->skyUnits), "%s", mods[i].skyUnits);
            }
            else
            {
                printf("[rewraithed] sky: %s is not a 256 x 1536 .tga of 24 or 32 bits\n", path);
            }
        }
    }
}

static int is_one_of(const StreamUnit *unit, const char *units)
{
    size_t length = strlen(units);

    return (length != 0) && (_strnicmp(unit->baseAreaName, units, length) == 0) &&
           (unit->baseAreaName[length] >= '0') && (unit->baseAreaName[length] <= '9');
}

#define HERE(units)     here(offsetof(Look, units))

/* What has the unit the player is in among these names of it, or NULL. */
static const Look *here(size_t units)
{
    static int looked;
    StreamUnit *unit;
    int i;

    if (!looked)
    {
        looked = 1;
        find_mods();
    }

    if ((look_count == 0) || (gameTrackerX.playerInstance == NULL))
    {
        return NULL;
    }

    unit = STREAM_GetStreamUnitWithID(gameTrackerX.playerInstance->currentStreamUnitID);

    for (i = 0; (unit != NULL) && (i < look_count); i++)
    {
        if (is_one_of(unit, (const char *)&looks[i] + units))
        {
            return &looks[i];
        }
    }

    return NULL;
}

int port_sky_here(void)
{
    return HERE(skyUnits) != NULL;
}

/* mist.c */
int port_mist_here(void)
{
    return HERE(mistUnits) != NULL;
}

/* The pictures of the place, before the frame that shows it is drawn. */
static void set_pictures(const Look *sky, const Look *sheet)
{
    static const Look *lastSky, *lastSheet;
    int k;

    if ((sheet != NULL) && (sheet != lastSheet))
    {
        lastSheet = sheet;
        PsyX_PortSetExtTexture(PORT_SHEET_SLOT, sheet->sheet, PORT_SHEET_WIDTH, sheet->sheetHeight);
    }

    if ((sky != NULL) && (sky != lastSky))
    {
        lastSky = sky;

        for (k = 0; k < SIDES; k++)
        {
            PsyX_PortSetExtTexture(FIRST_SLOT + k, sky->sky + ((size_t)k * SIDE_SIZE * SIDE_SIZE * 4), SIDE_SIZE, SIDE_SIZE);
        }
    }
}

/* 128 leaves the picture as it is */
static unsigned int sky_color(void)
{
    static const int spectral[3] = { 40, 92, 84 };
    int time = gameTrackerX.gameData.asmData.MorphTime;     /* up to 1000 */
    int share = (gameTrackerX.gameData.asmData.MorphType == 1) ? time : 1000 - time;
    unsigned int color = 0;
    int k;

    for (k = 0; k < 3; k++)
    {
        color |= (unsigned int)(128 + (((spectral[k] - 128) * share) / 1000)) << (k * 8);
    }

    return color;
}

/* a place on a side, `s` to the right and `t` up, from -CELLS to CELLS */
static void sky_corner(SVECTOR *v, int side, int s, int t)
{
    /* as Quake: which of s, t and the distance x, y and z are (1 to 3) */
    static const signed char axes[SIDES][3] = {
        { 3, -1, 2 }, { -3, 1, 2 }, { 1, 3, 2 }, { -1, -3, 2 }, { -2, -1, 3 }, { 2, -1, -3 },
    };
    int from[3], out[3], k;

    from[0] = s * SIDE_FAR / CELLS;
    from[1] = t * SIDE_FAR / CELLS;
    from[2] = SIDE_FAR;

    for (k = 0; k < 3; k++)
    {
        out[k] = (axes[side][k] < 0) ? -from[-axes[side][k] - 1] : from[axes[side][k] - 1];
    }

    v->vx = (short)out[0];
    v->vy = (short)out[1];
    v->vz = (short)out[2];
}

/* Called before the game adds the fill with the fog's colour, the last thing of a frame
 * (GAMELOOP_AddClearPrim): of the table's back, what is added last is drawn first. */
void port_sky_draw(unsigned long **table)
{
    static const short middle[2] = { 256, 120 };
    unsigned long **back = table + BACK;
    MATRIX camera;
    unsigned int color;
    int side, i, j, k;

    const Look *sky = HERE(skyUnits);

    set_pictures(sky, HERE(sheetUnits));
    g_port_terrain_depth = HERE(depthUnits) != NULL;

    if ((sky == NULL) || (theCamera.core.wcTransform == NULL))
    {
        return;
    }

    color = sky_color();
    camera = *theCamera.core.wcTransform;
    camera.t[0] = camera.t[1] = camera.t[2] = 0;

    PushMatrix();
    SetRotMatrix(&camera);
    SetTransMatrix(&camera);

    for (side = 0; side < SIDES; side++)
    {
        for (i = 0; i < CELLS * CELLS; i++)
        {
            POLY_GT4 *poly = (POLY_GT4 *)gameTrackerX.primPool->nextPrim;
            short *place[4];
            unsigned char *uv[4];
            int column = i % CELLS, row = i / CELLS;
            int out[4] = { 0, 0, 0, 0 };

            if ((unsigned long *)(poly + 1) + SPARE_PRIMS > gameTrackerX.primPool->lastPrim)
            {
                PopMatrix();
                return;
            }

            place[0] = &poly->x0; place[1] = &poly->x1; place[2] = &poly->x2; place[3] = &poly->x3;
            uv[0] = &poly->u0; uv[1] = &poly->u1; uv[2] = &poly->u2; uv[3] = &poly->u3;

            for (j = 0; j < 4; j++)
            {
                SVECTOR v;
                int depth;
                int c = column + (j & 1), r = row + (j >> 1);

                sky_corner(&v, side, (c * 2) - CELLS, CELLS - (r * 2));
                gte_ldv0(&v);
                gte_rtps();
                gte_stsxy(place[j]);
                gte_stsz(&depth);

                if (depth < NEAREST)
                {
                    break;
                }

                for (k = 0; k < 2; k++)
                {
                    out[k * 2] += place[j][k] < 0;
                    out[(k * 2) + 1] += place[j][k] > middle[k] * 2;
                }

                uv[j][0] = (unsigned char)(c * SIDE_SIZE / CELLS - (c == CELLS));
                uv[j][1] = (unsigned char)(r * SIDE_SIZE / CELLS - (r == CELLS));
            }

            if ((j < 4) || (out[0] == 4) || (out[1] == 4) || (out[2] == 4) || (out[3] == 4))
            {
                continue;
            }

            *(unsigned int *)&poly->r0 = color;
            *(unsigned int *)&poly->r1 = color;
            *(unsigned int *)&poly->r2 = color;
            *(unsigned int *)&poly->r3 = color;
            setPolyGT4(poly);
            poly->clut = 0;
            poly->tpage = (unsigned short)(0x8000 | (2 << 7) | (FIRST_SLOT + side));

            *(unsigned int *)poly = getaddr(back) | 0xC000000;
            *back = (unsigned long *)((uintptr_t)poly & 0xFFFFFF);
            gameTrackerX.primPool->nextPrim = (unsigned long *)(poly + 1);
        }
    }

    PopMatrix();
}
