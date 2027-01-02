/*
 * Earlier areas and Lost Levels windows (earlier.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "defiance_level.h"
#include "e3_levels.h"
#include "find_folder.h"
#include "game_folders.h"
#include "earlier.h"
#include "lost_levels.h"
#include "popup.h"
#include "proto_areas.h"
#include "proto_disc.h"

#include <commctrl.h>

#define MAX_DATES   32
#define MAX_UNITS   1024
#define WM_APP_DONE (WM_APP + 20)

enum { ID_DATE = 600, ID_MAPS, ID_NOTE, ID_LOAD, ID_CANCEL };

void earlier_date_text(const char *date, wchar_t *out, int size)
{
    static const wchar_t *const months[] = {
        L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun", L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec",
    };
    int y, m, d;

    if (strcmp(date, "lost") == 0)
    {
        _snwprintf(out, size, L"Lost Levels");
    }
    else if (strcmp(date, E3_AREAS) == 0)
    {
        _snwprintf(out, size, L"E3 Demo");
    }
    else if ((sscanf(date, "%d-%d-%d", &y, &m, &d) == 3) && (m >= 1) && (m <= 12))
    {
        _snwprintf(out, size, L"%s %d, %d", months[m - 1], d, y);
    }
    else
    {
        _snwprintf(out, size, L"%hs", date);
    }

    out[size - 1] = L'\0';
}

#define S(v) MulDiv((v), dpi, 96)
#define CHILD(cls, text, style, x, y, w, h, id) \
    CreateWindowW(cls, text, WS_CHILD | WS_VISIBLE | (style), S(x), S(y), S(w), S(h), hwnd, (HMENU)(INT_PTR)(id), inst, NULL)
#define FONT(w) SendMessageW((w), WM_SETFONT, (WPARAM)font, TRUE)

/* --- a window while something works (it can't be stopped halfway) --- */

typedef int (*Work)(ProtoAreasProgress progress, void *ctx, char *report, size_t reportSize);

typedef struct
{
    HWND window;
    HWND status;
    volatile int done;
    Work work;
    int result;
    char report[4096];
} WorkState;

static WorkState *ws;

static void work_progress(void *ctx, const char *text)
{
    WorkState *state = (WorkState *)ctx;

    SetWindowTextA(state->status, text);
}

static DWORD WINAPI work_thread(void *param)
{
    WorkState *state = (WorkState *)param;

    state->result = state->work(work_progress, state, state->report, sizeof(state->report));
    PostMessageW(state->window, WM_APP_DONE, 0, 0);

    return 0;
}

static LRESULT CALLBACK work_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_APP_DONE)
    {
        ws->done = 1;
        return 0;
    }

    if (msg == WM_CLOSE)
    {
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* Runs `work` on a thread with a window that shows its progress; its result,
 * and its report in `report` */
static int run_work(HWND owner, const wchar_t *title, const wchar_t *intro, const wchar_t *first, Work work,
    char *report, size_t reportSize, HFONT font, int dpi)
{
    static WorkState state;
    HINSTANCE inst = GetModuleHandleW(NULL);
    HANDLE thread;
    HWND hwnd;
    HWND c;

    memset(&state, 0, sizeof(state));
    ws = &state;
    state.work = work;

    hwnd = popup_open(owner, L"RewraithedWork", work_proc, title, 420, 96, dpi);
    state.window = hwnd;

    c = CHILD(L"STATIC", intro, 0, 16, 12, 388, 36, 0);
    FONT(c);
    state.status = CHILD(L"STATIC", first, SS_ENDELLIPSIS, 16, 56, 388, 24, 0);
    FONT(state.status);

    thread = CreateThread(NULL, 0, work_thread, &state, 0, NULL);

    if (thread == NULL)
    {
        DestroyWindow(hwnd);
        return 0;
    }

    popup_run(owner, hwnd, &state.done, 0);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    snprintf(report, reportSize, "%s", state.report);

    return state.result;
}

/* --- Load Earlier Areas --- */

typedef struct
{
    char dates[MAX_DATES][PROTO_DATE_SIZE];
    int formats[MAX_DATES];
    int dateCount;
    char units[MAX_UNITS][PROTO_UNIT_SIZE];
    char startable[MAX_UNITS];
    int unitCount;
    HWND dateList;
    HWND mapList;
    HWND note;
    HWND load;
    int date;
    int chosen;             /* the map chosen with Load */
    volatile int done;      /* 1 Load, -1 cancel */
} LoadState;

static LoadState *ls;

static void add_unit(void *ctx, const char *unit, int startable)
{
    LoadState *state = (LoadState *)ctx;

    if (state->unitCount < MAX_UNITS)
    {
        state->startable[state->unitCount] = (char)startable;
        snprintf(state->units[state->unitCount++], PROTO_UNIT_SIZE, "%s", unit);
    }
}

/* Load needs a map Raziel can start in; the note says why not */
static void update_load_button(void)
{
    int sel = (int)SendMessageW(ls->mapList, LB_GETCURSEL, 0, 0);
    int ok = (ls->formats[ls->date] == 1) && (sel >= 0) && (sel < ls->unitCount) && ls->startable[sel];

    if ((ls->formats[ls->date] == 1) && (sel >= 0) && (sel < ls->unitCount) && !ls->startable[sel])
    {
        wchar_t text[160];

        _snwprintf(text, 160, L"%hs has no place for Raziel to start in: walk into it from a map next to it.",
            ls->units[sel]);
        text[159] = L'\0';
        SetWindowTextW(ls->note, text);
    }
    else if (ls->formats[ls->date] == 1)
    {
        wchar_t text[96];

        _snwprintf(text, 96, L"%d maps. Choose one to start in, then Load.", ls->unitCount);
        text[95] = L'\0';
        SetWindowTextW(ls->note, text);
    }

    EnableWindow(ls->load, ok);
}

/* the maps of the chosen prototype; `select` is selected if it's one */
static void show_maps(const char *select)
{
    int i;

    ls->unitCount = 0;
    ls->formats[ls->date] = proto_areas_read(ls->dates[ls->date], add_unit, NULL, ls);

    SendMessageW(ls->mapList, WM_SETREDRAW, FALSE, 0);
    SendMessageW(ls->mapList, LB_RESETCONTENT, 0, 0);

    for (i = 0; i < ls->unitCount; i++)
    {
        wchar_t text[PROTO_UNIT_SIZE];

        MultiByteToWideChar(CP_UTF8, 0, ls->units[i], -1, text, PROTO_UNIT_SIZE);
        SendMessageW(ls->mapList, LB_ADDSTRING, 0, (LPARAM)text);

        if ((select != NULL) && (_stricmp(select, ls->units[i]) == 0))
        {
            SendMessageW(ls->mapList, LB_SETCURSEL, i, 0);
        }
    }

    SendMessageW(ls->mapList, WM_SETREDRAW, TRUE, 0);
    RedrawWindow(ls->mapList, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_UPDATENOW);

    if (ls->formats[ls->date] != 1)
    {
        SetWindowTextW(ls->note, L"This prototype's maps are in an older level format than the game's, "
            L"so the game can't load them.");
    }

    update_load_button();
}

static LRESULT CALLBACK load_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_COMMAND)
    {
        int id = LOWORD(wp);
        int code = HIWORD(wp);

        if ((id == ID_DATE) && (code == CBN_SELCHANGE))
        {
            ls->date = (int)SendMessageW(ls->dateList, CB_GETCURSEL, 0, 0);
            show_maps(NULL);
        }
        else if ((id == ID_MAPS) && (code == LBN_SELCHANGE))
        {
            update_load_button();
        }
        else if (((id == ID_MAPS) && (code == LBN_DBLCLK)) || (id == ID_LOAD))
        {
            if (IsWindowEnabled(ls->load))
            {
                ls->chosen = (int)SendMessageW(ls->mapList, LB_GETCURSEL, 0, 0);
                ls->done = 1;
            }
        }
        else if (id == ID_CANCEL)
        {
            ls->done = -1;
        }

        return 0;
    }

    if (msg == WM_CLOSE)
    {
        ls->done = -1;
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* Extracts the prototypes that aren't yet, unless the drive has no room for them and
 * the user would rather not */
static void extract(HWND owner, char *report, size_t reportSize, HFONT font, int dpi)
{
    char folder[FOLDER_PATH];
    int needed;
    int available;

    report[0] = '\0';

    if (!proto_areas_space(&needed, &available, folder, sizeof(folder)))
    {
        wchar_t text[1000];

        _snwprintf(text, 1000, L"There isn't enough drive space to unpack the prototypes.\n\nThey need %.1f GB, and the "
            L"drive of this folder has %.1f GB free:\n%hs\n\nUnpack as many as fit anyway?",
            needed / 1024.0, available / 1024.0, folder);
        text[999] = L'\0';

        if (MessageBoxW(owner, text, L"Load Earlier Areas", MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) != IDYES)
        {
            return;
        }
    }

    run_work(owner, L"Load Earlier Areas", L"Looking for prototypes to extract. This can take some minutes "
        L"the first time: each prototype's disc is unpacked, then its maps are copied out.",
        L"Looking for the prototypes...", proto_areas_extract, report, reportSize, font, dpi);
}

#define REPORT_TEXT 4500

static void nothing_found(wchar_t *text, const char *report)
{
    _snwprintf(text, REPORT_TEXT,
        L"No prototypes were found: their archives (.7z or .zip, with the date in their names, like "
        L"\"Legacy of Kain - Soul Reaver (Jun 18, 1999 prototype).7z\"), or their disc images (in "
        L"folders with any name).%hs%hs", report[0] ? "\n\n" : "", report);
    text[REPORT_TEXT - 1] = L'\0';
}

/* find_folder's check: the prototypes extracted from the folder chosen */
typedef struct
{
    HWND owner;
    HFONT font;
    int dpi;
    char *report;
    size_t reportSize;
    wchar_t *text;      /* the message, with the report of the last folder */
} ExtractAgain;

static int extract_again(void *ctx)
{
    ExtractAgain *a = (ExtractAgain *)ctx;
    char dates[MAX_DATES][PROTO_DATE_SIZE];

    extract(a->owner, a->report, a->reportSize, a->font, a->dpi);
    nothing_found(a->text, a->report);

    return proto_areas_dates(dates, MAX_DATES) > 0;
}

int earlier_load_dialog(HWND owner, PortSettings *s, HFONT font, int dpi)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    LoadState *state = (LoadState *)calloc(1, sizeof(LoadState));
    HWND hwnd;
    HWND c;
    int i;
    int result = 0;
    int chosen = 0;

    if (state == NULL)
    {
        return 0;
    }

    /* the prototypes not extracted yet first (the others are skipped) */
    {
        char report[4096];
        wchar_t text[REPORT_TEXT];

        extract(owner, report, sizeof(report), font, dpi);

        ls = state;
        state->dateCount = proto_areas_dates(state->dates, MAX_DATES);

        if (state->dateCount > MAX_DATES)
        {
            state->dateCount = MAX_DATES;
        }

        if (state->dateCount == 0)
        {
            ExtractAgain again;

            again.owner = owner;
            again.font = font;
            again.dpi = dpi;
            again.report = report;
            again.reportSize = sizeof(report);
            again.text = text;
            nothing_found(text, report);

            if (!find_folder(owner, s, FOLDER_PROTO, L"Load Earlier Areas", text, extract_again, &again))
            {
                free(state);
                ls = NULL;
                return 0;
            }

            state->dateCount = proto_areas_dates(state->dates, MAX_DATES);

            if (state->dateCount > MAX_DATES)
            {
                state->dateCount = MAX_DATES;
            }
        }

        if (report[0] != '\0')
        {
            _snwprintf(text, REPORT_TEXT, L"What was found:\n\n%hs", report);
            text[REPORT_TEXT - 1] = L'\0';
            MessageBoxW(owner, text, L"Load Earlier Areas", MB_ICONINFORMATION);
        }
    }

    hwnd = popup_open(owner, L"RewraithedEarlier", load_proc, L"Load Earlier Areas", 340, 444, dpi);

    c = CHILD(L"STATIC", L"Prototype", SS_CENTERIMAGE, 16, 14, 70, 24, 0);
    FONT(c);
    state->dateList = CHILD(WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 92, 14, 232, 300, ID_DATE);
    FONT(state->dateList);

    c = CHILD(L"STATIC", L"Maps", SS_CENTERIMAGE, 16, 48, 70, 24, 0);
    FONT(c);
    state->mapList = CHILD(L"LISTBOX", L"", LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_MULTICOLUMN | WS_HSCROLL | WS_BORDER | WS_TABSTOP,
        16, 74, 308, 284, ID_MAPS);
    FONT(state->mapList);
    SendMessageW(state->mapList, LB_SETCOLUMNWIDTH, S(76), 0);

    state->note = CHILD(L"STATIC", L"", 0, 16, 364, 308, 34, ID_NOTE);
    FONT(state->note);

    state->load = CHILD(L"BUTTON", L"Load", WS_TABSTOP | BS_DEFPUSHBUTTON, 148, 404, 84, 30, ID_LOAD);
    FONT(state->load);
    c = CHILD(L"BUTTON", L"Cancel", WS_TABSTOP | BS_PUSHBUTTON, 240, 404, 84, 30, ID_CANCEL);
    FONT(c);

    for (i = 0; i < state->dateCount; i++)
    {
        wchar_t text[48];

        earlier_date_text(state->dates[i], text, 32);

        if (proto_areas_read(state->dates[i], NULL, NULL, NULL) != 1)
        {
            wcscat(text, L" (older format)");
        }
        SendMessageW(state->dateList, CB_ADDSTRING, 0, (LPARAM)text);

        if (strcmp(state->dates[i], s->earlierAreas) == 0)
        {
            state->date = i;
            chosen = 1;
        }
    }

    /* the newest, unless one is chosen already */
    if (!chosen)
    {
        state->date = state->dateCount - 1;
    }

    SendMessageW(state->dateList, CB_SETCURSEL, state->date, 0);
    show_maps(chosen ? s->area : NULL);

    popup_run(owner, hwnd, &state->done, 1);

    if (state->done == 1)
    {
        int sel = state->chosen;

        if ((sel >= 0) && (sel < state->unitCount) && (state->formats[state->date] == 1) && state->startable[sel])
        {
            snprintf(s->earlierAreas, sizeof(s->earlierAreas), "%s", state->dates[state->date]);
            snprintf(s->area, sizeof(s->area), "%s", state->units[sel]);
            result = 1;
        }
    }

    free(state);
    ls = NULL;

    return result;
}

/* --- Load Lost Levels and Load E3 Demo --- */

/* levels that the Remaster has, and the window to choose one */
typedef struct
{
    const char *areas;          /* s->earlierAreas */
    const LostLevel *levels;
    int count;
    const wchar_t *title;
    const wchar_t *source;      /* when the Remaster isn't found */
    const wchar_t *converting;
    const wchar_t *failed;
    const wchar_t *choose;
    const wchar_t *note;
} LevelList;

static const LevelList lost_list = {
    "lost", lost_levels, LOST_LEVEL_COUNT, L"Load Lost Levels", L"The Lost Levels come from its files.",
    L"Converting the Lost Levels from Soul Reaver 1 & 2 Remastered, once: their textures are laid out as the "
        L"PlayStation's. This can take a minute or two.",
    L"The Lost Levels couldn't be converted.",
    L"The cut areas that Soul Reaver 1 & 2 Remastered and Defiance Remastered bring back. Choose one to start in:",
    L"Not done yet: the textures of their own objects (doors, levers, bosses), animated textures, and sound.",
};

static const LevelList e3_list = {
    E3_AREAS, e3_levels, E3_LEVEL_COUNT, L"Load E3 Demo", L"The E3 demo's levels come from its files.",
    L"Converting the E3 demo's levels from Soul Reaver 1 & 2 Remastered, once: their textures are laid out as the "
        L"PlayStation's.",
    L"The E3 demo's levels couldn't be converted.",
    L"The levels of the game's E3 demo, which Soul Reaver 1 & 2 Remastered has. Choose one to start in:",
    L"The demo has no scripts, so doors and puzzles may do nothing. With -swim in Parameters, Raziel can cross its water.",
};

const char *earlier_area_name(const PortSettings *s)
{
    const LevelList *l = (strcmp(s->earlierAreas, E3_AREAS) == 0) ? &e3_list : &lost_list;
    int i;

    for (i = 0; (strcmp(s->earlierAreas, l->areas) == 0) && (i < l->count); i++)
    {
        if (_stricmp(l->levels[i].unit, s->area) == 0)
        {
            return l->levels[i].name;
        }
    }

    return s->area;
}

static char remaster_folder[MAX_PATH];

static int convert_lost_levels(ProtoAreasProgress progress, void *ctx, char *report, size_t reportSize)
{
    return lost_levels_extract(remaster_folder, progress, ctx, report, reportSize);
}

static int convert_e3_levels(ProtoAreasProgress progress, void *ctx, char *report, size_t reportSize)
{
    return e3_levels_extract(remaster_folder, progress, ctx, report, reportSize);
}

/* is `folder` the game's? `out` gets the folder with its files */
typedef int (*GameCheck)(const char *folder, char *out, size_t size);

/* Asks for the folder of a game that Steam doesn't have, until `check` takes
 * it or the player says No. `files` names what a wrong folder doesn't have. */
static int ask_game_folder(HWND owner, const wchar_t *title, const wchar_t *question, const wchar_t *picker,
    const wchar_t *files, GameCheck check, char *out, size_t size)
{
    wchar_t text[1000];
    char chosen[MAX_PATH];

    _snwprintf(text, 1000, L"%s", question);
    text[999] = L'\0';

    while (MessageBoxW(owner, text, title, MB_ICONQUESTION | MB_YESNO) == IDYES)
    {
        if (!pick_folder(owner, picker, NULL, chosen, sizeof(chosen)))
        {
            continue;
        }

        if (check(chosen, out, size))
        {
            return 1;
        }

        _snwprintf(text, 1000, L"That folder doesn't have %s:\n%hs\n\n%s", files, chosen, question);
        text[999] = L'\0';
    }

    return 0;
}

/* the Remaster's folder, from Steam or chosen by hand */
static int find_remaster(HWND owner, const LevelList *l)
{
    wchar_t question[300];

    _snwprintf(question, 300, L"Soul Reaver 1 & 2 Remastered wasn't found in Steam's libraries. %s\n\n"
        L"Choose the folder it is installed in (Soul Reaver I-II)?", l->source);
    question[299] = L'\0';

    return lost_levels_find_remaster(remaster_folder, sizeof(remaster_folder)) ||
        ask_game_folder(owner, l->title, question,
            L"The folder Soul Reaver 1 & 2 Remastered is installed in (Soul Reaver I-II)",
            L"the Remaster's files (TEXTURES.BIG and the AREA folder, in Soul Reaver I-II\\1)",
            lost_levels_check_remaster, remaster_folder, sizeof(remaster_folder));
}

typedef struct
{
    HWND list;
    HWND load;
    int chosen;
    volatile int done;
} LostState;

static LostState *lst;

static LRESULT CALLBACK lost_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_COMMAND)
    {
        int id = LOWORD(wp);
        int code = HIWORD(wp);
        int sel = (int)SendMessageW(lst->list, LB_GETCURSEL, 0, 0);
        int level = (sel >= 0) ? (int)SendMessageW(lst->list, LB_GETITEMDATA, sel, 0) : -1;

        if ((id == ID_MAPS) && (code == LBN_SELCHANGE))
        {
            EnableWindow(lst->load, level >= 0);
        }
        else if (((id == ID_MAPS) && (code == LBN_DBLCLK)) || (id == ID_LOAD))
        {
            if (level >= 0)
            {
                lst->chosen = level;
                lst->done = 1;
            }
        }
        else if (id == ID_CANCEL)
        {
            lst->done = -1;
        }

        return 0;
    }

    if (msg == WM_CLOSE)
    {
        lst->done = -1;
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* Finds the Remaster and converts the levels with `work`. If that fails, it says why and returns 0 */
static int convert(HWND owner, const LevelList *l, Work work, HFONT font, int dpi)
{
    char report[4096];
    wchar_t text[4300];

    if (!find_remaster(owner, l))
    {
        return 0;
    }

    if (!run_work(owner, l->title, l->converting, L"Reading the Remaster's areas...", work, report, sizeof(report), font, dpi))
    {
        _snwprintf(text, 4300, L"%s\n\n%hs", l->failed, report);
        text[4299] = L'\0';
        MessageBoxW(owner, text, l->title, MB_ICONWARNING);
        return 0;
    }

    return 1;
}

int lost_levels_convert(HWND owner, HFONT font, int dpi)
{
    return convert(owner, &lost_list, convert_lost_levels, font, dpi);
}

static char defiance_folder[MAX_PATH];

int defiance_level_known(void)
{
    char folder[MAX_PATH];

    /* a new conversion of the Lost Levels takes the Pinnacle's line out of units.txt */
    return (lost_levels_ready() && defiance_converted()) ||
        defiance_find(defiance_folder, sizeof(defiance_folder)) ||
        defiance_check(defiance_folder, folder, sizeof(folder));
}

int defiance_level_find(HWND owner, const wchar_t *title, const wchar_t *question)
{
    return defiance_level_known() ||
        ask_game_folder(owner, title, question, L"The folder Legacy of Kain: Defiance Remastered is installed in",
            L"the Defiance Remaster's files (bigfile.x64.dat)", defiance_check, defiance_folder, sizeof(defiance_folder));
}

int defiance_level_convert(HWND owner, const wchar_t *title)
{
    char error[512];
    wchar_t text[800];
    HCURSOR old;
    int ok;

    if (defiance_converted())
    {
        return 1;
    }

    old = SetCursor(LoadCursor(NULL, IDC_WAIT));
    ok = defiance_convert(defiance_folder, error, sizeof(error));
    SetCursor(old);

    if (!ok)
    {
        _snwprintf(text, 800, L"Cathedral Pinnacle couldn't be converted.\n\n%hs", error);
        text[799] = L'\0';
        MessageBoxW(owner, text, title, MB_ICONWARNING);
        defiance_folder[0] = '\0';      /* if he picked it, he can pick another one the next time */
    }

    return ok;
}

/* the window of a list: the number of the chosen level, or -1 */
static int choose_level(HWND owner, const PortSettings *s, const LevelList *l, HFONT font, int dpi)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    LostState state;
    const char *group = "";
    HWND hwnd;
    HWND c;
    int i;

    memset(&state, 0, sizeof(state));
    state.chosen = -1;
    lst = &state;

    hwnd = popup_open(owner, L"RewraithedLost", lost_proc, l->title, 340, 444, dpi);

    c = CHILD(L"STATIC", l->choose, 0, 16, 12, 308, 36, 0);
    FONT(c);
    state.list = CHILD(L"LISTBOX", L"", LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | WS_BORDER | WS_TABSTOP,
        16, 54, 308, 292, ID_MAPS);
    FONT(state.list);

    c = CHILD(L"STATIC", l->note, 0, 16, 352, 308, 44, ID_NOTE);
    FONT(c);

    state.load = CHILD(L"BUTTON", L"Load", WS_TABSTOP | BS_DEFPUSHBUTTON, 148, 404, 84, 30, ID_LOAD);
    FONT(state.load);
    c = CHILD(L"BUTTON", L"Cancel", WS_TABSTOP | BS_PUSHBUTTON, 240, 404, 84, 30, ID_CANCEL);
    FONT(c);

    /* the group as a heading, then its levels */
    for (i = 0; i < l->count; i++)
    {
        wchar_t text[96];
        int row;

        if (strcmp(group, l->levels[i].group) != 0)
        {
            group = l->levels[i].group;
            _snwprintf(text, 96, L"%hs", group);
            text[95] = L'\0';
            row = (int)SendMessageW(state.list, LB_ADDSTRING, 0, (LPARAM)text);
            SendMessageW(state.list, LB_SETITEMDATA, row, (LPARAM)-1);
        }

        _snwprintf(text, 96, L"      %hs", l->levels[i].name);
        text[95] = L'\0';
        row = (int)SendMessageW(state.list, LB_ADDSTRING, 0, (LPARAM)text);
        SendMessageW(state.list, LB_SETITEMDATA, row, (LPARAM)i);

        if ((strcmp(s->earlierAreas, l->areas) == 0) && (_stricmp(s->area, l->levels[i].unit) == 0))
        {
            SendMessageW(state.list, LB_SETCURSEL, row, 0);
        }
    }

    EnableWindow(state.load, SendMessageW(state.list, LB_GETCURSEL, 0, 0) >= 0);
    popup_run(owner, hwnd, &state.done, 1);
    lst = NULL;

    return state.chosen;
}

static int load_level(PortSettings *s, const LevelList *l, int level)
{
    if (level < 0)
    {
        return 0;
    }

    snprintf(s->earlierAreas, sizeof(s->earlierAreas), "%s", l->areas);
    snprintf(s->area, sizeof(s->area), "%s", l->levels[level].unit);

    return 1;
}

int lost_load_dialog(HWND owner, PortSettings *s, HFONT font, int dpi)
{
    int level;

    if (!lost_levels_ready() && !lost_levels_convert(owner, font, dpi))
    {
        return 0;
    }

    level = choose_level(owner, s, &lost_list, font, dpi);

    if ((level >= 0) && (_stricmp(lost_levels[level].unit, DEFIANCE_UNIT) == 0) &&
        !(defiance_level_find(owner, L"Load Lost Levels", L"Cathedral Pinnacle comes from Legacy of Kain: Defiance "
            L"Remastered, which wasn't found in Steam's libraries.\n\nChoose the folder it is installed in?") &&
            defiance_level_convert(owner, L"Load Lost Levels")))
    {
        return 0;
    }

    return load_level(s, &lost_list, level);
}

int e3_load_dialog(HWND owner, PortSettings *s, HFONT font, int dpi)
{
    return (e3_levels_ready() || convert(owner, &e3_list, convert_e3_levels, font, dpi)) &&
        load_level(s, &e3_list, choose_level(owner, s, &e3_list, font, dpi));
}

#undef FONT
#undef CHILD
#undef S
