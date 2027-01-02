/* Force-included ahead of port/macos/src/host.cpp (cmake/Android.cmake): the calls of the game that
 * Android answers in another way. */
#ifndef REWRAITHED_ANDROID_HOST_H
#define REWRAITHED_ANDROID_HOST_H

#include <SDL.h>
#include "PsyX/common/glad.h"

/* android_main.cpp has SDL's main */
#undef main
#define main host_main
int host_main(int argc, char **argv);

/* android_gl.cpp: OpenGL ES 3 in place of OpenGL 3.3 */
int android_load_gl(void);
int android_gl_attribute(SDL_GLattr attribute, int value);
#define gladLoadGL android_load_gl
#define SDL_GL_SetAttribute android_gl_attribute

int host_control_options(void);
int host_controller_binding(int action);
#ifdef PORT_ANDROID_PANEL
Sint16 android_controller_axis(SDL_GameController *pad, SDL_GameControllerAxis axis);
#define SDL_GameControllerGetAxis android_controller_axis

/* Count completed swaps for the secondary display. */
void android_swap_window(SDL_Window *window);
#define SDL_GL_SwapWindow android_swap_window

void host_player_status(const int *state, const char *room, const char *region);
int host_map_requested(void);
void host_map_geometry(const int *words, int count);
int host_glyph_request(void);
int host_warp_request(void);
int host_panel_spiral(const void *segments);
void host_gate_emblem(int gate, const unsigned short *bottom, const unsigned short *bottomPal,
                      const unsigned short *top, const unsigned short *topPal);
void host_gate_atlas(const unsigned short *pixels);
int host_panel_slice(const unsigned short *pixels);
int host_panel_icons(const unsigned short *vram, const void *textures, const void *colors);
#else
int host_touch_actions(void);
#endif

#endif
