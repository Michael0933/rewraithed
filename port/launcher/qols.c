/*
 * QoLs window: Yes/No options that change the game's own behaviour for
 * convenience. Each one is read by the game (port/src/qol.c,
 * port/src/music_change.c for the music, port/src/daylight.c for day and night,
 * port/src/subtitles.c and port/src/hints.c). Three rows are lists: the language of the voices
 * (port/src/voices.c), that of the texts (port/src/language.c) and the buttons
 * in the hints (port/src/button_icons.c).
 */
#include <stddef.h>
#include <string.h>

#include "qols.h"
#include "subtitle_files.h"
#include "voice_files.h"

#include <commctrl.h>

/* "Make Drowned Abbey jumps more forgiving" is not shown until the game side
 * of it is done (the gate between aluka23 and aluka27) */
#define QOLS_SHOW_ABBEY 0

/* the rows of the dialog. `setting` is the place of the option in PortSettings */
static const struct
{
    const wchar_t *label;
    const wchar_t *tip;
    size_t setting;
} options[] =
{
    { L"Add health and energy rechargers in Underworld",
      L"Places a health and an energy recharger in the Underworld (under1). They stay hidden until "
      L"Kain's scene in pillars1 shows that area's own.", offsetof(PortSettings, underChargers) },
#if QOLS_SHOW_ABBEY
    { L"Make Drowned Abbey jumps more forgiving",
      L"Once the stained glass window in aluka23 is shattered, the gate between aluka23 and aluka27 is gone "
      L"and can be passed through.", offsetof(PortSettings, abbeyJumps) },
#endif
    { L"Disable respawning enemies in block puzzles",
      L"The Zephonim of the block puzzle rooms stay dead once killed.", offsetof(PortSettings, noPuzzleRespawn) },
    { L"Enable Reaver dynamic lighting",
      L"The Reaver, its projectiles and their impacts light up the surroundings in the Reaver's colour.",
      offsetof(PortSettings, fireReaverLight) },
    { L"Faster music change between areas",
      L"The new area's music starts after about 4 to 9 seconds, not 14 to 19. The old music ends at its "
      L"next bar, and the transition piece is shorter. The areas' own music stays the same.",
      offsetof(PortSettings, quickMusic) },
#ifdef _WIN32
    { L"Enable minimap",
      L"Shows the minimap at the start of each game. Choose its toggle key in Keyboard and Mouse.",
      offsetof(PortSettings, minimap) },
    { L"Show collectibles on minimap",
      L"Marks uncollected health pieces, Eldritch energy upgrades and glyphs when the minimap is enabled.",
      offsetof(PortSettings, minimapCollectibles) },
#endif
    { L"Day/Night Cycle",
      L"The world gets dark at night, with night music, and the sun burns vampires by day only. "
      L"With -uncut in Parameters this option has a value of its own. Also in the game: Options, Game.",
      offsetof(PortSettings, dayNight) },
    { L"Subtitles",
      L"Shows the text of the voices. The text comes from your Soul Reaver 1 & 2 Remastered: "
      L"without that game in Steam's libraries, there are no subtitles. Lines that have no text there, and "
      L"the movies, have none. Also in the game: Options, Game.", offsetof(PortSettings, subtitles) },
    { L"Hints",
      L"Shows which button imbues the Soul Reaver at a forge, and what is missing. With -uncut also how to "
      L"possess and to sacrifice an enemy. The game's own hints always show. Also in the game: Options, Game.",
      offsetof(PortSettings, hints) },
};

/* two for each row, Yes and then No */
enum { ID_ROWS = 500, ID_VOICES = 550, ID_LANGUAGE, ID_ICONS, ID_OK = 560, ID_CANCEL };

/* the rows with a list, below the options */
static const struct
{
    const wchar_t *label;
    const wchar_t *tip;
    int id;
} lists[] =
{
    { L"Voice Language",
      L"The language of the voices and of the intro movie. They come from your Soul Reaver 1 & 2 Remastered: "
      L"without that game in Steam's libraries, there is only English. The game copies them one time, at its "
      L"next start (about 37 MB). Also in the game: Options, Sound.", ID_VOICES },
    { L"Text Language",
      L"The language of the game's subtitles, menus and hints. The texts come from your Soul Reaver 1 & 2 "
      L"Remastered: without that game in Steam's libraries, there is only English. "
      L"Also in the game: Options, Game.", ID_LANGUAGE },
    { L"Button icons in the hints",
      L"The buttons that the game's hints show. Automatic: those of the pad or keyboard that you used last. "
      L"The other choices always show that set, with your own bindings. Also in the game: Options, Controls.",
      ID_ICONS },
};

/* in the order of ICONS_* */
static const wchar_t *const icon_names[ICONS_COUNT] = { L"Automatic", L"PlayStation", L"Xbox", L"Switch", L"Keyboard" };

#define QOLS_ROWS       ((int)(sizeof(options) / sizeof(options[0])))
#define QOLS_LISTS      ((int)(sizeof(lists) / sizeof(lists[0])))
#define QOLS_LINES      (QOLS_ROWS + QOLS_LISTS)
#define QOLS_ROW_HEIGHT 32

typedef struct
{
    PortSettings work;
    int uncut;              /* the day and night cycle has a value of its own with -uncut */
    int language;           /* the one that the list of the texts shows */
    HWND checks[QOLS_ROWS][2];
    int voices[LANGUAGE_COUNT], texts[LANGUAGE_COUNT];      /* the languages of the two lists, in their order */
    int done;               /* 1 OK, -1 cancel */
} QolsState;

static QolsState *qs;

/* the option of a row, in the settings of the player or of the dialog */
static int *value(PortSettings *settings, int row)
{
    if (qs->uncut && (options[row].setting == offsetof(PortSettings, dayNight)))
    {
        return &settings->uncutDayNight;
    }

    return (int *)((char *)settings + options[row].setting);
}

static void show_all(void)
{
    int subtitles_found = subtitle_files_found(qs->language);
    int row;

    for (row = 0; row < QOLS_ROWS; row++)
    {
        /* Without texts the row is off, and the player's choice stays. */
        int usable = (options[row].setting != offsetof(PortSettings, subtitles)) || subtitles_found;
        int yes = usable && *value(&qs->work, row);

        SendMessageW(qs->checks[row][0], BM_SETCHECK, yes ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(qs->checks[row][1], BM_SETCHECK, yes ? BST_UNCHECKED : BST_CHECKED, 0);
        EnableWindow(qs->checks[row][0], usable);
        EnableWindow(qs->checks[row][1], usable);
    }
}

static LRESULT CALLBACK qols_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_COMMAND:
    {
        int id = LOWORD(wp);

        if ((id >= ID_ROWS) && (id < ID_ROWS + 2 * QOLS_ROWS))
        {
            *value(&qs->work, (id - ID_ROWS) / 2) = ((id - ID_ROWS) % 2 == 0);
            show_all();
        }
        else if ((id == ID_VOICES) && (HIWORD(wp) == CBN_SELCHANGE))
        {
            qs->work.voices = qs->voices[SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0)];
        }
        else if ((id == ID_LANGUAGE) && (HIWORD(wp) == CBN_SELCHANGE))
        {
            qs->work.language = qs->language = qs->texts[SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0)];
            show_all();
        }
        else if ((id == ID_ICONS) && (HIWORD(wp) == CBN_SELCHANGE))
        {
            qs->work.buttonIcons = (int)SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0);
        }
        else if (id == ID_OK)
        {
            qs->done = 1;
        }
        else if (id == ID_CANCEL)
        {
            qs->done = -1;
        }

        return 0;
    }
    case WM_CLOSE:
        qs->done = -1;
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* Fills a list with the languages that have files, and returns the one it shows. English is always there, and is
 * shown when the wanted one is not. */
static int fill_languages(HWND list, int languages[LANGUAGE_COUNT], int wanted, int (*found)(int language))
{
    int shown = LANGUAGE_ENGLISH, count = 0, i;

    for (i = 0; i < LANGUAGE_COUNT; i++)
    {
        wchar_t name[16];

        if ((i != LANGUAGE_ENGLISH) && !found(i))
        {
            continue;
        }

        MultiByteToWideChar(CP_ACP, 0, port_language_names[i], -1, name, 16);
        SendMessageW(list, CB_ADDSTRING, 0, (LPARAM)name);

        if ((i == LANGUAGE_ENGLISH) || (i == wanted))
        {
            SendMessageW(list, CB_SETCURSEL, count, 0);
            shown = i;
        }

        languages[count++] = i;
    }

    EnableWindow(list, count > 1);

    return shown;
}

static void add_tip(HWND tip, HWND hwnd, HWND target, const wchar_t *text)
{
    TOOLINFOW ti;

    memset(&ti, 0, sizeof(ti));
    ti.cbSize = sizeof(ti);
    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    ti.hwnd = hwnd;
    ti.uId = (UINT_PTR)target;
    ti.lpszText = (wchar_t *)text;
    SendMessageW(tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
}

int qols_dialog(HWND owner, PortSettings *s, int uncut, HFONT font, int dpi)
{
    static int registered;
    QolsState state;
    HINSTANCE inst = GetModuleHandleW(NULL);
    HWND hwnd;
    HWND c;
    HWND tip;
    RECT r;
    MSG msg;
    int row;

#define S(v) MulDiv((v), dpi, 96)
#define CHILD(cls, text, style, x, y, w, h, id) \
    CreateWindowW(cls, text, WS_CHILD | WS_VISIBLE | (style), S(x), S(y), S(w), S(h), hwnd, (HMENU)(INT_PTR)(id), inst, NULL)
#define FONT(w) SendMessageW((w), WM_SETFONT, (WPARAM)font, TRUE)

    if (!registered)
    {
        WNDCLASSW wc;

        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = qols_proc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"RewraithedQoLs";
        RegisterClassW(&wc);
        registered = 1;
    }

    memset(&state, 0, sizeof(state));
    state.work = *s;
    state.uncut = uncut;
    qs = &state;

    r.left = 0;
    r.top = 0;
    r.right = S(464);
    r.bottom = S(184 - (3 - QOLS_LINES) * QOLS_ROW_HEIGHT);
    AdjustWindowRect(&r, WS_CAPTION | WS_SYSMENU, FALSE);

    {
        RECT o;

        GetWindowRect(owner, &o);

        hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"RewraithedQoLs", L"QoLs",
            WS_CAPTION | WS_SYSMENU | WS_POPUP, o.left + S(30), o.top + S(20), r.right - r.left, r.bottom - r.top,
            owner, NULL, inst, NULL);
    }

    c = CHILD(L"BUTTON", L"Quality-of-Life Improvements", BS_GROUPBOX, 12, 8, 440, 124 - (3 - QOLS_LINES) * QOLS_ROW_HEIGHT, 0);
    FONT(c);

    /* each option's explanation, on its label and checks */
    tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, hwnd, NULL, inst, NULL);
    SendMessageW(tip, TTM_SETMAXTIPWIDTH, 0, S(300));
    SendMessageW(tip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 30000);

    for (row = 0; row < QOLS_ROWS; row++)
    {
        int y = 28 + row * QOLS_ROW_HEIGHT, i;
        HWND targets[3];

        targets[0] = CHILD(L"STATIC", options[row].label, SS_CENTERIMAGE | SS_NOTIFY, 24, y, 300, 24, 0);
        targets[1] = CHILD(L"BUTTON", L"Yes", BS_CHECKBOX | WS_TABSTOP, 328, y, 56, 24, ID_ROWS + 2 * row);
        targets[2] = CHILD(L"BUTTON", L"No", BS_CHECKBOX | WS_TABSTOP, 388, y, 56, 24, ID_ROWS + 2 * row + 1);

        for (i = 0; i < 3; i++)
        {
            FONT(targets[i]);
            add_tip(tip, hwnd, targets[i], options[row].tip);
        }

        state.checks[row][0] = targets[1];
        state.checks[row][1] = targets[2];
    }

    for (row = 0; row < QOLS_LISTS; row++)
    {
        int y = 28 + (QOLS_ROWS + row) * QOLS_ROW_HEIGHT;

        c = CHILD(L"STATIC", lists[row].label, SS_CENTERIMAGE | SS_NOTIFY, 24, y, 300, 24, 0);
        FONT(c);
        add_tip(tip, hwnd, c, lists[row].tip);
        c = CHILD(WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 328, y, 116, 200, lists[row].id);
        FONT(c);
        add_tip(tip, hwnd, c, lists[row].tip);
    }

    fill_languages(GetDlgItem(hwnd, ID_VOICES), state.voices, state.work.voices, voice_files_found);
    state.language = fill_languages(GetDlgItem(hwnd, ID_LANGUAGE), state.texts,
        (state.work.language == LANGUAGE_AUTO) ? subtitle_files_language() : state.work.language, subtitle_files_found);

    for (row = 0; row < ICONS_COUNT; row++)
    {
        SendDlgItemMessageW(hwnd, ID_ICONS, CB_ADDSTRING, 0, (LPARAM)icon_names[row]);
    }

    SendDlgItemMessageW(hwnd, ID_ICONS, CB_SETCURSEL, state.work.buttonIcons, 0);
    show_all();

    c = CHILD(L"BUTTON", L"OK", WS_TABSTOP | BS_DEFPUSHBUTTON, 276, 142 - (3 - QOLS_LINES) * QOLS_ROW_HEIGHT, 84, 30, ID_OK);
    FONT(c);
    c = CHILD(L"BUTTON", L"Cancel", WS_TABSTOP | BS_PUSHBUTTON, 368, 142 - (3 - QOLS_LINES) * QOLS_ROW_HEIGHT, 84, 30, ID_CANCEL);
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
            /* the launcher is quitting: leave it for its own loop */
            PostQuitMessage((int)msg.wParam);
            state.done = -1;
            break;
        }

        if ((msg.message == WM_KEYDOWN) && (msg.wParam == VK_ESCAPE))
        {
            state.done = -1;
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
        for (row = 0; row < QOLS_ROWS; row++)
        {
            *value(s, row) = *value(&state.work, row);
        }

        s->voices = state.work.voices;
        s->language = state.work.language;
        s->buttonIcons = state.work.buttonIcons;

        return 1;
    }

    return 0;
}
