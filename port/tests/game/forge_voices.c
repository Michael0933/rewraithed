/* uncut_content.c: only the first of the forges speaks. */
#include "../common/check.h"
#include "Game/DEBUG.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"

#include <string.h>

enum { NO_VOICE = -1 };

/* the ability of each forge: its reaver's bit */
static const struct
{
    const char *name;
    long unit, voice, ability;
} forge[] =
{
    { "the Fire Forge", 7008, 409, 0x8000 }, { "the Water Forge", 21429, 395, 0x2000 }, { "the Sunlight Forge", 18356, 395, 0x1000 },
    { "the Spirit Forge", 3408, 395, 0x10000 }, { "the Stone Forge", -27782, 395, 0x4000 }, { "the Sound Forge", -4755, 395, 0x20000 }
};

GameTracker gameTrackerX;
unsigned long debugRazielFlags1, debugRazielFlags2, debugRazielFlags3;
DebugMenuLine standardMenu[] = { { DEBUG_LINE_TYPE_ENDLIST }, { DEBUG_LINE_TYPE_ENDLIST } };

long port_uncut_forge_voice(long number);

static Instance raziel;
static unsigned long abilities;
static int uncut = 1;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    CHECK((instance == &raziel) && (query == queryRazielAbilities));

    return abilities;
}

int main(void)
{
    int i, k;

    gameTrackerX.playerInstance = &raziel;

    for (i = 0; i < COUNT(forge); i++)
    {
        scenario = forge[i].name;
        raziel.currentStreamUnitID = forge[i].unit;
        abilities = 0x9 | forge[i].ability;             /* its own reaver does not keep it quiet */
        CHECK(port_uncut_forge_voice(forge[i].voice) == forge[i].voice);

        for (k = 0; k < COUNT(forge); k++)
        {
            abilities = 0x9 | forge[k].ability;
            CHECK(port_uncut_forge_voice(forge[i].voice) == ((k == i) ? forge[i].voice : NO_VOICE));
            CHECK(port_uncut_forge_voice(300) == 300);  /* another line */
        }

        uncut = 0;
        CHECK(port_uncut_forge_voice(forge[i].voice) == forge[i].voice);
        uncut = 1;
    }

    raziel.currentStreamUnitID = 1;
    CHECK(port_uncut_forge_voice(395) == 395);          /* another room */

    puts("PASS forge voices");

    return 0;
}
