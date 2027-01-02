/*
 * The levels of the E3 demo (e3_levels.h): what its rooms need to run in the game,
 * and the list of starts.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "area_convert.h"
#include "e3_levels.h"

#define INDEX_VERSION   1

const LostLevel e3_levels[E3_LEVEL_COUNT] = {
    { "Hub", "Hub", "hub1" },
    { "Stone Glyph", "Canyon", "stone1" },
    { "Stone Glyph", "Pillar Hall", "stone10" },
    { "Drowned Abbey", "Entrance", "aluka1" },
    { "Drowned Abbey", "Water Forge", "aluka13" },
    { "Sunlight Glyph", "Caves", "fill1" },
    { "Sunlight Glyph", "Gas Room", "gasrm1" },
    { "Tomb of the Seven", "Tomb", "tomb1" },
    { "Tomb of the Seven", "Boss Room", "boss2" },
    { "Tomb of the Seven", "Sunlight Forge", "forge6" },
    { "Skinner", "Outside", "out1" },
    { "Skinner", "Falling Floor", "skinnr1" },
    { "Skinner", "Fire Hall", "skinnr9" },
    { "Water Glyph", "Tower", "tower1" },
    { "Water Glyph", "Behind the Tower", "tower7" },
};

/* the demo's own objects first */
static const char *const object_folders[] = { "OBJECT_E3", "OBJECT", NULL };

int e3_levels_ready(void)
{
    char folder[MAX_PATH];

    proto_areas_folder(E3_AREAS, folder, sizeof(folder));

    return lost_levels_index_version(folder) == INDEX_VERSION;
}

/* --- what a room needs --- */

/* offsets in a level (Level, Terrain, Intro and so on of the game), which the port's other converters use too */
enum
{
    LEVEL_OBJECT_NAMES = 0x8C, LEVEL_SIGNALS = 0xD0, LEVEL_SIGNALS_END = 0xD4, LEVEL_UNIT = 0xF8,
    TERRAIN_INTRO_COUNT = 0x8, TERRAIN_INTROS = 0xC, TERRAIN_DOORWAYS = 0x30, TERRAIN_TREE_COUNT = 0x44, TERRAIN_TREES = 0x48,
    INTRO_SIZE = 0x4C, INTRO_ID = 0x14,
    DOORWAY_SIZE = 0x5C, DOORWAY_UNIT = 0x14,
    TREE_SIZE = 0x24, TREE_LEAVES = 4, TREE_LEAVES_END = 8,
    LEAF_SIZE = 0x30, LEAF_BOX = 0x10, LEAF_SPECTRAL_BOX = 0x1C,
    NAME_SIZE = 16
};

/* `size` bytes of the level, or NULL if it is cut short there */
static unsigned char *bytes_at(const Unit *u, uint32_t at, uint32_t size)
{
    uint32_t length = (uint32_t)(u->size - u->body);

    return ((at <= length) && (size <= length - at)) ? u->data + u->body + at : NULL;
}

static uint32_t word_at(const Unit *u, uint32_t at)
{
    const unsigned char *p = bytes_at(u, at, 4);

    return (p != NULL) ? le32(p) : 0;
}

/* the room's number, which a "stone2,1" names */
static void put_unit(unsigned char *at, const char *name)
{
    char unit[NAME_SIZE + 1];
    uint32_t number;

    snprintf(unit, sizeof(unit), "%.*s", NAME_SIZE, name);
    unit[strcspn(unit, ",")] = '\0';
    number = (uint32_t)lost_levels_unit_number(unit);
    memcpy(at, &number, sizeof(number));
}

/* The game finds a room by the hash of its name, and the demo's rooms have other numbers.
 * They are in the level, its doorways, and the signals of these. 0 for a file that is cut short */
static int number_rooms(Unit *u)
{
    /* how many words of data each signal has (signalInfoList), up to the demo's "start spline" */
    static const char words[] = { 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 2, 1, 0, 0, 0, 6, 2, 1, 1, 1, 1, 0, 1, 1, 1 };
    enum { LIST_HEAD = 8, END = 15, STREAM_LEVEL = 18 };
    uint32_t doorways = word_at(u, u->terrain + TERRAIN_DOORWAYS);
    uint32_t count = word_at(u, doorways), at = word_at(u, LEVEL_SIGNALS), end = word_at(u, LEVEL_SIGNALS_END), i;
    unsigned char *unit = bytes_at(u, LEVEL_UNIT, 4);

    if (unit == NULL)
    {
        return 0;
    }

    put_unit(unit, u->name);

    for (i = 0; i < count; i++)
    {
        unsigned char *doorway = bytes_at(u, doorways + 4 + i * DOORWAY_SIZE, DOORWAY_SIZE);

        if (doorway == NULL)
        {
            return 0;
        }

        put_unit(doorway + DOORWAY_UNIT, (const char *)doorway);
    }

    while (at < end)
    {
        uint32_t kind;

        for (at += LIST_HEAD; ; at += 4 * (1 + words[kind]))
        {
            unsigned char *signal = bytes_at(u, at, 4);

            kind = (signal != NULL) ? (le32(signal) & 0x7FFFFFFF) : sizeof(words);

            if ((kind >= sizeof(words)) || (bytes_at(u, at, 4 * (1 + words[kind])) == NULL))
            {
                return 0;
            }

            if (kind == END)
            {
                break;
            }

            if (kind == STREAM_LEVEL)
            {
                put_unit(signal + 8, (const char *)signal + 12);
            }
        }

        at += 4;
    }

    return 1;
}

/* No file that we know has this object, and the game stops when a room's list names it. The
 * list ends with one byte, and other data follows */
static int drop_missing_object(Unit *u)
{
    uint32_t from, to;
    unsigned char *name;

    for (from = to = word_at(u, LEVEL_OBJECT_NAMES); ; from += NAME_SIZE)
    {
        if ((name = bytes_at(u, from, 1)) == NULL)
        {
            return 0;
        }

        if (*name == 0xFF)
        {
            *bytes_at(u, to, 1) = 0xFF;
            return 1;
        }

        if ((name = bytes_at(u, from, NAME_SIZE)) == NULL)
        {
            return 0;
        }

        if (strncmp((const char *)name, "dflame", NAME_SIZE) != 0)
        {
            memmove(bytes_at(u, to, NAME_SIZE), name, NAME_SIZE);
            to += NAME_SIZE;
        }
    }
}

/* A box of the collision tree that goes past 16 bits has that edge on its other side, and
 * nothing is ever in it. The edge goes to the limit */
static void clamp_box(unsigned char *box)
{
    int16_t edge[6];        /* x, y, z from, x, y, z to */
    int i;

    memcpy(edge, box, sizeof(edge));

    for (i = 0; i < 3; i++)
    {
        if (edge[i] > edge[i + 3])
        {
            if (abs(edge[i]) < abs(edge[i + 3]))
            {
                edge[i + 3] = INT16_MAX;
            }
            else
            {
                edge[i] = INT16_MIN;
            }
        }
    }

    memcpy(box, edge, sizeof(edge));
}

static int clamp_boxes(Unit *u)
{
    uint32_t count = word_at(u, u->terrain + TERRAIN_TREE_COUNT), trees = word_at(u, u->terrain + TERRAIN_TREES), i;

    for (i = 0; i < count; i++)
    {
        uint32_t tree = trees + i * TREE_SIZE, leaf, end = word_at(u, tree + TREE_LEAVES_END);

        if (bytes_at(u, tree, TREE_SIZE) == NULL)
        {
            return 0;
        }

        for (leaf = word_at(u, tree + TREE_LEAVES); leaf < end; leaf += LEAF_SIZE)
        {
            unsigned char *bytes = bytes_at(u, leaf, LEAF_SIZE);

            if (bytes == NULL)
            {
                return 0;
            }

            clamp_box(bytes + LEAF_BOX);
            clamp_box(bytes + LEAF_SPECTRAL_BOX);
        }
    }

    return 1;
}

/* A save keeps the dead only up to the UniqueID 6655 (SAVE_SetDeadDeadBit), and the demo's are
 * 7016 to 7369: an enemy that he killed would come back. So its 29 enemies get other numbers.
 * No object of the disc or of -uncut has these, because the same save can go on there. */
enum { FIRST_ENEMY_ID = 6591, LAST_ENEMY_ID = 6619 };

static int number_enemies(Unit *u, uint32_t *id)
{
    uint32_t count = word_at(u, u->terrain + TERRAIN_INTRO_COUNT), intros = word_at(u, u->terrain + TERRAIN_INTROS), i;

    for (i = 0; i < count; i++)
    {
        unsigned char *intro = bytes_at(u, intros + i * INTRO_SIZE, INTRO_SIZE);

        if (intro == NULL)
        {
            return 0;
        }

        if (((strncmp((const char *)intro, "skinner", NAME_SIZE) == 0) || (strncmp((const char *)intro, "aluka", NAME_SIZE) == 0)) &&
            (*id <= LAST_ENEMY_ID))
        {
            memcpy(intro + INTRO_ID, id, 4);
            (*id)++;
        }
    }

    return 1;
}

/* --- the conversion --- */

/* the rooms of all folders in AREA_E3. What has no folder BIN adds none */
static void read_rooms(Group *g, const char *remaster)
{
    char path[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE h;

    snprintf(path, sizeof(path), "%s\\AREA_E3\\*", remaster);
    h = FindFirstFileA(path, &found);

    if (h == INVALID_HANDLE_VALUE)
    {
        return;
    }

    do
    {
        snprintf(path, sizeof(path), "AREA_E3\\%s\\BIN\\*.PCM", found.cFileName);
        area_convert_units(g, path);
    } while ((g->error[0] == '\0') && FindNextFileA(h, &found));

    FindClose(h);
}

/* A file that is written already, for the index. Also an object is a "file", which comes before all
 * others: it draws from the textures of these rooms */
static int index_file(FILE *index, const char *folder, const char *path)
{
    char disk[MAX_PATH];
    unsigned char *data;
    long size = 0;

    snprintf(disk, sizeof(disk), "%s%s", folder, path);
    data = lost_levels_read_file(disk, &size);

    if (data != NULL)
    {
        proto_areas_index_file(index, "file", path, data, size);
    }

    free(data);

    return data != NULL;
}

static int write_index(const Group *g, const char *folder)
{
    char path[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE h;
    FILE *index;
    int i, ok = 1;

    snprintf(path, sizeof(path), "%s\\index.txt", folder);

    if ((index = fopen(path, "w")) == NULL)
    {
        return 0;
    }

    for (i = 0; i < g->unitCount; i++)
    {
        const Unit *u = &g->units[i];

        fprintf(index, "unit %s\n", u->name);
        snprintf(path, sizeof(path), "\\%s.drm", u->path);
        ok &= index_file(index, folder, path);
        snprintf(path, sizeof(path), "\\%s.crm", u->path);
        ok &= index_file(index, folder, path);
    }

    snprintf(path, sizeof(path), "%s\\kain2\\object\\*", folder);
    h = FindFirstFileA(path, &found);

    while (h != INVALID_HANDLE_VALUE)
    {
        if (found.cFileName[0] != '.')
        {
            snprintf(path, sizeof(path), "\\kain2\\object\\%s\\%s.drm", found.cFileName, found.cFileName);
            ok &= index_file(index, folder, path);
        }

        if (!FindNextFileA(h, &found))
        {
            FindClose(h);
            break;
        }
    }

    fprintf(index, "version %d\nformat 1\n", INDEX_VERSION);

    return (fclose(index) == 0) && ok;
}

static void say(LostLevelsProgress progress, void *ctx, const char *text)
{
    if (progress != NULL)
    {
        progress(ctx, text);
    }
}

int e3_levels_extract(const char *remaster, LostLevelsProgress progress, void *ctx, char *report, size_t reportSize)
{
    Group *g = (Group *)calloc(1, sizeof(Group));
    char folder[MAX_PATH], path[MAX_PATH];
    uint32_t enemy = FIRST_ENEMY_ID;
    int objects, i, ok = 0;

    if (g == NULL)
    {
        snprintf(report, reportSize, "There is no memory for it.");
        return 0;
    }

    area_convert_open(remaster);
    proto_areas_folder(E3_AREAS, folder, sizeof(folder));

    /* not ready while it works */
    snprintf(path, sizeof(path), "%s\\index.txt", folder);
    DeleteFileA(path);
    say(progress, ctx, "Reading the demo's rooms...");

    read_rooms(g, remaster);

    if ((g->unitCount == 0) && (g->error[0] == '\0'))
    {
        snprintf(g->error, sizeof(g->error), "This Remaster doesn't have the E3 demo's levels (its folder AREA_E3).");
    }

    for (i = 0; (i < g->unitCount) && (g->error[0] == '\0'); i++)
    {
        Unit *u = &g->units[i];

        if (!number_rooms(u) || !drop_missing_object(u) || !clamp_boxes(u) || !number_enemies(u, &enemy))
        {
            snprintf(g->error, sizeof(g->error), "%s is damaged.", u->name);
        }
    }

    if (g->error[0] == '\0')
    {
        say(progress, ctx, "Converting the demo's rooms...");

        if (!area_convert_copy_objects(object_folders[0], folder, &objects))
        {
            snprintf(g->error, sizeof(g->error), "The demo's objects (the Remaster's folder OBJECT_E3) can't be copied.");
        }
        else
        {
            ok = area_convert_objects(g, object_folders) && area_convert_group(g, folder) && area_convert_write_objects(g, folder) &&
                write_index(g, folder);
        }
    }

    snprintf(report, reportSize, "%s", ok ? "" : (g->error[0] != '\0') ? g->error : "Its files can't be written. Is the drive full?");
    area_convert_free(g);
    area_convert_close();
    free(g);

    return ok;
}
