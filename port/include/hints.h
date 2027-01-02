#ifndef REWRAITHED_HINTS_H
#define REWRAITHED_HINTS_H

#include "common.h"

/* The port's own hints, after those of the disc, which has 0 to 53 (port/src/hints.c). The option "hints" turns
 * them off. */
enum { HINT_NONE = -1, HINT_SACRIFICE = 100, HINT_POSSESS, HINT_IMBUE };

/* GAMEPAD_Process (GAMEPAD.c): one frame */
void port_hint_frame(void);

/* A scene takes Raziel (port_uncut_cutscene): the hint at a forge goes at once */
void port_hint_scene(void);

/* EVENT_ProcessHints (EVENT.c): the words of the hint. `text` is the disc's */
const char *port_hint_text(const char *text);

/* marker 1 of a room, or NULL */
const Intro *port_hint_marker(const Level *level);

/* 1 in the place where the button works: near marker 1 */
int port_hint_at_marker(const Level *level, const Instance *instance);

#endif
