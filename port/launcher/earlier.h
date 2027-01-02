/*
 * The launcher's earlier areas: Load Earlier Areas unpacks the prototypes in
 * the proto folder and extracts their maps (those not done yet), then picks
 * a prototype and one of its maps to start in (port/shared/proto_areas.h).
 * Load Lost Levels converts the Remaster's Lost Levels once, then picks one
 * (port/shared/lost_levels.h). Load E3 Demo does the same for the levels of the
 * E3 demo (port/shared/e3_levels.h).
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

/* The same for the E3 demo: s->earlierAreas becomes "e3" */
int e3_load_dialog(HWND owner, PortSettings *s, HFONT font, int dpi);

/* the name of s->area in the list of s->earlierAreas, or the area itself */
const char *earlier_area_name(const PortSettings *s);

/* converts the Lost Levels from the Remaster (finding it first), with the
 * progress window; 0 if it couldn't, after saying why */
int lost_levels_convert(HWND owner, HFONT font, int dpi);

/* 1 if defiance_level_find has nothing to ask */
int defiance_level_known(void);

/* Finds Defiance Remastered for defiance_level_convert, unless the Cathedral
 * Pinnacle is converted already. When Steam doesn't have it, `question` asks
 * for its folder. 0 if the player gives up. */
int defiance_level_find(HWND owner, const wchar_t *title, const wchar_t *question);

/* Converts the Cathedral Pinnacle once, after defiance_level_find and with the
 * Lost Levels ready. 0 if it couldn't, after saying why. */
int defiance_level_convert(HWND owner, const wchar_t *title);

/* "Jun 18, 1999" for "1999-06-18", "Lost Levels" for "lost", "E3 Demo" for "e3" */
void earlier_date_text(const char *date, wchar_t *out, int size);

#endif
