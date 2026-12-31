/* uncut_scene_block.c: the scene of the Pinnacle shows the bridge and the views of the Cathedral. Each has its own textures
 * while the camera is there. Raziel's room has its own again after that. */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"
#include "Game/STREAM.h"
#include "uncut_image.h"
#include "uncut_scene_block.h"
#include "../../common/check.h"

#include <string.h>

enum { WORDS = BLOCK_W * BLOCK_H, OWN = 11, OTHER_ROOM = 12, FIRST_FILE = 20, FOLLOWS = 13, PATH = 5 };

GameTracker gameTrackerX;
Camera theCamera;

static unsigned short memory[WORDS];        /* the place of the room's block */
static unsigned short files[3][CRM_SIZE / 2];
static const char *const names[] = { "treat14.crm", "pipes1.crm", "pipes7.crm" };
static int uncut, copies, damaged;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }

const unsigned char *port_mod_file_data(const char *path, long *size)
{
    int i;

    for (i = 0; i < COUNT(names); i++)
    {
        if (strstr(path, names[i]) != NULL)
        {
            *size = damaged ? 100 : CRM_SIZE;

            return (const unsigned char *)files[i];
        }
    }

    return NULL;
}

static void check_place(const RECT16 *rect)
{
    CHECK((rect->x == BLOCK_W) && (rect->y == 0) && (rect->w == BLOCK_W) && (rect->h == BLOCK_H));
    copies++;
}

int port_LoadImage(RECT16 *rect, u_long *p)
{
    check_place(rect);
    memcpy(memory, p, sizeof(memory));

    return 0;
}

int port_StoreImage(RECT16 *rect, u_long *p)
{
    check_place(rect);
    memcpy(p, memory, sizeof(memory));

    return 0;
}

int __wrap_DrawSync(int mode) { return mode; }

static void fill(unsigned short *block, int value)
{
    int i;

    for (i = 0; i < WORDS; i++)
    {
        block[i] = (unsigned short)value;
    }
}

/* the block that the picture of this room has. All of it is from one place */
static int shows(const char *room, int id, int mode)
{
    StreamUnit unit = { 0 };

    strcpy(unit.baseAreaName, room);
    unit.StreamUnitID = id;
    theCamera.mode = mode;
    port_uncut_scene_block(&unit);
    CHECK(memory[0] == memory[WORDS - 1]);

    return memory[0];
}

static void raziel_in(const char *room, int id, int block)
{
    strcpy(gameTrackerX.baseAreaName, room);
    gameTrackerX.StreamUnitID = id;
    fill(memory, block);
    copies = 0;
}

int main(void)
{
    int i;

    for (i = 0; i < COUNT(files); i++)
    {
        fill(files[i] + CRM_HEADER / 2, FIRST_FILE + i);
    }

    scenario = "each room of the scene has its own textures, and the Pinnacle has its own again";
    uncut = 1;
    raziel_in("cathy56", 1, OWN);
    CHECK((shows("cathy56", 1, PATH) == OWN) && (copies == 0));
    CHECK(shows("treat14", 2, PATH) == FIRST_FILE);
    CHECK((shows("treat14", 2, PATH) == FIRST_FILE) && (copies == 2));      /* one time only */
    CHECK(shows("cathy56", 1, PATH) == OWN);
    CHECK((shows("pipes1", 3, PATH) == FIRST_FILE + 1) && (shows("pipes7", 9, PATH) == FIRST_FILE + 2) && (shows("cathy56", 1, PATH) == OWN));

    scenario = "a skip in a far room gives the textures back";
    CHECK((shows("pipes7", 9, PATH) == FIRST_FILE + 2) && (shows("cathy56", 1, FOLLOWS) == OWN));

    scenario = "a load in a far room: the new room has brought its own";
    CHECK(shows("pipes7", 9, PATH) == FIRST_FILE + 2);
    raziel_in("city1", 5, OTHER_ROOM);
    CHECK((shows("city1", 5, FOLLOWS) == OTHER_ROOM) && (copies == 0));

    scenario = "the bridge has its usual textures from its own room, from others, and without the scene's camera";
    CHECK(shows("treat14", 2, PATH) == OTHER_ROOM);
    raziel_in("cathy56", 1, OWN);
    CHECK(shows("treat14", 2, FOLLOWS) == OWN);
    raziel_in("treat14", 2, OWN);
    CHECK((shows("treat14", 2, PATH) == OWN) && (copies == 0));

    scenario = "a view without its file, or with a damaged one";
    raziel_in("cathy56", 1, OWN);
    CHECK((shows("pipes3", 6, PATH) == OWN) && (shows("cathy56", 1, PATH) == OWN));
    damaged = 1;
    CHECK((shows("pipes1", 3, PATH) == OWN) && (copies == 0));
    damaged = 0;

    scenario = "nothing changes without -uncut";
    uncut = 0;
    CHECK((shows("pipes1", 3, PATH) == OWN) && (copies == 0));
    printf("PASS scene block\n");

    return 0;
}
