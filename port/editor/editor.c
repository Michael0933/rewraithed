/*
 * rewraithed-editor.exe: starts Rewraithed Editor, the level editor, from
 * next to the game. The editor is Blender (an unchanged portable build, in
 * editor/blender), started with the "rewraithed" application template,
 * which turns the Rewraithed add-on on and opens its tab
 * (editor/blender/app_template, built by tools/make_editor.ps1). Blender's
 * settings stay in editor/blender/portable, apart from any Blender the
 * player has installed.
 */
#include <windows.h>
#include <wchar.h>

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    wchar_t dir[MAX_PATH];
    wchar_t blender[MAX_PATH];
    wchar_t folder[MAX_PATH];
    wchar_t line[MAX_PATH + 64];
    wchar_t *slash;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;

    (void)inst;
    (void)prev;
    (void)cmd;
    (void)show;

    GetModuleFileNameW(NULL, dir, MAX_PATH);
    slash = wcsrchr(dir, L'\\');

    if (slash != NULL)
    {
        *slash = L'\0';
    }

    _snwprintf(folder, MAX_PATH, L"%s\\editor\\blender", dir);
    folder[MAX_PATH - 1] = L'\0';
    _snwprintf(blender, MAX_PATH, L"%s\\blender.exe", folder);
    blender[MAX_PATH - 1] = L'\0';

    if (GetFileAttributesW(blender) == INVALID_FILE_ATTRIBUTES)
    {
        MessageBoxW(NULL, L"Rewraithed Editor isn't installed: there is no editor\\blender\\blender.exe next to "
            L"rewraithed-editor.exe.\n\nUnzip the editor's download into the game's folder, so that its editor "
            L"folder sits next to rewraithed.exe.", L"Rewraithed Editor", MB_ICONWARNING);
        return 1;
    }

    _snwprintf(line, MAX_PATH + 64, L"\"%s\" --app-template rewraithed", blender);
    line[MAX_PATH + 63] = L'\0';

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);

    if (!CreateProcessW(blender, line, NULL, NULL, FALSE, 0, NULL, folder, &si, &pi))
    {
        MessageBoxW(NULL, L"Rewraithed Editor couldn't be started (editor\\blender\\blender.exe).",
            L"Rewraithed Editor", MB_ICONERROR);
        return 1;
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    return 0;
}
