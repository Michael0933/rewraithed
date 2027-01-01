/* A game's folder in /tmp, with an invented Steam library for the Remaster. The names of files are from that
 * folder on. It needs WRAP GetModuleFileNameA port_fopen. */
#ifndef REWRAITHED_TEST_GAME_FOLDER_H
#define REWRAITHED_TEST_GAME_FOLDER_H

#include "check.h"
#include "settings.h"

#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define REMASTER    "home/.local/share/Steam/steamapps/common/Soul Reaver I-II"

/* its folders, in the order of LANGUAGE_* */
static const char *const language_folder[LANGUAGE_COUNT] = { "EN", "FR", "DE", "IT", "ES" };

static char folder[] = "/tmp/game_folder.XXXXXX";       /* mkdtemp(folder) makes it */
static int opened;          /* files, and not by the test */

/* the game's folder, with the separators of Windows */
unsigned int __wrap_GetModuleFileNameA(void *module, char *out, unsigned int size)
{
    (void)module;
    return snprintf(out, size, "\\tmp\\%s\\game.exe", folder + strlen("/tmp/"));
}

FILE *__real_port_fopen(const char *path, const char *mode);

FILE *__wrap_port_fopen(const char *path, const char *mode)
{
    FILE *f = __real_port_fopen(path, mode);

    opened += (f != NULL);
    return f;
}

static const char *in_folder(const char *name)
{
    static char path[300];

    snprintf(path, sizeof(path), "%s/%s", folder, name);
    return path;
}

static void write_bytes(const char *name, const char *bytes)
{
    FILE *f = __real_port_fopen(in_folder(name), "wb");

    CHECK((f != NULL) && (fwrite(bytes, 1, strlen(bytes), f) == strlen(bytes)) && (fclose(f) == 0));
}

static void make_folders(const char *name)
{
    char path[300], *c;

    snprintf(path, sizeof(path), "%s/", in_folder(name));

    for (c = path + strlen(folder) + 1; *c != '\0'; c++)
    {
        if (*c == '/')
        {
            *c = '\0';
            mkdir(path, 0700);
            *c = '/';
        }
    }
}

/* NULL: no such file */
static void write_text(const char *name, const char *bytes)
{
    remove(in_folder(name));

    if (bytes != NULL)
    {
        write_bytes(name, bytes);
    }
}

static int has(const char *name) { return access(in_folder(name), F_OK) == 0; }

#endif
