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

/* The same function, each frame. The hunters in Raziel's room learn where he is. The souls of the dead fly into the lit
 * Reaver or rise. All burn when the organ sounds. */
void port_last_rush_frame(void);

/* --- for the blast of a pipe (port/src/uncut/uncut_pipe_blast.c) --- */

int port_last_rush_is_on(void);

/* one of those who hunt him, by the UniqueID. He lives until he starts to die. He dies as by the pipes of cathy38 */
int port_last_rush_is_hunter(long id);
int port_last_rush_lives(const Instance *him);
void port_last_rush_kill(Instance *him);

/* A wall between the two places. One that the game does not draw hides nobody, but the camera stops at it */
int port_last_rush_hides(const Position *from, const Position *to);
int port_last_rush_stops(const Position *from, const Position *to);

#endif
