/* Start of the game on Android. SDL's activity calls SDL_main in a thread of its own.
 * MainActivity.java gives the folder of the settings, saves and disc: APPIMAGE, as in the AppImage
 * (GetModuleFileNameA, port/linux/src/win32.c). */
#include <SDL.h>
#include <SDL_main.h>

#include <android/log.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <pthread.h>
#include <string>
#include <unistd.h>

int host_main(int argc, char **argv);

/* The output goes to logcat, until the game sends it to rewraithed.log. */
static void *read_output(void *arg)
{
    FILE *lines = fdopen((int)(intptr_t)arg, "r");
    char line[1024];

    while (lines != nullptr && fgets(line, sizeof(line), lines) != nullptr)
    {
        line[strcspn(line, "\n")] = 0;
        __android_log_write(ANDROID_LOG_INFO, "rewraithed", line);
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

extern "C" int main(int argc, char **argv)
{
    const char *image = getenv("APPIMAGE");

    output_to_logcat();
    if (image != nullptr)
    {
        std::string folder(image);

        folder.erase(folder.rfind('/'));
        if (chdir(folder.c_str()) != 0)
        {
            fprintf(stderr, "[rewraithed] cannot open %s\n", folder.c_str());
        }
    }
    host_main(argc, argv);
    /* Android keeps the process, and the game cannot start twice in one. */
    fflush(nullptr);
    _exit(0);
}
