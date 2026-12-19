#pragma once
#include <windows.h>
typedef struct { HWND hwndOwner; const wchar_t *lpszTitle; UINT ulFlags; } BROWSEINFOW;
typedef wchar_t *PIDLIST_ABSOLUTE;
enum { BIF_RETURNONLYFSDIRS = 1, BIF_NEWDIALOGSTYLE = 0x40, COINIT_APARTMENTTHREADED = 2 };
#ifdef __cplusplus
extern "C" {
#endif
PIDLIST_ABSOLUTE SHBrowseForFolderW(const BROWSEINFOW *);
BOOL SHGetPathFromIDListW(PIDLIST_ABSOLUTE, wchar_t *);
void CoTaskMemFree(void *);
static inline int CoInitializeEx(void *p, DWORD f) { (void)p; (void)f; return 0; }
#ifdef __cplusplus
}
#endif
