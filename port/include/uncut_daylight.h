#ifndef PORT_UNCUT_DAYLIGHT_H
#define PORT_UNCUT_DAYLIGHT_H

#include "common.h"

/* -uncut: the people of the Human Citadel at night (port/src/uncut/uncut_citadel_night.c). STREAM.c
 * calls the first before the room's objects load. INSTANCE.c asks the second. It answers 1 and sets
 * `*deleted` for a record that it deleted. */
void port_citadel_load(StreamUnit *unit);
int port_citadel_forgets(SavedIntroWithIntro *saved, Intro *intro, int *deleted);

#endif
