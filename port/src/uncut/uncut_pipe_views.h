/*
 * -uncut: the views of the Cathedral's rooms (uncut_pipe_views.c). The scene of the Pinnacle shows them
 * (uncut_pinnacle_scene.c). The Pinnacle has their sounds (uncut_pinnacle_pipes.c).
 */
#ifndef REWRAITHED_UNCUT_PIPE_VIEWS_H
#define REWRAITHED_UNCUT_PIPE_VIEWS_H

#include "uncut_cathedral.h"

#define PIPE_VIEW       "pipes" /* the name of a view, before its number from 1 on */
#define PIPE_ROOMS      7
#define VIEW_DOORWAY    110     /* the Pinnacle's doorway to the first view. Nothing shows it */
#define VIEW_TICKS      48      /* the camera's way in a room, */
#define IN_PIPE_TICKS   60      /* and in a pipe */

/* UniqueIDs. The camera's path number `way` of view `room`, and after it that of its target. Way 0 shows the room, and the others
 * its pipes. */
#define VIEW_WEB_ID         7610
#define VIEW_CAMERA(room, way)  (VIEW_WEB_ID + CATHEDRAL_WEBS + 2 * (3 * (room) + (way)))

/* The views become rooms of the game: 1, or 0. The Pinnacle asks if they are there. */
int uncut_pipe_views(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);
int pipe_views_made(void);

void pipe_view_name(int room, char *name, size_t size);

/* the place in the Pinnacle where one hears the pipe with web `web` in its view */
void pipe_view_sound(int web, short at[3]);

/* How many webs view `room` has. `web` gets the first one's place in the Cathedral's list. */
int pipe_room_webs(int room, int *web);

#endif
