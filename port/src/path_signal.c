/*
 * The signal "start spline", which the game lost after the February 1999 prototype: a
 * zone of a room starts an object on its path.
 *
 * The E3 demo's skinnr1 has it on the switch in its floor, for the three parts of that floor and for the
 * switch. No room of the disc uses this number. Called from signalInfoList (SIGNAL.c, port/fixups.cmake).
 */
#include "common.h"

/* As February's SIGNAL_HandleStartSpline. It also asked for the bit 0x10000 of flags2, which has another
 * meaning now (the amplified Force) */
long port_path_signal(Instance *instance, Signal *signal)
{
    const Intro *intro = (const Intro *)signal->data.callSignal;

    (void)instance;

    if (intro->instance != NULL)
    {
        if (!(intro->instance->flags & 0x100000))
        {
            intro->instance->flags2 |= 0x1000;      /* its path is not at the end: its first sound (objectOneShotTriggerTbl) */
        }

        intro->instance->flags |= 0x2000000;        /* its path plays (INSTANCE_ProcessFunctions) */
    }

    return 1;
}
