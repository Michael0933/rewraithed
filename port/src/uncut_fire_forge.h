/*
 * -uncut: the Fire Forge as huba12, in huba18's place (uncut_fire_forge.c).
 */
#ifndef REWRAITHED_UNCUT_FIRE_FORGE_H
#define REWRAITHED_UNCUT_FIRE_FORGE_H

#include <stddef.h>

/* a file of the disc by game path ("\kain2\area\..."): malloc'd, or NULL */
typedef unsigned char *(*UncutReadFile)(void *ctx, const char *path, long *size);

/* a file to serve in its place (copied) */
typedef void (*UncutAddFile)(void *ctx, const char *path, const unsigned char *data, long size);

/* huba12's files and huba11's changed ones, from the disc's: 1, or 0 with
 * why in `report` (on success, what was made) */
int uncut_fire_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

#endif
