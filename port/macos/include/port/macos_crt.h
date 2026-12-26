/* Force-included ahead of the Linux files (cmake/MacOS.cmake): the functions and constants that
 * macOS does not have. */
#ifndef REWRAITHED_MACOS_CRT_H
#define REWRAITHED_MACOS_CRT_H

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <SDL.h>

int _NSGetExecutablePath(char *out, uint32_t *size);

/* /proc/self/exe */
static inline ssize_t mac_program(char *out, size_t size)
{
    char path[PATH_MAX], real[PATH_MAX];
    uint32_t room = sizeof(path);
    size_t length;

    if (_NSGetExecutablePath(path, &room) != 0 || !realpath(path, real))
    {
        return -1;
    }
    length = strlcpy(out, real, size);
    return length < size ? (ssize_t)length : -1;
}
#define readlink(link, out, size) mac_program(out, size)

/* win32.c reads *rest after the last part. Linux sets an empty string there, and macOS sets NULL. */
static inline char *mac_strtok_r(char *text, const char *separators, char **rest)
{
    char *part = strtok_r(text, separators, rest);

    if (!*rest)
    {
        *rest = (char *)"";
    }
    return part;
}
#undef strtok_r
#define strtok_r(text, separators, rest) mac_strtok_r(text, separators, rest)

static inline void explicit_bzero(void *p, size_t size)
{
    memset(p, 0, size);
    __asm__ volatile("" : : "r"(p) : "memory");
}

#define SDL_LoadObject(library) SDL_LoadObject("/usr/lib/libcurl.4.dylib")

#ifndef SOCK_CLOEXEC
#define SOCK_CLOEXEC 0
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0     /* src/app.c ignores SIGPIPE */
#endif

#endif
