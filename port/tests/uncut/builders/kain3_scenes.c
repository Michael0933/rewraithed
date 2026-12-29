/* The scripts of the third Kain fight (uncut_kain3_*.c), played in the game's event code. The rooms are the test's own
 * (../common/kain3_rooms.c), and kain3.c looks at the rest of what the builder writes. The stubs write what a script does into a
 * trace. The test reads from it what the player sees: the lines in their order, and a camera that does not stop before the
 * cut. It also reads who is there, and that Raziel gets his control back. */
#include "../common/kain3_rooms.h"

enum { ARENA, HALL, CLIMB, UNIT_COUNT };
enum { HALL_ACTORS = 5, ARENA_ACTORS = 28, INSTANCES = HALL_ACTORS + ARENA_ACTORS };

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
enum { KAIN = 6900, FIRE, SHARDS = 6908, CRASH = 6914, WRAITH = 6920, KAIN_AT = 6932, RAZIEL_AT = 6952, ARIEL = 7000, SOUL = 7005, HALL_KAIN = 6850,
       KAIN_SPOT = 6856, HANGS, CLIMB_TOP = 6889, ROOM_MIDDLE = 6925 };
enum { NEW, WAITS, FIGHTS, END_SCENE, WON };                    /* the first variable of the fight's event */
enum { ELEMENTS = 0x2F000, COUNTED = 2, BEATEN = 1 };

static unsigned long abilities;
static int spectral;
static int answers;                                             /* of Kain in the arena */

/* a little longer than the lines are, in frames */
static int voice_length(int number)
{
    static const short length[][2] = { { 410, 420 }, { 165, 90 }, { 135, 70 }, { 261, 170 }, { 355, 280 }, { 422, 460 }, { 181, 90 }, { 216, 120 }, { 73, 50 }, { 377, 330 } };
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
        prop[n++] = (Prop){ HALL, HALL_KAIN + i };
    }

    for (i = KAIN; i < SOUL + 4; i = (i == CRASH - 1) ? WRAITH : (i == WRAITH + 4) ? ARIEL : i + 1)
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

/* Each cut names a path. With `moves`, the camera is still on its way at the next cut. How many cuts */
static int check_cameras(int unit, int moves)
{
    char eye[32], target[32];
    int i, next, cuts = 0;

    for (i = find("camera campath", 0); i >= 0; i = next)
    {
        CHECK(sscanf(line[i], "camera %31s %31s", eye, target) == 2);
        next = find("camera ", i + 1);
        CHECK(next >= 0);

        if (moves && (path_frames(unit, eye) <= at[next] - at[i]))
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

static const int talk[] = { 412, 195, 345, 215, 424 };

static int door_height(void)
{
    return levels[HALL]->terrain->BSPTreeArray[1].localOffset.z;
}

static void test_hall(void)
{
    int k;

    scenario = "without one of the five elements the hall is empty";

    for (k = 12; k <= 17; k++)
    {
        load(0, NEW);
        abilities = 0x3FFFF & ~(1UL << k);
        loads(HALL);
        put(&raziel, HALL, KAIN_SPOT);
        run(20);
        put(&raziel, HALL, HANGS);
        run(20);
        put(&raziel, CLIMB, CLIMB_TOP);
        run(20);
        read_trace();

        if (k != 16)        /* Spirit is not one of them */
        {
            CHECK((count("position") == 0) && (count("voice") == 0) && (state_of(HALL, 1)[1] == 0) && (door_height() == 0));
        }
        else
        {
            CHECK(state_of(HALL, 1)[1] == 1);
        }
    }

    scenario = "Kain waits on the crest, and Raziel leaps in from the climb";
    load(0, NEW);
    loads(HALL);
    run(50);
    read_trace();
    CHECK((find("position Kain#0 5463 2678", 0) >= 0) && (count("voice") == 0) && (count("camera") == 0));
    put(&raziel, CLIMB, CLIMB_TOP);
    run(2600);
    read_trace();
    check_voices(talk, COUNT(talk));
    check_control();
    CHECK(check_cameras(HALL, 0) >= 15);
    /* the leap's clips are the two of the Chronoplast's scene */
    CHECK((find("host animation raziel cronhstr#0 42", 0) > find("host animation raziel cronhstr#0 41", 0)) &&
        (find("host animation raziel cronhstr#0 41", 0) > 0) && (find("host animation raziel cronhstr#0 42", 0) < find("voice 412", 0)));
    /* he fades, is gone, and then the door lifts */
    CHECK((find("post Kain#0 1000017 6", 0) > find("voice 424", 0)) && (find("kill Kain#0 1", 0) > find("post Kain#0 1000017 6", 0)));
    CHECK((door_height() == 700) && (state_of(HALL, 1)[0] == 1));
    run(500);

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
    run(2600);
    read_trace();
    check_voices(talk, COUNT(talk));
    check_control();
    CHECK((count("host animation raziel cronhstr#0") == 0) && (door_height() == 700));

    scenario = "a save with the door open: they meet, and the door does not lift again";
    load(0, NEW);
    state_of(HALL, 1)[0] = 1;
    loads(HALL);
    CHECK(door_height() == 700);
    read_trace();
    put(&raziel, HALL, KAIN_SPOT);
    run(2600);
    read_trace();
    check_voices(talk, COUNT(talk));
    check_control();
    CHECK(door_height() == 700);
}

/* --- the fight --- */

static Instance *kain;

/* The arena loads. The hall is far away: it has its variables, and no script of it runs */
static void load_arena(int met, int state)
{
    load(met, state);
    asleep = HALL;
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
    put(&raziel, ARENA, ROOM_MIDDLE);
    run(2);
    CHECK(state_of(ARENA, 2)[0] == FIGHTS);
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

    scenario = "Kain waits until Raziel comes in, in the material realm";
    load_arena(1, NEW);
    loads(ARENA);
    run(100);
    CHECK(state_of(ARENA, 2)[0] == WAITS);
    put(&raziel, ARENA, ROOM_MIDDLE);
    spectral = 1;
    run(10);
    CHECK(state_of(ARENA, 2)[0] == WAITS);
    read_trace();
    CHECK((count("position Kain") == 1) && (count("post Kain#0 4000e 0") == 0));
    spectral = 0;
    run(2);
    read_trace();
    CHECK((count("post Kain#0 4000e 0") == 1) && (state_of(ARENA, 2)[0] == FIGHTS));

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
    static const int lines_of_it[] = { 410, 165, 135, 261, 355, 422, 181, 216, 73, 377 };
    int place, i, blow, yellow, enhanced, killed;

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
        CHECK(check_cameras(ARENA, 1) >= 30);
        CHECK((state_of(ARENA, 2)[0] == WON) && (count("post Kain#0 1000017") == 0));     /* no order: he does not fade, which has a sound */

        /* the blow is the vision's: after her last words the yellow blade, and then she is gone. After Kain's last word the enhanced one */
        blow = find("effect comblst#1 1 ", 0);
        yellow = find("post raziel 40015 4096", 0);
        enhanced = find("post raziel 40015 512", 0);
        killed = find("kill Kain#0 1", 0);
        CHECK((blow > find("voice 422", 0)) && (yellow > blow) && (find("voice 181", 0) > yellow));
        CHECK((count("post raziel 40015") == 3) && (enhanced > find("voice 73", 0)) && (find("voice 377", 0) > enhanced) && (killed > enhanced));
        CHECK(count("voice 9") == 0);                           /* no word of the vision's own */

        /* four souls start in one frame, and arrive one after the other, the last with the new blade */
        CHECK(count("play walsoul") == 4);

        for (i = 0; i < 4; i++)
        {
            Intro *soul = find_intro(ARENA, SOUL + i);
            char name[32];
            int start;

            snprintf(name, sizeof(name), "play walsoul#%d to ", i + 1);
            start = find(name, 0);
            CHECK((start > 0) && (at[start] == at[find("play walsoul", 0)]));
            CHECK(at[enhanced] - at[start] - 1 <= atoi(line[start] + strlen(name)) + 40);
            CHECK(path_frames(ARENA, (snprintf(name, sizeof(name), "walsoul#%d", i + 1), name)) >= atoi(strrchr(line[start], ' ') + 1));
            CHECK((soul->flags & 0x80) != 0);
        }

        run(1000);
        read_trace();
        CHECK(lines == 0);
    }
}

static void test_summit(void)
{
    static const int before[] = { NEW, FIGHTS, END_SCENE };
    int i;

    scenario = "the Elder God says nothing of the summit before Kain's death";

    for (i = 0; i < COUNT(before); i++)
    {
        load(1, before[i]);
        put(&raziel, CLIMB, CLIMB_TOP);
        run(20);
        read_trace();
        CHECK(count("voice") == 0);
    }

    scenario = "he says it one time, in the climb only";
    load(1, WON);
    put(&raziel, HALL, KAIN_SPOT);
    run(20);
    read_trace();
    CHECK(count("voice") == 0);
    put(&raziel, CLIMB, CLIMB_TOP);
    raziel.position.z = -900;
    run(800);
    read_trace();
    CHECK((lines == 1) && starts_with(0, "voice 451"));
}

int main(void)
{
    make_images();
    CHECK(build(NULL, 0));
    test_hall();
    test_start();
    test_windows();
    test_hits();
    test_end();
    test_summit();
    free_units();
    free_kain3_rooms();
    puts("PASS kain3 scenes");

    return 0;
}
