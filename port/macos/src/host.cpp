/* The host: the 64-bit program around the converted game (cmake/MacOS.cmake). It maps the game's
 * memory with the PSX addresses, starts the game, and gives it SDL, OpenGL and
 * port/linux/src/win32.c.
 *
 * Each import of the game has a wrapper (wrappers.inc, from convert.py). call() converts the
 * arguments by the host function's types. A type with another layout in the game does not compile. */
#include <SDL.h>
#include "PsyX/common/glad.h"

#include <windows.h>
#include <winhttp.h>

#include <condition_variable>
#include <mutex>
#include <string>
#include <type_traits>
#include <unordered_map>

#include <ctime>
#include <pthread.h>
#include <sys/mman.h>
#include <unistd.h>

#include "game.h"
#include "host.h"
#include "port/memory_map.h"
#include "wasi.h"

extern "C" {
extern char **environ;
void *port_mpeg2_open(int width, int height, char *error, size_t size);
int port_mpeg2_feed(void *decoder, const unsigned char *data, size_t size);
void port_mpeg2_drain(void *decoder);
int port_mpeg2_picture(void *decoder, unsigned char *rgb);
void port_mpeg2_close(void *decoder);
U32 GAME_malloc(wasmModuleInstance *instance, U32 size);
}

static wasmMemory memory;

[[noreturn]] static void stop(const char *what, const char *name)
{
    fprintf(stderr, "[rewraithed] %s%s\n", what, name);
    abort();
}

/* --- pointers: an address in the game's memory, or a number for a host object --- */
#define FIRST_HANDLE 0xF0000000u     /* above all memory of the game */
static void *handles[1 << 16];
static U32 handle_count;
static std::mutex &handle_lock = *new std::mutex;

static void *from_game(U32 value)
{
    if (value == 0 || value == UINT32_MAX)
    {
        return (void *)(intptr_t)(I32)value;     /* NULL and INVALID_HANDLE_VALUE */
    }
    return value >= FIRST_HANDLE ? handles[value - FIRST_HANDLE] : memory.data + value;
}

static U32 to_handle(const void *object)
{
    std::lock_guard<std::mutex> guard(handle_lock);
    U32 i = 0;

    if (object == nullptr || object == (void *)-1)
    {
        return (U32)(uintptr_t)object;
    }
    while (i < handle_count && handles[i] != object)
    {
        i++;
    }
    if (i == handle_count)
    {
        if (i == SDL_arraysize(handles))
        {
            stop("too many objects", "");
        }
        handles[handle_count++] = const_cast<void *>(object);
    }
    return FIRST_HANDLE + i;
}

/* one copy of each host string, in the game's memory */
static U32 to_text(wasmModuleInstance *instance, const char *text)
{
    static std::unordered_map<std::string, U32> &texts = *new std::unordered_map<std::string, U32>;
    static std::mutex &lock = *new std::mutex;
    std::lock_guard<std::mutex> guard(lock);

    if (text == nullptr)
    {
        return 0;
    }
    U32 &address = texts[text];
    if (address == 0)
    {
        address = GAME_malloc(instance, (U32)strlen(text) + 1);
        strcpy((char *)memory.data + address, text);
    }
    return address;
}

/* --- arguments and results --- */
template <class T, class = void> struct is_complete : std::false_type {};
template <class T> struct is_complete<T, std::void_t<decltype(sizeof(T))>> : std::true_type {};
template <class T, class... List> constexpr bool is_one_of = (std::is_same_v<T, List> || ...);

/* what a pointer may point to: equal on both sides, or never read by the game */
template <class T>
constexpr bool crosses = std::is_void_v<T> || !is_complete<T>::value ||
    (std::is_arithmetic_v<T> && !is_one_of<T, long, unsigned long>) ||
    is_one_of<T, SDL_Event, WIN32_FIND_DATAA, DEVMODEA, LARGE_INTEGER, SDL_RWops, SDL_Surface>;

template <class T> struct In
{
    template <class G> static T get(G value)
    {
        if constexpr (std::is_integral_v<G> && std::is_signed_v<T>)
        {
            return (T)(std::make_signed_t<G>)value;
        }
        else
        {
            return (T)value;
        }
    }
};

template <class T> struct In<T *>
{
    static T *get(U32 value)
    {
        static_assert(!std::is_function_v<T>, "a callback: write it in inside.c");
        if constexpr (std::is_pointer_v<T>)
        {
            value ? stop("a list of pointers crosses the border", "") : (void)0;
        }
        else
        {
            static_assert(crosses<std::remove_cv_t<T>>, "is this struct equal on both sides?");
        }
        return (T *)from_game(value);
    }
};

/* The driver's pointer at the end has another size. */
template <class T> struct DisplayMode
{
    SDL_DisplayMode mode = {};
    void *inside;

    static DisplayMode get(U32 value) { return DisplayMode(from_game(value)); }
    explicit DisplayMode(void *p) : inside(p) { memcpy(&mode, p, offsetof(SDL_DisplayMode, driverdata)); }
    ~DisplayMode() { memcpy(inside, &mode, offsetof(SDL_DisplayMode, driverdata)); }
    operator T *() { return &mode; }
};
template <> struct In<SDL_DisplayMode *> : DisplayMode<SDL_DisplayMode> {};
template <> struct In<const SDL_DisplayMode *> : DisplayMode<const SDL_DisplayMode> {};

template <class R> static auto to_game(wasmModuleInstance *instance, R result)
{
    if constexpr (!std::is_pointer_v<R>)
    {
        return result;
    }
    else if constexpr (sizeof(std::conditional_t<std::is_void_v<std::remove_pointer_t<R>> ||
        !is_complete<std::remove_pointer_t<R>>::value, int, std::remove_pointer_t<R>>) == 1)
    {
        return to_text(instance, (const char *)result);
    }
    else
    {
        return to_handle((const void *)result);
    }
}

template <class R, class... P, class... G> static auto call(wasmModuleInstance *instance, R (*function)(P...), G... given)
{
    if constexpr (std::is_void_v<R>)
    {
        function(In<P>::get(given)...);
    }
    else
    {
        return to_game(instance, function(In<P>::get(given)...));
    }
}

/* The last argument is a place in the bound buffer, not an address. */
static void vertex_attribute(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, U32 offset)
{
    glVertexAttribPointer(index, size, type, normalized, stride, (const void *)(uintptr_t)offset);
}
#undef glVertexAttribPointer
#define glVertexAttribPointer vertex_attribute

#include "wrappers.inc"

extern "C" U32 GAME_malloc(wasmModuleInstance *instance, U32 size)
{
    return GAME(Export6_malloc)((GAME(Instance) *)instance, size);
}

/* --- host.h --- */
void host_current_folder(char *out, int size)
{
    if (getcwd(out, (size_t)size) == nullptr)
    {
        stop("no current folder", "");
    }
}

int host_dup2(int from, int to)
{
    WasiFileDescriptor file;
    /* The host writes to 0, 1 and 2 too, with the same numbers. */
    return wasiFileDescriptorGet((U32)from, &file) ? dup2(file.fd, to) : -1;
}

void host_local_time(long long time, int *fields)
{
    time_t t = (time_t)time;
    struct tm local;

    localtime_r(&t, &local);
    memcpy(fields, &local, 9 * sizeof(int));
}

void host_keyboard(unsigned char *keys) { memcpy(keys, SDL_GetKeyboardState(nullptr), SDL_NUM_SCANCODES); }

void host_shader_source(unsigned shader, const char *text) { glShaderSource(shader, 1, &text, nullptr); }

int host_show_picture(SDL_Window *window, const void *pixels, int w, int h)
{
    SDL_Surface *surface;

    /* software.cpp asks for the window's own memory. SDL has only a texture here. */
    SDL_SetHintWithPriority(SDL_HINT_FRAMEBUFFER_ACCELERATION, "1", SDL_HINT_OVERRIDE);
    surface = SDL_GetWindowSurface(window);
    if (surface == nullptr || surface->w != w || surface->h != h || SDL_LockSurface(surface) != 0)
    {
        return -1;     /* during a change of size */
    }
    SDL_ConvertPixels(w, h, SDL_PIXELFORMAT_RGB888, pixels, w * 4, surface->format->format, surface->pixels, surface->pitch);
    SDL_UnlockSurface(surface);
    return SDL_UpdateWindowSurface(window);
}

void *host_spawn(char *line)
{
    STARTUPINFOA start = {};
    PROCESS_INFORMATION process = {};

    CreateProcessA(nullptr, line, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &process);
    return process.hProcess;
}

int host_crack_url(const wchar_t *url, wchar_t *host, int hostSize, wchar_t *path, int pathSize, int *port)
{
    URL_COMPONENTS parts = {};
    int good;

    parts.lpszHostName = host;
    parts.dwHostNameLength = (DWORD)hostSize;
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = (DWORD)pathSize;
    good = WinHttpCrackUrl(url, 0, 0, &parts);
    *port = parts.nPort;
    return good;
}

/* SDL's audio thread hands each request to the game's own thread (inside.c). */
struct Audio
{
    std::mutex lock;
    std::condition_variable change;
    Uint8 *stream = nullptr;
    int wanted = 0, device = 0;
    bool closed = false;
};
static Audio &audio = *new Audio;

static void SDLCALL fill_audio(void *, Uint8 *stream, int size)
{
    std::unique_lock<std::mutex> guard(audio.lock);

    audio.stream = stream;
    audio.wanted = size;
    audio.change.notify_all();
    audio.change.wait(guard, [] { return audio.wanted == 0; });
}

int host_audio_open(const void *want, void *have, int callback)
{
    SDL_AudioSpec asked = {}, got = {};
    SDL_AudioDeviceID device;

    memcpy(&asked, want, offsetof(SDL_AudioSpec, callback));
    asked.callback = callback ? fill_audio : nullptr;
    device = SDL_OpenAudioDevice(nullptr, 0, &asked, &got, 0);
    memcpy(have, &got, offsetof(SDL_AudioSpec, callback));
    if (callback)
    {
        audio.device = (int)device;
    }
    return (int)device;
}

void host_audio_close(int device)
{
    SDL_CloseAudioDevice((SDL_AudioDeviceID)device);     /* waits for the last samples */
    if (device == audio.device)
    {
        std::lock_guard<std::mutex> guard(audio.lock);
        audio.closed = true;
        audio.change.notify_all();
    }
}

int host_audio_wait(void)
{
    std::unique_lock<std::mutex> guard(audio.lock);

    audio.change.wait(guard, [] { return audio.wanted != 0 || audio.closed; });
    return audio.closed ? 0 : audio.wanted;
}

void host_audio_done(const void *samples)
{
    std::lock_guard<std::mutex> guard(audio.lock);

    memcpy(audio.stream, samples, (size_t)audio.wanted);
    audio.wanted = 0;
    audio.change.notify_all();
}

/* --- start --- */

/* pthread_create for w2c2's threads (cmake/MacOS.cmake), with Linux's 8 MB of stack. The default on
 * macOS is 512 KB. */
extern "C" int host_thread_create(pthread_t *thread, const pthread_attr_t *, void *(*run)(void *), void *arg)
{
    pthread_attr_t attributes;

    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, 8 << 20);
    return pthread_create(thread, &attributes, run, arg);
}

extern "C" void trap(Trap reason) { stop("the game stopped: ", trapDescription(reason)); }
extern "C" wasmMemory *wasiMemory(wasmModuleInstance *) { return &memory; }
static void *import_memory(WasmName, WasmName) { return &memory; }

static void map(U32 address, size_t size)
{
    if (mprotect(memory.data + address, size, PROT_READ | PROT_WRITE) != 0)
    {
        stop("cannot map the game's memory", "");
    }
}

int main(int argc, char **argv)
{
    static GAME(Instance) game;
    const size_t page = 0x4000;     /* The first page stays closed for NULL. */

    memory.data = (U8 *)mmap(nullptr, (size_t)5 << 30, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (memory.data == MAP_FAILED)
    {
        stop("no room for the game's memory", "");
    }
    map(page, PORT_PSX_SCRATCHPAD);     /* up to the end of the scratchpad */
    map(PORT_PSX_RAM, PORT_PSX_RAM_SIZE + PORT_EXTRA_RAM_SIZE);
    /* The heap ends at the scratchpad and does not grow. */
    memory.size = PORT_PSX_SCRATCHPAD;
    memory.pages = memory.maxPages = PORT_PSX_SCRATCHPAD / WASM_PAGE_SIZE;
    memory.shared = true;
    if (!WASM_MUTEX_INIT(&memory.mutex) || !wasiInit(argc, argv, environ) ||
        !wasiPreopenDirectory("/", "/", nullptr))
    {
        stop("cannot start", "");
    }
    GAME(Instantiate)(&game, import_memory);
    GAME(Export6_X5Fstart)(&game);
    return 0;
}
