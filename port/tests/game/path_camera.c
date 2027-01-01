/* A camera that a room puts on a path of its own (CAMERA_SetMode, mode 4). Its first turn is
 * from the point of the path that is nearest to the place opposite the camera. The first step
 * on the path (CAMERA_SplineHelpMove) goes on from there. The path is a square round Raziel,
 * open at the end. */
#include "common.h"
#include "Game/CAMERA.h"
#include "../common/check.h"

#define SIDE        1848    /* half of the square. The camera is FAR from Raziel, 765 beside the middle of a side */
#define FAR         2000
#define KEYS        8

void CAMERA_SplineHelpMove(Camera *camera);     /* CAMERA.c, not in its header */

GameTracker gameTrackerX;

int port_kain3_lens(int retail) { return retail; }

static Instance raziel = { .position = { 500, -700, 90 } };

int main(void)
{
    static const signed char corner[KEYS][2] = { { 0, -1 }, { 1, -1 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 } };
    static SplineKey key[KEYS];
    static Spline spline = { .key = key, .numkeys = KEYS, .flags = 1 };
    static MultiSpline path = { .positional = &spline };
    int i;

    for (i = 0; i < KEYS; i++)
    {
        key[i].count = 20;
        key[i].point = (vecS){ raziel.position.x + corner[i][0] * SIDE, raziel.position.y + corner[i][1] * SIDE, raziel.position.z };
    }

    scenario = "the first turn on a path";

    /* the part of the path that is opposite the camera, from each side */
    for (i = 0; i < KEYS - 1; i++)
    {
        static Camera camera;
        short turn = (short)((256 + i * 512 + 2048) & 0xFFF);

        camera = (Camera){ .mode = 13, .stack = -1, .focusInstance = &raziel, .focusPoint = raziel.position, .targetFocusPoint = raziel.position,
            .targetFocusDistance = FAR, .focusRotation.z = turn, .targetFocusRotation.z = turn, .Spline00 = &path };
        CAMERA_SetMode(&camera, 4);
        CHECK((camera.mode == 4) && (camera.data.Cinematic.splinecam_helpkey == i));
        CAMERA_SplineHelpMove(&camera);
        CHECK(camera.data.Cinematic.splinecam_helpkey == i);
    }

    puts("PASS path_camera " VARIANT);

    return 0;
}
