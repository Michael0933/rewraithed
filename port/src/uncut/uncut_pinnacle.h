/*
 * -uncut: the way over the bridge (uncut_pinnacle.c), and the walls of its rooms (uncut_pinnacle_walls.c). Then the
 * pipes that end it (uncut_pinnacle_pipes.c), and the scene of its valve (uncut_pinnacle_scene.c). The scene on the
 * bridge is in uncut_pinnacle_view.c.
 */
#ifndef REWRAITHED_UNCUT_PINNACLE_H
#define REWRAITHED_UNCUT_PINNACLE_H

#include "uncut_cathedral.h"
#include "uncut_routes.h"
#include "uncut_stage.h"

/* the files of the way, in the order of its list */
enum
{
    TREAT14, CATHY56, CATHY63, CATHY55,
    APRIL_CATHY55,              /* for the corridor behind Zephon */
    CATHY36, CATHY38, SKINNR14, /* the disc's, for the wind of the pit, the pipes and a stone that moves */
    CATHY1,                     /* the disc's courtyard, for the wind on the bridge */
    CATHY8, CATHY19, CATHY65,   /* finished rooms, which give pictures */
    WEB, SPHINCB,               /* April's objects, */
    APRIL_CATHY8,               /* and the sound of a burning web */
    PINNACLE_FILES
};

/* the same rooms as ImageMove has them */
#define BRIDGE          (1 << TREAT14)
#define PEAK            (1 << CATHY56)
#define TUNNEL          (1 << CATHY63)
#define NEST            (1 << CATHY55)
#define APRIL_NEST      (1 << APRIL_CATHY55)
#define NAVE            (1 << CATHY8)
#define VAULT           (1 << CATHY19)
#define CELLAR          (1 << CATHY65)

/* the terrain groups of cathy56: its place in the list is its number */
enum { PIPE_GROUP = 1, PIPES = ORGAN_PIPES, DOOR_GROUP = 6 };

/* Another room asks for variable 0 of these two events of cathy56 (uncut_cathedral.h) */
#define SOUNDED         VARIABLE(EVENT_NO(PINNACLE_END), 0)

#define STARTED         VARIABLE(EVENT_NO(PINNACLE_EVENT), 0)
#define SCENE           VARIABLE(EVENT_NO(PINNACLE_EVENT), 1)
/* The state of this visit. The four that come (COME, COMES) start other actions, and are there for a tick */
enum
{
    NO_SCENE, SCENE_STARTS,     /* the pipes are silent */
    VAMPIRES_COME,              /* the pipes sound too */
    SCENE_GOES_ON,
    LINE_COMES,                 /* the line starts */
    LINE_GOES_ON,
    VIEWS_COME,                 /* the rooms of the Cathedral */
    VIEWS_GO_ON,
    COMES_BACK,                 /* he comes into the room after the scene */
    SCENE_OVER
};

/* UniqueIDs, beside VAMPIRE_ID */
#define DUST_ID         7406    /* one in front of each tunnel of the pit */
#define NICHE_VALVE_ID  7670
#define SCENE_WIND_ID   7671    /* one hears it in each room of the scene */
#define DOOR_STONE_ID   7672
#define VIEW_SOUND_ID   7673    /* of each pipe of the Cathedral, in its view */

#define PIT_TUNNELS     3
#define FLOOR_Z         -2872
#define DOOR_DROP       -1800   /* the round door is free after 1,576, and then it is under the floor of the tunnel */
#define DOOR_TIME       100     /* frames. Stone goes 13 to 20 a frame on the disc */
#define BOTH_SOUNDS(o, a)       SOUND(o, 0, a), END, SOUND(o, 1, a), END
#define MOVES(group, by, time)  OBJ(GROUP_NO(group)), ATTR(ATTR_MOVEZ), by, time, END
#define HOLDS_ALL       HOLDS_RAZIEL, GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END
#define FREES_ALL \
    CAMERA(ATTR_RESTOREMODE), END, GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, \
    PLAYER, ATTR(ATTR_STARTCONTROL), END

/* The webs, the wind, the pipes and the round door of cathy56, with their objects and sounds.
 * NULL, or what is not as expected. */
const char *pinnacle_pipes(Drm *level, Bank *sounds);

/* The scene of the valve in the niche: it starts the pipes, the vampires come, and the round door opens. `bridge` is
 * treat14. Call it after pinnacle_pipes. 1, or 0. */
int pinnacle_scene(Drm *d, Drm *bridge);

/* Raziel looks up at the tower when he comes to the bridge, and the bridge gets a wind. `sounds` is the bridge's empty
 * bank. `courtyard` is the disc's cathy1, with its sounds. 1, or 0. */
int pinnacle_view(Drm *bridge, Drm *courtyard, Bank *sounds, const Bank *courtyardSounds);

/* Walls, floors and ceilings with the filler picture get those of finished rooms. `move` has the pictures at
 * their new places. 1, or 0 for a room or a picture that is not as expected. */
int pinnacle_walls(Drm *level, const ImageMove *move, int moves);

#endif
