/* uncut_forge_music.c: the forges' piece goes from the Abbey's music files into those
 * that the forges' rooms name. The files here are the test's own, with invented notes. The game's
 * sequencer (AADLIB.c) plays the result. A beat of the piece is half a second, one of the
 * area's music a quarter. The Priestess' piece is in the City's files too (uncut_priestess_music.c), and the
 * Fire Glyph's in Kain's (uncut_fire_glyph_music.c). */
#include <math.h>

#include "uncut_forge_music.h"
#include "uncut_priestess_music.h"

/* a music has a file for each realm */
enum { ALMA, ALSP, UWMA, UWSP, CTMA, CTSP, KNMA, KNSP, PLMA, PLSP, WCMA, WCSP, UCMA, UCSP, FILES, MAY = -1 };

#include "../common/music_file.h"

enum { DUMAH_COUNT = 104, HAS_GLYPH = 110, HAS_WATER = 115, FORGE_USED };   /* variables of the music */
/* alma's sequences, alsp's 5, plma's 3, plsp's 4, uwma's 3 and 4, uwsp's 3 */
enum { PUZZLE = 4, USED = 5, SPECTRAL = 6, HER_MATERIAL, HER_SPECTRAL, GLYPH, GLYPH_TAKEN, GLYPH_SPECTRAL };
/* OTHER_PIECE: the Priestess' or the Fire Glyph's. That one has a second part */
enum { AREA_PLAYS, PUZZLE_PLAYS, USED_PLAYS, OTHER_PIECE, OTHER_SECOND };

static const MusicShape shape[FILES] =
{
    { "alma", 24824, 0x027AF3B6, 24, 54, 23, 7, 50 }, { "alsp", 21292, 0x512B956B, 56, 98, 26, 6, 42 },
    { "uwma", 16384, 0xC2B6898F, 19, 47, 26, 5, 39 }, { "uwsp", 15532, 0x6E430817, 54, 156, 40, 4, 40 },
    { "ctma", 22544, 0xC9977EE1, 18, 72, 23, 6, 56 }, { "ctsp", 24288, 0xCB073C84, 54, 86, 20, 6, 58 },
    { "knma", 26596, 0x6E554F61, 14, 38, 31, 4, 34 }, { "knsp", 24724, 0x710E9B6A, 49, 70, 21, 5, 35 },
    { "plma", 14804, 0x89E6BB09, 25, 61, 31, 4, 42 }, { "plsp", 19788, 0xDD91E0B3, 54, 156, 40, 5, 40 },
    { "wcma", 25828, 0xEAAC0AE9, 22, 69, 23, 5, 40 }, { "wcsp", 25968, 0xDD61550F, 54, 156, 40, 5, 37 },
    { "ucma", 33328, 0xE7A9887D, 24, 86, 30, 5, 33 }, { "ucsp", 31020, 0x1B17E557, 54, 89, 19, 4, 31 }
};

static const MusicPlaces places[FILES] =
{
    [CTMA] = { 45, 5, 51, 46, .entry = 42, .second = 43, .room = GLYPH_ROOM, .solved = HAS_WATER, .first = 4 },
    [CTSP] = { 45, 5, 51, 46, .entry = 41, .second = 42, .room = GLYPH_ROOM, .solved = HAS_WATER, .first = 4 }, [KNMA] = { 17, 5, 26, 21, 0, 33 }, [KNSP] = { 18, 5, 27, 22, 0, 33 }, [PLMA] = { 27, 5, 36, 31 }, [PLSP] = { 27, 5, 35, 30 },
    [WCMA] = { 24, 5, 35, 30 }, [WCSP] = { 24, 5, 32, 27 }, [UCMA] = { 19, 5, 0, 20, DUMAH_COUNT }, [UCSP] = { 19, 5, 0, 21 }
};

static MusicShape shape_of(int file) { return shape[file]; }
static MusicPlaces places_of(int file) { return places[file]; }

/* the Abbey's pieces: each note has a track of its own */
static const struct { int sequence; long at, length; int channel, key, velocity; } written[] =
{
    { PUZZLE, 0, BEAT, 0, 53, 100 },
    { PUZZLE, 4 * BEAT, BEAT, 0, 60, 100 },                 /* the melody starts at beat 8 */
    { PUZZLE, 8 * BEAT, BEAT, 0, 40, 100 },
    { PUZZLE, 9 * BEAT, BEAT, 0, 60, 100 },
    { PUZZLE, 10 * BEAT, BEAT, 2, 61, 100 },                /* not in this part */
    { PUZZLE, 11 * BEAT, BEAT, 15, 61, 100 },               /* in no part */
    { PUZZLE, 12 * BEAT, BEAT, 12, 41, 63 },
    { PUZZLE, 13 * BEAT + BEAT / 2, BEAT / 8, 9, 24, 100 },
    { PUZZLE, 16 * BEAT, 3 * BEAT, 9, 16, 100 },
    { PUZZLE, 20 * BEAT, BEAT, 10, 59, 100 },               /* only from beat 30 on */
    { PUZZLE, 38 * BEAT, 6 * BEAT, 10, 59, 100 },           /* longer than the part */
    { PUZZLE, 39 * BEAT + BEAT * 5 / 6, BEAT / 8, 9, 24, 100 },     /* the part starts again before it */
    { USED, 0, BEAT, 0, 41, 100 },
    { USED, 1 * BEAT, BEAT, 0, 65, 100 },
    { USED, 1 * BEAT + 2, BEAT, 2, 65, 100 },               /* the same place, two ticks late */
    { USED, 3 * BEAT, BEAT, 9, 24, 100 },
    { USED, 4 * BEAT, BEAT, 0, 39, 100 },
    { USED, 5 * BEAT, BEAT, 10, 65, 100 },
    { USED, 7 * BEAT, 3 * BEAT, 9, 16, 100 },
    { USED, 8 * BEAT, BEAT, 0, 44, 100 },
    { USED, 9 * BEAT, BEAT, 12, 41, 100 },
    { USED, 11 * BEAT, BEAT, 12, 29, 100 },
    { USED, 13 * BEAT, BEAT, 12, 51, 100 },
    { USED, 15 * BEAT, BEAT, 10, 57, 100 },
    { SPECTRAL, 0, BEAT, 0, 41, 100 },
    { SPECTRAL, 1 * BEAT, BEAT, 1, 51, 100 },
    { SPECTRAL, 2 * BEAT, BEAT, 4, 65, 100 },
    { SPECTRAL, 3 * BEAT, BEAT, 14, 41, 100 },
    { SPECTRAL, 4 * BEAT, BEAT, 8, 61, 100 },
    { SPECTRAL, 5 * BEAT, BEAT, 8, 64, 100 },
    { SPECTRAL, 6 * BEAT, BEAT, 15, 60, 100 },
    { SPECTRAL, 31 * BEAT / 4, BEAT, 0, 29, 100 },          /* the early chord that the loop starts with */
    { SPECTRAL, 9 * BEAT, BEAT, 4, 71, 100 },
    { HER_MATERIAL, 0, BEAT, 0, 38, 100 },
    { HER_MATERIAL, 2 * BEAT, BEAT, 3, 27, 100 },           /* two lines have it */
    { HER_MATERIAL, 3 * BEAT, BEAT, 9, 89, 100 },
    { HER_MATERIAL, 4 * BEAT, BEAT, 5, 60, 100 },           /* in no line */
    { HER_MATERIAL, 20 * BEAT, BEAT, 0, 39, 100 },
    { HER_MATERIAL, 170 * BEAT, 20 * BEAT, 4, 62, 100 },    /* longer than the piece */
    { HER_SPECTRAL, 1 * BEAT, BEAT, 14, 26, 100 },
    { HER_SPECTRAL, 5 * BEAT - BEAT / 4, BEAT, 10, 56, 100 },     /* before the beat */
    { HER_SPECTRAL, 6 * BEAT, BEAT, 6, 50, 100 },
    { HER_SPECTRAL, 7 * BEAT, BEAT, 14, 53, 100 },
    { HER_SPECTRAL, 176 * BEAT - 50, BEAT, 12, 64, 100 },   /* late, it would be after the end */
    { GLYPH, 0, BEAT, 0, 50, 100 },
    { GLYPH, 1 * BEAT, BEAT, 9, 60, 100 },                  /* in no line */
    { GLYPH, 2 * BEAT + 1, BEAT, 8, 85, 100 },
    { GLYPH, 3 * BEAT, BEAT, 10, 32, 100 },
    { GLYPH, 34 * BEAT, BEAT, 5, 48, 100 },
    { GLYPH, 40 * BEAT, BEAT, 11, 56, 100 },
    { GLYPH, 40 * BEAT + 2, BEAT, 11, 57, 100 },            /* the same hit, two ticks late */
    { GLYPH, 94 * BEAT, 6 * BEAT, 12, 40, 100 },            /* longer than the piece */
    { GLYPH_TAKEN, 0, BEAT, 5, 65, 100 },                   /* before its program */
    { GLYPH_TAKEN, 3 * BEAT / 2, BEAT, 5, 65, 100 },
    { GLYPH_TAKEN, 4 * BEAT, BEAT, 1, 50, 100 },
    { GLYPH_TAKEN, 46 * BEAT, 6 * BEAT, 7, 62, 100 },       /* longer than this part */
    { GLYPH_SPECTRAL, 0, BEAT, 0, 41, 100 },
    { GLYPH_SPECTRAL, 2 * BEAT, BEAT, 8, 85, 100 },
    { GLYPH_SPECTRAL, 4 * BEAT, BEAT, 10, 20, 100 },
    { GLYPH_SPECTRAL, 33 * BEAT, BEAT, 5, 50, 100 }
};

/* the programs of the spectral piece's channels */
static const unsigned char spectral_program[16] = { [0] = 34, [1] = 1, [2] = 33, [4] = 35, [8] = 31, [10] = 21, [14] = 29 };

static int count_written(int sequence)
{
    int i, n = 0;

    for (i = 0; i < COUNT(written); i++)
    {
        n += written[i].sequence == sequence;
    }

    return n;
}

/* the piece that a sequence of a file has, or 0 */
static int piece_of(int file, int sequence)
{
    return ((file == ALMA) && ((sequence == PUZZLE) || (sequence == USED))) ? sequence : ((file == ALSP) && (sequence == 5)) ? SPECTRAL :
        ((file == PLMA) && (sequence == 3)) ? HER_MATERIAL : ((file == PLSP) && (sequence == 4)) ? HER_SPECTRAL :
        ((file == UWMA) && (sequence >= 3)) ? GLYPH + sequence - 3 : ((file == UWSP) && (sequence == 3)) ? GLYPH_SPECTRAL : 0;
}

static AadSequenceHdr sequence_of(int file, int i)
{
    int piece = piece_of(file, i);

    return (AadSequenceHdr){ .quarterNoteTime = piece ? 500000 : 250000, .numTracks = piece ? count_written(piece) : 1 };
}

static void write_track(int file, int sequence, int number)
{
    int piece = piece_of(file, sequence), i = 0, c;

    if (piece == 0)
    {
        plain_track(10 + sequence);
        return;
    }

    while ((written[i].sequence != piece) || (number-- > 0))
    {
        i++;
    }

    c = written[i].channel;
    program(c, (piece == SPECTRAL) ? spectral_program[c] : 0);
    volume(c, 70);
    note(written[i].at, c, written[i].key, written[i].velocity);
    note(written[i].length, c, written[i].key, 0);
    end();
}

static int build(void)
{
    forget_served();

    return uncut_forge_music(read_main, add_file, NULL, report, sizeof(report));
}

/* What plays: a part of a piece and nothing else, or the area's own music. The other piece comes first in its files.
 * Most pieces have another volume than their area's music. */
static int now_plays(int file)
{
    AadSequenceSlot **slot = aadMem->sequenceSlots;
    const int added = slot[1]->sequenceNumberAssigned - shape[file].sequences, other = (file == KNMA) ? 2 : (file == CTMA) || (file == CTSP) || (file == KNSP);
    const int part = (added < 0) ? AREA_PLAYS : (added < other) ? OTHER_PIECE + added : added - other + PUZZLE_PLAYS;
    const int sameVolume = (part == AREA_PLAYS) || (((file == CTMA) || (file == KNMA) || (file == KNSP)) && (part < OTHER_PIECE));

    CHECK((slot[0]->status & 1) && (slot[1]->status & 1));
    CHECK((part != AREA_PLAYS) ? !((slot[2]->status | slot[3]->status) & 1) : (slot[2]->status & slot[3]->status & 1));
    CHECK((slot[1]->slotVolume == AREA_VOLUME) == sameVolume);

    return part;
}

/* A forge as the music sees it: a variable gets a value, and what plays 9 beats later */
static void test_rooms(void)
{
    enum { IN = FORGE_ROOM, A = AREA_PLAYS, P = PUZZLE_PLAYS, U = USED_PLAYS };
    static const struct { const char *name; int spectral, mood, before; struct { int variable, value, plays; } step[5]; int after; } room[] =
    {
        { "from the door until Raziel goes out of the used forge", 0, 0, 0, { { IN, 1, P }, { SOLVED, 1, U }, { MOOD, 3, U }, { IN, 0, A }, { IN, 1, U } }, 1 },
        { "an enemy sees Raziel at the door", 0, 3, 0, { { IN, 1, P }, { SOLVED, 1, U }, { IN, 0, A }, { IN, 1, U }, { MOOD, 0, U } }, 1 },
        { "in combat", 0, 4, 0, { { IN, 1, P }, { MOOD, 0, P }, { MOOD, 4, P }, { SOLVED, 1, U }, { IN, 0, A } }, 1 },
        { "Raziel goes out and in before he uses it", 0, 0, 0, { { IN, 1, P }, { IN, 0, A }, { IN, 1, P }, { IN, 0, A }, { MOOD, 4, A } }, 0 },
        { "a save from after the forge", 0, 0, 1, { { IN, 1, U }, { MOOD, 3, U }, { MOOD, 4, U }, { IN, 0, A }, { MOOD, 0, A } }, 1 },
        { "and with an enemy at the door", 0, 3, 1, { { IN, 1, U }, { IN, 0, A }, { MOOD, 4, A }, { IN, 1, U }, { IN, 0, A } }, 1 },
        { "from a room where the area's music waits at its fourth place", 0, 0, 0, { { PLACE, 1, A }, { IN, 1, P }, { SOLVED, 1, U }, { IN, 0, A }, { IN, 1, U } }, 1 },
        { "a boss's flag is not the forge's", 0, 0, 0, { { BATTLE_ROOM, 1, A }, { MOOD, 3, A }, { MOOD, 4, A }, { BATTLE_ROOM, 0, A }, { MOOD, 0, A } }, 0 },
        { "spectral, from the door on", 1, 0, 0, { { IN, 1, P }, { MOOD, 4, P }, { SOLVED, 1, P }, { IN, 0, A }, { IN, 1, P } }, 1 },
        { "spectral, an enemy sees Raziel at the door", 1, 3, 0, { { IN, 1, P }, { MOOD, 0, P }, { MOOD, 3, P }, { IN, 0, A }, { MOOD, 0, A } }, 0 },
        { "spectral, in combat", 1, 4, 0, { { IN, 1, P }, { MOOD, 0, P }, { IN, 0, A }, { MOOD, 4, A }, { IN, 1, P } }, 0 },
        { "spectral, from the fourth place", 1, 0, 0, { { PLACE, 1, A }, { IN, 1, P }, { IN, 0, A }, { IN, 1, P }, { SOLVED, 1, P } }, 1 },
        { "spectral, after the forge was used", 1, 0, 1, { { IN, 1, P }, { MOOD, 3, P }, { MOOD, 4, P }, { IN, 0, A }, { MOOD, 0, A } }, 1 }
    };
    static char name[100];
    int i, k, file;

    new_files();
    scenario = "the forges' music";
    CHECK(build() && (strcmp(report, "a piece for each forge") == 0));
    CHECK((served[ALMA].data == NULL) && (served[ALSP].data == NULL) && (served[UWMA].data == NULL) && (served[UWSP].data == NULL));

    for (file = CTMA; file < FILES; file++)
    {
        for (i = 0; i < COUNT(room); i++)
        {
            int was = AREA_PLAYS;

            if (room[i].spectral != (file - CTMA) % 2)
            {
                continue;
            }

            snprintf(name, sizeof(name), "%s: %s", shape[file].name, room[i].name);
            scenario = name;
            start(file);
            aadMem->userVariables[MOOD] = room[i].mood;
            aadMem->userVariables[FORGE_USED] = room[i].before;
            beats(9);
            CHECK(now_plays(file) == AREA_PLAYS);

            for (k = 0; k < COUNT(room[i].step); k++)
            {
                aadMem->userVariables[LAST_MOOD] = 7;
                aadMem->userVariables[room[i].step[k].variable] = room[i].step[k].value;
                playedCount = 0;
                beats(9);
                CHECK(now_plays(file) == room[i].step[k].plays);
                CHECK(aadMem->userVariables[SOLVED] == 0);

                if ((was != AREA_PLAYS) && (room[i].step[k].plays == AREA_PLAYS))
                {
                    CHECK(aadMem->userVariables[LAST_MOOD] == 255);     /* the area's music sets its mix again */
                }

                was = room[i].step[k].plays;
            }

            CHECK((aadMem->userVariables[FORGE_USED] == room[i].after) && (aadMem->userVariables[DUMAH_COUNT] == 0));
        }
    }
}

/* in quarters of a beat. Velocity 0: any */
typedef struct { double at; int program, key, velocity; } Expected;

/* the programs of the port's own strokes in the City's file */
static int is_stroke(const Played *p) { return (p->file == CTMA) && ((p->program == 12) || (p->program == 15)); }

static void check_notes(int file, long begin, const Expected *expected, int count)
{
    int i, k, n = 0;

    for (i = 0; i < playedCount; i++)
    {
        n += (played[i].update >= begin) && !is_stroke(&played[i]);
    }

    CHECK(n == count);

    for (i = 0; i < count; i++)
    {
        for (k = 0, n = 0; k < playedCount; k++)
        {
            n += (fabs(played[k].update - begin - expected[i].at * UPDATES / 4) <= 2) && (played[k].program == expected[i].program) && (played[k].key == expected[i].key) &&
                ((expected[i].velocity == 0) || (played[k].velocity == expected[i].velocity)) && (played[k].file == file);
        }

        CHECK(n == 1);
    }
}

static int count_strokes(long from, long to)
{
    int i, n = 0;

    for (i = 0; i < playedCount; i++)
    {
        n += is_stroke(&played[i]) && (played[i].update >= from) && (played[i].update < to);
    }

    return n;
}

/* the voices of a program that nothing has ended yet */
static int count_held(int program)
{
    int i, n = 0;

    for (i = 0; i < 24; i++)
    {
        n += ((aadMem->synthVoice[i].voiceID >> 4) == 1) && (aadMem->synthVoice[i].program == program);
    }

    return n;
}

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

static void test_notes(void)
{
    static const Expected puzzle[] =
    {
        { 0, 1, 53 }, { 0, 6, 53 }, { 31, 6, 40 }, { 36, 4, 60 }, { 48, 2, 41, 58 }, { 54, 10, 48 }, { 64, 10, 49 }, { 152, 4, 83 },
        /* and from beat 7.75 again */
        { 159, 6, 40 }, { 164, 4, 60 }, { 176, 2, 41, 58 }, { 182, 10, 48 }, { 192, 10, 49 }, { 280, 4, 83 }, { 287, 6, 40 }
    };
    static const Expected used[] =
    {
        { 0, 6, 41 }, { 4, 4, 65 }, { 12, 10, 56 }, { 15, 6, 39 }, { 20, 4, 77 }, { 28, 10, 56 }, { 31, 6, 44 }, { 36, 2, 41 }, { 44, 2, 65 }, { 52, 2, 51 }, { 60, 4, 69 },
        { 64, 6, 41 }, { 68, 4, 65 }
    };
    long begin;
    int i;

    scenario = "the piece until the forge is used";
    new_files();
    CHECK(build());
    start(CTMA);
    beats(1);
    aadMem->userVariables[FORGE_ROOM] = 1;
    begin = wait_for(CTMA, PUZZLE_PLAYS);
    beats(17);
    CHECK(count_held(10) == 1);
    beats(1);
    CHECK(count_held(10) == 0);     /* the drum of three beats has 1.7 */
    beats(21);
    CHECK(count_held(4) == 1);
    beats(1);
    CHECK(count_held(4) == 0);      /* at the loop's end */
    beats(32);
    check_notes(CTMA, begin, puzzle, COUNT(puzzle));

    scenario = "it has low strokes, also in the second turn";
    CHECK((count_strokes(begin, begin + 39 * UPDATES) > 0) && (count_strokes(begin + 40 * UPDATES, now) > 0));

    scenario = "the piece after the forge was used";
    aadMem->userVariables[SOLVED] = 1;
    begin = wait_for(CTMA, USED_PLAYS);
    beats(7);
    CHECK(count_held(6) == 1);      /* the low chord lasts until the next one */
    beats(11);
    check_notes(CTMA, begin, used, COUNT(used));

    for (i = 0; i < 16; i += 4)
    {
        CHECK(count_strokes(begin + i * UPDATES, begin + (i + 4) * UPDATES) == 1);     /* one in each bar */
    }
}

/* Raziel is in the forge: the notes of its first part */
static void check_part(const char *name, int file, const Expected *expected, int count, int length)
{
    long begin;

    scenario = name;
    start(file);
    beats(1);
    aadMem->userVariables[FORGE_ROOM] = 1;
    begin = wait_for(file, PUZZLE_PLAYS);
    beats(length);
    check_notes(file, begin, expected, count);
}

/* the other forges have lines of the spectral piece too */
static void test_areas(void)
{
    static const Expected fire[] =
    {
        { 0, 1, 41, 64 }, { 4, 1, 51 }, { 8, 8, 77 }, { 31, 1, 29 }, { 36, 8, 83 }, { 48, 5, 41, 66 }, { 54, 5, 30 }, { 64, 5, 31 }
    };
    static const Expected fire_spectral[] =
    {
        { 0, 19, 41, 66 }, { 4, 2, 51 }, { 8, 27, 65 }, { 12, 7, 53 }, { 16, 30, 61 }, { 20, 3, 59 }, { 24, 21, 84 }, { 31, 19, 29 }, { 36, 27, 71 }
    };
    static const Expected stone[] =
    {
        { 0, 16, 65, 48 }, { 4, 16, 75 }, { 8, 13, 65 }, { 31, 16, 53 }, { 36, 13, 71 }, { 48, 21, 41, 50 }, { 54, 10, 67 }, { 64, 10, 68 }
    };
    static const Expected stone_spectral[] =
    {
        { 0, 34, 41, 79 }, { 4, 34, 51, 98 }, { 8, 42, 65 }, { 12, 44, 41 }, { 16, 31, 61 }, { 20, 31, 64 }, { 24, 0, 60 }, { 31, 34, 29 }, { 36, 42, 71 }
    };
    /* the disc's sequence as it is */
    static const Expected sunlight[] =
    {
        { 0, 34, 41 }, { 4, 1, 51 }, { 8, 35, 65 }, { 12, 29, 41 }, { 16, 31, 61 }, { 20, 31, 64 }, { 24, 0, 60 }, { 31, 34, 29 }, { 36, 35, 71 }
    };
    /* the City has not all sounds of it, so single notes have other programs */
    static const Expected spirit[] =
    {
        { 0, 34, 41, 55 }, { 4, 1, 51 }, { 8, 27, 65 }, { 12, 9, 49 }, { 16, 9, 55, 36 }, { 20, 33, 56 }, { 24, 21, 84 }, { 31, 34, 29 }, { 36, 27, 71 },
        /* and from beat 7.75 again */
        { 159, 34, 29 }, { 164, 27, 71 }
    };

    scenario = "the notes of the other forges";
    new_files();
    CHECK(build());
    check_part("the Fire Forge", KNMA, fire, COUNT(fire), 19);
    check_part("the Fire Forge, spectral", KNSP, fire_spectral, COUNT(fire_spectral), 19);
    check_part("the Spirit Forge, spectral", CTSP, spirit, COUNT(spirit), 42);
    check_part("the Sunlight Forge, spectral", PLSP, sunlight, COUNT(sunlight), 19);
    check_part("the Stone Forge", UCMA, stone, COUNT(stone), 19);
    check_part("the Stone Forge, spectral", UCSP, stone_spectral, COUNT(stone_spectral), 19);
}

/* The Priestess' piece: the game sets the variable (music_change.c), and no enemy and no forge changes the music then */
static void test_priestess(void)
{
    static const struct { int variable, value, plays; } step[] =
    {
        { PRIESTESS_MUSIC, 1, OTHER_PIECE }, { MOOD, 3, OTHER_PIECE }, { MOOD, 4, OTHER_PIECE }, { PRIESTESS_MUSIC, 0, AREA_PLAYS }, { PRIESTESS_MUSIC, 1, OTHER_PIECE }, { MOOD, 0, OTHER_PIECE },
        { PRIESTESS_MUSIC, 0, AREA_PLAYS }, { FORGE_ROOM, 1, PUZZLE_PLAYS }
    };
    static const Expected material[] =
    {
        /* the start, with the port's own note, and what the spectral piece gives */
        { 0, 2, 50, 40 }, { 0, 1, 41, 78 }, { 32, 1, 41, 78 }, { 4, 2, 38 }, { 8, 10, 53 }, { 9, 14, 28 }, { 12, 10, 43 }, { 24, 16, 50 }, { 28, 2, 65 }, { 80, 2, 51 }, { 680, 17, 62 },
        /* and from beat 16 again */
        { 720, 2, 51 }
    };
    static const Expected spectral[] =
    {
        { 4, 51, 26 }, { 19, 26, 56 }, { 24, 9, 60 }, { 28, 1, 53 }, { 703.6, 24, 64 },
        /* it starts again at once */
        { 708, 51, 26 }, { 723, 26, 56 }, { 728, 9, 60 }, { 732, 1, 53 }
    };
    int file, i;

    new_files();
    scenario = "her piece plays until the fight starts";
    CHECK(build());

    for (file = CTMA; file <= CTSP; file++)
    {
        start(file);
        beats(9);

        for (i = 0; i < COUNT(step); i++)
        {
            playedCount = 0;
            aadMem->userVariables[step[i].variable] = step[i].value;
            beats(9);
            CHECK(now_plays(file) == step[i].plays);
        }
    }

    for (file = CTMA; file <= CTSP; file++)
    {
        long begin;

        scenario = (file == CTMA) ? "the notes of her piece" : "and spectral";
        start(file);
        beats(1);
        aadMem->userVariables[PRIESTESS_MUSIC] = 1;
        begin = wait_for(file, OTHER_PIECE);
        beats(175);
        CHECK((file == CTSP) || (count_held(17) == 1));
        beats(3);
        CHECK(count_held(17) == 0);         /* it ends with the piece */
        beats(6);
        check_notes(file, begin, (file == CTMA) ? material : spectral, (file == CTMA) ? COUNT(material) : COUNT(spectral));
        CHECK((file == CTSP) || (count_strokes(begin + 5 * UPDATES - 4, begin + 5 * UPDATES) == 1));       /* 99 ticks later than on the disc */
    }
}

/* The Water Glyph is in the City's area. Its theme is the files' own, and comes back with the glyph, beside the forge and her piece */
static void test_water_glyph(void)
{
    enum { THEME = 4, TAKEN };
    int file;

    new_files();
    CHECK(build());

    for (file = CTMA; file <= CTSP; file++)
    {
        AadSequenceSlot **slot = aadMem->sequenceSlots;

        scenario = shape[file].name;
        start(file);
        aadMem->userVariables[GLYPH_ROOM] = 1;
        beats(9);
        CHECK((slot[1]->status & 1) && (slot[1]->sequenceNumberAssigned == THEME) && !(slot[2]->status & 1));
        aadMem->userVariables[GLYPH_ROOM] = 0;
        beats(9);
        CHECK(now_plays(file) == AREA_PLAYS);
        aadMem->userVariables[FORGE_ROOM] = 1;
        beats(9);
        CHECK(now_plays(file) == PUZZLE_PLAYS);
        aadMem->userVariables[FORGE_ROOM] = 0;
        aadMem->userVariables[GLYPH_ROOM] = aadMem->userVariables[HAS_WATER] = 1;
        beats(18);
        CHECK(!(slot[1]->status & 1) && (slot[2]->status & 1) && (slot[2]->sequenceNumberAssigned == TAKEN));
        aadMem->userVariables[GLYPH_ROOM] = 0;
        beats(9);
        CHECK(now_plays(file) == AREA_PLAYS);
        aadMem->userVariables[PRIESTESS_MUSIC] = 1;
        beats(9);
        CHECK((now_plays(file) == OTHER_PIECE) && (aadMem->userVariables[FORGE_USED] == 0));
    }
}

/* The Fire Glyph's room: a variable gets a value, and what plays 9 beats later */
static void test_fire_glyph_room(void)
{
    enum { IN = GLYPH_ROOM, A = AREA_PLAYS, G = OTHER_PIECE, T = OTHER_SECOND };
    static const struct { const char *name; int file, mood, before; struct { int variable, value, plays; } step[6]; int after; } room[] =
    {
        { "from the door until Raziel goes out with the glyph", KNMA, 0, 0, { { IN, 1, G }, { SOLVED, 1, T }, { MOOD, 3, T }, { IN, 0, A }, { IN, 1, T }, { MOOD, 4, T } }, 1 },
        { "the script gives its flag two times", KNMA, 0, 0, { { IN, 1, G }, { SOLVED, 1, T }, { SOLVED, 1, T }, { IN, 0, A }, { IN, 1, T }, { IN, 0, A } }, 2 },
        { "Raziel goes out and in before he has it", KNMA, 0, 0, { { IN, 1, G }, { IN, 0, A }, { IN, 1, G }, { MOOD, 3, G }, { IN, 0, A }, { MOOD, 0, A } }, 0 },
        { "an enemy sees him at the door", KNMA, 3, 0, { { IN, 1, G }, { MOOD, 0, G }, { SOLVED, 1, T }, { IN, 0, A }, { MOOD, 3, A }, { IN, 1, T } }, 1 },
        { "in combat", KNMA, 4, 0, { { IN, 1, G }, { MOOD, 0, G }, { MOOD, 4, G }, { IN, 0, A }, { IN, 1, G }, { SOLVED, 1, T } }, 1 },
        { "a save with the glyph", KNMA, 0, 1, { { IN, 1, T }, { MOOD, 3, T }, { MOOD, 4, T }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, T } }, 1 },
        { "the Fire Forge comes after the glyph", KNMA, 0, 0, { { IN, 1, G }, { SOLVED, 1, T }, { IN, 0, A }, { FORGE_ROOM, 1, PUZZLE_PLAYS }, { SOLVED, 1, USED_PLAYS }, { FORGE_ROOM, 0, A } }, 1 },
        { "he comes from the Pillars", KNMA, 0, 0, { { PLACE, 1, A }, { IN, 1, G }, { SOLVED, 1, T }, { IN, 0, A }, { IN, 1, T }, { IN, 0, A } }, 1 },
        { "spectral, he comes from the Pillars", KNSP, 0, 0, { { PLACE, 1, A }, { IN, 1, G }, { IN, 0, A }, { IN, 1, G }, { SOLVED, 1, G }, { IN, 0, A } }, 1 },
        { "spectral, also when he has the glyph", KNSP, 0, 0, { { IN, 1, G }, { MOOD, 4, G }, { SOLVED, 1, G }, { IN, 0, A }, { IN, 1, G }, { IN, 0, A } }, 1 },
        { "spectral, an enemy sees him at the door", KNSP, 3, 0, { { IN, 1, G }, { MOOD, 0, G }, { IN, 0, A }, { MOOD, 3, A }, { IN, 1, G }, { IN, 0, A } }, 0 },
        { "spectral, in combat", KNSP, 4, 0, { { IN, 1, G }, { IN, 0, A }, { MOOD, 0, A }, { FORGE_ROOM, 1, PUZZLE_PLAYS }, { FORGE_ROOM, 0, A }, { IN, 1, G } }, 0 },
        { "spectral, a save with the glyph", KNSP, 0, 1, { { IN, 1, G }, { MOOD, 3, G }, { MOOD, 4, G }, { IN, 0, A }, { MOOD, 0, A }, { IN, 1, G } }, 1 }
    };
    int i, k;

    new_files();
    scenario = "the Fire Glyph's piece";
    CHECK(build());

    for (i = 0; i < COUNT(room); i++)
    {
        scenario = room[i].name;
        start(room[i].file);
        aadMem->userVariables[MOOD] = room[i].mood;
        aadMem->userVariables[HAS_GLYPH] = room[i].before;
        beats(9);
        CHECK(now_plays(room[i].file) == AREA_PLAYS);

        for (k = 0; k < COUNT(room[i].step); k++)
        {
            aadMem->userVariables[room[i].step[k].variable] = room[i].step[k].value;
            playedCount = 0;
            beats(9);
            CHECK((now_plays(room[i].file) == room[i].step[k].plays) && (aadMem->userVariables[SOLVED] == 0));
        }

        CHECK(aadMem->userVariables[HAS_GLYPH] == room[i].after);
    }
}

static void test_fire_glyph_notes(void)
{
    static const Expected puzzle[] =
    {
        { 0, 1, 50, 53 }, { 8, 9, 61, 51 }, { 12, 11, 42, 47 }, { 136, 2, 48, 46 }, { 160, 12, 63, 52 }, { 376, 6, 52, 96 },
        /* and from beat 32 again */
        { 392, 2, 48 }, { 416, 12, 63 }
    };
    static const Expected taken[] =
    {
        { 6, 2, 65, 46 }, { 16, 5, 50, 53 }, { 184, 3, 62, 60 },
        /* then the loop of the first part, two times */
        { 200, 2, 48 }, { 224, 12, 63 }, { 440, 6, 52 }, { 456, 2, 48 }, { 480, 12, 63 }
    };
    static const Expected spectral[] =
    {
        { 0, 2, 41, 59 }, { 8, 22, 37, 127 }, { 16, 7, 44, 83 }, { 132, 3, 62, 32 }, { 388, 3, 62 }
    };
    long begin;

    new_files();
    scenario = "the notes of the Fire Glyph's piece";
    CHECK(build());
    start(KNMA);
    beats(1);
    aadMem->userVariables[GLYPH_ROOM] = 1;
    begin = wait_for(KNMA, OTHER_PIECE);
    beats(95);
    CHECK(count_held(6) == 1);
    beats(2);
    CHECK(count_held(6) == 0);      /* it ends with the loop */
    beats(9);
    check_notes(KNMA, begin, puzzle, COUNT(puzzle));

    scenario = "and when Raziel has it";
    aadMem->userVariables[SOLVED] = 1;
    begin = wait_for(KNMA, OTHER_SECOND);
    beats(47);
    CHECK(count_held(3) == 1);
    beats(2);
    CHECK(count_held(3) == 0);
    beats(73);
    check_notes(KNMA, begin, taken, COUNT(taken));

    scenario = "and spectral";
    start(KNSP);
    beats(1);
    aadMem->userVariables[GLYPH_ROOM] = 1;
    begin = wait_for(KNSP, OTHER_PIECE);
    beats(100);
    check_notes(KNSP, begin, spectral, COUNT(spectral));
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

        if ((file == UWMA) || (file == UWSP))
        {
            /* the forges do not need it, and the glyph's room has Kain's calm music */
            snprintf(expected, sizeof(expected), "a piece for each forge, none for the Fire Glyph: %s is missing or not as expected", shape[file].name);
            CHECK(build() && (strcmp(report, expected) == 0));
            start(KNMA);
            aadMem->userVariables[GLYPH_ROOM] = 1;
            beats(9);
            CHECK(aadMem->sequenceSlots[1]->sequenceNumberAssigned < shape[KNMA].sequences);
            aadMem->userVariables[GLYPH_ROOM] = 0;
            aadMem->userVariables[FORGE_ROOM] = 1;
            beats(9);
            CHECK(aadMem->sequenceSlots[1]->sequenceNumberAssigned == shape[KNMA].sequences);
            continue;
        }

        snprintf(expected, sizeof(expected), "none for the forges: %s is missing or not as expected", shape[file].name);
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
    test_areas();
    test_priestess();
    test_water_glyph();
    test_fire_glyph_room();
    test_fire_glyph_notes();
    test_refusals();

    return 0;
}
