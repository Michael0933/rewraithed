/*
 * The launcher's button for Rewraithed Editor (editor.c), the level editor.
 */
#ifndef REWRAITHED_EDITOR_H
#define REWRAITHED_EDITOR_H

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

/* For a press of the button: opens the editor, asks to install it, or stops the download. */
void editor_button(HWND window, HWND button);

/* shows the news of an install, for WM_APP_UPDATE */
void editor_news(void);

/* 1 while an install runs. The launcher then stays open beside a game, and the editor does not open by itself. */
int editor_beside_game(void);

/* For the end of the launcher. The next download goes on from there. */
void editor_close(void);

/* The parts without a window. */

/* downloads Blender and unpacks it, in a thread. NULL if no thread can start. */
UpdateTask *editor_install(HWND window);

/* Writes the add-ons, and the command that starts Blender with them. 0 if it can't. */
int editor_command(char *out, size_t size);

/* The add-ons as a zip, from cmake/EditorPlugin.cmake. In editor.c for Windows and else in win32_qt.cpp. */
const void *editor_plugin(DWORD *size);

#endif
