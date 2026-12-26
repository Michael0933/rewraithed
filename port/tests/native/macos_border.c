/* The border between the game and its host (port/macos): thread stacks and the arguments of the
 * host's functions. Also the results of x86 and the R3000 where WebAssembly stops. */
#include <io.h>
#include <windows.h>

#include <SDL.h>

#include "../common/check.h"

static volatile int go, counter, fills;
static SDL_mutex *lock;

static int SDLCALL count(void *arg)
{
    volatile char mine[60000];
    char value = (char)(intptr_t)arg;

    for (size_t i = 0; i < sizeof(mine); i++)
    {
        mine[i] = value;
    }
    while (!go)
    {
    }
    for (int i = 0; i < 20000; i++)
    {
        SDL_LockMutex(lock);
        counter++;
        SDL_UnlockMutex(lock);
    }
    for (size_t i = 0; i < sizeof(mine); i++)
    {
        if (mine[i] != value)
        {
            return -1;
        }
    }
    return value;
}

static void threads(void)
{
    SDL_Thread *thread[3];
    int result;

    scenario = "threads do not share a stack";
    lock = SDL_CreateMutex();
    for (int i = 0; i < 3; i++)
    {
        CHECK((thread[i] = SDL_CreateThread(count, "count", (void *)(intptr_t)(i + 1))) != NULL);
    }
    SDL_Delay(20);
    go = 1;
    for (int i = 0; i < 3; i++)
    {
        SDL_WaitThread(thread[i], &result);
        CHECK(result == i + 1);
    }
    CHECK(counter == 60000);
}

/* The compiler can compare the operands in place of a result that is not stored. */
#define IS(type, expression, value) do { volatile type result = expression; CHECK(result == (value)); } while (0)

static void numbers(void)
{
    volatile int zero = 0, five = 5, less = -5, lowest = INT32_MIN, minus = -1;
    volatile unsigned none = 0, seven = 7;
    volatile long long zero64 = 0, less64 = -5;
    volatile float large = 1e20f, below = -1.0f;
    volatile double large64 = -1e20;

    scenario = "a zero divisor gives the R3000's result";
    IS(int, five / zero, -1);
    IS(int, less / zero, 1);
    IS(int, five % zero, 5);
    IS(int, less % zero, -5);
    IS(int, lowest / minus, INT32_MIN);
    IS(int, lowest % minus, 0);
    IS(unsigned, seven / none, UINT32_MAX);
    IS(unsigned, seven % none, 7);
    IS(long long, less64 / zero64, 1);
    IS(long long, less64 % zero64, -5);

    scenario = "a float outside the range gives x86's result";
    IS(int, (int)large, INT32_MIN);
    IS(int, (int)large64, INT32_MIN);
    IS(unsigned, (unsigned)below, UINT32_MAX);
}

static int two(int a, int b) { return a * 10 + b; }

static void calls(void)
{
    int (*volatile function)() = (int (*)())two;

    scenario = "a call can give more arguments than the function has";
    CHECK(function(1, 2, 3, 4) == 12);
}

static void outside(void)
{
    char path[MAX_PATH], *name;
    wchar_t wide[8];
    const char *up, *down;
    WIN32_FIND_DATAA found;
    HANDLE search;
    SDL_mutex *other = SDL_CreateMutex();

    scenario = "a buffer, a text, a struct and an object of the outside";
    CHECK(GetModuleFileNameA(NULL, path, sizeof(path)) == strlen(path));
    CHECK((name = strrchr(path, '\\')) != NULL);
    up = SDL_GetScancodeName(SDL_SCANCODE_UP);
    down = SDL_GetScancodeName(SDL_SCANCODE_DOWN);
    CHECK(!strcmp(up, "Up") && !strcmp(down, "Down") && (up == SDL_GetScancodeName(SDL_SCANCODE_UP)));
    CHECK((search = FindFirstFileA(path, &found)) != INVALID_HANDLE_VALUE);
    CHECK(!strcmp(found.cFileName, name + 1) && (found.nFileSizeLow > 100000));
    CHECK(!FindNextFileA(search, &found) && FindClose(search));
    strcat(path, ".none");
    CHECK(FindFirstFileA(path, &found) == INVALID_HANDLE_VALUE);
    CHECK((MultiByteToWideChar(CP_UTF8, 0, "\xC3\xA9t", -1, wide, 8) == 3) && !wcscmp(wide, L"\u00E9t"));
    CHECK((other != lock) && (SDL_LockMutex(other) == 0) && (SDL_TryLockMutex(lock) == 0));
}

static void picture(void)
{
    SDL_Window *window;
    SDL_Surface *surface;

    scenario = "the game draws into the window's surface";
    CHECK(SDL_Init(SDL_INIT_VIDEO) == 0);
    CHECK((window = SDL_CreateWindow("border", 0, 0, 320, 240, 0)) != NULL);
    for (int w = 320; w <= 400; w += 80)
    {
        SDL_SetWindowSize(window, w, 240);
        CHECK((surface = SDL_GetWindowSurface(window)) != NULL);
        CHECK((surface->w == w) && (surface->h == 240) && (surface->format->format == SDL_PIXELFORMAT_RGB888));
        CHECK(SDL_LockSurface(surface) == 0);
        memset(surface->pixels, 0x55, (size_t)surface->pitch * 240);
        SDL_UnlockSurface(surface);
        CHECK(SDL_UpdateWindowSurface(window) == 0);
    }
    SDL_DestroyWindow(window);
}

static void SDLCALL fill(void *user, Uint8 *samples, int size)
{
    CHECK((user == &fills) && (size == 512 * 4));
    memset(samples, 0, (size_t)size);
    fills++;
}

static void sound(void)
{
    SDL_AudioSpec want = {.freq = 44100, .format = AUDIO_S16SYS, .channels = 2, .samples = 512,
        .callback = fill, .userdata = (void *)&fills}, have;
    SDL_AudioDeviceID device;

    scenario = "a thread of the game fills SDL's samples";
    CHECK(SDL_Init(SDL_INIT_AUDIO) == 0);
    CHECK((device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0)) != 0);
    CHECK((have.freq == 44100) && (have.size == 512 * 4) && (have.callback == fill));
    SDL_PauseAudioDevice(device, 0);
    for (int i = 0; (i < 200) && (fills < 5); i++)
    {
        SDL_Delay(10);
    }
    CHECK(fills >= 5);
    SDL_CloseAudioDevice(device);
}

/* Last, because the messages of a check go to the file too. */
static void log_file(void)
{
    char line[20] = "";
    FILE *file = fopen("macos_border.log", "w+");

    scenario = "the log has what the outside says";
    CHECK((file != NULL) && (dup2(fileno(file), 2) == 2));
    CHECK(system("echo outside >&2") == 0);
    rewind(file);
    CHECK((fgets(line, sizeof(line), file) != NULL) && !strcmp(line, "outside\n"));
    fclose(file);
    CHECK(remove("macos_border.log") == 0);
}

int main(void)
{
    threads();
    numbers();
    calls();
    outside();
    picture();
    sound();
    log_file();
    return 0;
}
