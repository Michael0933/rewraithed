/* uncut_boss_music.c: the themes of Turel and Dumah go into the music files of their
 * areas. The files here are the test's own, with invented notes. The game's
 * sequencer (AADLIB.c) plays the result. A beat of the themes is half a second, one of the
 * areas' music a quarter. */
#include "uncut_boss_music.h"

enum { ALSP, ALMA, MLMA, MLSP, UCMA, UCSP, MAY, FILES };

#include "../common/music_file.h"

enum { DUMAH_COUNT = 104, HAS_SPIRIT = 111 };      /* variables of the music */

static const MusicShape shape[FILES] =
{
    { "alsp", 21292, 0x512B956B, 56, 98, 26, 6, 42 }, { "alma", 24824, 0x027AF3B6, 24, 54, 23, 7, 50 }, { "mlma", 25508, 0x6B35B8B5, 26, 83, 33, 7, 37 }, { "mlsp", 29960, 0x67B14949, 54, 156, 40, 6, 48 },
    { "ucma", 33328, 0xE7A9887D, 24, 86, 30, 5, 33 }, { "ucsp", 31020, 0x1B17E557, 54, 89, 19, 4, 31 }, { "undrcty1", 38152, 0xDD57B4A7, 19, 64, 28, 5, 22 }
};

static const MusicPlaces places[FILES] =
{
    [MLMA] = { 25, 5, 31, 26, .entry = 22, .second = 23, .room = GLYPH_ROOM, .solved = HAS_SPIRIT, .first = 4 },
    [MLSP] = { 34, 5, 42, 37, .entry = 31, .second = 32, .room = GLYPH_ROOM, .solved = HAS_SPIRIT, .first = 4 }, [UCMA] = { 19, 5, 0, 20, DUMAH_COUNT, .slow = 6 }, [UCSP] = { 19, 5, 0, 21 }
};

/* The bosses' piece in the spectral realm, 192 beats: { channel, program, volume } */
enum { S_CHORD, S_BASS, S_MELODY, S_GONG, S_HITS, S_BOOM, SPECTRAL_TRACKS };
static const int spectral_channel[SPECTRAL_TRACKS] = { 0, 3, 5, 6, 9, 11 }, spectral_program[SPECTRAL_TRACKS] = { 27, 1, 3, 39, 37, 21 };

static void spectral_track(int i)
{
    int c = spectral_channel[i];

    program(c, spectral_program[i]);
    volume(c, 127);

    switch (i)
    {
    case S_CHORD:           /* beats 4, 5 and 6, and one a tick before 188, which nothing ends */
        volume(c, 63);
        note(4 * BEAT, c, 60, 127);
        note(BEAT / 2, c, 60, 0);
        loop(2);
        note(BEAT / 2, c, 61, 127);
        note(BEAT / 2, c, 61, 0);
        loop_end(0);
        note(181 * BEAT + BEAT / 2 - 1, c, 62, 127);
        break;
    case S_BASS:            /* one in each 64 beats, a tick late */
        loop(0);
        note(1, c, 40, 127);
        note(2 * BEAT, c, 40, 0);
        loop_end(62 * BEAT - 1);
        break;
    case S_MELODY:          /* beats 2, 84 and 130 */
        note(2 * BEAT, c, 52, 127);
        note(BEAT, c, 52, 0);
        note(81 * BEAT, c, 50, 127);
        note(BEAT, c, 50, 0);
        note(45 * BEAT, c, 50, 127);
        note(BEAT, c, 50, 0);
        break;
    case S_GONG:
        note(0, c, 70, 127);
        note(BEAT, c, 70, 0);
        break;
    case S_HITS:            /* 78 at beats 3.5, 7.5, 11.5, 15.5 and 16, and 72 at 17 */
        loop(3);
        note(3 * BEAT + BEAT / 2, c, 78, 63);
        note(BEAT / 2, c, 78, 0);
        loop_end(0);
        note(3 * BEAT + BEAT / 2, c, 78, 63);
        note(BEAT / 2, c, 78, 0);
        note(0, c, 78, 63);
        note(BEAT, c, 78, 0);
        note(0, c, 72, 63);
        note(BEAT, c, 72, 0);
        break;
    case S_BOOM:            /* an accent stands at beat 20.5 */
        note(20 * BEAT + BEAT / 2, c, 62, 80);
        note(BEAT / 4, c, 62, 0);
        note(BEAT / 4, c, 62, 80);
        note(BEAT / 4, c, 62, 0);
        break;
    }

    end();
}

/* Rahab's battle: beat 4 has the first note of the chords above too, and beat 6 one more.
 * The other track has a quiet pattern on one note. */
static void battle_track(int i)
{
    int c = (i == 0) ? 8 : 15;

    program(c, 1);
    volume(c, 127);

    if (i == 0)
    {
        note(4 * BEAT, c, 36, 40);
        note(BEAT, c, 36, 0);
        note(BEAT, c, 30, 127);
        note(BEAT, c, 30, 0);
    }
    else
    {
        note(BEAT / 4 * 3, c, 84, 40);
        note(BEAT / 4, c, 84, 0);
        note(0, c, 84, 40);
        note(BEAT / 4, c, 84, 0);
    }

    end();
}

static MusicShape shape_of(int file) { return shape[file]; }
static MusicPlaces places_of(int file) { return places[file]; }

static AadSequenceHdr sequence_of(int file, int i)
{
    int theme = (file == ALSP) && (i == 4), battle = (file == ALMA) && (i == 6);

    return (AadSequenceHdr){ .quarterNoteTime = (theme || ((file == MAY) && (i == 4))) ? 500000 : 250000, .numTracks = theme ? SPECTRAL_TRACKS : battle ? 2 : 1 };
}

static void write_track(int file, int i, int k)
{
    if ((file == ALSP) && (i == 4))
    {
        spectral_track(k);
    }
    else if ((file == ALMA) && (i == 6))
    {
        battle_track(k);
    }
    else
    {
        plain_track((file == MAY) ? 90 + i : 10 + i);
    }
}

static int build(void)
{
    forget_served();

    return uncut_boss_music(read_main, read_may, add_file, NULL, report, sizeof(report));
}

/* 1: the theme and nothing else, 0: the area's own music */
static int theme_plays(int file)
{
    AadSequenceSlot **slot = aadMem->sequenceSlots;
    int theme = slot[1]->sequenceNumberAssigned == shape[file].sequences;

    CHECK((slot[0]->status & 1) && (slot[1]->status & 1));
    CHECK(theme ? !((slot[2]->status | slot[3]->status) & 1) : (slot[2]->status & slot[3]->status & 1));

    return theme;
}

/* the first notes of the area's music, and of the bosses' piece */
static int find_first_notes(void)
{
    int i, n = 0;

    for (i = 0; i < playedCount; i++)
    {
        n += ((played[i].key >= 11) && (played[i].key <= 13) && (played[i].program == 9)) || (played[i].key == 70);
    }

    return n;
}

/* Raziel is in the boss's room, and the theme plays from now on */
static void start_theme(int file)
{
    start(file);
    aadMem->userVariables[BATTLE_ROOM] = 1;
    aadMem->userVariables[DUMAH_COUNT] = aadMem->userVariables[TUREL_COUNT] = 1;
    beats(1);
    CHECK(!theme_plays(file));

    while (!theme_plays(file))
    {
        CHECK(now < 9 * UPDATES);
        playedCount = 0;
        updates(1);
    }
}

/* The bosses' rooms as the music sees them: a variable gets a value, and what plays 9
 * beats later. */
static void test_rooms(void)
{
    enum { IN = BATTLE_ROOM, OVER = SOLVED };
    static const struct { const char *name; int file, mood, counter, before; struct { int variable, value, theme; } step[4]; int after; } room[] =
    {
        { "Turel, his scene, and then his fight", MLMA, 0, TUREL_COUNT, 0, { { IN, 1, 0 }, { OVER, 1, 1 }, { OVER, 1, 0 }, { MOOD, 4, 0 } }, 2 },
        { "Turel, he sees Raziel at the door", MLMA, 3, TUREL_COUNT, 0, { { IN, 1, 0 }, { OVER, 1, 1 }, { MOOD, 4, 1 }, { OVER, 1, 0 } }, 2 },
        { "Turel, his scene starts in combat", MLMA, 4, TUREL_COUNT, 0, { { IN, 1, 0 }, { OVER, 1, 1 }, { MOOD, 0, 1 }, { OVER, 1, 0 } }, 2 },
        { "Turel, a realm change in his scene", MLMA, 0, TUREL_COUNT, 1, { { IN, 1, 1 }, { IN, 0, 0 }, { IN, 1, 1 }, { OVER, 1, 0 } }, 2 },
        { "Turel, a load in his fight", MLMA, 0, TUREL_COUNT, 2, { { IN, 1, 0 }, { MOOD, 3, 0 }, { MOOD, 4, 0 }, { IN, 0, 0 } }, 2 },
        { "Turel, a save from after his death", MLMA, 0, TUREL_COUNT, 3, { { IN, 1, 0 }, { MOOD, 3, 0 }, { MOOD, 4, 0 }, { IN, 0, 0 } }, 3 },
        { "Turel, spectral, before his scene", MLSP, 0, TUREL_COUNT, 0, { { IN, 1, 0 }, { MOOD, 3, 0 }, { MOOD, 4, 0 }, { IN, 0, 0 } }, 0 },
        { "Turel, spectral, in his scene", MLSP, 3, TUREL_COUNT, 1, { { IN, 1, 1 }, { MOOD, 4, 1 }, { IN, 0, 0 }, { IN, 1, 1 } }, 1 },
        { "Turel, spectral, both flags", MLSP, 4, TUREL_COUNT, 0, { { IN, 1, 0 }, { OVER, 1, 1 }, { OVER, 1, 0 }, { IN, 0, 0 } }, 2 },
        { "a flag in another room of Turel's area", MLMA, 0, TUREL_COUNT, 0, { { MOOD, 3, 0 }, { MOOD, 4, 0 }, { MOOD, 0, 0 }, { IN, 1, 0 } }, 0 },
        { "Dumah, between the two flags of his scene", UCMA, 0, DUMAH_COUNT, 0, { { IN, 1, 0 }, { OVER, 1, 1 }, { OVER, 1, 0 }, { MOOD, 4, 0 } }, 2 },
        { "Dumah, a save from after his scene", UCMA, 0, DUMAH_COUNT, 2, { { IN, 1, 0 }, { MOOD, 4, 0 }, { IN, 0, 0 }, { IN, 1, 0 } }, 2 },
        { "a flag in another room of his area", UCMA, 0, DUMAH_COUNT, 0, { { OVER, 1, 0 }, { MOOD, 3, 0 }, { MOOD, 4, 0 }, { MOOD, 0, 0 } }, 1 },
        { "Dumah, spectral, from the door to the second flag", UCSP, 0, DUMAH_COUNT, 0, { { IN, 1, 1 }, { OVER, 1, 1 }, { OVER, 1, 0 }, { MOOD, 4, 0 } }, 2 },
        { "Dumah, spectral, in combat", UCSP, 4, DUMAH_COUNT, 0, { { IN, 1, 1 }, { IN, 0, 0 }, { IN, 1, 1 }, { OVER, 1, 1 } }, 1 },
        { "Dumah, a realm change in his scene", UCSP, 0, DUMAH_COUNT, 1, { { IN, 1, 1 }, { OVER, 1, 0 }, { IN, 0, 0 }, { IN, 1, 0 } }, 2 },
        { "Dumah, spectral, after his scene", UCSP, 0, DUMAH_COUNT, 2, { { IN, 1, 0 }, { MOOD, 4, 0 }, { IN, 0, 0 }, { IN, 1, 0 } }, 2 }
    };
    int i, k;

    new_files();
    scenario = "both bosses";
    CHECK(build() && (strcmp(report, "the themes of Turel and Dumah") == 0));

    for (i = 0; i < COUNT(room); i++)
    {
        int was = 0;

        scenario = room[i].name;
        start(room[i].file);
        aadMem->userVariables[MOOD] = room[i].mood;
        aadMem->userVariables[room[i].counter] = room[i].before;
        beats(9);
        CHECK(!theme_plays(room[i].file));

        for (k = 0; k < 4; k++)
        {
            aadMem->userVariables[LAST_MOOD] = aadMem->userVariables[BEATS] = aadMem->userVariables[BEATS + 1] = aadMem->userVariables[OLD_ROOM] = 7;
            playedCount = 0;
            aadMem->userVariables[room[i].step[k].variable] = room[i].step[k].value;
            beats(9);
            CHECK(theme_plays(room[i].file) == room[i].step[k].theme);

            if (was && room[i].step[k].theme)
            {
                CHECK(find_first_notes() == 0);      /* it does not start again */
            }
            else if (was)
            {
                /* the area's music sets its mix again, and counts its beats from the start. Dumah's is some beats further */
                CHECK((aadMem->userVariables[LAST_MOOD] == 255) && (aadMem->userVariables[OLD_ROOM] == 0));
                CHECK((places[room[i].file].slow != 0) || ((aadMem->userVariables[BEATS] == 0) && (aadMem->userVariables[BEATS + 1] == 0)));
            }

            CHECK(aadMem->userVariables[SOLVED] == 0);
            was = room[i].step[k].theme;
        }

        CHECK(aadMem->userVariables[room[i].counter] == room[i].after);
    }
}

/* The flag comes at any moment of the area's bars, and the theme starts at the next bar. On the disc Dumah's area looks for
 * it each 8 beats, and so it still does in its other rooms. */
static void test_flag_to_theme(void)
{
    enum { AREA_BEAT = UPDATES / 2, BAR = 4 * AREA_BEAT, MOMENTS = 32 };
    static const int file[] = { MLMA, UCMA };
    int i, k;

    for (i = 0; i < COUNT(file); i++)
    {
        for (k = 0; k < MOMENTS; k++)
        {
            long raised;

            scenario = (file[i] == UCMA) ? "Dumah's theme starts at the next bar" : "Turel's theme starts at the next bar";
            start(file[i]);
            aadMem->userVariables[BATTLE_ROOM] = 1;
            updates(8 * BAR + k * 2 * BAR / MOMENTS);
            CHECK(!theme_plays(file[i]));
            aadMem->userVariables[SOLVED] = 1;

            for (raised = now; !theme_plays(file[i]);)
            {
                updates(1);
                CHECK(now - raised <= BAR + 2);
            }

            CHECK(now % BAR <= 2);
            CHECK((aadMem->userVariables[DUMAH_COUNT] + aadMem->userVariables[TUREL_COUNT] == 1) && (aadMem->userVariables[SOLVED] == 0));
        }
    }

    /* port_music_after_skip (music_change.c) leaves the count of his theme, and the flag that ends it */
    for (k = 0; k < MOMENTS; k++)
    {
        scenario = "after a skipped scene Dumah's theme does not start";
        start(UCMA);
        aadMem->userVariables[BATTLE_ROOM] = 1;
        updates(8 * BAR + k * 2 * BAR / MOMENTS);
        aadMem->userVariables[DUMAH_COUNT] = aadMem->userVariables[SOLVED] = 1;

        for (i = 0; i < 3 * BAR; i++)
        {
            updates(1);
            CHECK(aadMem->sequenceSlots[1]->sequenceNumberAssigned != shape[UCMA].sequences);
        }

        CHECK((aadMem->userVariables[DUMAH_COUNT] == 2) && (aadMem->userVariables[SOLVED] == 0));
    }

    scenario = "without a flag Dumah's hall looks at the mood each 8 beats, as on the disc";
    start(UCMA);
    aadMem->userVariables[BATTLE_ROOM] = 1;
    updates(AREA_BEAT);
    k = aadMem->userVariables[LOOKS];
    updates(8 * BAR);
    CHECK(aadMem->userVariables[LOOKS] - k == 4);

    scenario = "a flag in another room of Dumah's area waits for 8 beats, as on the disc";
    start(UCMA);
    updates(8 * BAR + AREA_BEAT);
    aadMem->userVariables[SOLVED] = 1;
    updates(BAR);
    CHECK(aadMem->userVariables[DUMAH_COUNT] == 0);
    updates(BAR);
    CHECK((aadMem->userVariables[DUMAH_COUNT] == 1) && !theme_plays(UCMA));
}

/* the Stone Forge is in Dumah's area. A file has the music of both */
static void test_stone_forge(void)
{
    enum { FORGE_USED = 116 };
    int file;

    for (file = UCMA; file <= UCSP; file++)
    {
        const int forge = shape[file].sequences + 1;

        scenario = shape[file].name;
        start(file);
        aadMem->userVariables[FORGE_ROOM] = 1;
        beats(9);
        CHECK(aadMem->sequenceSlots[1]->sequenceNumberAssigned == forge);
        aadMem->userVariables[FORGE_ROOM] = 0;
        beats(9);
        CHECK(!theme_plays(file) && (aadMem->sequenceSlots[1]->sequenceNumberAssigned != forge));
        aadMem->userVariables[BATTLE_ROOM] = aadMem->userVariables[DUMAH_COUNT] = 1;
        beats(9);
        CHECK(theme_plays(file));
        aadMem->userVariables[BATTLE_ROOM] = 0;
        aadMem->userVariables[FORGE_ROOM] = 1;
        beats(18);
        CHECK((aadMem->sequenceSlots[1]->sequenceNumberAssigned == forge) && (aadMem->userVariables[DUMAH_COUNT] == 1) && (aadMem->userVariables[FORGE_USED] == 0));
    }
}

/* The Spirit Glyph's altar is in Turel's area. Its theme is the file's own, and comes back with the glyph */
static void test_altar(void)
{
    int file;

    for (file = MLMA; file <= MLSP; file++)
    {
        AadSequenceSlot **slot = aadMem->sequenceSlots;

        scenario = shape[file].name;
        start(file);
        aadMem->userVariables[GLYPH_ROOM] = 1;
        beats(9);
        CHECK((slot[1]->status & 1) && (slot[1]->sequenceNumberAssigned == 4) && !(slot[2]->status & 1));
        aadMem->userVariables[GLYPH_ROOM] = 0;
        beats(9);
        CHECK(!theme_plays(file));
        aadMem->userVariables[BATTLE_ROOM] = aadMem->userVariables[TUREL_COUNT] = 1;
        beats(9);
        CHECK(theme_plays(file));
        aadMem->userVariables[BATTLE_ROOM] = 0;
        aadMem->userVariables[GLYPH_ROOM] = aadMem->userVariables[HAS_SPIRIT] = 1;
        beats(18);
        CHECK(!(slot[1]->status & 1) && (slot[2]->status & 1) && (slot[2]->sequenceNumberAssigned == 5) && (aadMem->userVariables[TUREL_COUNT] == 1));
    }
}

static int compare_played(const void *a, const void *b)
{
    const Played *x = a, *y = b;

    return (x->update != y->update) ? x->update - y->update : (x->program != y->program) ? x->program - y->program : x->key - y->key;
}

/* 1 for a note of the drums and accents that the port adds */
static int is_added(const Played *p)
{
    return (p->program == 3) || (p->program == 4) || (p->program == 10) || ((p->program == 11) && (p->key != 1)) || ((p->program == 17) && (p->key == 62));
}

static int count_at(long from, int half, int program)
{
    int i, n = 0;

    for (i = 0; i < playedCount; i++)
    {
        n += (labs(played[i].update - from - half * UPDATES / 2) <= 2) && (played[i].program == program);
    }

    return n;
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

static void test_turel(void)
{
    /* in quarters of a beat. Velocity 0: any */
    static const struct { int at, program, key, velocity; } expected[] =
    {
        { 0, 1, 40, 96 }, { 3, 13, 60, 0 }, { 4, 13, 72, 0 }, { 8, 5, 51, 0 }, { 14, 17, 73, 0 }, { 16, 7, 48, 22 }, { 20, 7, 49, 0 }, { 24, 7, 42, 0 }, { 24, 7, 49, 0 },
        { 30, 17, 73, 0 }, { 46, 17, 73, 0 }, { 62, 17, 74, 0 }, { 64, 17, 72, 63 }, { 68, 12, 46, 0 }, { 84, 11, 1, 127 }, { 256, 2, 40, 0 }, { 336, 5, 49, 0 },
        { 512, 1, 40, 0 }, { 520, 5, 38, 0 }, { 752, 7, 50, 0 },
        /* and from beat 96 again */
        { 896, 1, 40, 0 }, { 904, 5, 38, 0 }, { 1136, 7, 50, 0 }
    };
    long begin;
    int i, n = 0;

    scenario = "the notes of Turel's theme";
    start_theme(MLMA);
    begin = now;
    beats(1);
    CHECK((is_held(40) == 1) && (is_held(51) == 0));
    beats(2);
    CHECK(is_held(40) == 0);        /* a note of two beats */
    beats(188);
    CHECK(is_held(50) == 1);
    updates(UPDATES + 2);
    CHECK(is_held(50) == 0);        /* at the loop's end */
    beats(95);
    qsort(played, playedCount, sizeof(played[0]), compare_played);

    for (i = 0; i < playedCount; i++)
    {
        if (played[i].file == MLMA && !is_added(&played[i]))
        {
            CHECK(n < COUNT(expected));
            CHECK((played[i].program == expected[n].program) && (played[i].key == expected[n].key));
            CHECK(labs(played[i].update - begin - expected[n].at * UPDATES / 4) <= 2);
            CHECK((expected[n].velocity == 0) || (played[i].velocity == expected[n].velocity));
            n++;
        }
    }

    CHECK(n == COUNT(expected));

    scenario = "its drums";
    CHECK((count_at(begin, 21, 4) == 1) && (count_at(begin, 20, 4) == 0) && (count_at(begin, 381, 4) == 1) && (count_at(begin, 383, 4) == 0));
    CHECK((count_at(begin, 3, 3) == 1) && (count_at(begin, 40, 10) == 2) && (count_at(begin, 232, 10) == 2));

    scenario = "the theme ends at a bar";
    start_theme(MLMA);
    begin = now;
    beats(5);
    aadMem->userVariables[SOLVED] = 1;

    while (theme_plays(MLMA))
    {
        CHECK(now - begin < 9 * UPDATES);
        updates(1);
    }

    CHECK(labs(now - begin - 8 * UPDATES) <= 2);
}

/* what plays with this key, up to four notes */
static int find_key(int key, Played *found)
{
    int i, n = 0;

    for (i = 0; i < playedCount; i++)
    {
        if ((played[i].key == key) && (n < 4))
        {
            found[n++] = played[i];
        }
    }

    return n;
}

static void test_spectral(void)
{
    /* the program's file, its tones (center note), and their sounds in ucsp */
    static const struct { const char *name; int key, file, tone[2], sound; } part[] =
    {
        { "the bass is of Turel's area", 40, MLSP, { 1, 2 }, 1 },
        { "the melody is of the Abbey", 52, ALSP, { 5, -1 }, 2 },
        { "the chords are of the Abbey", 60, ALSP, { 46, 47 }, 15 },
        { "a gong, without a sound that the area lacks", 70, ALSP, { 78, -1 }, 9 },
        { "the hits are the area's own", 78, UCSP, { 37, -1 }, 7 }
    };
    Played found[4];
    int i, k, n;

    scenario = "Turel's spectral theme";
    start_theme(MLSP);
    beats(5);
    n = find_key(60, found);
    CHECK((n > 0) && (found[0].program == 27) && (found[0].file == MLSP));

    start_theme(UCSP);
    beats(5);

    for (i = 0; i < COUNT(part); i++)
    {
        scenario = part[i].name;
        n = find_key(part[i].key, found);
        CHECK(n == ((part[i].tone[1] < 0) ? 1 : 2));

        for (k = 0; k < n; k++)
        {
            CHECK((found[k].file == part[i].file) && (found[k].bank == part[i].file) && (found[k].center == part[i].tone[k]));
            CHECK(found[k].wave == (unsigned long)part[i].sound * SOUND);
        }
    }

    scenario = "Dumah's theme has May's notes";
    start_theme(UCMA);
    beats(5);
    CHECK((find_key(94, found) > 0) && (found[0].program == 9) && (found[0].file == UCMA));
}

/* --- files that are not as expected --- */

static void test_refusals(void)
{
    char expected[120];
    int i, k;

    /* a file is missing, has one more word, or has one other bit */
    for (i = 0; i < 300; i++)
    {
        int file;

        new_files();
        file = spoil_file(i);
        scenario = shape[file].name;
        snprintf(expected, sizeof(expected), "no themes for Turel and Dumah: %s is missing or not as expected", shape[file].name);
        CHECK(!build() && (strcmp(report, expected) == 0));

        for (k = 0; k < FILES; k++)
        {
            CHECK(served[k].data == NULL);
        }
    }
}

int main(void)
{
    test_rooms();
    test_flag_to_theme();
    test_stone_forge();
    test_altar();
    test_turel();
    test_spectral();
    test_refusals();

    return 0;
}
