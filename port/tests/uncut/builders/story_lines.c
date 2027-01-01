/* uncut_story_lines.c: which line the Elder God says after the Priestess, Turel and the third Kain fight. He speaks
 * in the room on the way out of each fight, and at his place. Ariel is gone after the second Kain.
 * The rooms are small ones of the test, with the scenes and the counters that the builder looks for. The three
 * bosses' rooms are not loaded: their flags are in the save, as in play. The game's event code (EVENT.c) runs
 * the scripts, and its save code (SAVEINFO.c) has the flags. */
#include "uncut_routes.h"
#include "../common/level_image.h"

#include <math.h>

enum { ELDER, CITY, LAIR, RETREAT, BELFRY, COURT, UNIT_COUNT, INSTANCES = 1 };

static const char *const unit_name[UNIT_COUNT] = { "under1", "city9", "lair11", "retreat1", "aluka44", "pillars1" };
static Image images[UNIT_COUNT];
static Drm rooms[UNIT_COUNT];

enum { PLACE_ID = 1, START_ID };

#define LOOK            PLAYER, ATTR(ATTR_LOOKAT), OBJ(0), ATTR(ATTR_POSITION), SET
#define LOOKS_AHEAD     PLAYER, ATTR(ATTR_STOPLOOKAT), NUM(1), SET
#define HOLD            PLAYER, ATTR(ATTR_STOPCONTROL), END
#define FREE            PLAYER, ATTR(ATTR_STARTCONTROL), END
#define SAID            GAME, ATTR(ATTR_WAITFORVOICEDONE), END

/* a scene of his place. The briefing has one look, and the hint four */
static void says(Image *im, int number, int voice, int hint, int waits)
{
    const short briefing[] = { DO, HOLD, PLAYER, ATTR(ATTR_SETPOSITION), OBJ(0), ATTR(ATTR_POSITION), SET, VOICE(voice), TIMER(35), LOOK, TIMER(350), FREE, DONE };
    const short waiting[] = { DO, HOLD, VOICE(voice), TIMER(35), LOOK, TIMER(560), SAID, FREE, DONE };
    const short hints[] =
    {
        DO, TIMER(3), HOLD, VOICE(voice), TIMER(45), LOOK, TIMER(70), LOOK, TIMER(95), LOOK, TIMER(130), LOOK, TIMER(43), LOOKS_AHEAD, TIMER(6), FREE, DONE
    };
    long place = object(im, EVENT_ID_INSTANCE, 0, im->unit, PLACE_ID);

    if (hint)
    {
        scene(im, number, &place, 1, hints, COUNT(hints));
    }
    else
    {
        scene(im, number, &place, 1, waits ? waiting : briefing, waits ? COUNT(waiting) : COUNT(briefing));
    }
}

/* under1: the briefings and the hints for a count of 4 and of 6. He is at the Elder God's place while variable 4 is 1 */
static void make_elder(void)
{
    static const struct { short scene, count, voice, hint; } row[] = { { -6, 4, 376, 0 }, { -17, 6, 397, 0 }, { -15, 4, 449, 1 }, { -18, 6, 397, 1 } };
    Image *im = &images[ELDER];
    long objects[1 + COUNT(row)], codes[2 * COUNT(row)];
    int i;

    level(im, unit_name[ELDER], 1);
    intro(im, "marker", 3, PLACE_ID, 100, 200, 300);
    objects[0] = object(im, EVENT_ID_EVENT, 2, im->unit, 0);

    for (i = 0; i < COUNT(row); i++)
    {
        const short brief_if[] = { IF, VARIABLE(0, 0), NUM(row[i].count), AND, VARIABLE(0, 1), NUM(1), AND, ENDIF };
        const short brief_do[] = { DO, TIMER(7), CALL(1 + i), LOOKS_AHEAD, VARIABLE(0, 1), NUM(0), SET, DONE };
        const short hint_if[] = { IF, VARIABLE(0, 3), NUM(0), AND, VARIABLE(0, 0), NUM(row[i].count), AND, VARIABLE(0, 4), NUM(1), AND, ENDIF };
        const short hint_do[] = { DO, TIMER(5), CALL(1 + i), VARIABLE(0, 3), NUM(1), SET, DONE };

        objects[1 + i] = object(im, EVENT_ID_EVENT, row[i].scene, im->unit, 0);
        codes[i * 2] = row[i].hint ? script(im, hint_if, COUNT(hint_if)) : script(im, brief_if, COUNT(brief_if));
        codes[i * 2 + 1] = row[i].hint ? script(im, hint_do, COUNT(hint_do)) : script(im, brief_do, COUNT(brief_do));
        says(im, row[i].scene, row[i].voice, row[i].hint, row[i].count == 4);
    }

    event(im, 2, objects, COUNT(objects), codes, COUNT(row));
    finish(im);
}

/* pillars1: Ariel's two scenes at the rechargers. He is at one of them while variable 4 of event 3 is its number */
static void make_pillars(void)
{
    static const short says_207[] = { DO, VOICE(207), DONE };
    static const short at_1[] = { IF, VARIABLE(0, 4), NUM(1), AND, ENDIF }, at_2[] = { IF, VARIABLE(0, 4), NUM(2), AND, ENDIF };
    static const short do_1[] = { DO, VARIABLE(0, 4), NUM(0), SET, CALL(1), DONE }, do_2[] = { DO, VARIABLE(0, 4), NUM(0), SET, CALL(2), DONE };
    Image *im = &images[COURT];
    long objects[3], codes[4];

    level(im, unit_name[COURT], 1);
    scene(im, -13, NULL, 0, says_207, COUNT(says_207));
    scene(im, -14, NULL, 0, says_207, COUNT(says_207));
    objects[0] = object(im, EVENT_ID_EVENT, 3, im->unit, 0);
    objects[1] = object(im, EVENT_ID_EVENT, -13, im->unit, 0);
    objects[2] = object(im, EVENT_ID_EVENT, -14, im->unit, 0);
    codes[0] = script(im, at_1, COUNT(at_1));
    codes[1] = script(im, do_1, COUNT(do_1));
    codes[2] = script(im, at_2, COUNT(at_2));
    codes[3] = script(im, do_2, COUNT(do_2));
    event(im, 3, objects, 3, codes, 2);
    finish(im);
}

static void make_images(void)
{
    static const short nothing[] = { DO, DONE };
    static const short belfry[] = { DO, HOLD, VOICE(376), TIMER(45), SAID, FREE, DONE };
    int u;

    make_elder();
    make_pillars();

    for (u = CITY; u <= RETREAT; u++)
    {
        level(&images[u], unit_name[u], 1);
        intro(&images[u], "raziel", 0, START_ID, 0, 0, 0);

        if (u == CITY)         /* the other two rooms have no events */
        {
            scene(&images[u], 3, NULL, 0, nothing, COUNT(nothing));
        }

        finish(&images[u]);
    }

    level(&images[BELFRY], unit_name[BELFRY], 1);
    scene(&images[BELFRY], -2, NULL, 0, belfry, COUNT(belfry));
    finish(&images[BELFRY]);
}

/* --- the builder, and the game --- */

static void free_rooms(void)
{
    for (int u = 0; u < UNIT_COUNT; u++)
    {
        drm_free(&rooms[u]);
    }
    memset(rooms, 0, sizeof(rooms));
}

static int added;

/* 1 if the builder takes the rooms */
static int build(char *report, size_t size)
{
    (void)report;
    (void)size;
    added = 0;
    free_rooms();
    for (int u = 0; u < UNIT_COUNT; u++)
    {
        long size;
        unsigned char *file = file_of(&images[u], &size);

        CHECK(level_load(&rooms[u], file, size));
        free(file);
    }
    return story_line(&rooms[CITY], AFTER_PRIESTESS) && story_line(&rooms[LAIR], AFTER_TUREL) && story_line(&rooms[RETREAT], AFTER_KAIN3) &&
           story_lines_under1(&rooms[ELDER]) && story_line_aluka44(&rooms[BELFRY]) && ariel_leaves(&rooms[COURT]);
}

/* the builder's header has these names too, for files */
#define find_intro  find_game_intro
#define find_event  find_game_event
#define SAVED_EVENTS
#include "../common/event_game.h"

/* the save */
void SAVE_Init_psx(GameTracker *gt);
void EVENT_SaveEventsFromLevel(long levelID, Level *level);
void EVENT_LoadEventsForLevel(long levelID, Level *level);
SavedBasic *EVENT_CreateSaveEvent(long levelID, long eventNumber);
memcard_t gMemcard;

char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    static char card[SAVE_BYTES];

    (void)memType;
    CHECK(allocSize == sizeof(card));

    return card;
}

int memcard_initialize() { return 0; }
void port_daylight_restore(void) {}
void port_daylight_save(void) {}

/* In ticks. A hint has its four looks at 45, 115, 210 and 340. Line 256 ends after the second, and 354 after the
 * third. The scenes that say 397 have fixed times, which fit it. */
static int voice_length(int number)
{
    static const short length[][2] = { { 397, 350 }, { 354, 240 }, { 256, 130 }, { 451, 590 }, { 423, 440 }, { 425, 520 }, { 207, 80 } };
    int i;

    for (i = 0; (i < COUNT(length)) && (length[i][0] != number); i++)
    {
    }

    CHECK(i < COUNT(length));

    return length[i][1];
}

/* the state of a fight, which is variable 0 of an event in the save */
enum { PRIESTESS, TUREL, KAIN, BOSSES };

static void set_boss(int b, int state)
{
    static const struct { const char *unit; int event; } boss[BOSSES] = { { "undrct17", 4 }, { "mrlock6", 1 }, { "retreat3", 2 } };
    long unit = hash_unit(boss[b].unit);
    SavedBasic *block = SAVE_GetSavedEvent(unit, boss[b].event);

    ((SavedEventSmallVars *)((block != NULL) ? block : EVENT_CreateSaveEvent(unit, boss[b].event)))->eventVariables[0] = (char)state;
}

static short *variable(int unit, int number, int v)
{
    return &find_event(unit, number)->eventVariables[v];
}

static void start(const char *name, int count, int priestess, int turel, int kain)
{
    static const Prop prop[INSTANCES] = { { ELDER, PLACE_ID } };
    int u;

    scenario = name;
    make_images();
    CHECK(build(NULL, 0));

    for (u = 0; u < UNIT_COUNT; u++)
    {
        long size;
        unsigned char *file = drm_save(&rooms[u], &size);

        CHECK(file != NULL);
        load_unit(u, file, size);
        free(file);
    }

    start_units(prop);
    raziel.currentStreamUnitID = images[BELFRY].unit;
    SAVE_Init_psx(&gameTrackerX);
    set_boss(PRIESTESS, priestess);
    set_boss(TUREL, turel);
    set_boss(KAIN, kain);
    *variable(ELDER, 2, 0) = (short)count;
}

static int looked;              /* how many looks the last lines had */

/* The voice lines of the next ticks are those of `expected`. Each scene lets him go after the end of its line, at most
 * `slack` ticks later. Two scenes are never on at one time. */
static void expect_lines(const char *expected, int slack)
{
    char out[64] = "";
    const char *at;
    int held = 0, voice = 0, since = 0;

    looked = 0;
    run(1500);

    for (at = trace; *at != 0; at = strchr(at, '\n') + 1)
    {
        int value;

        if (sscanf(at, "wait %d", &value) == 1)
        {
            since += value;
        }
        else if (sscanf(at, "voice %d", &value) == 1)
        {
            snprintf(out + strlen(out), sizeof(out) - strlen(out), "%s%d", (out[0] != 0) ? " " : "", value);
            voice = value;
            since = 0;
        }
        else if (strncmp(at, "post raziel 4000f\n", 18) == 0)
        {
            looked++;
        }
        else if (strncmp(at, "post raziel 4000e 1\n", 20) == 0)
        {
            CHECK(!held);
            held = 1;
        }
        else if (strncmp(at, "post raziel 4000e 0\n", 20) == 0)
        {
            CHECK(held && (since >= voice_length(voice)) && (since <= voice_length(voice) + slack));
            held = 0;
        }
    }

    if (strcmp(out, expected) != 0)
    {
        fprintf(stderr, "%s %s: \"%s\", not \"%s\"\n", VARIANT, scenario, out, expected);
    }
    CHECK((strcmp(out, expected) == 0) && !held);
    trace[0] = 0;
    waited = 0;
}

/* he comes to under1. A scene's own waits are 10 ticks at most */
static void wake(const char *expected) { expect_lines(expected, 70); }

/* the briefing sets him down in another place (event_game.h calls this) */
static const char *moved(void)
{
    *variable(ELDER, 2, 4) = 0;

    return "";
}

/* a hint with a short line has fewer looks */
static int looks_of(const char *hint)
{
    return (hint[0] == 0) ? 0 : (strcmp(hint, "256") == 0) ? 1 : (strcmp(hint, "354") == 0) ? 2 : 4;
}

/* he goes to the Elder God's place, and away */
static void ask(const char *expected)
{
    *variable(ELDER, 2, 3) = 0;
    *variable(ELDER, 2, 4) = 1;
    expect_lines(expected, 60);
    CHECK(looked == looks_of(expected));
    *variable(ELDER, 2, 4) = 0;
}

static void test_state(void)
{
    static const struct
    {
        const char *name;
        int count, waits, priestess, turel, kain;
        const char *briefing, *hint;
    } row[] =
    {
        { "after Dumah he says nothing of the last bosses", 5, 0, 0, 0, 0, "", "" },
        { "after the second Kain, the citadel", 6, 1, 0, 0, 0, "397", "397" },
        { "the Priestess lives", 6, 1, 8, 0, 0, "397", "397" },
        { "the Priestess' fight is on, and her state goes over its end", 6, 1, 10, 0, 0, "397", "397" },
        { "the Priestess is dead", 6, 0, 9, 0, 0, "354", "354" },
        { "the Priestess is dead, and he was not here after the second Kain", 6, 1, 9, 0, 0, "354", "354" },
        { "Turel lives, and Raziel has seen him", 6, 0, 9, 1, 0, "354", "354" },
        { "Turel is dead", 6, 0, 9, 2, 0, "256", "256" },
        { "Turel is dead, and his doors are open", 6, 0, 9, 4, 0, "256", "256" },
        { "the third fight is on", 6, 0, 9, 4, 3, "256", "256" },
        { "the third Kain fight is won", 6, 0, 9, 4, 4, "451", "451" },
        { "the third Kain fight is won before Turel's", 6, 0, 9, 0, 4, "451", "451" },
        { "an old save: Turel is dead, and the Priestess lives", 6, 0, 0, 4, 0, "", "397" }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        start(row[i].name, row[i].count, row[i].priestess, row[i].turel, row[i].kain);
        *variable(ELDER, 2, 1) = (short)row[i].waits;
        wake(row[i].briefing);
        CHECK(*variable(ELDER, 2, 1) == 0);
        wake("");               /* one time */
        ask(row[i].hint);
        ask(row[i].hint);       /* on each visit */
        wake("");
    }
}

/* under1 leaves the memory and comes back */
static void goes_and_returns(int unit, int number)
{
    long id = levels[unit]->streamUnitID;

    EVENT_SaveEventsFromLevel(id, levels[unit]);
    memset(find_event(unit, number)->eventVariables, 0, sizeof(find_event(unit, number)->eventVariables));
    EVENT_LoadEventsForLevel(id, levels[unit]);
}

static void test_steps(void)
{
    start("each step has its briefing one time, also after under1 was unloaded", 6, 0, 0, 0);
    *variable(ELDER, 2, 1) = 1;
    wake("397");
    set_boss(PRIESTESS, 9);
    wake("354");
    goes_and_returns(ELDER, 2);
    wake("");
    set_boss(TUREL, 2);
    wake("256");
    set_boss(KAIN, 4);
    wake("451");
    goes_and_returns(ELDER, 2);
    wake("");
    ask("451");

    start("Turel dies after the third Kain fight: nothing new", 6, 9, 0, 4);
    wake("451");
    set_boss(TUREL, 4);
    wake("");
    ask("451");

    start("he stands at the Elder God's place when the briefing starts", 6, 9, 0, 0);
    *variable(ELDER, 2, 4) = 1;
    place_note = moved;
    wake("354");
    place_note = NULL;
    ask("354");
}

static void test_brothers(void)
{
    start("after Rahab he names Dumah and Turel", 4, 0, 0, 0);
    *variable(ELDER, 2, 1) = 1;
    find_event(BELFRY, -2)->processingPuppetShow = 1;
    asleep = ELDER;
    expect_lines("423", 5);
    asleep = -1;
    wake("423");
    ask("425");
}

static void test_ariel(void)
{
    int count, at;

    for (count = 5; count <= 6; count++)
    {
        for (at = 1; at <= 2; at++)
        {
            start((count == 5) ? "Ariel comes to a recharger" : "Ariel is gone after the second Kain", count, 0, 0, 0);
            *variable(COURT, 3, 4) = (short)at;
            run(10);
            CHECK((strstr(trace, "voice 207") != NULL) == (count == 5));
        }
    }
}

/* --- the scenes on the way out --- */

/* The rooms in the order of the bosses: the event, the state of a won fight, and two places. One is a corner of the
 * doorway, in the box of the trigger, and the other is outside the box. */
static const struct
{
    int unit, event, dead;
    short inside[3], outside[3];
} behind[BOSSES] =
{
    { CITY, 4, 9, { 8000, -2500, -642 }, { 10200, -1750, -642 } },
    { LAIR, 1, 2, { -14050, 9900, 5113 }, { -12000, 7650, 5113 } },
    { RETREAT, 1, 4, { -3050, 600, 0 }, { -4250, 1000, -79 } }
};

static void go(int b, const short at[3])
{
    raziel.currentStreamUnitID = images[behind[b].unit].unit;
    raziel.position.x = at[0];
    raziel.position.y = at[1];
    raziel.position.z = at[2];
}

/* the lines when he comes to the room on the way out of the fight of `b` */
static void enter(int b, const short at[3], const char *expected)
{
    go(b, at);
    expect_lines(expected, 30);
}

static void set_dead(int b) { set_boss(b, behind[b].dead); }

static void test_rooms(void)
{
    static const char *const line[BOSSES] = { "354", "256", "451" };
    int b, later;

    for (b = 0; b < BOSSES; b++)
    {
        start("the way out of a fight", 6, 0, 0, 0);
        asleep = ELDER;
        enter(b, behind[b].inside, "");         /* all of them live */
        set_dead(b);

        if (b != PRIESTESS)
        {
            enter(b, behind[b].inside, "");     /* an old save: the line waits for her death */
            start("she is dead, and the boss lives", 6, 9, 0, 0);
            asleep = ELDER;
            enter(b, behind[b].inside, "");
            set_dead(b);
        }

        enter(b, behind[b].outside, "");
        enter(b, behind[b].inside, line[b]);
        enter(b, behind[b].inside, "");
        goes_and_returns(behind[b].unit, behind[b].event);
        enter(b, behind[b].inside, "");

        for (later = b + 1; later < BOSSES; later++)
        {
            start("a later boss is dead: the line is not right any more", 6, 0, 0, 0);
            asleep = ELDER;
            set_dead(PRIESTESS);
            set_dead(b);
            set_dead(later);
            enter(b, behind[b].inside, "");
        }
    }

    start("the state of the Priestess goes over its end while she lives", 6, 10, 0, 0);
    asleep = ELDER;
    enter(PRIESTESS, behind[PRIESTESS].inside, "");
}

/* The scene on the way out is the briefing. Then he has only the hint at his place, as after the retail game's bosses. */
static void test_said(void)
{
    static const char *const line[BOSSES] = { "354", "256", "451" };
    int b, waits;

    for (b = 0; b < BOSSES; b++)
    {
        for (waits = 0; waits <= 1; waits++)
        {
            start("he has heard the line on the way out", 6, 0, 0, 0);
            *variable(ELDER, 2, 1) = (short)waits;      /* the second Kain's briefing, which nobody heard */
            asleep = ELDER;
            set_dead(PRIESTESS);
            set_dead(b);
            enter(b, behind[b].inside, line[b]);
            raziel.currentStreamUnitID = images[BELFRY].unit;
            goes_and_returns(ELDER, 2);
            asleep = -1;
            wake("");
            ask(line[b]);
        }
    }

    start("the next step has its briefing again", 6, 9, 0, 0);
    asleep = ELDER;
    enter(PRIESTESS, behind[PRIESTESS].inside, "354");
    raziel.currentStreamUnitID = images[BELFRY].unit;
    asleep = -1;
    set_boss(TUREL, 2);
    wake("256");
    ask("256");
}

/* the degrees from `a` to `b`, as the game turns an object */
static double turn_to(const Position *a, const Position *b) { return atan2(b->x - a->x, a->y - b->y) * 180 / M_PI; }
static double apart(double a, double b) { return fabs(remainder(a - b, 360)); }

static double distance(const Position *a, const Position *b)
{
    return sqrt(pow(a->x - b->x, 2) + pow(a->y - b->y, 2) + pow(a->z - b->z, 2));
}

static Intro *numbered(int unit, const char *name, int num)
{
    int i;

    for (i = 0; i < levels[unit]->numIntros; i++)
    {
        if ((strcmp(levels[unit]->introList[i].name, name) == 0) && (levels[unit]->introList[i].intronum == num))
        {
            return &levels[unit]->introList[i];
        }
    }

    return NULL;
}

static Position key_of(int unit, int path, int key)
{
    Spline *spline = numbered(unit, "campath", path)->multiSpline->positional;
    Position at;

    CHECK(key < spline->numkeys);
    at.x = spline->key[key].point.x;
    at.y = spline->key[key].point.y;
    at.z = spline->key[key].point.z;

    return at;
}

/* The retail form: he stands in the middle of a still picture, near its front. His head can turn to each place */
static void test_form(void)
{
    static const int looks[BOSSES] = { 2, 1, 4 };
    int b, i;

    start("the form of the scenes", 6, 9, 2, 4);

    for (b = 0; b < BOSSES; b++)
    {
        const int unit = behind[b].unit;
        const Intro *stand = numbered(unit, "marker", 40);
        const double front = stand->rotation.z * 360.0 / 4096;
        const Position eye = key_of(unit, 40, 0), target = key_of(unit, 41, 0), eye_end = key_of(unit, 40, 1);

        CHECK((distance(&eye, &stand->position) > 1000) && (distance(&eye, &stand->position) < 1800) && (distance(&eye, &eye_end) == 0));
        CHECK(apart(front, turn_to(&stand->position, &eye)) < 30);
        CHECK(apart(turn_to(&eye, &target), turn_to(&eye, &stand->position)) < 5);

        for (i = 1; numbered(unit, "marker", 40 + i) != NULL; i++)
        {
            const Position *look = &numbered(unit, "marker", 40 + i)->position;

            CHECK((distance(look, &stand->position) < 3200) && (apart(front, turn_to(&stand->position, look)) < 85));
        }

        CHECK(i - 1 == looks[b]);
        CHECK((numbered(unit, "campath", 42) != NULL) == (b == KAIN));
    }

    scenario = "after Kain the view goes to the doorway of treat11";
    {
        static const Position doorway = { -464, -8005, 900 };
        const Position *stand = &numbered(RETREAT, "marker", 40)->position;
        const Position eye[2] = { key_of(RETREAT, 42, 0), key_of(RETREAT, 42, 3) }, target = key_of(RETREAT, 43, 3);

        CHECK((distance(&eye[0], stand) < 2000) && (distance(&eye[1], &doorway) < 3500));
        CHECK(apart(turn_to(&eye[1], &target), turn_to(&eye[1], &doorway)) < 15);
        CHECK(apart(turn_to(stand, &numbered(RETREAT, "marker", 44)->position), turn_to(stand, &doorway)) < 5);
    }
}

/* The waits go from the trace to `ticks`. Their count */
static int take_waits(int *ticks, int most)
{
    char *from = trace, *to = trace;
    int count = 0, value;

    while (*from != 0)
    {
        const size_t line = strcspn(from, "\n") + 1;

        if (sscanf(from, "wait %d", &value) == 1)
        {
            CHECK(count < most);
            ticks[count++] = value;
        }
        else
        {
            memmove(to, from, line);
            to += line;
        }

        from += line;
    }

    *to = 0;

    return count;
}

/* The messages and cameras of a scene, in their order. The view to the Pinnacle comes with the last look. */
static void test_order(void)
{
    static const int voice[BOSSES] = { 354, 256, 451 };
    int b, i;

    for (b = 0; b < BOSSES; b++)
    {
        const Intro *stand;
        char expected[1024];
        int ticks[12], waits, looks = 0;

        start("the order of a scene", 6, 0, 0, 0);
        asleep = ELDER;
        set_dead(PRIESTESS);
        set_dead(b);
        go(b, behind[b].inside);
        run(900);

        while (numbered(behind[b].unit, "marker", 41 + looks) != NULL)
        {
            looks++;
        }

        stand = numbered(behind[b].unit, "marker", 40);
        snprintf(expected, sizeof(expected),
            "post raziel 4000e 1\npost raziel 40014 0\nbroadcast 42 4000e 1\nposition raziel %d %d %d\nrotation raziel 0 0 %d\n"
            "camera campath#40 campath#41\nvoice %d\n",
            stand->position.x, stand->position.y, stand->position.z, stand->rotation.z, voice[b]);

        for (i = 1; i <= looks; i++)
        {
            strcat(expected, ((b == KAIN) && (i == looks)) ? "camera campath#42 campath#43\npost raziel 4000f\n" : "post raziel 4000f\n");
        }

        strcat(expected, "broadcast 10 4000e 0\nfocus raziel\ncamera restore\npost raziel 40010 0\npost raziel 4000e 0\n");
        waits = take_waits(ticks, COUNT(ticks));
        expect(expected);

        /* before the line, before each look, to the end of the line, and before the control */
        CHECK((waits == looks + 3) && (ticks[0] >= 10));

        for (i = 1; i <= looks; i++)
        {
            CHECK(ticks[i] >= 40);
        }
    }
}

/* --- rooms that are not as expected --- */

static void test_refusals(void)
{
    static const struct { const char *name; void (*spoil)(Image *, int); int unit, value; } row[] =
    {
        { "under1 without the counters", no_event, ELDER, 2 }, { "under1 without the briefing of count 4", no_event, ELDER, -6 },
        { "under1 with another line of count 4", spoil_number, ELDER, 376 }, { "under1 without the hint of count 4", no_event, ELDER, -15 },
        { "under1 with another hint of count 4", spoil_number, ELDER, 449 }, { "under1 without the second Kain's briefing", no_event, ELDER, -17 },
        { "under1 without the second Kain's hint", no_event, ELDER, -18 }, { "aluka44 without the scene", no_event, BELFRY, -2 },
        { "aluka44 with another line", spoil_number, BELFRY, 376 }, { "pillars1 without Ariel's event", no_event, COURT, 3 }
    };

    for (int i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        make_images();
        row[i].spoil(&images[row[i].unit], row[i].value);
        CHECK(!build(NULL, 0));
    }
}

int main(void)
{
    test_state();
    test_steps();
    test_brothers();
    test_ariel();
    test_rooms();
    test_said();
    test_form();
    test_order();
    test_refusals();
    free_rooms();
    free_units();
    puts("PASS story lines");

    return 0;
}
