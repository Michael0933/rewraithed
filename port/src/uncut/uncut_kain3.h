/*
 * -uncut: the parts of the third Kain fight, in the Retreat. uncut_kain3.c calls them, and the other
 * uncut_kain3_*.c have one each.
 */
#ifndef REWRAITHED_UNCUT_KAIN3_H
#define REWRAITHED_UNCUT_KAIN3_H

#include "uncut_kain3_rules.h"  /* KAIN3_ARENA */
#include "uncut_stage.h"

/* The leap from retreat6 into retreat7, the meeting, and the door: 1, or 0 */
int kain3_hall(Drm *hall, Drm *climb, Drm *chrono, Drm *vision);
#define KAIN3_MET       1       /* the variable of event 1 of retreat7 that is 1 after it */

/* --- the arena, retreat3 --- */

#define KAIN3_GROUND    3199    /* the height of its floor */
#define KAIN3_MIDDLE    14720   /* the x of its middle, where the fountain is. Its y is 0 */
#define KAIN3_STONES    3

/* UniqueIDs */
enum
{
    KAIN3_KAIN = 6900, KAIN3_FIRE, KAIN3_BELL = KAIN3_FIRE + 2, KAIN3_STONE = KAIN3_BELL + 2, KAIN3_SHARDS = KAIN3_STONE + KAIN3_STONES,
    KAIN3_CRASH = KAIN3_SHARDS + 6, KAIN3_WRAITH = KAIN3_CRASH + 6, KAIN3_HEALTH = KAIN3_WRAITH + 2, KAIN3_PORTAL, KAIN3_JETS,
    KAIN3_PLACES,               /* the markers of the fight */
    KAIN3_ACTORS = 7000,        /* of the end scene */
    KAIN3_PATHS = 7030          /* all cameras */
};

/* its events */
enum { KAIN3_WINDOWS = 1, KAIN3_FIGHT, KAIN3_HITS, KAIN3_ARIEL = -1, KAIN3_BLOW = -2, KAIN3_DEATH = -3 };

/* variable 0 of KAIN3_FIGHT */
#define FIGHT_STATE     VARIABLE(EVENT_NO(KAIN3_FIGHT), 0)
enum { FIGHT_NEW, FIGHT_WAITS, FIGHT_ON, FIGHT_END_SCENE, FIGHT_WON };

/* The rooms that give something to the arena */
typedef struct
{
    Drm *chrono;                /* Kain, health, a portal and wraiths */
    Drm *vision;                /* the blow on Ariel */
    Drm *fire, *stone, *sound;
    Drm *windows, *fountain;
    Drm *souls;                 /* their sounds */
    const Bank *windowSounds, *soulSounds;
    Bank *bank;                 /* the arena's */
} Kain3Sources;

/* The pictures of the pool, the water and the light go into the blocks of the rooms that show the arena. The
 * pool of `cave`, whose own block is `caveBlock`, has them there. 1, or 0 */
int kain3_pictures(unsigned char *const block[2], Drm *cave, unsigned char *caveBlock, const unsigned char *water, const unsigned char *light);

/* Each adds its part to the room: 1, or 0. They need so many objects */
#define KAIN3_ARENA_OBJECTS 16
#define KAIN3_FIGHT_OBJECTS 120
#define KAIN3_SCENE_OBJECTS 74
int kain3_arena(Stage *s, const Kain3Sources *from);
int kain3_fight(Stage *s, const Kain3Sources *from);
int kain3_scene(Stage *s, const Kain3Sources *from);

/* Kain bends over his wound, and stays so. The clip runs on through the cuts */
#define KAIN3_WOUNDED(s, blend) stage_clip(s, KAIN3_KAIN, KAIN3_CLIPS_KAIN, 4, blend, ATTR_PLAYLOOP)
#define KAIN3_CLIPS_KAIN    (KAIN3_ACTORS + 1)

#endif
