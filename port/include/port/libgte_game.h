/*
 * libgte routines that Soul Reaver has in its own hand-written assembly
 * (HASM_2.s), in C (port/src/hasm/hasm_math.c).
 *
 * PsyCross implements the same names, not always identically (its
 * ScaleMatrix scales rows; PsyQ's scales columns), so the game's calls are
 * routed to the game's own code.
 */
#ifndef REWRAITHED_LIBGTE_GAME_H
#define REWRAITHED_LIBGTE_GAME_H

MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
MATRIX *port_RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *port_RotMatrixX(long r, MATRIX *m);
MATRIX *port_RotMatrixY(long r, MATRIX *m);
MATRIX *port_RotMatrixZ(long r, MATRIX *m);
MATRIX *port_ScaleMatrix(MATRIX *m, VECTOR *v);
int port_rsin(int a);
int port_rcos(int a);

#define RotMatrix   port_RotMatrix
#define RotMatrixX  port_RotMatrixX
#define RotMatrixY  port_RotMatrixY
#define RotMatrixZ  port_RotMatrixZ
#define ScaleMatrix port_ScaleMatrix
#define rsin        port_rsin
#define rcos        port_rcos

#endif
