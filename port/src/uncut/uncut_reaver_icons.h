/*
 * -uncut: April's pictures of the six Reavers in the pause screen, and its icon of
 * the Spirit Glyph (uncut_reaver_icons.c).
 */
#ifndef REWRAITHED_UNCUT_REAVER_ICONS_H
#define REWRAITHED_UNCUT_REAVER_ICONS_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

#define UNCUT_SREAVR_DRM "\\kain2\\object\\sreavr\\sreavr.drm"
#define UNCUT_SREAVR_CRM "\\kain2\\object\\sreavr\\sreavr.crm"
#define UNCUT_GLPHICON_CRM "\\kain2\\object\\glphicon\\glphicon.crm"

/* The disc's sreavr.drm (readMain) with April's picture (readApril) as its second
 * model, and one texture with the picture and the icon. It gives both files to `add` and
 * returns 1. Otherwise it returns 0, and `report` tells why. */
int uncut_reaver_icons(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                       char *report, size_t reportSize);

#endif
