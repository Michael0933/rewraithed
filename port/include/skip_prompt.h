/* The prompt "skip" at the top of a scene (port/src/skip_prompt.c). */
#ifndef REWRAITHED_SKIP_PROMPT_H
#define REWRAITHED_SKIP_PROMPT_H

#define SKIP_HOLD_MS    1000    /* how long Cross is held to skip */

/* before each frame is drawn (cutscene_hooks.c). scene: 1 in a scene that Cross skips. held: for how many ms Cross is held in it */
void port_skip_prompt_draw(int scene, int held);

#endif
