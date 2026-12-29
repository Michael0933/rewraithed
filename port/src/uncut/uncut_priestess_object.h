/*
 * -uncut: a walk and a sound bank for the Priestess' object (uncut_priestess_object.c).
 */
#ifndef REWRAITHED_UNCUT_PRIESTESS_OBJECT_H
#define REWRAITHED_UNCUT_PRIESTESS_OBJECT_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

#define UNCUT_PRIESTS_DRM "\\kain2\\object\\priests\\priests.drm"
#define UNCUT_PRIESTS_SNF "\\kain2\\sfx\\object\\priests\\priests.snf"
#define UNCUT_PRIESTS_SMF "\\kain2\\sfx\\object\\priests\\priests.smf"
#define UNCUT_HUMAN_DRM "\\kain2\\object\\human\\human.drm"

/* The Lost Levels' priests.drm with the walk of the disc's human.drm goes to `add`, and
 * a bank with sounds of Kain and a villager. Returns 1, or 0 for files that are not as
 * expected. `report` tells which. */
int uncut_priestess_object(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

#endif
