/* The starts of the game around the port's achievements. The list reads its file one time, so
 * each start is a process of its own. What stays between them is the folder of the game. */
#ifndef REWRAITHED_TEST_ACHIEVEMENT_START_H
#define REWRAITHED_TEST_ACHIEVEMENT_START_H

#include "check.h"
#include "settings.h"

#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

PortSettings port_settings;

static char folder[] = "/tmp/achievements.XXXXXX";
static int uncut;
static const char *option, *option_value;       /* another start option */

int port_has_flag(const char *name) { return (uncut && (strcmp(name, "-uncut") == 0)) || ((option != NULL) && (strcmp(name, option) == 0)); }
const char *port_arg(const char *name) { return ((option != NULL) && (strcmp(name, option) == 0)) ? option_value : NULL; }

/* with the separators that the game's own one gives, also on Linux */
void port_exe_folder(char *out, size_t size)
{
    char *c;

    snprintf(out, size, "%s", folder);

    for (c = out; *c != '\0'; c++)
    {
        *c = (*c == '/') ? '\\' : *c;
    }
}

static void file_name(char *out, size_t size) { snprintf(out, size, "%s/achievements%s.txt", folder, uncut ? "-uncut" : ""); }

/* the unlocked rows of this mode, or no file */
static void write_file(const char *text)
{
    char name[200];
    FILE *f;

    file_name(name, sizeof(name));
    remove(name);

    if (text != NULL)
    {
        f = fopen(name, "wb");
        CHECK((f != NULL) && (fputs(text, f) >= 0) && (fclose(f) == 0));
    }
}

static void run_start(void (*play)(int), int value)
{
    int status;
    pid_t child = fork();

    CHECK(child >= 0);

    if (child == 0)
    {
        play(value);
        _exit(0);
    }

    CHECK((waitpid(child, &status, 0) == child) && WIFEXITED(status) && (WEXITSTATUS(status) == 0));
}

#endif
