/* -uncut: a walk and a sound bank for the Priestess' object (uncut_priestess_object.c). */
#ifndef REWRAITHED_UNCUT_PRIESTESS_OBJECT_H
#define REWRAITHED_UNCUT_PRIESTESS_OBJECT_H

#include <stddef.h>

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

#define UNCUT_PRIESTS_DRM "\\kain2\\object\\priests\\priests.drm"
#define UNCUT_PRIESTS_SNF "\\kain2\\sfx\\object\\priests\\priests.snf"
#define UNCUT_PRIESTS_SMF "\\kain2\\sfx\\object\\priests\\priests.smf"
#define UNCUT_HUMAN_DRM "\\kain2\\object\\human\\human.drm"

/* The Lost Levels' priests.drm with a walk and steps goes to `add`, and so does a bank of sounds for it. Returns 1.
 * For a file that is missing or not as expected it returns 0 and adds nothing, and `report` names it. */
int uncut_priestess_object(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

#endif
