/* Start of the game on Android. SDL's activity calls SDL_main in a thread of its own.
 * MainActivity.java gives the folder of the settings, saves and disc: APPIMAGE, as in the AppImage
 * (GetModuleFileNameA, port/linux/src/win32.c). */
#include <SDL.h>
#include <SDL_main.h>

#include <android/log.h>
#include <jni.h>

#include <dlfcn.h>
#include <unwind.h>

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <pthread.h>
#include <string>
#include <unistd.h>

int host_main(int argc, char **argv);

static std::string folder;     /* of the settings */

static std::atomic<jlong> frames{0};

static std::mutex playerLock;
static jint playerStatus[20];
static std::string location;
static std::atomic<int> glyphRequest{0};

void host_player_status(const int *state, const char *room, const char *region)
{
    std::lock_guard<std::mutex> guard(playerLock);
    if (state[9] != playerStatus[9] || location.empty())
        location = std::string(room, strnlen(room, 16)) + "\n" + region;
    memcpy(playerStatus, state, sizeof(playerStatus));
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
    env->SetIntArrayRegion(result, 0, 20, playerStatus);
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
