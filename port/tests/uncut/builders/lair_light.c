/* uncut_lair_light.c: light in the Smokestack's spectral realm. The rooms are small ones
 * of the test's own. A room has four pieces of wall in a row, 1,000 apart, and February's
 * lacks the last one. */
#include "uncut_routes.h"
#include "../../common/check.h"
#include "../common/fog.h"
#include "../common/small_room.h"

enum { ROOMS = 3, STONE_ROOMS = ROOMS * 2, LEVELS = STONE_ROOMS + 2 };      /* then February's, then mrlock10 and mrlock12 */

#define WALL(x)         { { { x, 0, 0 }, { (x) + 100, 0, 0 }, { (x) + 100, 0, 100 }, { x, 0, 100 } }, 0, NULL }
#define UNLIT           (4 | (4 << 5) | (4 << 10))
#define LIT(g, b)       (((g) << 5) | ((b) << 10))

static const Piece4 piece[] = { WALL(0), WALL(1000), WALL(2000), WALL(3000) };

static Drm level[LEVELS];
static LinkRoom room[LEVELS];

/* uncut_tiles.c has a test of its own. Here each room says how many tiles were repaired. */
static int tiles[LEVELS];

int straighten_tiles(Drm *d, Drm *like)
{
    const int repaired = tiles[d - level];

    CHECK((like == NULL) && !d->bad);
    tiles[d - level] = 0;

    return repaired;
}

/* a script that changes terrain groups, as lair_state looks for it */
static void add_script(Drm *d, int number, int groups)
{
    static const short hit[] = { IF, OBJ(0), ATTR(ATTR_FORCED), NUM(1), AND, ENDIF }, key[] = { IF, GAME, ATTR(ATTR_KEYPAD), NUM(144), AND, ENDIF };
    short hide[2 + 5 * 8 + 1] = { DO };
    long ev = add_event(d, number);
    int n = 2, i;

    for (i = 0; i < groups; i++, n += 8)
    {
        const short one[] = { OBJ(event_object(d, ev, EVENT_ID_TGROUP, i + 1, g32(d, L_UNIT_ID), 0)), ATTR(ATTR_HIDE), NUM(1), SET };

        memcpy(hide + n, one, sizeof(one));
    }

    hide[n] = DONE;
    add_action(d, ev, hit, COUNT(hit), hide, n + 1, NULL);
    add_action(d, ev, key, COUNT(key), hide, n + 1, NULL);
}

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
    static const int turned[LEVELS] = { 0, 37, 63, 0, 0, 0, 6, 76 };
    int i;

    memcpy(tiles, turned, sizeof(tiles));

    for (i = 0; i < LEVELS; i++)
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

    add_script(&level[1], 1, 1);        /* lair4's door */
    add_script(&level[2], 3, 5);        /* lair10's wall */
}

/* what is not as expected, or "" */
static const char *room_report(void)
{
    const char *why = lair_light_route.change(level, room, NULL);

    return (why != NULL) ? why : "";
}

int main(void)
{
    int i;

    make_rooms();
    scenario = "the grey faces have light";
    CHECK(lair_light_route.change(level, room, NULL) == NULL);

    for (i = 0; i < LEVELS; i++)
    {
        CHECK(tiles[i] == 0);           /* each room with turned tiles went through the repair */
    }

    for (i = 0; i < 2; i++)
    {
        CHECK(piece_has(&level[i], 0, LIT(20, 10)) && piece_has(&level[i], 1, LIT(12, 18)));
        CHECK(piece_has(&level[i], 2, LIT(12, 18)) && piece_has(&level[i], 3, LIT(12, 18)));    /* that of the nearest one */
    }

    scenario = "the shafts of daylight are dark, and nothing else changes";
    CHECK(piece_has(&level[2], 0, LIT(20, 10)) && piece_has(&level[2], 1, 0) && piece_has(&level[2], 2, UNLIT) && piece_has(&level[2], 3, UNLIT));

    scenario = "lair1 gets a fog, and the others keep theirs";
    check_fog((Level *)level[0].body, 7000, 10000);
    check_fog((Level *)level[1].body, 0, 0);
    check_fog((Level *)level[2].body, 0, 0);

    for (i = 0; i < ROOMS * 2; i++)
    {
        scenario = "a room without spectral light";
        make_rooms();
        cut_pointer(&level[i], T(&level[i]) + T_MORPHCOLOR);
        CHECK(lair_light_route.change(level, room, NULL) != NULL);
    }

    for (i = 0; i < LEVELS; i++)
    {
        scenario = "a room with another count of turned tiles";
        make_rooms();
        tiles[i]--;
        CHECK((strcmp(room_report(), "the tiles of lair4, lair10, mrlock10 or mrlock12 are not as expected") == 0) == ((i == 1) || (i == 2) || (i >= STONE_ROOMS)));
    }

    scenario = "February has no light either";
    make_rooms();
    set_piece(&level[ROOMS], 1, UNLIT);
    CHECK(lair_light_route.change(level, room, NULL) != NULL);

    scenario = "lair4 without its door";
    make_rooms();
    p16(&level[1], find_event(&level[1], 1), 2);
    CHECK(strcmp(lair_light_route.change(level, room, NULL), "the door of lair4 or the wall of lair10 is not as expected") == 0);

    for (i = 0; i < LEVELS; i++)
    {
        drm_free(&level[i]);
    }

    puts("PASS lair light");

    return 0;
}
