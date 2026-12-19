/* Force-included ahead of prefix.h: libc and SDL before the prefix neutralizes asm and
 * attributes, then the Microsoft spellings upstream's sources use. */
#ifndef REWRAITHED_LINUX_CRT_H
#define REWRAITHED_LINUX_CRT_H

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>

#define __int64 long long
#define __declspec(x) __declspec_##x
#define __declspec_thread __thread
#define _stricmp SDL_strcasecmp
#define _strnicmp SDL_strncasecmp
#define _strlwr SDL_strlwr
#define _fseeki64 fseeko
#define _ftelli64 ftello

/* paths with backslashes, in another case (src/win32.c) */
FILE *port_fopen(const char *path, const char *mode);
FILE *port_freopen(const char *path, const char *mode, FILE *stream);
#define fopen port_fopen
#define freopen port_freopen

#ifndef PORT_NATIVE
int strcmpi(char *left, char *right);

/* glibc's i386 intptr_t is int; the game mixes it with long */
#define intptr_t long
#define uintptr_t unsigned long
#include "port/psx_rng.h"
#endif

#endif
