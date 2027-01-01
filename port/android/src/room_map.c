#include "common.h"
#include "panel_state.h"
#include "../../map/room_map.h"

extern int host_map_requested(void);
extern void host_map_geometry(const int *words, int count);

void port_map_update(StreamUnit *unit, int *state)
{
    static MapPickups pickups;
    static const int *data;
    MapPosition pos;
    state[PANEL_PICKUP_COUNT] = 0;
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
        data = port_map_survey(unit, state[0], state[23], &length, &pickups);
        host_map_geometry(data, length);
    }
    if (!data || data[0] != state[9] || data[1] != state[0] || data[2] != state[23]) return;

    port_map_refresh_pickups(&pickups, state[8]);
    int count = 0;
    for (int i = 0; i < pickups.count && count < PANEL_MAX_PICKUPS; ++i)
    {
        const MapPickup *p = &pickups.markers[i];
        if (p->taken) continue;
        int at = PANEL_PICKUPS + 4 * count++;
        state[at] = p->x;
        state[at+1] = p->y;
        state[at+2] = p->z;
        state[at+3] = p->type;
    }
    state[PANEL_PICKUP_COUNT] = count;
}
