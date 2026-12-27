/*
 * Update window (update_window.h). It shows the kind of builds to look for and
 * what is new in the newest one. Its buttons install that build, skip it, or go
 * back to the stable version. The checks, the download and the install are in update.c.
 * The launcher opens it with the Update button, and by itself when its check at
 * start finds a newer build.
 */
#include <stdio.h>
#include <string.h>

#include "update_window.h"

#include <commctrl.h>
#include <shellapi.h>

#define PAGE            "https://github.com/fmil95/rewraithed/releases/"

#define ID_KIND         900
#define ID_AT_START     902
#define ID_BROWSER      903
#define ID_BUTTON       904     /* and the next two */

/* the first five are the UPDATE_* that a check found */
enum { LOOKING = UPDATE_BACK + 1, NOT_OFFICIAL, DOWNLOADING, INSTALLING, STATES };

enum { NOTHING, CLOSE, SKIP, UPDATE, RETRY, CANCEL };

static const wchar_t *const names[] = { L"", L"Close", L"Skip This Update", L"Update Now", L"Try Again", L"Cancel" };

/* The buttons at the right in each state. Close and Cancel are never in the place that
 * Update Now has just before or after: a double click would press both. */
static const unsigned char buttons[STATES][3] =
{
    [UPDATE_FAILED]  = { NOTHING, CLOSE, RETRY },
    [UPDATE_NO_FILE] = { NOTHING, NOTHING, CLOSE },
    [UPDATE_NONE]    = { NOTHING, NOTHING, CLOSE },
    [UPDATE_NEWER]   = { SKIP, CLOSE, UPDATE },
    [UPDATE_BACK]    = { NOTHING, CLOSE, UPDATE },
    [LOOKING]        = { NOTHING, CLOSE, NOTHING },
    [NOT_OFFICIAL]   = { NOTHING, NOTHING, CLOSE },
    [DOWNLOADING]    = { NOTHING, CANCEL, NOTHING },
    [INSTALLING]     = { NOTHING, NOTHING, NOTHING },
};

typedef struct
{
    HWND hwnd;
    HWND kind, hint, title, detail, notes, atStart, bar;
    HWND button[3];
    int state;
    int done;
    int result;
    UpdateTask *task;               /* the check or the download that runs */
    UpdateRelease release;          /* what the last check found */
    PortSettings *settings;
} UpdateState;

static UpdateState *us;

int update_nightly(const PortSettings *s)
{
    return (s->nightly < 0) ? update_own_nightly() : s->nightly;
}

static void save(void)
{
    char ini[MAX_PATH];

    port_settings_path(ini, sizeof(ini));
    port_settings_save(us->settings, ini);
}

static unsigned megabytes(DWORD bytes)
{
    return (bytes + 500000) / 1000000;
}

static void show_progress(void)
{
    wchar_t text[80];

    swprintf(text, 80, L"Downloading: %u of %u MB", megabytes(us->task->got), megabytes(us->release.size));
    SetWindowTextW(us->detail, text);
    SendMessageW(us->bar, PBM_SETPOS, us->task->got / 1024, 0);
}

/* error: the title of UPDATE_FAILED. why: more about it, or NULL. */
static void show(int state, const wchar_t *error, const wchar_t *why)
{
    const UpdateRelease *r = &us->release;
    const wchar_t *kind = r->nightly ? L"Nightly" : L"Stable";
    wchar_t title[128] = L"";
    wchar_t detail[200];
    wchar_t own[64];
    int i;

    us->state = state;
    update_version(own, 64);
    swprintf(detail, 200, L"You have %s", own);

    switch (state)
    {
    case LOOKING:
        swprintf(title, 128, L"Looking for updates...");
        break;
    case NOT_OFFICIAL:
        swprintf(title, 128, L"This is not an official build");
        swprintf(detail, 200, L"Only builds from the project's page update themselves. You have %s", own);
        break;
    case UPDATE_FAILED:
        swprintf(title, 128, L"%s", error);

        if (why != NULL)
        {
            swprintf(detail, 200, L"%s", why);
        }

        break;
    case UPDATE_NO_FILE:
        swprintf(title, 128, L"%s %hs has no file for this system", kind, r->version);
        break;
    case UPDATE_NONE:
        swprintf(title, 128, L"You have the latest %s", r->nightly ? L"nightly build" : L"stable version");
        swprintf(detail, 200, L"%s - %hs", own, r->date);
        break;
    case INSTALLING:
        swprintf(title, 128, L"Installing...");
        break;
    default:
        swprintf(title, 128, (state == UPDATE_BACK) ? L"%s %hs is available" : L"%s %hs is out", kind, r->version);
        swprintf(detail, 200, (state == UPDATE_BACK) ? L"%hs - %u MB - it can be older than yours (%s)" :
            L"%hs - %u MB - you have %s", r->date, megabytes(r->size), own);
        break;
    }

    SetWindowTextW(us->hint, update_nightly(us->settings) ? L"The newest state of the game. Can have more faults." :
        L"Tested releases.");
    SetWindowTextW(us->title, title);
    SetWindowTextW(us->detail, detail);
    SetWindowTextW(us->notes, ((state == UPDATE_FAILED) || (state == LOOKING) || (state == NOT_OFFICIAL)) ? L"" : r->notes);
    EnableWindow(us->kind, (state != NOT_OFFICIAL) && (state != DOWNLOADING));
    ShowWindow(us->atStart, ((state != NOT_OFFICIAL) && (state != DOWNLOADING)) ? SW_SHOW : SW_HIDE);
    ShowWindow(us->bar, (state == DOWNLOADING) ? SW_SHOW : SW_HIDE);

    for (i = 0; i < 3; i++)
    {
        int action = buttons[state][i];
        const wchar_t *name = names[action];

        if ((action == CLOSE) && (state == UPDATE_NEWER))
        {
            name = L"Remind Me Later";
        }
        else if ((action == UPDATE) && !update_can_install())
        {
            name = L"Download";
        }
        else if ((action == UPDATE) && (state == UPDATE_BACK))
        {
            name = L"Go Back to Stable";
        }

        SetWindowTextW(us->button[i], name);
        ShowWindow(us->button[i], (action != NOTHING) ? SW_SHOW : SW_HIDE);
    }

    if (state == DOWNLOADING)
    {
        SendMessageW(us->bar, PBM_SETRANGE32, 0, r->size / 1024);
        show_progress();
    }
}

static void look(void)
{
    update_let_go(us->task);
    us->task = NULL;
    us->result = UPDATE_FAILED;

    if (update_build[0] == '\0')
    {
        show(NOT_OFFICIAL, NULL, NULL);
        return;
    }

    us->task = update_start(us->hwnd, update_nightly(us->settings), NULL);
    show((us->task != NULL) ? LOOKING : UPDATE_FAILED, L"Could not look for updates", NULL);
}

static void open_page(const char *address)
{
    ShellExecuteA(us->hwnd, "open", address, NULL, NULL, SW_SHOWNORMAL);
}

static void on_button(int action)
{
    switch (action)
    {
    case SKIP:
        snprintf(us->settings->skippedUpdate, sizeof(us->settings->skippedUpdate), "%s", us->release.version);
        save();
        us->done = 1;
        break;
    case CLOSE:
        us->done = 1;
        break;
    case RETRY:
        look();
        break;
    case CANCEL:
        update_let_go(us->task);
        us->task = NULL;
        show(us->result, NULL, NULL);
        break;
    case UPDATE:
        if (!update_can_install())
        {
            open_page(us->release.url);
            break;
        }

        us->task = update_start(us->hwnd, us->release.nightly, &us->release);
        show((us->task != NULL) ? DOWNLOADING : UPDATE_FAILED, L"Could not download the update", NULL);
        break;
    }
}

/* news of the check or the download. A message of one that the window let go of finds another task, or none. */
static void on_task(void)
{
    UpdateTask *task = us->task;
    wchar_t why[200] = L"";

    if (task == NULL)
    {
        return;
    }

    if (!task->done)
    {
        if (us->state == DOWNLOADING)
        {
            show_progress();
        }

        return;
    }

    us->task = NULL;

    if (us->state == LOOKING)
    {
        us->release = task->release;
        us->result = task->release.found;
        show(us->result, task->error, NULL);
    }
    else if (task->error != NULL)
    {
        show(UPDATE_FAILED, task->error, NULL);
    }
    else
    {
        show(INSTALLING, NULL, NULL);
        RedrawWindow(us->hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);

        if (update_install(task->data, task->got, why, 200))
        {
            us->result = UPDATE_INSTALLED;
            us->done = 1;
        }
        else
        {
            show(UPDATE_FAILED, L"Not installed. The old version stays", why);
        }
    }

    update_let_go(task);
}

static LRESULT CALLBACK update_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_APP_UPDATE:
        on_task();
        return 0;
    case WM_COMMAND:
    {
        int id = LOWORD(wp);

        if ((id == ID_KIND) && (HIWORD(wp) == CBN_SELCHANGE))
        {
            int nightly = SendMessageW(us->kind, CB_GETCURSEL, 0, 0) == 1;

            us->settings->nightly = (nightly == update_own_nightly()) ? -1 : nightly;
            save();
            look();
        }
        else if (id == ID_AT_START)
        {
            us->settings->checkUpdates = SendMessageW(us->atStart, BM_GETCHECK, 0, 0) == BST_CHECKED;
            save();
        }
        else if (id == ID_BROWSER)
        {
            open_page(update_nightly(us->settings) ? PAGE "tag/nightly" : PAGE "latest");
        }
        else if ((id >= ID_BUTTON) && (id < ID_BUTTON + 3))
        {
            on_button(buttons[us->state][id - ID_BUTTON]);
        }

        return 0;
    }
    case WM_CTLCOLORSTATIC:
        if ((HWND)lp == us->notes)
        {
            SetBkColor((HDC)wp, GetSysColor(COLOR_WINDOW));
            return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
        }

        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    case WM_CLOSE:
        us->done = 1;
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

int update_dialog(HWND owner, PortSettings *s, HFONT font, int dpi, const UpdateRelease *found)
{
    static const int places[3][2] = { { 162, 122 }, { 290, 122 }, { 418, 126 } };
    static int registered;
    static UpdateState state;
    HINSTANCE inst = GetModuleHandleW(NULL);
    HFONT bold = NULL;
    LOGFONTW lf;
    HWND hwnd;
    RECT o;
    RECT r;
    MSG msg;
    int i;

#define S(v) MulDiv((v), dpi, 96)
#define CHILD(cls, text, style, x, y, w, h, id) \
    CreateWindowW(cls, text, WS_CHILD | WS_VISIBLE | (style), S(x), S(y), S(w), S(h), hwnd, (HMENU)(INT_PTR)(id), inst, NULL)
#define FONT(w) SendMessageW((w), WM_SETFONT, (WPARAM)font, TRUE)

    if (!registered)
    {
        WNDCLASSW wc;

        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = update_proc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"RewraithedUpdate";
        RegisterClassW(&wc);
        registered = 1;
    }

    memset(&state, 0, sizeof(state));
    us = &state;
    state.settings = s;

    r.left = 0;
    r.top = 0;
    r.right = S(560);
    r.bottom = S(434);
    AdjustWindowRect(&r, WS_CAPTION | WS_SYSMENU, FALSE);
    GetWindowRect(owner, &o);
    hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"RewraithedUpdate", L"Update", WS_CAPTION | WS_SYSMENU | WS_POPUP,
        o.left + S(40), o.top + S(40), r.right - r.left, r.bottom - r.top, owner, NULL, inst, NULL);
    state.hwnd = hwnd;

    if ((font != NULL) && GetObjectW(font, sizeof(lf), &lf))
    {
        lf.lfWeight = FW_BOLD;
        lf.lfHeight = lf.lfHeight * 5 / 4;
        bold = CreateFontIndirectW(&lf);
    }

    FONT(CHILD(L"STATIC", L"Builds", 0, 16, 17, 56, 18, 0));
    state.kind = CHILD(WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_TABSTOP, 76, 13, 120, 120, ID_KIND);
    FONT(state.kind);
    SendMessageW(state.kind, CB_ADDSTRING, 0, (LPARAM)L"Stable");
    SendMessageW(state.kind, CB_ADDSTRING, 0, (LPARAM)L"Nightly");
    SendMessageW(state.kind, CB_SETCURSEL, update_nightly(s), 0);
    state.hint = CHILD(L"STATIC", L"", SS_ENDELLIPSIS, 208, 17, 336, 18, 0);
    FONT(state.hint);

    state.title = CHILD(L"STATIC", L"", SS_ENDELLIPSIS, 16, 50, 528, 24, 0);
    SendMessageW(state.title, WM_SETFONT, (WPARAM)((bold != NULL) ? bold : font), TRUE);
    state.detail = CHILD(L"STATIC", L"", SS_ENDELLIPSIS, 16, 76, 528, 18, 0);
    FONT(state.detail);
    state.notes = CHILD(L"EDIT", L"", ES_MULTILINE | ES_READONLY | WS_BORDER | WS_VSCROLL, 16, 102, 528, 244, 0);
    FONT(state.notes);

    state.atStart = CHILD(L"BUTTON", L"Check for updates when the launcher starts", BS_AUTOCHECKBOX | WS_TABSTOP,
        16, 356, 528, 20, ID_AT_START);
    FONT(state.atStart);
    SendMessageW(state.atStart, BM_SETCHECK, s->checkUpdates ? BST_CHECKED : BST_UNCHECKED, 0);
    state.bar = CHILD(PROGRESS_CLASSW, L"", 0, 16, 356, 528, 20, 0);

    FONT(CHILD(L"BUTTON", L"Open in Browser", BS_PUSHBUTTON | WS_TABSTOP, 16, 390, 122, 30, ID_BROWSER));

    for (i = 0; i < 3; i++)
    {
        state.button[i] = CHILD(L"BUTTON", L"", BS_PUSHBUTTON | WS_TABSTOP, places[i][0], 390, places[i][1], 30, ID_BUTTON + i);
        FONT(state.button[i]);
    }

#undef FONT
#undef CHILD
#undef S

    if (found != NULL)
    {
        state.release = *found;
        state.result = found->found;
        show(state.result, NULL, NULL);
    }
    else
    {
        /* the player asks: a skipped build counts again */
        if (s->skippedUpdate[0] != '\0')
        {
            s->skippedUpdate[0] = '\0';
            save();
        }

        look();
    }

    /* No button has the focus or is the default one: the window can open while the player types. */
    EnableWindow(owner, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    SetFocus(hwnd);

    while (!state.done)
    {
        if (!GetMessageW(&msg, NULL, 0, 0))
        {
            /* the launcher is quitting: leave it for its own loop */
            PostQuitMessage((int)msg.wParam);
            break;
        }

        if ((msg.message == WM_KEYDOWN) && (msg.wParam == VK_ESCAPE))
        {
            break;
        }

        if (!IsDialogMessageW(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    update_let_go(state.task);
    EnableWindow(owner, TRUE);
    DestroyWindow(hwnd);
    SetForegroundWindow(owner);

    if (bold != NULL)
    {
        DeleteObject(bold);
    }

    return state.result;
}
