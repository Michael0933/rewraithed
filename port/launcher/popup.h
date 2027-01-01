/*
 * A window over the launcher and its message loop (popup.c), for earlier.c and editor_window.c.
 */
#ifndef REWRAITHED_POPUP_H
#define REWRAITHED_POPUP_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* a hidden window of the given client size near the owner. cls: its own class, which gets proc */
HWND popup_open(HWND owner, const wchar_t *cls, WNDPROC proc, const wchar_t *title, int w, int h, int dpi);

/* Shows the window and runs its messages until *done is set, then removes it. *done is -1 after Escape, if that closes
 * it, and when the launcher quits. */
void popup_run(HWND owner, HWND hwnd, volatile int *done, int escapeCloses);

#endif
