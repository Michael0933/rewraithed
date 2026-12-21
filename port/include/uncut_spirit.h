#ifndef PORT_UNCUT_SPIRIT_H
#define PORT_UNCUT_SPIRIT_H

#include "common.h"

/* -uncut: the Spirit Glyph (port/src/uncut_spirit.c) */
#define PORT_SPIRIT_RADIUS 10752
/* April's ring colour (0x00BBGGRR), also the victims' flash */
#define PORT_SPIRIT_COLOR 0x00FF00
#define PORT_SPIRIT_COST 12

/* the glyph menu (GLYPH.c) */
int port_uncut_glyphs(void);
int port_uncut_glyph_step(void);
int port_uncut_glyph_rotation(int glyph);
int port_uncut_slot_glyph(int slot);
int port_uncut_glyph_turn(int glyph, int way);
long port_uncut_spirit_ability(void);

/* the ring (GLYPH.c) */
void port_uncut_spirit_begin(void);
int port_uncut_spirit_radius(void);
long port_uncut_spirit_broadcast(int dist, int old_dist, int radius, int radius_old);

/* the victims (MONMSG.c, MONSTER.c, MONLIB.c, SOUL.c, aluka.c) */
void port_uncut_spirit_hit(Instance *instance, long data);
void port_uncut_spirit_dying(Instance *instance);
int port_uncut_spirit_soul(Instance *instance);
void port_uncut_spirit_body_cleanup(Instance *instance);
int port_uncut_spirit_body_collected(Instance *instance);

/* the cast (RAZIEL.c) */
SAnim *port_uncut_spirit_cast(Instance *player, SAnim *sound, SAnim *sunlight);

#endif
