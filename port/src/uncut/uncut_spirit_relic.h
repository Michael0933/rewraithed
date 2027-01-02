/*
 * -uncut: the Spirit Glyph's pickup as a finished relic (uncut_spirit_relic.c).
 */
#ifndef REWRAITHED_UNCUT_SPIRIT_RELIC_H
#define REWRAITHED_UNCUT_SPIRIT_RELIC_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

#define UNCUT_ISPIRIT_DRM   "\\kain2\\object\\ispirit\\ispirit.drm"
#define UNCUT_ISPIRIT_CRM   "\\kain2\\object\\ispirit\\ispirit.crm"
#define UNCUT_PARTICLE_DRM  "\\kain2\\object\\particle\\particle.drm"

#define SPIRIT_SKIN_SIDE    512

/* The relic's object and its picture, from the disc's six relics (readMain). The sign is in `skin`,
 * the Remaster's picture of this relic (RGBA, SPIRIT_SKIN_SIDE each way). If that is NULL, it is
 * April's icon (readApril). It gives both files to `add` and returns 1. Otherwise it returns 0, and
 * `report` tells why. */
int uncut_spirit_relic(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                       const unsigned char *skin, char *report, size_t reportSize);

/* The disc's effects (readMain) with the relic's sparks, from April's */
int uncut_spirit_sparks(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                        char *report, size_t reportSize);

#endif
