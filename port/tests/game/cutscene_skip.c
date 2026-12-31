/*
 * Holding Cross through a cutscene (cutscene_hooks.c): it skips a scene, but
 * not one that carries a gliding Raziel through a shaft.
 */
#include <SDL.h>

#include "common.h"
#include "Game/CAMERA.h"
#include "Game/STREAM.h"
#include "Game/VOICEXA.h"

#include <assert.h>

#define SCENE_UPDATES   300     /* 10 seconds */

GameTracker gameTrackerX;
Camera theCamera;
XAVoiceTracker voiceTracker;
STracker StreamTracker;

static Instance raziel;
static Uint32 now;
static int updates, skip_all;
static Uint32 last_update, scene_time;      /* ms */
static int looked_at;           /* the update that the port's achievements saw last */

void GAMELOOP_Process(GameTracker *gameTracker);

Uint32 SDL_GetTicks(void)
{
    return now;
}

int port_has_flag(const char *name)
{
    (void)name;

    return 0;
}

unsigned short CINE_Pad(int pad)
{
    return (pad == 0) ? (unsigned short)~0x4000 : 0xFFFF;   /* Cross is held */
}

/* One update of a scene that gives control back at its end. As in GAMELOOP.c, its length is by the clock, 1 ms or more, or a tick */
void GAMELOOP_Process_psx(GameTracker *gameTracker)
{
    scene_time += (gameTracker->decoupleGame == 0) ? 33 : (now > last_update) ? now - last_update : 1;
    last_update = now;
    updates++;

    if (scene_time >= SCENE_UPDATES * 33)
    {
        gameTracker->gameFlags &= ~0x10;
    }
}

void GAMELOOP_DisplayFrame_psx(GameTracker *gameTracker) { (void)gameTracker; }
void port_warpgate_push_covers(void) {}
void port_warpgate_restore_covers(void) {}
void port_achievements_frame(void) {}
void port_achievement_menu_before_draw(void) {}
void port_achievement_list_frame(void) { looked_at = updates; }

void putVoiceCommand(XAVoiceTracker *vt, unsigned char voiceCmd, unsigned char nextVoiceStatus, int voiceCmdParam)
{
    (void)vt, (void)voiceCmd, (void)nextVoiceStatus, (void)voiceCmdParam;
}

/* the pictures shown of a scene in `unit`, 30 a second, with Cross held */
static int frames_shown(long unit)
{
    int frames;

    raziel.currentStreamUnitID = unit;
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.debugFlags2 = skip_all ? 0x800000 : 0;
    gameTrackerX.gameFlags = 0x10;
    theCamera.mode = 5;
    gameTrackerX.decoupleGame = 1;
    updates = 0;
    scene_time = 0;
    last_update = now;

    for (frames = 0; gameTrackerX.gameFlags & 0x10; frames++)
    {
        now += 33;
        GAMELOOP_Process(&gameTrackerX);
    }

    /* the end of a skipped scene, before its room can go */
    assert((frames == SCENE_UPDATES) || (looked_at == updates));

    assert(gameTrackerX.decoupleGame == 1);
    assert(updates <= SCENE_UPDATES + 1);   /* an unseen update is a whole tick: the skip has a limit of updates */

    GAMELOOP_Process(&gameTrackerX);    /* play goes on */

    return frames;
}

int main(void)
{
    now = 1000;

    assert(frames_shown(-4791) < 40);                   /* cathy8: skipped after a second */
    assert(frames_shown(-4784) == SCENE_UPDATES);       /* cathy15 */
    assert(frames_shown(-4575) == SCENE_UPDATES);       /* lair33 */
    assert(frames_shown(-29623) == SCENE_UPDATES);      /* retreat6 */

    /* "Skip All Puppet Shows" still skips every scene */
    skip_all = 1;
    assert(frames_shown(-4784) == 1);

    return 0;
}
