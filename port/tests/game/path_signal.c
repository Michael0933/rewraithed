/*
 * The signal "start spline" of the E3 demo's rooms (path_signal.c) in the game's own signal code: the floor of
 * skinnr1 falls when he steps on its switch.
 */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/SIGNAL.h"
#include "../common/check.h"

#include <string.h>

void COLLIDE_HandleSignal(Instance *instance, Signal *signal, long numSignals, int dontForceDoSignal);

enum { START_SPLINE = 27, CAMERA_SMOOTH = 5, END = 15, AT_THE_END = 0x100000, PLAYS = 0x2000000, SOUND = 0x1000 };

GameTracker gameTrackerX;
Camera theCamera;

static long smooth;
void CAMERA_SetSmoothValue(Camera *camera, long value) { CHECK(camera == &theCamera); smooth = value; }

static Instance raziel, enemy, part[2];
static Intro floorPart[2], notThere;
static long room[16], moved[16];
static const long list[] = { 4, 1, START_SPLINE, 0, START_SPLINE, 0, START_SPLINE, 0, CAMERA_SMOOTH, 1234, END };
static Level level;

/* the trigger of a room: two parts of the floor and an object that is not there. The camera after them shows that the game goes on */
static MultiSignal *trigger(void)
{
    memset(part, 0, sizeof(part));
    memcpy(room, list, sizeof(list));
    room[3] = (long)&floorPart[0];
    room[5] = (long)&notThere;
    room[7] = (long)&floorPart[1];
    floorPart[0].instance = &part[0];
    floorPart[1].instance = &part[1];
    gameTrackerX.playerInstance = &raziel;
    smooth = 0;

    return (MultiSignal *)room;
}

static void step_on(Instance *who, MultiSignal *on)
{
    COLLIDE_HandleSignal(who, on->signalList, on->numSignals, 0);
}

int main(void)
{
    MultiSignal *on = trigger();

    scenario = "he steps on the switch";
    step_on(&raziel, on);
    CHECK((part[0].flags == PLAYS) && (part[1].flags == PLAYS) && (part[0].flags2 == SOUND) && (part[1].flags2 == SOUND));
    CHECK(smooth == 1234);

    scenario = "a path that is at its end has no sound";
    trigger();
    part[0].flags = AT_THE_END;
    step_on(&raziel, on);
    CHECK((part[0].flags == (AT_THE_END | PLAYS)) && (part[0].flags2 == 0) && (part[1].flags2 == SOUND));

    scenario = "an enemy on the switch";
    trigger();
    step_on(&enemy, on);
    CHECK((part[0].flags == 0) && (part[1].flags == 0) && (smooth == 0));

    scenario = "the game finds the trigger after it";
    trigger();
    room[11] = 0;
    room[12] = 2;
    room[13] = END;
    level.SignalListStart = on;
    level.SignalListEnd = (MultiSignal *)&room[14];
    CHECK(SIGNAL_FindSignal(&level, 2) == (MultiSignal *)&room[11]);

    scenario = "the room moves in memory";
    trigger();
    memcpy(moved, room, sizeof(room));
    CHECK(SIGNAL_RelocateSignal((MultiSignal *)moved, sizeof(Intro)) == (MultiSignal *)&moved[11]);
    CHECK((moved[3] == (long)&floorPart[1]) && (moved[5] == (long)(&notThere + 1)) && (moved[9] == 1234));

    printf("PASS path_signal " VARIANT "\n");

    return 0;
}
