/* The parts of SDL, Win32 and the C library that the game cannot call in the host. These
 * functions take a callback, return memory that the game frees, or use a struct with pointers.
 * outside_<function> is the host's function (convert.py makes the wrapper). */
#include <windows.h>
#include <winhttp.h>

#include <ctype.h>
#include <pthread.h>
#include <stdarg.h>
#include <time.h>
#include <unistd.h>

#include <SDL.h>

#include "host.h"

/* WASI programs start in "/". Ordering-table links have 24 bits (port/include/port/memory_map.h). */
__attribute__((constructor)) static void start(void)
{
    extern const char __heap_base[];
    char folder[MAX_PATH];

    if ((uintptr_t)__heap_base > 0x01000000)
    {
        fprintf(stderr, "[rewraithed] static data crosses the 24-bit ordering-table limit\n");
        abort();
    }
    host_current_folder(folder, sizeof(folder));
    chdir(folder);
}

int dup2(int from, int to) { return host_dup2(from, to); }

/* WASI has no time zone */
struct tm *localtime(const time_t *time)
{
    static struct tm local;

    host_local_time(*time, &local.tm_sec);
    return &local;
}

/* --- locks and threads: each thread has its stack in the game's memory --- */
void InitializeCriticalSection(CRITICAL_SECTION *c) { c->mutex = SDL_CreateMutex(); }
void EnterCriticalSection(CRITICAL_SECTION *c) { SDL_LockMutex(c->mutex); }
void LeaveCriticalSection(CRITICAL_SECTION *c) { SDL_UnlockMutex(c->mutex); }

typedef struct { SDL_ThreadFunction run; void *arg; } Start;
struct SDL_Thread { pthread_t thread; Start start; };

static void *thread_main(void *arg)
{
    Start *start = arg;
    return (void *)(intptr_t)start->run(start->arg);
}

SDL_Thread *SDL_CreateThread(SDL_ThreadFunction run, const char *name, void *arg)
{
    SDL_Thread *t = malloc(sizeof(*t));
    pthread_attr_t attributes;

    (void)name;
    t->start = (Start){run, arg};
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, 1 << 20);
    if (pthread_create(&t->thread, &attributes, thread_main, &t->start) != 0)
    {
        free(t);
        return NULL;
    }
    return t;
}

void SDL_WaitThread(SDL_Thread *t, int *status)
{
    void *result;

    if (t)
    {
        pthread_join(t->thread, &result);
        free(t);
        if (status)
        {
            *status = (int)(intptr_t)result;
        }
    }
}

SDL_threadID SDL_ThreadID(void) { return (SDL_threadID)pthread_self(); }

/* The handle only shows that the thread started. No caller waits for it. */
static char detached;

HANDLE CreateThread(void *security, size_t stack, LPTHREAD_START_ROUTINE run, void *arg, DWORD flags, DWORD *id)
{
    SDL_Thread *t = SDL_CreateThread((SDL_ThreadFunction)run, NULL, arg);

    (void)security, (void)stack, (void)flags, (void)id;
    if (t)
    {
        pthread_detach(t->thread);
    }
    return t ? &detached : NULL;
}

BOOL outside_CloseHandle(HANDLE h);
BOOL CloseHandle(HANDLE h) { return h == &detached || outside_CloseHandle(h); }

/* --- processes and addresses --- */
BOOL CreateProcessA(const char *app, char *line, void *a, void *b, BOOL inherit, DWORD flags, void *env,
    const char *dir, STARTUPINFOA *si, PROCESS_INFORMATION *pi)
{
    (void)app, (void)a, (void)b, (void)inherit, (void)flags, (void)env, (void)dir, (void)si;
    *pi = (PROCESS_INFORMATION){.hProcess = host_spawn(line)};
    return pi->hProcess != NULL;
}

BOOL WinHttpCrackUrl(const wchar_t *url, DWORD length, DWORD flags, URL_COMPONENTS *parts)
{
    (void)length, (void)flags;
    parts->nScheme = INTERNET_SCHEME_HTTPS;
    parts->lpszExtraInfo = NULL;
    return host_crack_url(url, parts->lpszHostName, (int)parts->dwHostNameLength, parts->lpszUrlPath,
        (int)parts->dwUrlPathLength, &parts->nPort);
}

/* The PSX addresses, which host.cpp maps */
void *VirtualAlloc(void *address, size_t size, DWORD type, DWORD protect)
{
    (void)size, (void)type, (void)protect;
    return address;
}

/* Exclusive audio is Windows-only and no caller asks for it (focus_pause.c). */
int port_excl_start(void (*fill)(short *, int), int rate) { (void)fill, (void)rate; return 0; }
void port_excl_stop(void) {}
int port_excl_dead(void) { return 1; }

/* --- SDL's C library --- */
void *SDL_malloc(size_t size) { return malloc(size); }
void SDL_free(void *p) { free(p); }
void *(SDL_memcpy)(void *to, const void *from, size_t size) { return memcpy(to, from, size); }
void *(SDL_memset)(void *to, int value, size_t size) { return memset(to, value, size); }
int SDL_strcmp(const char *a, const char *b) { return strcmp(a, b); }
int SDL_strcasecmp(const char *a, const char *b) { return strcasecmp(a, b); }
int SDL_strncasecmp(const char *a, const char *b, size_t size) { return strncasecmp(a, b, size); }
char *SDL_strchr(const char *s, int c) { return strchr(s, c); }
char *SDL_strrchr(const char *s, int c) { return strrchr(s, c); }
char *SDL_strstr(const char *s, const char *part) { return strstr(s, part); }
size_t SDL_strlcpy(char *to, const char *from, size_t size) { return strlcpy(to, from, size); }
int SDL_tolower(int c) { return tolower(c); }
void *SDL_AtomicSetPtr(void **a, void *value) { return __atomic_exchange_n(a, value, __ATOMIC_SEQ_CST); }

char *SDL_strlwr(char *s)
{
    for (char *p = s; *p; p++)
    {
        *p = (char)tolower((unsigned char)*p);
    }
    return s;
}

int SDL_snprintf(char *out, size_t size, const char *format, ...)
{
    va_list args;
    int written;

    va_start(args, format);
    written = vsnprintf(out, size, format, args);
    va_end(args);
    return written;
}

/* The settings folder. SDL's own is in the app, which must not change (app.c). */
char *SDL_GetBasePath(void)
{
    char *path = malloc(MAX_PATH), *end = path;

    GetModuleFileNameA(NULL, path, MAX_PATH);
    for (char *p = path; *p; p++)
    {
        if (*p == '\\')
        {
            *p = '/';
            end = p + 1;
        }
    }
    *end = 0;
    return path;
}

/* --- keyboard: the game keeps SDL's pointer, and debug_capture.c writes to it --- */
static Uint8 keys[SDL_NUM_SCANCODES];

const Uint8 *SDL_GetKeyboardState(int *count)
{
    if (count)
    {
        *count = SDL_NUM_SCANCODES;
    }
    return keys;
}

static void read_keyboard(void)
{
    static Uint8 last[SDL_NUM_SCANCODES];
    Uint8 now[SDL_NUM_SCANCODES];

    host_keyboard(now);
    for (int i = 0; i < SDL_NUM_SCANCODES; i++)
    {
        if (now[i] != last[i])
        {
            keys[i] = last[i] = now[i];
        }
    }
}

int outside_SDL_PollEvent(SDL_Event *event);
int SDL_PollEvent(SDL_Event *event)
{
    int found = outside_SDL_PollEvent(event);
    read_keyboard();
    return found;
}

void outside_SDL_PumpEvents(void);
void SDL_PumpEvents(void)
{
    outside_SDL_PumpEvents();
    read_keyboard();
}

/* --- the window's picture for port/psycross/software.cpp, which draws into SDL's struct --- */
SDL_Surface *SDL_GetWindowSurface(SDL_Window *window)
{
    static SDL_PixelFormat format = {.format = SDL_PIXELFORMAT_RGB888};
    static SDL_Surface picture = {.format = &format};
    int w, h;

    SDL_GetWindowSize(window, &w, &h);
    if (w != picture.w || h != picture.h)
    {
        free(picture.pixels);
        picture.pixels = malloc((size_t)w * h * 4);
        picture.w = w;
        picture.h = h;
        picture.pitch = w * 4;
    }
    return picture.pixels ? &picture : NULL;
}

int SDL_LockSurface(SDL_Surface *surface) { (void)surface; return 0; }
void SDL_UnlockSurface(SDL_Surface *surface) { (void)surface; }

int SDL_UpdateWindowSurface(SDL_Window *window)
{
    SDL_Surface *picture = SDL_GetWindowSurface(window);
    return picture ? host_show_picture(window, picture->pixels, picture->w, picture->h) : -1;
}

/* --- sound: SDL's audio thread has no stack here, so a thread of the game fills the samples --- */
static int audio_main(void *arg)
{
    SDL_AudioSpec *spec = arg;
    Uint8 *samples = NULL;
    int size, room = 0;

    while ((size = host_audio_wait()) > 0)
    {
        if (size > room)
        {
            samples = realloc(samples, room = size);
        }
        spec->callback(spec->userdata, samples, size);
        host_audio_done(samples);
    }
    free(samples);
    free(spec);
    return 0;
}

SDL_AudioDeviceID SDL_OpenAudioDevice(const char *name, int capture, const SDL_AudioSpec *want, SDL_AudioSpec *have,
    int changes)
{
    SDL_AudioDeviceID device;

    (void)name, (void)capture, (void)changes;
    *have = *want;
    device = host_audio_open(want, have, want->callback != NULL);
    if (device && want->callback)
    {
        SDL_AudioSpec *spec = malloc(sizeof(*spec));

        *spec = *have;
        CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)audio_main, spec, 0, NULL);
    }
    return device;
}

void SDL_CloseAudioDevice(SDL_AudioDeviceID device) { host_audio_close((int)device); }
