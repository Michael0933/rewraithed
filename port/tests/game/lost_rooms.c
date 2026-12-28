/*
 * The files that the game loads with "Load Lost Levels" on (mod_files.c), with an
 * invented disc and an invented game folder. A room that the disc also has comes from
 * the disc, as its neighbours do. Each start of the game is a process, as the list of
 * served files is made once.
 */
#include "common.h"
#include "Game/LOAD3D.h"
#include "port/cd_drive.h"
#include "mod_folders.h"
#include "proto_disc.h"
#include "settings.h"
#include "achievement_pictures.h"
#include "uncut_ids.h"
#include "uncut_lair_retreat.h"
#include "uncut_boss_music.h"
#include "uncut_lost_music.h"
#include "uncut_priestess_object.h"
#include "uncut_turel_scene.h"
#include "../common/check.h"

#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MRLOCK  "\\kain2\\area\\mrlock\\bin\\"

enum { SECTOR = 2048, BIGFILE = 40, SECTORS = 32, HEAD = 4, ENTRY = 16 };

/* the first byte of a file says where it comes from */
enum { NOWHERE = 0, DISC = 'd', LOST = 'l', EDIT = 'e', UNCUT = 'u', MODS = 'm' };

typedef struct
{
    const char *what, *path;
    int onDisc;
    const char *folders;        /* the folders that have it: LOST, EDIT, UNCUT, MODS */
    int expected, withUncut;
} Case;

static const Case cases[] =
{
    { "a room that the disc lacks", MRLOCK "mrlock12.drm", 0, "l", LOST, LOST },
    { "a room that the disc has", MRLOCK "mrlock1.drm", 1, "l", DISC, DISC },
    { "the pictures of a room that the disc has", MRLOCK "mrlock1.crm", 1, "l", DISC, DISC },
    { "a starting place that the disc also has", "\\kain2\\area\\city\\bin\\city4.drm", 1, "l", LOST, LOST },
    { "an object", "\\kain2\\object\\grate\\grate.drm", 0, "l", LOST, LOST },
    { "the player's edit of a room that the disc has", MRLOCK "mrlock2.drm", 1, "le", EDIT, EDIT },
    { "a room of the disc that -uncut changes", "\\kain2\\area\\aluka\\bin\\aluka47.drm", 1, "u", DISC, UNCUT },
    { "a room of the disc in the mods folder", MRLOCK "mrlock7.drm", 1, "lm", MODS, MODS },
};

PortSettings port_settings;

static int uncut;
static char root[] = "/tmp/lost_rooms.XXXXXX";
static unsigned char disc[SECTORS][SECTOR];

/* --- the disc: one directory for each room or object, then the files, a sector each --- */

static void put32(int at, long v)
{
    memcpy((unsigned char *)disc + at, &v, 4);
}

static void make_disc(void)
{
    int i, dirs = 0;

    for (i = 0; i < COUNT(cases); i++)
    {
        char unit[16];
        int list = (1 + i) * SECTOR, file = (1 + COUNT(cases) + i) * SECTOR;

        if (cases[i].onDisc)
        {
            snprintf(unit, sizeof(unit), "%s", strrchr(cases[i].path, '\\') + 1);
            *strchr(unit, '.') = '\0';
            put32(HEAD + dirs * 8, (LOAD_HashUnit(unit) & 0xFFFF) | (1 << 16));
            put32(HEAD + dirs * 8 + 4, list);
            put32(list, 1);
            put32(list + HEAD, LOAD_HashName((char *)cases[i].path));
            put32(list + HEAD + 4, 4);
            put32(list + HEAD + 8, file);
            put32(file, DISC);
            dirs++;
        }
    }

    put32(0, dirs);
}

int port_cd_image_sectors(void) { return BIGFILE + SECTORS; }

int port_cd_read_data(int lba, unsigned char *out)
{
    CHECK((lba >= BIGFILE) && (lba < BIGFILE + SECTORS));
    memcpy(out, disc[lba - BIGFILE], SECTOR);
    return 1;
}

CdlFILE *__wrap_CdSearchFile(CdlFILE *fp, char *name)
{
    (void)name;
    CdIntToPos(BIGFILE, &fp->pos);
    return fp;
}

/* the loader itself: it has read no directory yet */
void __wrap_LOAD_InitCdLoader_psx(char *bigFile, char *voiceFile) { (void)bigFile, (void)voiceFile; }
BigFileEntry *__wrap_LOAD_GetBigFileEntryByHash_psx(long hash) { (void)hash; return NULL; }

/* --- the settings, and -uncut's builders, which make nothing here --- */

const char *port_arg(const char *name) { return (strcmp(name, "-earlierareas") == 0) ? "lost" : NULL; }
int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
int __wrap_lost_levels_ready(void) { return 1; }

static int pictures_made;

/* It reads the disc before the game does: each file that is there, and no other one */
int port_achievement_pictures(UncutReadFile readMain, UncutReadFile readApril, void *april, unsigned char *rgba)
{
    int i;

    (void)readApril, (void)april, (void)rgba;
    pictures_made++;

    for (i = 0; i < COUNT(cases); i++)
    {
        long size = 0;
        unsigned char *data = readMain(NULL, cases[i].path, &size);

        CHECK((data != NULL) == (cases[i].onDisc != 0));
        CHECK((data == NULL) || ((size == 4) && (data[0] == DISC)));
        free(data);
    }

    return 0;
}

int mod_folders_list(FolderMod *out, int max) { (void)out, (void)max; return 0; }

int uncut_new_ids(const char *path, unsigned char *data, long size) { (void)path, (void)data, (void)size; return 0; }
void uncut_lost_music(UncutReadFile read, UncutAddFile add) { (void)read, (void)add; }

int uncut_lair_retreat(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    (void)read, (void)add, (void)ctx;
    snprintf(report, size, "not here");
    return 0;
}

int proto_disc_locate(ProtoDisc disc, char *out, size_t size, char *problem, size_t problemSize)
{
    (void)disc, (void)out, (void)size;
    snprintf(problem, problemSize, "not here");
    return 0;
}

int uncut_boss_music(UncutReadFile readMain, UncutReadFile readMay, UncutAddFile add, void *ctx, char *report, size_t size)
{
    (void)readMain, (void)readMay, (void)add, (void)ctx, (void)report, (void)size;
    CHECK(!"called without May's disc");
    return 0;
}

int uncut_turel_scene(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_lair_retreat(read, add, ctx, report, size);
}

int uncut_priestess_object(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    (void)read; (void)add; (void)ctx;
    snprintf(report, size, "she stands still and is silent");
    return 0;
}

/* --- the game folder --- */

static const char *folder_of(int from)
{
    return (from == LOST) ? "lost" : (from == EDIT) ? "lost/mods" : (from == UNCUT) ? "lost/uncut" : "mods";
}

static void make_folder(void)
{
    char file[300], command[400], *c;
    const char *from;
    FILE *f;
    int i;

    CHECK(mkdtemp(root) != NULL);

    for (i = 0; i < COUNT(cases); i++)
    {
        for (from = cases[i].folders; *from != '\0'; from++)
        {
            snprintf(file, sizeof(file), "%s/%s%s", root, folder_of(*from), cases[i].path);

            for (c = file; *c != '\0'; c++)
            {
                *c = (*c == '\\') ? '/' : *c;
            }

            snprintf(command, sizeof(command), "mkdir -p $(dirname %s)", file);
            CHECK(system(command) == 0);
            CHECK((f = fopen(file, "wb")) != NULL);
            fputc(*from, f);
            fclose(f);
        }
    }
}

/* the file as the game finds it: by its hash, then its first sector */
static int loaded_from(const char *path)
{
    BigFileEntry *entry = LOAD_GetBigFileEntryByHash(LOAD_HashName((char *)path));
    const unsigned char *data;
    int lba;

    if (entry == NULL)
    {
        return NOWHERE;
    }

    lba = BIGFILE + entry->filePos / SECTOR;
    data = port_mod_sector(lba);

    return (data != NULL) ? data[0] : disc[lba - BIGFILE][0];
}

static int start(int withUncut)
{
    int i, faults = 0;

    uncut = withUncut;
    LOAD_InitCdLoader("\\BIGFILE.DAT;1", "\\VOICE.XA;1");
    CHECK(pictures_made == PORT_RETAIL);

    for (i = 0; i < COUNT(cases); i++)
    {
        int expected = uncut ? cases[i].withUncut : cases[i].expected, from = loaded_from(cases[i].path);

        if (from != expected)
        {
            fprintf(stderr, "%s%s: %s: from '%c', not '%c'\n", VARIANT, uncut ? " -uncut" : "", cases[i].what,
                from ? from : '-', expected);
            faults++;
        }
    }

    return faults;
}

int main(void)
{
    char text[300];
    int withUncut, status, faults = 0;
    ssize_t n;

    scenario = "lost rooms";
    make_disc();
    make_folder();

    /* the folder of the game is that of the AppImage */
    n = readlink("/proc/self/exe", text, sizeof(text) - 1);
    CHECK(n > 0);
    text[n] = '\0';
    *strrchr(text, '/') = '\0';
    setenv("APPDIR", text, 1);
    snprintf(text, sizeof(text), "%s/Rewraithed", root);
    setenv("APPIMAGE", text, 1);

    for (withUncut = 0; withUncut < 2; withUncut++)
    {
        pid_t child = fork();

        if (child == 0)
        {
            _exit(start(withUncut) != 0);
        }

        CHECK((waitpid(child, &status, 0) == child) && WIFEXITED(status));
        faults += WEXITSTATUS(status);
    }

    snprintf(text, sizeof(text), "rm -rf %s", root);
    CHECK(system(text) == 0);

    return faults != 0;
}
