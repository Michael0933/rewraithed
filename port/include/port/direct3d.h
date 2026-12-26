/*
 * The Direct3D 11 renderer (port/psycross/direct3d.cpp): the launcher's Renderer
 * option.
 */
#ifndef PORT_DIRECT3D_H
#define PORT_DIRECT3D_H

#ifdef __cplusplus
extern "C" {
#endif

extern int g_port_direct3d;         /* set before PsyX_Initialise, then fixed */

/* before the window is made: 1, or 0 and what is missing */
int port_direct3d_prepare(char *problem, int size);

/* gladLoadGL's stand-in: OpenGL's functions, from ANGLE */
int port_direct3d_load(void);

/* the context could not be made: says so, and ends the program */
void port_direct3d_failed(void);

#ifdef __cplusplus
}
#endif

#endif
