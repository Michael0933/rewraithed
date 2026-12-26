/* Start of Rewraithed.app, before main of the launcher and the games. An app must not change its
 * own folder, so settings, saves and discs are in Application Support. As in the AppImage, APPDIR
 * and APPIMAGE give the folder to GetModuleFileNameA (port/linux/src/win32.c). */
#include <signal.h>
#include <stdio.h>
#include <sys/stat.h>

#include "../include/port/macos_crt.h"

__attribute__((constructor)) static void start(void)
{
    static const char *const folders[] = {"", "/disc", "/proto", "/lost"};
    const char *home = getenv("HOME"), *temporary = getenv("TMPDIR");
    char program[PATH_MAX], path[PATH_MAX], *inside;

    signal(SIGPIPE, SIG_IGN);     /* in place of MSG_NOSIGNAL */
    if (temporary)
    {
        setenv("XDG_RUNTIME_DIR", temporary, 0);     /* Discord's socket */
    }
    if (!home || mac_program(program, sizeof(program)) < 0 || !(inside = strstr(program, "/Contents/MacOS/")))
    {
        return;
    }
    *inside = 0;
    setenv("APPDIR", program, 1);
    for (int i = 0; i < 4; i++)
    {
        snprintf(path, sizeof(path), "%s/Library/Application Support/Rewraithed%s", home, folders[i]);
        mkdir(path, 0755);
    }
    snprintf(path, sizeof(path), "%s/Library/Application Support/Rewraithed/Rewraithed", home);
    setenv("APPIMAGE", path, 1);
}
