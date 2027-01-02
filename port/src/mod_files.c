/*
 * Loose files that replace files in BIGFILE.DAT (wrappers for LOAD3D.c,
 * renamed there to <name>_psx through port/overrides.txt).
 *
 * Every file under <exe folder>\mods is keyed by LOAD_HashName of its game
 * path (mods\kain2\area\under\bin\under1.drm -> \kain2\area\under\bin\under1.drm).
 * A lookup of that hash returns a bigfile entry with the file's own size and
 * checksum and a position past the end of the disc; the emulated CD drive
 * (port/src/cd_drive.c) serves those sectors from the file. The game's
 * loader, checksum test and relocation run unchanged, and the disc image is
 * never modified.
 */
#include "common.h"
#include "Game/LOAD3D.h"
#include "port/cd_drive.h"
#include "native/uncut_map_files.h"
#include "mod_files.h"
#include "uncut_files.h"
#include "uncut_ids.h"
#include "achievement_pictures.h"
#include "port/textures.h"
#include "port_options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PATH_LENGTH 260
#define SECTOR_DATA   2048

typedef void (*port_mod_file_cb)(const char *game_path, const char *disk_path, void *ctx);
void port_scan_mods_folder(port_mod_file_cb cb, void *ctx);  /* port/src/native */
void port_scan_folder(const char *folder, port_mod_file_cb cb, void *ctx);
void port_scan_mod_folder(const char *name, port_mod_file_cb cb, void *ctx);

void LOAD_InitCdLoader_psx(char *bigFileName, char *voiceFileName);
BigFileEntry *LOAD_GetBigFileEntryByHash_psx(long hash);

typedef struct ModFile
{
    char path[128];         /* game path, for messages */
    unsigned char *data;    /* padded to whole sectors */
    long length;            /* file length rounded up to 4 bytes */
    int first_lba;          /* virtual sectors [first_lba, first_lba + sectors) */
    int sectors;
    int reported;
    char disk[MAX_PATH_LENGTH]; /* an earlier area's file, read when first needed */
    long size;              /* and its length */
    int fallback;           /* an earlier object: only if the disc lacks it */
    BigFileEntry entry;
} ModFile;

/* It moves when it grows, so nothing keeps a pointer into it while files are added.
 * uncut_map_files.c is done with its paths before the next file. The data of a file never
 * moves. */
static ModFile *mod_files;
static int mod_count;
static int mod_room;
static int mod_next_lba;
static long bigfile_base_lba;

/* New units, from units.txt in the mods folder: lines "<new unit> = <unit>",
 * the second being an existing unit whose bigfile directory the new one
 * uses (its object and sound files). Retail's directory table has room for 138. */
#define MAX_NEW_UNITS 256
static char new_unit_name[MAX_NEW_UNITS][16];
static char new_unit_source[MAX_NEW_UNITS][16];
static int new_unit_count;

/* The bigfile's directory table, with entries for the new units added */
static unsigned char *patched_header;
static int patched_header_sectors;

static void no_directory_room(const char *unit)
{
    fprintf(stderr, "[rewraithed] mods: no room for another directory (%s)\n", unit);
}

void port_mod_new_unit(const char *unit, const char *source)
{
    if (new_unit_count < MAX_NEW_UNITS)
    {
        snprintf(new_unit_name[new_unit_count], 16, "%s", unit);
        snprintf(new_unit_source[new_unit_count], 16, "%s", source);
        new_unit_count++;
    }
    else
    {
        no_directory_room(unit);
    }
}

static void read_units_txt(const char *disk_path)
{
    FILE *f = fopen(disk_path, "r");
    char line[256];

    if (f == NULL)
    {
        fprintf(stderr, "[rewraithed] mods: cannot open %s\n", disk_path);
        return;
    }

    while (fgets(line, sizeof(line), f) != NULL)
    {
        char a[64], b[64];

        if ((line[0] == '#') || (sscanf(line, " %63[^= \t] = %63s", a, b) != 2))
        {
            continue;
        }

        port_mod_new_unit(a, b);
    }

    fclose(f);
}

/* the first file for the path, or NULL */
static ModFile *find_mod_file(const char *game_path)
{
    int i;

    for (i = 0; i < mod_count; i++)
    {
        if (_stricmp(mod_files[i].path, game_path) == 0)
        {
            return &mod_files[i];
        }
    }

    return NULL;
}

int port_mod_has_file(const char *game_path)
{
    return find_mod_file(game_path) != NULL;
}

static void add_mod_file(const char *game_path, const char *disk_path, void *ctx)
{
    unsigned char *bytes;
    FILE *f;
    long size;

    (void)ctx;

    if (_stricmp(game_path, "\\units.txt") == 0)
    {
        read_units_txt(disk_path);
        return;
    }

    f = fopen(disk_path, "rb");

    if (f == NULL)
    {
        fprintf(stderr, "[rewraithed] mods: cannot open %s\n", disk_path);
        return;
    }

    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);

    bytes = (unsigned char *)malloc((size_t)(size > 0 ? size : 1));

    if ((bytes == NULL) || (fread(bytes, 1, (size_t)size, f) != (size_t)size))
    {
        fprintf(stderr, "[rewraithed] mods: cannot read %s\n", disk_path);
        fclose(f);
        free(bytes);
        return;
    }

    fclose(f);

    port_mod_add_data(game_path, bytes, size, disk_path);
    free(bytes);
}

/* the next place of the list, which count_mod_file takes, or NULL without memory */
static ModFile *next_mod_file(const char *game_path, long size)
{
    ModFile *m;

    if (mod_count == mod_room)
    {
        int room = (mod_room > 0) ? mod_room * 2 : 1024;
        ModFile *grown = (ModFile *)realloc(mod_files, room * sizeof(ModFile));

        if (grown == NULL)
        {
            return NULL;
        }

        mod_files = grown;
        mod_room = room;
    }

    m = &mod_files[mod_count];
    memset(m, 0, sizeof(*m));
    snprintf(m->path, sizeof(m->path), "%s", game_path);

    /* LOAD_UpdateCheckSum adds whole words, so the length must be too */
    m->length = (size + 3) & ~3;
    m->sectors = (m->length + SECTOR_DATA - 1) / SECTOR_DATA;
    m->first_lba = mod_next_lba;
    m->entry.fileHash = LOAD_HashName(m->path);
    m->entry.fileLen = m->length;

    return m;
}

static void count_mod_file(const ModFile *m)
{
    mod_next_lba += m->sectors;
    mod_count++;
}

void port_mod_add_data(const char *game_path, const unsigned char *bytes, long size, const char *from)
{
    ModFile *m = next_mod_file(game_path, size);

    if ((m == NULL) || ((m->data = calloc((size_t)(m->sectors > 0 ? m->sectors : 1), SECTOR_DATA)) == NULL))
    {
        fprintf(stderr, "[rewraithed] mods: no memory for %s\n", from);
        return;
    }

    memcpy(m->data, bytes, (size_t)size);
    /* filePos is relative to BIGFILE.DAT, set once its position is known. The checksum
     * too, as add_uncut_ids changes some files. */

    printf("[rewraithed] mods: %s replaces %s (%ld bytes)\n", from, m->path, size);
    count_mod_file(m);
}

/* `bytes` bytes of BIGFILE.DAT from byte `offset`, straight from the disc. */
static int read_bigfile(long offset, unsigned char *out, long bytes)
{
    unsigned char sector[SECTOR_DATA];
    long done = 0;

    while (done < bytes)
    {
        long pos = offset + done;
        long skip = pos % SECTOR_DATA;
        long n = SECTOR_DATA - skip;

        if (n > bytes - done)
        {
            n = bytes - done;
        }

        if (!port_cd_read_data(bigfile_base_lba + pos / SECTOR_DATA, sector))
        {
            return 0;
        }

        memcpy(out + done, sector + skip, n);
        done += n;
    }

    return 1;
}

static long get32(const unsigned char *p)
{
    return (long)((unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) |
                  ((unsigned long)p[3] << 24));
}

static void put32(unsigned char *p, long v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

/* A new unit (in units.txt) needs a bigfile directory: LOAD_ChangeDirectoryByID
 * stops the game with "Could not read directory hash" for an unknown unit.
 * So the directory table (read once by LOAD_InitCdLoader) gets an entry for it,
 * with the directory of the unit that it names. The files of the mods are not
 * in a directory: LOAD_GetBigFileEntryByHash looks for them first. */
static void build_unit_directories(void)
{
    unsigned char head[12];
    long num_dirs, root_offset, i, k;

    if (new_unit_count == 0 || !read_bigfile(0, head, sizeof(head)))
    {
        return;
    }

    num_dirs = get32(head);
    root_offset = get32(head + 8);          /* subDirList[0].subDirOffset */

    patched_header_sectors = (int)((root_offset + SECTOR_DATA - 1) / SECTOR_DATA);
    patched_header = calloc((size_t)patched_header_sectors, SECTOR_DATA);

    if ((patched_header == NULL) || !read_bigfile(0, patched_header, root_offset))
    {
        fprintf(stderr, "[rewraithed] mods: cannot read the directory table\n");
        free(patched_header);
        patched_header = NULL;
        return;
    }

    for (k = 0; k < new_unit_count; k++)
    {
        short id = (short)LOAD_HashUnit(new_unit_name[k]);
        short src = (short)LOAD_HashUnit(new_unit_source[k]);
        unsigned char *added = patched_header + 4 + num_dirs * 8;
        const unsigned char *source = NULL;
        int known = 0;

        for (i = 0; i < num_dirs; i++)
        {
            const unsigned char *e = patched_header + 4 + i * 8;
            short eid = (short)(e[0] | (e[1] << 8));

            known |= (eid == id);
            source = (eid == src) ? e : source;
        }

        if (known)
        {
            printf("[rewraithed] mods: unit %s already has a bigfile directory\n", new_unit_name[k]);
            continue;
        }

        if (source == NULL)
        {
            fprintf(stderr, "[rewraithed] mods: units.txt: no bigfile directory for unit %s\n", new_unit_source[k]);
            continue;
        }

        if (4 + (num_dirs + 1) * 8 > root_offset)
        {
            no_directory_room(new_unit_name[k]);
            continue;
        }

        memcpy(added, source, 8);
        added[0] = (unsigned char)id;
        added[1] = (unsigned char)(id >> 8);
        put32(patched_header, ++num_dirs);

        printf("[rewraithed] mods: new unit %s (directory of %s)\n", new_unit_name[k], new_unit_source[k]);
    }
}

#include "settings.h"
#include "proto_disc.h"

void PsyX_PortSetExtTexture(int slot, const unsigned char *rgba, int width, int height);    /* port/psycross/psyx_port.cpp */

static BigFileEntry *disc_entry(long hash);

/* read_disc_directories comes first */
unsigned char *port_mod_read_disc(void *ctx, const char *path, long *size)
{
    const BigFileEntry *entry = disc_entry(LOAD_HashName((char *)path));
    unsigned char *data = (entry != NULL) ? (unsigned char *)malloc(entry->fileLen) : NULL;

    (void)ctx;

    if ((data == NULL) || !read_bigfile(entry->filePos, data, entry->fileLen))
    {
        free(data);
        return NULL;
    }

    *size = entry->fileLen;

    return data;
}

unsigned char *port_mod_read_proto(void *image, const char *path, long *size)
{
    return proto_disc_read((const char *)image, path, size);
}

/* --- earlier areas (Load Earlier Areas in the launcher, EarlierAreas in
 * rewraithed.ini, or -earlierareas <date>) ---
 * The maps a prototype's disc had, extracted by the launcher to
 * proto\<date>\areas (port/shared/proto_areas.c), are served in place of the
 * disc's: every map that has the same name, and the ones the July build lacks.
 * They come before the mods folder's; edits of them go in proto\<date>\mods
 * (the level editor's), which comes first. A file is read when the game first asks
 * for it. A map the July build lacks has no bigfile directory: the game gets
 * the directory of another map of its area (LOAD_ChangeDirectoryByID, a fixup
 * in port/fixups.cmake), and any object or sound none of the two directories
 * has is looked up in every directory of the disc. An object the disc lacks
 * altogether comes from the prototype. */
#include "proto_areas.h"
#include "lost_levels.h"
#include "e3_levels.h"

#define MAX_EARLIER_UNITS 1024

static char earlier_date[PROTO_DATE_SIZE];
static char earlier_folder[MAX_PATH_LENGTH];
static short earlier_unit_ids[MAX_EARLIER_UNITS];
static char earlier_unit_names[MAX_EARLIER_UNITS][PROTO_UNIT_SIZE];
static int earlier_unit_count;

/* the disc's directory table, and the files of all of its directories */
static short *disc_dir_ids;
static long disc_dir_count;
static BigFileEntry *disc_entries;
static long disc_entry_count;

int port_earlier_areas_on(void)
{
    return earlier_date[0] != '\0';
}

/* the earlier areas that the player chose, or "" */
static const char *chosen_areas(void)
{
    const char *date = port_arg("-earlierareas");

    return (date != NULL) ? date : port_settings.earlierAreas;
}

int port_mod_disc_areas(void)
{
    return chosen_areas()[0] == '\0';
}

/* 1 with -uncut or with earlier areas chosen, also the Lost Levels, for which
 * port_earlier_areas_on is 0. Rooms from the mods folder do not count: the
 * player's own rooms load as on the disc. */
int port_rooms_changed(void)
{
    return port_has_flag("-uncut") || !port_mod_disc_areas();
}

static void earlier_unit(void *ctx, const char *unit, int startable)
{
    (void)ctx;
    (void)startable;

    if (earlier_unit_count < MAX_EARLIER_UNITS)
    {
        earlier_unit_ids[earlier_unit_count] = (short)LOAD_HashUnit((char *)unit);
        snprintf(earlier_unit_names[earlier_unit_count], PROTO_UNIT_SIZE, "%s", unit);
        earlier_unit_count++;
    }
}

static void earlier_file(void *ctx, const char *game_path, long length, unsigned long sum, int object)
{
    ModFile *m;

    (void)ctx;

    if (length <= 0)
    {
        return;
    }

    if ((m = next_mod_file(game_path, length)) == NULL)
    {
        fprintf(stderr, "[rewraithed] mods: no memory for %s\n", game_path);
        return;
    }

    snprintf(m->disk, sizeof(m->disk), "%s%s", earlier_folder, game_path);
    m->size = length;
    m->fallback = object;
    m->entry.checkSumFull = (long)sum;
    count_mod_file(m);
}

/* the directory table and every directory's files, for the lookups below
 * (read once) */
static void read_disc_directories(void)
{
    unsigned char word[4];
    unsigned char *dirs;
    long d;

    if (disc_entries != NULL)
    {
        return;
    }

    if (!read_bigfile(0, word, 4) || ((disc_dir_count = get32(word)) <= 0) || (disc_dir_count > 4096))
    {
        disc_dir_count = 0;
        return;
    }

    dirs = (unsigned char *)malloc(disc_dir_count * 8);
    disc_dir_ids = (short *)malloc(disc_dir_count * sizeof(short));

    if ((dirs == NULL) || (disc_dir_ids == NULL) || !read_bigfile(4, dirs, disc_dir_count * 8))
    {
        free(dirs);
        disc_dir_count = 0;
        return;
    }

    for (d = 0; d < disc_dir_count; d++)
    {
        long offset = get32(dirs + d * 8 + 4);
        long num_files, i;
        unsigned char *files;
        BigFileEntry *grown;

        disc_dir_ids[d] = (short)(dirs[d * 8] | (dirs[d * 8 + 1] << 8));

        if (!read_bigfile(offset, word, 4) || ((num_files = get32(word)) <= 0) || (num_files > 65536) ||
            ((files = (unsigned char *)malloc(num_files * 16)) == NULL))
        {
            continue;
        }

        grown = (BigFileEntry *)realloc(disc_entries, (disc_entry_count + num_files) * sizeof(BigFileEntry));

        if ((grown != NULL) && read_bigfile(offset + 4, files, num_files * 16))
        {
            disc_entries = grown;

            for (i = 0; i < num_files; i++)
            {
                BigFileEntry *e = &disc_entries[disc_entry_count++];

                e->fileHash = get32(files + i * 16);
                e->fileLen = get32(files + i * 16 + 4);
                e->filePos = get32(files + i * 16 + 8);
                e->checkSumFull = get32(files + i * 16 + 12);
            }
        }
        else if (grown != NULL)
        {
            disc_entries = grown;
        }

        free(files);
    }

    free(dirs);
}

/* 1 for a file in a folder of "lost" that has its own reader:
 *  - mods: the level editor's edits of the Lost Levels.
 *  - uncut: -uncut's changes to the disc's units.
 *  - sunlight, movie: what -uncut's Sunlight Forge and third Kain fight are made from.
 *  - text, voices: the copies of subtitle_files.c. The voices alone would take 155 MB of memory. */
static int lost_own_folder(const char *game_path)
{
    static const char *const folders[] = { "\\mods\\", "\\uncut\\", "\\sunlight\\", "\\movie\\", "\\text\\", "\\voices\\" };
    int i;

    for (i = 0; i < (int)(sizeof(folders) / sizeof(folders[0])); i++)
    {
        if (_strnicmp(game_path, folders[i], strlen(folders[i])) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/* 1 for a file of a room that the disc also has. `unit` gets the room's name. */
static int disc_has_room(const char *game_path, char unit[PROTO_UNIT_SIZE])
{
    const char *bin = strstr(game_path, "\\bin\\");
    short id;
    long d;

    if ((_strnicmp(game_path, "\\kain2\\area\\", 12) != 0) || (bin == NULL))
    {
        return 0;
    }

    snprintf(unit, PROTO_UNIT_SIZE, "%.*s", (int)strcspn(bin + 5, "."), bin + 5);
    id = (short)LOAD_HashUnit(unit);

    for (d = 0; d < disc_dir_count; d++)
    {
        if (disc_dir_ids[d] == id)
        {
            return 1;
        }
    }

    return 0;
}

/* The lost folder's own files. Of the rooms that the disc has, only a starting
 * place (city4, the Spirit Forge) comes from here. The doorways of the others lead
 * to rooms of the disc. The texture block on each side has only the pictures of the
 * disc's rooms. */
static void add_lost_file(const char *game_path, const char *disk_path, void *ctx)
{
    char unit[PROTO_UNIT_SIZE];

    if (!lost_own_folder(game_path) && (!disc_has_room(game_path, unit) || (lost_level_by_unit(unit) != NULL)))
    {
        add_mod_file(game_path, disk_path, ctx);
    }
}

static void scan_lost_mods(const char *lost, port_mod_file_cb cb)
{
    char own_mods[MAX_PATH_LENGTH];

    snprintf(own_mods, sizeof(own_mods), "%s\\mods", lost);
    port_scan_folder(own_mods, cb, NULL);
}

static void add_earlier_areas(void)
{
    const char *date = chosen_areas();
    int format;

    if (date[0] == '\0')
    {
        return;
    }

    /* the Lost Levels (Load Lost Levels in the launcher, port/shared/
     * lost_levels.h): the lost folder, as a mods folder that comes first
     * (its units.txt adds the units the disc lacks) */
    if (_stricmp(date, "lost") == 0)
    {
        if (!lost_levels_ready())
        {
            printf("[rewraithed] lost levels: not converted yet (Load Lost Levels in the launcher)\n");
            return;
        }

        lost_levels_folder(earlier_folder, sizeof(earlier_folder));
        port_uncut_files_lost();
        scan_lost_mods(earlier_folder, add_mod_file);
        port_scan_folder(earlier_folder, add_lost_file, NULL);
        printf("[rewraithed] lost levels: from %s\n", earlier_folder);
        earlier_folder[0] = '\0';
        return;
    }

    if ((strcmp(date, E3_AREAS) == 0) && !e3_levels_ready())
    {
        printf("[rewraithed] E3 demo: not converted yet, or by an older version (Load E3 Demo in the launcher)\n");
        return;
    }

    snprintf(earlier_date, sizeof(earlier_date), "%s", date);
    proto_areas_folder(earlier_date, earlier_folder, sizeof(earlier_folder));
    format = proto_areas_read(earlier_date, NULL, NULL, NULL);

    if (format < 0)
    {
        printf("[rewraithed] earlier areas: no maps of the %s prototype in %s (Extract Earlier Areas in the launcher)\n",
            earlier_date, earlier_folder);
        earlier_date[0] = '\0';
        return;
    }

    if (format == 0)
    {
        printf("[rewraithed] earlier areas: the %s prototype's maps have an older level format the game can't load\n",
            earlier_date);
        earlier_date[0] = '\0';
        return;
    }

    /* the prototype's own mods (proto\<date>\mods, where the level editor
     * installs edits of its maps) come before its maps; the mods folder's come
     * after them */
    {
        char own_mods[MAX_PATH_LENGTH];
        size_t n;

        snprintf(own_mods, sizeof(own_mods), "%s", earlier_folder);
        n = strlen(own_mods);

        if ((n > 6) && (_stricmp(own_mods + n - 6, "\\areas") == 0))
        {
            snprintf(own_mods + n - 6, sizeof(own_mods) - (n - 6), "\\mods");
            port_scan_folder(own_mods, add_mod_file, NULL);
        }
    }

    proto_areas_read(earlier_date, earlier_unit, earlier_file, NULL);
    read_disc_directories();

    printf("[rewraithed] earlier areas: %d maps of the %s prototype\n", earlier_unit_count, earlier_date);
}

/* With -uncut, the Lost Levels' units the disc lacks (the Undercity's warp
 * gate leads to one, warpgate_hooks.c), when they are converted and none
 * were chosen to start in: their files, units.txt and objects, but not the
 * units the disc has (the Remaster's city4 is the Spirit Forge's). */
static void add_lost_new_unit_file(const char *game_path, const char *disk_path, void *ctx)
{
    char unit[PROTO_UNIT_SIZE];

    if (!lost_own_folder(game_path) && !disc_has_room(game_path, unit))
    {
        add_mod_file(game_path, disk_path, ctx);
    }
}

/* -uncut: the files it changes, from the Lost Levels' conversion (the Water
 * Forge as aluka47, aluka14's textures and the forge's funnel,
 * lost_levels.c): before the Lost Levels themselves, whose funnel is the
 * forge's as aluka13 */
static void add_uncut_lost_files(void)
{
    char folder[MAX_PATH_LENGTH];
    char uncut[MAX_PATH_LENGTH];

    if (!port_has_flag("-uncut") || !lost_levels_ready())
    {
        return;
    }

    lost_levels_folder(folder, sizeof(folder));
    snprintf(uncut, sizeof(uncut), "%s\\uncut", folder);
    port_scan_folder(uncut, add_mod_file, NULL);
}

static void add_uncut_lost_units(void)
{
    char folder[MAX_PATH_LENGTH];

    if (!port_has_flag("-uncut") || !lost_levels_ready())
    {
        return;
    }

    lost_levels_folder(folder, sizeof(folder));

    /* chosen, they are all served already (add_earlier_areas) */
    if (_stricmp(chosen_areas(), "lost") == 0)
    {
        return;
    }

    read_disc_directories();
    port_uncut_files_lost();
    scan_lost_mods(folder, add_lost_new_unit_file);
    port_scan_folder(folder, add_lost_new_unit_file, NULL);
    printf("[rewraithed] -uncut: the Lost Levels' own units, from %s\n", folder);
}

/* the pictures of the port's achievements (achievement_pictures.c) */
static void add_achievement_pictures(void)
{
    static unsigned char rgba[PICTURE_TEXTURE * PICTURE_TEXTURE * 4];

    printf("[rewraithed] achievements: %d pictures\n",
        port_achievement_pictures(port_mod_read_disc, port_has_flag("-uncut") ? port_mod_read_served : NULL, rgba));
    PsyX_PortSetExtTexture(PORT_PICTURE_SLOT + PORT_PICTURES_ACHIEVEMENTS, rgba, PICTURE_TEXTURE, PICTURE_TEXTURE);
}

/* For LOAD_ChangeDirectoryByID: the index in the directory table that stands
 * in for an earlier map's missing directory, or -1. Another map of its area
 * (the same name up to the number) if the disc has one, else the first map's. */
int port_earlier_directory(int id, const BigFileDirEntry *list, int count)
{
    int i, k;

    if (!port_earlier_areas_on() || (id == 0))
    {
        return -1;
    }

    for (i = 0; i < count; i++)
    {
        if (list[i].streamUnitID == id)
        {
            return -1;
        }
    }

    for (k = 0; k < earlier_unit_count; k++)
    {
        if (earlier_unit_ids[k] == (short)id)
        {
            break;
        }
    }

    if (k == earlier_unit_count)
    {
        return -1;
    }

    {
        char name[PROTO_UNIT_SIZE];
        size_t n = strcspn(earlier_unit_names[k], "0123456789");
        int number;

        for (number = 0; number < 100; number++)
        {
            snprintf(name, sizeof(name), "%.*s%d", (int)n, earlier_unit_names[k], number);

            for (i = 0; i < count; i++)
            {
                if (list[i].streamUnitID == (short)LOAD_HashUnit(name))
                {
                    return i;
                }
            }
        }
    }

    return (count > 1) ? 1 : -1;
}

/* the first one with this hash in all directories of the disc, or NULL */
static BigFileEntry *disc_entry(long hash)
{
    long i;

    for (i = 0; i < disc_entry_count; i++)
    {
        if (disc_entries[i].fileHash == hash)
        {
            return &disc_entries[i];
        }
    }

    return NULL;
}

/* a file no directory the game has read lists: any directory's, else the
 * prototype's own object */
static BigFileEntry *earlier_disc_entry(long hash)
{
    BigFileEntry *entry = disc_entry(hash);
    long i;

    if (entry != NULL)
    {
        return entry;
    }

    for (i = 0; i < mod_count; i++)
    {
        if (mod_files[i].fallback && (mod_files[i].entry.fileHash == hash))
        {
            if (!mod_files[i].reported)
            {
                mod_files[i].reported = 1;
                printf("[rewraithed] earlier areas: loading %s from the %s prototype (the disc has none)\n",
                    mod_files[i].path, earlier_date);
            }

            return &mod_files[i].entry;
        }
    }

    return NULL;
}

/* a file's data, read the first time that something asks for it */
static int load_mod_file(ModFile *m)
{
    FILE *f;

    if (m->data != NULL)
    {
        return 1;
    }

    m->data = calloc((size_t)m->sectors, SECTOR_DATA);
    f = fopen(m->disk, "rb");

    if ((m->data == NULL) || (f == NULL) || (fread(m->data, 1, (size_t)m->size, f) != (size_t)m->size))
    {
        fprintf(stderr, "[rewraithed] earlier areas: cannot read %s\n", m->disk);

        if (f != NULL)
        {
            fclose(f);
        }

        return m->data != NULL;
    }

    fclose(f);

    return 1;
}

const unsigned char *port_mod_file_data(const char *game_path, long *size)
{
    ModFile *m = find_mod_file(game_path);

    if ((m == NULL) || !load_mod_file(m))
    {
        return NULL;
    }

    *size = m->length;

    return m->data;
}

unsigned char *port_mod_read_served(void *ctx, const char *path, long *size)
{
    const unsigned char *data = port_mod_file_data(path, size);
    unsigned char *copy = (data != NULL) ? (unsigned char *)malloc(*size) : NULL;

    (void)ctx;

    return (copy != NULL) ? memcpy(copy, data, *size) : NULL;
}

/* -uncut: the uncut rooms' objects get UniqueIDs of their own (uncut_ids.c), also in
 * the mods folders of the Lost Levels and of a prototype. The player's own mods come
 * later and stay as they are. */
static void add_uncut_ids(void)
{
    int i, changed, any = 0;

    for (i = 0; port_has_flag("-uncut") && (i < mod_count); i++)
    {
        ModFile *m = &mod_files[i];

        changed = (m->data != NULL) ? uncut_new_ids(m->path, m->data, m->length) : 0;
        any |= (changed > 0);

        if (changed < 0)
        {
            printf("[rewraithed] -uncut: %s is damaged and keeps its UniqueIDs\n", m->path);
        }
    }

    if (any)
    {
        printf("[rewraithed] -uncut: the uncut rooms' objects have a UniqueID of their own\n");
    }
}

/* -uncut's rooms go to files for the level viewer (native/uncut_map_files.c). Before
 * the mods, which are not a part of it. Not with earlier areas, which have rooms of their own. */
static void write_uncut_map_files(void)
{
    char report[700];
    int i, written;

    if (!port_has_flag("-uncut") || !port_mod_disc_areas())
    {
        return;
    }

    for (i = 0; i < mod_count; i++)
    {
        uncut_map_files_add(mod_files[i].path, mod_files[i].data, mod_files[i].length);
    }

    written = uncut_map_files_write(report, sizeof(report));
    printf("[rewraithed] -uncut: %s%s\n", written ? "the uncut folder's rooms, " : "no rooms in the uncut folder: ", report);
}

/* --- mod folders (the launcher's Mods window, port/shared/mod_folders.h) ---
 * The mods folder's folders with a mod.ini that [Mods] turns on, in the
 * window's order (folder names alphabetically), each before the next and
 * before the mods folder's loose files: the first file for a path wins. */
static void add_mod_folders(void)
{
    static FolderMod folders[MAX_FOLDER_MODS];
    int count = mod_folders_list(folders, MAX_FOLDER_MODS);
    int i, k;

    for (i = 0; i < count; i++)
    {
        for (k = 0; k < port_settings.folderModCount; k++)
        {
            if (_stricmp(port_settings.folderMods[k], folders[i].folder) == 0)
            {
                printf("[rewraithed] mods: %s (mods\\%s)\n", folders[i].name, folders[i].folder);
                port_scan_mod_folder(folders[i].folder, add_mod_file, NULL);
                break;
            }
        }
    }
}

/* For the CD drive: puts the patched directory table into the bigfile's first sectors. */
void port_mod_patch_sector(int lba, unsigned char *data)
{
    if ((patched_header != NULL) && (lba >= bigfile_base_lba) && (lba < bigfile_base_lba + patched_header_sectors))
    {
        long part = lba - bigfile_base_lba;
        long bytes = SECTOR_DATA;

        memcpy(data, patched_header + part * SECTOR_DATA, bytes);
    }
}

/* Finds BIGFILE.DAT the same way the loader does, then the mods. */
void LOAD_InitCdLoader(char *bigFileName, char *voiceFileName)
{
    CdlFILE fp;
    int i, ownMaps;

    if (CdSearchFile(&fp, bigFileName) != NULL)
    {
        bigfile_base_lba = CdPosToInt(&fp.pos);

        /* virtual sectors start after the last sector of the disc */
        mod_next_lba = port_cd_image_sectors() + 1000;

        /* every directory's files: a file the game asks for in a directory
         * that doesn't list it is found in another (the Underworld's
         * rechargers, qol.c, use pillars1's objects while under1's
         * directory is the current one) */
        read_disc_directories();
        port_uncut_files_first();
        ownMaps = !port_mod_disc_areas() && (_stricmp(chosen_areas(), "lost") != 0);

        if (!ownMaps)
        {
            add_uncut_lost_files();
        }

        add_earlier_areas();

        /* it changes rooms of the disc and of the Lost Levels, so the chosen maps of a prototype or of the E3 demo come first */
        if (ownMaps)
        {
            add_uncut_lost_files();
        }

        add_uncut_lost_units();
        add_uncut_ids();
        write_uncut_map_files();
        add_mod_folders();
        port_scan_mods_folder(add_mod_file, NULL);
        port_uncut_files_last();

        if (PORT_RETAIL)
        {
            add_achievement_pictures();
        }

        for (i = 0; i < mod_count; i++)
        {
            ModFile *m = &mod_files[i];
            unsigned long sum = (unsigned long)m->entry.checkSumFull;   /* 0, or that of a file on the disk */
            long k;

            for (k = 0; (m->data != NULL) && (k < m->length); k += 4)
            {
                sum += (unsigned long)get32(m->data + k);
            }

            m->entry.checkSumFull = (long)sum;
            m->entry.filePos = (m->first_lba - bigfile_base_lba) * SECTOR_DATA;
        }

        build_unit_directories();

        if (mod_next_lba >= (100 * 60 * 75) - 150)
        {
            fprintf(stderr, "[rewraithed] mods: too much data for the CD address range\n");
            mod_count = 0;
            free(patched_header);
            patched_header = NULL;
        }
    }

    LOAD_InitCdLoader_psx(bigFileName, voiceFileName);
}

BigFileEntry *LOAD_GetBigFileEntryByHash(long hash)
{
    int i;

    for (i = 0; i < mod_count; i++)
    {
        if (!mod_files[i].fallback && (mod_files[i].entry.fileHash == hash))
        {
            if (!mod_files[i].reported)
            {
                mod_files[i].reported = 1;
                if (mod_files[i].disk[0] != '\0')
                {
                    printf("[rewraithed] earlier areas: loading %s from the %s prototype\n", mod_files[i].path, earlier_date);
                }
                else
                {
                    printf("[rewraithed] mods: loading %s from the mods folder\n", mod_files[i].path);
                }
            }

            return &mod_files[i].entry;
        }
    }

    {
        BigFileEntry *entry = LOAD_GetBigFileEntryByHash_psx(hash);

        /* not in the current directory or the root: any directory's, then
         * an earlier area's own object */
        if (entry == NULL)
        {
            entry = earlier_disc_entry(hash);
        }

        return entry;
    }
}

/* For the CD drive: the 2048 data bytes of a virtual sector, or NULL. */
const unsigned char *port_mod_sector(int lba)
{
    int i;

    for (i = 0; i < mod_count; i++)
    {
        ModFile *m = &mod_files[i];

        if ((lba >= m->first_lba) && (lba < m->first_lba + m->sectors))
        {
            if ((m->data == NULL) && ((m->disk[0] == '\0') || !load_mod_file(m)))
            {
                return NULL;
            }

            return m->data + (size_t)(lba - m->first_lba) * SECTOR_DATA;
        }
    }

    return NULL;
}
