#pragma once

#define MAP_SIZE 256

static inline int port_minimap_size(int w, int h)
{
    return h / 4 < w / 3 ? h / 4 : w / 3;
}

#ifdef __cplusplus
extern "C" {
#endif
/* RGBA, top row first. Only set for a gameplay frame. */
extern const unsigned int *port_minimap_pixels;
void port_minimap_update(void);
#ifdef __cplusplus
}
#endif
