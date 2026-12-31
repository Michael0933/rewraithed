/*
 * Legacy of Kain: Defiance Remastered's Cathedral Pinnacle (its level
 * CATHY56A, the Soul Reaver unit cut as cathy56) as a Lost Level.
 *
 * The launcher finds the Defiance Remaster in Steam's libraries, or asks for
 * its folder (Load Lost Levels, and Play with -uncut). It converts that one
 * level: its terrain (every face, 1:1: Defiance's units are Soul Reaver's),
 * its 63 textures (DXT1, made 4-bit with 16-colour tables) and new BSP
 * trees, in a copy of the disc's cathy55 emptied of its geometry, portals
 * and objects (its lights, fog and sounds stay). Raziel starts on the main
 * floor ring. It is lost\kain2\area\cathy\bin\cathy56.drm
 * and .crm, borrowing cathy55's bigfile directory (lost\units.txt).
 */
#ifndef REWRAITHED_DEFIANCE_LEVEL_H
#define REWRAITHED_DEFIANCE_LEVEL_H

#include <stddef.h>

#define DEFIANCE_UNIT   "cathy56"
#define DEFIANCE_HOST   "cathy55"

/* The Defiance Remaster's folder (with bigfile.x64.dat), from Steam's
 * libraries: 1 and the folder, 0 if it isn't installed. */
int defiance_find(char *out, size_t size);

/* 1 if `folder` is the Defiance Remaster's: `out` gets it, as from defiance_find */
int defiance_check(const char *folder, char *out, size_t size);

/* 1 if the level is converted already (its files in the lost folder, its
 * line in lost\units.txt). -uncut requires it (port/src/pc_main.c). */
int defiance_converted(void);

/* Converts the level from the Defiance Remaster in `folder` into the lost
 * folder, the retail disc in the disc folder giving cathy55 to build it in,
 * and adds its line to lost\units.txt if it isn't there. 1 when done, else 0
 * and what went wrong. */
int defiance_convert(const char *folder, char *error, size_t errorSize);

#endif
