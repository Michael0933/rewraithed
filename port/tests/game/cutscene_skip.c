/*
 * Holding Cross through a cutscene (cutscene_hooks.c): it skips a scene, but
 * not one that carries a gliding Raziel through a shaft. After the skip the
 * held Cross is no new press in the game's own GAMEPAD.c.
 */
#include <SDL.h>

#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMEPAD.h"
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
static int control_in;          /* the updates from the scene's last picture until the player has control */
static int looked_at;           /* the update that the port's achievements saw last */

void GAMELOOP_Process(GameTracker *gameTracker);
void GAMEPAD_Commands(long (*command)[5], long (*data)[5], long pad);

Uint32 __wrap_SDL_GetTicks(void)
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
        theCamera.mode = 0;

        if (control_in-- == 0)
        {
            gameTracker->gameFlags &= ~0x10;
        }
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

/* one frame of the game's pad code: 1 when Cross is a press */
static int pressed(int held)
{
    enum { CROSS = 0x80 };

    gameTrackerX.controlData[0][0] = held ? CROSS : 0;
    GAMEPAD_Commands(gameTrackerX.controlCommand, gameTrackerX.controlData, 0);

    return (gameTrackerX.controlCommand[0][1] & CROSS) != 0;
}

/* The pictures shown of a scene in `unit`, 30 a second, with Cross held. The player has control `late` updates after the last one */
static int frames_shown(long unit, int late)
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
    control_in = late;
    last_update = now;

    for (frames = 0; gameTrackerX.gameFlags & 0x10; frames++)
    {
        now += 33;
        assert(!pressed(1));
        GAMELOOP_Process(&gameTrackerX);
    }

    /* the end of a skipped scene, before its room can go */
    assert((frames == SCENE_UPDATES) || (late > 0) || (looked_at == updates));

    assert(gameTrackerX.decoupleGame == 1);
    assert(updates <= SCENE_UPDATES + 1 + late);   /* an unseen update is a whole tick: the skip has a limit of updates */

    /* Cross is still held: after a skip that is no new press, or Raziel would jump. The next press is one */
    assert(pressed(1) == (frames == SCENE_UPDATES));
    assert(!pressed(0) && pressed(1));

    GAMELOOP_Process(&gameTrackerX);    /* play goes on */

    return frames;
}

int main(void)
{
    now = 1000;

    assert(frames_shown(-4791, 0) < 40);                /* cathy8: skipped after a second */
    assert(frames_shown(-9234, 5) < 40);                /* under1's opening, which gives control back late */
    assert(frames_shown(-4784, 0) == SCENE_UPDATES);    /* cathy15 */
    assert(frames_shown(-4575, 0) == SCENE_UPDATES);    /* lair33 */
    assert(frames_shown(-29623, 0) == SCENE_UPDATES);   /* retreat6 */

    /* "Skip All Puppet Shows" still skips every scene */
    skip_all = 1;
    assert(frames_shown(-4784, 0) == 1);

    return 0;
}
