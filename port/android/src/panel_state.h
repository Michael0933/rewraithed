#pragma once

/* ThorPanel reads the marker count followed by local x, y, z and type.
 * Match RoomMap.java. No game pointers cross the WebAssembly boundary. */
enum {
    PANEL_PICKUP_COUNT = 41,
    PANEL_PICKUPS = PANEL_PICKUP_COUNT + 1,
    PANEL_MAX_PICKUPS = 32,
    PANEL_TIME_OF_DAY = PANEL_PICKUPS + 4 * PANEL_MAX_PICKUPS,
    PANEL_HUMAN_OPINION = PANEL_TIME_OF_DAY + 1,
    PANEL_GLYPH_ORDER = PANEL_HUMAN_OPINION + 1,
    PANEL_WARP = PANEL_GLYPH_ORDER + 8,  /* preview index + 1, zero outside the gate */
    PANEL_WARP_HOME,
    PANEL_WARP_STATUS,                  /* 0 streaming, 1 blocked, 2 usable */
    PANEL_WORDS
};
