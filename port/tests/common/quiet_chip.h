/* The sound chip and the timer for a test that runs the sequencer (AADLIB.c). They do
 * nothing. The test has the voices and the interrupts of its own. */
#ifndef REWRAITHED_TEST_QUIET_CHIP_H
#define REWRAITHED_TEST_QUIET_CHIP_H

#include "common.h"

#define UNUSED(function) function { return 0; }

UNUSED(int SpuSetReverb(int on))
UNUSED(int SpuSetReverbModeType(int mode))
UNUSED(int SpuClearReverbWorkArea(int mode))
UNUSED(unsigned int SpuSetReverbVoice(int on, unsigned int voices))
UNUSED(unsigned int SpuSetTransferStartAddr(unsigned int address))
UNUSED(unsigned int SpuWrite(unsigned char *address, unsigned int size))
UNUSED(int OpenEvent(unsigned int counter, int spec, int mode, long (*function)()))
UNUSED(int EnableEvent(unsigned int event))
UNUSED(int SetRCnt(int counter, unsigned short target, int mode))
UNUSED(int StartRCnt(int counter))
UNUSED(unsigned long GetGp(void))

int SpuIsTransferCompleted(int flag) { (void)flag; return 1; }
void SpuInit(void) { }
void SpuSetReverbModeDepth(short left, short right) { (void)left, (void)right; }
void SpuSetKey(int on, unsigned int voices) { (void)on, (void)voices; }
void SpuSetVoiceVolume(int voice, short left, short right) { (void)voice, (void)left, (void)right; }
void SpuSetCommonMasterVolume(short left, short right) { (void)left, (void)right; }
void SpuSetCommonAttr(SpuCommonAttr *attributes) { (void)attributes; }

#endif
