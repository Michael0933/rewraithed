/*
 * -uncut: red copies of four objects of the disc, for Kain's death (uncut_red_effects.c).
 */
#ifndef REWRAITHED_UNCUT_RED_EFFECTS_H
#define REWRAITHED_UNCUT_RED_EFFECTS_H

#include "uncut_image.h"

typedef enum
{
    RED_PILLARS,                /* pilhost: the power runs through Raziel, and the new blade comes */
    RED_SOULS,                  /* boshost: he takes the souls */
    RED_BLOW,                   /* prthstr: he strikes */
    RED_BLAST                   /* comblst: bursts, rings and lights */
} RedCopy;

/* 1, or 0 for an object that lacks one of the effects */
int red_copy(Drm *d, RedCopy copy);

#endif
