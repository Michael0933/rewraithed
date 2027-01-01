/* uncut_glyph_music.c: the Sound Glyph's piece goes into the music files of the tomb's area.
 * The files here are the test's own, with invented notes at the places where the disc's pieces are
 * cut. The game's sequencer (AADLIB.c) plays the result. A beat of the piece is half a second, one
 * of the area's music a quarter. The Sunlight Forge has the same two files (uncut_forge_music.c). */
#include "uncut_glyph_music.h"

enum { ALMA, ALSP, PLMA, PLSP, SNSP, MAY, FILES };

#include "../common/music_file.h"

enum { GLYPH_ROOM = 125, GLYPH_DONE = 114, FORGE_USED = 116 };     /* variables of the music */
enum { AREA_PLAYS, GLYPH_PLAYS, SOLVED_PLAYS, FORGE_PLAYS, FORGE_USED_PLAYS };

static const MusicShape shape[FILES] =
{
    { "alma", 24824, 0x027AF3B6, 24, 54, 23, 7, 50 }, { "alsp", 21292, 0x512B956B, 56, 98, 26, 6, 42 },
    { "plma", 14804, 0x89E6BB09, 25, 61, 31, 4, 42 }, { "plsp", 19788, 0xDD91E0B3, 54, 156, 40, 5, 40 },
    { "snsp", 15520, 0xFC89D934, 54, 156, 40, 4, 40 }, { "pillar1", 38164, 0xEAEEF103, 25, 61, 31, 5, 30 }
};

static const MusicPlaces places[FILES] = { [PLMA] = { 27, 5, 36, 31 }, [PLSP] = { 27, 5, 35, 30 } };

static MusicShape shape_of(int file) { return shape[file]; }
static MusicPlaces places_of(int file) { return places[file]; }
static int is_piece(int file, int sequence) { return (sequence == 3) && ((file == MAY) || (file == SNSP)); }
static AadSequenceHdr sequence_of(int file, int i) { return (AadSequenceHdr){ .quarterNoteTime = is_piece(file, i) ? 500000 : 250000, .numTracks = 1 }; }

/* --- the pieces --- */

static long written;            /* the tick of the last event */

static long since(long tick)
{
    long delta = tick - written;

    written = tick;

    return delta;
}

/* `length` ticks. The next event comes after its end */
static void tone(long tick, int channel, int key, long length)
{
    note(since(tick), channel, key, 100);
    note(since(tick + length), channel, key, 0);
}

/* the next event is at this byte of the track. Nothing plays in channel 15 */
static void fill_to(int place)
{
    while ((place - (track - track_start)) % 6 != 0)
    {
        program(15, 1);
    }

    while (track - track_start < place)
    {
        volume(15, 1);
    }

    CHECK(track - track_start == place);
}

/* May's: beats 0 to 32, 32 to 96 and 96 to 144. What is between two parts must not play */
static void material_track(void)
{
    static const unsigned char first[] = { 0, 0x98, 70, 100 }, ends[] = { 0, 0x90, 24, 0, 0, 0x98, 65, 0 };

    memcpy(track, first, sizeof(first));        /* before its program, so nothing plays it */
    track += sizeof(first);
    program(2, 9);
    volume(2, 100);
    program(0, 7);
    program(8, 8);
    fill_to(118);
    tone(BEAT, 2, 40, BEAT);
    tone(30 * BEAT, 2, 41, 600);
    fill_to(1273);
    note(since(32 * BEAT), 2, 99, 100);
    tone(32 * BEAT, 2, 50, BEAT);
    put(since(50 * BEAT), 3, 0xB2, 7, 60, 0, 0, 0);
    put(since(55 * BEAT), 3, 0xE2, 0, 80, 0, 0, 0);
    tone(60 * BEAT, 2, 51, BEAT);
    put(since(90 * BEAT), 3, 0xE2, 0, 64, 0, 0, 0);
    put(since(94 * BEAT), 3, 0xB2, 7, 100, 0, 0, 0);
    tone(95 * BEAT, 2, 52, BEAT - 10);
    fill_to(3249);
    tone(96 * BEAT, 2, 60, BEAT);
    tone(110 * BEAT, 2, 61, BEAT);
    note(since(143 * BEAT), 0, 24, 100);
    note(0, 8, 65, 100);
    volume(15, 1);
    put(since(144 * BEAT - 20), 3, 0xBF, 7, 1, 0, 0, 0);
    fill_to(5012);
    program(2, 3);
    memcpy(track, ends, sizeof(ends));
    track += sizeof(ends);
    note(0, 2, 98, 100);
    end();
}

static void spectral_track(void)
{
    program(2, 9);
    tone(0, 2, 42, BEAT);
    tone(31 * BEAT, 2, 41, BEAT - 10);
    fill_to(1485);
    put(since(32 * BEAT), 2, 0xC2, 3, 0, 0, 0, 0);
    tone(32 * BEAT, 2, 50, BEAT);
    tone(95 * BEAT, 2, 52, BEAT - 6);
    fill_to(3976);
    note(0, 2, 99, 100);
    end();
}

static void write_track(int file, int sequence, int number)
{
    (void)number;
    written = 0;

    if (!is_piece(file, sequence))
    {
        plain_track(10 + sequence);
    }
    else if (file == MAY)
    {
        material_track();
    }
    else
    {
        spectral_track();
    }
}

/* --- what plays --- */

static int build(void)
{
    forget_served();

    return uncut_glyph_music(read_main, read_may, add_file, NULL, report, sizeof(report));
}

/* a part of a piece and nothing else, or the area's own music. The spectral pieces have one part. The
 * glyph's material one is as loud as the area's music, and the others get another volume */
static int now_plays(int file)
{
    static const int material[] = { GLYPH_PLAYS, SOLVED_PLAYS, FORGE_PLAYS, FORGE_USED_PLAYS }, spectral[] = { GLYPH_PLAYS, FORGE_PLAYS };
    AadSequenceSlot **slot = aadMem->sequenceSlots;
    const int added = slot[1]->sequenceNumberAssigned - shape[file].sequences;
    const int part = (added < 0) ? AREA_PLAYS : (file == PLMA) ? material[added] : spectral[added];

    CHECK((slot[0]->status & 1) && (slot[1]->status & 1));
    CHECK((part != AREA_PLAYS) ? !((slot[2]->status | slot[3]->status) & 1) : (slot[2]->status & slot[3]->status & 1));
    CHECK((slot[1]->slotVolume == AREA_VOLUME) == ((part == AREA_PLAYS) || ((file == PLMA) && (part <= SOLVED_PLAYS))));

    return part;
}

/* The way as the music sees it: a variable gets a value, and what plays 9 beats later */
static void test_rooms(void)
{
    enum { IN = GLYPH_ROOM, A = AREA_PLAYS, G = GLYPH_PLAYS, S = SOLVED_PLAYS, F = FORGE_PLAYS, U = FORGE_USED_PLAYS };
    static const struct { const char *name; int file, mood, before; struct { int variable, value, plays; } step[6]; int after, used; } room[] =
    {
        { "from the door until he goes out with the glyph", PLMA, 0, 0, { { IN, 1, G }, { SOLVED, 1, S }, { MOOD, 3, S }, { IN, 0, A }, { IN, 1, A }, { IN, 0, A } }, 1 },
        { "an enemy sees him at the door", PLMA, 3, 0, { { IN, 1, G }, { MOOD, 4, G }, { SOLVED, 1, S }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, A } }, 1 },
        { "in combat", PLMA, 4, 0, { { IN, 1, G }, { MOOD, 0, G }, { MOOD, 4, G }, { SOLVED, 1, S }, { IN, 0, A }, { IN, 1, A } }, 1 },
        { "out and in before he has it", PLMA, 0, 0, { { IN, 1, G }, { IN, 0, A }, { IN, 1, G }, { IN, 0, A }, { MOOD, 4, A }, { MOOD, 0, A } }, 0 },
        { "a save from after the glyph", PLMA, 0, 1, { { IN, 1, A }, { MOOD, 3, A }, { MOOD, 4, A }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, A } }, 1 },
        { "a boss's flag is not the glyph's", PLMA, 0, 0, { { BATTLE_ROOM, 1, A }, { MOOD, 3, A }, { MOOD, 4, A }, { BATTLE_ROOM, 0, A }, { MOOD, 0, A }, { IN, 1, G } }, 0 },
        { "spectral, no part for the solved puzzle", PLSP, 0, 0, { { IN, 1, G }, { IN, 0, A }, { IN, 1, G }, { SOLVED, 1, A }, { IN, 0, A }, { IN, 1, A } }, 1 },
        { "spectral, an enemy sees him at the door", PLSP, 3, 0, { { IN, 1, G }, { MOOD, 0, G }, { MOOD, 3, G }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, G } }, 0 },
        { "spectral, in combat", PLSP, 4, 0, { { IN, 1, G }, { MOOD, 0, G }, { IN, 0, A }, { MOOD, 4, A }, { IN, 1, G }, { IN, 0, A } }, 0 },
        { "spectral, a save from after the glyph", PLSP, 0, 1, { { IN, 1, A }, { MOOD, 3, A }, { MOOD, 4, A }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, A } }, 1 },
        { "the Sunlight Forge, after the glyph", PLMA, 0, 1, { { FORGE_ROOM, 1, F }, { SOLVED, 1, U }, { FORGE_ROOM, 0, A }, { FORGE_ROOM, 1, A }, { FORGE_ROOM, 0, A }, { IN, 1, A } }, 1, 1 },
        { "the Sunlight Forge in combat, before the glyph", PLMA, 4, 0, { { FORGE_ROOM, 1, F }, { FORGE_ROOM, 0, A }, { IN, 1, G }, { SOLVED, 1, S }, { IN, 0, A }, { FORGE_ROOM, 1, F } }, 1, 0 },
        { "the Sunlight Forge, spectral", PLSP, 3, 0, { { FORGE_ROOM, 1, F }, { FORGE_ROOM, 0, A }, { IN, 1, G }, { IN, 0, A }, { FORGE_ROOM, 1, F }, { SOLVED, 1, A } }, 0, 1 }
    };
    int i, k;

    new_files();
    scenario = "the tomb's music";
    CHECK(build() && (strcmp(report, "the tomb's piece") == 0));
    CHECK((served[ALMA].data == NULL) && (served[ALSP].data == NULL) && (served[SNSP].data == NULL) && (served[MAY].data == NULL));

    for (i = 0; i < COUNT(room); i++)
    {
        scenario = room[i].name;
        start(room[i].file);
        aadMem->userVariables[MOOD] = room[i].mood;
        aadMem->userVariables[GLYPH_DONE] = room[i].before;
        beats(9);
        CHECK(now_plays(room[i].file) == AREA_PLAYS);

        for (k = 0; k < COUNT(room[i].step); k++)
        {
            aadMem->userVariables[room[i].step[k].variable] = room[i].step[k].value;
            beats(9);
            CHECK(now_plays(room[i].file) == room[i].step[k].plays);
            CHECK(aadMem->userVariables[SOLVED] == 0);
        }

        CHECK((aadMem->userVariables[GLYPH_DONE] == room[i].after) && (aadMem->userVariables[FORGE_USED] == room[i].used));
    }
}

/* --- the notes --- */

typedef struct { int beat, program, key; } Expected;

/* Their times count from the first one. A loop that is some ticks too short is two updates early in its third turn */
static void check_notes(long begin, const Expected *expected, int count)
{
    int i;

    CHECK((playedCount == count) && (labs(played[0].update - begin - expected[0].beat * UPDATES) <= 2));
    begin = played[0].update - expected[0].beat * UPDATES;

    for (i = 0; i < count; i++)
    {
        CHECK((labs(played[i].update - begin - expected[i].beat * UPDATES) <= 1) && (played[i].key == expected[i].key) && (played[i].program == expected[i].program));
    }
}

static int is_held(int key)
{
    int i, n = 0;

    for (i = 0; i < 24; i++)
    {
        n += ((aadMem->synthVoice[i].voiceID >> 4) == 1) && (aadMem->synthVoice[i].note == key);
    }

    return n;
}

/* from now on only the notes of this part count */
static long wait_for(int file, int plays)
{
    long limit = now + 9 * UPDATES;

    while (now_plays(file) != plays)
    {
        CHECK(now < limit);
        playedCount = 0;
        updates(1);
    }

    return now;
}

static long enter(int file)
{
    start(file);
    beats(1);
    aadMem->userVariables[GLYPH_ROOM] = 1;

    return wait_for(file, GLYPH_PLAYS);
}

/* the disc's changes of the loop: beats 50 and 55, and back at 90 and 94. `beat` is that of the loop's start */
static void check_changes(long begin, int beat)
{
    AadSequenceSlot *slot = aadMem->sequenceSlots[1];

    updates(begin + (beat + 17) * UPDATES - now);
    CHECK((slot->volume[2] == 100) && (slot->pitchWheel[2] == 64 << 7));
    beats(2);
    CHECK((slot->volume[2] == 60) && (slot->pitchWheel[2] == 64 << 7));
    beats(5);
    CHECK((slot->volume[2] == 60) && (slot->pitchWheel[2] == 80 << 7));
    updates(begin + (beat + 63) * UPDATES + UPDATES / 2 - now);
    CHECK((slot->volume[2] == 100) && (slot->pitchWheel[2] == 64 << 7) && (is_held(52) == 1));
    beats(1);
    CHECK(is_held(52) == 0);
}

static void test_notes(void)
{
    static const Expected glyph[] =
    {
        { 1, 9, 40 }, { 30, 9, 41 }, { 32, 9, 50 }, { 60, 9, 51 }, { 95, 9, 52 },
        /* and from beat 32 again, two times */
        { 96, 9, 50 }, { 124, 9, 51 }, { 159, 9, 52 }, { 160, 9, 50 }, { 188, 9, 51 }
    };
    static const Expected solved[] =
    {
        { 0, 9, 60 }, { 14, 9, 61 }, { 47, 7, 24 }, { 47, 8, 65 },
        /* this part plays one time */
        { 48, 9, 50 }, { 76, 9, 51 }, { 111, 9, 52 }, { 112, 9, 50 }, { 140, 9, 51 }, { 175, 9, 52 }, { 176, 9, 50 }
    };
    static const Expected spectral[] =
    {
        { 0, 9, 42 }, { 31, 9, 41 }, { 32, 9, 50 }, { 95, 9, 52 }, { 96, 9, 50 }, { 159, 9, 52 }, { 160, 9, 50 }
    };
    long begin;

    new_files();
    CHECK(build());

    scenario = "the piece until he has the glyph";
    begin = enter(PLMA);
    check_changes(begin, 32);
    check_changes(begin, 96);
    beats(30);
    check_notes(begin, glyph, COUNT(glyph));

    scenario = "the piece when he has it";
    aadMem->userVariables[SOLVED] = 1;
    begin = wait_for(PLMA, SOLVED_PLAYS);
    updates(47 * UPDATES + UPDATES / 2);
    CHECK((is_held(24) == 1) && (is_held(65) == 1));
    beats(1);
    CHECK((is_held(24) == 0) && (is_held(65) == 0));        /* their ends are behind the jump of May's piece */
    check_changes(begin, 48);
    beats(65);
    check_notes(begin, solved, COUNT(solved));

    scenario = "the piece in the spectral realm";
    begin = enter(PLSP);
    beats(161);
    check_notes(begin, spectral, COUNT(spectral));
}

/* a file is missing, has one more word, or has one other bit */
static void test_refusals(void)
{
    char expected[120];
    int i;

    for (i = 0; i < 150; i++)
    {
        int file;

        new_files();
        file = spoil_file(i);
        scenario = shape[file].name;
        snprintf(expected, sizeof(expected), "no piece: %s is missing or not as expected", shape[file].name);
        CHECK(!build() && (strcmp(report, expected) == 0));

        for (file = 0; file < FILES; file++)
        {
            CHECK(served[file].data == NULL);
        }
    }
}

int main(void)
{
    test_rooms();
    test_notes();
    test_refusals();

    return 0;
}
