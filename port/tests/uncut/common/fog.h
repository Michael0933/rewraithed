/* The fog of a level: in the material realm, in the spectral one, in the water, and what the game holds for a shift. */
#ifndef REWRAITHED_TEST_FOG_H
#define REWRAITHED_TEST_FOG_H

#include "../../common/check.h"
#include "Game/STREAM.h"

/* where the level's four fogs start and end */
static void check_fog(const Level *level, int near, int far)
{
    CHECK((level->fogNear == near) && (level->spectralFogNear == near) && (level->waterFogNear == near) && (level->holdFogNear == near));
    CHECK((level->fogFar == far) && (level->spectralFogFar == far) && (level->waterFogFar == far) && (level->holdFogFar == far));
}

#endif
