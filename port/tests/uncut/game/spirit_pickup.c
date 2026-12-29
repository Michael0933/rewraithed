/* The altar's gift: the pickup that teaches the Spirit Glyph (UpdateEngagementList
 * in SENSES.c), the energy of each glyph's pickup, and Raziel's save (RAZIEL.c). */
#include "uncut_glyphs.h"
#include "uncut_spirit.h"
#include "../common/object_files.h"
#include "Game/DEBUG.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/PHYSOBS.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/SAVEINFO.h"
#include "Game/STATE.h"

#include <string.h>

enum { SPIRIT_BIT = 1 << 25, OTHER_GLYPHS = 0x1FC0000, FIRST_GLYPH = 1 << 18, SOUND_GLYPH = 1 << 20, WATER_GLYPH = 1 << 21, GLYPH = 3, UPGRADE = 5 };

GameTracker gameTrackerX;
unsigned long debugRazielFlags1, debugRazielFlags2, debugRazielFlags3;

void UpdateEngagementList(evCollideInstanceStatsData *Ptr, Player *player);

static int uncut;
static Object raziel_object = { .numAnims = 231 };
static MATRIX pose[19];
static Instance raziel = { .object = &raziel_object, .matrix = pose };
static PhysObCollectibleProperties thing;
static Object thing_object;
static Instance thing_instance = { .object = &thing_object };
static int taken;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if (instance == &raziel)
    {
        return RazielQuery(instance, query);
    }

    return (query == queryWhatAmI) ? 0x20 : (query == queryPhysicalCollectibleData) ? (uintptr_t)&thing : (query == queryIDMatrix) ? (uintptr_t)&pose[0] : 0;
}

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    CHECK((instance == &thing_instance) && (message == 0x800026) && (data == 0));
    taken++;
}

void HUD_Setup_Chit_Count(int chits)
{
    (void)chits;
}

long MATH3D_DistanceBetweenPositions(Position *a, Position *b)
{
    (void)a;
    (void)b;

    return 0;
}

static void take_thing(const char *name, int class, int value)
{
    evCollideInstanceStatsData near = { .instance = &thing_instance };
    Player player = { 0 };

    thing_object.name = (char *)name;
    thing = (PhysObCollectibleProperties){ .collectClass = class, .collectValue = value, .distance = 100 };
    taken = 0;
    UpdateEngagementList(&near, &player);
    CHECK(taken == 1);
}

static void take(const char *name, int value)
{
    take_thing(name, GLYPH, value);
}

static void load(unsigned long glyphs, int most)
{
    RazielPost(&raziel, 0x100007, SetControlSaveDataData(sizeof(PlayerSaveData), &(PlayerSaveData){ .abilities = glyphs, .manaMax = most }));
}

static int most_energy(void)
{
    return RazielQuery(&raziel, queryManaMax);
}

/* The pickups of a disc of the test's own. The high byte of the value is the energy that the disc gives. */
static const struct { const char *name, *file; int value, retail, uncut; } glyphs[] =
{
    { "gforce__", "gforce", 0x502, 5, 5 }, { "gstone__", "gstone", 0x104, 1, 1 }, { "gsound__", "gsound", 0x908, 9, 10 },
    { "gwater__", "gwater", 0x310, 3, 3 }, { "gfire___", "gfire", 0x720, 7, 7 }, { "gsnlght_", "gsnlght", 0xB40, 11, 4 }, { "ispirit_", "", 2, 0, 16 }
};

/* `ctx`: the file that is missing */
static unsigned char *read_pickup(void *ctx, const char *path, long *length)
{
    char expected[64];
    int i;

    for (i = 0; i < COUNT(glyphs); i++)
    {
        snprintf(expected, sizeof(expected), "\\kain2\\object\\%s\\%s.drm", glyphs[i].file, glyphs[i].file);

        if ((strcmp(path, expected) == 0) && (strcmp(glyphs[i].file, ctx) != 0))
        {
            Drm d = { 0 };
            long data;

            append(&d, sizeof(Object));
            data = append(&d, sizeof(PhysObCollectibleProperties));
            point_at(&d, offsetof(Object, data), data);
            p16(&d, data + offsetof(PhysObCollectibleProperties, collectValue), glyphs[i].value);
            save_object(&d, DISC);

            return copy_of(file[DISC], size[DISC], length);
        }
    }

    CHECK(strstr(path, ctx) != NULL);

    return NULL;
}

/* The energy that each pickup adds */
static void check_energy(void)
{
    int i, sum = 0;

    for (i = 0; i < COUNT(glyphs); i++)
    {
        scenario = glyphs[i].name;
        uncut = 0;
        load(0, 0);
        take(glyphs[i].name, glyphs[i].value);
        CHECK(most_energy() == glyphs[i].retail);

        uncut = 1;
        load(0, 0);
        take(glyphs[i].name, glyphs[i].value);
        CHECK((most_energy() == glyphs[i].uncut) && (RazielQuery(&raziel, queryMana) == glyphs[i].uncut));
    }

    scenario = "all pickups, and the limit";
    load(0, 0);

    for (i = 0; i < COUNT(glyphs); i++)
    {
        take(glyphs[i].name, glyphs[i].value);
        take(glyphs[i].name, glyphs[i].value);          /* the second one gives nothing */
        sum += glyphs[i].uncut;
        CHECK(most_energy() == sum);
    }

    for (i = 0; i < 5; i++)
    {
        take_thing("eaggotu_", UPGRADE, 5);
    }

    CHECK((sum + 5 * 5 > 52) && (most_energy() == 52));
}

/* A save from before the Spirit Glyph brought energy, and Sound brought more than the disc's */
static void check_old_save(void)
{
    static const struct { const char *name; int uncut; unsigned long glyphs; int most, now; } saves[] =
    {
        { "an old save gets the energy of its glyphs", 1, SPIRIT_BIT | SOUND_GLYPH | FIRST_GLYPH, 14, 31 },
        { "all glyphs", 1, SPIRIT_BIT | OTHER_GLYPHS, 36, 46 }, { "a save with upgrades keeps its energy", 1, SPIRIT_BIT | FIRST_GLYPH, 40, 40 },
        { "each glyph has its own energy", 1, WATER_GLYPH, 1, 3 }, { "no glyph", 1, 0x3F, 4, 4 }, { "without -uncut a save stays as it is", 0, OTHER_GLYPHS, 6, 6 }
    };
    int i;

    CHECK(port_uncut_glyph_pickups(read_pickup, "none"));

    for (i = 0; i < COUNT(saves); i++)
    {
        scenario = saves[i].name;
        uncut = saves[i].uncut;
        load(saves[i].glyphs, saves[i].most);
        CHECK(most_energy() == saves[i].now);
        RazielPost(&raziel, 0x100007, RazielQuery(&raziel, querySaveData));
        CHECK(most_energy() == saves[i].now);           /* a second load changes nothing */
    }

    scenario = "a pickup is missing on the disc";
    CHECK(!port_uncut_glyph_pickups(read_pickup, "gwater"));
}

static unsigned long knows(void)
{
    return RazielQuery(&raziel, queryRazielAbilities);
}

int main(void)
{
    /* The pickup of February has the number of the first glyph. */
    scenario = "without -uncut a pickup gives what its number says";
    gameTrackerX.playerInstance = &raziel;
    take("ispirit_", 2);
    CHECK(knows() == FIRST_GLYPH);

    scenario = "the altar's pickup gives the Spirit Glyph alone";
    load(0, 0);
    uncut = 1;
    take("ispirit_", 2);
    CHECK(knows() == SPIRIT_BIT);
    CHECK(debugRazielFlags1 == SPIRIT_BIT);     /* the game copies it to the abilities in each frame */

    scenario = "the other glyphs' pickups keep their own";
    take("iforce__", 2);
    CHECK(knows() == (SPIRIT_BIT | FIRST_GLYPH));

    scenario = "a save keeps it";
    {
        evControlSaveDataData *saved = (evControlSaveDataData *)RazielQuery(&raziel, querySaveData);

        load(OTHER_GLYPHS, 0);
        CHECK(port_uncut_spirit_ability() == 0);        /* a save with the seven glyphs, from before the altar */
        RazielPost(&raziel, 0x100007, (uintptr_t)saved);
        CHECK((knows() == (SPIRIT_BIT | FIRST_GLYPH)) && (port_uncut_spirit_ability() == SPIRIT_BIT));
    }

    check_energy();
    check_old_save();

    puts("PASS spirit pickup");

    return 0;
}
