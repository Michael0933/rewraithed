#ifndef PORT_UNCUT_SACRIFICE_H
#define PORT_UNCUT_SACRIFICE_H

#include "common.h"

/* -uncut: Raziel gives an enemy that he possesses to the Spirit Glyph's altar or to the Spirit Forge
 * (port/src/uncut/uncut_sacrifice.c). The variables of event 1 of the two rooms: */
#define PLACE_DONE      0       /* the glyph is there, or the forge was used */
#define PLACE_VICTIM    1       /* VICTIM(number of the enemy's intro) from the press on */
#define PLACE_SOUL      2       /* the victim's soul waits at the forge */
#define PLACE_TAKEN     3       /* Raziel has taken the glyph. The music reads it too (music_change.c) */

#define VICTIM(num)     ((num) + 1)

/* One frame of the enemy that he possesses (NULL: he is in his own body). `pressed`: Attack. 1 for a
 * press that gives the enemy to the place */
int port_uncut_sacrifice(Instance *monster, int pressed);

/* INSTANCE_Introduced (INSTANCE.c), for an enemy that died before: 1 when its place still needs it, so that
 * nobody can lose the glyph or the forge. Also in saves from before the sacrifice */
int port_uncut_victim_returns(const Intro *intro, long unit);

/* One frame. The Priestess' hall tells how to possess an enemy, until `possesses` was 1 there. */
void port_uncut_possession_hint(int possesses);

/* EVENT_ProcessHints (EVENT.c): the words of the hint. `text` is the disc's */
const char *port_uncut_hint_text(const char *text);

#endif
