#pragma once
#include "Game/STREAM.h"

typedef struct MapPosition {
    int x, y, z, heading, streams;
} MapPosition;

/* Game thread only. After a successful track, survey returns a borrowed
 * snapshot that remains valid until the next survey. */
int port_map_track(StreamUnit *unit, MapPosition *pos);
const int *port_map_survey(StreamUnit *unit, int plane, int generation, int *length);
