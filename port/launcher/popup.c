/*
 * Windows that keep the launcher disabled while they are open (popup.h).
 */
#include <string.h>

#include "popup.h"

HWND popup_open(HWND owner, const wchar_t *cls, WNDPROC proc, const wchar_t *title, int w, int h, int dpi)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc;
    RECT r;
    RECT o;

    if (!GetClassInfoW(inst, cls, &wc))
    {
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = proc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = cls;
        RegisterClassW(&wc);
    }

    r.left = 0;
    r.top = 0;
    r.right = MulDiv(w, dpi, 96);
    r.bottom = MulDiv(h, dpi, 96);
    AdjustWindowRect(&r, WS_CAPTION | WS_SYSMENU, FALSE);
    GetWindowRect(owner, &o);

    return CreateWindowExW(WS_EX_DLGMODALFRAME, cls, title, WS_CAPTION | WS_SYSMENU | WS_POPUP,
        o.left + MulDiv(30, dpi, 96), o.top + MulDiv(20, dpi, 96), r.right - r.left, r.bottom - r.top, owner, NULL, inst, NULL);
}

void popup_run(HWND owner, HWND hwnd, volatile int *done, int escapeCloses)
{
    MSG msg;

    EnableWindow(owner, FALSE);
    ShowWindow(hwnd, SW_SHOW);

    while (!*done)
    {
        if (!GetMessageW(&msg, NULL, 0, 0))
        {
            /* the launcher is quitting: leave it for its own loop */
            PostQuitMessage((int)msg.wParam);
            *done = -1;
            break;
        }

        if (escapeCloses && (msg.message == WM_KEYDOWN) && (msg.wParam == VK_ESCAPE))
        {
            *done = -1;
            continue;
        }

        if (!IsDialogMessageW(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    EnableWindow(owner, TRUE);
    DestroyWindow(hwnd);
    SetForegroundWindow(owner);
}
