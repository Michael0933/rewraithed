/*
 * -uncut: the Sunlight Forge as forge6, in bonus1's place (uncut_sunlight_forge.c), the
 * Water Forge's scene, and what the scenes of all forges have in common.
 */
#ifndef REWRAITHED_UNCUT_FORGES_H
#define REWRAITHED_UNCUT_FORGES_H

#include "uncut_image.h"   /* UncutReadFile, UncutAddFile */

/* forge6's files and conecte1's changed ones: 1, or 0 with why in `report` (on
 * success, what was made). The Lost Levels' forge6 is read by its game path too
 * (the caller finds it). */
int uncut_sunlight_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

/* aluka47's file with its scene and its button as the other forges have it (uncut_water_forge.c). `read` finds the Lost Levels' one by its game path */
int uncut_water_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

/* --- the scenes of all forges (uncut_forge_scene.c). Each function returns 1, or 0 for a scene that is not as expected --- */

#define BOWL_PERCENT    67      /* the width of the bowls in the Spirit, the Sunlight and the Sound Forge, of the prototypes' */
#define FORGE_TIME      150     /* from the strike to the scene's end */

/* The scene (event -1) starts the forge's second music with the strike. It ends FORGE_TIME after
 * that, or with the forges' line. */
int time_forge_scene(Drm *d);

/* For a scene of a prototype: the same, and it says the line and gives the reaver `ability`. The
 * event that starts it (1) gave the reaver before the scene. Now it asks for the Soul Reaver and
 * the material realm. */
int fit_forge_scene(Drm *d, int ability);

/* The button works at 320 from marker 1, and only with full health. Without this the reach is 160, and a small bowl holds him
 * further away than that. The hint asks for the same (uncut_sacrifice.c) */
int fit_forge_press(Drm *d);

/* --- the smaller bowl (uncut_forge_bowl.c). Each function returns 1, or 0 for a room without the bowl or its step --- */

/* A bowl of the Lost Levels on its step. The heights are from the middle of the bowl's floor */
typedef struct
{
    short middle[3];
    short percent[3];           /* of their distance from the middle: the edge of the step's top, the middle of its side, its foot */
    short foot, floor;          /* the foot of the step is a little under the hall's floor */
} ForgeBowl;

int fit_forge_bowl(Drm *d, const ForgeBowl *b);

/* The step gets a slope, and the floors end where stone stands on them. `scratch` is as in cut_floor */
int fit_forge_floors(Drm *d, Drm *scratch, const ForgeBowl *b);

#endif
