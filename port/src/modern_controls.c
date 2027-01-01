/*
 * Modern controls: the mouse or the right stick turns and tilts the camera,
 * one button looks around, and the left stick is analog. A page of the options
 * menu changes between this layout and the Classic one.
 *
 *  - port_modern_frame reports an analog pad to the game (GAMEPAD.c), which has
 *    the analog movement. Called from port_input_frame (input_hooks.c).
 *  - port_modern_camera turns the camera as L2 and R2 do, and tilts it with
 *    extraXRot. Called from CAMERA_Control (fixup).
 *  - port_modern_look turns Raziel's view while he looks around or aims.
 *    Called from port_mouse_look (input_hooks.c).
 *  - port_modern_menu is the page. Called from options_menu (fixup).
 */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMEPAD.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUFACE.h"
#include "Game/PLAYER.h"

#include "game_options.h"
#include "language.h"
#include "modern_controls.h"
#include "settings.h"

int port_game_step(int value, long *rest);  /* gpu_hooks.c */
void CAMERA_CenterCamera(Camera *camera);   /* CAMERA.c */
int do_pop_menu(void *gt, long param, menu_ctrl_t ctrl);    /* MENUDEFS.c */

extern GameTracker gameTrackerX;
extern ControllerPacket gpbuffer1;          /* GAMEPAD.c */

enum { PAD_DIGITAL = 0x41, PAD_ANALOG = 0x73 };

/* An axis of the right stick rests near 128 and moves 127 to each side. */
enum { STICK_MIDDLE = 128, STICK_DEAD = 24, STICK_EDGE = 127, STICK_FULL = 128 };

enum
{
    PARTS_PER_UNIT = 20,    /* the speeds count parts of a unit. 4096 units are a full turn */
    STICK_TURN_SPEED = 2,   /* sensitivity 5: 64 units in a PlayStation frame (L2 and R2: 32) */
    STICK_TILT_SPEED = 1,   /* sensitivity 5: 32 units in a PlayStation frame */
    MOUSE_SPEED = 4         /* sensitivity 5: 1 unit for each pixel */
};

enum { TILT_LOWEST = -800, TILT_HIGHEST = 400 };

/* the mouse's movement in this frame of play */
static int mouse_x;
static int mouse_y;

void port_modern_frame(int playing)
{
    mouse_x = 0;
    mouse_y = 0;

    if (port_settings.controls != CONTROLS_MODERN)
    {
        return;
    }

    /* PsyCross makes the pad digital again at each key press. */
    readGPBuffer1.dataFormat = PAD_ANALOG;

#ifndef PORT_ANDROID_CONTROLS
    if (playing)
    {
        port_mouse_move(&mouse_x, &mouse_y);
    }
#else
    (void)playing;
#endif
}

/* -STICK_FULL to STICK_FULL, 0 in the dead zone */
static int stick(int value)
{
    int size = abs(value - STICK_MIDDLE) - STICK_DEAD;

    if (size <= 0)
    {
        return 0;
    }

    size = MIN(size * STICK_FULL / (STICK_EDGE - STICK_DEAD), STICK_FULL);

    return (value < STICK_MIDDLE) ? -size : size;
}

/* The whole steps in value. The remainder stays in rest for the next frame, so
 * slow movements also turn. */
static int whole_steps(int value, int size, int *rest)
{
    int steps;

    *rest += value;
    steps = *rest / size;
    *rest -= steps * size;

    return steps;
}

/* The turn to the right and the tilt up in this frame, in steps of size. */
static void view_input(int size, int *turn, int *tilt)
{
    static long stick_rest[2];
    static int rest[2];
    int sensitivity = port_settings.cameraSensitivity;
    int x;
    int y;

    *turn = 0;
    *tilt = 0;

    /* a script plays the pad, or the pad is off (GAMEPAD_Commands) */
    if (gameTrackerX.gameFlags & 0x11)
    {
        return;
    }

    x = port_game_step(stick(gpbuffer1.data.analogue.xR) * sensitivity * STICK_TURN_SPEED, &stick_rest[0]);
    y = port_game_step(stick(gpbuffer1.data.analogue.yR) * sensitivity * STICK_TILT_SPEED, &stick_rest[1]);

    /* The mouse gives a distance, so the length of the frame does not matter. */
    x += mouse_x * sensitivity * MOUSE_SPEED;
    y += mouse_y * sensitivity * MOUSE_SPEED;

    *turn = whole_steps(port_settings.invertCameraX ? -x : x, size, &rest[0]);
    *tilt = whole_steps(port_settings.invertAim ? y : -y, size, &rest[1]);
}

/* lookmode: L2 and R2 are both held */
void port_modern_camera(Camera *camera, int lookmode)
{
    int turn;
    int tilt;

    if (port_settings.controls != CONTROLS_MODERN)
    {
        return;
    }

    /* Look levels the camera. While Raziel cannot look around, it also goes
     * behind him. After a look around, the game itself moves it there. */
    if (lookmode)
    {
        camera->extraXRot = 0;

        if ((gameTrackerX.controlCommand[0][1] & 0xC00) && (PLAYER_OkToLookAround(camera->focusInstance) == 0))
        {
            CAMERA_CenterCamera(camera);
        }

        return;
    }

    /* The game starts to look around at the second frame. This press had one. */
    if ((camera->lookTimer == 1) && (PLAYER_OkToLookAround(camera->focusInstance) != 0))
    {
        CAMERA_CenterCamera(camera);
    }

    view_input(PARTS_PER_UNIT, &turn, &tilt);

    if (turn != 0)
    {
        camera->rotDirection = (turn > 0) ? -1 : 1;
        camera->forced_movement = 1;
        camera->data.Follow.stopTimer = 0xE5A20000;

        camera->focusRotation.z = (camera->focusRotation.z - turn) & 0xFFF;
        camera->targetFocusRotation.z = camera->collisionTargetFocusRotation.z = camera->focusRotation.z;
    }

    if (!(camera->lock & 0x2))
    {
        camera->extraXRot = MAX(TILT_LOWEST, MIN(camera->extraXRot + tilt, TILT_HIGHEST));
    }
}

/* half as fast as the camera */
void port_modern_look(short *rotx, short *rotz)
{
    int turn;
    int tilt;

    view_input(PARTS_PER_UNIT * 2, &turn, &tilt);

    *rotx += tilt;
    *rotz -= turn;
}

/* --- the page of the options menu ------------------------------------------- */

/* Saves a choice and applies it at once. */
static void set_control(int *setting, int value)
{
    port_option_set(setting, value);
    port_apply_controls();

    /* Classic has a digital pad and cannot level the camera. */
    if (port_settings.controls == CONTROLS_CLASSIC)
    {
        readGPBuffer1.dataFormat = PAD_DIGITAL;
        theCamera.extraXRot = 0;
    }
}

/* setting: the address of a setting with the values 0 and 1 */
static int do_switch(void *gt, long setting, menu_ctrl_t ctrl)
{
    (void)gt;

    if (!port_option_is_change(ctrl))
    {
        return 0;
    }

    set_control((int *)setting, !*(int *)setting);

    return 1;
}

static int do_sensitivity(void *gt, long param, menu_ctrl_t ctrl)
{
    int sensitivity = port_settings.cameraSensitivity;

    (void)gt;
    (void)param;

    if ((ctrl != menu_ctrl_left) && (ctrl != menu_ctrl_right))
    {
        return 0;
    }

    sensitivity += (ctrl == menu_ctrl_right) ? 1 : -1;

    if ((sensitivity >= 1) && (sensitivity <= CAMERA_SENSITIVITY_MAX))
    {
        set_control(&port_settings.cameraSensitivity, sensitivity);
    }

    return 1;
}

/* The next set of icons in the hints (button_icons.c), or the one before. */
static int do_icons(void *gt, long param, menu_ctrl_t ctrl)
{
    (void)gt;
    (void)param;

    if (!port_option_is_change(ctrl))
    {
        return 0;
    }

    port_option_set(&port_settings.buttonIcons, (port_settings.buttonIcons + ((ctrl == menu_ctrl_left) ? ICONS_COUNT - 1 : 1)) % ICONS_COUNT);

    return 1;
}

/* The layout is the first line, so it stays in its place when Classic hides the
 * lines of the camera. */
int port_modern_menu(void *gt, int index)
{
    menu_t *menu = ((GameTracker *)gt)->menu;
    int modern = (port_settings.controls == CONTROLS_MODERN), icons = port_settings.buttonIcons;

    MENUFACE_ChangeStateRandomly(index);

    menu_item_flags(menu, NULL, 0, 4, port_text(TEXT_CONTROLS));
    menu_item(menu, do_switch, (long)&port_settings.controls, "%s %s", port_text(TEXT_LAYOUT), port_text(modern ? TEXT_MODERN : TEXT_CLASSIC));

    if (modern)
    {
        menu_item(menu, do_sensitivity, 0, "%s %d", port_text(TEXT_SENSITIVITY), port_settings.cameraSensitivity);
        menu_item(menu, do_switch, (long)&port_settings.invertCameraX, "%s %s",
            port_text(TEXT_INVERT_X), port_text(port_settings.invertCameraX ? TEXT_ON : TEXT_OFF));
    }

    menu_item(menu, do_switch, (long)&port_settings.invertAim, "%s %s",
        port_text(TEXT_INVERT_Y), port_text(port_settings.invertAim ? TEXT_ON : TEXT_OFF));
    menu_item(menu, do_icons, 0, "%s %s", port_text(TEXT_ICONS),
        (icons == ICONS_KEYBOARD) ? port_text(TEXT_KEYBOARD) : port_icon_names[icons]);
    menu_item(menu, do_pop_menu, 0, localstr_get(LOCALSTR_done));

    return (index < 0) ? 1 : index;
}
