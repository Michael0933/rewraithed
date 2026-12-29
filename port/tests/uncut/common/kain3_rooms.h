/* The files that the third Kain fight is made from, for builders/kain3.c and
 * builders/kain3_scenes.c: small rooms of the tests' own (kain3_rooms.c). They have only what the builder looks for. */
#ifndef REWRAITHED_TEST_KAIN3_ROOMS_H
#define REWRAITHED_TEST_KAIN3_ROOMS_H

/* fresh files */
void make_kain3_rooms(void);

/* One of them is not there (".drm" and so on), or it lacks one thing: an object ("marker12"), a scene ("-1", "event1"),
 * its sound markers ("sounds"), or a piece of terrain ("piece0"). "+1" is an event that the room has already. "side" takes a corner from the pool, and
 * "signal" the signal of the load. "stops1" is a camera with a key of no time, and "lights" a wrong count. 0 for a room without it. */
int spoil_kain3_room(const char *unit, const char *what);

/* The builder gets them, by uncut_routes.c: 1, or 0 if it refuses them and makes no file. The three rooms are then here. */
enum { BUILT_ARENA, BUILT_CLIMB, BUILT_HALL, BUILT_ROOMS };
int build_kain3_rooms(void);
extern unsigned char *kain3_built[BUILT_ROOMS];
extern long kain3_size[BUILT_ROOMS];
extern unsigned short *kain3_blocks[2];         /* of the arena and of retreat5, without the header */
extern int kain3_sounds;                        /* how many sfx the arena's bank has */

void free_kain3_rooms(void);

/* where the test's rooms have what the fight copies */
enum
{
    PANE_FACES = 6,             /* of each window */
    BELL_FACES = 2,
    SLOPE_FACES = 4,            /* round the dish */
    POOL_FACES = 52             /* of the fountain, in two groups */
};

#endif
