/*
 * -uncut: a part of a voice of the player's disc becomes a sound of a bank (uncut_voice_sound.c).
 */
#ifndef REWRAITHED_UNCUT_VOICE_SOUND_H
#define REWRAITHED_UNCUT_VOICE_SOUND_H

#include "uncut_script.h"   /* Bank */

#define VOICE_SOUND_RATE    12600       /* samples in a second of the sound: a third of the disc's voices */

/* `from` and `to` are samples of the sound */
typedef struct { short sfx, voice; long from, to; } VoiceCut;

/* The cuts join the bank, which bank_seed made: 1, or 0 for a disc without one of the voices. Cuts of the same voice
 * follow each other, so that the file is read one time. */
int voice_sounds(Bank *to, const VoiceCut *cut, int cuts);

#endif
