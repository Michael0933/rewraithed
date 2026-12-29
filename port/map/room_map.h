#pragma once
#include "Game/STREAM.h"

typedef struct MapPosition {
    int x, y, z, heading, streams;
} MapPosition;

/* Glyph types follow ability bits 18..25, matching RoomMap.java. */
enum { MAP_HEALTH_PIECE, MAP_ENERGY_UPGRADE, MAP_FIRST_GLYPH };
typedef struct {
    int x, y, z, id, type, taken;
    unsigned ability;
} MapPickup;

typedef struct {
    MapPickup markers[64];
    int count;
} MapPickups;

/* Returns nonzero if ownership changed since the previous frame. */
int port_map_refresh_pickups(MapPickups *items, unsigned abilities);

/* Game thread only. After a successful track, survey returns a borrowed
 * snapshot that remains valid until the next survey. */
int port_map_track(StreamUnit *unit, MapPosition *pos);
const int *port_map_survey(StreamUnit *unit, int plane, int generation, int *length,
                           MapPickups *items);
