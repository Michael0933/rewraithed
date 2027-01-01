/* Installs the real Blender as the launcher's button does (port/launcher/editor.c), then checks it as the player's own
 * Blender: the editor starts in it without a window. It downloads about 400 MB into the folder "editor" beside this
 * program, so ctest does not run it. test_launcher tests the button and the refusals with a made-up Blender. */
#include "editor.h"

#include <stdlib.h>
#include <string.h>

/* the version from the check, or its other exit code */
static int check_folder(const char *folder)
{
    UpdateTask *task = editor_check(NULL, folder);
    int code;

    if (task == NULL)
    {
        fprintf(stderr, "FAIL: the add-ons are not unpacked\n");
        return 0;
    }

    while (!task->done)
    {
        Sleep(100);
    }

    code = (int)task->got;
    update_let_go(task);
    printf("%s: %d\n", folder, code);

    return code;
}

int main(void)
{
    char folder[MAX_PATH];
    UpdateTask *task = editor_install(NULL);
    int version = (int)(atof(editor_blender.version) * 10.0 + 0.5);
    DWORD shown = 0;
    int ok;

    if (task == NULL)
    {
        fprintf(stderr, "FAIL: no thread\n");
        return 1;
    }

    while (!task->done)
    {
        if (task->got / 50000000 != shown)
        {
            shown = task->got / 50000000;
            printf("%u / %u MB\n", (unsigned)(task->got / 1000000), (unsigned)(editor_blender.size / 1000000));
            fflush(stdout);
        }

        Sleep(100);
    }

    if (task->error != NULL)
    {
        fprintf(stderr, "FAIL: %ls\n", task->error);
        return 1;
    }

    update_let_go(task);
    editor_folder(folder);
    ok = check_folder(folder) == version;
#ifdef __APPLE__
    /* the app itself */
    strcat(folder, "\\Blender.app");
    ok = (check_folder(folder) == version) && ok;
#endif

    if (!ok)
    {
        fprintf(stderr, "FAIL: the editor does not start\n");
        return 1;
    }

    printf("editor: ok\n");
    return 0;
}
