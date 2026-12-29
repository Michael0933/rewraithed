/* uncut_pillars_story.c: which line the Elder God says, and when Ariel appears, when
 * Zephon comes before Kain and when Kain comes first. The rooms are small ones of the
 * test, with the scenes, the counters and the voice numbers that the builder looks for.
 * They go through the port's reader and writer and the game's loader, and their scripts
 * run in the game's event code (EVENT.c). */
#include "uncut_routes.h"
#include "../common/level_image.h"

enum { ELDER, MELCHIAH, ZEPHON_ROOM, KAIN, COURT, GATE, TUNNEL, UNIT_COUNT };

static const char *const unit_name[UNIT_COUNT] = { "under1", "skinnr9", "cathy55", "pillars1", "pillars9", "out5", "pillars8" };
static Image images[UNIT_COUNT];

enum { AT_ZEPHON = 41, AT_GATE = 42, AT_HALL = 96, AT_TUNNEL = 17 };       /* doorways, by their signals */
enum { PLACE_ID = 1 };      /* his marker. The harness needs one object */

#define PENDING(o)      VARIABLE(o, 1), NUM(1), AND
#define SAID(o)         VARIABLE(o, 1), NUM(0), SET
#define SMOOTH          CAMERA(ATTR_SMOOTH), NUM(0), SET
#define LOOK            PLAYER, ATTR(ATTR_LOOKAT), PLAYER, ATTR(ATTR_POSITION), SET

static long event_object_of(Image *im, int unit, int number)
{
    return object(im, EVENT_ID_EVENT, number, hash_unit(unit_name[unit]), 0);
}

/* the room's doorways: a MultiSignal without a signal for each number (SIGNAL_FindSignal) */
static void doorways(Image *im, const short *number, int count)
{
    enum { SIZE = 12 };
    long list = reserve(im, count * SIZE);

    for (int i = 0; i < count; i++)
    {
        put16(im->body + list + i * SIZE + offsetof(MultiSignal, signalNum), (unsigned int)number[i]);
    }
    pointer(im, offsetof(Level, SignalListStart), list);
    pointer(im, offsetof(Level, SignalListEnd), list + count * SIZE);
}

/* a scene that says one line, and then Raziel can move */
static void says(Image *im, int number, int voice)
{
    const short w[] = { DO, TIMER(2), VOICE(voice), TIMER(37), SMOOTH, PLAYER, ATTR(ATTR_STARTCONTROL), END, DONE };

    scene(im, number, NULL, 0, w, COUNT(w));
}

/* The end of a fight: his count (event 2 of under1) and Ariel's go up. The dead one's mark is
 * variable 4 of the room's event `mark`. */
static void make_end(int unit, int number, int mark)
{
    static const short w[] =
    {
        DO, VARIABLE(2, 4), NUM(2), SET, VARIABLE(1, 2), VARIABLE(1, 2), NUM(1), PLUS, SET,
        VARIABLE(0, 1), NUM(1), SET, VARIABLE(0, 0), VARIABLE(0, 0), NUM(1), PLUS, SET, DONE
    };
    Image *im = &images[unit];
    long objects[3] = { event_object_of(im, ELDER, 2), event_object_of(im, KAIN, 3), event_object_of(im, unit, mark) };

    scene(im, number, objects, 3, w, COUNT(w));
}

/* under1: on waking up, scenes -3 and -4. At his place (variable 4 is 1), the hints -10 and -11 */
static void make_elder(void)
{
    static const struct { short scene, count, voice, hint; } row[] = { { -3, 1, 432, 0 }, { -4, 2, 71, 0 }, { -10, 1, 392, 1 }, { -11, 2, 72, 1 } };
    Image *im = &images[ELDER];
    long objects[1 + COUNT(row)], codes[2 * COUNT(row)];
    int i;

    level(im, unit_name[ELDER], 1);
    intro(im, "marker", 15, PLACE_ID, 0, 0, 0);
    objects[0] = event_object_of(im, ELDER, 2);

    for (i = 0; i < COUNT(row); i++)
    {
        const short scene_if[] = { IF, PENDING(0), VARIABLE(0, 0), NUM(row[i].count), AND, ENDIF };
        const short scene_do[] = { DO, SAID(0), CALL(1 + i), TIMER(7), DONE };
        const short hint_if[] = { IF, VARIABLE(0, 4), NUM(1), AND, VARIABLE(0, 0), NUM(row[i].count), AND, VARIABLE(0, 3), NUM(0), AND, ENDIF };
        const short hint_do[] = { DO, VARIABLE(0, 3), NUM(1), SET, CALL(1 + i), TIMER(6), DONE };

        objects[1 + i] = event_object_of(im, ELDER, row[i].scene);
        codes[i * 2] = row[i].hint ? script(im, hint_if, COUNT(hint_if)) : script(im, scene_if, COUNT(scene_if));
        codes[i * 2 + 1] = row[i].hint ? script(im, hint_do, COUNT(hint_do)) : script(im, scene_do, COUNT(scene_do));
        says(im, row[i].scene, row[i].voice);
    }

    event(im, 2, objects, COUNT(objects), codes, COUNT(row));
    finish(im);
}

/* skinnr9's scene after the fight */
static void make_melchiah(void)
{
    static const short w[] =
    {
        DO, PLAYER, ATTR(ATTR_STOPCONTROL), END, VOICE(70), TIMER(110), PLAYER, ATTR(ATTR_STARTCONTROL), END, TIMER(3),
        GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, DONE
    };
    Image *im = &images[MELCHIAH];

    level(im, unit_name[MELCHIAH], 1);
    scene(im, -3, NULL, 0, w, COUNT(w));
    finish(im);
}

/* A room with the scene `number` for a count, when Raziel is in a doorway. It is action `place` of `event_number`.
 * The rest wait for a variable that nobody sets. */
static void add_doorway_scene(Image *im, int unit, int event_number, int place, int count, int signal_unit, int signal, int number)
{
    static const short never[] = { IF, VARIABLE(0, 2), NUM(77), AND, ENDIF }, nothing[] = { DO, DONE };
    const short scene_if[] = { IF, OBJ(1), ATTR(ATTR_CROSSED), NUM(1), AND, PENDING(0), VARIABLE(0, 0), NUM(count), AND, ENDIF };
    static const short scene_do[] = { DO, SAID(0), CALL(2), TIMER(5), DONE };
    long objects[3], codes[2 * 10];
    int i;

    objects[0] = event_object_of(im, ELDER, 2);
    objects[1] = object(im, EVENT_ID_SIGNAL, signal, hash_unit(unit_name[signal_unit]), 0);
    objects[2] = event_object_of(im, unit, number);

    for (i = 0; i <= place; i++)
    {
        codes[i * 2] = (i == place) ? script(im, scene_if, COUNT(scene_if)) : script(im, never, COUNT(never));
        codes[i * 2 + 1] = (i == place) ? script(im, scene_do, COUNT(scene_do)) : script(im, nothing, COUNT(nothing));
    }

    event(im, event_number, objects, COUNT(objects), codes, place + 1);
}

static void make_images(void)
{
    static const short nothing[] = { DO, DONE }, zephon_signal[] = { AT_ZEPHON }, gate_signal[] = { AT_GATE }, tunnel_signals[] = { AT_HALL, AT_TUNNEL };
    static const short court[] =
    {
        DO, PLAYER, ATTR(ATTR_STOPCONTROL), END, VOICE(427), TIMER(55), LOOK, TIMER(120), LOOK, TIMER(70), LOOK, TIMER(80),
        SMOOTH, PLAYER, ATTR(ATTR_STARTCONTROL), END, DONE
    };

    make_elder();
    make_melchiah();

    level(&images[ZEPHON_ROOM], unit_name[ZEPHON_ROOM], 1);
    add_doorway_scene(&images[ZEPHON_ROOM], ZEPHON_ROOM, 4, 1, 3, ZEPHON_ROOM, AT_ZEPHON, -2);
    doorways(&images[ZEPHON_ROOM], zephon_signal, 1);
    says(&images[ZEPHON_ROOM], -2, 73);
    make_end(ZEPHON_ROOM, -4, 4);
    finish(&images[ZEPHON_ROOM]);

    level(&images[KAIN], unit_name[KAIN], 1);
    scene(&images[KAIN], 3, NULL, 0, nothing, COUNT(nothing));
    scene(&images[KAIN], 1, NULL, 0, nothing, COUNT(nothing));
    make_end(KAIN, -6, 1);
    finish(&images[KAIN]);

    level(&images[COURT], unit_name[COURT], 1);
    add_doorway_scene(&images[COURT], COURT, 1, 9, 2, TUNNEL, AT_HALL, -3);
    scene(&images[COURT], -3, NULL, 0, court, COUNT(court));
    finish(&images[COURT]);

    level(&images[GATE], unit_name[GATE], 1);
    add_doorway_scene(&images[GATE], GATE, 1, 6, 1, GATE, AT_GATE, -1);
    doorways(&images[GATE], gate_signal, 1);
    says(&images[GATE], -1, 432);
    finish(&images[GATE]);

    level(&images[TUNNEL], unit_name[TUNNEL], 1);
    doorways(&images[TUNNEL], tunnel_signals, 2);
    scene(&images[TUNNEL], 1, NULL, 0, nothing, COUNT(nothing));
    finish(&images[TUNNEL]);
}

/* --- the builder, and the game --- */

static Drm rooms[UNIT_COUNT];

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
    return pillars_story(&rooms[MELCHIAH], &rooms[ZEPHON_ROOM], &rooms[KAIN], &rooms[COURT]) && first_order_out5(&rooms[GATE]) &&
           first_order_under1(&rooms[ELDER]);
}

enum { INSTANCES = 1 };

/* the builder's header has these names too, for files */
#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

/* frames: the hint's new line is longer than the scene that says it */
static int voice_length(int number)
{
    return (number == 427) ? 474 : 100;
}

static void start(const char *name)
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
}

static short *variable(int unit, int number, int v)
{
    return &find_event(unit, number)->eventVariables[v];
}

/* the voice lines since the last call, and that no scene waits any more */
static const char *lines(void)
{
    static char out[128];
    const char *at = trace;

    run(700);
    out[0] = 0;
    while ((at = strstr(at, "voice ")) != NULL)
    {
        at += 6;
        snprintf(out + strlen(out), sizeof(out) - strlen(out), "%s%ld", (out[0] != 0) ? " " : "", strtol(at, NULL, 10));
    }
    trace[0] = 0;
    return out;
}

static void expect_lines(const char *expected)
{
    const char *said = lines();

    if (strcmp(said, expected) != 0)
    {
        fprintf(stderr, "%s %s: \"%s\", not \"%s\"\n", VARIANT, scenario, said, expected);
    }
    CHECK(strcmp(said, expected) == 0);
}

/* a scene that another script starts */
static void play(int unit, int number)
{
    find_event(unit, number)->processingPuppetShow = 1;
}

/* Raziel goes through a doorway */
static void pass(int unit, int signal, const char *expected)
{
    SIGNAL_FindSignal(levels[unit], signal)->flags = 1;
    expect_lines(expected);
    SIGNAL_FindSignal(levels[unit], signal)->flags = 0;
}

/* Raziel wakes up in the Underworld, or goes to the Elder God's place */
static void wake(const char *expected) { asleep = -1; expect_lines(expected); asleep = ELDER; }
static void ask(const char *expected)
{
    *variable(ELDER, 2, 3) = 0;
    *variable(ELDER, 2, 4) = 1;
    wake(expected);
    *variable(ELDER, 2, 4) = 0;
}

/* the fight's own end, and then the line that waits */
static void beat(int unit, int number, int count, int ariel)
{
    play(unit, number);
    expect_lines("");
    CHECK(*variable(ELDER, 2, 0) == count && *variable(ELDER, 2, 1) == 1 && *variable(KAIN, 3, 2) == ariel);
}

static void beat_melchiah(void)
{
    *variable(ELDER, 2, 0) = 1;
    *variable(ELDER, 2, 1) = 1;
    play(MELCHIAH, -3);
    expect_lines("70 427");
}

static void test_melchiah(void)
{
    start("after Melchiah, he sends Raziel to Zephon when Raziel moves again");
    asleep = ELDER;
    *variable(ELDER, 2, 0) = 1;
    play(MELCHIAH, -3);
    run(115);
    CHECK(strstr(trace, "post raziel 4000e 0\nvoice 427\n") != NULL);
    trace[0] = 0;

    start("the way out of Melchiah's area says it once more, one time");
    asleep = ELDER;
    beat_melchiah();
    pass(GATE, AT_GATE, "406");
    pass(GATE, AT_GATE, "");
    ask("427");

    start("so does the Underworld, after a death");
    asleep = ELDER;
    beat_melchiah();
    wake("406");
    pass(GATE, AT_GATE, "");
}

static void test_long_hint(void)
{
    start("Raziel stands still until the longer hint ends");
    play(ELDER, -10);
    run(470);
    expect("wait 1\nvoice 427\n");
    run(10);
    expect("wait 5\npost raziel 4000e 0\n");
}

static void test_first_order(void)
{
    start("Zephon first: back to the Pillars, and Ariel waits for Kain");
    asleep = ELDER;
    beat_melchiah();
    pass(GATE, AT_GATE, "406");
    beat(ZEPHON_ROOM, -4, 2, 0);
    pass(TUNNEL, AT_HALL, "");
    pass(ZEPHON_ROOM, AT_ZEPHON, "396");
    pass(ZEPHON_ROOM, AT_ZEPHON, "");
    ask("384");

    scenario = "Zephon first: Kain's scene counts both for Ariel, and the next way is past the Pillars";
    beat(KAIN, -6, 3, 2);
    pass(TUNNEL, AT_HALL, "");
    pass(TUNNEL, AT_TUNNEL, "347");
    pass(TUNNEL, AT_TUNNEL, "");

    start("Zephon first: Raziel wakes up before he leaves the Cathedral");
    asleep = ELDER;
    beat_melchiah();
    wake("406");
    beat(ZEPHON_ROOM, -4, 2, 0);
    wake("396");
    pass(ZEPHON_ROOM, AT_ZEPHON, "");
}

static void test_counts(void)
{
    start("Ariel's count goes on from what it was");
    asleep = ELDER;
    *variable(ELDER, 2, 0) = 2;
    *variable(KAIN, 3, 2) = 3;
    beat(ZEPHON_ROOM, -4, 3, 4);
    beat(KAIN, -6, 4, 6);
}

static void test_kain_first(void)
{
    start("Kain first, as in an old save: the retail game's lines and counts");
    asleep = ELDER;
    beat_melchiah();
    pass(GATE, AT_GATE, "406");
    beat(KAIN, -6, 2, 1);
    pass(TUNNEL, AT_TUNNEL, "");
    pass(ZEPHON_ROOM, AT_ZEPHON, "");       /* Zephon is alive */
    wake("71");
    ask("72");
    beat(ZEPHON_ROOM, -4, 3, 2);
    pass(ZEPHON_ROOM, AT_ZEPHON, "73");
}

/* the last looks of the longer line go, and so do their timers */
static void test_court(void)
{
    start("the court's scene is as long as its new line");
    asleep = ELDER;
    play(COURT, -3);
    run(174);
    CHECK(strstr(trace, "post raziel 4000e 0") == NULL);
    run(5);
    CHECK(strstr(trace, "post raziel 4000e 0") != NULL);
}

/* --- rooms that are not as expected --- */

/* the event has another number, so the builder does not find it */
static void no_event(int unit, int number)
{
    Image *im = &images[unit];

    for (int i = 0; i < im->eventCount; i++)
    {
        if ((short)get16(im->body + im->events[i]) == number)
        {
            put16(im->body + im->events[i], 60);
            return;
        }
    }
    CHECK(!"no such event");
}

/* each place of the word `from` in the scripts of the room gets `to` */
static void other_word(int unit, int from, int to)
{
    Image *im = &images[unit];

    for (int i = 0; i + 1 < im->size / 2; i++)
    {
        if (get16(im->body + i * 2) == 12 && get16(im->body + i * 2 + 2) == (unsigned int)from)
        {
            put16(im->body + i * 2 + 2, (unsigned int)to);
        }
    }
}

/* the doorway's signal is of a room that is not pillars8 */
static void other_hall(int unit, int number)
{
    Image *im = &images[unit];

    for (int i = 0; i + 3 < im->size / 4; i++)
    {
        if (get16(im->body + i * 4) == EVENT_ID_SIGNAL && get16(im->body + i * 4 + 2) == (unsigned int)number &&
            get32(im->body + i * 4 + 4) == (unsigned long)hash_unit("pillars8"))
        {
            put32(im->body + i * 4 + 4, (unsigned long)hash_unit("pillars5"));
            return;
        }
    }
    CHECK(!"no such signal");
}

static void other_line(int unit, int voice) { other_word(unit, voice, 1); }

static void test_refusals(void)
{
    static const struct { const char *name; void (*spoil)(int, int); int unit, value; } row[] =
    {
        { "skinnr9 without the scene", no_event, MELCHIAH, -3 }, { "cathy55 without the doorway's event", no_event, ZEPHON_ROOM, 4 },
        { "cathy55 without the scene", no_event, ZEPHON_ROOM, -2 }, { "cathy55 for another count", other_line, ZEPHON_ROOM, 3 },
        { "cathy55 without Zephon's death", no_event, ZEPHON_ROOM, -4 }, { "pillars1 without Kain's scene", no_event, KAIN, -6 },
        { "pillars9 without the scene", no_event, COURT, -3 }, { "pillars9 with another line", other_line, COURT, 427 },
        { "pillars9 for another count", other_line, COURT, 2 }, { "pillars9 with a signal of another room", other_hall, COURT, 96 },
        { "out5 without the scene", no_event, GATE, -1 }, { "out5 with another line", other_line, GATE, 432 },
        { "under1 without the counters", no_event, ELDER, 2 }, { "under1 without the hint", no_event, ELDER, -10 },
        { "under1 with another hint", other_line, ELDER, 392 }, { "under1 without the scene of count 2", no_event, ELDER, -4 },
        { "under1 without the hint of count 2", no_event, ELDER, -11 }, { "under1 with another first line", other_line, ELDER, 432 }
    };

    for (int i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        make_images();
        row[i].spoil(row[i].unit, row[i].value);
        CHECK(!build(NULL, 0));
    }
}

int main(void)
{
    test_melchiah();
    test_long_hint();
    test_first_order();
    test_kain_first();
    test_counts();
    test_court();
    test_refusals();
    free_rooms();
    free_units();
    puts("PASS pillars story");

    return 0;
}
