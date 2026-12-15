/*
 * RetroAchievements window: sign in to a RetroAchievements account, and turn
 * achievements on or off. Casual mode only.
 *
 * Signing in sends the user name and password to RetroAchievements once
 * (dorequest.php, r=login2, over HTTPS) and keeps only the login token it
 * answers with, in rewraithed.ini; the password is never stored. The game
 * signs in with the token (port/src/native/achievements_win32.c).
 */
#include <stdio.h>
#include <string.h>

#include "ra_window.h"

#include <commctrl.h>
#include <winhttp.h>

#define RA_HOST L"retroachievements.org"
#define RA_PATH L"/dorequest.php"

enum { ID_RA_USER = 600, ID_RA_PASS, ID_RA_SIGNIN, ID_RA_SIGNOUT, ID_RA_YES, ID_RA_NO, ID_RA_STATUS, ID_OK = 660, ID_CANCEL };

typedef struct
{
    PortSettings work;
    HWND hwnd;
    HWND user;
    HWND pass;
    HWND signIn;
    HWND signOut;
    HWND yes;
    HWND no;
    HWND status;
    int done;               /* 1 OK, -1 cancel */
} RaState;

static RaState *rs;

/* "0.99s" -> "0.99.19": RetroAchievements asks for a numeric version */
static void ra_user_agent(wchar_t *out, size_t count)
{
    const wchar_t *v = REWRAITHED_VERSION;
    size_t n = wcslen(v);

    if ((n > 0) && (v[n - 1] >= L'a') && (v[n - 1] <= L'z'))
    {
        _snwprintf(out, count - 1, L"Rewraithed/%.*s.%d (Windows) Launcher", (int)(n - 1), v, v[n - 1] - L'a' + 1);
    }
    else
    {
        _snwprintf(out, count - 1, L"Rewraithed/%s (Windows) Launcher", v);
    }

    out[count - 1] = 0;
}

static void url_encode(char *out, size_t size, const char *in)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t o = 0;

    for (; (*in != '\0') && (o + 4 < size); in++)
    {
        unsigned char c = (unsigned char)*in;

        if (((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) ||
            (c == '-') || (c == '_') || (c == '.') || (c == '~'))
        {
            out[o++] = (char)c;
        }
        else
        {
            out[o++] = '%';
            out[o++] = hex[c >> 4];
            out[o++] = hex[c & 15];
        }
    }

    out[o] = '\0';
}

/* the string value of "key" in a flat JSON answer */
static int json_string(const char *json, const char *key, char *out, size_t size)
{
    char pattern[64];
    const char *p;
    size_t o = 0;

    snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
    p = strstr(json, pattern);

    if (p == NULL)
    {
        return 0;
    }

    for (p += strlen(pattern); (*p != '\0') && (*p != '"') && (o + 1 < size); p++)
    {
        if ((*p == '\\') && (p[1] != '\0'))
        {
            p++;
        }

        out[o++] = *p;
    }

    out[o] = '\0';
    return 1;
}

/* POSTs the form; the answer in body (NUL-terminated), or 0 */
static int ra_post(const char *form, char *body, size_t size)
{
    wchar_t agent[96];
    HINTERNET session, connect = NULL, request = NULL;
    DWORD got, used = 0;
    int ok = 0;

    ra_user_agent(agent, sizeof(agent) / sizeof(agent[0]));
    session = WinHttpOpen(agent, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);

    if (session != NULL)
    {
        WinHttpSetTimeouts(session, 10000, 10000, 20000, 20000);
        connect = WinHttpConnect(session, RA_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    }

    if (connect != NULL)
    {
        request = WinHttpOpenRequest(connect, L"POST", RA_PATH, NULL, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    }

    if ((request != NULL) &&
        WinHttpSendRequest(request, L"Content-Type: application/x-www-form-urlencoded", (DWORD)-1L,
            (LPVOID)form, (DWORD)strlen(form), (DWORD)strlen(form), 0) &&
        WinHttpReceiveResponse(request, NULL))
    {
        while ((used + 1 < size) && WinHttpReadData(request, body + used, (DWORD)(size - used - 1), &got) && (got > 0))
        {
            used += got;
        }

        ok = (used > 0);
    }

    body[used] = '\0';

    if (request != NULL)
    {
        WinHttpCloseHandle(request);
    }

    if (connect != NULL)
    {
        WinHttpCloseHandle(connect);
    }

    if (session != NULL)
    {
        WinHttpCloseHandle(session);
    }

    return ok;
}

static void show_all(void)
{
    int signedIn = (rs->work.raToken[0] != '\0');
    wchar_t text[160];

    SendMessageW(rs->yes, BM_SETCHECK, rs->work.achievements ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(rs->no, BM_SETCHECK, rs->work.achievements ? BST_UNCHECKED : BST_CHECKED, 0);

    EnableWindow(rs->user, !signedIn);
    EnableWindow(rs->pass, !signedIn);
    EnableWindow(rs->signIn, !signedIn);
    EnableWindow(rs->signOut, signedIn);

    if (signedIn)
    {
        wchar_t user[64];

        MultiByteToWideChar(CP_UTF8, 0, rs->work.raUser, -1, user, 64);
        _snwprintf(text, 159, L"Signed in as %s.", user);
        text[159] = 0;
        SetWindowTextW(rs->status, text);
        SetWindowTextW(rs->user, user);
    }
}

static void sign_in(void)
{
    wchar_t wuser[64], wpass[256];
    char user[192], pass[768], euser[600], epass[2400], form[3100], answer[4096], token[64], name[64], error[200];
    HCURSOR old;
    int ok;

    GetWindowTextW(rs->user, wuser, 64);
    GetWindowTextW(rs->pass, wpass, 256);

    if ((wuser[0] == 0) || (wpass[0] == 0))
    {
        SetWindowTextW(rs->status, L"Enter your RetroAchievements user name and password.");
        return;
    }

    WideCharToMultiByte(CP_UTF8, 0, wuser, -1, user, sizeof(user), NULL, NULL);
    WideCharToMultiByte(CP_UTF8, 0, wpass, -1, pass, sizeof(pass), NULL, NULL);
    url_encode(euser, sizeof(euser), user);
    url_encode(epass, sizeof(epass), pass);
    snprintf(form, sizeof(form), "r=login2&u=%s&p=%s", euser, epass);

    SetWindowTextW(rs->status, L"Signing in...");
    UpdateWindow(rs->status);
    old = SetCursor(LoadCursor(NULL, IDC_WAIT));
    ok = ra_post(form, answer, sizeof(answer));
    SetCursor(old);

    /* the password goes no further */
    SecureZeroMemory(wpass, sizeof(wpass));
    SecureZeroMemory(pass, sizeof(pass));
    SecureZeroMemory(epass, sizeof(epass));
    SecureZeroMemory(form, sizeof(form));
    SetWindowTextW(rs->pass, L"");

    if (!ok)
    {
        SetWindowTextW(rs->status, L"Could not reach RetroAchievements.");
        return;
    }

    if ((strstr(answer, "\"Success\":true") == NULL) || !json_string(answer, "Token", token, sizeof(token)) || (token[0] == '\0'))
    {
        wchar_t text[220];

        if (!json_string(answer, "Error", error, sizeof(error)))
        {
            snprintf(error, sizeof(error), "Sign-in failed.");
        }

        MultiByteToWideChar(CP_UTF8, 0, error, -1, text, 220);
        SetWindowTextW(rs->status, text);
        return;
    }

    if (!json_string(answer, "User", name, sizeof(name)))
    {
        snprintf(name, sizeof(name), "%s", user);
    }

    snprintf(rs->work.raUser, sizeof(rs->work.raUser), "%s", name);
    snprintf(rs->work.raToken, sizeof(rs->work.raToken), "%s", token);
    SecureZeroMemory(answer, sizeof(answer));
    show_all();
}

static LRESULT CALLBACK ra_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_COMMAND:
    {
        int id = LOWORD(wp);

        if ((id == ID_RA_YES) || (id == ID_RA_NO))
        {
            rs->work.achievements = (id == ID_RA_YES);
            show_all();
        }
        else if (id == ID_RA_SIGNIN)
        {
            sign_in();
        }
        else if (id == ID_RA_SIGNOUT)
        {
            rs->work.raUser[0] = '\0';
            SecureZeroMemory(rs->work.raToken, sizeof(rs->work.raToken));
            SetWindowTextW(rs->user, L"");
            SetWindowTextW(rs->status, L"Signed out.");
            show_all();
        }
        else if (id == ID_OK)
        {
            rs->done = 1;
        }
        else if (id == ID_CANCEL)
        {
            rs->done = -1;
        }

        return 0;
    }
    case WM_CLOSE:
        rs->done = -1;
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

int ra_dialog(HWND owner, PortSettings *s, HFONT font, int dpi)
{
    static int registered;
    RaState state;
    HINSTANCE inst = GetModuleHandleW(NULL);
    HWND hwnd;
    HWND c;
    RECT r;
    MSG msg;

#define S(v) MulDiv((v), dpi, 96)
#define CHILD(cls, text, style, x, y, w, h, id) \
    CreateWindowW(cls, text, WS_CHILD | WS_VISIBLE | (style), S(x), S(y), S(w), S(h), hwnd, (HMENU)(INT_PTR)(id), inst, NULL)
#define FONT(w) SendMessageW((w), WM_SETFONT, (WPARAM)font, TRUE)

    if (!registered)
    {
        WNDCLASSW wc;

        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = ra_proc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"RewraithedAchievements";
        RegisterClassW(&wc);
        registered = 1;
    }

    memset(&state, 0, sizeof(state));
    state.work = *s;
    rs = &state;

    r.left = 0;
    r.top = 0;
    r.right = S(464);
    r.bottom = S(292);
    AdjustWindowRect(&r, WS_CAPTION | WS_SYSMENU, FALSE);

    {
        RECT o;

        GetWindowRect(owner, &o);

        hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"RewraithedAchievements", L"RetroAchievements",
            WS_CAPTION | WS_SYSMENU | WS_POPUP, o.left + S(30), o.top + S(20), r.right - r.left, r.bottom - r.top,
            owner, NULL, inst, NULL);
    }

    state.hwnd = hwnd;

    c = CHILD(L"BUTTON", L"RetroAchievements (casual mode)", BS_GROUPBOX, 12, 8, 440, 232, 0);
    FONT(c);

    c = CHILD(L"STATIC", L"Achievements", SS_CENTERIMAGE, 24, 28, 200, 24, 0);
    FONT(c);
    state.yes = CHILD(L"BUTTON", L"Yes", BS_CHECKBOX | WS_TABSTOP, 328, 28, 56, 24, ID_RA_YES);
    FONT(state.yes);
    state.no = CHILD(L"BUTTON", L"No", BS_CHECKBOX | WS_TABSTOP, 388, 28, 56, 24, ID_RA_NO);
    FONT(state.no);

    c = CHILD(L"STATIC", L"User name", SS_CENTERIMAGE, 24, 64, 96, 24, 0);
    FONT(c);
    state.user = CHILD(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 128, 64, 200, 24, ID_RA_USER);
    FONT(state.user);
    SendMessageW(state.user, EM_LIMITTEXT, 63, 0);

    c = CHILD(L"STATIC", L"Password", SS_CENTERIMAGE, 24, 96, 96, 24, 0);
    FONT(c);
    state.pass = CHILD(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL | ES_PASSWORD, 128, 96, 200, 24, ID_RA_PASS);
    FONT(state.pass);
    SendMessageW(state.pass, EM_LIMITTEXT, 255, 0);

    state.signIn = CHILD(L"BUTTON", L"Sign In", BS_PUSHBUTTON | WS_TABSTOP, 340, 64, 100, 26, ID_RA_SIGNIN);
    FONT(state.signIn);
    state.signOut = CHILD(L"BUTTON", L"Sign Out", BS_PUSHBUTTON | WS_TABSTOP, 340, 96, 100, 26, ID_RA_SIGNOUT);
    FONT(state.signOut);

    state.status = CHILD(L"STATIC", L"Sign in with your RetroAchievements account. Only the login token "
        L"it gives is kept; the password is not saved.", 0, 24, 132, 416, 36, ID_RA_STATUS);
    FONT(state.status);

    c = CHILD(L"STATIC", L"The US release's achievement set, unlocked in casual mode. Achievements are off "
        L"with the July 14 prototype, Earlier Areas or Lost Levels, an Area to start in, any Parameters or the "
        L"debug menu, and for the rest of the session once a cheat code is entered.", 0, 24, 172, 416, 60, 0);
    FONT(c);

    show_all();

    c = CHILD(L"BUTTON", L"OK", WS_TABSTOP | BS_DEFPUSHBUTTON, 276, 250, 84, 30, ID_OK);
    FONT(c);
    c = CHILD(L"BUTTON", L"Cancel", WS_TABSTOP | BS_PUSHBUTTON, 368, 250, 84, 30, ID_CANCEL);
    FONT(c);

#undef FONT
#undef CHILD
#undef S

    EnableWindow(owner, FALSE);
    ShowWindow(hwnd, SW_SHOW);

    while (!state.done)
    {
        if (!GetMessageW(&msg, NULL, 0, 0))
        {
            PostQuitMessage((int)msg.wParam);
            state.done = -1;
            break;
        }

        if ((msg.message == WM_KEYDOWN) && (msg.wParam == VK_ESCAPE))
        {
            state.done = -1;
            continue;
        }

        /* Enter in the password field signs in */
        if ((msg.message == WM_KEYDOWN) && (msg.wParam == VK_RETURN) && (msg.hwnd == state.pass))
        {
            sign_in();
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

    if (state.done == 1)
    {
        s->achievements = state.work.achievements;
        memcpy(s->raUser, state.work.raUser, sizeof(s->raUser));
        memcpy(s->raToken, state.work.raToken, sizeof(s->raToken));
    }

    SecureZeroMemory(&state.work, sizeof(state.work));
    return state.done == 1;
}
