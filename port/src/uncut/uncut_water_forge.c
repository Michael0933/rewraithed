/*
 * -uncut: the Water Forge's scene (aluka47) ends sooner when nobody speaks, and the second part of
 * the forge's music starts with Raziel's strike. The button works as at the other forges (fit_forge_press).
 *
 * Load Lost Levels makes the room. Its scene is as long as the Elder God's line (lost_levels.c,
 * forge_voice), and does not tell the music of the strike. This file changes a copy of the room as
 * the other forges' (time_forge_scene).
 *
 * Called from uncut_files.c at start-up.
 */
#include <stdio.h>

#include "uncut_forges.h"

static int fit_water_forge(Drm *d)
{
    return time_forge_scene(d) && fit_forge_press(d);
}

int uncut_water_forge(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    const int made = change_unit(read, add, ctx, "aluka47", fit_water_forge);

    snprintf(report, reportSize, made ? "its scene and its button are as the others'" : "the Lost Levels' aluka47 is not as expected (Load Lost Levels makes it)");

    return made;
}
