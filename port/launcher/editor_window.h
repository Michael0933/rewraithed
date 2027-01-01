/*
 * The question which Blender Rewraithed Editor runs on (editor_window.c).
 */
#ifndef REWRAITHED_EDITOR_WINDOW_H
#define REWRAITHED_EDITOR_WINDOW_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum { EDITOR_CANCEL = -1, EDITOR_DOWNLOAD = 1, EDITOR_OWN };

/* Gives the EDITOR_* of the button. gone: the folder that has no Blender any more, or "". */
int editor_question(HWND owner, HFONT font, int dpi, const wchar_t *title, const wchar_t *text, const char *gone);

#endif
