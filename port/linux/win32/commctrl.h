#pragma once
#include <windows.h>
#define WC_COMBOBOXW L"COMBOBOX"
#define WC_LISTVIEWW L"LISTVIEW"
#define TOOLTIPS_CLASSW L"TOOLTIP"
#define PROGRESS_CLASSW L"PROGRESS"
enum { TTS_ALWAYSTIP = 1, TTS_NOPREFIX = 2, TTF_IDISHWND = 1, TTF_SUBCLASS = 0x10, ICC_LISTVIEW_CLASSES = 1,
    LVS_REPORT = 1, LVS_SINGLESEL = 4, LVS_SHOWSELALWAYS = 8, LVS_NOSORTHEADER = 0x8000,
    LVS_EX_CHECKBOXES = 4, LVS_EX_FULLROWSELECT = 0x20, LVS_EX_DOUBLEBUFFER = 0x10000, LVCF_WIDTH = 2, LVCF_TEXT = 4,
    LVIF_TEXT = 1, LVIF_STATE = 8, LVIS_FOCUSED = 1, LVIS_SELECTED = 2, LVIS_STATEIMAGEMASK = 0xF000,
    LVN_ITEMCHANGED = 0xFF9B, PBM_SETPOS = 0x402, PBM_SETRANGE32 = 0x406 };
#define INDEXTOSTATEIMAGEMASK(i) ((i) << 12)
typedef struct { UINT cbSize, uFlags; HWND hwnd; UINT_PTR uId; wchar_t *lpszText; } TOOLINFOW;
typedef struct { DWORD dwSize, dwICC; } INITCOMMONCONTROLSEX;
typedef struct { HWND hwndFrom; UINT_PTR idFrom; UINT code; } NMHDR;
typedef struct { NMHDR hdr; int iItem; UINT uNewState, uOldState, uChanged; } NMLISTVIEW;
typedef struct { UINT mask; int cx; const wchar_t *pszText; } LVCOLUMNW;
typedef struct { UINT mask; int iItem; wchar_t *pszText; } LVITEMW;
#ifdef __cplusplus
extern "C" {
#endif
void ListView_InsertColumn(HWND, int, const LVCOLUMNW *);
void ListView_InsertItem(HWND, const LVITEMW *);
void ListView_SetItemText(HWND, int, int, const wchar_t *);
void ListView_GetItemText(HWND, int, int, wchar_t *, int);
void ListView_SetCheckState(HWND, int, BOOL);
void ListView_SetItemState(HWND, int, UINT, UINT);
#define ListView_SetExtendedListViewStyle(h, s) ((void)0)
static inline void InitCommonControls(void) {}
static inline BOOL InitCommonControlsEx(const INITCOMMONCONTROLSEX *i) { (void)i; return TRUE; }
#ifdef __cplusplus
}
#endif
