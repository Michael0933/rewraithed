/*
 * The launcher's Joystick window: the joystick on or off, and the
 * controller button of each action, in the Modern or the Classic layout.
 */
#ifndef REWRAITHED_LAUNCHER_JOYSTICK_H
#define REWRAITHED_LAUNCHER_JOYSTICK_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "settings.h"

/* Modal; returns 1 and updates s on OK, 0 on Cancel. */
int joystick_dialog(HWND owner, PortSettings *s, HFONT font, int dpi);

#endif
