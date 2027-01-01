/*
 * The menu's Speech slider (do_sound_adjust in MENUDEFS.c) sets the level of speech in the mixer (port/src/spu.c).
 * It changes a line at once, also in a pause, and each later line.
 */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/SOUND.h"
#include "Game/VOICEXA.h"
#include "Game/MENU/MENUDEFS.h"
#include "Game/PSX/AADLIB.h"
#include "../common/check.h"
#include "../common/psycross.h"

#include <string.h>

enum { VOICES_ON = 0x80000, LINE = 1, FILE_START = 1000, LENGTH = 600, PLAYS = 2, PAUSED = 3, TOP = 10 };

int do_sound_adjust(void *gt, long sfxparam, menu_ctrl_t ctrl);

extern XAVoiceTracker voiceTracker;

static XAVoiceListEntry lines[LINE + 1] = {[LINE] = {LENGTH}};
static int music, effects;

GameTracker gameTrackerX;
XAVoiceListEntry *voiceList = lines;

/* --- the drive: it completes each command at once, and the line stays in its middle --- */

static CdlCB complete;

CdlCB CdSyncCallback(CdlCB func)
{
    CdlCB old = complete;

    complete = func;
    return old;
}

int CdControl(u_char com, u_char *param, u_char *result)
{
    (void)com; (void)param;
    complete(CdlComplete, result);
    return 1;
}

int CdControlB(u_char com, u_char *param, u_char *result)
{
    (void)param;
    CHECK(com == CdlGetlocL);
    CdIntToPos(FILE_START + LENGTH / 2, (CdlLOC *)result);
    result[3] = 2;
    return 1;
}

/* --- the sequencer --- */

void aadSetMusicMasterVolume(int volume) { music = volume; }
void aadSetSfxMasterVolume(int volume) { effects = volume; }
void aadStartMusicMasterVolFade(int targetVolume, int volumeStep, void (*fadeCompleteCallback)())
{
    (void)targetVolume; (void)volumeStep; (void)fadeCompleteCallback;
}

void port_subtitles_voice(int voice) { (void)voice; }
int port_voices_line(int voice, int sectors) { (void)voice; return sectors; }

/* --- the player --- */

static void slide(sfx_t slider, int steps)
{
    for (; steps != 0; steps += (steps < 0) ? 1 : -1)
    {
        do_sound_adjust(&gameTrackerX, slider, (steps < 0) ? menu_ctrl_left : menu_ctrl_right);
    }
}

static void ticks(int status)
{
    int i;

    for (i = 0; i < 10; i++)
    {
        VOICEXA_Tick();
    }

    CHECK(voiceTracker.voiceStatus == status);
}

static void speak(void)
{
    VOICEXA_Play(LINE, 0);
    ticks(PLAYS);
}

static int level(void)
{
    SpuCommonAttr mixer;

    SpuGetCommonAttr(&mixer);
    CHECK(mixer.cd.volume.left == mixer.cd.volume.right);
    return mixer.cd.volume.left;
}

/* no line, and all sliders at 10 */
static void begin(const char *name)
{
    SpuCommonAttr quiet = {0};

    scenario = name;
    memset(&gameTrackerX, 0, sizeof(gameTrackerX));
    memset(&voiceTracker, 0, sizeof(voiceTracker));
    gameTrackerX.debugFlags = VOICES_ON;
    gameTrackerX.sound.gVoiceOn = 1;
    voiceTracker.xaFileInfo[0].startPos = FILE_START;
    SpuSetCommonAttr(&quiet);
    slide(sfx_sound, TOP);
    slide(sfx_music, TOP);
    slide(sfx_voice, TOP);
}

int main(void)
{
    SpuCommonAttr before, after;
    int full = 127 << 8, last, i;

    begin("a line starts at the slider's level");
    speak();
    CHECK(level() == full);
    slide(sfx_voice, -5);
    speak();
    CHECK(level() == 64 << 8);

    begin("the slider moves while a line plays");
    speak();
    slide(sfx_voice, -5);
    CHECK(level() == 64 << 8);
    slide(sfx_voice, 5);
    CHECK(level() == full);

    begin("the slider moves while a line is paused");
    speak();
    VOICEXA_Pause();
    ticks(PAUSED);
    slide(sfx_voice, -TOP);
    VOICEXA_Resume();
    ticks(PLAYS);
    CHECK(level() == 0);

    begin("each step is lower, and 0 is silent");
    speak();

    for (i = 0, last = level(); i < TOP; i++, last = level())
    {
        slide(sfx_voice, -1);
        CHECK(level() < last);
    }

    CHECK(last == 0);

    begin("the slider changes only the speech");
    speak();
    SpuGetCommonAttr(&before);
    slide(sfx_voice, -TOP);
    SpuGetCommonAttr(&after);
    before.cd.volume = after.cd.volume;
    CHECK(memcmp(&before, &after, sizeof(before)) == 0);
    CHECK((music == 127) && (effects == 127));

    begin("no line: the slider does not turn the CD input on");
    SpuGetCommonAttr(&after);
    CHECK(after.cd.mix == 0);

    begin("the other sliders do not change the speech");
    speak();
    slide(sfx_music, -TOP);
    slide(sfx_sound, -TOP);
    CHECK((music == 0) && (effects == 0));
    CHECK(level() == full);

    return 0;
}
