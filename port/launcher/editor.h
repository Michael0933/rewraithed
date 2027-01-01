/*
 * The launcher's button for Rewraithed Editor (editor.c), the level editor.
 */
#ifndef REWRAITHED_EDITOR_H
#define REWRAITHED_EDITOR_H

#include "settings.h"
#include "update.h"

/* an official file of Blender for this system */
typedef struct
{
    const char *version;
    const char *file;               /* its name on blender.org */
    DWORD size;
    const char *sha256;
} EditorBlender;

extern EditorBlender editor_blender;

/* For a press of the button: opens the editor, asks which Blender to use, or stops the download or the check. */
void editor_button(HWND window, HWND button, PortSettings *s, HFONT font, int dpi);

/* shows the news of an install or a check, for WM_APP_UPDATE */
void editor_news(void);

/* 1 while an install or a check runs. The launcher then stays open beside a game, and the editor does not open by itself. */
int editor_beside_game(void);

/* For the end of the launcher. The next download goes on from there. */
void editor_close(void);

/* The parts without a window. */

/* downloads Blender and unpacks it, in a thread. NULL if no thread can start. */
UpdateTask *editor_install(HWND window);

/* the folder of the downloaded Blender */
const char *editor_folder(char out[MAX_PATH]);

/* Starts the editor without a window in the Blender of a folder, in a thread. Its exit code goes to got: the version, as
 * 53 for 5.3 (check_editor.py). NULL if the add-ons can't be written. */
UpdateTask *editor_check(HWND window, const char *folder);

/* The add-ons as a zip, from cmake/EditorPlugin.cmake. In editor.c for Windows and else in win32_qt.cpp. */
const void *editor_plugin(DWORD *size);

#endif
