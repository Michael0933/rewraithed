#ifndef REWRAITHED_UNCUT_SCENE_BLOCK_H
#define REWRAITHED_UNCUT_SCENE_BLOCK_H

#include "common.h"
#include "Game/STREAM.h"

/* -uncut: the frame is about to draw the room `shown`. In the scene of the Pinnacle that can be another one than
 * Raziel's, and then its textures come first (port/src/uncut/uncut_scene_block.c). */
void port_uncut_scene_block(StreamUnit *shown);

#endif
