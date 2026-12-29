#include "common.h"
#include "../../map/room_map.h"

extern int host_map_requested(void);
extern void host_map_geometry(const int *words, int count);

void port_map_update(StreamUnit *unit, int *state)
{
    MapPosition pos;
    state[40] = 0;
    if (!port_map_track(unit, &pos)) return;
    state[36] = pos.x;
    state[37] = pos.y;
    state[38] = pos.z;
    state[39] = pos.heading;
    state[40] = pos.streams;
    if (host_map_requested())
    {
        int length;
        const int *data = port_map_survey(unit, state[0], state[23], &length);
        host_map_geometry(data, length);
    }
}
