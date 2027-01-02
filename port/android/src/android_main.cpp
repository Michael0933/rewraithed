/* Start of the game on Android. SDL's activity calls SDL_main in a thread of its own.
 * MainActivity.java gives the folder of the settings, saves and disc: APPIMAGE, as in the AppImage
 * (GetModuleFileNameA, port/linux/src/win32.c). */
#include "panel_state.h"
#include <SDL.h>
#include <SDL_main.h>

#include <android/log.h>
#include <jni.h>

#include <dlfcn.h>
#include <unwind.h>

#include <atomic>
#include <algorithm>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <pthread.h>
#include <string>
#include <unistd.h>
#include <vector>

int host_main(int argc, char **argv);

static std::string folder;     /* of the settings */

#ifdef PORT_ANDROID_PANEL
// The Thor reports its built-in pad as "Odin Controller". SDL sorts its
// six Android axes as X, Y, Z, RZ, BRAKE, GAS. Some controller mappings
// omit the right stick. Read Z/RZ from the same pad if SDL reports zero.
Sint16 android_controller_axis(SDL_GameController *pad, SDL_GameControllerAxis axis)
{
    Sint16 value = SDL_GameControllerGetAxis(pad, axis);
    if (value || (axis != SDL_CONTROLLER_AXIS_RIGHTX && axis != SDL_CONTROLLER_AXIS_RIGHTY))
        return value;

    SDL_Joystick *stick = SDL_GameControllerGetJoystick(pad);
    if (stick && SDL_JoystickNumAxes(stick) == 6) {
        const char *name = SDL_JoystickName(stick);
        if (name && std::strcmp(name, "Odin Controller") == 0)
            return SDL_JoystickGetAxis(stick, axis == SDL_CONTROLLER_AXIS_RIGHTX ? 2 : 3);
    }
    return value;
}

static std::atomic<jlong> frames{0};

static std::mutex playerLock;
static jint playerStatus[PANEL_WORDS];
static std::string location;
static std::atomic<int> glyphRequest{0};
static std::atomic<int> warpRequest{0};
#else
// Low bits hold the current touches. Latch new presses in the upper half
// until a pad poll so even a brief tap reaches a game running at 30 FPS.
static std::atomic<unsigned> touches{0};

extern "C" JNIEXPORT void JNICALL
Java_org_rewraithed_TouchPad_setActions(JNIEnv *, jclass, jint mask)
{
    if (mask < 0) {
        touches.store(0);
        return;
    }
    unsigned old = touches.load();
    unsigned held = static_cast<unsigned>(mask) & 0x3fff;
    while (!touches.compare_exchange_weak(old, (old & 0xffff0000u) | held | ((held & ~old) << 16))) {}
}

int host_touch_actions()
{
    unsigned state = touches.fetch_and(0xffff);
    return (state | (state >> 16)) & 0x3fff;
}
#endif

int host_controller_binding(int action)
{
    const char *button = getenv(("REWRAITHED_BIND_" + std::to_string(action)).c_str());
    return button ? std::atoi(button) : -1;
}

int host_control_options()
{
    const char *options = getenv("REWRAITHED_CONTROLS");
    int value = options ? std::atoi(options) : 0;
    std::printf("[rewraithed] controller options %d\n", value);
    return value;
}

#ifdef PORT_ANDROID_PANEL
/* The PSX HUD is built on the game thread. Copy only its finished primitives
 * and decoded icons, never references into the game or its drawing pool. */
static jint spiral[64 * 17];
static jint icons[9 * 48 * 48];
// Retail gate rooms share under3's 512x256 CRM. These are the four
// terrain UV origins in display order, with the PSX palette for each.
// Negative U encodes a horizontally mirrored tile.
struct GateTile { int u, v, clut; };
static const GateTile gateTiles[14][4] = {
    {}, // Underworld uses the bundled drawable in Atlas.
    {{512,64,13093},{512,0,13157},{448,192,12965},{448,128,13029}},
    {{1600,0,14843},{1600,64,14779},{1280,0,14843},{1344,128,14907}},
    {{640,0,13114},{640,64,13477},{576,128,12709},{576,192,13157}},
    {{512,128,13285},{-512,128,13285},{512,192,13221},{-512,192,13221}},
    {{256,0,13114},{192,64,13050},{192,128,12986},{192,192,12922}},
    {{128,128,12794},{-128,128,12794},{128,192,12730},{-128,192,12730}},
    {{768,0,13114},{768,64,13797},{704,128,13733},{704,192,13669}},
    {{576,0,13413},{-576,0,13413},{576,64,13349},{-576,64,13349}},
    {{640,128,13605},{640,192,13541},{704,0,13114},{704,64,13477}},
    {{448,0,12901},{-448,0,12901},{448,64,12837},{-448,64,12837}},
    {{1152,0,13114},{1152,64,12645},{1152,128,12709},{1152,192,12773}},
    {{320,67,12581},{-320,67,12581},{320,131,12517},{-320,131,12517}},
    {{320,0,4261},{256,64,4197},{256,128,4133},{256,192,13178}}
};
static jint emblems[16 * 128 * 128];

static jint gateColor(int rgb)
{
    auto channel = [](int c) { return std::min(255, (c & 31) * 12); };
    return (rgb & 32767) ?
        0xff000000u | (channel(rgb) << 16) | (channel(rgb >> 5) << 8) | channel(rgb >> 10) : 0;
}

void host_gate_emblem(int gate, const unsigned short *bottom, const unsigned short *bottomPal,
                      const unsigned short *top, const unsigned short *topPal)
{
    if (gate < 14 || gate > 15) return;
    std::lock_guard<std::mutex> guard(playerLock);
    for (int y = 0; y < 128; ++y)
    for (int x = 0; x < 128; ++x) {
        int u = x < 64 ? x : 127 - x;
        int v = (y % 64) * 62 / 63;
        int word = (y < 64 ? top : bottom)[v * 16 + u / 4];
        int rgb = (y < 64 ? topPal : bottomPal)[(word >> (4 * (u % 4))) & 15];
        emblems[(gate * 128 + y) * 128 + x] = gateColor(rgb);
    }
}

static bool gatesReady;

void host_gate_atlas(const unsigned short *pixels)
{
    std::lock_guard<std::mutex> guard(playerLock);
    for (int gate = 1; gate < 14; ++gate)
    for (int y = 0; y < 128; ++y)
    for (int x = 0; x < 128; ++x)
    {
        const GateTile &tile = gateTiles[gate][(y / 64) * 2 + x / 64];
        int u = abs(tile.u) + (tile.u < 0 ? 63 - x % 64 : x % 64);
        int word = pixels[(tile.v + y % 64) * 512 + u / 4];
        int index = (word >> (4 * (u % 4))) & 15;
        int clut = (tile.clut >> 6) * 512 + (tile.clut & 63) * 16 - 512;
        int rgb = pixels[clut + index];
        // The game lights these reliefs against stone. Brighten for the small display.
        emblems[(gate * 128 + y) * 128 + x] = gateColor(rgb);
    }
    gatesReady = true;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_rewraithed_Atlas_readEmblems(JNIEnv *env, jclass, jintArray result)
{
    std::lock_guard<std::mutex> guard(playerLock);
    if (!gatesReady) return JNI_FALSE;
    env->SetIntArrayRegion(result, 0, 16 * 128 * 128, emblems);
    return JNI_TRUE;
}

static bool iconsReady;
static jint slice[96 * 96];
static bool sliceReady;

int host_panel_slice(const unsigned short *pixels)
{
    std::lock_guard<std::mutex> guard(playerLock);
    for (int i = 0; i < 96 * 96; ++i)
    {
        unsigned p = pixels[i];
        slice[i] = p ? 0xff000000u | ((p & 31) << 19) | ((p & 992) << 6) | ((p & 31744) >> 7) : 0;
    }
    sliceReady = true;
    return 1;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_rewraithed_SoulStatus_readSlice(JNIEnv *env, jclass, jintArray result)
{
    std::lock_guard<std::mutex> guard(playerLock);
    if (!sliceReady) return JNI_FALSE;
    env->SetIntArrayRegion(result, 0, 96 * 96, slice);
    return JNI_TRUE;
}

// Fail open if the display disconnects, switches to logs or stops updating.
static Uint64 lastSpiralRead;
int host_panel_spiral(const void *segments)
{
    std::lock_guard<std::mutex> guard(playerLock);
    memcpy(spiral, segments, sizeof(spiral));
    return lastSpiralRead && SDL_GetTicks64() - lastSpiralRead < 250;
}

extern "C" JNIEXPORT void JNICALL
Java_org_rewraithed_SoulStatus_readSpiral(JNIEnv *env, jclass, jintArray result)
{
    std::lock_guard<std::mutex> guard(playerLock);
    lastSpiralRead = SDL_GetTicks64();
    env->SetIntArrayRegion(result, 0, 64 * 17, spiral);
}

/* FX_SetupPolyGT4 maps UV2 to the top left, UV1 to the top right and UV0
 * to the bottom left. Resolve packed PSX texture pages and their palettes. */
int host_panel_icons(const unsigned short *vram, const void *textures, const void *colors)
{
    const auto *tint = static_cast<const unsigned char *>(colors);
    // FX_MakeMannaIcon uses texture 7 with a constant blue tint.
    static const unsigned char mana[] = {40,40,150,0, 40,40,150,0, 40,40,150,0, 40,40,150,0};
    // Spirit uses the same cell as mana, with FX_MakeGlyphIcon's green tint.
    static const unsigned char spirit[] = {47,133,45,0, 47,133,45,0, 23,233,63,0, 23,233,63,0};
    for (int i = 0; i < 9; ++i)
    {
        const auto *tex = static_cast<const unsigned char *>(textures) + 16 * std::min(i, 7);
        int clut = tex[2] | (tex[3] << 8), page = tex[6] | (tex[7] << 8);
        int depth = (page >> 7) & 3;
        if (depth == 3) return 0;
        int bits = 4 << depth, perWord = 16 / bits;
        int visible = 0;
        for (int y = 0; y < 48; ++y)
        {
            int v = tex[9] + ((tex[1] - tex[9]) * y) / 47;
            int row = ((page & 16) * 16 + v) * 1024;
            for (int x = 0; x < 48; ++x)
            {
                int u = tex[8] + ((tex[4] - tex[8]) * x) / 47;
                int word = vram[row + (((page & 15) * 64 + u / perWord) & 1023)];
                int index = (word >> ((u % perWord) * bits)) & ((1 << bits) - 1);
                int pixel = depth == 2 ? index :
                    vram[((clut >> 6) & 511) * 1024 + (((clut & 63) * 16 + index) & 1023)];
                int rgb = 0;
                for (int k = 0; k < 3; ++k)
                {
                    const auto *c = (i == 8 ? spirit : i == 7 ? mana : tint + i * 16) + k;
                    int light = ((c[0] * (47 - x) + c[4] * x) * (47 - y) +
                                 (c[8] * (47 - x) + c[12] * x) * y) / (47 * 47);
                    rgb = (rgb << 8) | std::min(255, ((pixel >> (5 * k)) & 31) * light / 16);
                }
                if (rgb) ++visible;
                icons[(i * 48 + y) * 48 + x] = rgb ? 0xff000000u | rgb : 0;
            }
        }
        if (!visible) return 0; // the texture upload may still be pending
    }
    std::lock_guard<std::mutex> guard(playerLock);
    iconsReady = true;
    return 1;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_rewraithed_GlyphWheel_readIcons(JNIEnv *env, jclass, jintArray result)
{
    std::lock_guard<std::mutex> guard(playerLock);
    if (!iconsReady) return JNI_FALSE;
    env->SetIntArrayRegion(result, 0, 9 * 48 * 48, icons);
    return JNI_TRUE;
}

// A single outstanding snapshot. No game pointers cross into the display thread.
static std::atomic<bool> mapRequest{false};
static std::mutex mapLock;
static std::vector<jint> mapWords;

int host_map_requested()
{
    return mapRequest.load(std::memory_order_relaxed) && mapRequest.exchange(false);
}

void host_map_geometry(const int *words, int count)
{
    std::lock_guard<std::mutex> guard(mapLock);
    mapWords.assign(words, words + count);
}

extern "C" JNIEXPORT jintArray JNICALL
Java_org_rewraithed_RoomMap_readGeometry(JNIEnv *env, jclass, jboolean request)
{
    std::lock_guard<std::mutex> guard(mapLock);
    if (request) {
        mapWords.clear();
        mapRequest.store(true);
    }
    if (mapWords.empty()) return nullptr;
    jintArray result = env->NewIntArray(mapWords.size());
    if (result) env->SetIntArrayRegion(result, 0, mapWords.size(), mapWords.data());
    mapWords.clear();
    return result;
}

void host_player_status(const int *state, const char *room, const char *region)
{
    std::lock_guard<std::mutex> guard(playerLock);
    if (state[9] != playerStatus[9] || location.empty())
        location = std::string(room, strnlen(room, 16)) + "\n" + region;
    memcpy(playerStatus, state, sizeof(playerStatus));
}

int host_warp_request()
{
    return warpRequest.exchange(0);
}

extern "C" JNIEXPORT void JNICALL
Java_org_rewraithed_ThorPanel_selectWarp(JNIEnv *, jclass, jint command)
{
    warpRequest.store(command);
}

int host_glyph_request()
{
    return glyphRequest.exchange(0);
}

extern "C" JNIEXPORT void JNICALL
Java_org_rewraithed_ThorPanel_selectGlyph(JNIEnv *, jclass, jint index)
{
    glyphRequest.store(index);
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_rewraithed_ThorPanel_readPlayer(JNIEnv *env, jclass, jintArray result)
{
    std::lock_guard<std::mutex> guard(playerLock);
    env->SetIntArrayRegion(result, 0, sizeof(playerStatus) / sizeof(*playerStatus), playerStatus);
    return env->NewStringUTF(location.c_str());
}

void android_swap_window(SDL_Window *window)
{
    SDL_GL_SwapWindow(window);
    frames.fetch_add(1, std::memory_order_relaxed);
}

extern "C" JNIEXPORT jlong JNICALL
Java_org_rewraithed_ThorPanel_frameCount(JNIEnv *, jclass)
{
    return frames.load(std::memory_order_relaxed);
}

#endif

/* The output goes to logcat and output.txt, until the game sends it to rewraithed.log. */
static void *read_output(void *arg)
{
    FILE *lines = fdopen((int)(intptr_t)arg, "r");
    FILE *copy = fopen((folder + "/output.txt").c_str(), "w");
    char line[1024];

    while (lines != nullptr && fgets(line, sizeof(line), lines) != nullptr)
    {
        line[strcspn(line, "\n")] = 0;
        __android_log_write(ANDROID_LOG_INFO, "rewraithed", line);
        if (copy != nullptr)
        {
            fprintf(copy, "%s\n", line);
            fflush(copy);
        }
    }
    return nullptr;
}

static void output_to_logcat(void)
{
    int ends[2];
    pthread_t thread;

    if (pipe(ends) == 0)
    {
        dup2(ends[1], STDOUT_FILENO);
        dup2(ends[1], STDERR_FILENO);
        close(ends[1]);
        setvbuf(stdout, nullptr, _IOLBF, 0);
        setvbuf(stderr, nullptr, _IONBF, 0);
        if (pthread_create(&thread, nullptr, read_output, (void *)(intptr_t)ends[0]) == 0)
        {
            pthread_detach(thread);
        }
    }
}

/* --- crash report: crash.txt, which StartActivity.java shows at the next start --- */
static struct sigaction before[NSIG];

static _Unwind_Reason_Code report_frame(struct _Unwind_Context *context, void *arg)
{
    FILE *out = (FILE *)arg;
    const uintptr_t pc = _Unwind_GetIP(context);
    Dl_info info = {};

    if (pc != 0)
    {
        dladdr((void *)pc, &info);
        fprintf(out, "  %s +0x%zx %s\n", info.dli_fname ? info.dli_fname : "?", (size_t)(pc - (uintptr_t)info.dli_fbase),
            info.dli_sname ? info.dli_sname : "");
    }
    return _URC_NO_REASON;
}

/* The process ends here in any case, so calls that are unsafe in a handler can only lose the report. */
static void report_crash(int number, siginfo_t *info, void *context)
{
    static std::atomic_flag reported = ATOMIC_FLAG_INIT;
    char line[1024];

    if (!reported.test_and_set())
    {
        usleep(200000);     /* read_output writes the last lines */
        FILE *out = fopen((folder + "/crash.txt").c_str(), "w");
        FILE *output = fopen((folder + "/output.txt").c_str(), "r");

        if (out != nullptr)
        {
            fprintf(out, "Rewraithed stopped: signal %d (%s), code %d, address %p\n", number, strsignal(number),
                info->si_code, info->si_addr);
            fflush(out);
            _Unwind_Backtrace(report_frame, out);
            fputs("\nOutput:\n", out);
            while (output != nullptr && fgets(line, sizeof(line), output) != nullptr)
            {
                fputs(line, out);
            }
            fclose(out);
        }
    }
    /* then Android's own report, in logcat */
    sigaction(number, &before[number], nullptr);
    if (info->si_code <= 0 || number == SIGABRT)
    {
        raise(number);
    }
    (void)context;
}

static void report_crashes(void)
{
    struct sigaction action = {};

    action.sa_sigaction = report_crash;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK;
    for (int number : {SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE, SIGSYS, SIGTRAP})
    {
        sigaction(number, &action, &before[number]);
    }
}

extern "C" int main(int argc, char **argv)
{
    const char *image = getenv("APPIMAGE");

    if (image != nullptr)
    {
        folder = image;
        folder.erase(folder.rfind('/'));
    }
    output_to_logcat();
    report_crashes();
    if (chdir(folder.c_str()) != 0)
    {
        fprintf(stderr, "[rewraithed] cannot open %s\n", folder.c_str());
    }
    fprintf(stderr, "[rewraithed] start in %s\n", folder.c_str());
    host_main(argc, argv);
    /* Android keeps the process, and the game cannot start twice in one. */
    fflush(nullptr);
    _exit(0);
}
