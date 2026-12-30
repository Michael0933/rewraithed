/*
 * -uncut: the glyph menu does not wait for a crate that slides, falls or flips.
 * Raziel can shift while a crate is in the air.
 *
 * The retail game keeps the press until each crate of the room lies still, because
 * a moving crate also blocks "Save game". The prototypes up to June 1999 do not wait.
 * Thrown enemies and other objects in flight still block the menu, and "Save game"
 * waits for crates as before.
 *
 * A retail crate moves on while the menu is open. With -uncut it stands still, as the
 * other objects do: InitPhysicalObject (PHYSOBS.c) does not set the flag for it (fixup).
 *
 * Called from StateHandlerIdle (RAZIEL.c) (fixup).
 */
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/PHYSOBS.h"
#include "uncut_crate_menu.h"
#include "port_options.h"

#define NO_SAVE         0x4             /* GameTracker.streamFlags */
#define OTHER_REALM     0x10000000      /* Instance.flags2: it stands still, and INSTANCE_ProcessFunctions does not ask it */
#define PUSH_BLOCK      8               /* PhysObProperties.Type */

int port_uncut_menu_waits(void)
{
    Instance *instance;

    if (!(gameTrackerX.streamFlags & NO_SAVE))
    {
        return 0;
    }

    if (!port_has_flag("-uncut"))
    {
        return 1;
    }

    for (instance = gameTrackerX.instanceList->first; instance != NULL; instance = instance->next)
    {
        if ((!(instance->flags2 & OTHER_REALM)) && (INSTANCE_Query(instance, queryBlockSave) != 0) && (CheckPhysObAbility(instance, PUSH_BLOCK) == 0))
        {
            return 1;
        }
    }

    return 0;
}
