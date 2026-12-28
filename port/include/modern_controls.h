/* The modern controls (port/src/modern_controls.c). */
#ifndef REWRAITHED_MODERN_CONTROLS_H
#define REWRAITHED_MODERN_CONTROLS_H

#include "common.h"

/* input_hooks.c */
void port_mouse_move(int *dx, int *dy);

/* pc_main.c */
void port_apply_controls(void);
const char *port_ini_path(void);

/* modern_controls.c */
void port_modern_frame(int playing);
void port_modern_camera(Camera *camera, int lookmode);
void port_modern_look(short *rotx, short *rotz);
int port_modern_menu(void *gt, int index);

#endif
