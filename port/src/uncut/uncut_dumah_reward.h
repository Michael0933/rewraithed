/*
 * -uncut: the parts of Dumah's reward scene (nighta4, event -1) that a scene with one soul takes from the player's
 * disc. Used by uncut_kain2.c and uncut_priestess_story.c.
 */
#ifndef REWRAITHED_UNCUT_DUMAH_REWARD_H
#define REWRAITHED_UNCUT_DUMAH_REWARD_H

/* The blocks of the scene for a Piece: the first and the last statement, each with its attribute */
#define DUMAH_SOUL_LEAVES       145, ATTR_PAD_SHOCK, 149, ATTR_STARTEFFECT
#define DUMAH_SOUL_SOUNDS       151, ATTR_SOUND, 152, ATTR_SOUND
#define DUMAH_WIDE_SHOT         182, ATTR_SMOOTH, 183, ATTR_SPLINE0     /* of the circles */
#define DUMAH_CIRCLES           185, ATTR_MODE, 188, ATTR_SOUND
#define DUMAH_CIRCLES_END       190, ATTR_STARTEFFECT, 195, ATTR_STARTEFFECT
#define DUMAH_OPENS_ARMS        200, ATTR_HOSTINSTANCE, 206, ATTR_SPLINE0
#define DUMAH_DASH              208, ATTR_MODE, 214, ATTR_TIMER
#define DUMAH_TAKES_POWER       218, ATTR_HIDE, 239, ATTR_TIMER         /* the soul arrives, and the flash */
#define DUMAH_STANDS            243, ATTR_ANIMATION, 252, ATTR_PLAYLOOP

/* The objects in these blocks, as a list of Part. The scene has four souls, and the part of the last one is the soul
 * here. */
#define DUMAH_PARTS(soul, blast, flash, host, orbit, dash, sounds) \
    { EVENT_ID_INSTANCE, "walsoul", 4, (short)(soul), 0 }, { EVENT_ID_INSTANCE, "comblst", 1, (short)(blast), 0 }, \
    { EVENT_ID_INSTANCE, "comblst", 2, (short)(flash), 0 }, { EVENT_ID_INSTANCE, "boshost", 0, (short)(host), 0 }, \
    { EVENT_ID_INSTANCE, "campath", 36, (short)(orbit), 0 }, { EVENT_ID_INSTANCE, "campath", 38, (short)(dash), 0 }, \
    { EVENT_ID_INSTANCE, NULL, 0, (short)(sounds), 0 }

/* The way of a soul (walsoul#1) has 15 keys: out of its place, two circles, and to Raziel */
#define DUMAH_SOUL_KEYS         15
/* The ways of the two scenes have this shape, and take 4 frames more than the disc's */
#define SOUL_CIRCLES_FRAME      204     /* of the last key in the circles */
#define SOUL_WAY_FRAMES         254

#define DUMAH_SOUL_HEIGHT       339     /* over Raziel, at the end */
#define DUMAH_FLASH_HEIGHT      54

#endif
