/*
 * -uncut: the textures of the rooms that the scene of the Pinnacle shows (uncut_pinnacle_scene.c). The game has
 * the texture block of Raziel's room only. A room beside it shows what the two blocks share, which is enough
 * for a doorway. The scene stands in the bridge treat14 and in the views of the Cathedral's rooms (uncut_pipe_views.c),
 * and the game loads nothing while a line plays. The ending has views of its own (uncut_ending_views.c). So the block comes from the files that -uncut made at the
 * start, which are in memory. Raziel's room gets its own back after it.
 *
 * Called from GAMELOOP_DisplayFrame (fixup).
 */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"

#include "port/gpu_hooks.h"
#include "port_options.h"
#include "../mod_files.h"
#include "uncut_ending.h"
#include "uncut_pipe_views.h"
#include "uncut_scene_block.h"

#include <string.h>

#define SCENE_CAMERA    5       /* its mode on a path */

static long brought;            /* the unit whose block is there in place of that of Raziel's room, or 0 */
static long home;               /* and his room */

static int is_far_room(const StreamUnit *unit)
{
    return (theCamera.mode == SCENE_CAMERA) && (unit->StreamUnitID != gameTrackerX.StreamUnitID) &&
        ((strncmp(unit->baseAreaName, PIPE_VIEW, sizeof(PIPE_VIEW) - 1) == 0) || (strncmp(unit->baseAreaName, ENDING_VIEW, sizeof(ENDING_VIEW) - 1) == 0) ||
            ((strcmpi((char *)unit->baseAreaName, "treat14") == 0) && (strcmpi(gameTrackerX.baseAreaName, "cathy56") == 0)));
}

void port_uncut_scene_block(StreamUnit *shown)
{
    static unsigned short own[BLOCK_W * BLOCK_H];
    RECT place = { BLOCK_W, 0, BLOCK_W, BLOCK_H };
    const unsigned char *file;
    char path[64];
    long size;

    if (!port_has_flag("-uncut") || (brought == (is_far_room(shown) ? shown->StreamUnitID : 0)))
    {
        return;
    }

    if (!is_far_room(shown))
    {
        if (home == gameTrackerX.StreamUnitID)      /* another room brought its own block already */
        {
            LoadImage(&place, (u_long *)own);
        }

        brought = 0;
        return;
    }

    area_path(shown->baseAreaName, "crm", path, sizeof(path));

    if (((file = port_mod_file_data(path, &size)) == NULL) || (size != CRM_SIZE))
    {
        return;
    }

    if (brought == 0)
    {
        StoreImage(&place, (u_long *)own);
        DrawSync(0);
        home = gameTrackerX.StreamUnitID;
    }

    LoadImage(&place, (u_long *)(file + CRM_HEADER));
    brought = shown->StreamUnitID;
}
