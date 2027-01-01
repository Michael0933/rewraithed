/*
 * -uncut: the parts of the third Kain fight, in the Retreat. uncut_kain3.c calls them, and the other
 * uncut_kain3_*.c have one each.
 */
#ifndef REWRAITHED_UNCUT_KAIN3_H
#define REWRAITHED_UNCUT_KAIN3_H

#include "uncut_kain3_rules.h"  /* KAIN3_ARENA */
#include "uncut_reaver_door.h"

/* --- the hall, retreat7 --- */

/* Its event 1. The first variable is uncut_retreat_door.c's: 1 when the door is open */
#define KAIN3_HALL_OPEN VARIABLE(EVENT_NO(1), 0)
#define KAIN3_MET       1       /* the variable that is 1 after the meeting */
#define KAIN3_HALL_THEN VARIABLE(EVENT_NO(1), 2)        /* what comes next */
enum { KAIN3_NOTHING, KAIN3_TALKED, KAIN3_TALK_OVER, KAIN3_DOOR_LIFTS };
enum { KAIN3_HALL_DOOR = -4, KAIN3_HALL_END = -5 };     /* the scenes that give Raziel back: the door lifts, or nothing more */

/* uncut_kain3_lock.c starts from this: its scene, in which Raziel is held already */
#define KAIN3_LOCK_PHASE    VARIABLE(EVENT_NO(KAIN3_LOCK_EVENT), 0)
#define KAIN3_LOCK_COUNTS   1

/* The abilities of the elements are in the order of the pause menu. Kain feels all but Spirit */
#define KAIN3_SUNLIGHT  12
#define KAIN3_ELEMENTS  HAS_ABILITY(KAIN3_SUNLIGHT), HAS_ABILITY(13), HAS_ABILITY(14), HAS_ABILITY(15), HAS_ABILITY(17)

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
    KAIN3_PATHS = 7030,         /* all cameras */
    KAIN3_THRONE = 7300,        /* the markers of the opening. At the first one Kain waits */
    KAIN3_DYING = 7320,         /* the rest of the end scene */
    KAIN3_DOOR = 7340,          /* what the door has, */
    KAIN3_SLAM = KAIN3_DOOR + REAVER_IDS        /* and the sounds of its other scenes */
};
#define SLAM_SOUNDS         4900    /* pillars2's sound marker of its door */
#define KAIN3_COMES_BACK    (KAIN3_PLACES + 1)  /* where he is when the fight starts */

/* its events */
enum { KAIN3_WINDOWS = 1, KAIN3_FIGHT, KAIN3_HITS, KAIN3_ARIEL = -1, KAIN3_BLOW = -2, KAIN3_DEATH = -3, KAIN3_OPENING = -4, KAIN3_RETURN = -5, KAIN3_ROAR = -6 };

/* The variables of KAIN3_FIGHT. The last one is the door's */
#define FIGHT_STATE     VARIABLE(EVENT_NO(KAIN3_FIGHT), 0)
enum { FIGHT_NEW, FIGHT_WAITS, FIGHT_ON, FIGHT_END_SCENE, FIGHT_WON };
#define FIGHT_BUSY      VARIABLE(EVENT_NO(KAIN3_FIGHT), 1)      /* 1: a scene of the opening or of a hit runs */
#define FIGHT_ROUND     VARIABLE(EVENT_NO(KAIN3_FIGHT), 2)      /* the hits so far */
#define FIGHT_SEEN      VARIABLE(EVENT_NO(KAIN3_FIGHT), 3)      /* 1: he has seen the opening, for good */

/* The door to retreat5. A load of the room opens it, and the opening shuts it. After Kain's death Raziel can open it. */
extern const ReaverDoor kain3_door;

/* The rooms that give something to the arena */
typedef struct
{
    Drm *chrono;                /* Kain, health, a portal and wraiths */
    Drm *vision;                /* the blow on Ariel */
    Drm *fire, *stone, *sound;
    Drm *windows, *fountain;
    Drm *souls;                 /* their sounds */
    Drm *cathedral, *pillars2;  /* the door, and the sounds of one that slams */
    Drm *pillars1;              /* the slam's scene, the camera and the sounds of a new blade, and that of a light that comes loose */
    const Bank *windowSounds, *soulSounds, *cathedralSounds, *pillars2Sounds, *pillars1Sounds;
    Bank *bank;                 /* the arena's */
} Kain3Sources;

/* The leap from retreat6 into retreat7, the meeting, and the door: 1, or 0 */
int kain3_hall(Drm *hall, Drm *climb, Drm *chrono);

/* The lights round the hall's door, and their bowls. `bank` is the hall's. 1, or 0 */
int kain3_lock(Drm *hall, const Kain3Sources *from, Bank *bank);

/* The pictures of the pool, the door, the water and the light go into the blocks of the rooms that show the arena. The
 * pool of `cave` and the door of `cathedral` have them there. 1, or 0 */
int kain3_pictures(unsigned char *const block[2], const LinkRoom *cave, const LinkRoom *cathedral, const unsigned char *water, const unsigned char *light);

/* Each adds its part to the room: 1, or 0. They need so many objects */
#define KAIN3_ARENA_OBJECTS (16 + REAVER_DOOR_OBJECTS)
#define KAIN3_FIGHT_OBJECTS (120 + REAVER_DOOR_CAMERAS)
#define KAIN3_INTRO_OBJECTS 38
#define KAIN3_SCENE_OBJECTS 88
int kain3_arena(Stage *s, const Kain3Sources *from);
int kain3_fight(Stage *s, const Kain3Sources *from);
int kain3_intro(Stage *s, const Kain3Sources *from);
int kain3_scene(Stage *s, const Kain3Sources *from);

/* The health source and the portal beside the door would stand in the picture, and light it green and yellow */
#define KAIN3_NO_SOURCES    GONE(KAIN3_HEALTH), GONE(KAIN3_PORTAL)
#define KAIN3_HAS_SOURCES   SHOW(KAIN3_HEALTH), SHOW(KAIN3_PORTAL)

/* Kain bends over his wound, and stays so. The clip runs on through the cuts */
#define KAIN3_WOUNDED(s, blend) stage_clip(s, KAIN3_KAIN, KAIN3_CLIPS_KAIN, 4, blend, ATTR_PLAYLOOP)
#define KAIN3_STANDS(s, blend)  stage_clip(s, KAIN3_KAIN, KAIN3_CLIPS_KAIN, 1, blend, ATTR_PLAYLOOP)
#define KAIN3_CLIPS_KAIN    (KAIN3_ACTORS + 1)      /* cronhstk */
#define KAIN3_CLIPS_RAZIEL  (KAIN3_ACTORS + 2)      /* prthstr */

#endif
