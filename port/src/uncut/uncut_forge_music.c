/*
 * -uncut: each forge has a music of its own, as the Abbey's forge has.
 *
 * The disc has the forges' slow piece only with the Abbey's sounds: alma's sequence 4 until
 * the forge is used, and 5 after that. Here it gets the sounds of each forge's own area, and
 * those of Kain's music in the Fire Forge. The piece plays from the door on. When Raziel uses
 * the forge, the second part plays until he goes out. In a forge that was used, the second part
 * plays from the door on, also after a load.
 *
 * In the spectral realm the forge has the Abbey's spectral version (alsp's sequence 5), with
 * sounds from the same music. That one has no second part, and plays in a used forge too.
 *
 * The Sunlight Forge has the whole piece. Retail's disc lost the end of it, and May's disc has it. When
 * Raziel uses the forge, the second part plays one time, and then the third part until he goes out. In
 * the spectral realm there are two parts for this too. A change of the realm starts those of the other realm.
 *
 * The Stone Forge is in Dumah's area, whose files have the bosses' themes too, and the Sunlight
 * Forge in the tomb's, whose files have the Sound Glyph's piece. So uncut_boss_music.c and
 * uncut_glyph_music.c get their music from here. uncut_forge_music makes these files too, for a
 * player without May's disc, and then the Sunlight Forge has no third part. With the disc, the game takes
 * the first ones, those of the other two.
 *
 * The Spirit Forge is in the Human Citadel's area, and the Undercity has the same music. So the
 * Priestess' piece (uncut_priestess_music.c) comes into those two files first. In the same way, the
 * Fire Glyph's (uncut_fire_glyph_music.c) comes into Kain's.
 *
 * Called from uncut_files.c at start-up.
 */
#include <stdio.h>
#include <stdlib.h>

#include "common.h"

#include "uncut_forge_music.h"
#include "uncut_music.h"
#include "uncut_fire_glyph_music.h"
#include "uncut_priestess_music.h"

/* The puzzle's part starts again a quarter of a beat before a bar, where a low chord starts */
#define PUZZLE_END  (40 * BEAT)
#define USED_END    (16 * BEAT)
#define EARLY       (BEAT / 4)
#define PLACE       (BEAT / 24)         /* the disc has some of two equal notes a tick or two late */

/* The Abbey's pieces. The first two are also the parts of a forge's music. Those from THIRD on are on May's disc. */
enum { PUZZLE, USED, SPECTRAL, THIRD, SPECTRAL_USED, SPECTRAL_THIRD, PIECES };

/* end: the beats that the port reads. at: where the piece's start is in the part, in beats */
static const struct { const char *name; int sequence, part, end, at; } pieces[PIECES] =
{
    { "alma", 4, PUZZLE, 40, 0 }, { "alma", 5, USED, 16, 0 }, { "alsp", 5, PUZZLE, 40, 0 },
    { "aluka1", 5, USED, 88, -40 }, { "alukasp1", 2, USED, 16, 0 }, { "alukasp1", 3, USED, 32, 16 }
};

/* The lines of the pieces. A name with USED_ or THIRD_ is in the part after the forge was used, and
 * one with SPECTRAL_ in a spectral piece. */
enum
{
    PULSE, ROLL, BOOM, START, START_HIGH, START_LOW, START_CHORD, MELODY, LOW, LOW_EARLY, HIGH, LAST_HIGH,
    SPECTRAL_CHORDS, SPECTRAL_PAD, SPECTRAL_HIGH, SPECTRAL_HIGH_1, SPECTRAL_HIGH_2, SPECTRAL_DRUM, SPECTRAL_LOW, SPECTRAL_VOICE,
    SPECTRAL_HIT_1, SPECTRAL_HIT_2, SPECTRAL_HIT_3, SPECTRAL_HIT_4, SPECTRAL_HIT_5, SPECTRAL_PULSE,
    USED_PULSE, USED_PULSE_HIGH, USED_BASS, USED_ROLL, USED_BOOM, USED_MELODY, USED_MELODY_EARLY, USED_MELODY_LOW, USED_FIRST, USED_UPPER, USED_HIGH,
    USED_HIGH_1, USED_HIGH_2, USED_CHORDS, USED_CHORDS_EARLY, USED_LOW, USED_CHORD_1, USED_CHORD_2, USED_CHORD_3, USED_CHORD_4,
    THIRD_PULSE, THIRD_KNOCK, THIRD_BUZZ, THIRD_FIRST, THIRD_CRASH, THIRD_BOOM, THIRD_ROLL, THIRD_MELODY, THIRD_FAST, THIRD_LOW,
    SPECTRAL_USED_CHORDS, SPECTRAL_USED_PAD, SPECTRAL_USED_VOICE, SPECTRAL_USED_HIGH, SPECTRAL_USED_DRUM, SPECTRAL_USED_LOW, SPECTRAL_USED_PULSE,
    SPECTRAL_THIRD_MELODY, SPECTRAL_THIRD_BUZZ, SPECTRAL_THIRD_HIGH, SPECTRAL_THIRD_BASS, SPECTRAL_THIRD_HITS, SPECTRAL_THIRD_DRUM, SPECTRAL_THIRD_LOW,
    SPECTRAL_THIRD_PULSE
};

static const struct
{
    int piece, channel, low, high;      /* the lowest and the highest note */
    int from, to;                       /* beats */
    int early;                          /* ticks */
} lines[] =
{
    [PULSE] = { PUZZLE, 12, 38, 46, 0, 40 },
    [ROLL] = { PUZZLE, 9, 24, 24, 0, 40 },
    [BOOM] = { PUZZLE, 9, 16, 16, 0, 40 },
    [START] = { PUZZLE, 2, 53, 66, 0, 1 },
    [START_HIGH] = { PUZZLE, 2, 65, 66, 0, 1 },
    [START_LOW] = { PUZZLE, 2, 53, 54, 0, 1 },
    [START_CHORD] = { PUZZLE, 0, 53, 53, 0, 1 },
    [MELODY] = { PUZZLE, 0, 54, 72, 8, 40 },
    [LOW] = { PUZZLE, 0, 34, 53, 0, 40 },
    [LOW_EARLY] = { PUZZLE, 0, 34, 53, 0, 40, EARLY },
    [HIGH] = { PUZZLE, 10, 53, 59, 0, 40 },
    [LAST_HIGH] = { PUZZLE, 10, 59, 59, 30, 40 },

    [SPECTRAL_CHORDS] = { SPECTRAL, 0, 20, 60, 0, 40 },
    [SPECTRAL_PAD] = { SPECTRAL, 1, 20, 90, 0, 40 },
    [SPECTRAL_HIGH] = { SPECTRAL, 4, 60, 80, 0, 40 },
    [SPECTRAL_HIGH_1] = { SPECTRAL, 4, 60, 68, 0, 40 },
    [SPECTRAL_HIGH_2] = { SPECTRAL, 4, 70, 72, 0, 40 },
    [SPECTRAL_DRUM] = { SPECTRAL, 10, 2, 3, 0, 40 },
    [SPECTRAL_LOW] = { SPECTRAL, 14, 41, 41, 0, 40 },
    [SPECTRAL_VOICE] = { SPECTRAL, 2, 53, 66, 0, 40 },
    [SPECTRAL_HIT_1] = { SPECTRAL, 8, 60, 60, 0, 40 },
    [SPECTRAL_HIT_2] = { SPECTRAL, 8, 61, 61, 0, 40 },
    [SPECTRAL_HIT_3] = { SPECTRAL, 8, 62, 62, 0, 40 },
    [SPECTRAL_HIT_4] = { SPECTRAL, 8, 63, 63, 0, 40 },
    [SPECTRAL_HIT_5] = { SPECTRAL, 8, 64, 64, 0, 40 },
    [SPECTRAL_PULSE] = { SPECTRAL, 15, 60, 60, 0, 40 },

    [USED_PULSE] = { USED, 12, 38, 46, 0, 16 },
    [USED_PULSE_HIGH] = { USED, 12, 47, 54, 0, 16 },
    [USED_BASS] = { USED, 12, 25, 34, 0, 16 },
    [USED_ROLL] = { USED, 9, 24, 24, 0, 16 },
    [USED_BOOM] = { USED, 9, 16, 16, 0, 16 },
    [USED_MELODY] = { USED, 0, 59, 72, 0, 16 },
    [USED_MELODY_EARLY] = { USED, 0, 59, 72, 0, 16, EARLY },
    [USED_MELODY_LOW] = { USED, 0, 54, 72, 0, 16 },
    [USED_FIRST] = { USED, 2, 60, 72, 0, 1 },       /* the disc sets the channel's volume after this note */
    [USED_UPPER] = { USED, 2, 60, 72, 0, 16 },
    [USED_HIGH] = { USED, 10, 56, 72, 0, 16 },
    [USED_HIGH_1] = { USED, 10, 60, 70, 0, 14 },
    [USED_HIGH_2] = { USED, 10, 57, 57, 14, 16 },
    [USED_CHORDS] = { USED, 0, 30, 58, 0, 16 },
    [USED_CHORDS_EARLY] = { USED, 0, 30, 58, 0, 16, EARLY },
    [USED_LOW] = { USED, 0, 30, 50, 0, 16, EARLY },
    [USED_CHORD_1] = { USED, 0, 39, 53, 0, 4, EARLY },
    [USED_CHORD_2] = { USED, 0, 39, 53, 4, 8, EARLY },
    [USED_CHORD_3] = { USED, 0, 39, 46, 8, 16, EARLY },
    [USED_CHORD_4] = { USED, 0, 51, 58, 8, 16, EARLY },

    [THIRD_PULSE] = { THIRD, 12, 38, 46, 56, 88 },
    [THIRD_KNOCK] = { THIRD, 12, 47, 54, 56, 88 },
    [THIRD_BUZZ] = { THIRD, 3, 38, 46, 56, 88 },
    [THIRD_FIRST] = { THIRD, 10, 56, 72, 56, 88 },
    [THIRD_CRASH] = { THIRD, 9, 18, 18, 56, 88 },
    [THIRD_BOOM] = { THIRD, 9, 16, 16, 56, 88 },
    [THIRD_ROLL] = { THIRD, 9, 24, 24, 56, 88 },
    [THIRD_MELODY] = { THIRD, 0, 59, 74, 56, 88 },
    [THIRD_FAST] = { THIRD, 5, 60, 70, 56, 88 },
    [THIRD_LOW] = { THIRD, 15, 60, 64, 56, 88 },

    [SPECTRAL_USED_CHORDS] = { SPECTRAL_USED, 0, 0, 127, 0, 16 },
    [SPECTRAL_USED_PAD] = { SPECTRAL_USED, 1, 0, 127, 0, 16 },
    [SPECTRAL_USED_VOICE] = { SPECTRAL_USED, 2, 0, 127, 0, 16 },
    [SPECTRAL_USED_HIGH] = { SPECTRAL_USED, 4, 0, 127, 0, 16 },
    [SPECTRAL_USED_DRUM] = { SPECTRAL_USED, 10, 0, 127, 0, 16 },
    [SPECTRAL_USED_LOW] = { SPECTRAL_USED, 14, 0, 127, 0, 16 },
    [SPECTRAL_USED_PULSE] = { SPECTRAL_USED, 15, 0, 127, 0, 16 },

    [SPECTRAL_THIRD_MELODY] = { SPECTRAL_THIRD, 0, 0, 127, 0, 32 },
    [SPECTRAL_THIRD_BUZZ] = { SPECTRAL_THIRD, 3, 0, 127, 0, 32 },
    [SPECTRAL_THIRD_HIGH] = { SPECTRAL_THIRD, 4, 0, 127, 0, 32 },
    [SPECTRAL_THIRD_BASS] = { SPECTRAL_THIRD, 5, 0, 127, 0, 32 },
    [SPECTRAL_THIRD_HITS] = { SPECTRAL_THIRD, 8, 0, 127, 0, 32 },
    [SPECTRAL_THIRD_DRUM] = { SPECTRAL_THIRD, 10, 0, 127, 0, 32 },
    [SPECTRAL_THIRD_LOW] = { SPECTRAL_THIRD, 14, 0, 127, 0, 32 },
    [SPECTRAL_THIRD_PULSE] = { SPECTRAL_THIRD, 15, 0, 127, 0, 32 }
};

/* A line of the piece gets a program of the area. steps: half tones up. loudness: of 1024, and
 * 0 ends a list. length: ticks, or 0 for the disc's. Some lines have the same note at a place.
 * Then the first voice of the list plays it. */
typedef struct { int line, program, steps, loudness, length; } Voice;

/* the port's own strokes, in ticks. Velocity 0 ends a list */
typedef struct { int part, program, note; long from, step, length; int velocity; } Stroke;

/* An area's music file, and three values of its MusicArea. volume: the piece is as loud as the
 * area's calm music, or 1 dB louder. */
typedef struct { const char *name; int waits[4], restart, volume; } ForgeArea;

typedef struct
{
    ForgeArea area[2];                  /* material and spectral */
    Voice voice[34], spectral[13];      /* spectral: empty for the disc's sequence as it is */
    Voice spectralUsed[16];             /* only with May's pieces */
    Stroke stroke[5];
} Forge;

static const Forge forges[FORGES] =
{
    [SPIRIT_FORGE] =
    {
        .area = { { "ctma", { 5, 51, 46 }, 45 }, { "ctsp", { 5, 51, 46 }, 45, 94 } },
        .voice =
        {
            { START_CHORD, 1, 0, 1611, 1440 }, { MELODY, 4, 0, 1424 }, { LOW_EARLY, 6, 0, 1424 }, { LAST_HIGH, 4, 24, 601 },
            { PULSE, 2, 0, 1709 }, { ROLL, 10, 24, 1057 }, { BOOM, 10, 33, 989, 816 },
            { USED_MELODY_LOW, 4, 0, 1424 }, { USED_UPPER, 4, 0, 861 }, { USED_HIGH_1, 4, 12, 448 }, { USED_HIGH_2, 4, 12, 601 },
            { USED_CHORD_1, 6, 0, 1424 }, { USED_CHORD_2, 6, 0, 1424, 1896 }, { USED_CHORD_3, 6, 0, 1057 }, { USED_CHORD_4, 6, 0, 1235 },
            { USED_PULSE, 2, 0, 1709 }, { USED_BASS, 2, 36, 1586 }, { USED_PULSE_HIGH, 2, 0, 1560 }, { USED_ROLL, 10, 32, 1083 }, { USED_BOOM, 10, 40, 1083, 288 }
        },
        .stroke =
        {
            { PUZZLE, 15, 23, 10 * BEAT, 16 * BEAT, 3 * BEAT, 80 }, { PUZZLE, 12, 24, 14 * BEAT, 8 * BEAT, 2 * BEAT, 55 },
            { USED, 12, 24, 2 * BEAT, 4 * BEAT, 2 * BEAT, 55 }
        },
        /* ctsp has not all sounds of alsp. The nearest ones are single notes of other programs */
        .spectral =
        {
            { SPECTRAL_CHORDS, 34, 0, 1024 }, { SPECTRAL_PAD, 1, 0, 1013 }, { SPECTRAL_DRUM, 21, 0, 1024 }, { SPECTRAL_LOW, 9, 8, 1070 }, { SPECTRAL_PULSE, 21, 24, 825 },
            { SPECTRAL_VOICE, 33, 0, 1024 }, { SPECTRAL_HIGH, 27, 0, 919 }, { SPECTRAL_HIT_1, 9, -10, 950 }, { SPECTRAL_HIT_2, 9, -6, 671 }, { SPECTRAL_HIT_3, 9, -8, 736 },
            { SPECTRAL_HIT_4, 18, -5, 1092 }, { SPECTRAL_HIT_5, 33, -8, 1048 }
        }
    },
    [FIRE_FORGE] =
    {
        .area = { { "knma", { 5, 26, 21, 33 }, 17 }, { "knsp", { 5, 27, 22, 33 }, 18 } },
        .voice =
        {
            { PULSE, 5, 0, 1928 }, { ROLL, 5, 6, 1157 }, { BOOM, 5, 15, 1024 }, { USED_PULSE, 5, 0, 1664 }, { USED_PULSE_HIGH, 5, 0, 1596 }, { USED_BASS, 5, 12, 1426 },
            { USED_ROLL, 5, 7, 1249 }, { USED_BOOM, 5, 15, 877 }, { SPECTRAL_CHORDS, 1, 0, 1195 }, { SPECTRAL_PAD, 1, 0, 1287 }, { START_HIGH, 3, 0, 1379 },
            { START_LOW, 3, 0, 1142 }, { SPECTRAL_HIGH, 8, 12, 1555 }, { USED_CHORDS_EARLY, 1, -12, 1052 }, { USED_MELODY_EARLY, 1, -12, 1576 }, { USED_FIRST, 3, 0, 1039 },
            { USED_UPPER, 3, 0, 1461 }, { USED_HIGH, 8, 12, 815 }
        },
        .spectral =
        {
            { SPECTRAL_CHORDS, 19, 0, 1223 }, { SPECTRAL_PAD, 2, 0, 953 }, { SPECTRAL_DRUM, 21, 0, 1486 }, { SPECTRAL_LOW, 7, 12, 1354 }, { SPECTRAL_PULSE, 21, 24, 564 },
            { SPECTRAL_VOICE, 3, 0, 901 }, { SPECTRAL_HIGH, 27, 0, 854 }, { SPECTRAL_HIT_1, 30, 0, 905 }, { SPECTRAL_HIT_2, 30, 0, 1060 }, { SPECTRAL_HIT_3, 30, 0, 854 },
            { SPECTRAL_HIT_4, 30, 0, 1080 }, { SPECTRAL_HIT_5, 3, -5, 819 }
        }
    },
    [SUNLIGHT_FORGE] =
    {
        .area = { { "plma", { 5, 36, 31 }, 27, 66 }, { "plsp", { 5, 35, 30 }, 27, 96 } },
        .voice =
        {
            { PULSE, 15, 29, 1619 }, { ROLL, 20, 77, 1083 }, { BOOM, 21, 18, 950 }, { SPECTRAL_CHORDS, 5, 0, 1440 }, { SPECTRAL_PAD, 1, 0, 1138 },
            { START_HIGH, 3, 0, 852 }, { START_LOW, 4, 0, 1642 }, { SPECTRAL_HIGH_1, 19, 0, 1480 }, { SPECTRAL_HIGH_2, 19, 27, 1687 }, { HIGH, 18, 0, 1298 },
            { USED_PULSE, 15, 29, 1846 }, { USED_PULSE_HIGH, 15, 29, 1846 }, { USED_BASS, 23, -12, 1619 }, { USED_ROLL, 20, 27, 1083 }, { USED_BOOM, 20, 34, 1083 },
            { USED_HIGH, 18, -12, 1480 }, { USED_CHORDS_EARLY, 5, -12, 1420 }, { USED_MELODY_EARLY, 5, -12, 2400 }, { USED_FIRST, 4, 0, 1167 }, { USED_UPPER, 4, 0, 1642 }, { USED_HIGH, 19, 12, 875 },
            { THIRD_PULSE, 23, -24, 1698 }, { THIRD_KNOCK, 15, 17, 1187 }, { THIRD_KNOCK, 20, 3, 1354 }, { THIRD_BUZZ, 8, 0, 887 }, { THIRD_FIRST, 19, 39, 1342 },
            { THIRD_FIRST, 18, 0, 1745 }, { THIRD_CRASH, 18, 39, 1069 }, { THIRD_BOOM, 21, 18, 829 }, { THIRD_ROLL, 20, 27, 1042 }, { THIRD_MELODY, 5, -12, 2120 },
            { THIRD_FAST, 1, 0, 1654 }, { THIRD_LOW, 21, 28, 1443 }
        },
        /* plsp has the sounds of May's file. The second part is 2 dB softer than there, as the area's calm music is softer */
        .spectralUsed =
        {
            { SPECTRAL_USED_CHORDS, 34, 0, 913 }, { SPECTRAL_USED_PAD, 1, 0, 913 }, { SPECTRAL_USED_VOICE, 33, 0, 913 }, { SPECTRAL_USED_HIGH, 35, 0, 913 },
            { SPECTRAL_USED_DRUM, 21, 0, 913 }, { SPECTRAL_USED_LOW, 29, 0, 913 }, { SPECTRAL_USED_PULSE, 0, 0, 913 },
            { SPECTRAL_THIRD_MELODY, 34, 0, 1024 }, { SPECTRAL_THIRD_BUZZ, 19, 0, 1024 }, { SPECTRAL_THIRD_HIGH, 35, 0, 1024 }, { SPECTRAL_THIRD_BASS, 28, 0, 1024 },
            { SPECTRAL_THIRD_HITS, 31, 0, 1024 }, { SPECTRAL_THIRD_DRUM, 21, 0, 1024 }, { SPECTRAL_THIRD_LOW, 29, 0, 1024 }, { SPECTRAL_THIRD_PULSE, 0, 0, 1024 }
        },
        .stroke =
        {
            { PUZZLE, 15, 94, 11 * BEAT, 8 * BEAT, BEAT, 83 }, { PUZZLE, 18, 46, 15 * BEAT, 16 * BEAT, 3 * BEAT, 83 },
            { USED, 15, 94, 3 * BEAT, 8 * BEAT, BEAT, 83 }
        }
    },
    [SOUND_FORGE] =
    {
        .area = { { "wcma", { 5, 35, 30 }, 24, 68 }, { "wcsp", { 5, 32, 27 }, 24, 89 } },
        .voice =
        {
            { PULSE, 17, 24, 840 }, { ROLL, 10, 36, 731 }, { BOOM, 10, 47, 1083 }, { MELODY, 2, 12, 1246 }, { LOW, 3, -12, 958 }, { LOW_EARLY, 4, 0, 646 },
            { START, 3, -12, 504 }, { HIGH, 18, 12, 998 },
            { USED_PULSE, 17, 24, 958 }, { USED_PULSE_HIGH, 17, 24, 1092 }, { USED_BASS, 17, 24, 958 }, { USED_ROLL, 10, 35, 1083 }, { USED_BOOM, 10, 43, 1083, 288 },
            { USED_CHORDS, 3, 0, 737 }, { USED_LOW, 4, 0, 567 }, { USED_MELODY, 2, 0, 840 }, { USED_UPPER, 3, -12, 575 }, { USED_HIGH, 2, 0, 674 }
        },
        .stroke =
        {
            { PUZZLE, 10, 62, 10 * BEAT, 4 * BEAT, BEAT, 57 }, { PUZZLE, 11, 54, 11 * BEAT, 4 * BEAT, BEAT, 43 },
            { USED, 10, 62, 2 * BEAT, 4 * BEAT, BEAT, 57 }, { USED, 11, 54, 3 * BEAT, 4 * BEAT, BEAT, 43 }
        }
    },
    [STONE_FORGE] =
    {
        .area = { { "ucma", { 5, 20 }, 19, 94 }, { "ucsp", { 5, 21 }, 19, 72 } },
        .voice =
        {
            { PULSE, 21, 0, 1466 }, { USED_PULSE, 21, 0, 1238 }, { USED_PULSE_HIGH, 4, 0, 1768 }, { USED_BASS, 4, 0, 1165 }, { ROLL, 10, 43, 833 }, { BOOM, 10, 52, 1083 },
            { USED_ROLL, 10, 44, 1197 }, { USED_BOOM, 10, 52, 912 }, { SPECTRAL_CHORDS, 16, 24, 891 }, { SPECTRAL_PAD, 16, 24, 1628 }, { USED_CHORDS_EARLY, 16, 12, 847 },
            { USED_MELODY_EARLY, 16, 12, 1375 }, { START_HIGH, 13, 0, 867 }, { START_LOW, 13, 0, 704 }, { USED_FIRST, 13, 0, 644 }, { USED_UPPER, 13, 0, 906 },
            { SPECTRAL_HIGH, 13, 0, 801 }, { USED_HIGH, 13, 0, 457 }
        },
        .spectral =
        {
            { SPECTRAL_CHORDS, 34, 0, 1469 }, { SPECTRAL_PAD, 34, 0, 1813 }, { SPECTRAL_DRUM, 21, 0, 1141 }, { SPECTRAL_LOW, 44, 0, 1195 }, { SPECTRAL_PULSE, 0, 0, 894 },
            { SPECTRAL_VOICE, 33, 0, 1176 }, { SPECTRAL_HIGH, 42, 0, 1074 }, { SPECTRAL_HIT_1, 31, 0, 1021 }, { SPECTRAL_HIT_2, 31, 0, 1018 },
            { SPECTRAL_HIT_3, 31, 0, 1022 }, { SPECTRAL_HIT_4, 31, 0, 1015 }, { SPECTRAL_HIT_5, 31, 0, 1023 }
        }
    }
};

typedef struct
{
    Piece piece[PIECES], area[FORGES][2];
    Notes notes[PIECES];
    int third;                  /* 1: with May's pieces */
    Theme theme;
    Out sequence[2], file;      /* sequence: PUZZLE and USED */
    Out other[2];               /* an area's files with another piece first */
} Work;

/* 0 for a file that is missing or not as expected, with its name in `wrong`. Without readMay, May's pieces have no notes. */
static int load_abbey(Work *w, UncutReadFile read, UncutReadFile readMay, void *ctx, const char **wrong)
{
    int i;

    w->third = readMay != NULL;

    for (i = 0; i < (w->third ? PIECES : THIRD); i++)
    {
        if (!load_piece(&w->piece[i], pieces[i].name, pieces[i].sequence, (i < THIRD) ? read : readMay, ctx))
        {
            *wrong = pieces[i].name;
            return 0;
        }

        read_notes(&w->notes[i], &w->piece[i], pieces[i].end * BEAT);
    }

    return 1;
}

static void free_work(Work *w)
{
    int i;

    for (i = 0; i < PIECES; i++)
    {
        free(w->piece[i].file);
    }

    for (i = 0; i < FORGES * 2; i++)
    {
        free(w->area[i / 2][i % 2].file);
    }

    free(w);
}

/* the programs of all voices that have notes, and of the strokes, in order: how many */
static int list_programs(const Work *w, unsigned char *program, const Voice *voice, const Stroke *stroke)
{
    unsigned char used[128] = { 0 };
    int i, n = 0;

    for (; voice->loudness != 0; voice++)
    {
        used[voice->program] |= w->notes[lines[voice->line].piece].count != 0;
    }

    for (; stroke->velocity != 0; stroke++)
    {
        used[stroke->program] = 1;
    }

    for (i = 0; i < COUNT(used); i++)
    {
        if (used[i])
        {
            program[n++] = (unsigned char)i;
        }
    }

    return n;
}

/* The sequence of a part, with the same loop in both realms: the puzzle's from beat 8 on, and the whole second part.
 * With May's pieces, the second part plays one time, and the third one is the loop. */
static NewSequence make_part(Work *w, int part, const Voice *voice, const Stroke *stroke)
{
    unsigned char program[128];
    const long end = (part == PUZZLE) ? PUZZLE_END - EARLY : USED_END;      /* of the strokes too */
    const int third = (part == USED) && w->third;
    int programs = list_programs(w, program, voice, stroke), k;
    long at;

    w->theme.events = 0;
    w->theme.loopFrom = (part == PUZZLE) ? 8 * BEAT - EARLY : third ? USED_END : 0;
    w->theme.loopTo = third ? USED_END + 32 * BEAT : end;

    for (; voice->loudness != 0; voice++)
    {
        const int piece = lines[voice->line].piece, early = lines[voice->line].early;

        for (k = 0; (pieces[piece].part == part) && (k < w->notes[piece].count); k++)
        {
            const Note *n = &w->notes[piece].note[k];

            at = (n->at + PLACE / 2) / PLACE * PLACE;

            if ((n->channel == lines[voice->line].channel) && (n->note >= lines[voice->line].low) && (n->note <= lines[voice->line].high) &&
                (at >= lines[voice->line].from * BEAT) && (at < lines[voice->line].to * BEAT))
            {
                at += pieces[piece].at * BEAT;
                add_note(&w->theme, (at > early) ? at - early : at, (voice->length != 0) ? voice->length : n->length,
                    voice->program, n->note + voice->steps, ((n->loudness * voice->loudness + 0x10000) >> 17) - 1);
            }
        }
    }

    for (; stroke->velocity != 0; stroke++)
    {
        for (at = stroke->from; (stroke->part == part) && (at < end); at += stroke->step)
        {
            add_note(&w->theme, at, stroke->length, stroke->program, stroke->note, stroke->velocity);
        }
    }

    write_theme(&w->sequence[part], &w->theme, &w->piece[part], program, programs);

    return (NewSequence){ w->sequence[part].data, w->sequence[part].size };
}

/* gives `add` a file of the forge's area. The piece is its control track */
static void add_area(Work *w, const ForgeArea *of, const Piece *control, const NewSequence *music, int parts, UncutAddFile add, void *ctx)
{
    const MusicArea area =
    {
        { of->waits[0], of->waits[1], of->waits[2], of->waits[3] }, of->restart, FORGE_ROOM, IF_LESS, FORGE_SOLVED, ALWAYS, .solved = parts > 1, .volume = of->volume
    };
    const Piece made = add_sequences(&w->file, control, &area, music);

    serve_music(&made, add, ctx);
}

/* the same for the two files */
static void add_forge(Work *w, const Forge *forge, const Piece *material, const Piece *spectral, UncutAddFile add, void *ctx)
{
    static const Stroke none;
    NewSequence music[2];
    int i;

    for (i = PUZZLE; i <= USED; i++)
    {
        music[i] = make_part(w, i, forge->voice, forge->stroke);
    }

    add_area(w, &forge->area[0], material, music, 2, add, ctx);

    music[0] = (forge->spectral[0].loudness != 0) ? make_part(w, PUZZLE, forge->spectral, &none) :
        (NewSequence){ w->piece[SPECTRAL].sequence, w->piece[SPECTRAL].length };

    if (w->third)
    {
        music[1] = make_part(w, USED, forge->spectralUsed, &none);
    }

    add_area(w, &forge->area[1], spectral, music, w->third ? 2 : 1, add, ctx);
}

const char *uncut_area_forge_music(int forge, const Piece *material, const Piece *spectral, UncutReadFile read, UncutReadFile readMay, UncutAddFile add, void *ctx)
{
    Work *w = calloc(1, sizeof(*w));
    const char *wrong = NULL;

    if (w == NULL)
    {
        return pieces[PUZZLE].name;
    }

    if (load_abbey(w, read, readMay, ctx, &wrong))
    {
        add_forge(w, &forges[forge], material, spectral, add, ctx);
    }

    free_work(w);

    return wrong;
}

int uncut_forge_music(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    Work *w = calloc(1, sizeof(*w));
    const char *wrong = NULL, *noGlyph = NULL;
    int i, n;

    if (w == NULL)
    {
        snprintf(report, reportSize, "no memory");
        return 0;
    }

    load_abbey(w, read, NULL, ctx, &wrong);

    for (i = 0; (i < FORGES * 2) && (wrong == NULL); i++)
    {
        const char *name = forges[i / 2].area[i % 2].name;

        wrong = load_piece(&w->area[i / 2][i % 2], name, 0, read, ctx) ? NULL : name;
    }

    for (i = 0; (i < FORGES) && (wrong == NULL); i++)
    {
        Piece control[2] = { w->area[i][0], w->area[i][1] };

        if (i == SPIRIT_FORGE)
        {
            uncut_priestess_music(control, w->other, read, ctx);
        }
        else if (i == FIRE_FORGE)
        {
            noGlyph = uncut_fire_glyph_music(control, w->other, read, ctx);
        }

        add_forge(w, &forges[i], &control[0], &control[1], add, ctx);
    }

    n = snprintf(report, reportSize, (wrong == NULL) ? "a piece for each forge" : "none for the forges: %s is missing or not as expected", wrong);

    if (noGlyph != NULL)
    {
        snprintf(report + n, reportSize - n, ", none for the Fire Glyph: %s is missing or not as expected", noGlyph);
    }

    free_work(w);

    return wrong == NULL;
}
