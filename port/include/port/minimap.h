#pragma once

#define MAP_SIZE 256

#ifdef __cplusplus
extern "C" {
#endif
/* RGBA, top row first. Only set for a gameplay frame. */
extern const unsigned int *port_minimap_pixels;
extern float port_minimap_scale;

static inline int port_minimap_size(int w, int h)
{
    float base = h / 4.0f < w / 3.0f ? h / 4.0f : w / 3.0f;
    return (int)(base * port_minimap_scale + 0.5f);
}
/* Returns world units per pixel, or zero when hidden. */
int port_minimap_input(int playing, unsigned int now);
void port_minimap_update(void);
#ifdef __cplusplus
}
#endif
