/*
 * The launcher's RetroAchievements window: signing in to a RetroAchievements
 * account, and achievements on or off (port/src/achievements.c).
 */
#ifndef REWRAITHED_LAUNCHER_RA_WINDOW_H
#define REWRAITHED_LAUNCHER_RA_WINDOW_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "settings.h"

/* Modal; returns 1 and updates s's achievement settings on OK, 0 on Cancel. */
int ra_dialog(HWND owner, PortSettings *s, HFONT font, int dpi);

#endif
