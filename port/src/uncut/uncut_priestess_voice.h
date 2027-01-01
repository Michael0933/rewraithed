/*
 * -uncut: the Priestess' cries, and the hum of her barrier (uncut_priestess_voice.c).
 */
#ifndef REWRAITHED_UNCUT_PRIESTESS_VOICE_H
#define REWRAITHED_UNCUT_PRIESTESS_VOICE_H

#include "common.h"

#define TICKS(n)        ((n) * 100 / 3)     /* ticks of a script, in ms */

/* the distance at which one hears nothing of a sound */
#define HEARD_NEAR      15500       /* as the cries of the humans */
#define HEARD_FAR       32000       /* as Kain's sounds */

/* the times are those of MON_GetTime */
typedef struct
{
    unsigned long hum, cry;     /* the handles of the two sounds */
    long humStarts;
    long nextTime;              /* of the next cry, or 0 */
    short sounds, next;         /* the cry that sounds, and the next one: PRIESTESS_CRY_* */
} PriestessVoice;

/* One cry at a time. At once (0), it breaks off the one that sounds. Later (ms), it waits for its end. */
void priestess_cry(Instance *instance, PriestessVoice *voice, int cry, long ms);

/* the barrier is up from now on, and its hum rises */
void priestess_hum_rises(Instance *instance, PriestessVoice *voice);

/* each frame. `barrier`: it is up */
void priestess_voice(Instance *instance, PriestessVoice *voice, int barrier);

#endif
