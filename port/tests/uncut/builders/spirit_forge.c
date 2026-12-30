/* uncut_spirit_forge.c: the forge's contents, its scene and that of the energy
 * upgrade, and its place for each texture. The file is included, for its static
 * functions and its table. */
#include "../../../src/uncut/uncut_spirit_forge.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"
#include "../common/floor_area.h"

#include <math.h>

/* the Lost Levels' room, whose scene is far outside it */
static const SmallObject own_object[] =
{
    { "raziel", 0, 50, { 0 }, 0 }, { "mforge", 0, 1433, { 0 }, 0 }, { "marker", 1, 1429, { -26000, -23000, -2560 }, 0 }, { "hostfor", 0, 1432, { 0 }, 0 },
    { "campath", 2, 1431, { -26000, -23000, 0 }, 1 }, { "campath", 1, 1430, { -26000, -25000, 0 }, 1 }
};
static const SmallObject disc_object[] =
{
    { "sluagh", 3, 2222, { -10250, 18371, -1193 }, 0 }, { "sluagh", 2, 2223, { -8618, 16529, -1193 }, 0 }, { "sluagh", 1, 2224, { -11767, 16578, -1193 }, 0 },
    { "portal", 1, 2226, { 1, 2, 3 }, 0 }, { "marker", 2, 2219, { 4, 5, 6 }, 0 }, { "hunter", 2, 2227, { 7, 8, 9 }, 0 }, { "hunter", 1, 2228, { 1, 1, 1 }, 0 },
    { "flamec", 4, 2229, { 0, 0, -745 }, 0 }, { "flamec", 3, 2230, { 0, 0, -745 }, 0 }, { "flamec", 2, 2231, { 0, 0, -745 }, 0 }, { "flamec", 1, 2232, { 0, 0, -745 }, 0 },
    { "eaggotu", 0, 2218, { 2, 2, 2 }, 0 }, { "campath", 6, 2221, { 3, 3, 3 }, 1 }, { "campath", 5, 2220, { 4, 4, 4 }, 1 }
};
static const SmallObject fire_object[] = { { "healthr", 1, 6376, { 700, 700, -80 }, 0 } };

static const SmallRoom plan[FILES] =
{
    [CITY4] = { "city4", 0, NULL, 0, own_object, COUNT(own_object), 1, 0 },
    [DISC] = { "city4", 0, NULL, 0, disc_object, COUNT(disc_object), 1, 0 },
    [FIRE_FORGE] = { "aluka47", 0, NULL, 0, fire_object, COUNT(fire_object), 0, 0 }
};

static Drm level[FILES];

enum { WITHOUT_NOTHING, WITHOUT_PLACE, WITHOUT_WIPE, WITHOUT_STRIKE, WITHOUT_WAIT, WITHOUT_GIFT };

/* a scene of the test's own, with the statements that the builder looks for: event 1 gives the reaver and calls event -1 */
static void add_forge(Drm *d, int without)
{
    static const short here[] = { IF, VARIABLE(1, 0), NUM(0), AND, GAME, ATTR(ATTR_KEYPAD), NUM(32), AND, PLAYER, ATTR(ATTR_POSITION), OBJ(0), ATTR(ATTR_POSITION), AND, ENDIF };
    const short begin[] = { DO, PLAYER, ATTR(ATTR_ENABLEABILITY), NUM((without == WITHOUT_GIFT) ? 5 : 16), SET, CALL(2), VARIABLE(1, 0), NUM(1), SET, DONE };
    const short scene[] = { DO, PLAYER, ATTR(ATTR_STOPCONTROL), END, PLAYER, ATTR((without == WITHOUT_PLACE) ? ATTR_SETROTATION : ATTR_SETPOSITION), OBJ(0), ATTR(ATTR_POSITION), SET, GAME, ATTR((without == WITHOUT_WIPE) ? ATTR_TIMER : ATTR_SCREENWIPE), 11, -1, END, TIMER(50),
        PLAYER, ATTR(ATTR_ANIMATE), ATTR((without == WITHOUT_STRIKE) ? ATTR_STOP : ATTR_START), END, TIMER((without == WITHOUT_WAIT) ? 140 : 150), TIMER(1), DONE };
    long ev = add_event(d, -1), unit = g32(d, L_UNIT_ID);

    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 1429);
    add_action(d, ev, NULL, 0, scene, COUNT(scene), NULL);
    ev = add_event(d, 1);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 1429);
    event_object(d, ev, EVENT_ID_EVENT, 1, unit, 0);
    event_object(d, ev, EVENT_ID_EVENT, -1, unit, 0);
    add_action(d, ev, here, COUNT(here), begin, COUNT(begin), NULL);
}

/* the disc's scene of the upgrade: event 1, which waits until nobody has spoken of it */
static void add_upgrade(Drm *d)
{
    static const short near[] = { IF, VARIABLE(0, 1), NUM(0), AND, ENDIF };
    static const short scene[] = { DO, VARIABLE(0, 1), NUM(1), SET, CAMERA_TARGET(3), TIMER(7), CAMERA_TARGET(4), VOICE(245), TIMER(9), PLAYER, ATTR(ATTR_SETPOSITION), OBJ(2), ATTR(ATTR_POSITION), SET,
        TIMER(11), PLAYER, ATTR(ATTR_LOOKAT), OBJ(1), ATTR(ATTR_POSITION), SET, DONE };
    static const long id[] = { 2218, 2219, 2220, 2221 };
    long ev = add_event(d, 1);
    int i;

    event_object(d, ev, EVENT_ID_EVENT, 1, -9233, 0);

    for (i = 0; i < COUNT(id); i++)
    {
        event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), id[i]);
    }

    add_action(d, ev, near, COUNT(near), scene, COUNT(scene), NULL);
}

static void make_rooms(int without)
{
    int i;

    for (i = 0; i < FILES; i++)
    {
        if (i != CITY3)
        {
            drm_free(&level[i]);
            small_room(&level[i], &plan[i]);
        }
    }

    add_forge(&level[CITY4], without);
    add_upgrade(&level[DISC]);
}

static int contents(void)
{
    return renumber_intros(&level[CITY4], FIRST_ID) && place_scene(&level[CITY4]) && add_guests(level);
}

static void test_contents(void)
{
    static const char *const names[] = { "sluagh", "hunter", "fthrow", "eaggotu", "healthr", "portal" };
    static const struct { const char *name; int num, x, y, z; } place[] =
    {
        { "sluagh", 1, -11767, 16578, -1193 }, { "eaggotu", 0, 2, 2, 2 }
    };
    Drm *d = &level[CITY4];
    static const int ours[] = { 1, 2, 3, 4, 7, 8, 9, 10 };
    static const short steps[][2] = { { 21110, -1270 }, { 21200, -1229 }, { 21290, -1105 }, { 21490, -1105 } };
    long it, keys, seen[64];
    int i, k;

    scenario = "the forge's room has the disc's contents";
    make_rooms(0);
    CHECK(contents() && (g32(d, T(d) + 0x08) == 26) && (g32(d, 0x78) == 26));

    for (i = 0; i < COUNT(disc_object); i++)        /* a save knows them by these IDs */
    {
        it = find_intro(d, disc_object[i].name, disc_object[i].num);

        if (strcmp(disc_object[i].name, "flamec") == 0)     /* its bracket is not in this room */
        {
            CHECK(it == 0);
            continue;
        }

        CHECK((it != 0) && (g32(d, it + 0x14) == disc_object[i].id));
    }

    for (i = 0; i < 26; i++)
    {
        seen[i] = g32(d, ptr(d, T(d) + 0x0C) + i * INTRO_SIZE + 0x14);

        for (k = 0; k < i; k++)
        {
            CHECK(seen[k] != seen[i]);
        }
    }

    for (i = 0; i < COUNT(names); i++)
    {
        CHECK(has_object(d, names[i]));
    }

    CHECK(!has_object(d, "flamec"));

    scenario = "the scene is in the room, and new objects are on its floor";

    for (i = 0; i < COUNT(place); i++)
    {
        it = find_intro(d, place[i].name, place[i].num);
        CHECK((g16(d, it + 0x20) == place[i].x) && (g16(d, it + 0x22) == place[i].y) && (g16(d, it + 0x24) == place[i].z));
    }

    CHECK(g32(d, find_intro(d, "healthr", 1) + 0x14) == 6643);     /* the Fire Forge's keeps 6376 */

    /* The bowl's middle is at -10218, 21842, its rim is 300 wide and at -925, its floor at -1110. The step before it is at -1105 */
    scenario = "the soul is in the middle of the bowl";
    it = find_intro(d, "soul", 1);
    CHECK((g32(d, it + 0x14) == 6647) && (hypot(g16(d, it + 0x20) + 10218, g16(d, it + 0x22) - 21842) < 30) && (g16(d, it + 0x24) > -1080) && (g16(d, it + 0x24) < -925));

    scenario = "the point of the blade is in the bowl";      /* 488 before Raziel and 142 over his feet, in the Fire Forge's clip */
    it = find_intro(d, "marker", 4);
    CHECK((g16(d, it + 0x24) == -1105) && (g16(d, it + 0x22) > 21269) && (g16(d, it + 0x22) < 21842 - 350 - 60));
    CHECK((abs(g16(d, it + 0x20) - 17 + 10218) < 30) && (g16(d, it + 0x22) + 488 > 21842) && (g16(d, it + 0x22) + 488 < 21842 + 100));     /* past the middle */

    scenario = "the button works from the steps before the forge up to the bowl";        /* less than 320 away (widen_forge_place) */
    it = find_intro(d, "marker", 1);
    CHECK((g32(d, it + 0x14) >= 6637) && (g32(d, it + 0x14) < 6643) && (g16(d, it + 0x1C) == 2048));

    for (i = 0; i < COUNT(steps); i++)
    {
        CHECK((abs(steps[i][0] - g16(d, it + 0x22)) < 320) && (abs(steps[i][1] - g16(d, it + 0x24)) < 640));
    }

    scenario = "each camera is a path in this room, and has a target";

    for (i = 0; i < COUNT(ours); i++)
    {
        it = find_intro(d, "campath", ours[i]);
        CHECK((it != 0) && (g32(d, it + 0x2C) == 0x10000));
        keys = ptr(d, ptr(d, ptr(d, it + 0x38)));
        CHECK((g16(d, keys + 2) == g16(d, it + 0x20)) && (hypot(g16(d, keys + 2) + 10218, g16(d, keys + 4) - 21842) < 2000));
    }
}

static void test_scenes(void)
{
    Drm *d = &level[CITY4];
    short w[128], old[128];
    long ev;
    int n, i, voice, gift, wait = 0;

    scenario = "the scene speaks, then gives the reaver";
    CHECK(fit_forge_scene(d, ABILITY));
    n = words_of(d, -1, E_ACTIONS, 0, w, COUNT(w));
    {
        static const short says[] = { GAME, ATTR(ATTR_VOICEPLAY), NUM(395), SET }, gives[] = { PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(16), SET };
        static const short timer[] = { GAME, ATTR(ATTR_TIMER) }, wipe[] = { GAME, ATTR(ATTR_SCREENWIPE) };
        static const short line[] = { GAME, ATTR(ATTR_WAITFORVOICEDONE), END };

        voice = find_statement(w, n, 0, says, COUNT(says));
        gift = find_statement(w, n, 0, gives, COUNT(gives));
        CHECK((voice > find_statement(w, n, 0, wipe, COUNT(wipe))) && (gift > voice));

        for (i = find_statement(w, n, voice, timer, COUNT(timer)); i >= 0; i = find_statement(w, n, statement_end(w, n, i), timer, COUNT(timer)))
        {
            wait += w[i + 3];
        }

        CHECK(wait == 201);     /* the prototype's time. The line can take longer */
        CHECK(find_statement(w, n, gift, line, COUNT(line)) > gift);
        n = words_of(d, 1, E_ACTIONS, 0, w, COUNT(w));
        CHECK((n == 17) && (find_statement(w, n, 0, gives, COUNT(gives)) < 0));     /* the call, and that it was done */
    }

    scenario = "the forge needs the Soul Reaver and the material realm";
    n = words_of(d, 1, E_CONDITIONS, 0, w, COUNT(w));
    {
        static const short reaver[] = { PLAYER, ATTR(ATTR_ABILITY), NUM(3), AND }, material[] = { PLAYER, ATTR(ATTR_MATERIAL), NUM(1), AND };
        static const short button[] = { GAME, ATTR(ATTR_KEYPAD), NUM(32), AND };

        CHECK((find_statement(w, n, 0, reaver, COUNT(reaver)) > 0) && (find_statement(w, n, 0, material, COUNT(material)) > 0) &&
              (find_statement(w, n, 0, button, COUNT(button)) > 0) && (w[n - 1] == ENDIF));
    }

    scenario = "he can press from further away";
    {
        static const short near[] = { OBJ(0), ATTR(ATTR_POSITION), ATTR(ATTR_CYLINDER), 320, 640, PLAYER, ATTR(ATTR_POSITION), AND }, old[] = { PLAYER, ATTR(ATTR_POSITION) };

        CHECK(widen_forge_place(d) && !widen_forge_place(d));
        n = words_of(d, 1, E_CONDITIONS, 0, w, COUNT(w));
        CHECK((find_statement(w, n, 0, near, COUNT(near)) > 0) && (find_statement(w, n, 0, old, COUNT(old)) < 0));
    }

    scenario = "the upgrade has its scene";
    CHECK(add_upgrade_scene(d, &level[DISC]) && (find_event(d, 2) != 0) && (find_event(d, 1) != 0));
    ev = find_event(d, 2);
    CHECK(find_object(d, ev, EVENT_ID_EVENT, O_UNIT, -9233) != 0);
    n = words_of(d, 2, E_ACTIONS, 0, w, COUNT(w));
    CHECK((n == words_of(&level[DISC], 1, E_ACTIONS, 0, old, COUNT(old))));

    for (i = 2218; i <= 2221; i++)
    {
        CHECK(find_object(d, ev, EVENT_ID_INSTANCE, O_ID, i) != 0);
    }

    CHECK(!add_upgrade_scene(d, &level[DISC]));     /* the number is taken */
}

/* the object that word `at` of the script names: its UniqueID, or its number for another kind */
static long object_at(Drm *d, long ev, short object)
{
    long ob = ptr(d, ptr(d, ev + E_OBJECTS) + object * 4);

    return (g16(d, ob) == EVENT_ID_INSTANCE) ? g32(d, ob + 8) : g16(d, ob + 2);
}

/* the action of event 1 with this statement, from `from` on, or -1 */
static int action_with(Drm *d, const short *pattern, int words, int from)
{
    short w[256];
    int i, n;

    for (i = from; i < d->body[find_event(d, 1) + 4]; i++)
    {
        n = words_of(d, 1, E_ACTIONS, i, w, COUNT(w));

        if (find_statement(w, n, 0, pattern, words) >= 0)
        {
            return i;
        }
    }

    return -1;
}

/* the action's only condition: the variable has that value. The room has no signal for its load */
static int waits_for(Drm *d, int action, int variable, int value)
{
    short w[32];

    return (words_of(d, 1, E_CONDITIONS, action, w, COUNT(w)) == 12) && (w[0] == 6) && (object_at(d, find_event(d, 1), w[3]) == 1) && (w[5] == ATTR_VARIABLE) &&
        (w[6] == variable) && (w[8] == value);
}

static void test_sacrifice(void)
{
    static const short dies[] = { 1, ANY, ATTR(ATTR_DESTROY), NUM(265), SET }, waits[] = { 1, ANY, ATTR(ATTR_DESTROY), NUM(266), SET };
    static const short flies[] = { 1, ANY, ATTR(ATTR_DESTROY), NUM(267), SET }, hides[] = { 1, ANY, ATTR(ATTR_HIDE), NUM(1), SET };
    static const short goes[] = { 1, ANY, ATTR(ATTR_DESTROY), NUM(269), SET };
    static const short strikes[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START) };
    static const short his[] = { PLAYER, ATTR(ATTR_STOPCONTROL), END }, all[] = { GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END };
    static const short free_him[] = { PLAYER, ATTR(ATTR_STARTCONTROL), END };
    Drm *d = &level[CITY4];
    short w[256];
    long ev, it;
    int i, k, n, at, action = 0;

    make_rooms(0);

    CHECK(contents() && fit_forge_scene(d, ABILITY) && show_forging(d) && add_sacrifice(d));
    ev = find_event(d, 1);

    scenario = "the forge also needs the soul";
    {
        static const short soul[] = { 1, ANY, ATTR(ATTR_VARIABLE), 2, NUM(1), AND, ENDIF };

        n = words_of(d, 1, E_CONDITIONS, 0, w, COUNT(w));
        at = find_statement(w, n, 0, soul, 6);
        CHECK((at > 0) && (w[n - 1] == ENDIF) && (object_at(d, ev, w[at + 1]) == 1));
    }

    scenario = "Raziel stands on the forge's step";
    n = words_of(d, -1, E_ACTIONS, 0, w, COUNT(w));
    {
        static const short put[] = { PLAYER, ATTR(ATTR_SETPOSITION), 1, ANY, ATTR(ATTR_POSITION), SET };

        at = find_statement(w, n, 0, put, COUNT(put));
        CHECK((at > 0) && (object_at(d, find_event(d, -1), w[at + 4]) == g32(d, find_intro(d, "marker", 4) + 0x14)));
    }

    scenario = "in the forge's scene the soul flies into the blade";
    at = find_statement(w, n, 0, flies, COUNT(flies));
    CHECK((at > find_statement(w, n, 0, strikes, COUNT(strikes))) && (object_at(d, find_event(d, -1), w[at + 1]) == 6647));

    scenario = "then the solved music starts";
    {
        static const short solved[] = { GAME, ATTR(ATTR_SETMUSICMODIFIER), NUM(13), SET };

        CHECK(find_statement(w, n, at, solved, COUNT(solved)) > at);
    }

    scenario = "then he gets the reaver, looks at it, and waits only for the line";
    {
        static const short gives[] = { PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(16), SET }, host[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE), 1, ANY, SET };
        static const short looks[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(2), SET }, line[] = { GAME, ATTR(ATTR_WAITFORVOICEDONE), END };
        static const short timer[] = { GAME, ATTR(ATTR_TIMER) };
        int wait = 0;

        at = find_statement(w, n, at, gives, COUNT(gives));
        CHECK((at > 0) && (find_statement(w, n, at, looks, COUNT(looks)) > at));

        for (i = find_statement(w, n, at, host, COUNT(host)), k = 0; i >= 0; i = find_statement(w, n, statement_end(w, n, i), host, COUNT(host)), k++)
        {
            CHECK(object_at(d, find_event(d, -1), w[i + 6]) == g32(d, find_intro(d, "hostfor", 0) + 0x14));
        }

        CHECK((k == 3) && (find_statement(w, n, at, line, COUNT(line)) > at));

        for (i = find_statement(w, n, 0, timer, COUNT(timer)); i >= 0; i = find_statement(w, n, statement_end(w, n, i), timer, COUNT(timer)))
        {
            wait += w[i + 3];
        }

        CHECK((wait > 150) && (wait < 300));
    }

    scenario = "each hunter has its scene";

    for (i = 1; i <= 2; i++)
    {
        const short want[] = { IF, 1, ANY, ATTR(ATTR_VARIABLE), 1, NUM((short)(i + 1)), AND, 1, ANY, ATTR(ATTR_VARIABLE), 2, NUM(0), AND, 1, ANY, ATTR(ATTR_VARIABLE), 0, NUM(0), AND, ENDIF };
        const long hunter = g32(d, find_intro(d, "hunter", i) + 0x14);

        action = action_with(d, dies, COUNT(dies), action + 1);
        CHECK((action > 0) && (words_of(d, 1, E_CONDITIONS, action, w, COUNT(w)) == COUNT(want)));

        for (k = 0; k < COUNT(want); k++)
        {
            CHECK((want[k] == ANY) ? (object_at(d, ev, w[k]) == 1) : (w[k] == want[k]));
        }

        n = words_of(d, 1, E_ACTIONS, action, w, COUNT(w));
        at = find_statement(w, n, 0, dies, COUNT(dies));
        CHECK(object_at(d, ev, w[at + 1]) == hunter);
        {
            static const short prays[] = { 1, ANY, ATTR(ATTR_DESTROY), NUM(268), SET }, timer[] = { GAME, ATTR(ATTR_TIMER) };
            static const short put[] = { 1, ANY, ATTR(ATTR_SETPOSITION), 1, ANY, ATTR(ATTR_POSITION), SET }, turn[] = { 1, ANY, ATTR(ATTR_SETROTATION), 1, ANY, ATTR(ATTR_ROTATION), SET };
            const int kneels = find_statement(w, n, 0, prays, COUNT(prays));

            CHECK((kneels > 0) && (kneels < at) && (object_at(d, ev, w[kneels + 1]) == hunter));
            CHECK((find_statement(w, n, kneels, timer, COUNT(timer)) < at) && (w[find_statement(w, n, kneels, timer, COUNT(timer)) + 3] >= 60));

            for (k = 0; k < 2; k++)         /* before the forge, and turned to it */
            {
                const int place = find_statement(w, n, 0, k ? turn : put, k ? COUNT(turn) : COUNT(put));

                CHECK((place > 0) && (place < kneels) && (object_at(d, ev, w[place + 1]) == hunter));
                it = intro_of(d, object_at(d, ev, w[place + 5]));
                CHECK((it != 0) && (g16(d, it + 0x22) < 21097) && (g16(d, it + 0x1C) == 2048));
            }
        }
        CHECK((find_statement(w, n, 0, his, COUNT(his)) > 0) && (find_statement(w, n, 0, his, COUNT(his)) < find_statement(w, n, 0, all, COUNT(all))));
        {
            static const short shows[] = { 1, ANY, ATTR(ATTR_UNHIDE), NUM(1), SET }, done[] = { 1, ANY, ATTR(ATTR_VARIABLE), 2, NUM(1), SET };

            k = find_statement(w, n, at, shows, COUNT(shows));
            CHECK((k > at) && (object_at(d, ev, w[k + 1]) == 6647) && (find_statement(w, n, k, done, COUNT(done)) > k));
            CHECK(find_statement(w, n, k, free_him, COUNT(free_him)) > k);
        }
    }

    scenario = "before the sacrifice there is no soul";
    action = action_with(d, hides, COUNT(hides), 1);
    CHECK(action > 0);
    words_of(d, 1, E_ACTIONS, action, w, COUNT(w));
    CHECK(object_at(d, ev, w[3]) == 6647);
    CHECK(waits_for(d, action, 2, 0));

    scenario = "the soul waits until the forge is used";
    action = action_with(d, waits, COUNT(waits), 1);
    CHECK((action > 0) && (action_with(d, waits, COUNT(waits), action + 1) == -1));
    words_of(d, 1, E_ACTIONS, action, w, COUNT(w));
    CHECK(object_at(d, ev, w[3]) == 6647);
    {
        static const short want[] = { IF, 1, ANY, ATTR(ATTR_VARIABLE), 2, NUM(1), AND, 1, ANY, ATTR(ATTR_VARIABLE), 0, NUM(0), AND, ENDIF };

        CHECK(words_of(d, 1, E_CONDITIONS, action, w, COUNT(w)) == COUNT(want));

        for (k = 0; k < COUNT(want); k++)
        {
            CHECK((want[k] == ANY) ? (object_at(d, ev, w[k]) == 1) : (w[k] == want[k]));
        }
    }

    scenario = "a used forge has no soul";
    action = action_with(d, goes, COUNT(goes), 1);
    CHECK(action > 0);
    words_of(d, 1, E_ACTIONS, action, w, COUNT(w));
    CHECK((object_at(d, ev, w[3]) == 6647) && waits_for(d, action, 0, 1));

    scenario = "the room loads the soul's object";
    CHECK(has_object(d, "soul"));
}

/* --- the bowl --- */

/* A bowl on a step, as in the Lost Levels' room, and a claw over it. Each row is a ring of tiles from one radius and height to the next, seen from outside or above */
#define ROUND           12
static const struct { short r0, z0, r1, z1; } ring[] =
{
    { 311, -925, 302, -1110 }, { 525, -1010, 311, -925 }, { 510, -1110, 525, -1010 },
    { 730, -1105, 6, -1105 }, { 750, -1185, 730, -1105 }, { 864, -1260, 750, -1185 }
};
enum { INSIDE, TOP_SIDE, OUTSIDE, STEP, STEP_SIDE, SLOPE, RINGS, TILES = 16, CLAW = RINGS * ROUND + TILES, BOWL_PIECES };

static Drm hall, spare;

static void make_bowl(void)
{
    static Piece4 piece[BOWL_PIECES];
    static const SmallRoom room = { "city4", 0, piece, BOWL_PIECES, NULL, 0, 0, 0 };
    Drm *const both[] = { &hall, &spare };
    int i, k, c;

    for (i = 0; i < RINGS * ROUND; i++)
    {
        for (c = 0; c < 4; c++)
        {
            const double way = (i % ROUND + (c == 1 || c == 2)) * 2 * M_PI / ROUND, r = (c < 2) ? ring[i / ROUND].r0 : ring[i / ROUND].r1;

            piece[i].at[c][0] = (short)rint(bowl[0] + r * cos(way));
            piece[i].at[c][1] = (short)rint(bowl[1] + r * sin(way));
            piece[i].at[c][2] = (c < 2) ? ring[i / ROUND].z0 : ring[i / ROUND].z1;
        }
    }

    for (i = 0; i < TILES; i++)
    {
        const short x = (short)(bowl[0] - 1400 + i % 4 * 700), y = (short)(bowl[1] - 1400 + i / 4 * 700);

        piece[RINGS * ROUND + i] = (Piece4){ { { x, y, -1277 }, { x + 700, y, -1277 }, { x + 700, y + 700, -1277 }, { x, y + 700, -1277 } }, 0, NULL };
    }

    piece[CLAW] = (Piece4){ { { bowl[0] + 330, bowl[1], -790 }, { bowl[0] + 400, bowl[1], -600 }, { bowl[0] + 400, bowl[1] + 50, -600 }, { bowl[0] + 330, bowl[1] + 50, -790 } }, 0, NULL };

    for (i = 0; i < 2; i++)
    {
        long entries, moves;

        drm_free(both[i]);
        small_room(both[i], &room);
        entries = append(both[i], BOWL_PIECES * 2 * ENTRY_SIZE);        /* room for the pieces of the floors */
        memcpy(both[i]->body + entries, both[i]->body + ptr(both[i], T(both[i]) + T_TEXSTART), BOWL_PIECES * ENTRY_SIZE);
        p32(both[i], T(both[i]) + T_TEXSTART, entries);
        p32(both[i], T(both[i]) + T_TEXEND, entries + BOWL_PIECES * 2 * ENTRY_SIZE);

        point_at(both[i], T(both[i]) + T_MORPHCOLOR, append(both[i], BOWL_PIECES * 4 * 2));

        /* the step's top and the claw bend in the spectral realm */
        moves = append(both[i], 3 * MORPH_SIZE);
        point_at(both[i], T(both[i]) + T_MORPHDIFF, moves);

        for (k = 0; k < 3; k++)
        {
            const int v = (k == 0) ? STEP * ROUND * 4 : CLAW * 4;

            p16(both[i], moves + k * MORPH_SIZE, 90);
            p16(both[i], moves + k * MORPH_SIZE + 6, (k < 2) ? v : -1);

            for (c = 0; (c < 3) && (k < 2); c++)
            {
                p16(both[i], moves + k * MORPH_SIZE + 8 + c * 2, piece[v / 4].at[0][c]);
            }
        }
    }
}

/* the corner of that piece: how far from the bowl's middle, and how high */
static int corner_is(int piece, int c, double r, int z)
{
    const long at = ptr(&hall, T(&hall) + T_VERTICES) + (piece * 4 + c) * VERTEX_SIZE;

    return (fabs(hypot(g16(&hall, at) - bowl[0], g16(&hall, at + 2) - bowl[1]) - r) < 1.5) && (g16(&hall, at + 4) == z);
}

static void test_bowl(void)
{
    static const struct { short radius; int z; } empty[] = { { 280, -1105 }, { 100, -1105 }, { 280, -1111 }, { 280, -1277 }, { 700, -1277 }, { 880, -1277 } }, floor[] = { { 100, -1111 }, { 500, -1105 }, { 1000, -1277 } };
    int i, over;
    long leaf, moves;

    make_bowl();
    leaf = ptr(&hall, find_tree(&hall, 0) + 4);

    scenario = "the bowl is smaller, and the step and the claw stay";
    CHECK(fit_bowl(&hall));

    for (i = 0; i < RINGS * ROUND; i++)
    {
        const int moved = (i / ROUND < STEP);

        CHECK(corner_is(i, 0, ring[i / ROUND].r0 * (moved ? 0.67 : 1), ring[i / ROUND].z0) && corner_is(i, 2, ring[i / ROUND].r1 * (moved ? 0.67 : 1), ring[i / ROUND].z1));
    }

    CHECK(corner_is(CLAW, 0, 330, -790) && corner_is(CLAW, 1, 400, -600));
    CHECK(g16(&hall, leaf + 6) >= 173);         /* its sphere has all that moved */

    scenario = "each floor ends where stone stands on it, and the bowl has one of its own";
    CHECK(fit_floors(&hall, &spare) && !hall.bad);

    for (i = 0; i < COUNT(empty); i++)
    {
        floor_area(&hall, empty[i].z, bowl[0] + empty[i].radius, bowl[1] + 11, &over);
        CHECK(over == 0);
    }

    for (i = 0; i < COUNT(floor); i++)
    {
        floor_area(&hall, floor[i].z, bowl[0] + floor[i].radius, bowl[1] + 11, &over);
        CHECK(over == 1);
    }

    CHECK(fabs(floor_area(&hall, -1111, 0, 0, &over) / polygon(ROUND, 302 * 0.67 * 1.04) - 1) < 0.02);      /* under the bowl's side, and not further */
    CHECK(fabs(floor_area(&hall, -1105, 0, 0, &over) / (polygon(ROUND, 730 * 0.95) - polygon(ROUND, 510 * 0.67 * 0.99)) - 1) < 0.02);

    scenario = "the step's side ends in the floor, and he can walk up";

    for (i = STEP_SIDE * ROUND; i < (SLOPE + 1) * ROUND; i++)
    {
        const long low = ptr(&hall, T(&hall) + T_VERTICES) + i * 4 * VERTEX_SIZE, high = low + 3 * VERTEX_SIZE;

        CHECK((i < SLOPE * ROUND) || corner_is(i, 0, 864 * 1.12, -1282));
        CHECK(hypot(g16(&hall, low) - g16(&hall, high), g16(&hall, low + 2) - g16(&hall, high + 2)) * cos(M_PI / ROUND) > g16(&hall, high + 4) - g16(&hall, low + 4));      /* less than 45 degrees */
    }

    scenario = "the step does not bend in the spectral realm, as its new tiles do not. The claw does";
    moves = ptr(&hall, T(&hall) + T_MORPHDIFF);
    CHECK((g16(&hall, moves) == 0) && (g16(&hall, moves + MORPH_SIZE) == 90));

    scenario = "a room without the bowl";
    make_bowl();

    for (i = INSIDE * ROUND * 4; i < STEP * ROUND * 4; i++)
    {
        p16(&hall, ptr(&hall, T(&hall) + T_VERTICES) + i * VERTEX_SIZE, 20000);
    }

    CHECK(!fit_bowl(&hall));

    scenario = "an outline without corners takes no floor away";
    make_bowl();
    CHECK(!cut_floor(&hall, &spare, NULL, 0, FLOOR) && (floor_area(&hall, -1277, 0, 0, &over) > 0));

    scenario = "a step without its top";
    make_bowl();

    for (i = STEP * ROUND * 4; i < (STEP + 1) * ROUND * 4; i++)
    {
        p16(&hall, ptr(&hall, T(&hall) + T_VERTICES) + i * VERTEX_SIZE + 4, -1000);
    }

    CHECK(!fit_floors(&hall, &spare));
    drm_free(&hall);
    drm_free(&spare);
}

static void test_refusals(void)
{
    static const struct { const char *name; int without; } scene[] =
    {
        { "a scene without a wipe", WITHOUT_WIPE }, { "a scene that does not strike", WITHOUT_STRIKE }, { "a scene with another wait", WITHOUT_WAIT },
        { "an event that gives something else", WITHOUT_GIFT }
    };
    static const struct { const char *name, *object; int num; } own[] =
    {
        { "the forge's room lacks its marker", "marker", 1 }, { "the forge's room lacks its camera", "campath", 1 }, { "the forge's room lacks its camera's target", "campath", 2 }
    };
    int i;

    for (i = 0; i < COUNT(scene); i++)
    {
        scenario = scene[i].name;
        make_rooms(scene[i].without);
        CHECK(!fit_forge_scene(&level[CITY4], ABILITY));
    }

    scenario = "an event with an empty script";
    make_rooms(0);
    p16(&level[CITY4], ptr(&level[CITY4], ptr(&level[CITY4], find_event(&level[CITY4], 1) + E_ACTIONS)), 0);
    CHECK(!fit_forge_scene(&level[CITY4], ABILITY));

    scenario = "a room without its events";
    make_rooms(0);
    cut_pointer(&level[CITY4], L_EVENTS);
    CHECK(!fit_forge_scene(&level[CITY4], ABILITY));

    scenario = "the disc's room lacks an enemy";
    make_rooms(0);
    p32(&level[DISC], find_intro(&level[DISC], "hunter", 2) + 0x10, 9);
    CHECK(!contents());

    for (i = 0; i < COUNT(own); i++)
    {
        scenario = own[i].name;
        make_rooms(0);
        p32(&level[CITY4], find_intro(&level[CITY4], own[i].object, own[i].num) + 0x10, 19);
        CHECK(!contents() && !level[CITY4].bad);
    }

    scenario = "a scene that puts Raziel nowhere";
    make_rooms(WITHOUT_PLACE);
    CHECK(contents() && fit_forge_scene(&level[CITY4], ABILITY) && !show_forging(&level[CITY4]));
}

int main(void)
{
    int i;

    test_contents();
    test_scenes();
    test_sacrifice();
    test_bowl();
    test_refusals();
    scenario = "each image has its own place";

    for (i = CITY4; i <= CITY3; i++)
    {
        CHECK(first_clash(moves, COUNT(moves), copies, COUNT(copies), i) == -1);
    }

    for (i = 0; i < FILES; i++)
    {
        drm_free(&level[i]);
    }

    puts("PASS spirit forge");

    return 0;
}
