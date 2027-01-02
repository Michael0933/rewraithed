/*
 * -uncut: the original ending, after the sounding pipes. It has rooms of its own, which the game cannot reach in another way.
 *
 *  - uncut_ending.c makes them all, and adds their files.
 *  - uncut_ending_bridge.c has the scene at the bridge before the Pinnacle, with the tower behind it.
 *  - uncut_ending_views.c has the ten views of vampires beside it.
 *  - uncut_ending_lake.c has the scene at the Lake of the Dead.
 *  - uncut_ending_play.c is the part that runs in play.
 */
#ifndef REWRAITHED_UNCUT_ENDING_H
#define REWRAITHED_UNCUT_ENDING_H

#include "uncut_stage.h"

#define ENDING_BRIDGE   "ending1"
#define ENDING_TOWER    "ending2"
#define ENDING_LAKE     "ending3"
#define ENDING_VIEW     "endview"   /* the name of a view, before its number from 1 on */
#define ENDING_ROOMS    3
#define ENDING_VIEWS    10

/* UniqueIDs. A save marks the dead up to 6655 only, so nobody's death here is written down */
#define ENDING_VIEW_ID  7909
#define ENDING_THING_ID 7989
#define ENDING_LAKE_ID  8057
#define ENDING_LAKE_CAMERA 8101     /* the path of the first camera, and then that of what it looks at */
#define ENDING_BRIDGE_ID 8130
#define ENDING_BRIDGE_CAMERA 8143   /* the same */
#define ENDING_PIPE_ID  8155        /* 3 for each web: where he stands, and the camera (uncut_cathedral_pipes.c) */
#define ENDING_RUMBLE_ID 8182       /* one for each room with a web */

#define ENDING_WHISTLE  247         /* sfx of the disc: the steam of cathy38, which the pipes have, */
#define ENDING_DEEP     275         /* and the rumble of pillars9 */
#define DEEP_PITCH      -70

/* What a script of the ending asks for with <object> .DESTROY. The numbers go on after those of uncut_spirit.h */
enum
{
    ENDING_SHATTERS = 271,      /* a vampire holds his ears and goes to pieces, as from the Sound Glyph. He leaves no soul */
    ENDING_CARRIES,             /* the object carries Raziel: he is where it is, and turns as it does */
    ENDING_LETS_GO,             /* of Raziel, and the next ones too: nothing carries him any more */
    ENDING_HANGS, ENDING_STANDS,    /* no floor moves him, and the clip moves him itself. Then as before */
    ENDING_LEAVES, ENDING_COMES,    /* he and what he holds are not drawn. Then they are again */
    ENDING_DARK, ENDING_LIT,        /* the Reaver lights no wall, and then it does */
    ENDING_NEARS,               /* the bridge comes into memory, and he has the Reaver */
    ENDING_LIGHTS,              /* his room gets more light */
    ENDING_LAKE_NEARS,          /* the Lake comes into memory */
    ENDING_TO_BRIDGE, ENDING_TO_LAKE    /* he goes to that room */
};

#define RAZIEL_ASKS(n)  PLAYER, ATTR(ATTR_DESTROY), NUM(n), SET

#define HOLDS_HIM       PLAYER, ATTR(ATTR_STOPCONTROL), END, PLAYER, ATTR(ATTR_SETACTION), NUM(3), SET
#define ENDING_CARRIER  "walsoul"       /* an object that nobody sees without an effect. A marker has no instance that moves */

/* The rooms of the ending become rooms of the game: 1, or 0 */
int uncut_ending(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);
int ending_made(void);

/* room `i` of ENDING_ROOMS + ENDING_VIEWS */
void ending_room_name(int i, char *name, size_t size);

/* The scene of each room, in its copy. `steamSounds` are those of the disc's cathy38, and `rumbleSounds` those of its pillars9. 1, or 0 */
int ending_bridge(Drm *d, Bank *sounds, const Bank *steamSounds, const Bank *rumbleSounds);
int ending_lake(Drm *d);

/* View `i` of the room, which ending_view_room names. `guests` is the room that lends its vampires, or the room itself. 1, or 0. */
int ending_view(Drm *d, Drm *room, Drm *guests, int i);
const char *ending_view_room(int i, const char **guests);

/* The bridge's event, and the variable that starts the actions of view `i`. It is i + 1 for a tick, PICTURE_LEAD ticks before one
 * sees the view */
#define ENDING_EVENT    1
#define ENDING_STATE    VARIABLE(EVENT_NO(ENDING_EVENT), 0)
#define ENDING_PICTURE  VARIABLE(EVENT_NO(ENDING_EVENT), 1)
#define PICTURE_LEAD    24
#define ENDING_LINE     VARIABLE(EVENT_NO(ENDING_EVENT), 2)     /* of the Lake: 1 starts the Elder God's line */
#define ENDING_DOORWAY  120     /* of the bridge, to the first view. Nothing shows it */

int ending_view_ticks(int i);
void ending_view_actions(Stage *s, int cries);
Setup ending_view_cut(Stage *s, int i);

/* The cries of the vampires and the sound of their end: three sound markers from `id` on */
void ending_cries(Drm *d, int id, const short at[3]);

#endif
