/*
 * -uncut: the gate that Turel comes through (uncut_turel_gate.c).
 */
#ifndef REWRAITHED_UNCUT_TUREL_GATE_H
#define REWRAITHED_UNCUT_TUREL_GATE_H

#include "uncut_image.h"    /* Drm */

/* Frames of the path of a leaf, which moves one frame in a tick. It is shut in frame 0, and in
 * GATE_WIDE it is where the scene leaves it. The path goes on for the opening in the scene:
 * from GATE_SHUT, where it is shut again, to GATE_OPEN, which is as wide as GATE_WIDE. */
#define GATE_WIDE           150
#define GATE_SHUT           201
#define GATE_BLOW_TICKS     75      /* to the end of the gate's shot */
#define GATE_RAZIEL_TICKS   60
#define GATE_TUREL_TICKS    80      /* the shot of Turel, and 20 ticks of the next one */
#define GATE_OPEN           (GATE_SHUT + GATE_BLOW_TICKS + GATE_RAZIEL_TICKS + GATE_TUREL_TICKS)

/* The gate of mrlock6 gets the longer path, and its left leaf has no hole. 1, or 0 for a gate
 * that is not as expected. */
int uncut_turel_gate(Drm *arena);

#endif
