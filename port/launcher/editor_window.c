/*
 * The window that asks which Blender Rewraithed Editor runs on (editor_window.h):
 * one from blender.org, or the player's own. editor.c opens it when there is no Blender
 * to start, and does what the button says.
 */
#include "editor_window.h"
#include "popup.h"

enum { ID_DOWNLOAD = 900, ID_OWN, ID_CANCEL };

static int answer;              /* EDITOR_*, or 0 while the window is open */

static LRESULT CALLBACK editor_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case ID_DOWNLOAD:
            answer = EDITOR_DOWNLOAD;
            break;
        case ID_OWN:
            answer = EDITOR_OWN;
            break;
        case ID_CANCEL:
            answer = EDITOR_CANCEL;
            break;
        }

        return 0;
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    case WM_CLOSE:
        answer = EDITOR_CANCEL;
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

int editor_question(HWND owner, HFONT font, int dpi, const wchar_t *title, const wchar_t *text, const char *gone)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    int top = (gone[0] != '\0') ? 48 : 0;       /* two more lines */
    HWND hwnd = popup_open(owner, L"RewraithedEditor", editor_proc, title, 432, 220 + top, dpi);
    HWND c;

#define S(v) MulDiv((v), dpi, 96)
#define CHILD(cls, text, style, x, y, w, h, id) \
    CreateWindowW(cls, text, WS_CHILD | WS_VISIBLE | (style), S(x), S(y), S(w), S(h), hwnd, (HMENU)(INT_PTR)(id), inst, NULL)
#define FONT(w) SendMessageW((w), WM_SETFONT, (WPARAM)font, TRUE)

    if (top != 0)
    {
        FONT(CHILD(L"STATIC", L"Your Blender is no longer in this folder:", 0, 16, 16, 400, 18, 0));
        c = CHILD(L"STATIC", L"", SS_PATHELLIPSIS | SS_NOPREFIX, 16, 34, 400, 18, 0);
        FONT(c);
        SetWindowTextA(c, gone);
    }

    FONT(CHILD(L"STATIC", text, 0, 16, 16 + top, 400, 142, 0));
    c = CHILD(L"BUTTON", L"Download Blender", BS_DEFPUSHBUTTON | WS_TABSTOP, 76, 170 + top, 126, 30, ID_DOWNLOAD);
    FONT(c);
    FONT(CHILD(L"BUTTON", L"I Have Blender...", BS_PUSHBUTTON | WS_TABSTOP, 210, 170 + top, 114, 30, ID_OWN));
    FONT(CHILD(L"BUTTON", L"Cancel", BS_PUSHBUTTON | WS_TABSTOP, 332, 170 + top, 84, 30, ID_CANCEL));

#undef FONT
#undef CHILD
#undef S

    answer = 0;
    ShowWindow(hwnd, SW_SHOW);      /* only a visible window can get the focus */
    SetFocus(c);
    popup_run(owner, hwnd, &answer, 1);

    return answer;
}
