/*
 * The modern controls (modern_controls.c) in the game's own frame: the pad
 * (GAMEPAD.c), the camera round Raziel (CAMERA_Control) and the options menu. The
 * test moves the sticks in PsyCross's pad packet, and the mouse in SDL.
 */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMEPAD.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUDEFS.h"
#include "Game/MENU/MENUFACE.h"
#include "Game/PLAYER.h"
#include "../common/menu_page.h"

#include "language.h"
#include "modern_controls.h"
#include "settings.h"

#include <SDL.h>
#include <string.h>
#include <unistd.h>

#define L2          0x100   /* the pad's bits, 0 when pressed */
#define R2          0x200
#define MIDDLE      128
#define START       1000    /* the camera's turn before each scenario */
#define PLAY        1       /* mainState */
#define PAUSE       6       /* gameMode */

void port_mouse_look(short *rotx, short *rotz);

GameTracker gameTrackerX;
MainTracker mainTrackerX;
PortSettings port_settings;
int g_port_menu_enter;
long playerCameraMode = 13, cameraMode;

static Instance raziel = { .rotation.z = 300 };
static int can_look, captured, mouse[2], applied;
static char ini[] = "/tmp/modern_controls.XXXXXX";

/* --- SDL's mouse --- */

SDL_Window *__wrap_SDL_GetKeyboardFocus(void) { return (SDL_Window *)&raziel; }
int __wrap_SDL_SetRelativeMouseMode(SDL_bool on) { captured = on; return 0; }

Uint32 __wrap_SDL_GetRelativeMouseState(int *x, int *y)
{
    if (x != NULL)
    {
        *x = mouse[0];
        *y = mouse[1];
    }

    mouse[0] = mouse[1] = 0;
    return 0;
}

/* --- the rest of the game --- */

const char *port_ini_path(void) { return ini; }
int port_has_flag(const char *name) { (void)name; return 0; }
void port_uncut_frame(GameTracker *gameTracker) { (void)gameTracker; }
static int hint_frames;
void port_hint_frame(void) { hint_frames++; }
void port_apply_controls(void) { applied++; }
char *localstr_get(localstr_t id) { return (id == LOCALSTR_done) ? "done" : "."; }
void MENUFACE_ChangeStateRandomly(int index) { (void)index; }
void FONT_FontPrintCentered(char *text, long y) { (void)text, (void)y; }

long PLAYER_OkToLookAround(Instance *instance) { CHECK(instance == &raziel); return can_look; }
void PLAYER_SetLookAround(Instance *instance) { (void)instance; }
void PLAYER_ReSetLookAround(Instance *instance) { (void)instance; }

/* the part of RAZIEL_TurnHead for the port */
void PLAYER_TurnHead(Instance *instance, short *rotx, short *rotz, GameTracker *gameTracker)
{
    (void)instance, (void)gameTracker;
    port_mouse_look(rotx, rotz);
}

/* --- the player --- */

static void release(void)
{
    readGPBuffer1.data.pad = 0xFFFF;
    readGPBuffer1.data.analogue.xR = readGPBuffer1.data.analogue.yR = MIDDLE;
    readGPBuffer1.data.analogue.xL = readGPBuffer1.data.analogue.yL = MIDDLE;
    mouse[0] = mouse[1] = 0;
}

static void frame(void)
{
    readGPBuffer1.dataFormat = (readGPBuffer1.dataFormat == 0x73) ? 0x73 : 0x41;
    hint_frames = 0;
    GAMEPAD_Process(&gameTrackerX);
    CHECK(hint_frames == 1);
    CAMERA_Control(&theCamera, &raziel);
    gameTrackerX.frameCount++;
}

/* PlayStation frames */
static void frames(int count)
{
    for (count = count * 4096 / gameTrackerX.timeMult; count > 0; count--)
    {
        frame();
    }
}

static void start(int controls)
{
    port_settings_defaults(&port_settings);
    port_settings.controls = controls;
    port_settings.fpsLimit = 30;
    memset(&gameTrackerX, 0, sizeof(gameTrackerX));
    gameTrackerX.timeMult = 4096;
    mainTrackerX.mainState = PLAY;
    raziel.flags = 0;
    can_look = 1;
    CAMERA_Initialize(&theCamera);     /* ends a turn to the place behind him */
    theCamera = (Camera){ .mode = 13, .stack = -1, .focusInstance = &raziel, .targetFocusDistance = 2250,
        .focusRotation.z = START, .targetFocusRotation.z = START, .collisionTargetFocusRotation.z = START };
    readGPBuffer1.dataFormat = 0x41;
    release();
    frame();        /* the first one captures the mouse */
    frame();
}

/* the camera's turn to the right since the start, and a camera that did not move */
static int turned(void) { return ((START - theCamera.focusRotation.z + 2048) & 0xFFF) - 2048; }
static int still(void) { return (turned() == 0) && (theCamera.extraXRot == 0) && (theCamera.forced_movement == 0); }

static int near(int value, int expected) { return abs(value - expected) <= 1; }

static void test_camera(void)
{
    /* the stick for 5 PlayStation frames, or so many pixels */
    static const struct { const char *name; int xR, yR, dx, dy, sensitivity, invertX, invertY, turn, tilt; } row[] =
    {
        { "the stick to the right", 255, 128, 0, 0, 5, 0, 0, 320, 0 },
        { "the stick to the left", 0, 128, 0, 0, 5, 0, 0, -320, 0 },
        { "the stick up", 128, 0, 0, 0, 5, 0, 0, 0, 160 },
        { "the stick down", 128, 255, 0, 0, 5, 0, 0, 0, -160 },
        { "the slowest stick", 255, 0, 0, 0, 1, 0, 0, 64, 32 },
        { "the fastest stick", 255, 0, 0, 0, 10, 0, 0, 640, 320 },
        { "horizontal inverted", 255, 0, 0, 0, 5, 1, 0, -320, 160 },
        { "vertical inverted", 255, 0, 0, 0, 5, 0, 1, 320, -160 },
        { "a stick that does not rest in the middle", 150, 106, 0, 0, 10, 0, 0, 0, 0 },
        { "no controller", 127, 127, 0, 0, 5, 0, 0, 0, 0 },
        { "the mouse to the right and up", 128, 128, 100, -60, 5, 0, 0, 100, 60 },
        { "the mouse to the left and down", 128, 128, -100, 60, 5, 0, 0, -100, -60 },
        { "the slowest mouse", 128, 128, 100, -60, 1, 0, 0, 20, 12 },
        { "the fastest mouse, inverted", 128, 128, 100, -60, 10, 1, 1, -200, -120 },
    };
    int i, fps;

    for (i = 0; i < COUNT(row); i++)
    {
        for (fps = 30; fps <= 60; fps += 30)
        {
            scenario = row[i].name;
            start(CONTROLS_MODERN);
            port_settings.fpsLimit = fps;
            gameTrackerX.timeMult = 4096 * 30 / fps;
            port_settings.cameraSensitivity = row[i].sensitivity;
            port_settings.invertCameraX = row[i].invertX;
            port_settings.invertAim = row[i].invertY;
            readGPBuffer1.data.analogue.xR = row[i].xR;
            readGPBuffer1.data.analogue.yR = row[i].yR;
            mouse[0] = row[i].dx;
            mouse[1] = row[i].dy;
            frames(5);
            CHECK(near(turned(), row[i].turn) && near(theCamera.extraXRot, row[i].tilt));
            CHECK(theCamera.targetFocusRotation.z == theCamera.focusRotation.z);
            CHECK(theCamera.collisionTargetFocusRotation.z == theCamera.focusRotation.z);
        }
    }

    scenario = "a slow mouse still turns";
    start(CONTROLS_MODERN);
    port_settings.cameraSensitivity = 1;

    for (i = 0; i < 50; i++)
    {
        mouse[0] = 1;
        frame();
    }

    CHECK(turned() == 10);

    scenario = "the tilt ends";
    start(CONTROLS_MODERN);
    readGPBuffer1.data.analogue.yR = 0;
    frames(60);
    CHECK(theCamera.extraXRot == 400);
    readGPBuffer1.data.analogue.yR = 255;
    frames(120);
    CHECK((theCamera.extraXRot == -800) && (turned() == 0));
}

/* the game's own rules for a camera that nobody may turn */
static void test_locked(void)
{
    static const struct { const char *name; long lock, flags, instanceMode, player, game; int mode, turn, tilt; } row[] =
    {
        { "free", 0, 0, 0, 0, 0, 13, 128, 64 },
        { "the turn is locked", 0x4, 0, 0, 0, 0, 13, 0, 0 },
        { "the tilt is locked", 0x2, 0, 0, 0, 0, 13, 128, 0 },
        { "under water", 0, 0x10000, 0, 0, 0, 13, 0, 0 },
        { "a scene's camera", 0, 0, 0, 0, 0, 5, 0, 0 },
        { "in a warp gate", 0, 0, 0x80000000, 0, 0, 13, 0, 0 },
        { "Raziel is not in control", 0, 0, 0, 0x100, 0, 13, 0, 0 },
        { "a script plays the pad", 0, 0, 0, 0, 0x10, 13, 0, 0 },
        { "the pad is off", 0, 0, 0, 0, 0x1, 13, 0, 0 },
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        start(CONTROLS_MODERN);
        theCamera.lock = row[i].lock;
        theCamera.flags = row[i].flags;
        theCamera.instance_mode = row[i].instanceMode;
        theCamera.mode = row[i].mode;
        raziel.flags = row[i].player;
        gameTrackerX.gameFlags = row[i].game;
        readGPBuffer1.data.analogue.xR = 255;
        readGPBuffer1.data.analogue.yR = 0;
        frames(2);
        CHECK(near(turned(), row[i].turn) && near(theCamera.extraXRot, row[i].tilt));
    }
}

static int behind(void) { return abs(((theCamera.focusRotation.z - raziel.rotation.z - 2048 + 2048) & 0xFFF) - 2048) < 16; }

static void test_look(void)
{
    scenario = "look, while he moves, puts the camera behind him and level";
    start(CONTROLS_MODERN);
    can_look = 0;
    theCamera.extraXRot = 200;
    readGPBuffer1.data.pad &= ~(L2 | R2);
    frames(3);
    release();
    frames(60);
    CHECK(behind() && (theCamera.extraXRot == 0) && (theCamera.mode == 13));

    scenario = "a tap of one frame does the same";
    start(CONTROLS_MODERN);
    theCamera.extraXRot = 200;
    readGPBuffer1.data.pad &= ~(L2 | R2);
    frame();
    release();
    frames(60);
    CHECK(behind() && (theCamera.extraXRot == 0));

    scenario = "a held look turns his view with the stick and the mouse";
    start(CONTROLS_MODERN);
    readGPBuffer1.data.pad &= ~(L2 | R2);
    frames(3);
    CHECK((theCamera.mode == 6) && (theCamera.lookRot.x == 0) && (theCamera.lookRot.z == 0));
    readGPBuffer1.data.analogue.xR = 255;
    readGPBuffer1.data.analogue.yR = 0;
    frames(4);
    CHECK(near(theCamera.lookRot.z, -128) && near(theCamera.lookRot.x, 64));
    release();
    readGPBuffer1.data.pad &= ~(L2 | R2);
    mouse[0] = -100;
    mouse[1] = 20;
    frame();
    CHECK(near(theCamera.lookRot.z, -78) && near(theCamera.lookRot.x, 54));
    CHECK(turned() == 0);
}

static void test_classic(void)
{
    scenario = "classic: the stick and the mouse do not move the camera";
    start(CONTROLS_CLASSIC);
    readGPBuffer1.data.analogue.xR = 255;
    readGPBuffer1.data.analogue.yR = 0;
    mouse[0] = mouse[1] = 100;
    frames(5);
    CHECK(still() && !captured && (readGPBuffer1.dataFormat == 0x41));

    scenario = "classic: L2 turns it at the PlayStation's speed";
    release();
    readGPBuffer1.data.pad &= ~L2;
    frames(5);
    CHECK((turned() == 3 * 32) && (theCamera.extraXRot == 0));

    scenario = "classic: a look with the mouse";
    start(CONTROLS_CLASSIC);
    readGPBuffer1.data.pad &= ~(L2 | R2);
    frames(4);
    CHECK((theCamera.mode == 6) && captured);
    mouse[0] = 100;
    mouse[1] = -20;
    frame();
    CHECK((theCamera.lookRot.z == -50) && (theCamera.lookRot.x == 10));
}

static void test_pad(void)
{
    scenario = "modern: the left stick is analog, also after a key";
    start(CONTROLS_MODERN);
    readGPBuffer1.dataFormat = 0x41;
    readGPBuffer1.data.analogue.xL = 200;
    frame();
    CHECK(gameTrackerX.controlCommand[0][3] == 72);

    scenario = "the mouse is free in a pause and in the menus";
    CHECK(captured);
    gameTrackerX.gameMode = PAUSE;
    frames(2);
    CHECK(!captured);
    gameTrackerX.gameMode = 0;
    frame();
    CHECK(captured);
    mainTrackerX.mainState = 8;
    frames(2);
    CHECK(!captured);

    scenario = "movement in a menu does not turn the camera later";
    mouse[0] = 500;
    mainTrackerX.mainState = PLAY;
    frames(2);
    CHECK(turned() == 0);
}

/* --- the options menu --- */

/* a Remaster in Spanish that has only the word of line 84 */
int subtitle_files_get(int language) { (void)language; return 1; }
void port_font_text(char *text) { text[strcspn(text, "\n")] = '\0'; }

FILE *subtitle_file_strings(int language)
{
    FILE *f = tmpfile();
    int i;

    (void)language;
    CHECK(f != NULL);

    for (i = 0; i < 84; i++)
    {
        fputc('\n', f);
    }

    fputs("teclado\n", f);
    rewind(f);
    return f;
}

static void test_menu(void)
{
    static PortSettings file;
    int i;

    scenario = "the page in the options";
    start(CONTROLS_MODERN);
    port_settings_defaults(&file);
    file.vsync = 0;
    strcpy(file.layouts[CONTROLS_CLASSIC].keys[BIND_CROSS], "J");
    CHECK(port_settings_save(&file, ini));
    menu = (menu_t){ .opaque = &gameTrackerX, .nmenus = 1 };
    gameTrackerX.menu = &menu;
    menu_push(&menu, options_menu);
    SHOWS_LINES("sound, controls, game, done");
    press_line("controls", menu_ctrl_engage);
    SHOWS_LINES("layout modern, sensitivity 5, invert horizontal off, invert vertical off, button icons auto, done");

    scenario = "each line changes its setting";
    press_line("sensitivity", menu_ctrl_right);
    press_line("invert horizontal", menu_ctrl_left);
    press_line("invert vertical", menu_ctrl_engage);
    SHOWS_LINES("layout modern, sensitivity 6, invert horizontal on, invert vertical on, button icons auto, done");
    CHECK(applied == 3);

    for (i = 0; i < 12; i++)
    {
        press_line("sensitivity", menu_ctrl_right);
    }

    CHECK(port_settings.cameraSensitivity == 10);

    for (i = 0; i < 12; i++)
    {
        press_line("sensitivity", menu_ctrl_left);
    }

    CHECK(port_settings.cameraSensitivity == 1);

    scenario = "classic has no camera to set, the camera is level and the pad is digital again";
    readGPBuffer1.dataFormat = 0x73;
    theCamera.extraXRot = 200;
    press_line("layout", menu_ctrl_engage);
    SHOWS_LINES("layout classic, invert vertical on, button icons auto, done");
    CHECK((readGPBuffer1.dataFormat == 0x41) && (theCamera.extraXRot == 0));

    scenario = "the file has the four settings, and the rest as it was";
    port_settings_defaults(&file);
    CHECK(port_settings_load(&file, ini));
    CHECK((file.controls == CONTROLS_CLASSIC) && (file.cameraSensitivity == 1) && file.invertCameraX && file.invertAim);
    CHECK(!file.vsync && (strcmp(file.layouts[CONTROLS_CLASSIC].keys[BIND_CROSS], "J") == 0));
    CHECK(port_settings.vsync);

    scenario = "the icons go round in both directions, and the file has the choice";
    press_line("button icons", menu_ctrl_left);
    SHOWS_LINES("layout classic, invert vertical on, button icons keyboard, done");
    port_settings_defaults(&file);
    CHECK(port_settings_load(&file, ini) && (file.buttonIcons == ICONS_KEYBOARD));
    CHECK(port_language_use(LANGUAGE_SPANISH));
    SHOWS_LINES("esquema clásico, invert vertical on, iconos teclado, done");
    CHECK(port_language_use(LANGUAGE_ENGLISH));
    press_line("button icons", menu_ctrl_right);
    press_line("button icons", menu_ctrl_engage);
    SHOWS_LINES("layout classic, invert vertical on, button icons playstation, done");

    scenario = "back to the options";
    press_line("done", menu_ctrl_engage);
    SHOWS_LINES("sound, controls, game, done");
}

int main(void)
{
    int f = mkstemp(ini);

    CHECK(f >= 0);
    close(f);

    test_camera();
    test_locked();
    test_look();
    test_classic();
    test_pad();
    test_menu();

    unlink(ini);
    puts("PASS modern_controls " VARIANT);

    return 0;
}
