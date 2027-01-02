/* uncut_glyph_music.c: the Sound Glyph's piece goes into the music files of the tomb's area.
 * The files here are the test's own, with invented notes at the places where the disc's pieces are
 * cut. The game's sequencer (AADLIB.c) plays the result. A beat of the piece is half a second, one
 * of the area's music a quarter. The Sunlight Forge has the same two files, and its piece has a third part
 * of May's (uncut_forge_music.c). */
#include "uncut_glyph_music.h"

enum { ALMA, ALSP, PLMA, PLSP, SNSP, MAY, MAY_ALMA, MAY_ALSP, FILES };

#include "../common/music_file.h"

enum { GLYPH_DONE = 114, FORGE_USED = 116 };     /* variables of the music */
enum { AREA_PLAYS, GLYPH_PLAYS, SOLVED_PLAYS, FORGE_PLAYS, FORGE_USED_PLAYS };

static const MusicShape shape[FILES] =
{
    { "alma", 24824, 0x027AF3B6, 24, 54, 23, 7, 50 }, { "alsp", 21292, 0x512B956B, 56, 98, 26, 6, 42 },
    { "plma", 14804, 0x89E6BB09, 25, 61, 31, 4, 42 }, { "plsp", 19788, 0xDD91E0B3, 54, 156, 40, 5, 40 },
    { "snsp", 15520, 0xFC89D934, 54, 156, 40, 4, 40 }, { "pillar1", 38164, 0xEAEEF103, 25, 61, 31, 5, 30 },
    { "aluka1", 43656, 0x9CB7188B, 23, 58, 25, 6, 63 }, { "alukasp1", 34600, 0x1B209462, 53, 148, 40, 8, 33 }
};

static const MusicPlaces places[FILES] = { [PLMA] = { 27, 5, 36, 31 }, [PLSP] = { 27, 5, 35, 30 } };

static MusicShape shape_of(int file) { return shape[file]; }
static MusicPlaces places_of(int file) { return places[file]; }
static int is_piece(int file, int sequence) { return (sequence == 3) && ((file == MAY) || (file == SNSP)); }

/* the parts of the forge's piece for after the forging, each in the order of its notes. A channel has one program */
enum { FORGE_SECOND = 1, FORGE_THIRD, SPECTRAL_SECOND, SPECTRAL_THIRD };

static const struct { int part, beat, channel, key, beats; } forge_notes[] =
{
    { FORGE_SECOND, 1, 12, 39, 1 }, { FORGE_SECOND, 15, 12, 40, 4 },       /* longer than the part */
    { FORGE_THIRD, 1, 12, 38, 1 },                  /* the discs' other parts again, in this one sequence */
    { FORGE_THIRD, 41, 12, 38, 1 }, { FORGE_THIRD, 56, 10, 60, 1 }, { FORGE_THIRD, 58, 12, 39, 1 }, { FORGE_THIRD, 60, 12, 50, 1 }, { FORGE_THIRD, 62, 3, 40, 1 },
    { FORGE_THIRD, 64, 9, 18, 1 }, { FORGE_THIRD, 66, 9, 16, 1 }, { FORGE_THIRD, 68, 9, 24, 1 }, { FORGE_THIRD, 70, 0, 60, 1 }, { FORGE_THIRD, 72, 5, 61, 1 },
    { FORGE_THIRD, 74, 15, 63, 1 }, { FORGE_THIRD, 76, 7, 60, 1 }, { FORGE_THIRD, 87, 0, 64, 5 },        /* channel 7 is in no line */
    { SPECTRAL_SECOND, 0, 0, 40, 1 }, { SPECTRAL_SECOND, 2, 1, 45, 1 }, { SPECTRAL_SECOND, 4, 2, 46, 1 }, { SPECTRAL_SECOND, 6, 4, 47, 1 }, { SPECTRAL_SECOND, 8, 10, 48, 1 },
    { SPECTRAL_SECOND, 10, 14, 49, 1 }, { SPECTRAL_SECOND, 12, 15, 52, 1 }, { SPECTRAL_SECOND, 15, 0, 41, 4 },
    { SPECTRAL_THIRD, 0, 0, 42, 1 }, { SPECTRAL_THIRD, 2, 3, 45, 1 }, { SPECTRAL_THIRD, 4, 4, 46, 1 }, { SPECTRAL_THIRD, 6, 5, 47, 1 }, { SPECTRAL_THIRD, 8, 8, 48, 1 },
    { SPECTRAL_THIRD, 10, 10, 49, 1 }, { SPECTRAL_THIRD, 12, 14, 52, 1 }, { SPECTRAL_THIRD, 14, 15, 53, 1 }, { SPECTRAL_THIRD, 31, 0, 43, 5 }
};

static int forge_part(int file, int sequence)
{
    return ((file == ALMA) && (sequence == 5)) ? FORGE_SECOND : ((file == MAY_ALMA) && (sequence == 5)) ? FORGE_THIRD :
        ((file == MAY_ALSP) && (sequence == 2)) ? SPECTRAL_SECOND : ((file == MAY_ALSP) && (sequence == 3)) ? SPECTRAL_THIRD : 0;
}

static AadSequenceHdr sequence_of(int file, int i) { return (AadSequenceHdr){ .quarterNoteTime = (is_piece(file, i) || (file == ALMA) || (file == ALSP) || forge_part(file, i)) ? 500000 : 250000, .numTracks = 1 }; }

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

static void forge_track(int part)
{
    int i;

    for (i = 0; i < COUNT(forge_notes); i++)
    {
        if (forge_notes[i].part == part)
        {
            volume(forge_notes[i].channel, 100);
            tone(forge_notes[i].beat * BEAT, forge_notes[i].channel, forge_notes[i].key, forge_notes[i].beats * BEAT);
        }
    }

    end();
}

static void write_track(int file, int sequence, int number)
{
    (void)number;
    written = 0;

    if (forge_part(file, sequence) != 0)
    {
        forge_track(forge_part(file, sequence));
    }
    else if (!is_piece(file, sequence))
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

/* a part of a piece and nothing else, or the area's own music. The glyph's spectral one has one part. The
 * glyph's material one is as loud as the area's music, and the others get another volume */
static int now_plays(int file)
{
    static const int material[] = { GLYPH_PLAYS, SOLVED_PLAYS, FORGE_PLAYS, FORGE_USED_PLAYS }, spectral[] = { GLYPH_PLAYS, FORGE_PLAYS, FORGE_USED_PLAYS };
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
        { "from the door until he goes out with the glyph", PLMA, 0, 0, { { IN, 1, G }, { SOLVED, 1, S }, { MOOD, 3, S }, { IN, 0, A }, { IN, 1, S }, { IN, 0, A } }, 1 },
        { "an enemy sees him at the door", PLMA, 3, 0, { { IN, 1, G }, { MOOD, 4, G }, { SOLVED, 1, S }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, S } }, 1 },
        { "in combat", PLMA, 4, 0, { { IN, 1, G }, { MOOD, 0, G }, { MOOD, 4, G }, { SOLVED, 1, S }, { IN, 0, A }, { IN, 1, S } }, 1 },
        { "out and in before he has it", PLMA, 0, 0, { { IN, 1, G }, { IN, 0, A }, { IN, 1, G }, { IN, 0, A }, { MOOD, 4, A }, { MOOD, 0, A } }, 0 },
        { "a save from after the glyph", PLMA, 0, 1, { { IN, 1, S }, { MOOD, 3, S }, { MOOD, 4, S }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, S } }, 1 },
        { "a boss's flag is not the glyph's", PLMA, 0, 0, { { BATTLE_ROOM, 1, A }, { MOOD, 3, A }, { MOOD, 4, A }, { BATTLE_ROOM, 0, A }, { MOOD, 0, A }, { IN, 1, G } }, 0 },
        { "spectral, no part for the solved puzzle", PLSP, 0, 0, { { IN, 1, G }, { IN, 0, A }, { IN, 1, G }, { SOLVED, 1, G }, { IN, 0, A }, { IN, 1, G } }, 1 },
        { "spectral, an enemy sees him at the door", PLSP, 3, 0, { { IN, 1, G }, { MOOD, 0, G }, { MOOD, 3, G }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, G } }, 0 },
        { "spectral, in combat", PLSP, 4, 0, { { IN, 1, G }, { MOOD, 0, G }, { IN, 0, A }, { MOOD, 4, A }, { IN, 1, G }, { IN, 0, A } }, 0 },
        { "spectral, a save from after the glyph", PLSP, 0, 1, { { IN, 1, G }, { MOOD, 3, G }, { MOOD, 4, G }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, G } }, 1 },
        { "the Sunlight Forge, after the glyph", PLMA, 0, 1, { { FORGE_ROOM, 1, F }, { SOLVED, 1, U }, { FORGE_ROOM, 0, A }, { FORGE_ROOM, 1, U }, { FORGE_ROOM, 0, A }, { IN, 1, S } }, 1, 1 },
        { "the Sunlight Forge in combat, before the glyph", PLMA, 4, 0, { { FORGE_ROOM, 1, F }, { FORGE_ROOM, 0, A }, { IN, 1, G }, { SOLVED, 1, S }, { IN, 0, A }, { FORGE_ROOM, 1, F } }, 1, 0 },
        { "the Sunlight Forge, spectral", PLSP, 3, 0, { { FORGE_ROOM, 1, F }, { FORGE_ROOM, 0, A }, { IN, 1, G }, { IN, 0, A }, { FORGE_ROOM, 1, F }, { SOLVED, 1, U } }, 0, 1 }
    };
    int i, k;

    new_files();
    scenario = "the tomb's music";
    CHECK(build() && (strcmp(report, "the tomb's piece") == 0));
    CHECK((served[ALMA].data == NULL) && (served[ALSP].data == NULL) && (served[SNSP].data == NULL) && (served[MAY].data == NULL) && (served[MAY_ALMA].data == NULL) && (served[MAY_ALSP].data == NULL));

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

/* Raziel uses the forge and changes the realm in it. The other realm's file loads, and the variables stay */
static void test_realms(void)
{
    static const int moods[] = { 0, 3, 4 };
    int i, file;

    new_files();
    CHECK(build());

    for (i = 0; i < COUNT(moods) * 2; i++)
    {
        unsigned char *variables;
        int k;

        file = (i % 2) ? PLSP : PLMA;
        scenario = (i % 2) ? "from the used forge to the material realm" : "from the used forge to the spectral realm";
        start(file);
        variables = aadMem->userVariables;
        variables[FORGE_ROOM] = 1;
        beats(9);
        CHECK(now_plays(file) == FORGE_PLAYS);
        variables[SOLVED] = 1;
        beats(9);
        CHECK((now_plays(file) == FORGE_USED_PLAYS) && (variables[FORGE_USED] == 1));

        for (k = 0; k < 2; k++)
        {
            file = (file == PLMA) ? PLSP : PLMA;
            start(file);
            variables = aadMem->userVariables;
            variables[MOOD] = moods[i / 2];
            variables[FORGE_ROOM] = variables[FORGE_USED] = 1;
            beats(9);
            CHECK((now_plays(file) == FORGE_USED_PLAYS) && (variables[FORGE_USED] == 1));
            CHECK(aadMem->sequenceSlots[0]->tempo.quarterNoteTime == 500000);       /* the waits end with a bar of the theme */
        }

        scenario = "he goes out of the used forge and comes back";
        variables[FORGE_ROOM] = 0;
        beats(9);
        CHECK(now_plays(file) == AREA_PLAYS);
        variables[FORGE_ROOM] = 1;
        beats(9);
        CHECK((now_plays(file) == FORGE_USED_PLAYS) && (variables[FORGE_USED] == 1));
    }
}

/* --- the notes --- */

/* velocity 0: any */
typedef struct { int beat, program, key, velocity; } Expected;

/* Their times count from the first one. A loop that is some ticks too short is two updates early in its third turn */
static void check_notes(long begin, const Expected *expected, int count)
{
    int i;

    CHECK((playedCount == count) && (labs(played[0].update - begin - expected[0].beat * UPDATES) <= 2));
    begin = played[0].update - expected[0].beat * UPDATES;

    for (i = 0; i < count; i++)
    {
        CHECK((labs(played[i].update - begin - expected[i].beat * UPDATES) <= 1) && (played[i].key == expected[i].key) && (played[i].program == expected[i].program) &&
            ((expected[i].velocity == 0) || (played[i].velocity == expected[i].velocity)));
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

static long enter(int file, int room, int plays)
{
    start(file);
    beats(1);
    aadMem->userVariables[room] = 1;

    return wait_for(file, plays);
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
    begin = enter(PLMA, GLYPH_ROOM, GLYPH_PLAYS);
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
    begin = enter(PLSP, GLYPH_ROOM, GLYPH_PLAYS);
    beats(161);
    check_notes(begin, spectral, COUNT(spectral));
}

/* The forge after the forging: 16 beats one time, then 32 in a loop. `last`: the long notes at the ends of the two parts */
static void check_forge(const char *name, int file, const int *last, const Expected *expected, int count)
{
    long begin;
    int i;

    scenario = name;
    enter(file, FORGE_ROOM, FORGE_PLAYS);
    aadMem->userVariables[SOLVED] = 1;
    begin = wait_for(file, FORGE_USED_PLAYS);

    for (i = 0; i < 2; i++)
    {
        updates(begin + ((i == 0) ? 15 : 47) * UPDATES + UPDATES / 2 - now);
        CHECK(is_held(last[i]) == 1);
        beats(1);
        CHECK(is_held(last[i]) == 0);
    }

    updates(begin + 84 * UPDATES - UPDATES / 2 - now);
    check_notes(begin, expected, count);
}

static void test_forge_notes(void)
{
    /* the port's own strokes are at beats 3 and 11 */
    static const Expected material[] =
    {
        { 1, 15, 68, 127 }, { 3, 15, 94 }, { 11, 15, 94 }, { 15, 15, 69 },
        { 16, 18, 60 }, { 16, 19, 99, 103 }, { 18, 23, 15, 127 }, { 20, 15, 67, 91 }, { 20, 20, 53, 104 }, { 22, 8, 40, 68 }, { 24, 18, 57, 82 }, { 26, 21, 34, 64 }, { 28, 20, 51, 80 },
        { 30, 5, 48, 127 }, { 32, 1, 61, 127 }, { 34, 21, 91, 111 }, { 47, 5, 52 },
        /* and the third part again */
        { 48, 18, 60 }, { 48, 19, 99 }, { 50, 23, 15 }, { 52, 15, 67 }, { 52, 20, 53 }, { 54, 8, 40 }, { 56, 18, 57 }, { 58, 21, 34 }, { 60, 20, 51 }, { 62, 5, 48 }, { 64, 1, 61 }, { 66, 21, 91 },
        { 79, 5, 52 }, { 80, 18, 60 }, { 80, 19, 99 }, { 82, 23, 15 }
    };
    /* the disc's programs and keys. The first part is softer than the other one */
    static const Expected spectral[] =
    {
        { 0, 34, 40, 70 }, { 2, 1, 45, 70 }, { 4, 33, 46, 70 }, { 6, 35, 47, 70 }, { 8, 21, 48, 70 }, { 10, 29, 49, 70 }, { 12, 0, 52, 70 }, { 15, 34, 41 },
        { 16, 34, 42, 79 }, { 18, 19, 45, 79 }, { 20, 35, 46, 79 }, { 22, 28, 47, 79 }, { 24, 31, 48, 79 }, { 26, 21, 49, 79 }, { 28, 29, 52, 79 }, { 30, 0, 53, 79 }, { 47, 34, 43 },
        { 48, 34, 42 }, { 50, 19, 45 }, { 52, 35, 46 }, { 54, 28, 47 }, { 56, 31, 48 }, { 58, 21, 49 }, { 60, 29, 52 }, { 62, 0, 53 }, { 79, 34, 43 }, { 80, 34, 42 }, { 82, 19, 45 }
    };

    /* before the forging, only the port's strokes: beats 7.75 to 39.75 are the loop */
    static const Expected puzzle[] = { { 11, 15, 94 }, { 15, 18, 46 }, { 19, 15, 94 }, { 27, 15, 94 }, { 31, 18, 46 }, { 35, 15, 94 }, { 43, 15, 94 }, { 47, 18, 46 } };
    long begin;

    new_files();
    CHECK(build());
    scenario = "the forge's piece before the forging";
    begin = enter(PLMA, FORGE_ROOM, FORGE_PLAYS);
    beats(50);
    check_notes(begin, puzzle, COUNT(puzzle));
    check_forge("the forge's piece after the forging", PLMA, (const int[]){ 69, 52 }, material, COUNT(material));
    check_forge("and in the spectral realm", PLSP, (const int[]){ 41, 43 }, spectral, COUNT(spectral));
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
    test_realms();
    test_notes();
    test_forge_notes();
    test_refusals();

    return 0;
}
