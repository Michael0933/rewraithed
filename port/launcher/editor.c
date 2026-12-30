/*
 * Rewraithed Editor, the level editor: the official Blender with our two add-ons.
 * The add-ons are in the launcher (cmake/EditorPlugin.cmake). The first press of the
 * button downloads Blender from blender.org. All of it is in the folder "editor"
 * beside the game:
 *   blender-<version>   Blender, never changed
 *   scripts             the add-ons, written again at each start
 *   user                Blender's settings, apart from those of another Blender
 *
 * The size and the SHA-256 of Blender are below. The download comes in pieces that go
 * to disk, so it can go on later. The new Blender has to start one time before it gets
 * its folder's name. Only then does an older version go.
 * launcher.c calls the first four functions of editor.h.
 */
#include "editor.h"

#include <stdlib.h>
#include <string.h>

#include "game_folders.h"
#include "proto_areas.h"

#define SITE        "https://download.blender.org/release/Blender5.3/"
#define PIECE       (16u << 20)
#define ROOM        2000000000u     /* bytes for the download and the unpacked files */
#define TITLE       L"Rewraithed Editor"

/* The only place that names Blender's version: also change SITE for another series. */
#define VERSION     "5.3.1"

#if defined(_WIN32)
EditorBlender editor_blender = { VERSION, "blender-" VERSION "-windows-x64.zip", 425321584,
    "7545c1e6e505297e8ba63d2cd6939daeba6c90c91946a8f6b7ef741e334b8005" };
#define PROGRAM     "blender.exe"
#elif defined(__APPLE__)
EditorBlender editor_blender = { VERSION, "blender-" VERSION "-macos-arm64.dmg", 359925342,
    "06033f8b57a87dc29cd93ad0046cb9b8aabfdcc7f03414bf31d652670da7288f" };
#define PROGRAM     "Blender.app\\Contents\\MacOS\\Blender"
#else
EditorBlender editor_blender = { VERSION, "blender-" VERSION "-linux-x64.tar.xz", 405880728,
    "32949925325bb85ee4273ea4c05841aa7abad81c5549c1543409f6824bc182fe" };
#define PROGRAM     "blender"
#endif

/* --- files ------------------------------------------------------------------ */

/* "<game folder>\editor\<name>", or "" if that is too long. A cut path would name another folder. */
static const char *in_editor(const char *name, char out[MAX_PATH])
{
    char folder[MAX_PATH];

    game_folder_own(folder, sizeof(folder));

    if (snprintf(out, MAX_PATH, "%s\\editor\\%s", folder, name) >= MAX_PATH)
    {
        out[0] = '\0';
    }

    return out;
}

/* "<game folder>\editor\blender-<version>" */
static const char *blender_folder(char out[MAX_PATH])
{
    char name[64];

    snprintf(name, sizeof(name), "blender-%s", editor_blender.version);

    return in_editor(name, out);
}

/* the program in a folder of Blender's files */
static void in_blender(const char *folder, char out[MAX_PATH])
{
    snprintf(out, MAX_PATH, "%s\\" PROGRAM, folder);
}

static void remove_tree(const char *dir)
{
    wchar_t wide[MAX_PATH] = L"";

    MultiByteToWideChar(CP_ACP, 0, dir, -1, wide, MAX_PATH);

    if (wide[0] != L'\0')
    {
        update_remove_tree(wide);
    }
}

/* the bytes of a file, 0 for none */
static DWORD size_of(const char *path)
{
    WIN32_FILE_ATTRIBUTE_DATA data;

    return GetFileAttributesExA(path, GetFileExInfoStandard, &data) ? data.nFileSizeLow : 0;
}

/* mode: "wb" for a new file, "ab" to add to one */
static int write_file(const char *path, const char *mode, const void *data, DWORD size)
{
    FILE *f = fopen(path, mode);
    int ok = (f != NULL) && (fwrite(data, 1, size, f) == size);

    return (f != NULL) && (fclose(f) == 0) && ok;
}

/* The tar.exe of Windows 10 and later also reads zips. top: 1 to leave out the folder that has all the files. */
static int unpack(const char *archive, const char *folder, int top)
{
    char command[3 * MAX_PATH];
    char system[MAX_PATH];

    GetSystemDirectoryA(system, sizeof(system));
    snprintf(command, sizeof(command), "\"%s\\tar.exe\" -xf \"%s\" --strip-components=%d -C \"%s\"", system, archive, top, folder);

    return run_and_wait(command);
}

static int unpack_blender(const char *archive, const char *folder)
{
#ifdef __APPLE__
    char command[3 * MAX_PATH];
    char image[MAX_PATH];
    int ok;

    in_editor("image", image);
    CreateDirectoryA(image, NULL);
    snprintf(command, sizeof(command), "hdiutil attach -nobrowse -readonly -mountpoint \"%s\" \"%s\"", image, archive);

    if (!run_and_wait(command))
    {
        return 0;
    }

    snprintf(command, sizeof(command), "ditto \"%s\\Blender.app\" \"%s\\Blender.app\"", image, folder);
    ok = run_and_wait(command);
    snprintf(command, sizeof(command), "hdiutil detach -force \"%s\"", image);
    run_and_wait(command);
    RemoveDirectoryA(image);

    return ok;
#else
    return unpack(archive, folder, 1);
#endif
}

/* --- the install ------------------------------------------------------------ */

/* What is not on disk yet, piece by piece. A 32-bit launcher has no memory for the whole file. */
static const wchar_t *download(UpdateTask *task, const char *path)
{
    while ((task->before = size_of(path)) < editor_blender.size)
    {
        DWORD last = task->before + PIECE;
        wchar_t range[64];
        char url[256];

        if (last > editor_blender.size)
        {
            last = editor_blender.size;
        }

        task->got = task->before;
        task->limit = last;
        swprintf(range, 64, L"Range: bytes=%lu-%lu", (unsigned long)task->before, (unsigned long)(last - 1));
        snprintf(url, sizeof(url), SITE "%s", editor_blender.file);

        if (!update_get(url, range, task) || (task->got != last))
        {
            return L"Could not download Blender. The next try goes on from here.";
        }

        if (!write_file(path, "ab", task->data, last - task->before))
        {
            return L"Could not write to the folder \"editor\" beside the game. Is the disk full?";
        }
    }

    task->got = editor_blender.size;

    return NULL;
}

static int is_blender(const char *path)
{
    char sha256[65] = "";
    FILE *f = fopen(path, "rb");

    if (f != NULL)
    {
        update_sha256_file(f, sha256);
        fclose(f);
    }

    return (size_of(path) == editor_blender.size) && (strcmp(sha256, editor_blender.sha256) == 0);
}

/* the downloaded files, and other versions of Blender */
static void remove_old(void)
{
    char path[MAX_PATH];
    char keep[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE h = FindFirstFileA(in_editor("blender-*", path), &found);

    if (h == INVALID_HANDLE_VALUE)
    {
        return;
    }

    blender_folder(keep);

    do
    {
        in_editor(found.cFileName, path);

        if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        {
            DeleteFileA(path);
        }
        else if (strcmp(path, keep) != 0)
        {
            remove_tree(path);
        }
    } while (FindNextFileA(h, &found));

    FindClose(h);
}

static const wchar_t *install(UpdateTask *task)
{
    char archive[MAX_PATH];
    char fresh[MAX_PATH];
    char folder[MAX_PATH];
    char program[MAX_PATH];
    char command[MAX_PATH + 32];
    const wchar_t *error;
    int tries;

    in_editor("", folder);
    CreateDirectoryA(folder, NULL);
    in_editor(editor_blender.file, archive);
    in_editor("new", fresh);
    error = download(task, archive);

    if (error != NULL)
    {
        return error;
    }

    if (!task->stop)
    {
        PostMessageW(task->hwnd, WM_APP_UPDATE, 0, 0);
    }

    if (!is_blender(archive))
    {
        DeleteFileA(archive);
        return L"The download was damaged, so it was deleted. Try again.";
    }

    remove_tree(fresh);
    CreateDirectoryA(fresh, NULL);

    in_blender(fresh, program);
    snprintf(command, sizeof(command), "\"%s\" --version", program);

    if (!unpack_blender(archive, fresh))
    {
        error = L"Blender could not be unpacked. Is the disk full?";
    }
    else if (!run_and_wait(command))
    {
        error = L"Blender does not start on this system.";
    }

    if (error != NULL)
    {
        remove_tree(fresh);
        return error;
    }

    remove_tree(blender_folder(folder));

    /* a virus scanner can still read the new files */
    for (tries = 0; !MoveFileExA(fresh, folder, 0); tries++)
    {
        if (tries == 20)
        {
            return L"Another program uses Blender's new files. Try again.";
        }

        Sleep(250);
    }

    remove_old();

    return NULL;
}

UpdateTask *editor_install(HWND window)
{
    return update_run(window, install, NULL);
}

/* --- the start -------------------------------------------------------------- */

static void give(const char *name, const char *folder)
{
#ifdef _WIN32
    SetEnvironmentVariableA(name, folder);
#else
    char path[MAX_PATH];

    if (port_host_path(folder, path))
    {
        setenv(name, path, 1);
    }
#endif
}

int editor_command(char *out, size_t size)
{
    char path[MAX_PATH];
    char scripts[MAX_PATH];
    char program[MAX_PATH];
    DWORD length;
    const void *plugin = editor_plugin(&length);
    int ok;

    in_editor("scripts.zip", path);
    remove_tree(in_editor("scripts", scripts));
    CreateDirectoryA(scripts, NULL);
    ok = write_file(path, "wb", plugin, length) && unpack(path, scripts, 0);
    DeleteFileA(path);

    give("BLENDER_SYSTEM_SCRIPTS", scripts);
    give("BLENDER_USER_RESOURCES", in_editor("user", path));
    CreateDirectoryA(path, NULL);
    game_folder_own(path, sizeof(path));
    give("REWRAITHED_GAME", path);
#ifdef __APPLE__
    /* the games are in the app, whose folder is from port/macos/src/app.c */
    if (getenv("APPDIR") != NULL)
    {
        snprintf(path, sizeof(path), "%s/Contents/MacOS", getenv("APPDIR"));
        give("REWRAITHED_PROGRAMS", path);
    }
#endif
    in_blender(blender_folder(path), program);
    snprintf(out, size, "\"%s\" --app-template rewraithed", program);

    return ok;
}

static void open_editor(HWND window)
{
    char command[MAX_PATH + 64];
    char folder[MAX_PATH];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    game_folder_own(folder, sizeof(folder));

    /* without the flag, Windows shows a console for a moment */
    if (!editor_command(command, sizeof(command)) ||
        !CreateProcessA(NULL, command, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, folder, &si, &pi))
    {
        MessageBoxW(window, L"The editor could not be started. The launcher must be able to write to the folder \"editor\" "
            L"beside the game.", TITLE, MB_ICONERROR);
        return;
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}

/* --- the button ------------------------------------------------------------- */

static struct
{
    HWND window, button;
    UpdateTask *task;               /* the install that runs */
    int besideGame;
} ed;

static unsigned megabytes(DWORD bytes)
{
    return bytes / 1000000;
}

static void show(void)
{
    const wchar_t *text = L"Open Rewraithed Editor";
    wchar_t progress[64];
    int enabled = 1;

    if (ed.task != NULL)
    {
        DWORD got = ed.task->got;

        enabled = !ed.task->cancel && (got != editor_blender.size);
        swprintf(progress, 64, L"Cancel (%u / %u MB)", megabytes(got), megabytes(editor_blender.size));
        text = enabled ? progress : ed.task->cancel ? L"Stopping..." : L"Installing...";
    }

    SetWindowTextW(ed.button, text);
    EnableWindow(ed.button, enabled);
}

/* 1 if the player wants the download and the disk has room for it */
static int ask(void)
{
    ULARGE_INTEGER available;
    char path[MAX_PATH];
    wchar_t text[400];

    game_folder_own(path, sizeof(path));

    if (GetDiskFreeSpaceExA(path, &available, NULL, NULL) &&
        (available.QuadPart + size_of(in_editor(editor_blender.file, path)) < ROOM))
    {
        MessageBoxW(ed.window, L"Rewraithed Editor needs 2 GB of free space on the drive of the game.", TITLE, MB_ICONWARNING);
        return 0;
    }

    swprintf(text, 400, L"Rewraithed Editor runs on Blender %hs, which is free software (GNU GPL).\n\n"
        L"Download it from blender.org now? It is %u MB, and needs 2 GB of free space. It goes into the folder \"editor\" "
        L"beside the game. You can play meanwhile.", editor_blender.version, megabytes(editor_blender.size));

    return MessageBoxW(ed.window, text, TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES;
}

void editor_button(HWND window, HWND button)
{
    char folder[MAX_PATH];
    char program[MAX_PATH];

    ed.window = window;
    ed.button = button;
    in_blender(blender_folder(folder), program);

    if (ed.task != NULL)
    {
        ed.task->cancel = 1;
    }
    else if (GetFileAttributesA(program) != INVALID_FILE_ATTRIBUTES)
    {
        open_editor(window);
    }
    else if (ask())
    {
        ed.besideGame = 0;
        ed.task = editor_install(window);
    }

    show();
}

void editor_news(void)
{
    UpdateTask *task = ed.task;
    const wchar_t *error;

    if (task == NULL)
    {
        return;
    }

    if (!task->done)
    {
        show();
        return;
    }

    ed.task = NULL;
    error = task->cancel ? NULL : task->error;
    show();

    if (error != NULL)
    {
        /* Windows enables the owner of a message again at its end. Another open window needs it disabled. */
        MessageBoxW(IsWindowEnabled(ed.window) ? ed.window : NULL, error, TITLE, MB_ICONERROR);
    }
    else if (!task->cancel && !ed.besideGame)
    {
        open_editor(ed.window);
    }

    update_let_go(task);
}

int editor_beside_game(void)
{
    ed.besideGame = 1;

    return ed.task != NULL;
}

void editor_close(void)
{
    update_let_go(ed.task);
    ed.task = NULL;
}

/* --- Windows ---------------------------------------------------------------- */

#ifdef _WIN32

const void *editor_plugin(DWORD *size)
{
    HRSRC found = FindResourceW(NULL, MAKEINTRESOURCEW(2), MAKEINTRESOURCEW(10));      /* RT_RCDATA, in port/res/launcher.rc */

    *size = SizeofResource(NULL, found);

    return LockResource(LoadResource(NULL, found));
}

#endif
