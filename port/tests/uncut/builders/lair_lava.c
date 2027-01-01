/* uncut_lair_lava.c: the souls and the sluagh of lair1. The room is an invented one. */
#include "../common/small_room.h"
#include "Game/STREAM.h"
#include "uncut_possession.h"
#include "uncut_routes.h"
#include "port_options.h"

int main(void)
{
    /* MON_ProcessIntro: health 64, back after 120 s, and it stays in lair1. A soul comes back after 15 s */
    static const short sluagh[] = { 8, 1, 64, 0, 9, 1, 120, 0, 14, 1, -4607, -1, 0, 0 }, soul[] = { 9, 1, 15, 0, 0, 0 };
    static const struct { const char *name; int num, id, x, y, z, turn; } want[] =
    {
        { "soul", 1, 6652, -9300, -3100, -500, 0 }, { "soul", 2, 6653, -12000, -300, -500, 0 },
        { "sluagh", 1, 6654, -10700, -3700, -770, 0 }, { "sluagh", 2, 6655, -8700, -5100, 640, 3072 }
    };
    static const Piece4 piece[] = { { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 0, 100 }, { 0, 0, 100 } }, 0, NULL } };
    static const SmallObject object[] = { { "raziel", 0, 413, { 1, 2, 3 }, 0 }, { "morlock", 1, 108, { 4, 5, 6 }, 1 } };
    static const SmallRoom plan = { "lair1", 0, piece, COUNT(piece), object, COUNT(object), 0, 0 };
    Drm d;
    long it, name;
    int i;

    small_room(&d, &plan);
    add_object_name(&d, "morlock");
    lava_creatures(&d);
    CHECK(!d.bad && (g32(&d, T(&d) + T_NUMINTROS) == COUNT(object) + COUNT(want)) && (g32(&d, L_NUMINTROS) == COUNT(object) + COUNT(want)));

    scenario = "the objects of the room stay";
    CHECK((g32(&d, find_intro(&d, "raziel", 0) + I_ID) == 413) && (g32(&d, find_intro(&d, "morlock", 1) + I_ID) == 108));

    for (i = 0; i < COUNT(want); i++)
    {
        const int isSoul = (i < 2);

        scenario = want[i].name;
        it = find_intro(&d, want[i].name, want[i].num);
        CHECK((it != 0) && (g32(&d, it + I_ID) == want[i].id) && (g16(&d, it + I_TURN) == want[i].turn));
        CHECK((g16(&d, it + I_PLACE) == want[i].x) && (g16(&d, it + I_PLACE + 2) == want[i].y) && (g16(&d, it + I_PLACE + 4) == want[i].z));
        CHECK(memcmp(d.body + ptr(&d, it + I_DATA), isSoul ? soul : sluagh, isSoul ? sizeof(soul) : sizeof(sluagh)) == 0);
    }

    scenario = "the room loads the sluagh, and what it had before";
    name = ptr(&d, L_OBJECTS);
    CHECK((strcmp((char *)d.body + name, "morlock") == 0) && (strcmp((char *)d.body + name + 16, "sluagh") == 0) && (d.body[name + 32] == 255));
    drm_free(&d);

    puts("PASS lair lava");

    return 0;
}

/* the touch has its test in possession_health.c */
int port_has_flag(const char *name) { (void)name; CHECK(!"called"); return 0; }
int port_uncut_raziel_away(void) { CHECK(!"called"); return 0; }
int STREAM_IsMorphInProgress() { CHECK(!"called"); return 0; }
Level *STREAM_GetLevelWithID(long id) { (void)id; CHECK(!"called"); return NULL; }
