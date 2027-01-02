#ifndef PORT_UNCUT_SPIRIT_H
#define PORT_UNCUT_SPIRIT_H

#include "common.h"

/* -uncut: the Spirit Glyph (port/src/uncut/uncut_spirit.c). The time of its ring depends
 * on this range (SPIRIT_RING_TIME). */
#define PORT_SPIRIT_RADIUS 6400
/* April's ring colour (0x00BBGGRR), also the victims' flash */
#define PORT_SPIRIT_COLOR 0x00FF00
/* Raziel's ability: the bit after those of the seven glyphs */
#define ABILITY_SPIRIT_GLYPH 0x2000000
#define SOUL_OBJECT 9            /* objectAccess: a soul */

/* the glyph menu (GLYPH.c) */
int port_uncut_glyphs(void);
int port_uncut_glyph_step(void);
int port_uncut_glyph_rotation(int glyph);
int port_uncut_slot_glyph(int slot);
int port_uncut_glyph_turn(int glyph, int way);
long port_uncut_spirit_ability(void);

/* The ability that a pickup gives (UpdateEngagementList, SENSES.c). `ability` is
 * that of the pickup's own number. */
unsigned long port_uncut_spirit_pickup(Instance *instance, unsigned long ability);

/* the ring (GLYPH.c) */
void port_uncut_spirit_begin(void);
int port_uncut_spirit_radius(void);
long port_uncut_spirit_broadcast(int dist, int old_dist, int radius, int radius_old);

/* the victims (MONMSG.c, MONSTER.c, MONLIB.c, SOUL.c, aluka.c) */
void port_uncut_spirit_hit(Instance *instance, long data);
void port_uncut_spirit_reaver(Instance *instance);
void port_uncut_spirit_dying(Instance *instance);
int port_uncut_spirit_soul(Instance *instance);
/* A soul in the material realm has faded, and turns spectral. 1: it is gone, and so is its body */
int port_uncut_soul_ends(Instance *soul);
void port_uncut_spirit_touch(Instance *soul);
/* The lit blade draws a free soul in from any distance, and gets no element from it. The soul can be one that has faded
 * into the spectral realm, or one whose body is gone. */
void port_uncut_spirit_draw(Instance *soul);
/* A free soul goes up and fades, and nobody gets anything of it. Its body dissolves at once. */
void port_uncut_spirit_rise(Instance *soul);
void port_uncut_spirit_body_cleanup(Instance *instance);
int port_uncut_spirit_body_collected(Instance *instance);

/* What a room's script asks for with <object> .DESTROY. The game has 256 to 264, its nine deaths. */
#define SPIRIT_DEATH    265     /* the enemy dies as by the glyph, but its glow has no end. It leaves no soul */
#define SPIRIT_WAITS    266     /* the room's own soul stays in its place, in the material realm. Also in each frame */
#define SPIRIT_TO_BLADE 267     /* it flies into the blade. It goes when the blade is not lit */
#define SPIRIT_PRAYS    268     /* a human kneels and prays, the Skinner crouches */
#define SPIRIT_GONE     269     /* the forge was used: its soul goes, but not the one that waits or flies. Also in each frame */
#define SPIRIT_RINGS    270     /* two green rings close on the soul */

/* EVENT.c: 1 when `number` was one of these */
int port_uncut_spirit_script(Instance *instance, long number);

/* the Reaver in Raziel's hand in the material realm, or NULL when its blade is not lit */
const Instance *port_uncut_lit_blade(void);

/* the Reaver, lit or not. NULL before he has it */
Instance *port_uncut_blade(void);

/* the cast (RAZIEL.c) */
SAnim *port_uncut_spirit_cast(Instance *player, SAnim *sound, SAnim *sunlight);

#endif
