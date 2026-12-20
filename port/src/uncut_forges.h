/*
 * -uncut: the Fire Forge as huba12, in huba18's place, and the Sunlight
 * Forge as forge6, in bonus1's place (uncut_forges.c).
 */
#ifndef REWRAITHED_UNCUT_FORGES_H
#define REWRAITHED_UNCUT_FORGES_H

#include <stddef.h>

/* a file of the disc by game path ("\kain2\area\..."): malloc'd, or NULL */
typedef unsigned char *(*UncutReadFile)(void *ctx, const char *path, long *size);

/* a file to serve in its place (copied) */
typedef void (*UncutAddFile)(void *ctx, const char *path, const unsigned char *data, long size);

/* huba12's files and huba11's changed ones, from the disc's: 1, or 0 with
 * why in `report` (on success, what was made) */
int uncut_fire_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

/* forge6's files and conecte1's changed ones, as uncut_fire_forge; the
 * Lost Levels' forge6 is read by its game path too (the caller finds it) */
int uncut_sunlight_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

/* huba16's health upgrade (healthu, on its ledge) and its scene, as
 * uncut_fire_forge */
int uncut_huba16(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

#endif
