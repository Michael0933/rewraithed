/*
 * -uncut: the way over the bridge (uncut_pinnacle.c), the pipes that end it (uncut_pinnacle_pipes.c), and the
 * walls of its rooms (uncut_pinnacle_walls.c).
 */
#ifndef REWRAITHED_UNCUT_PINNACLE_H
#define REWRAITHED_UNCUT_PINNACLE_H

#include "uncut_routes.h"
#include "uncut_script.h"

/* the files of the way, in the order of its list */
enum
{
    TREAT14, CATHY56, CATHY63, CATHY55,
    APRIL_CATHY55,              /* for the corridor behind Zephon */
    CATHY36, CATHY38, SKINNR14, /* the disc's, for the wind, the pipes and a stone that moves */
    CATHY8, CATHY19, CATHY65,   /* finished rooms, which give pictures */
    WEB, SPHINCB,               /* April's objects */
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
enum { PIPE_GROUP = 1, PIPES = 4, DOOR_GROUP = 6 };

#define ENDING          3       /* the event of cathy56 whose variable 0 is 1 when the pipes have sounded */

/* The webs, the wind, the pipes and the round door of cathy56, with their objects and sounds.
 * NULL, or what is not as expected. */
const char *pinnacle_pipes(Drm *level, Bank *sounds);

/* Walls, floors and ceilings with the filler picture get those of finished rooms. `move` has the pictures at
 * their new places. 1, or 0 for a room or a picture that is not as expected. */
int pinnacle_walls(Drm *level, const ImageMove *move, int moves);

#endif
