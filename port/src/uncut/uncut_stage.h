/*
 * -uncut: a scene of a level builder, written step by step (uncut_stage.c).
 *
 * In the words of a stage an object has its UniqueID as its number. What has no
 * UniqueID has one of the numbers below. The stage puts it into the event's list.
 */
#ifndef REWRAITHED_UNCUT_STAGE_H
#define REWRAITHED_UNCUT_STAGE_H

#include "uncut_script.h"

#define EVENT_NO(n)     (10000 + (n))   /* an event of the room */
#define GROUP_NO(n)     (12000 + (n))   /* a terrain group */
#define SIGNAL_NO(n)    (14000 + (n))
#define EVENT_THERE(n)  (16000 + (n))   /* an event of the room `there` */
#define THIS_ROOM       18000           /* the room itself, for ATTR_INUNIT and its fog */
#define ROOM_THERE      20000           /* and the room `there` */
#define OBJECT_THERE(id)    (22000 + (id))  /* the object with that UniqueID in the room `there` */
#define STAGE_RAZIEL    0               /* the player, for the functions that take an actor */

#define ROOM_LOADS      SIGNAL_NO(-4)
#define ROOM_LOADED     OBJ(ROOM_LOADS), ATTR(ATTR_CROSSED), END        /* a condition */

#define STAGE_WORDS     4500
#define PATH_KEYS       16

typedef struct
{
    Drm *d;
    long there;                 /* the unit of EVENT_THERE, ROOM_THERE and OBJECT_THERE */
    long ev;                    /* the event that gets the scene */
    int left;                   /* how many objects are to come */
    int id, num;                /* of the next path */
    int soft;                   /* 1: a camera's path starts and ends at speed 0, as on the disc */
    short w[STAGE_WORDS];
    int n;
} Stage;

/* The room gets `objects` more objects. The paths have the UniqueIDs from `id` on, and are campaths from `num` on */
void stage_open(Stage *s, Drm *d, int objects, int id, int num);

/* 1 if all objects are there, and nothing was refused */
int stage_close(Stage *s);

/* --- objects --- */

/* a new object at `at` that looks to `turn`, of 4096: its intro */
long stage_put(Stage *s, int id, const char *name, int num, const short at[3], int turn);

/* a copy of the object `name`, `num` of another room, as object `newNum`: its intro */
long stage_take(Stage *s, Drm *from, const char *name, int num, int id, int newNum, const short at[3], int turn);

/* The markers `num` and after it. Each stands at `at` and looks at `to` */
typedef struct
{
    int id;
    const short *at, *to;
} StageMarker;

void stage_markers(Stage *s, int num, const StageMarker *marker, int markers);

/* A sound marker with at most 4 sounds of the room's bank. A script starts them, and one hears them everywhere */
typedef struct
{
    short sfx, pitch, volume;
} StageSound;

void stage_sounds(Drm *d, long id, const short at[3], const StageSound *sound, int sounds);

/* A sound of a marker, from tick `from` on */
typedef struct
{
    short marker, sound, from;
} StageStart;

/* The scene starts the sounds from its tick `now` on, and each one again and again until tick `to`. A sound that gets no voice stays
 * silent, and so does one in the first frame of a room. One that plays already does not change (SOUND_StartInstanceSound). */
void stage_keep_sounding(Stage *s, int *now, int to, const StageStart *start, int starts);

/* the nearest whole number */
int stage_round(double v);

/* the turn of an object at `at` that looks at `to` */
int stage_turn(const short at[3], const short to[3]);

/* a new object that moves along a path */
void stage_way(Stage *s, int id, const char *name, int num, const PathKey *key, long flags);

/* a path for a camera. The last key has 0 frames. Its UniqueID */
int stage_path(Stage *s, const PathKey *key);

/* The keys of `campath` `num` of another room, turned as `turn` has it. 1, or 0 for no such path */
int stage_keys(Drm *from, int num, const Turn *turn, PathKey key[PATH_KEYS]);

/* A set-up: the paths of the camera, and of what it looks at. A scene can cut to it more than one time */
typedef struct
{
    int eye, target;
} Setup;

Setup stage_setup(Stage *s, const PathKey *eye, const PathKey *target);

/* the set-up of another room's campaths `eye` and `target`, as stage_keys has them */
Setup stage_setup_of(Stage *s, Drm *from, int eye, int target, const Turn *turn);

/* --- a scene --- */

/* The next words are for the event `number`, which is new if the room does not have it */
void stage_event(Stage *s, int number);

/* The words since the last call become one more action of the event, with its condition (NULL for none) */
void stage_done(Stage *s, const short *condition, int words);

/* Another condition for an action that the event has */
void stage_when(Stage *s, int action, const short *condition, int words);

void stage_words(Stage *s, const short *w, int n);

/* The pieces join the scene, with blocks of an action of the disc room's event `number`. The `object` of a part is
 * its number in the stage. */
void stage_pieces(Stage *s, Drm *disc, int number, int action, const Part *part, int parts, const Piece *piece, int pieces);

#define WORDS(s, ...) \
    do \
    { \
        const short w_[] = { __VA_ARGS__ }; \
        stage_words(s, w_, COUNT(w_)); \
    } while (0)
#define ACTION(s)       stage_done(s, NULL, 0)
#define ACTION_IF(s, ...) \
    do \
    { \
        const short if_[] = { IF, __VA_ARGS__, ENDIF }; \
        stage_done(s, if_, COUNT(if_)); \
    } while (0)

#define WAIT(s, n)      WORDS(s, TIMER(n))
#define SAY(s, n)       WORDS(s, VOICE(n))
#define SAID(s)         WORDS(s, GAME, ATTR(ATTR_WAITFORVOICEDONE), END)

/* The scene waits until its tick `at`. `now` is the tick where the words are */
void stage_until(Stage *s, int *now, int at);

/* the picture is cut to the set-up, or to a new one of the two paths */
void stage_cut(Stage *s, Setup c);
void stage_shot(Stage *s, const PathKey *eye, const PathKey *target);

/* The fog of the room, for a shot that is longer than it, and the room's own again */
void stage_fog(Stage *s, int near_z, int far_z);
void stage_fog_back(Stage *s);

/* a cut to a camera that looks at an actor */
void stage_follow(Stage *s, int eye, int who);

/* The actor plays a clip of the object `host`, or his own for 0. `how` is ATTR_PLAY or ATTR_PLAYLOOP */
void stage_clip(Stage *s, int who, int host, int clip, int blend, int how);

/* the actor stands where the marker is, and looks as it does */
void stage_stand(Stage *s, int who, int marker);

/* --- pieces of a scene --- */

#define LOOKS_AHEAD     PLAYER, ATTR(ATTR_STOPLOOKAT), NUM(1), SET
#define WALKS_TO(o)     PLAYER, ATTR(ATTR_MOVETOPOS), OBJ(o), ATTR(ATTR_POSITION), SET
/* He is put at `from` and walks from there. After a cut one does not see that he goes back, as in pillars9 */
#define WALKS_ON(from, to)  PLAYER, ATTR(ATTR_SETPOSITION), OBJ(from), ATTR(ATTR_POSITION), SET, WALKS_TO(to)
#define LOOKS_AT(o)     PLAYER, ATTR(ATTR_LOOKAT), OBJ(o), ATTR(ATTR_POSITION), SET

/* The camera goes back to him, and he goes on. A scene can turn the camera between the two */
#define CAMERA_GOES_BACK    CAMERA(ATTR_SETFOCUS), PLAYER, SET, CAMERA(ATTR_RESTOREMODE), END
#define RAZIEL_GOES_ON \
    TIMER(5), GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, PLAYER, ATTR(ATTR_STOPLOOKAT), END, PLAYER, ATTR(ATTR_STARTCONTROL), END
#define FREES_RAZIEL    CAMERA_GOES_BACK, RAZIEL_GOES_ON

#define SHOW(o)         OBJ(o), ATTR(ATTR_UNHIDE), END
#define GONE(o)         OBJ(o), ATTR(ATTR_HIDE), END
#define EFFECT(o, n)    OBJ(o), ATTR(ATTR_STARTEFFECT), NUM(n), SET
#define PIECE(o, n)     OBJ(o), ATTR(ATTR_SETPIECE), NUM(n), SET
#define SHAKES(n, m)    CAMERA(ATTR_SHAKE), n, m, END
#define SPECIAL(o, n)   OBJ(o), ATTR(ATTR_SPECIALINFO), NUM(n), 32, END         /* one bit of what the object answers */

/* `var` is a VARIABLE(event, number), or a name for one. No `...`: Visual Studio hands it to the next macro as one argument */
#define IS(var, n)          var, NUM(n), AND
#define BECOMES(var, n)     var, NUM(n), SET
#define IS_LESS(var, n)     var, NUM(n), LESS

/* conditions */
#define HE_IS_HERE          PLAYER, ATTR(ATTR_INUNIT), OBJ(THIS_ROOM), AND
#define IN_BOX(o, x, y, z)  OBJ(o), ATTR(ATTR_POSITION), ATTR(ATTR_BOX), x, y, z
#define RAZIEL_IN(o, x, y, z)   IN_BOX(o, x, y, z), PLAYER, ATTR(ATTR_POSITION), AND
#define ANSWERS(o, a)   OBJ(o), ATTR(a), NUM(1), AND
#define HAS_ABILITY(n)  PLAYER, ATTR(ATTR_ABILITY), NUM(n), AND

#endif
