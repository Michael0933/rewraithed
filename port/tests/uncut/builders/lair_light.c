/* uncut_lair_light.c: light in the Smokestack's spectral realm. The rooms are small ones
 * of the test's own. A room has four pieces of wall in a row, 1,000 apart, and February's
 * lacks the last one. */
#include "uncut_routes.h"
#include "../../common/check.h"
#include "../common/small_room.h"

enum { ROOMS = 3 };

#define WALL(x)         { { { x, 0, 0 }, { (x) + 100, 0, 0 }, { (x) + 100, 0, 100 }, { x, 0, 100 } }, 0, NULL }
#define UNLIT           (4 | (4 << 5) | (4 << 10))
#define LIT(g, b)       (((g) << 5) | ((b) << 10))

static const Piece4 piece[] = { WALL(0), WALL(1000), WALL(2000), WALL(3000) };

static Drm level[ROOMS * 2];
static LinkRoom room[ROOMS * 2];

/* the spectral light of the piece's four corners */
static void set_piece(Drm *d, int number, int light)
{
    int k;

    for (k = 0; k < 4; k++)
    {
        p16(d, ptr(d, T(d) + T_MORPHCOLOR) + (number * 4 + k) * 2, light);
        d->body[ptr(d, T(d) + T_VERTICES) + (number * 4 + k) * VERTEX_SIZE + 8] = (unsigned char)(70 + number);
    }
}

static int piece_has(Drm *d, int number, int light)
{
    int k, ok = 1;

    for (k = 0; k < 4; k++)
    {
        ok = ok && ((g16(d, ptr(d, T(d) + T_MORPHCOLOR) + (number * 4 + k) * 2) & 0x7FFF) == light) &&
            (d->body[ptr(d, T(d) + T_VERTICES) + (number * 4 + k) * VERTEX_SIZE + 8] == 70 + number);       /* the material realm's stays */
    }

    return ok;
}

/* The first piece has light in both rooms, twice as much here. The second one has none here. */
static void make_rooms(void)
{
    int i;

    for (i = 0; i < ROOMS * 2; i++)
    {
        const SmallRoom plan = { "lair", 0, piece, (i < ROOMS) ? 4 : 3, NULL, 0, 0, 0 };

        drm_free(&level[i]);
        small_room(&level[i], &plan);
        point_at(&level[i], T(&level[i]) + T_MORPHCOLOR, append(&level[i], plan.pieces * 4 * 2));
        set_piece(&level[i], 0, (i < ROOMS) ? LIT(20, 10) : LIT(10, 5));
        set_piece(&level[i], 1, (i < ROOMS) ? UNLIT : (i == ROOMS + 2) ? 0 : LIT(6, 9));        /* the shafts of the third room are black */
        set_piece(&level[i], 2, UNLIT);

        if (i < ROOMS)
        {
            set_piece(&level[i], 3, UNLIT);
        }
    }
}

int main(void)
{
    int i;

    make_rooms();
    scenario = "the grey faces have light";
    CHECK(lair_light_route.change(level, room, NULL) == NULL);

    for (i = 0; i < 2; i++)
    {
        CHECK(piece_has(&level[i], 0, LIT(20, 10)) && piece_has(&level[i], 1, LIT(12, 18)));
        CHECK(piece_has(&level[i], 2, LIT(12, 18)) && piece_has(&level[i], 3, LIT(12, 18)));    /* that of the nearest one */
    }

    scenario = "the shafts of daylight are dark, and nothing else changes";
    CHECK(piece_has(&level[2], 0, LIT(20, 10)) && piece_has(&level[2], 1, 0) && piece_has(&level[2], 2, UNLIT) && piece_has(&level[2], 3, UNLIT));

    for (i = 0; i < ROOMS * 2; i++)
    {
        scenario = "a room without spectral light";
        make_rooms();
        cut_pointer(&level[i], T(&level[i]) + T_MORPHCOLOR);
        CHECK(lair_light_route.change(level, room, NULL) != NULL);
    }

    scenario = "February has no light either";
    make_rooms();
    set_piece(&level[ROOMS], 1, UNLIT);
    CHECK(lair_light_route.change(level, room, NULL) != NULL);

    for (i = 0; i < ROOMS * 2; i++)
    {
        drm_free(&level[i]);
    }

    puts("PASS lair light");

    return 0;
}
