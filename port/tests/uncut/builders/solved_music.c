/* uncut_solved_music.c: a forge or a glyph's room that was used keeps its solved theme, where the area's own file has that
 * theme. The files here are the test's own, with control tracks in the three forms of the disc's. The game's sequencer
 * (AADLIB.c) plays the result. A beat of the themes is half a second, one of the areas' music a quarter. */
#include "uncut_solved_music.h"

enum { ALMA, ALSP, CTMA, CTSP, MLMA, MLSP, STMA, STSP, UWMA, UWSP, FILES, MAY = -1 };

#include "../common/music_file.h"

static const MusicShape shape[FILES] =
{
    { "alma", 24824, 0x027AF3B6, 24, 54, 23, 7, 50 }, { "alsp", 21292, 0x512B956B, 56, 98, 26, 6, 42 },
    { "ctma", 22544, 0xC9977EE1, 18, 72, 23, 6, 56 }, { "ctsp", 24288, 0xCB073C84, 54, 86, 20, 6, 58 },
    { "mlma", 25508, 0x6B35B8B5, 26, 83, 33, 7, 37 }, { "mlsp", 29960, 0x67B14949, 54, 156, 40, 6, 48 },
    { "stma", 21880, 0x9EC5C1FC, 15, 58, 34, 7, 42 }, { "stsp", 20844, 0xDD534832, 54, 89, 21, 5, 41 },
    { "uwma", 16384, 0xC2B6898F, 19, 47, 26, 5, 39 }, { "uwsp", 15532, 0x6E430817, 54, 156, 40, 4, 40 }
};

#define THEME(entry_, second_, room_, solved_, first_)  .entry = entry_, .second = second_, .room = room_, .solved = solved_, .first = first_

static const MusicPlaces places[FILES] =
{
    { 28, 5, 39, 34, THEME(24, 25, FORGE_ROOM, 116, 4) }, { 27, 5, 35, 30, THEME(24, 0, FORGE_ROOM, 116, 5) },
    { 45, 5, 51, 46, THEME(42, 43, GLYPH_ROOM, 115, 4) }, { 45, 5, 51, 46, THEME(41, 42, GLYPH_ROOM, 115, 4) },
    { 25, 5, 31, 26, THEME(22, 23, GLYPH_ROOM, 111, 4), .loop = 1 }, { 34, 5, 42, 37, THEME(31, 32, GLYPH_ROOM, 111, 4) },
    { 26, 5, 34, 29, THEME(23, 24, GLYPH_ROOM, 112, 4), .loop = 1 }, { 28, 5, 36, 31, THEME(26, 0, GLYPH_ROOM, 112, 4) },
    { 27, 5, 33, 28, THEME(24, 25, GLYPH_ROOM, 110, 3) }, { 29, 5, 35, 30, THEME(27, 0, GLYPH_ROOM, 110, 3) }
};

static MusicShape shape_of(int file) { return shape[file]; }
static MusicPlaces places_of(int file) { return places[file]; }
static AadSequenceHdr sequence_of(int file, int i) { return (AadSequenceHdr){ .quarterNoteTime = (i >= places[file].first) ? 500000 : 250000, .numTracks = 1 }; }
static int second_of(int file) { return places[file].first + 1 + places[file].loop; }

/* as on the disc, the part after the solving plays one time, here 40 beats, and then starts the room's loop */
static void write_track(int file, int sequence, int number)
{
    (void)number;

    if ((places[file].second == 0) || (sequence != second_of(file)))
    {
        plain_track(10 + sequence);
        return;
    }

    program(2, 9);
    volume(2, 100);
    loop(20);
    note(0, 2, 10 + sequence, 100);
    note(BEAT, 2, 10 + sequence, 0);
    loop_end(BEAT);
    slot(1 + places[file].loop);
    command(0, 8, 0, 0, 0, 0);
    command(0, 68, 0, 0, 0, 0);
}

static int build(void)
{
    forget_served();

    return uncut_solved_music(read_main, add_file, NULL, report, sizeof(report));
}

enum { AREA, FIRST, SECOND, LOOP };

/* one part of the theme and nothing else, or the area's own music */
static int now_plays(int file)
{
    AadSequenceSlot **slot = aadMem->sequenceSlots;
    const MusicPlaces p = places[file];
    const int on = (slot[1]->status & 1) | (slot[2]->status & 1) << 1 | (slot[3]->status & 1) << 2;
    const int part = (on == 7) ? AREA : (on == 1) ? FIRST : (on == (p.loop ? 4 : 2)) ? SECOND : LOOP;
    const int sequence = slot[(part == SECOND) ? 2 + p.loop : (part == LOOP) ? 2 : 1]->sequenceNumberAssigned;

    CHECK((slot[0]->status & 1) && ((part != LOOP) || (p.loop && (on == 2))));
    CHECK(sequence == ((part == AREA) ? 1 : (part == SECOND) ? second_of(file) : p.first + (part == LOOP)));
    CHECK(slot[0]->tempo.quarterNoteTime == ((part == AREA) ? 250000 : 500000));        /* the waits count the theme's beats */

    return part;
}

/* A visit as the music sees it: a variable gets a value, and what plays 9 beats later. In a file without a second part, SECOND
 * is the first one. At the door the game sets the variable of the solved puzzle from the room's script (music_change.c). */
static void test_rooms(void)
{
    enum { IN = -1 };
    static const struct { const char *name; int mood, solved, inside; struct { int variable, value, plays; } step[6]; } visit[] =
    {
        { "the first visit", 0, 0, 0, { { IN, 1, FIRST }, { MOOD, 4, FIRST }, { IN, 0, AREA }, { IN, 1, FIRST }, { SOLVED, 1, SECOND }, { IN, 0, AREA } } },
        { "he solves it, goes out and comes back", 0, 0, 0, { { IN, 1, FIRST }, { SOLVED, 1, SECOND }, { IN, 0, AREA }, { IN, 1, SECOND }, { MOOD, 3, SECOND }, { IN, 0, AREA } } },
        { "he comes back when it is solved", 0, 1, 0, { { IN, 1, SECOND }, { MOOD, 3, SECOND }, { MOOD, 0, SECOND }, { IN, 0, AREA }, { MOOD, 4, AREA }, { IN, 1, SECOND } } },
        { "an enemy sees him at the door of the solved room", 3, 1, 0, { { IN, 1, SECOND }, { IN, 0, AREA }, { MOOD, 0, AREA }, { IN, 1, SECOND }, { IN, 0, AREA }, { MOOD, 3, AREA } } },
        { "in combat", 4, 1, 0, { { IN, 1, SECOND }, { IN, 0, AREA }, { IN, 1, SECOND }, { MOOD, 0, SECOND }, { IN, 0, AREA }, { IN, 1, SECOND } } },
        { "a load or a realm change in the solved room", 0, 1, 1, { { MOOD, 0, SECOND }, { IN, 0, AREA }, { MOOD, 3, AREA }, { IN, 1, SECOND }, { MOOD, 4, SECOND }, { IN, 0, AREA } } },
        { "a load in the room before it is solved", 0, 0, 1, { { MOOD, 0, FIRST }, { IN, 0, AREA }, { IN, 1, FIRST }, { SOLVED, 1, SECOND }, { MOOD, 3, SECOND }, { IN, 0, AREA } } }
    };
    static char name[100];
    int file, i, k;

    new_files();
    CHECK(build() && (strcmp(report, "the solved theme on each return") == 0));

    for (i = 0; i < FILES * COUNT(visit); i++)
    {
        const int v = i / FILES, second = (places[i % FILES].second != 0) ? SECOND : FIRST;
        const MusicPlaces p = places[i % FILES];
        unsigned char *variables;
        int solved = visit[v].solved;

        file = i % FILES;
        snprintf(name, sizeof(name), "%s: %s", shape[file].name, visit[v].name);
        scenario = name;
        start(file);
        variables = aadMem->userVariables;
        variables[MOOD] = visit[v].mood;
        variables[p.solved] = solved;
        variables[p.room] = visit[v].inside;
        beats(9);
        CHECK(now_plays(file) == (!visit[v].inside ? AREA : solved ? second : FIRST));

        for (k = 0; k < COUNT(visit[v].step); k++)
        {
            const int variable = visit[v].step[k].variable, plays = visit[v].step[k].plays;

            if (variable == IN)
            {
                variables[p.room] = visit[v].step[k].value;
                variables[SOLVED] = visit[v].step[k].value ? 0 : variables[SOLVED];
                variables[p.solved] = solved;
            }
            else
            {
                variables[variable] = visit[v].step[k].value;
                solved |= variable == SOLVED;
            }

            playedCount = 0;
            beats(9);
            CHECK(now_plays(file) == ((plays == SECOND) ? second : plays));
        }
    }
}

/* the second part does not wait for the first one: no note of that one is heard */
static void test_first_note(void)
{
    int file, i;

    for (file = 0; file < FILES; file++)
    {
        const int key = 10 + ((places[file].second != 0) ? second_of(file) : places[file].first);
        int n = 0;

        scenario = shape[file].name;
        start(file);
        aadMem->userVariables[places[file].room] = aadMem->userVariables[places[file].solved] = 1;
        beats(9);

        for (i = 0; i < playedCount; i++)
        {
            CHECK((played[i].key == key) || (played[i].key <= 13));
            n += played[i].key == key;
        }

        CHECK(n >= 2);
    }
}

/* On a return the part after the solving plays one time, and then the room's loop until he goes out */
static void test_loop(void)
{
    int file, i;

    for (file = 0; file < FILES; file++)
    {
        if (places[file].second == 0)
        {
            continue;
        }

        scenario = shape[file].name;
        start(file);
        aadMem->userVariables[places[file].room] = aadMem->userVariables[places[file].solved] = 1;
        beats(39);
        CHECK(now_plays(file) == SECOND);

        for (i = 0; i < 2; i++)
        {
            beats(50);
            CHECK(now_plays(file) == (places[file].loop ? LOOP : FIRST));
        }

        aadMem->userVariables[places[file].room] = 0;
        beats(9);
        CHECK(now_plays(file) == AREA);
    }
}

/* all of the disc's file is there, and only the label of the theme's start leads to another place */
static void test_files(void)
{
    int file, i;

    for (file = 0; file < FILES; file++)
    {
        const AadSoundBankHdr *was = (AadSoundBankHdr *)image[file], *is = (AadSoundBankHdr *)served[file].data;
        const int tables = 40 + shape[file].programs * 8 + shape[file].tones * 16 + shape[file].waves * 4 + shape[file].sequences * 4, labels = shape[file].labels;
        const unsigned long *before = (unsigned long *)(image[file] + tables), *after = (unsigned long *)(served[file].data + tables);

        scenario = shape[file].name;
        CHECK((is->numSequences == was->numSequences) && (is->numLabels == labels + 2) && (is->headerSize == was->headerSize));
        CHECK(memcmp(&is[1], &was[1], tables - sizeof(*is)) == 0);
        CHECK(memcmp(&after[labels + 2], &before[labels], length[file] - tables - labels * 4) == 0);

        for (i = 0; i < labels; i++)
        {
            CHECK((after[i] == before[i]) == (i != places[file].entry));
        }
    }
}

/* a file is missing, has one more word, or has one other bit: the others are there */
static void test_refusals(void)
{
    char expected[160];
    int i, k;

    for (i = 0; i < 100; i++)
    {
        int file;

        new_files();
        file = spoil_file(i);
        scenario = shape[file].name;
        snprintf(expected, sizeof(expected), "the solved theme on each return, but not with these files, which are missing or not as expected: %s", shape[file].name);
        CHECK(!build() && (strcmp(report, expected) == 0));

        for (k = 0; k < FILES; k++)
        {
            CHECK((served[k].data == NULL) == (k == file));
        }
    }

    scenario = "two files";
    new_files();
    length[ALMA] += 4;
    length[UWSP] += 4;
    CHECK(!build() && (strstr(report, "expected: alma, uwsp") != NULL) && (served[ALSP].data != NULL));
}

int main(void)
{
    test_rooms();
    test_first_note();
    test_loop();
    test_files();
    test_refusals();

    return 0;
}
