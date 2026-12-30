/* uncut_lair_state.c: the double door of the Smokestack (lair4) stays open, and the amplified
 * force breaks the wall of lair10. The rooms are small ones of the test's own. Their scripts
 * hide and show terrain groups. The built rooms go through the game's loader, and the scripts
 * run in the game's event code (EVENT.c). */
#include "uncut_routes.h"
#include "../common/level_image.h"

enum { LAIR4, LAIR10, UNIT_COUNT };
enum { LEAF_ID = 7, MARKER_ID, INSTANCES = 2 };
enum { GROUPS = 8, HIT = 0x400, AMPLIFIED_HIT = 0x404 };       /* the marks of a bolt (PHYSOBS.c) */

/* What a room looks like before and after its script: the flags of its groups. 1 is not drawn, 2
 * is not solid, 0x40 is sunlight. */
typedef struct
{
    int event;
    unsigned short before[GROUPS], after[GROUPS];
} Groups;

static const Groups state[UNIT_COUNT] =
{
    { 1, { 0, 1, 1 }, { 0, 3, 1 } },
    { 3, { 0, 0, 3, 0x41, 1, 0, 0, 0 }, { 0, 0, 3, 0x40, 0, 3, 3, 0x40 } }
};

static Image images[UNIT_COUNT];
static int added;
static unsigned char *built[UNIT_COUNT];
static long built_size[UNIT_COUNT];

static void make_lair4(int number, int groups)
{
    enum { WALL, LEAF, OTHER, DOOR };
    static const short force_hits[] = { IF, VARIABLE(DOOR, 0), NUM(0), AND, OBJ(LEAF), ATTR(ATTR_FORCED), NUM(1), AND, ENDIF };
    static const short opens[] =
    {
        DO, VARIABLE(DOOR, 0), NUM(1), SET, OBJ(WALL), ATTR(ATTR_HIDE), NUM(1), SET, OBJ(LEAF), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(30), SET, DONE
    };
    Image *im = &images[LAIR4];
    long objects[4], codes[2];

    level(im, "lair4", GROUPS);
    path_intro(im, "lairdr", 1, LEAF_ID);
    objects[WALL] = object(im, (groups == 1) ? EVENT_ID_TGROUP : EVENT_ID_EVENT, 1, im->unit, 0);
    objects[LEAF] = object(im, EVENT_ID_INSTANCE, 0, im->unit, LEAF_ID);
    objects[OTHER] = object(im, EVENT_ID_TGROUP, 2, im->unit, 0);
    objects[DOOR] = object(im, EVENT_ID_EVENT, number, im->unit, 0);
    codes[0] = script(im, force_hits, COUNT(force_hits));
    codes[1] = script(im, opens, COUNT(opens));
    event(im, number, objects, 4, codes, 1);
    finish(im);
}

/* `first` is what the first condition waits for, and `second` is the second one's */
static void make_lair10(int number, int groups, int first, int second)
{
    enum { MARKER, WALL, BROKEN, BEAMS, SHAFT, FLOOR, SELF };
    const short marker_hit[] = { IF, OBJ(MARKER), ATTR(first), NUM(1), AND, VARIABLE(SELF, 0), NUM(0), AND, ENDIF };
    const short debug_key[] = { IF, GAME, ATTR(second), NUM(144), AND, VARIABLE(SELF, 0), NUM(0), AND, ENDIF };
    static const short breaks[] =
    {
        DO, OBJ(BEAMS), ATTR(ATTR_HIDE), NUM(1), SET, OBJ(WALL), ATTR(ATTR_HIDE), NUM(1), SET, OBJ(SHAFT), ATTR(ATTR_UNHIDE), NUM(1), SET,
        OBJ(BROKEN), ATTR(ATTR_UNHIDE), NUM(1), SET, OBJ(FLOOR), ATTR(ATTR_SUNLIGHT), NUM(1), SET, VARIABLE(SELF, 0), NUM(1), SET, DONE
    };
    Image *im = &images[LAIR10];
    long objects[7], codes[4];

    level(im, "lair10", GROUPS);
    intro(im, "hitme", 0, MARKER_ID, 0, 0, 0);
    objects[MARKER] = object(im, EVENT_ID_INSTANCE, 0, im->unit, MARKER_ID);
    objects[WALL] = object(im, EVENT_ID_TGROUP, 5, im->unit, 0);
    objects[BROKEN] = object(im, EVENT_ID_TGROUP, 4, im->unit, 0);
    objects[BEAMS] = object(im, EVENT_ID_TGROUP, 6, im->unit, 0);
    objects[SHAFT] = object(im, EVENT_ID_TGROUP, 3, im->unit, 0);
    objects[FLOOR] = object(im, (groups == 5) ? EVENT_ID_TGROUP : EVENT_ID_EVENT, 7, im->unit, 0);
    objects[SELF] = object(im, EVENT_ID_EVENT, number, im->unit, 0);
    codes[0] = script(im, marker_hit, COUNT(marker_hit));
    codes[1] = 0;
    codes[2] = script(im, debug_key, COUNT(debug_key));
    codes[3] = script(im, breaks, COUNT(breaks));
    event(im, number, objects, 7, codes, 2);
    finish(im);
}

static void make_images(void)
{
    make_lair4(1, 1);
    make_lair10(3, 5, ATTR_FORCED, ATTR_KEYPAD);
}

static int build(char *report, size_t size)
{
    Drm d[UNIT_COUNT];
    int i, ok;

    (void)report;
    (void)size;

    for (i = 0; i < UNIT_COUNT; i++)
    {
        unsigned char *file = file_of(&images[i], &built_size[i]);

        CHECK(level_load(&d[i], file, built_size[i]));
        free(file);
    }

    ok = lair_state(&d[LAIR4], &d[LAIR10]);

    for (i = 0; i < UNIT_COUNT; i++)
    {
        free(built[i]);
        built[i] = ok ? drm_save(&d[i], &built_size[i]) : NULL;
        drm_free(&d[i]);
    }

    return ok;
}

/* the builder's header has these names too, for files */
#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

static int voice_length(int number)
{
    (void)number;
    return 0;
}

static BSPTree *group(int room, int number)
{
    return &levels[room]->terrain->BSPTreeArray[number];
}

static short *variable(int room)
{
    return &find_event(room, state[room].event)->eventVariables[0];
}

/* The rooms load: their groups are as in the file, and the events have the variable of the save. */
static void load_rooms(int done)
{
    static const Prop prop[INSTANCES] = { { LAIR4, LEAF_ID }, { LAIR10, MARKER_ID } };
    int i, k;

    make_images();
    CHECK(build(NULL, 0));

    for (i = 0; i < UNIT_COUNT; i++)
    {
        load_unit(i, built[i], built_size[i]);
    }

    start_units(prop);

    for (i = 0; i < UNIT_COUNT; i++)
    {
        for (k = 0; k < GROUPS; k++)
        {
            group(i, k)->flags = (short)state[i].before[k];
        }

        *variable(i) = (short)done;
    }
}

/* the room's groups and its variable are as before the script, or as after it */
static int room_is(int room, int done)
{
    const unsigned short *flags = done ? state[room].after : state[room].before;
    int k, ok = (*variable(room) == done);

    for (k = 0; k < GROUPS; k++)
    {
        ok = ok && ((group(room, k)->flags & 0x43) == flags[k]);
    }

    return ok;
}

int main(void)
{
    static const int wall[] = { 4, 5 };        /* the broken one, and the whole one */
    unsigned i;

    scenario = "the door and the wall wait";
    load_rooms(0);
    run(3);
    CHECK(room_is(LAIR4, 0) && room_is(LAIR10, 0));
    expect("");

    scenario = "the force opens the door";
    props[0].flags |= 0x80000000;
    run(1);
    CHECK(room_is(LAIR4, 1) && room_is(LAIR10, 0));
    expect("play lairdr#1 to 30\n");

    for (i = 0; i < COUNT(wall); i++)
    {
        scenario = "the plain force does nothing to the wall";
        load_rooms(0);
        group(LAIR10, wall[i])->flags |= HIT;
        run(3);
        CHECK(room_is(LAIR10, 0));

        scenario = "the amplified force breaks the wall";
        group(LAIR10, wall[i])->flags |= AMPLIFIED_HIT;
        run(1);
        CHECK(room_is(LAIR10, 1) && room_is(LAIR4, 0));
        expect("");
    }

    scenario = "a bolt at the light does nothing";
    load_rooms(0);
    group(LAIR10, 6)->flags |= AMPLIFIED_HIT;
    group(LAIR10, 3)->flags |= AMPLIFIED_HIT;
    run(3);
    CHECK(room_is(LAIR10, 0));

    scenario = "after a return, the doorway and the wall are open, and the leaf stays where it is";
    load_rooms(1);
    run(3);
    CHECK(room_is(LAIR4, 1) && room_is(LAIR10, 1));
    expect("");

    scenario = "rooms that are not as expected";

    for (i = 0; i < 6; i++)
    {
        make_images();

        switch (i)
        {
        case 0: make_lair4(2, 1); break;                                /* no script */
        case 1: make_lair4(1, 0); break;                                /* hides no group */
        case 2: make_lair10(1, 5, ATTR_FORCED, ATTR_KEYPAD); break;
        case 3: make_lair10(3, 4, ATTR_FORCED, ATTR_KEYPAD); break;     /* changes four groups */
        case 4: make_lair10(3, 5, ATTR_DEAD, ATTR_KEYPAD); break;       /* waits for something else */
        case 5: make_lair10(3, 5, ATTR_FORCED, ATTR_DEAD); break;
        }

        CHECK(!build(NULL, 0));
    }

    for (i = 0; i < UNIT_COUNT; i++)
    {
        free(built[i]);
    }

    free_units();
    puts("PASS lair state");

    return 0;
}
