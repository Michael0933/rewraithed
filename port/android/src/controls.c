/* Android controller options are fixed for the lifetime of the SDL game. */
#include "common.h"
#include "settings.h"

extern ControllerPacket gpbuffer1;
extern GameTracker gameTrackerX;
extern int host_control_options(void);
extern int port_game_step(int value, long *rest);

/* Same bits as ControlMenu.java. */
enum { CAMERA_STICK = 8,
       INVERT_X = 16, INVERT_Y = 32 };

static int options(void)
{
    static int value = -1;
    if (value < 0) value = host_control_options();
    return value;
}

/* PsyCross fills the analogue bytes even in digital mode. The game uses
 * only the left stick for locomotion. Rescale past the dead zone. */
static int stick(int raw, int inverse)
{
    /* Modern controls already consume the right stick for orbit and aim. */
    if (port_settings.controls == CONTROLS_MODERN) return 0;
    if (!(options() & CAMERA_STICK) || gpbuffer1.transStatus != 0 ||
        !gpbuffer1.dataFormat || gameTrackerX.gameMode == 4 || gameTrackerX.gameMode == 6 ||
        (gameTrackerX.gameFlags & 0x10)) return 0;
    int value = raw - 128;
    if (value >= -24 && value <= 24) return 0;
    value += value > 0 ? -24 : 24;
    return (options() & inverse) ? -value : value;
}

void port_android_orbit(Camera *camera)
{
    static long rest;
    int x = stick(gpbuffer1.data.analogue.xR, INVERT_X);
    if (!x) return;
    int turn = port_game_step(-x * 48 / 104, &rest);
    camera->rotDirection = x > 0 ? -1 : 1;
    camera->focusRotation.z = (camera->focusRotation.z + turn) & 4095;
    camera->targetFocusRotation.z = camera->collisionTargetFocusRotation.z = camera->focusRotation.z;
    camera->lastModTime = gameTrackerX.frameCount;
    camera->forced_movement = 1;
    camera->data.Follow.stopTimer = 0xE5A20000;
}

/* Apply a temporary offset before the game's pitch limits and damping.
 * Releasing the stick returns to the terrain-following angle. */
int port_android_pitch(Camera *camera)
{
    if ((camera->lock & 2) || (camera->flags & 0x10000) ||
        (camera->mode != 0 && camera->mode != 12 && camera->mode != 4 && camera->mode != 13))
        return 0;
    return -stick(gpbuffer1.data.analogue.yR, INVERT_Y) * 4;
}

void port_android_aim(short *pitch, short *yaw)
{
    static long vertical, horizontal;
    *pitch -= port_game_step(stick(gpbuffer1.data.analogue.yR, INVERT_Y) / 4, &vertical);
    *yaw -= port_game_step(stick(gpbuffer1.data.analogue.xR, INVERT_X) / 3, &horizontal);
}
