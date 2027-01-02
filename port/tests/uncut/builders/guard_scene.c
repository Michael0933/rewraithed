/* uncut_guard_scene.c: the scene before the fight with the tomb's guardian ends in the middle of Raziel's line.
 * The room is a small one of the test. Its scene has the statements that the builder looks for, and times, paths and
 * clips of its own. The game's event code (EVENT.c) plays both forms of it. */
#include "uncut_guard_scene.h"
#include "uncut_content.h"
#include "settings.h"
#include "../common/level_image.h"

enum { TOMB, UNIT_COUNT };
/* the scene's objects: the markers, two with an instance, the paths, and the terrain group */
enum { START, ENTRANCE, NEAR, END_PLACE, GUARD, HOST, EYE, TARGET, SIDE, LAST, WALL, OBJECTS, INSTANCES = EYE - GUARD };
enum { GROUP = 2, FIRST_ID = 100, LINE = 389, LINE_SECTORS = 2000, OTHER_LINE = 309 };

static const char refused[] = "the disc's boss2 is not as expected";
static Image image;

/* --- the room --- */

#define SHOT(o)         CAMERA(ATTR_SMOOTH), NUM(0), SET, CAMERA(ATTR_SPLINE1), OBJ(TARGET), SET, CAMERA(ATTR_SPLINE0), OBJ(o), SET, CAMERA(ATTR_MODE), NUM(5), SET
#define PUTS(who, m)    who, ATTR(ATTR_SETPOSITION), OBJ(m), ATTR(ATTR_POSITION), SET
#define TURNS(who, m)   who, ATTR(ATTR_SETROTATION), OBJ(m), ATTR(ATTR_ROTATION), SET
#define CLIP(who, n)    who, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(n), SET
#define BLEND(who, n)   who, ATTR(ATTR_ANIMATE), ATTR(ATTR_INTERPFRAMES), NUM(n), SET
#define PLAYS(who, a)   who, ATTR(ATTR_ANIMATE), ATTR(a), END
#define AS_HOST         PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE), OBJ(HOST), SET
#define THE_GUARD       OBJ(GUARD)

/* BLEND(THE_GUARD, 6) has no effect on the test. It parts statements that the disc has one after the other. */
static const short disc_scene[] =
{
    DO, GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END, PLAYER, ATTR(ATTR_STOPCONTROL), END, TURNS(PLAYER, START), BLEND(THE_GUARD, 6), PUTS(PLAYER, START), SHOT(EYE), TIMER(21),
    VOICE(OTHER_LINE), PUTS(THE_GUARD, ENTRANCE), TIMER(33), PLAYS(THE_GUARD, ATTR_PLAYLOOP), TIMER(41),
    AS_HOST, CLIP(PLAYER, 2), SHOT(LAST), PLAYS(PLAYER, ATTR_PLAYLOOP), OBJ(WALL), ATTR(ATTR_HIDE), NUM(1), SET, TIMER(3),
    VOICE(LINE), CLIP(THE_GUARD, 11), PLAYS(THE_GUARD, ATTR_PLAYLOOP), TIMER(170), BLEND(THE_GUARD, 6), SHOT(SIDE), TIMER(38), OBJ(WALL), ATTR(ATTR_UNHIDE), NUM(1), SET, BLEND(THE_GUARD, 6), TIMER(100),
    PUTS(THE_GUARD, NEAR), SHOT(EYE), CLIP(THE_GUARD, 11), BLEND(THE_GUARD, 4), PLAYS(THE_GUARD, ATTR_PLAYLOOP),
    TIMER(10), TIMER(37), VOICE(310), CLIP(THE_GUARD, 5), PLAYS(THE_GUARD, ATTR_PLAY), TIMER(19), CLIP(THE_GUARD, 11), BLEND(THE_GUARD, 4), PLAYS(THE_GUARD, ATTR_PLAYLOOP), TIMER(23),
    PUTS(PLAYER, END_PLACE), BLEND(THE_GUARD, 6), TURNS(PLAYER, END_PLACE), BLEND(THE_GUARD, 6),
    SHOT(LAST), VOICE(311), TIMER(29), AS_HOST, PLAYS(PLAYER, ATTR_PLAY), CLIP(PLAYER, 7), TIMER(47),
    CLIP(PLAYER, 0), BLEND(THE_GUARD, 6), PLAYS(PLAYER, ATTR_PLAYLOOP), BLEND(THE_GUARD, 6), TIMER(60), BLEND(THE_GUARD, 6),
    CAMERA(ATTR_SMOOTH), NUM(0), SET, CAMERA(ATTR_RESTOREMODE), END, BLEND(THE_GUARD, 6), TIMER(26),
    GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, THE_GUARD, ATTR(ATTR_BOOST), NUM(1), SET,
    PLAYER, ATTR(ATTR_STARTCONTROL), END, DONE
};

static void make_images(void)
{
    static const struct { const char *name; short number, at[3]; } prop[EYE] =
    {
        [START] = { "marker", 3, { 10, 4000, 1000 } }, [ENTRANCE] = { "marker", 6, { 20, 1500, 1000 } }, [NEAR] = { "marker", 17, { 30, 900, 1000 } },
        [END_PLACE] = { "marker", 21, { 40, 4500, 1000 } }, [GUARD] = { "morlock", 1, { 50, 60, 70 } }, [HOST] = { "boshost", 1, { 0, 0, 0 } }
    };
    long objects[OBJECTS];
    int i;

    level(&image, "boss2", GROUP + 1);

    for (i = 0; i < WALL; i++)
    {
        if (i < EYE)
        {
            intro(&image, prop[i].name, prop[i].number, FIRST_ID + i, prop[i].at[0], prop[i].at[1], prop[i].at[2]);
        }
        else
        {
            path_intro(&image, "campath", 1 + i - EYE, FIRST_ID + i);
        }

        objects[i] = object(&image, EVENT_ID_INSTANCE, 0, image.unit, FIRST_ID + i);
    }

    objects[WALL] = object(&image, EVENT_ID_TGROUP, GROUP, image.unit, 0);
    scene(&image, -1, objects, COUNT(objects), disc_scene, COUNT(disc_scene));
    finish(&image);
}

/* --- the builder --- */

static int missing;             /* the disc has no such file */
static int added;
static unsigned char *made_file;
static long made_size;

static unsigned char *read_disc(void *ctx, const char *path, long *size)
{
    unsigned char *file = file_of(&image, size);

    (void)ctx;
    CHECK(strcmp(path, "\\kain2\\area\\boss\\bin\\boss2.drm") == 0);

    if (missing)
    {
        free(file);
        return NULL;            /* a read that fails can leave a size */
    }

    return file;
}

static void take_file(void *ctx, const char *path, const unsigned char *data, long size)
{
    (void)ctx;
    CHECK(strcmp(path, "\\kain2\\area\\boss\\bin\\boss2.drm") == 0);
    free(made_file);
    made_file = memcpy(malloc((size_t)size), data, (size_t)size);
    made_size = size;
    added++;
}

static int build(char *report, size_t size)
{
    added = 0;

    return uncut_guard_scene(read_disc, take_file, NULL, report, size);
}

#define find_intro  find_game_intro     /* level_image.h and the builder's headers have these names too */
#define find_event  find_game_event
#define port_has_flag always_uncut      /* this test turns -uncut off too */
#include "../common/event_game.h"
#undef port_has_flag

static int uncut = 1;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }

/* in ticks. The game ends a voice 8 sectors before its end, and a tick has five */
static int voice_length(int number)
{
    return (number == LINE) ? (port_uncut_voice_end(LINE, LANGUAGE_ENGLISH, LINE_SECTORS) - 8) / 5 : 50;
}

/* --- play --- */

static int ticks;               /* of the scene, until he has control */

static int group_flags(void) { return levels[TOMB]->terrain->BSPTreeArray[GROUP].flags; }

/* The scene to its end and some ticks more. The player skips it after `skip` ticks (-1: never) */
static void play(const unsigned char *file, long size, int voices, int skip)
{
    static Prop prop[INSTANCES];
    int i, flags, held = 1;

    for (i = 0; i < INSTANCES; i++)
    {
        prop[i] = (Prop){ TOMB, FIRST_ID + GUARD + i };
    }

    load_unit(TOMB, file, size);
    start_units(prop);
    gameTrackerX.debugFlags = voices ? 0x80000 : 0;
    find_event(TOMB, -1)->processingPuppetShow = 1;
    flags = group_flags();

    for (ticks = 0; held; ticks++)
    {
        CHECK(ticks < 2000);

        if (ticks == skip)
        {
            gameTrackerX.debugFlags = 0;
            voice_frames = 0;
        }

        run(1);

        if (group_flags() != flags)
        {
            flags = group_flags();
            note("group %x", flags);
        }

        held = !heard("post raziel 4000e 0\n");
    }

    run(40);
}

static void play_disc(void)
{
    long size;
    unsigned char *file = file_of(&image, &size);

    play(file, size, 1, -1);
    free(file);
}

static void start(const char *name)
{
    char report[100];

    scenario = name;
    missing = 0;
    make_images();
    CHECK(build(report, sizeof(report)) && (added == 1) && (strcmp(report, "ends after the insult") == 0));
}

/* the last line of the trace that starts with `what` */
static const char *last(const char *what)
{
    const char *at, *found = NULL;

    for (at = trace; *at != 0; at = strchr(at, '\n') + 1)
    {
        found = (strncmp(at, what, strlen(what)) == 0) ? at : found;
    }

    CHECK(found != NULL);

    return found;
}

/* What the fight starts with. The guard's place is not in it */
static const char *state(void)
{
    static const char *const what[] =
    {
        "position raziel", "rotation raziel", "animation raziel", "animation morlock#1", "camera", "group", "broadcast", "post morlock#1", "post raziel"
    };
    static char text[1000];
    int i;

    text[0] = 0;

    for (i = 0; i < COUNT(what); i++)
    {
        const char *line = last(what[i]);

        CHECK(strlen(text) + strcspn(line, "\n") + 2 < sizeof(text));
        strncat(text, line, strcspn(line, "\n") + 1);
    }

    return text;
}

/* The scene from his line on: the picture at his side, the wall again 38 ticks later, and the end with the voice. A TIMER of n
 * ends in tick n + 1. The guardian stands where his walk takes him in the whole scene. */
static void test_scene(void)
{
    static const char from_line[] =
        "voice 389\nwait 1\nanimation morlock#1 11 frames 0 mode 2\nwait 60\ncamera campath#3 campath#2\nwait 39\ngroup 0\nwait 84\n"
        "position morlock#1 1 1646 1280\nanimation morlock#1 11 frames 4 mode 2\nposition raziel 40 4500 1000\nrotation raziel 0 0 0\n"
        "animation raziel 0 frames 0 mode 2\ncamera restore\nwait 26\n"
        "broadcast 10 4000e 0\npost morlock#1 100001a 1\npost raziel 4000e 0\n";
    char before[sizeof(trace)];
    size_t length;

    start("the scene before his line is the disc's");
    play_disc();
    length = (size_t)(last("voice 389") - trace);
    memcpy(before, trace, length);
    play(made_file, made_size, 1, -1);
    CHECK((last("voice 389") == trace + length) && (memcmp(trace, before, length) == 0));

    scenario = "the scene from his line on";
    memmove(trace, trace + length, strlen(trace + length) + 1);
    expect(from_line);
}

/* the player skips the scene at any moment, or has the voices off */
static void test_end(void)
{
    static char disc[1000];
    int i, end;

    start("the fight starts as with the disc's scene");
    play_disc();
    snprintf(disc, sizeof(disc), "%s", state());
    play(made_file, made_size, 1, -1);
    CHECK(strcmp(state(), disc) == 0);
    end = ticks;

    scenario = "the voices are off";
    play(made_file, made_size, 0, -1);
    CHECK((strcmp(state(), disc) == 0) && (ticks < end));

    scenario = "a skip";

    for (i = 0; i < end; i++)
    {
        play(made_file, made_size, 1, i);
        CHECK((strcmp(state(), disc) == 0) && (ticks <= end));
    }
}

/* --- a room that is not as expected --- */

static void no_file(int value) { missing = value; }

/* the intro gets another number */
static void no_intro(int number)
{
    unsigned char *list = image.body + get32(image.body + offsetof(Level, introList));

    put32(list + number * sizeof(Intro) + offsetof(Intro, intronum), 50);
}

/* a list of the level that ends after the file. The scene is whole */
static void long_list(int count) { put32(image.body + offsetof(Level, NumberOfSFXMarkers), (unsigned long)count); }

static void no_scene(int number) { no_event(&image, number); }

#define WORDS(...)      (const short[]){ __VA_ARGS__ }, COUNT(((const short[]){ __VA_ARGS__ }))

/* the statements that the builder looks for. Word `at` of the one after `before` others gets another value */
static const struct { const short *w; int words, at, before; } anchor[] =
{
    { WORDS(VOICE(LINE)), 4, 0 }, { WORDS(TIMER(170)), 3, 0 }, { WORDS(TIMER(100)), 3, 0 }, { WORDS(PUTS(THE_GUARD, NEAR)), 5, 0 },
    { WORDS(CLIP(THE_GUARD, 11)), 7, 1 }, { WORDS(TIMER(10)), 3, 0 }, { WORDS(PUTS(PLAYER, END_PLACE)), 2, 0 }, { WORDS(TURNS(PLAYER, END_PLACE)), 2, 0 },
    { WORDS(CLIP(PLAYER, 0)), 6, 0 }, { WORDS(TIMER(60)), 3, 0 }, { WORDS(CAMERA(ATTR_RESTOREMODE), END), 4, 0 }
};

static void no_anchor(int number)
{
    int i, k, found = 0;

    for (i = 0; i + anchor[number].words * 2 <= image.size; i += 2)
    {
        for (k = 0; (k < anchor[number].words) && ((short)get16(image.body + i + k * 2) == anchor[number].w[k]); k++)
        {
        }

        if ((k == anchor[number].words) && (found++ == anchor[number].before))
        {
            put16(image.body + i + anchor[number].at * 2, (unsigned int)anchor[number].w[anchor[number].at] + 1);
            return;
        }
    }

    CHECK(!"no such statement");
}

static void test_refusals(void)
{
    static const Refusal row[] =
    {
        { "no file", no_file, 1, refused }, { "a list that does not fit", long_list, 10000, refused }, { "no scene", no_scene, -1, refused },
        { "no marker 17", no_intro, NEAR, refused }, { "no guardian", no_intro, GUARD, refused },
        { "no line 389", no_anchor, 0, refused }, { "another time to the side view", no_anchor, 1, refused }, { "another time after the wall", no_anchor, 2, refused },
        { "the guardian's place", no_anchor, 3, refused }, { "the guardian's clip", no_anchor, 4, refused }, { "the time to his answer", no_anchor, 5, refused },
        { "Raziel's place", no_anchor, 6, refused }, { "Raziel's turn", no_anchor, 7, refused }, { "Raziel's clip", no_anchor, 8, refused },
        { "the last wait", no_anchor, 9, refused }, { "the camera does not go back", no_anchor, 10, refused }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        start(row[i].name);
        check_refusal(&row[i]);
        CHECK(port_uncut_voice_end(LINE, LANGUAGE_ENGLISH, LINE_SECTORS) == LINE_SECTORS);
        CHECK(port_uncut_voice_whole(LINE, 700) == 700);
    }
}

/* --- the end of his line --- */

static void test_voice(void)
{
    int i;

    start("his line, in each language");

    for (i = 0; i < LANGUAGE_COUNT; i++)
    {
        const int end = port_uncut_voice_end(LINE, i, LINE_SECTORS);

        CHECK((end > 8) && (end < LINE_SECTORS) && (port_uncut_voice_whole(LINE, end) == LINE_SECTORS));
        CHECK(port_uncut_voice_end(OTHER_LINE, i, LINE_SECTORS + i) == LINE_SECTORS + i);
        CHECK(port_uncut_voice_whole(OTHER_LINE, 700) == 700);
    }

    /* 150 sectors in a second, and 8 more that the game leaves out */
    scenario = "the pause after the insult, at 6.16 s in English and 6.905 s in German";
    CHECK(port_uncut_voice_end(LINE, LANGUAGE_ENGLISH, LINE_SECTORS) == 932);
    CHECK(port_uncut_voice_end(LINE, LANGUAGE_GERMAN, LINE_SECTORS) == 1043);

    scenario = "a sound that ends before";
    CHECK(port_uncut_voice_end(LINE, LANGUAGE_ENGLISH, 500) == 500);
    CHECK(port_uncut_voice_whole(LINE, 500) == 500);

    scenario = "without -uncut";
    uncut = 0;
    CHECK(port_uncut_voice_end(LINE, LANGUAGE_ENGLISH, LINE_SECTORS) == LINE_SECTORS);
    CHECK(port_uncut_voice_whole(LINE, 700) == 700);
    uncut = 1;
}

int main(void)
{
    test_scene();
    test_end();
    test_refusals();
    test_voice();
    free(made_file);
    free_units();
    puts("PASS guard_scene " VARIANT);

    return 0;
}
