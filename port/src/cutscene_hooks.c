/*
 * Skipping in-engine cutscenes: hold Cross for 1 second during one, or all
 * of them with -skipcutscene or the debug menu's "Skip All Puppet Shows"
 * (debugFlags2 0x800000, which nothing else reads any more). Cross does not
 * skip the scenes that carry Raziel through a shaft (flight_scene).
 * (Original definitions renamed to <name>_psx through port/overrides.txt.)
 *
 * The game has no way to skip an in-engine cutscene: a level's event script
 * takes Raziel's control away (gameFlags 0x10: SIGNAL_HandleStopPlayerControl
 * and the script commands that do the same), puts the camera on a cinematic
 * path (mode 5), and gives control back when the scene is over. Only under1's
 * opening checks a skip switch (ATTR_SKIP_PUPPET_SHOW, set in main_hooks.c).
 * In some scenes the camera leaves its path and follows something (train5's
 * sluagh). Others have only the black bars. So a scene starts with mode 5 or the
 * bars, and lasts until control is back (port_in_scene, which the debug menu's
 * key asks too). Without mode 5 and bars it is a short wait, at a lever.
 *
 * So a skipped scene is played out unseen: from the frame it is skipped, the
 * game updates without drawing, with voices off (a script waits for each
 * voice line to start and to finish only while voices are on), up to
 * SKIP_UPDATES_PER_FRAME times a frame, until control comes back, and always
 * an even number of them (each swaps the draw page); the screen keeps its
 * last picture meanwhile, and the next one shown is gameplay. The
 * scene's script runs exactly as written, so everything it opens, moves or
 * spawns ends up where it would have.
 */
#include <SDL.h>

#include "common.h"
#include "port/minimap.h"
#include "achievement_list.h"
#include "achievement_menu.h"
#include "Game/CAMERA.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "Game/VOICEXA.h"
#include "port_options.h"
#include "skip_prompt.h"
#include "subtitles.h"

unsigned short CINE_Pad(int pad);           /* CINEPSX.c: the pad's buttons, active-low */

void GAMELOOP_Process_psx(GameTracker *gameTracker);
void GAMELOOP_DisplayFrame_psx(GameTracker *gameTracker);
void port_warpgate_push_covers(void);       /* warpgate_hooks.c */
void port_warpgate_restore_covers(void);
void port_music_after_skip(void);           /* music_change.c */
void putVoiceCommand(XAVoiceTracker *vt, unsigned char voiceCmd, unsigned char nextVoiceStatus, int voiceCmdParam);

extern GameTracker gameTrackerX;
extern XAVoiceTracker voiceTracker;

#define PAD_CROSS               0x4000
#define SKIP_UPDATES_PER_FRAME  2000        /* about a minute of scene a frame */
#define SKIP_LIMIT              (30 * 60 * 5)   /* give up after 5 minutes of game time in one scene */
#define DEBUG2_SKIP_ALL         0x800000    /* "Skip All Puppet Shows" */

static int skip_drawing_off;        /* while skipping: GAMELOOP_DisplayFrame draws nothing */
static int skip_active;             /* playing out a skipped scene */
static long skip_frames;
static unsigned long skip_voice_flag;   /* debugFlags 0x80000 (voices on) before the scene */
static Uint32 hold_since;           /* when Cross was pressed in this scene, 0 if not held */
static int hold_shown;              /* ms of the hold in the last picture (skip_prompt.c) */
static int skip_held;               /* from a skip until the player has control */
static int skip_gave_up;            /* this scene ran past SKIP_LIMIT: it plays as it is */

/* 1 while a skipped scene is played out. The ending asks it (uncut/uncut_ending_play.c) */
int port_scene_is_skipped(void)
{
    return skip_active;
}

static int skip_all(void)
{
    static int flag = -1;

    if (flag < 0)
    {
        flag = port_has_flag("-skipcutscene");
    }

    return flag || ((gameTrackerX.debugFlags2 & DEBUG2_SKIP_ALL) != 0);
}

/* Also called from GAMELOOP_ChangeMode (fixup) */
int port_in_scene(void)
{
    static int scene;       /* it has started */

    scene = ((gameTrackerX.gameFlags & 0x10) != 0) && (gameTrackerX.levelDone == 0) &&
            (scene || (theCamera.mode == 5) || ((GlobalSave->flags & 0x1) != 0));

    return scene && (gameTrackerX.gameMode == 0);     /* no menu */
}

/* A scene that carries a gliding Raziel, up or down: the cathedral's shaft
 * (cathy15), or the Smokestack's (lair33, and retreat6 where the way up
 * ends). The player glides into it with Cross held. */
static int flight_scene(void)
{
    long unit = gameTrackerX.playerInstance->currentStreamUnitID;

    return (unit == -4784) || (unit == -4575) || (unit == -29623);
}

/* A skipped scene can lead into one that carries Raziel: the player sees that one */
static int skip_goes_on(void)
{
    return port_in_scene() && (skip_all() || !flight_scene()) && (skip_frames < SKIP_LIMIT);
}

static int cross_held(void)
{
    return !(CINE_Pad(0) & PAD_CROSS) || !(CINE_Pad(1) & PAD_CROSS);
}

/* ms, at least 1 while Cross is held. scene: one that it skips */
static int hold_time(int scene)
{
    Uint32 now = SDL_GetTicks();

    if (!scene || !cross_held())
    {
        hold_since = 0;
        return 0;
    }

    if (hold_since == 0)
    {
        hold_since = now ? now : 1;
    }

    return MAX((int)(now - hold_since), 1);
}

static void skip_start(void)
{
    skip_active = 1;
    skip_frames = 0;
    skip_voice_flag = gameTrackerX.debugFlags & 0x80000;
    gameTrackerX.debugFlags &= ~0x80000;

    if (voiceTracker.voiceStatus != 0)
    {
        putVoiceCommand(&voiceTracker, 1, 0, 0);     /* voiceCmdStop: the line that is playing */
    }

    printf("[rewraithed] cutscene: skipping\n");
}

/* The player still holds Cross after a skip. Without control the game does not see the pad's buttons (GAMEPAD_Commands).
 * In the first frame with control it would be a new press, and Raziel would jump. Some scenes give it back a little later. */
static void note_held(void)
{
    if (skip_held)
    {
        gameTrackerX.controlCommand[0][0] |= gameTrackerX.controlData[0][0];
        skip_held = (gameTrackerX.gameFlags & 0x10) != 0;
    }
}

static void skip_end(void)
{
    skip_active = 0;
    hold_since = 0;
    gameTrackerX.debugFlags |= skip_voice_flag;
    skip_held = 1;
    note_held();

    printf("[rewraithed] cutscene: skipped (%ld updates)\n", skip_frames);
}

void GAMELOOP_DisplayFrame(GameTracker *gameTracker)
{
    int scene;

    if (skip_drawing_off)
    {
        return;
    }

#ifdef _WIN32
    port_minimap_update();
#endif
    port_achievement_menu_before_draw();
    port_subtitles_draw();

    scene = port_in_scene() && !skip_all() && !skip_gave_up && !flight_scene();
    hold_shown = hold_time(scene);
    port_skip_prompt_draw(scene, hold_shown);

    /* the warp gates' swirls drawn behind their frames' edges (warpgate_hooks.c) */
    port_warpgate_push_covers();
    GAMELOOP_DisplayFrame_psx(gameTracker);
    port_warpgate_restore_covers();
}

void port_achievements_frame(void);   /* achievements.c */

void GAMELOOP_Process(GameTracker *gameTracker)
{
    const long by_clock = gameTrackerX.decoupleGame;
    int i;

    port_achievements_frame();
    port_achievement_list_frame();

    if (!skip_active)
    {
        GAMELOOP_Process_psx(gameTracker);

        if (!port_in_scene())
        {
            skip_gave_up = 0;
            note_held();
            return;
        }

        if (skip_gave_up || (!skip_all() && (hold_shown < SKIP_HOLD_MS)))
        {
            return;
        }

        skip_start();
    }

    /* the rest of the scene, unseen, a full tick (33 ms) an update. By the clock an unseen update has 1 or 2 ms */
    skip_drawing_off = 1;
    gameTrackerX.decoupleGame = 0;

    for (i = 0; (i < SKIP_UPDATES_PER_FRAME) && skip_goes_on(); i++)
    {
        GAMELOOP_Process_psx(gameTracker);
        skip_frames++;
    }

    skip_drawing_off = 0;
    gameTrackerX.decoupleGame = by_clock;

    if (!skip_goes_on())
    {
        /* every update swaps the draw page, its draw list and its primitive
         * pool (ResetPrimPool) as if it was shown: after an odd number of
         * unseen ones the game would draw into the page not on screen, which
         * would keep showing a picture from the scene. One more evens them. */
        if (skip_frames & 1)
        {
            skip_drawing_off = 1;
            GAMELOOP_Process_psx(gameTracker);
            skip_drawing_off = 0;
            skip_frames++;
        }

        skip_end();
        port_achievement_list_frame();      /* before the scene's room can go */

        if (skip_frames >= SKIP_LIMIT)
        {
            skip_gave_up = 1;
        }
        else
        {
            port_music_after_skip();
        }
    }
}

/* GAMELOOP_GetMainRenderUnit found none (fixups.cmake): Raziel's unit, else
 * the first loaded one, and once per cause what the camera was following */
StreamUnit *port_main_render_unit(void)
{
    static int told;
    Instance *focus = theCamera.focusInstance;
    StreamUnit *unit = NULL;
    int i;

    if (told < 8)
    {
        told++;
        printf("[rewraithed] no unit to draw from: camera mode %d, spline %p, focus %s in unit %ld, Raziel in unit %ld, switching %ld to %ld\n",
            theCamera.mode, (void *)theCamera.data.Cinematic.posSpline, focus ? focus->object->name : "none",
            focus ? (long)focus->currentStreamUnitID : -1L,
            gameTrackerX.playerInstance ? (long)gameTrackerX.playerInstance->currentStreamUnitID : -1L,
            (long)gameTrackerX.SwitchToNewStreamUnit, (long)gameTrackerX.moveRazielToStreamID);

        for (i = 0; i < 16; i++)
        {
            if (StreamTracker.StreamList[i].used != 0)
            {
                printf("    unit %s id %ld used %d\n", StreamTracker.StreamList[i].baseAreaName,
                    (long)StreamTracker.StreamList[i].StreamUnitID, StreamTracker.StreamList[i].used);
            }
        }
    }

    if (gameTrackerX.playerInstance != NULL)
    {
        unit = STREAM_GetStreamUnitWithID(gameTrackerX.playerInstance->currentStreamUnitID);
    }

    for (i = 0; (unit == NULL) && (i < 16); i++)
    {
        if ((StreamTracker.StreamList[i].used == 2) && (StreamTracker.StreamList[i].level != NULL))
        {
            unit = &StreamTracker.StreamList[i];
        }
    }

    return unit;
}
