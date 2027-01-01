#ifndef PORT_UNCUT_LAST_RUSH_H
#define PORT_UNCUT_LAST_RUSH_H

#include "common.h"

/* -uncut: vampires hunt Raziel until the organ of the Pinnacle sounds (port/src/uncut/uncut_last_rush.c) */

/* STREAM_FinishLoad (STREAM.c), before the objects of the room load */
void port_last_rush_load(StreamUnit *unit);

/* INSTANCE_IntroduceSavedInstanceWithIntro (INSTANCE.c): as port_citadel_forgets (uncut_daylight.h) */
int port_last_rush_forgets(SavedIntroWithIntro *saved, Intro *intro, int *deleted);

/* MONAPI_ProcessGenerator (MONAPI.c): 1 if the dead monster of this entry comes back now. `time` is the game's clock for it.
 * In the Pinnacle another vampire can get the entry. */
int port_last_rush_returns(MONAPI_Regenerator *regen, unsigned long time);

/* The same function, each frame: those who came back hunt Raziel, and the souls of the dead fly into the Reaver.
 * All burn when the organ sounds. */
void port_last_rush_frame(void);

#endif
