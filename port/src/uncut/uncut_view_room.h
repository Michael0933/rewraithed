/*
 * -uncut: a view, a room of its own that has only the walls that the cameras of a scene see (uncut_view_room.c).
 */
#ifndef REWRAITHED_UNCUT_VIEW_ROOM_H
#define REWRAITHED_UNCUT_VIEW_ROOM_H

#include "uncut_stage.h"

/* a way of the camera, in the room's own coordinates */
typedef struct
{
    short eye[2][3], aim[2][3];
} View;

#define VIEW_WAYS       3

typedef struct
{
    View way[VIEW_WAYS];
    short light[VIEW_WAYS];     /* in percent. A corner has that of the first way that sees it */
    int ways;
    short at[3];                /* where the first camera is in the scene's room. So a view fits into 16 bits */
    int solid;                  /* 1: a monster stands on its floor. Else nobody meets its walls */
    double wide, high;          /* what belongs to the picture, one unit away: half of its width and height, and a little more */
} ViewPlan;

/* `d` becomes the view `name` of `room`, without objects. It has the lights of the room, and a far fog. 1, or 0 for a room that is not
 * as expected. */
int view_room(Drm *d, Drm *room, const char *name, const ViewPlan *p);

/* 1 if a camera of the plan sees the point of the room */
int view_sees(const ViewPlan *p, const short at[3]);

/* a point of the room, in its view */
void view_place(const ViewPlan *p, const short at[3], short to[3]);

/* the light of a corner (get_light), brighter in the material realm, with its own colour */
void view_light(int light[6], int percent);

/* the paths of the camera for a way */
Setup view_setup(Stage *s, const ViewPlan *p, int way, int ticks);

#endif
