/*
 * -uncut: Raziel's Spirit Glyph cast, as one more keylist of the main
 * disc's raziel.drm (uncut_spirit_cast.c).
 */
#ifndef REWRAITHED_UNCUT_SPIRIT_CAST_H
#define REWRAITHED_UNCUT_SPIRIT_CAST_H

#include <stddef.h>

#include "uncut_forges.h"   /* UncutReadFile, UncutAddFile */

#define UNCUT_RAZIEL_DRM "\\kain2\\object\\raziel\\raziel.drm"

/* The main disc's raziel.drm (readMain) with one more keylist: April's
 * Spirit Glyph cast (its keylist 117), from the April disc's raziel.drm
 * (readApril). Its ID is the main disc's keylist count (230 in Retail and
 * July 14). It gives the patched file to `add` and returns 1, and `report`
 * tells what it made. Otherwise it returns 0 and `report` tells why. */
int uncut_spirit_cast_anim(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                           char *report, size_t reportSize);

#endif
