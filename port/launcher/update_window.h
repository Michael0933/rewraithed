/*
 * The Update window of the launcher (update_window.c).
 */
#ifndef REWRAITHED_UPDATE_WINDOW_H
#define REWRAITHED_UPDATE_WINDOW_H

#include "settings.h"
#include "update.h"

/* the new version is in place: this launcher closes */
#define UPDATE_INSTALLED (-1)

/* 1 if the player wants nightly builds */
int update_nightly(const PortSettings *s);

/* Shows what is out. found: what a check found before, or NULL to look now.
 * Gives the UPDATE_* of the last check, or UPDATE_INSTALLED. */
int update_dialog(HWND owner, PortSettings *s, HFONT font, int dpi, const UpdateRelease *found);

#endif
