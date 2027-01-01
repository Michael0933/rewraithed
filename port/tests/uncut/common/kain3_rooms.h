/* Small rooms of the tests' own, for builders/kain3.c and builders/kain3_scenes.c (kain3_rooms.c). They stand for the files
 * that give something to the third Kain fight, and have only what the builder looks for. */
#ifndef REWRAITHED_TEST_KAIN3_ROOMS_H
#define REWRAITHED_TEST_KAIN3_ROOMS_H

/* fresh files */
void make_kain3_rooms(void);

/* Takes a file away (`what` is ".drm" and so on), or spoils one thing in it. 0: the room does not have the thing.
 *
 *  - "marker12", "-1", "event1", "piece0": the object, the scene, the event or the piece of terrain is gone
 *  - "+1": the room has this event already
 *  - "sounds", "sound4900": all sound markers are gone, or one
 *  - "signal": the signal of the load is gone
 *  - "doorway": the first doorway leads to another room
 *  - "stone": the first picture of the room is another one
 *  - "side": the pool has a corner less
 *  - "leaf": the door has another shape
 *  - "effect2": place 2 of an object has another effect
 *  - "stops1": a key of the camera has no time
 *  - "lights": the count of the lights is wrong */
int spoil_kain3_room(const char *unit, const char *what);

/* The builder gets them, by uncut_routes.c: 1, or 0 if it refuses them and makes no file. The three rooms are then here. */
enum { BUILT_ARENA, BUILT_CLIMB, BUILT_HALL, BUILT_ROOMS };
int build_kain3_rooms(void);
extern unsigned char *kain3_built[BUILT_ROOMS];
extern long kain3_size[BUILT_ROOMS];
extern unsigned short *kain3_blocks[2];         /* of the arena and of retreat5, without the header */
extern int kain3_sounds;                        /* how many sfx the arena's bank has */

/* The red copies that the builder makes of pilhost, boshost, prthstr and comblst, and the object as the disc has it, malloc'd */
enum { KAIN3_REDS = 4 };
extern unsigned char *kain3_red[KAIN3_REDS];
extern long kain3_red_size[KAIN3_REDS];
unsigned char *kain3_disc_object(int n, long *size);

void free_kain3_rooms(void);

#define CLIMB_DOORWAY   11      /* in retreat6, to the hall */
#define HALL_FOG    7100        /* where the hall's fog starts. It ends 2000 further */

/* where the test's rooms have what the fight copies */
enum
{
    PANE_FACES = 6,             /* of each window */
    BELL_FACES = 2,
    PASSAGE_PIECES = 3,         /* to retreat5: two walls and the floor */
    SLOPE_FACES = 4,            /* round the dish */
    POOL_FACES = 52             /* of the fountain, in two groups */
};

#endif
