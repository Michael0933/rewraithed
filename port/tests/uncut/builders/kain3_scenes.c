/* The scripts of the third Kain fight (uncut_kain3_*.c), played in the game's event code. The rooms are the test's own
 * (../common/kain3_rooms.c), and kain3.c looks at the rest of what the builder writes. The stubs write what a script does into a
 * trace. The test reads from it what the player sees: the lines in their order, and a camera that does not stop before the
 * cut. It also reads who is there, and that Raziel gets his control back. */
#include "../common/kain3_rooms.h"

enum { ARENA, HALL, CLIMB, UNIT_COUNT };
enum { KAIN_ACTORS = 4, LIGHTS = 6, HALL_ACTORS = KAIN_ACTORS + LIGHTS, ARENA_ACTORS = 37, INSTANCES = HALL_ACTORS + ARENA_ACTORS };

#define TRACE_SIZE      65536
static int added;
static void make_images(void)
{
    make_kain3_rooms();
}

static int build(char *report, size_t size)
{
    (void)report;
    (void)size;

    return build_kain3_rooms();
}

#include "../common/event_game.h"

/* UniqueIDs of the rooms */
enum { KAIN = 6900, FIRE, SHARDS = 6908, CRASH = 6914, WRAITH = 6920, KAIN_AT = 6932, RAZIEL_AT = 6952, ARIEL = 7000, SOUL = 7005, BLAST = 7320, SWORD = 7340, DOOR_BLAST, LEAF, HALL_KAIN = 6850,
       KAIN_SPOT = 6855, HANGS, CLIMB_TOP = 6889, ROOM_MIDDLE = 6925, LIGHT = 7800, HALL_MIDDLE = 7814 };
enum { SLAMS = 7347, LEAF_GROUPS = 18 };                        /* the sounds of the door that slams, and its place in the list of groups */
enum { NEW, WAITS, FIGHTS, END_SCENE, WON };                    /* the first variable of the fight's event */
enum { ELEMENTS = 0x2F000, COUNTED = 2, BEATEN = 1 };

static unsigned long abilities;
static int spectral;
static int answers;                                             /* of Kain in the arena */

/* a little longer than the lines are, in frames. 371 is Raziel's last one, and 179 Kain's roar */
static int voice_length(int number)
{
    static const short length[][2] = { { 410, 420 }, { 165, 90 }, { 135, 70 }, { 261, 170 }, { 355, 280 }, { 422, 460 }, { 181, 90 }, { 216, 120 }, { 73, 50 }, { 371, 310 }, { 119, 55 },
        { 343, 255 }, { 179, 90 }, { 393, 375 }, { 195, 100 }, { 345, 255 }, { 215, 110 }, { 424, 466 }, { 223, 115 } };
    int i;

    for (i = 0; i < COUNT(length); i++)
    {
        if (length[i][0] == number)
        {
            return length[i][1];
        }
    }

    return 200;
}

static uintptr_t answer(Instance *instance, int query)
{
    return (query == queryRazielAbilities) ? abilities : (query == queryPlane) ? (spectral ? 2 : 1) :
        ((query == querySpecialInfo) && (instance->introUniqueID == KAIN)) ? (uintptr_t)answers : 0;
}

static short *state_of(int unit, int event)
{
    return find_event(unit, event)->eventVariables;
}

static void put(Instance *instance, int unit, int id)
{
    instance->position = find_intro(unit, id)->position;
    instance->currentStreamUnitID = levels[unit]->streamUnitID;
}

/* All rooms load. `met`: the meeting was, `state`: of the fight, as a save has them */
static void load(int met, int state)
{
    static const int room[UNIT_COUNT] = { [ARENA] = BUILT_ARENA, [HALL] = BUILT_HALL, [CLIMB] = BUILT_CLIMB };
    Prop prop[INSTANCES];
    int i, n = 0;

    for (i = 0; i < UNIT_COUNT; i++)
    {
        load_unit(i, kain3_built[room[i]], kain3_size[room[i]]);
    }

    for (i = 0; i < HALL_ACTORS; i++)
    {
        prop[n++] = (Prop){ HALL, (i < KAIN_ACTORS) ? HALL_KAIN + i : LIGHT + i - KAIN_ACTORS };
    }

    for (i = KAIN; i < SOUL + 4; i = (i == CRASH - 1) ? WRAITH : (i == WRAITH + 4) ? ARIEL : i + 1)
    {
        prop[n++] = (Prop){ ARENA, i };
    }

    for (i = BLAST; i < LEAF + 2; i = (i == BLAST + 4) ? SWORD : i + 1)
    {
        prop[n++] = (Prop){ ARENA, i };
    }

    CHECK(n == INSTANCES);
    start_units(prop);
    answer_of = answer;
    answers = 0;
    abilities = ELEMENTS;
    spectral = 0;
    raziel.position = (Position){ -30000, -30000, 0 };
    raziel.currentStreamUnitID = levels[CLIMB]->streamUnitID;
    state_of(HALL, 1)[1] = (short)met;
    state_of(ARENA, 2)[0] = (short)state;
}

static void loads(int unit)
{
    levels[unit]->startUnitLoadedSignal->flags |= 1;
    run(1);
    levels[unit]->startUnitLoadedSignal->flags &= ~1;
    run(3);
}

/* --- the trace --- */

enum { MOST_LINES = 900 };
static char *line[MOST_LINES];
static int at[MOST_LINES], lines, ticks;        /* each line, its frame, and all frames */

/* what the scripts did since the last call */
static void read_trace(void)
{
    static char text[TRACE_SIZE];
    char *next;

    strcpy(text, trace);
    lines = ticks = 0;

    for (next = strtok(text, "\n"); next != NULL; next = strtok(NULL, "\n"))
    {
        int frames;

        if (sscanf(next, "wait %d", &frames) == 1)
        {
            ticks += frames;
            continue;
        }

        CHECK(lines < MOST_LINES);
        at[lines] = ticks;
        line[lines++] = next;
    }

    ticks += waited;
    trace[0] = 0;
    waited = 0;
}

static int starts_with(int i, const char *text)
{
    return strncmp(line[i], text, strlen(text)) == 0;
}

/* the first line from `from` on that starts with the text, or -1 */
static int find(const char *text, int from)
{
    int i;

    for (i = from; (i >= 0) && (i < lines); i++)
    {
        if (starts_with(i, text))
        {
            return i;
        }
    }

    return -1;
}

static int count(const char *text)
{
    int i, n = 0;

    for (i = 0; i < lines; i++)
    {
        n += starts_with(i, text);
    }

    return n;
}

/* these lines in this order, and no other line of a voice */
static void check_voices(const int *voice, int voices)
{
    char text[32];
    int i, from = 0;

    CHECK(count("voice ") == voices);

    for (i = 0; i < voices; i++)
    {
        snprintf(text, sizeof(text), "voice %d", voice[i]);
        from = find(text, from);
        CHECK(from >= 0);
        /* the line before it is over */
        CHECK((i == 0) || (at[from] - at[find((snprintf(text, sizeof(text), "voice %d", voice[i - 1]), text), 0)] >= voice_length(voice[i - 1])));
    }
}

/* The scene holds Raziel from its first line on, and gives him back at its end: his stance, the camera, his control */
static void check_control(void)
{
    int stops = find("post raziel 4000e 1", 0), frees = find("post raziel 4000e 0", 0), restore = find("camera restore", 0);

    CHECK((stops >= 0) && (at[stops] == at[0]) && (count("post raziel 4000e 1") >= 1));
    CHECK((count("post raziel 4000e 0") == 1) && (count("camera restore") == 1) && (restore < frees) && (at[lines - 1] - at[frees] < 2));
}

/* the frames of a camera's path */
static int path_frames(int unit, const char *name)
{
    int i, k, frames = 0;

    for (i = 0; i < levels[unit]->numIntros; i++)
    {
        Intro *in = &levels[unit]->introList[i];
        char own[32];

        snprintf(own, sizeof(own), "%s#%ld", in->name, in->intronum);

        if (strcmp(own, name) == 0)
        {
            Spline *path = in->multiSpline->positional;

            for (k = 0; k < path->numkeys; k++)
            {
                frames += path->key[k].count;
            }

            return frames;
        }
    }

    CHECK(!"a camera with no path");

    return 0;
}

/* 1 if both paths go through the same places */
static int same_path(const char *one, const char *other)
{
    const Spline *path[2] = { NULL, NULL };
    char own[32];
    int i, k;

    for (i = 0; i < levels[ARENA]->numIntros; i++)
    {
        Intro *in = &levels[ARENA]->introList[i];

        snprintf(own, sizeof(own), "%s#%ld", in->name, in->intronum);
        path[0] = (strcmp(own, one) == 0) ? in->multiSpline->positional : path[0];
        path[1] = (strcmp(own, other) == 0) ? in->multiSpline->positional : path[1];
    }

    CHECK((path[0] != NULL) && (path[1] != NULL));

    for (i = k = 0; (i < path[0]->numkeys) && (i < path[1]->numkeys); i++)
    {
        k += (memcmp(&path[0]->key[i].point, &path[1]->key[i].point, 3 * sizeof(short)) == 0);
    }

    return (k == path[0]->numkeys) && (k == path[1]->numkeys);
}

/* no set-up comes two times in the scene */
static void check_setups(void)
{
    char eye[2][32], target[2][32];
    int i, k;

    for (i = find("camera campath", 0); i >= 0; i = find("camera campath", i + 1))
    {
        for (k = find("camera campath", i + 1); k >= 0; k = find("camera campath", k + 1))
        {
            CHECK((sscanf(line[i], "camera %31s %31s", eye[0], target[0]) == 2) && (sscanf(line[k], "camera %31s %31s", eye[1], target[1]) == 2));
            CHECK((strcmp(target[1], "-") == 0) || !same_path(eye[0], eye[1]) || !same_path(target[0], target[1]));
        }
    }
}

/* Each cut names a path. With `moves`, the camera is on its way until the next cut. How many cuts */
static int check_cameras(int unit, int moves)
{
    char eye[32], target[32];
    int i, next, cuts = 0;

    for (i = find("camera campath", 0); i >= 0; i = next)
    {
        CHECK(sscanf(line[i], "camera %31s %31s", eye, target) == 2);
        next = find("camera ", i + 1);
        CHECK(next >= 0);

        if (moves && (path_frames(unit, eye) < at[next] - at[i]))
        {
            fprintf(stderr, "%s has %d frames, and its shot has %d\n", eye, path_frames(unit, eye), at[next] - at[i]);
            CHECK(!"a camera that stops");
        }

        next = starts_with(next, "camera campath") ? next : -1;
        cuts++;
    }

    return cuts;
}

/* --- the hall --- */

static int door_height(void)
{
    return levels[HALL]->terrain->BSPTreeArray[1].localOffset.z;
}

/* the two events of the lights, and that of the lock */
enum { ON_DOOR, FLIES, IN_BOWL };
enum { SUNLIGHT = 12, ALL_SIX = 0x3F };
#define LOCK        4
#define WIDE        2           /* its variable for the lens of the still picture */

static short *light(int i)
{
    return &state_of(HALL, 2 + i / 3)[i % 3];
}

/* bit i: light i is in its bowl */
static int bowls(void)
{
    int i, lit = 0;

    for (i = 0; i < LIGHTS; i++)
    {
        CHECK(*light(i) != FLIES);
        lit |= (*light(i) == IN_BOWL) << i;
    }

    return lit;
}

/* The scene of the lights, from the look at the door to Raziel's control: these fly, and no others */
static void check_flight(int flying)
{
    char text[64];
    int i, n = 0, loose, lands, before = -1;

    for (i = 0; i < LIGHTS; i++)
    {
        const int goes = (flying >> i) & 1;

        snprintf(text, sizeof(text), "play flament#%d to", 80 + i);
        CHECK(count(text) == goes);
        loose = find(text, 0);
        snprintf(text, sizeof(text), "sound %d 2 start", 7806 + i);
        CHECK(count(text) == goes);
        lands = find(text, 0);

        if (!goes)
        {
            continue;
        }

        /* it lands at the end of its path, and they come loose one after the other */
        snprintf(text, sizeof(text), "flament#%d", 80 + i);
        CHECK(at[lands] - at[loose] == path_frames(HALL, text));
        CHECK(at[loose] > before);
        before = at[loose];
        n++;
    }

    CHECK((count("sound 7812 0 start") == n) && (count("sound 7813 1 start") == n));
}

static void check_fog(int start)
{
    CHECK((levels[HALL]->fogNear == start) && (levels[HALL]->fogFar == ((start == HALL_FOG) ? HALL_FOG + 2000 : 20000)));
}

/* He comes to the middle of the hall, which has loaded, with these elements. The scene plays to its end */
static void visit(int elements)
{
    abilities = (unsigned long)elements << SUNLIGHT;
    put(&raziel, HALL, KAIN_SPOT);
    run(900);
    read_trace();
}

static void test_meeting(void)
{
    static const int laugh[] = { 343 };
    int k;

    scenario = "Kain waits on the crest, and Raziel leaps in from the climb";
    load(0, NEW);
    abilities = 0;
    loads(HALL);
    run(50);
    read_trace();
    CHECK((find("position Kain#0 5463 2678", 0) >= 0) && (count("voice") == 0) && (count("camera") == 0));
    put(&raziel, CLIMB, CLIMB_TOP);
    run(900);
    read_trace();
    check_voices(laugh, COUNT(laugh));
    check_control();
    CHECK(check_cameras(HALL, 0) == 7);
    /* the hall is the current room before he is in it, so the rooms behind its door load */
    CHECK((gameTrackerX.SwitchToNewStreamUnit == 1) && (gameTrackerX.moveRazielToStreamID == levels[HALL]->streamUnitID) && (strcmp(gameTrackerX.S_baseAreaName, "retreat7") == 0));
    /* the leap's clips are the two of the Chronoplast's scene */
    CHECK((find("host animation raziel cronhstr#0 42", 0) > find("host animation raziel cronhstr#0 41", 0)) &&
        (find("host animation raziel cronhstr#0 41", 0) > 0) && (find("host animation raziel cronhstr#0 42", 0) < find("voice 343", 0)));
    /* he laughs, fades and is gone. With no element nothing else happens */
    CHECK((find("post Kain#0 1000017 6", 0) > find("voice 343", 0)) && (find("kill Kain#0 1", 0) > find("post Kain#0 1000017 6", 0)));
    check_flight(0);
    CHECK((bowls() == 0) && (door_height() == 0) && (state_of(HALL, 1)[1] == 1));

    for (k = 0; k < 3; k++)                 /* it happens one time, wherever he goes */
    {
        put(&raziel, (k == 2) ? CLIMB : HALL, (k == 0) ? KAIN_SPOT : (k == 1) ? HANGS : CLIMB_TOP);
        run(20);
    }

    read_trace();
    CHECK(lines == 0);

    scenario = "he comes from the other side: the start on the crest, but not in the other realm";
    load(0, NEW);
    loads(HALL);
    read_trace();
    put(&raziel, HALL, KAIN_SPOT);
    spectral = 1;
    run(50);
    read_trace();
    CHECK(lines == 0);
    spectral = 0;
    visit(0);
    check_voices(laugh, COUNT(laugh));
    check_control();
    CHECK(count("host animation raziel cronhstr#0") == 0);
}

static void test_lights(void)
{
    /* the bowls that burn, what he has, and how many cameras the scene of the lights has */
    static const struct { const char *name; int lit, has, shots; } row[] =
    {
        { "one light: the camera goes with it", 0, 0x01, 1 }, { "Water alone", 0, 0x02, 1 }, { "Stone alone", 0, 0x04, 1 }, { "Fire alone", 0, 0x08, 1 }, { "Spirit alone", 0, 0x10, 1 },
        { "Sound alone", 0, 0x20, 1 }, { "two lights: the still picture", 0, 0x09, 2 }, { "five lights", 0, 0x2F, 2 }, { "six lights, and the door", 0, ALL_SIX, 3 },
        { "one new Reaver", 0x27, 0x2F, 1 }, { "two new ones", 0x07, 0x1F, 2 }, { "the sixth, and the door", 0x2F, ALL_SIX, 2 }
    };
    int i, k, later;

    for (i = 0; i < COUNT(row); i++)
    {
        for (later = (row[i].lit != 0); later < 2; later++)
        {
            load(later, NEW);

            for (k = 0; k < LIGHTS; k++)
            {
                *light(k) = ((row[i].lit >> k) & 1) ? IN_BOWL : ON_DOOR;
            }

            loads(HALL);
            scenario = "each light is where it was";
            read_trace();

            for (k = 0; k < LIGHTS; k++)
            {
                char text[64], path[32];

                snprintf(path, sizeof(path), "flament#%d", 80 + k);
                snprintf(text, sizeof(text), "spline %s frame %d", path, (*light(k) == IN_BOWL) ? path_frames(HALL, path) : 0);
                CHECK(count(text) == 1);
            }

            scenario = row[i].name;
            CHECK(bowls() == row[i].lit);
            visit(row[i].has);
            CHECK(count("voice") == !later);
            check_control();
            check_flight(row[i].has & ~row[i].lit);
            CHECK(check_cameras(HALL, 0) == row[i].shots + (later ? 0 : 2));
            CHECK((bowls() == row[i].has) && ((door_height() == 700) == (row[i].has == ALL_SIX)));
            CHECK(state_of(HALL, LOCK)[WIDE] == 0);
            check_fog(HALL_FOG);

            scenario = "with nothing new there is no scene";
            run(200);
            read_trace();
            CHECK(lines == 0);
        }
    }

    scenario = "the lens and the fog of the still picture, and only of that one";
    load(1, NEW);
    loads(HALL);
    abilities = 3UL << SUNLIGHT;
    put(&raziel, HALL, KAIN_SPOT);
    read_trace();

    for (k = 0; (k < 300) && (state_of(HALL, LOCK)[WIDE] == 0); k++)
    {
        check_fog(HALL_FOG);
        run(1);
    }

    read_trace();
    CHECK((k < 300) && (count("camera campath") == 2) && (*light(0) == FLIES) && (*light(1) == FLIES));
    check_fog(13000);

    scenario = "the hall's fog is back only with the cut to the door, as the lens stays until then";
    load(1, NEW);

    for (k = 0; k < LIGHTS - 2; k++)
    {
        *light(k) = IN_BOWL;
    }

    loads(HALL);
    abilities = ALL_SIX << SUNLIGHT;
    put(&raziel, HALL, KAIN_SPOT);

    for (k = 0; (k < 300) && (levels[HALL]->fogNear == HALL_FOG); k++)
    {
        run(1);
    }

    read_trace();

    for (k = 0; (k < 300) && (levels[HALL]->fogNear != HALL_FOG); k++)
    {
        run(1);
    }

    run(1);
    read_trace();
    CHECK((k > 100) && (k < 300) && (count("camera campath") == 1) && (bowls() == ALL_SIX));

    scenario = "nothing starts while he falls, climbs, or is in the other realm";
    load(1, NEW);
    loads(HALL);
    abilities = ALL_SIX << SUNLIGHT;
    read_trace();
    put(&raziel, HALL, KAIN_SPOT);
    raziel.position.z = 700;
    run(20);
    raziel.position.z = 0;
    spectral = 1;
    run(20);
    read_trace();
    CHECK(lines == 0);
    spectral = 0;
    run(5);
    read_trace();
    CHECK(lines > 0);
}

static void test_hall_saves(void)
{
    int k;

    scenario = "the door is open from before: they meet, all lights are in their bowls, and nothing flies";
    load(0, NEW);
    state_of(HALL, 1)[0] = 1;
    loads(HALL);
    CHECK((door_height() == 700) && (bowls() == ALL_SIX));
    read_trace();
    visit(0);
    CHECK(count("voice 343") == 1);
    check_control();
    check_flight(0);
    CHECK((door_height() == 700) && (count("camera campath") == 2));

    scenario = "a save from the middle of the meeting: the lights fly all the same";
    load(1, NEW);
    loads(HALL);
    read_trace();
    visit(0x01);
    check_flight(0x01);

    scenario = "a save from the middle of the flight: it flies again";
    load(1, NEW);
    *light(0) = FLIES;
    *light(1) = IN_BOWL;
    state_of(HALL, LOCK)[0] = 5;
    state_of(HALL, LOCK)[WIDE] = 1;
    loads(HALL);
    CHECK((bowls() == 0x02) && (state_of(HALL, LOCK)[WIDE] == 0));
    run(50);
    read_trace();
    CHECK((count("camera") == 0) && (count("post raziel") == 0));       /* the old scene does not go on */
    visit(0x03);
    check_flight(0x01);
    CHECK(bowls() == 0x03);

    scenario = "a save from the moment before the door lifts: it lifts";
    load(1, NEW);

    for (k = 0; k < LIGHTS; k++)
    {
        *light(k) = IN_BOWL;
    }

    loads(HALL);
    run(100);
    CHECK((door_height() == 700) && (state_of(HALL, 1)[0] == 1));
}

/* --- the fight --- */

static Instance *kain;

/* The arena loads. The hall is far away: it has its variables, and no script of it runs */
static void load_arena(int met, int state)
{
    load(met, state);
    asleep = HALL;
}

/* 1 if the leaves of the door are neither drawn nor solid, 0 if both are */
static int door_is_open(void)
{
    const BSPTree *leaf = &levels[ARENA]->terrain->BSPTreeArray[LEAF_GROUPS];

    CHECK((leaf[0].flags & 3) == (leaf[1].flags & 3));

    return (leaf[0].flags & 3) == 3;
}

/* the health source and the portal, whose light would be in the pictures of the door */
static void check_sources(int shown)
{
    int i;

    for (i = 0; i < INSTANCES; i++)
    {
        CHECK(((props[i].introUniqueID != 6922) && (props[i].introUniqueID != 6923)) || (((props[i].flags & 0x800) == 0) == shown));
    }
}

/* the fight is on, after `hits` hits */
static void fight(int hits)
{
    int i;

    load_arena(1, NEW);
    loads(ARENA);

    for (i = 0; props[i].introUniqueID != KAIN; i++)
    {
    }

    kain = &props[i];
    CHECK(state_of(ARENA, 2)[0] == WAITS);
    state_of(ARENA, 2)[3] = 1;
    put(&raziel, ARENA, ROOM_MIDDLE);
    run(600);
    CHECK((state_of(ARENA, 2)[0] == FIGHTS) && !door_is_open());
    state_of(ARENA, 2)[2] = (short)hits;
    run(5);
    read_trace();
}

static void test_start(void)
{
    static const int over[] = { FIGHTS, END_SCENE, NEW, WAITS };
    int i;

    scenario = "nobody is in the arena before the meeting";
    load_arena(0, NEW);
    loads(ARENA);
    put(&raziel, ARENA, ROOM_MIDDLE);
    run(100);
    read_trace();
    CHECK((count("position Kain") == 0) && (state_of(ARENA, 2)[0] == NEW));

    scenario = "and nobody while he lacks one of the five elements that hurt Kain";

    for (i = 0; i < LIGHTS; i++)
    {
        load_arena(1, NEW);
        abilities = (unsigned long)(ALL_SIX & ~(1 << i)) << SUNLIGHT;
        loads(ARENA);
        CHECK(state_of(ARENA, 2)[0] == ((i == 4) ? WAITS : NEW));       /* Spirit is not one of them */
    }

    scenario = "a fight that he left starts again";

    for (i = 0; i < COUNT(over); i++)
    {
        load_arena(1, over[i]);
        state_of(ARENA, 2)[1] = 1;
        state_of(ARENA, 2)[2] = 3;
        loads(ARENA);
        CHECK((state_of(ARENA, 2)[0] == WAITS) && (state_of(ARENA, 2)[1] == 0) && (state_of(ARENA, 2)[2] == 0));
    }

    scenario = "after Kain's death the room stays empty";
    load_arena(1, WON);
    loads(ARENA);
    put(&raziel, ARENA, ROOM_MIDDLE);
    answers = COUNTED | BEATEN;
    run(200);
    read_trace();
    CHECK((count("position Kain") == 0) && (count("voice") == 0) && (count("camera") == 0) && (state_of(ARENA, 2)[0] == WON));
}

/* The door opens, slams with its sounds behind him, and stays shut */
static void check_slam(void)
{
    int opens = find("play spldum#1 to 160", 0), slams = find("play spldum#1 to 170", 0), stop = find("sound 7347 0 stop", 0);

    CHECK((opens > 0) && (at[opens] <= 2) && (find("play spldum#2 to 160", 0) > 0) && (find("spline spldum#1 frame 100", 0) >= 0));
    CHECK((slams > opens) && (at[slams] - at[opens] >= 60) && (at[find("play spldum#2 to 170", 0)] == at[slams]) && (find("spline spldum#1 frame 160", opens) < slams));
    CHECK((stop > slams) && (find("sound 7347 1 start", stop) == stop + 1) && (find("shake", stop) == stop + 2));
    CHECK(!door_is_open());
}

/* Kain stands before his throne. Raziel is at a place, and the scene plays to its end */
static void play_start(int seen, int x, int y)
{
    load_arena(1, NEW);
    loads(ARENA);
    state_of(ARENA, 2)[3] = (short)seen;
    run(100);
    CHECK((state_of(ARENA, 2)[0] == WAITS) && door_is_open());
    read_trace();
    CHECK((count("position Kain#0 22150 0") == 1) && (count("voice") == 0) && (count("camera") == 0) && (count("post Kain#0 4000e 0") == 0));
    put(&raziel, ARENA, ROOM_MIDDLE);
    raziel.position.x = (short)x;
    raziel.position.y = (short)y;
    run(2500);
    read_trace();
}

static void test_opening(void)
{
    static const int first[] = { 393, 195, 345, 215, 424 }, later[] = { 223 };
    static const struct { const char *name; int x, y, starts; } row[] =
    {
        { "he is behind the door", 9000, 0, 0 }, { "he comes through the doorway at a run", 9600, 200, 1 }, { "he lands far in the room", 12500, -900, 1 },
        { "he came back from the other realm at the wall", 14720, 3700, 1 }, { "he is on the way to the throne", 19500, 0, 1 }
    };
    int i, seen, fades;

    for (i = 0; i < COUNT(row); i++)
    {
        for (seen = 0; seen < 2; seen++)
        {
            play_start(seen, row[i].x, row[i].y);
            scenario = row[i].name;

            if (!row[i].starts)
            {
                CHECK((lines == 0) && (state_of(ARENA, 2)[0] == WAITS) && door_is_open());
                continue;
            }

            scenario = seen ? "he comes back: one line, and the fight is on" : "the first time they talk, and the fight is on";
            check_voices(seen ? later : first, seen ? COUNT(later) : COUNT(first));
            check_control();
            check_slam();
            check_setups();
            CHECK(check_cameras(ARENA, 1) == (seen ? 2 : 13));
            fades = find("post Kain#0 1000017 6", 0);
            CHECK((fades > find(seen ? "voice 223" : "voice 424", 0)) && (find("post Kain#0 1000017 5", fades) > fades) && (find("post Kain#0 1000017 1", fades) > fades));
            CHECK(count("post Kain#0 4000e 0") == 1);
            check_sources(1);
            CHECK((state_of(ARENA, 2)[0] == FIGHTS) && (state_of(ARENA, 2)[1] == 0) && (state_of(ARENA, 2)[2] == 0) && (state_of(ARENA, 2)[3] == 1));
            run(500);
            read_trace();
            CHECK(lines == 0);          /* it comes one time */
        }
    }

    scenario = "a spirit does not start it, and starts it when he changes in the middle of the room";
    load_arena(1, NEW);
    loads(ARENA);
    put(&raziel, ARENA, ROOM_MIDDLE);
    spectral = 1;
    run(100);
    CHECK((state_of(ARENA, 2)[0] == WAITS) && door_is_open());
    spectral = 0;
    run(2);
    CHECK((state_of(ARENA, 2)[1] == 1) && !door_is_open());
    check_sources(0);

    scenario = "after a death in the fight the door is open, and he sees the short scene";
    fight(2);
    raziel.position.x = 7000;
    loads(ARENA);
    CHECK(door_is_open() && (state_of(ARENA, 2)[0] == WAITS) && (state_of(ARENA, 2)[2] == 0) && (state_of(ARENA, 2)[3] == 1));
}

static void he_stabs(void)
{
    int i;

    for (i = 0; props[i].introUniqueID != SWORD; i++)
    {
    }

    props[i].flags |= 8;            /* the game marks what he stabs (RAZIEL.c) */
    run(500);
    read_trace();
}

static void test_door(void)
{
    static const int state[] = { NEW, FIGHTS, WON };
    int i;

    for (i = 0; i < COUNT(state); i++)
    {
        scenario = "a load has the door open, with nothing to stab";
        load_arena(1, state[i]);
        loads(ARENA);
        CHECK(door_is_open() && (state_of(ARENA, 2)[4] == 1));
        read_trace();
        CHECK((count("spline srdoor#1 frame 5") == 1) && (count("sound") == 0) && (count("camera") == 0));
    }

    scenario = "in the fight he cannot open it, also with the amplified Reaver of the debug menu";
    fight(1);
    abilities |= 0x200;
    he_stabs();
    CHECK(!door_is_open() && (lines == 0));

    scenario = "after Kain's death the door is shut, and he can stab it";
    fight(4);
    put(kain, ARENA, KAIN_AT + 16);
    answers = BEATEN;
    run(5000);
    read_trace();
    CHECK((state_of(ARENA, 2)[0] == WON) && !door_is_open() && (find("spline srdoor#1 frame 0", 0) > find("voice 371", 0)) && (find("spline spldum#2 frame 0", 0) > 0));
    he_stabs();
    CHECK(!door_is_open() && (lines == 0) && (state_of(ARENA, 2)[4] == 0));

    scenario = "the amplified Reaver opens it, for good";
    abilities |= 0x200;
    he_stabs();
    check_control();
    CHECK(door_is_open() && (state_of(ARENA, 2)[4] == 1) && (count("play spldum#1 to 90") == 1) && (count("play spldum#2 to 90") == 1) && (count("effect comcath#1") == 1));
    CHECK(count("camera campath") == 2);
    check_sources(1);
    he_stabs();
    CHECK(lines == 0);
}

static void test_windows(void)
{
    BSPTree *tree;
    int i, k;

    for (i = 0; i < 12; i++)
    {
        scenario = (i & 1) ? "a bolt breaks a window" : "the force breaks a window";
        fight(0);
        tree = levels[ARENA]->terrain->BSPTreeArray;

        for (k = 0; k < 6; k++)
        {
            CHECK(!(tree[2 + k].flags & 1) && (tree[11 + k].flags & 1));        /* whole, and no ray */
        }

        tree[2 + i / 2].flags |= (i & 1) ? 0x800 : 0x400;
        run(40);
        read_trace();

        for (k = 0; k < 6; k++)
        {
            CHECK((!(tree[2 + k].flags & 1) == (k != i / 2)) && (!(tree[11 + k].flags & 1) == (k == i / 2)));
        }

        CHECK((count("sound ") == 3) && (count("voice") == 0));
        loads(ARENA);
        CHECK(!(tree[2 + i / 2].flags & 1) && (tree[11 + i / 2].flags & 1));      /* a new start */
    }
}

static void test_hits(void)
{
    int round, place, i;

    for (round = 0; round < 4; round++)
    {
        for (place = 0; place < 4; place++)
        {
            int n = round * 4 + place;
            char text[64];
            Position from;
            int x, y;

            scenario = "a hit";
            fight(round);
            put(kain, ARENA, KAIN_AT + n);
            from = kain->position;
            run(5);
            read_trace();
            CHECK(lines == 0);                                  /* he answers first */
            answers = COUNTED;
            run(1);
            answers = 0;                                        /* his code clears it with the order 1 */
            run(400);
            read_trace();
            check_control();
            CHECK((check_cameras(ARENA, 1) == 2) && (count("focus Kain#0") == 1));
            snprintf(text, sizeof(text), "position Kain#0 %d %d", from.x, from.y);
            i = find(text, 0);
            CHECK(i >= 0);
            /* he comes back far from there. Then he has the next round and his control */
            i = find("position Kain#0", i + 1);
            CHECK((i > 0) && (strncmp(line[i], text, strlen(text)) != 0) && (find("post Kain#0 1000017 5", i) > 0));
            CHECK(sscanf(line[i], "position Kain#0 %d %d", &x, &y) == 2);
            CHECK(hypot(x - from.x, y - from.y) > 3000);
            CHECK((find("post Kain#0 1000017 1", i) > 0) && (find("post Kain#0 4000e 0", i) > find("post Kain#0 1000017 1", i)));
            CHECK((state_of(ARENA, 2)[0] == FIGHTS) && (state_of(ARENA, 2)[1] == 0) && (state_of(ARENA, 2)[2] == round + 1));
            CHECK(ticks < 420);
        }
    }

    scenario = "a place of another round is no hit's";
    fight(0);
    put(kain, ARENA, KAIN_AT + 17);
    answers = COUNTED;
    run(50);
    read_trace();
    CHECK(count("camera") == 0);
}

/* --- the end --- */

static void test_end(void)
{
    static const int lines_of_it[] = { 410, 165, 135, 119, 261, 355, 422, 343, 181, 216, 73, 179, 371 };
    static const int arrives[] = { 195, 180, 165, 150 };
    int place, i, k, blow, yellow, enhanced, killed, strikes, falls, starts;

    for (place = 0; place < 4; place++)
    {
        scenario = "the fifth hit, Ariel, and Kain's death";
        fight(4);
        put(kain, ARENA, KAIN_AT + 16 + place);
        answers = BEATEN;
        run(5000);
        read_trace();
        check_voices(lines_of_it, COUNT(lines_of_it));
        check_control();
        CHECK(check_cameras(ARENA, 1) >= 34);
        check_setups();
        CHECK((state_of(ARENA, 2)[0] == WON) && (count("post Kain#0 1000017") == 0));     /* no order: he does not fade, which has a sound */

        /* the blow is the vision's: after her last words the yellow blade, and then she is gone. After Kain's last word the enhanced one */
        blow = find("effect comblst#1 1 ", 0);
        yellow = find("post raziel 40015 4096", 0);
        enhanced = find("post raziel 40015 512", 0);
        killed = find("kill Kain#0 1", 0);
        CHECK((blow > find("voice 422", 0)) && (yellow > blow) && (find("voice 181", 0) > yellow));
        CHECK((count("post raziel 40015") == 3) && (enhanced > find("voice 73", 0)) && (find("voice 371", 0) > enhanced) && (killed > enhanced));

        scenario = "he walks to Kain, and does not jump at the cut";
        i = find("walk raziel", 0);
        CHECK((i > find("voice 216", 0)) && (find("camera campath", i) < find("position raziel", i)));

        scenario = "the burst and Kain's fall are in the tick in which the blade is in him";
        strikes = find("host animation raziel redstr#0 0", 0);
        falls = find("host animation Kain#0 Kain#0 17", strikes);
        CHECK((strikes > 0) && (falls > strikes) && (at[falls] - at[strikes] == 30) && (at[find("effect redblst#3 21", strikes)] == at[falls]));
        /* his roar: the game needs some frames to start a voice */
        CHECK((at[find("voice 179", strikes)] < at[falls]) && (at[find("voice 179", strikes)] >= at[falls] - 5));

        scenario = "the end of the scene";
        CHECK(count("voice 9") == 0);                           /* no word of the vision's own */

        scenario = "four souls leave him in one tick, and each is in the blade when it arrives, and in his hand 8 later";
        CHECK(count("play walsoul") == 4);
        starts = at[find("play walsoul", 0)];

        for (i = 0; i < 4; i++)
        {
            Intro *soul = find_intro(ARENA, SOUL + i);
            Spline *path = soul->multiSpline->positional;
            char name[32];
            int start, frames = 0;

            snprintf(name, sizeof(name), "play walsoul#%d to %d", i + 1, arrives[i] + 8);
            start = find(name, 0);
            CHECK((start > 0) && (at[start] == starts) && ((soul->flags & 0x80) != 0));

            for (k = 0; frames < arrives[i]; k++)
            {
                frames += path->key[k].count;
            }

            CHECK((frames == arrives[i]) && (path->key[k].count == 8) && (k == path->numkeys - 2));
            /* the blade moves only a little from the first one's place to the last one's, and his hand is 200 away */
            CHECK(hypot(path->key[k].point.x - 18440, path->key[k].point.y - 90) < 60);
            CHECK((path->key[k].point.z >= 3690) && (path->key[k].point.z < 3860) && (hypot(path->key[k + 1].point.x - 18505, path->key[k + 1].point.y + 112) < 20));
        }

        /* one light in the blade for each */
        for (i = 3, k = 0; i >= 0; i--)
        {
            k = find("effect redblst#2 18", k + 1);
            CHECK((k > 0) && (abs(at[k] - starts - arrives[i]) <= 1));
        }

        CHECK((at[find("host animation raziel redpil#0 12", 0)] > at[k]) && (find("host animation raziel redpil#0 16", 0) < enhanced));

        run(1000);
        read_trace();
        CHECK(lines == 0);
    }
}

/* The first scene behind the arena has the line about the summit (uncut_story_lines.c) */
static void test_climb(void)
{
    static const int state[] = { NEW, FIGHTS, END_SCENE, WON };
    int i;

    scenario = "the Elder God says nothing in the climb";

    for (i = 0; i < COUNT(state); i++)
    {
        load(1, state[i]);
        put(&raziel, CLIMB, CLIMB_TOP);
        run(20);
        read_trace();
        CHECK(count("voice") == 0);
    }
}

int main(void)
{
    make_images();
    CHECK(build(NULL, 0));
    test_meeting();
    test_lights();
    test_hall_saves();
    test_start();
    test_opening();
    test_door();
    test_windows();
    test_hits();
    test_end();
    test_climb();
    free_units();
    free_kain3_rooms();
    puts("PASS kain3 scenes");

    return 0;
}
