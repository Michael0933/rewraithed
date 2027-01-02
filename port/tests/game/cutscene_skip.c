/*
 * Holding Cross through a cutscene (cutscene_hooks.c): it skips a scene, but
 * not one that carries a gliding Raziel through a shaft, and not a short wait
 * at a lever. The last picture before the skip has the whole hold. After the skip the held Cross is no new press in the game's own
 * GAMEPAD.c.
 */
#include <SDL.h>

#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMEPAD.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "Game/VOICEXA.h"

#include "skip_prompt.h"

#include <assert.h>

#define SCENE_UPDATES   300     /* 10 seconds */

GameTracker gameTrackerX;
Camera theCamera;
XAVoiceTracker voiceTracker;
STracker StreamTracker;
GlobalSaveTracker *GlobalSave;

static Instance raziel;
static Uint32 now;
static int updates, skip_all;
static Uint32 last_update, scene_time;      /* ms */
static int control_in;          /* the updates from the scene's last picture until the player has control */
static int looked_at;           /* the update that the port's achievements saw last */
static int counted;             /* the update after which the music counted a skipped scene's flags, or 0 */
static int prompted;            /* the pictures with a scene that Cross skips */
static int held_ms;             /* in the last one of them */
static int step = 33;           /* ms in a picture */
static int cross_from;          /* the picture from which Cross is held */
static struct { int mode, from, end; } menu;    /* the pictures in the pause menu (6) or the debug menu (4) */
static int length = SCENE_UPDATES;
static int second;              /* another scene starts in the first update of play */

/* The camera and the bars of the scene, and what its second half has. A unit of 0: he stays */
typedef struct { int mode, bars, second_mode; long second_unit; } Scene;
static const Scene plain = { 5, 1, 5, 0 };
static Scene scene;
static int cross;

void GAMELOOP_Process(GameTracker *gameTracker);
void GAMELOOP_DisplayFrame(GameTracker *gameTracker);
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
    return ((pad == 0) && cross) ? (unsigned short)~0x4000 : 0xFFFF;
}

/* One update of a scene that gives control back at its end. As in GAMELOOP.c, its length is by the clock, 1 ms or more, or a tick */
void GAMELOOP_Process_psx(GameTracker *gameTracker)
{
    if (second && !(gameTracker->gameFlags & 0x10))
    {
        gameTracker->gameFlags |= 0x10;
        theCamera.mode = 5;
        scene_time = held_ms = 0;
    }

    scene_time += (gameTracker->decoupleGame == 0) ? 33 : (now > last_update) ? now - last_update : 1;
    last_update = now;
    updates++;

    if (scene_time >= (Uint32)length * 33 / 2)
    {
        theCamera.mode = scene.second_mode;
        raziel.currentStreamUnitID = scene.second_unit ? scene.second_unit : raziel.currentStreamUnitID;
    }

    if (scene_time >= (Uint32)length * 33)
    {
        theCamera.mode = 0;

        if (control_in-- == 0)
        {
            gameTracker->gameFlags &= ~0x10;
        }
    }

    GAMELOOP_DisplayFrame(gameTracker);
}

void GAMELOOP_DisplayFrame_psx(GameTracker *gameTracker) { (void)gameTracker; }
void port_warpgate_push_covers(void) {}
void port_warpgate_restore_covers(void) {}
void port_achievements_frame(void) {}
void port_achievement_menu_before_draw(void) {}
void port_subtitles_draw(void) {}

/* A picture with the whole hold is the last one before the skip */
void port_skip_prompt_draw(int shown, int held)
{
    assert((held > 0) == (shown && cross));

    if (shown)
    {
        assert((held_ms < SKIP_HOLD_MS) && (!cross || (held <= held_ms + step)));
        prompted++;
        held_ms = held;
    }
}

void port_achievement_list_frame(void) { looked_at = updates; }
void port_music_after_skip(void) { counted = updates; }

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

/* The pictures shown of `scene` in `unit`, with Cross held from cross_from on. The player has control `late` updates after the last one */
static int frames_shown(long unit, int late)
{
    int frames;

    raziel.currentStreamUnitID = unit;
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.debugFlags2 = skip_all ? 0x800000 : 0;
    gameTrackerX.gameFlags = 0x10;
    theCamera.mode = scene.mode;
    GlobalSave->flags = scene.bars;
    prompted = held_ms = 0;
    gameTrackerX.decoupleGame = 1;
    updates = counted = 0;
    scene_time = 0;
    control_in = late;
    last_update = now;

    for (frames = 0; gameTrackerX.gameFlags & 0x10; frames++)
    {
        now += step;
        cross = (frames >= cross_from);
        gameTrackerX.gameMode = ((frames >= menu.from) && (frames < menu.end)) ? menu.mode : 0;
        assert(!pressed(cross));
        GAMELOOP_Process(&gameTrackerX);
    }

    /* the end of a skipped scene, before its room can go */
    assert((frames >= cross_from + 40) || ((looked_at == updates) && (counted == updates)));

    assert((held_ms >= SKIP_HOLD_MS) == ((prompted > 0) && (frames != length)));
    assert(gameTrackerX.decoupleGame == 1);
    assert(updates <= length * 33 / step + 1 + late);   /* an unseen update is a whole tick: the skip has a limit of updates */

    /* Cross is still held: after a skip that is no new press, or Raziel would jump. The next press is one */
    assert(pressed(1) == (frames == length));
    assert(!pressed(0) && pressed(1));

    GAMELOOP_Process(&gameTrackerX);    /* play goes on, or the next scene, which needs a hold of its own */
    assert(((gameTrackerX.gameFlags & 0x10) != 0) == second);

    return frames;
}

int main(void)
{
    static GlobalSaveTracker save;
    int frames;

    GlobalSave = &save;
    now = 1000;
    scene = plain;

    assert((frames_shown(-4791, 0) < 40) && (prompted > 25));   /* cathy8: skipped after a second */
    step = 16;                                          /* 60 FPS */
    assert((frames_shown(-4791, 0) > 62) && (prompted < 66));
    step = 33;
    assert(frames_shown(-9234, 5) < 40);                /* under1's opening, which gives control back late */
    second = 1;
    assert(frames_shown(-4791, 0) < 40);
    second = 0;
    assert((frames_shown(-4784, 0) == SCENE_UPDATES) && (prompted == 0) && (counted == 0));     /* cathy15 */
    assert((frames_shown(-4575, 0) == SCENE_UPDATES) && (prompted == 0));       /* lair33 */
    assert((frames_shown(-29623, 0) == SCENE_UPDATES) && (prompted == 0));      /* retreat6 */

    /* train5: the camera leaves its path and follows a sluagh. Cross in the first part, and in the second one */
    scene = (Scene){ 5, 0, 13, 0 };
    assert(frames_shown(1530, 0) < 40);
    cross_from = 200;
    assert(frames_shown(1530, 0) < 240);

    /* the same with the pause menu in the second part */
    menu.mode = 6;
    menu.from = 170;
    menu.end = 180;
    assert((frames_shown(1530, 0) < 240) && (prompted > 200));

    /* Cross in the debug menu is a choice there */
    menu.mode = 4;
    cross_from = 170;
    menu.end = 250;
    assert((frames_shown(1530, 0) > 270) && (prompted < 240));
    menu.mode = 0;
    cross_from = 0;

    /* train9: only the black bars */
    scene = (Scene){ 13, 1, 13, 0 };
    assert((frames_shown(1534, 0) < 40) && (prompted > 25));

    /* cathy69: a wait at a crank is no scene */
    scene = (Scene){ 13, 0, 13, 0 };
    assert((frames_shown(-4730, 0) == SCENE_UPDATES) && (prompted == 0));

    /* a skipped scene that leads into cathy15 */
    scene = (Scene){ 5, 1, 5, -4784 };
    frames = frames_shown(-4729, 0);
    assert((frames > SCENE_UPDATES / 2) && (frames < SCENE_UPDATES / 2 + 40) && (prompted < 40));

    /* "Skip All Puppet Shows" still skips every scene */
    skip_all = 1;
    assert((frames_shown(-4729, 0) == 1) && (prompted == 0));
    scene = plain;
    assert(frames_shown(-4784, 0) == 1);
    skip_all = 0;

    /* a scene that is longer than the limit of a skip: it plays on, and Cross does nothing more */
    length = 30 * 60 * 5 + 200;
    frames = frames_shown(-4791, 0);
    assert((frames > 150) && (frames < 210) && (prompted < 40) && (counted == 0));

    return 0;
}
