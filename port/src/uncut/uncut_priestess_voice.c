/*
 * -uncut: the Priestess' cries, and the hum of her barrier.
 *
 * She cries when the barrier falls, when a hit hurts her, when she runs away, at the door and at her death. At the
 * door she cries again and again while she beats on it. The sounds are in her bank (uncut_priestess_object.c).
 *
 * Called from uncut_priestess.c.
 */
#include "uncut_priestess.h"
#include "uncut_priestess_voice.h"
#include "uncut_reaver.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/SOUND.h"

#include <stdlib.h>

static const struct { short volume, distance; } cries[] =
{
    [PRIESTESS_CRY_HURT - PRIESTESS_CRY_HURT] = { 100, HEARD_NEAR },
    [PRIESTESS_CRY_ALONE - PRIESTESS_CRY_HURT] = { 118, HEARD_NEAR },
    [PRIESTESS_CRY_RUNS - PRIESTESS_CRY_HURT] = { 118, HEARD_FAR },
    [PRIESTESS_CRY_KNOCKS - PRIESTESS_CRY_HURT] = { 110, HEARD_FAR },
    [PRIESTESS_CRY_KNOCKS_AGAIN - PRIESTESS_CRY_HURT] = { 113, HEARD_FAR },
    [PRIESTESS_CRY_NO - PRIESTESS_CRY_HURT] = { 110, HEARD_NEAR },
    [PRIESTESS_CRY_PLEASE - PRIESTESS_CRY_HURT] = { 110, HEARD_NEAR },
    [PRIESTESS_CRY_DIES - PRIESTESS_CRY_HURT] = { 96, HEARD_NEAR }
};
#define OF(cry)         cries[(cry) - PRIESTESS_CRY_HURT]

/* the hum, as Kain's own barrier (KAIN_Combat), rises for a second */
#define HUM_RISES_MS    1000
#define HUM_PITCH       -200
#define HUM_VOLUME      50
#define HUM_LOW_PITCH   -500
#define HUM_LOW_VOLUME  30

void priestess_cry(Instance *instance, PriestessVoice *voice, int cry, long ms)
{
    if (ms > 0)
    {
        voice->next = (short)cry;
        voice->nextTime = MON_GetTime(instance) + ms;
        return;
    }

    if (SndIsPlayingOrRequested(voice->cry))
    {
        SndEndLoop(voice->cry);
    }

    voice->nextTime = 0;
    voice->cry = 0;

    /* one hears nothing of her in the other realm */
    if (port_uncut_in_material())
    {
        voice->sounds = (short)cry;
        voice->cry = SOUND_Play3dSound(&instance->position, cry, 0, OF(cry).volume, OF(cry).distance);
    }

    /* she beats on the door: the two cries in turn */
    if (cry == PRIESTESS_CRY_KNOCKS)
    {
        priestess_cry(instance, voice, PRIESTESS_CRY_KNOCKS_AGAIN, TICKS(59));
    }
    else if (cry == PRIESTESS_CRY_KNOCKS_AGAIN)
    {
        priestess_cry(instance, voice, PRIESTESS_CRY_KNOCKS, 4000 + rand() % 2000);
    }
}

static int rises(const PriestessVoice *voice, long now, int from, int to)
{
    return from + (to - from) * (int)MIN(now - voice->humStarts, HUM_RISES_MS) / HUM_RISES_MS;
}

void priestess_hum_rises(Instance *instance, PriestessVoice *voice)
{
    voice->humStarts = MON_GetTime(instance);
}

static void hum(Instance *instance, PriestessVoice *voice, int sounds)
{
    const long now = MON_GetTime(instance);
    const int pitch = rises(voice, now, HUM_LOW_PITCH, HUM_PITCH), volume = rises(voice, now, HUM_LOW_VOLUME, HUM_VOLUME);

    /* the sound thread starts it later, and a skipped scene has many frames before that */
    if (!SndIsPlayingOrRequested(voice->hum))
    {
        voice->hum = sounds ? SOUND_Play3dSound(&instance->position, PRIESTESS_HUM_SFX, pitch, volume, HEARD_FAR) : 0;
    }
    else if (sounds)
    {
        SOUND_Update3dSound(&instance->position, voice->hum, pitch, volume, HEARD_FAR);
    }
    else
    {
        SndEndLoop(voice->hum);
    }
}

void priestess_voice(Instance *instance, PriestessVoice *voice, int barrier)
{
    hum(instance, voice, barrier && port_uncut_in_material());

    if (SndIsPlayingOrRequested(voice->cry))
    {
        SOUND_Update3dSound(&instance->position, voice->cry, 0, OF(voice->sounds).volume, OF(voice->sounds).distance);
    }
    else if ((voice->nextTime != 0) && (MON_GetTime(instance) >= voice->nextTime))
    {
        priestess_cry(instance, voice, voice->next, 0);
    }
}
