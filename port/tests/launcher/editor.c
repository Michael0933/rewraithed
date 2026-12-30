/* Installs the real Blender as the launcher's button does (port/launcher/editor.c), and starts the editor in it
 * without a window: "test_editor check_editor.py". It downloads about 400 MB into the folder "editor" beside this
 * program, so ctest does not run it. test_launcher tests the button and the refusals with a made-up Blender. */
#include "editor.h"

#include <string.h>

#include "proto_areas.h"

int main(int argc, char **argv)
{
    char command[3 * MAX_PATH];
    UpdateTask *task = editor_install(NULL);
    DWORD shown = 0;

    if ((argc != 2) || (task == NULL))
    {
        fprintf(stderr, "usage: test_editor <check_editor.py>\n");
        return 2;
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

    if (!editor_command(command, sizeof(command)))
    {
        fprintf(stderr, "FAIL: the add-ons are not unpacked\n");
        return 1;
    }

    snprintf(command + strlen(command), sizeof(command) - strlen(command), " -b --python-exit-code 1 -P \"%s\"", argv[1]);

    if (!run_and_wait(command))
    {
        fprintf(stderr, "FAIL: the editor does not start\n");
        return 1;
    }

    printf("editor: ok\n");
    return 0;
}
