/*
 * Asking where the user's own game files are (find_folder.h).
 */
#define COBJMACROS
#include "find_folder.h"

#ifdef _WIN32
#include <shobjidl.h>
#else
#include <shlobj.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_folders.h"
#include "proto_disc.h"

static int has_file(const char *folder, const char *pattern)
{
    char query[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE h;

    snprintf(query, sizeof(query), "%s\\%s", folder, pattern);
    h = FindFirstFileA(query, &found);

    if (h == INVALID_HANDLE_VALUE)
    {
        return 0;
    }

    do
    {
        if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        {
            FindClose(h);
            return 1;
        }
    } while (FindNextFileA(h, &found));

    FindClose(h);
    return 0;
}

/* the same images port/src/native/disc_folder_win32.c takes */
int disc_image_in_folder(const char *folder)
{
    return has_file(folder, "*.cue") || has_file(folder, "*.bin") || has_file(folder, "*.img");
}

int retail_disc_found(void *message)
{
    char folder[FOLDER_PATH];
    char image[MAX_PATH];
    char problem[256];

    game_folder(FOLDER_DISC, folder, sizeof(folder));

    if (proto_disc_game_image(folder, GAME_RETAIL, image, sizeof(image), problem, sizeof(problem)))
    {
        return 1;
    }

    if ((message != NULL) && (image[0] != '\0'))
    {
        _snwprintf((wchar_t *)message, FOLDER_MESSAGE, L"The game needs the disc image of the US release of Soul Reaver. "
            L"This one is not it:\n%hs\n\n%hs", image, problem);
    }
    else if (message != NULL)
    {
        wcscpy((wchar_t *)message, L"The disc image of Soul Reaver (the US release: its .cue and .bin, or its .bin or "
            L".img alone) wasn't found.");
    }

    return 0;
}

int july14_disc_found(void *ctx)
{
    char folder[FOLDER_PATH];
    char image[MAX_PATH];

    (void)ctx;
    game_folder(FOLDER_JULY14, folder, sizeof(folder));
    return disc_image_in_folder(folder) || proto_disc_dated("1999-07-14", image, sizeof(image));
}

#ifdef _WIN32
/* the folder picker, starting in `start`; 1 and the folder in `out` if one was chosen */
static int pick(HWND owner, const wchar_t *title, const char *start, char *out, size_t size)
{
    IFileOpenDialog *dlg = NULL;
    IShellItem *item = NULL;
    HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    int ok = 0;

    if (SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog,
        (void **)&dlg)))
    {
        FILEOPENDIALOGOPTIONS options = 0;
        wchar_t wide[MAX_PATH];
        IShellItem *folder = NULL;

        IFileOpenDialog_GetOptions(dlg, &options);
        IFileOpenDialog_SetOptions(dlg, options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        IFileOpenDialog_SetTitle(dlg, title);

        /* the folder it was looked for in, or the nearest one that is there */
        if (MultiByteToWideChar(CP_ACP, 0, start, -1, wide, MAX_PATH) > 0)
        {
            wchar_t *slash;

            while ((GetFileAttributesW(wide) == INVALID_FILE_ATTRIBUTES) && ((slash = wcsrchr(wide, L'\\')) != NULL))
            {
                *slash = L'\0';
            }

            if (SUCCEEDED(SHCreateItemFromParsingName(wide, NULL, &IID_IShellItem, (void **)&folder)))
            {
                IFileOpenDialog_SetFolder(dlg, folder);
                IShellItem_Release(folder);
            }
        }

        if (SUCCEEDED(IFileOpenDialog_Show(dlg, owner)) && SUCCEEDED(IFileOpenDialog_GetResult(dlg, &item)))
        {
            wchar_t *path = NULL;

            if (SUCCEEDED(IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &path)))
            {
                ok = WideCharToMultiByte(CP_ACP, 0, path, -1, out, (int)size, NULL, NULL) > 0;
                CoTaskMemFree(path);
            }

            IShellItem_Release(item);
        }

        IFileOpenDialog_Release(dlg);
    }

    if (SUCCEEDED(init))
    {
        CoUninitialize();
    }

    return ok;
}

#else
/* the same on port/linux's Windows functions */
static int pick(HWND owner, const wchar_t *title, const char *start, char *out, size_t size)
{
    BROWSEINFOW info;
    PIDLIST_ABSOLUTE list;
    wchar_t path[MAX_PATH];

    (void)start;
    memset(&info, 0, sizeof(info));
    info.hwndOwner = owner;
    info.lpszTitle = title;
    info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    list = SHBrowseForFolderW(&info);

    if (list == NULL)
    {
        return 0;
    }

    SHGetPathFromIDListW(list, path);
    CoTaskMemFree(list);
    return WideCharToMultiByte(CP_ACP, 0, path, -1, out, (int)size, NULL, NULL) > 0;
}
#endif

/* the folder of a kind, kept in s and in rewraithed.ini ("" for the default) */
static void remember(PortSettings *s, int which, const char *folder)
{
    char ini[MAX_PATH];
    PortSettings *saved = (PortSettings *)malloc(sizeof(PortSettings));

    snprintf(s->folders[which], sizeof(s->folders[which]), "%s", folder);

    if (saved == NULL)
    {
        return;
    }

    /* only this key changes: the rest of the file stays as last saved */
    port_settings_defaults(saved);
    port_settings_path(ini, sizeof(ini));
    port_settings_load(saved, ini);
    snprintf(saved->folders[which], sizeof(saved->folders[which]), "%s", folder);
    port_settings_save(saved, ini);
    free(saved);
}

/* the folder is that of its kind now: 1 if it has the files */
static int try_folder(PortSettings *s, int which, const char *folder, FolderCheck found, void *ctx)
{
    char standard[FOLDER_PATH];

    /* the folder next to the game is the default: not written down */
    game_folder_default(which, standard, sizeof(standard));
    remember(s, which, (_stricmp(folder, standard) == 0) ? "" : folder);
    return found(ctx);
}

/* the folder in `chosen` with the default name: 1 if it is there */
static int folder_inside(int which, const char *chosen, char *out, size_t size)
{
    char standard[FOLDER_PATH];
    DWORD attributes;

    game_folder_default(which, standard, sizeof(standard));
    snprintf(out, size, "%s%s", chosen, strrchr(standard, '\\'));
    attributes = GetFileAttributesA(out);
    return (attributes != INVALID_FILE_ATTRIBUTES) && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

int find_folder(HWND owner, PortSettings *s, int which, const wchar_t *title, const wchar_t *what,
    FolderCheck found, void *ctx)
{
    char before[FOLDER_PATH];
    char looked[FOLDER_PATH];
    char chosen[FOLDER_PATH];
    char inside[FOLDER_PATH];
    int hasInside;
    wchar_t text[5000];     /* `what` can have a report of the prototypes */

    snprintf(before, sizeof(before), "%s", s->folders[which]);
    game_folder(which, looked, sizeof(looked));

    _snwprintf(text, 5000, L"%s\n\nIt was looked for in:\n%hs\n\nDo you want to find the folder that has it?",
        what, looked);
    text[4999] = L'\0';

    if (MessageBoxW(owner, text, title, MB_ICONQUESTION | MB_YESNO) != IDYES)
    {
        return 0;
    }

    for (;;)
    {
        if (!pick(owner, title, looked, chosen, sizeof(chosen)))
        {
            remember(s, which, before);
            return 0;
        }

        hasInside = folder_inside(which, chosen, inside, sizeof(inside));

        if (try_folder(s, which, hasInside ? inside : chosen, found, ctx))
        {
            return 1;
        }

        /* before the next try, which can rewrite `what` for the other folder */
        _snwprintf(text, 5000, L"%s\n\nIt isn't in that folder either:\n%hs\n\nDo you want to choose another folder?",
            what, chosen);
        text[4999] = L'\0';

        if (hasInside && try_folder(s, which, chosen, found, ctx))
        {
            return 1;
        }

        if (MessageBoxW(owner, text, title, MB_ICONWARNING | MB_YESNO) != IDYES)
        {
            remember(s, which, before);
            return 0;
        }

        snprintf(looked, sizeof(looked), "%s", chosen);
    }
}
