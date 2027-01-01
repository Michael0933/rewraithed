/*
 * -uncut: Turel stands upright in his scene (uncut_turel_stand.c).
 */
#ifndef REWRAITHED_UNCUT_TUREL_STAND_H
#define REWRAITHED_UNCUT_TUREL_STAND_H

#include "uncut_image.h"    /* Drm */

#define UNCUT_TUREL_STAND   9       /* the row of his animation table for ATTR_ANIMATION, in a loop */

/* His object (morboss) gets one more clip, and the row has it: 1, or 0 for an object that is
 * not as expected. */
int uncut_turel_stand(Drm *d);

#endif
