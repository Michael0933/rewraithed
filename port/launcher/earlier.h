/*
 * The launcher's earlier areas: Load Earlier Areas unpacks the prototypes in
 * the proto folder and extracts their maps (those not done yet), then picks
 * a prototype and one of its maps to start in (port/shared/proto_areas.h).
 * Load Lost Levels converts the Remaster's Lost Levels once, then picks one
 * (port/shared/lost_levels.h).
 */
#ifndef REWRAITHED_LAUNCHER_EARLIER_H
#define REWRAITHED_LAUNCHER_EARLIER_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "settings.h"

/* Modal; returns 1 and sets s->earlierAreas and s->area on Load, 0 on Cancel. */
int earlier_load_dialog(HWND owner, PortSettings *s, HFONT font, int dpi);

/* The same for the Lost Levels: s->earlierAreas becomes "lost" */
int lost_load_dialog(HWND owner, PortSettings *s, HFONT font, int dpi);

/* converts the Lost Levels from the Remaster (finding it first), with the
 * progress window; 0 if it couldn't, after saying why */
int lost_levels_convert(HWND owner, HFONT font, int dpi);

/* Converts the Cathedral Pinnacle once, from Defiance Remastered. When Steam
 * doesn't have it, `question` asks for its folder. 1 if the level is there. */
int defiance_level_convert(HWND owner, const wchar_t *title, const wchar_t *question);

/* "Jun 18, 1999" for "1999-06-18", "Lost Levels" for "lost" */
void earlier_date_text(const char *date, wchar_t *out, int size);

#endif
