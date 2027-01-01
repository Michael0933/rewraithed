/*
 * -uncut: the banners of Turel's arena (uncut_turel_banners.c).
 */
#ifndef REWRAITHED_UNCUT_TUREL_BANNERS_H
#define REWRAITHED_UNCUT_TUREL_BANNERS_H

#include "uncut_image.h"    /* Drm */

/* mrlock6 (`arena`) gets two of Turel's banners from pillars9 (`pillars`), and Raziel's
 * scene about them: 1, or 0 for a room that is not as expected. */
int uncut_turel_banners(Drm *arena, Drm *pillars);

#endif
