/*
 * -uncut: the end of Turel's fight (uncut_turel_end.c).
 */
#ifndef REWRAITHED_UNCUT_TUREL_END_H
#define REWRAITHED_UNCUT_TUREL_END_H

#include "uncut_script.h"

#define ARENA_UNIT      "mrlock6"
#define TUREL_UNIT      "mrlock13"
#define TUREL_ID        939
#define SOULS           4

/* The new objects of mrlock6. lost_levels.c, NEW_UNIQUE_ID: 6450 to 6482 are taken
 * (the two forges, uncut_huba16.c, defiance_level.c, uncut_kain2.c) */
enum
{
    OPEN_ID = 6484, DROWN_ID, LINE_CAMERA_ID, LINE_TARGET_ID, HOLE_CAMERA_ID, HOLE_TARGET_ID, FALL_CAMERA_ID,
    FALL_TARGET_ID, DEATH_CAMERA_ID, DEATH_TARGET_ID, ORBIT_CAMERA_ID, ORBIT_TARGET_ID, DASH_CAMERA_ID, DASH_TARGET_ID, WIDE_CAMERA_ID,
    HIGH_CAMERA_ID, SOUL_ID, BLAST_ID = SOUL_ID + SOULS, FLASH_ID, HOST_ID, SOUND_ID, RUSH_SOUND_ID, ROCK_SOUND_ID, TURN_ID, NEAR_CAMERA_ID,
    NEW_INTROS = SOUND_ID - OPEN_ID + 2     /* with TURN_ID and NEAR_CAMERA_ID */
};

#define GATE_SOUND_ID   6840    /* no object: a save does not keep it */

/* the units of the disc that give the scene its sounds, with their banks */
enum { DONOR_DUMAH, DONOR_ROCK, DONOR_RUSH, DONOR_GATE, DONORS };

typedef struct
{
    Drm *level;
    Bank bank;
} Donor;

/* mrlock6 (`arena`) gets events 8, -4, -5 and -6, their intros and sound markers, and the
 * changes of events 1 to 4. `below` is mrlock13, where Turel comes from. `bank` gets the
 * markers' sfx. 1, or 0 for a level that is not as expected. */
int uncut_turel_end(Drm *arena, Drm *below, Donor *donor, Bank *bank);

#endif
