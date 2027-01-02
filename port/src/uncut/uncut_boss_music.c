/*
 * -uncut: Turel and Dumah have a theme of their own, as the other clan bosses have.
 *
 *  - Turel: in the scene that brings him into his arena. The disc has the piece two times with
 *    other instruments: the bosses' in the spectral realm (alsp) and Rahab's (alma). Here it gets
 *    the instruments of Turel's area.
 *  - Dumah: in his revival scene, from the moment that he wakes. The disc has his instruments,
 *    and May's disc has the notes.
 *  - Both in the spectral realm: the bosses' piece there.
 *
 * Their fights have the area's battle music (music_change.c). Each area's music file gets one
 * more sequence, and a part for its control track that starts and stops it. Its samples stay.
 * The files of Dumah's area get the Stone Forge's music too (uncut_forge_music.c), as the game
 * takes one file for a path.
 *
 * Called from uncut_files.c at start-up. SOUND_ProcessMusicLoad
 * (SOUND.c) loads the files, and AADSQCMD.c runs the control track.
 */
#include <stdio.h>
#include <stdlib.h>

#include "common.h"

#include "uncut_boss_music.h"
#include "uncut_forge_music.h"
#include "uncut_music.h"

#define QUARTER     (BEAT / 4)
#define LOOP_FROM   (96 * BEAT)         /* Turel's theme plays on from here */
#define LOOP_TO     (192 * BEAT)

enum { ALSP, ALMA, MLMA, MLSP, UCMA, UCSP, UNDRCTY1, FILES };

static const struct { const char *name; int sequence; } files[FILES] =
{
    { "alsp", 4 }, { "alma", 6 }, { "mlma", 0 }, { "mlsp", 0 }, { "ucma", 0 }, { "ucsp", 0 }, { "undrcty1", 4 }
};

typedef struct
{
    Piece piece[FILES];
    Notes notes[2];                     /* of ALSP and ALMA */
    Theme theme;                        /* Turel's */
    Out sequence, file[2];
} Work;

/* --- Turel's theme --- */

#define ALL     0xFFFFFFFFFFFFFFFFULL
#define LOW     0x91448A2991448A29ULL   /* the lower one of two notes that take turns */
#define UP_1    0x0000400040004000ULL
#define UP_2    0x4000000000000000ULL

/* Which notes of the disc's two pieces the theme has, and with which program of mlma.
 * The first row that has a note at a place wins. */
static const struct
{
    int piece, channel, only;       /* only: this note, or 0 */
    int from, to;                   /* quarters of a beat */
    int program, note, steps;       /* the new note. 0: the disc's, with these steps */
    int loudness, length;           /* of 1024. Ticks, or 0: the disc's */
    unsigned long long places;      /* a bit for each quarter of a beat, of 16 beats */
} parts[] =
{
    { ALSP, 3, 0, 0, 128, 1, 0, 0, 774, 0, ALL },
    { ALSP, 3, 0, 128, 256, 1, 0, 0, 795, 0, ALL },
    { ALSP, 3, 0, 256, 512, 2, 0, 0, 1058, 0, ALL },
    { ALSP, 3, 0, 512, 640, 1, 0, 0, 795, 0, ALL },
    { ALSP, 3, 0, 640, 768, 2, 0, 0, 1058, 0, ALL },
    { ALSP, 0, 0, 0, 768, 7, 0, -12, 374, 0, ALL },
    { ALMA, 8, 0, 0, 128, 7, 0, 12, 419, 0, ALL },
    { ALMA, 8, 0, 384, 512, 7, 0, 12, 419, 0, ALL },
    { ALSP, 5, 0, 0, 484, 5, 0, -1, 675, 0, ALL },
    { ALSP, 5, 0, 484, 768, 5, 0, -12, 675, 0, ALL },
    { ALSP, 2, 0, 0, 768, 24, 0, 0, 827, 0, ALL },
    { ALSP, 9, 72, 0, 768, 12, 46, 0, 692, 336, ALL },
    { ALSP, 9, 78, 0, 768, 17, 72, 0, 1027, 0, ~(UP_1 | UP_2) },
    { ALSP, 9, 78, 0, 768, 17, 73, 0, 1027, 0, UP_1 },
    { ALSP, 9, 78, 0, 768, 17, 74, 0, 1027, 0, UP_2 },
    { ALSP, 11, 66, 0, 768, 11, 1, 0, 1373, 0, ALL },
    { ALSP, 11, 62, 0, 82, 11, 1, 0, 1759, 0, ALL },
    { ALSP, 11, 62, 83, 466, 11, 1, 0, 1759, 0, ALL },
    { ALSP, 11, 62, 467, 768, 11, 1, 0, 1759, 0, ALL },
    { ALSP, 11, 35, 0, 256, 10, 35, 0, 733, 149, ALL },
    { ALSP, 11, 35, 384, 640, 10, 35, 0, 733, 149, ALL },
    { ALMA, 15, 0, 0, 768, 13, 60, 0, 1418, 0, LOW },
    { ALMA, 15, 0, 0, 768, 13, 72, 0, 1418, 0, ~LOW }
};

/* the drums and the accents that neither piece has */
static const struct { int program, note; long from, step, to, length; int velocity; } rhythms[] =
{
    { 4, 52, BEAT / 2, BEAT, 191 * BEAT, 418, 60 },
    { 3, 10, BEAT * 3 / 2, 2 * BEAT, 191 * BEAT, 542, 80 },
    { 11, 10, BEAT * 39 / 2, 4 * BEAT, 176 * BEAT, 192, 43 },
    { 11, 26, 17 * BEAT, 2 * BEAT, 176 * BEAT, 216, 53 },
    { 17, 62, BEAT / 2, 8 * BEAT, LOOP_TO, 192, 73 },
    { 10, 36, 20 * BEAT, LOOP_TO, LOOP_TO, 192, 68 },
    { 10, 26, 20 * BEAT, LOOP_TO, LOOP_TO, 288, 70 },
    { 10, 35, 116 * BEAT, LOOP_TO, LOOP_TO, 192, 68 },
    { 10, 26, 116 * BEAT, LOOP_TO, LOOP_TO, 288, 69 }
};

static void make_turel_theme(Work *w)
{
    static const unsigned char program[] = { 1, 2, 3, 4, 5, 7, 10, 11, 12, 13, 17, 24 };
    long at;
    int i, k;

    w->theme.loopFrom = LOOP_FROM;
    w->theme.loopTo = LOOP_TO;

    for (i = 0; i < COUNT(parts); i++)
    {
        const Notes *notes = &w->notes[parts[i].piece];

        for (k = 0; k < notes->count; k++)
        {
            const Note *n = &notes->note[k];
            int place = (n->at + QUARTER / 2) / QUARTER;

            if ((n->channel == parts[i].channel) && ((parts[i].only == 0) || (n->note == parts[i].only)) && (place >= parts[i].from) &&
                (place < parts[i].to) && ((parts[i].places >> (place % 64)) & 1))
            {
                add_note(&w->theme, place * QUARTER, (parts[i].length != 0) ? parts[i].length : n->length, parts[i].program,
                    (parts[i].note != 0) ? parts[i].note : n->note + parts[i].steps, ((n->loudness * parts[i].loudness + 0x10000) >> 17) - 1);
            }
        }
    }

    for (i = 0; i < COUNT(rhythms); i++)
    {
        for (at = rhythms[i].from; at < rhythms[i].to; at += rhythms[i].step)
        {
            add_note(&w->theme, at, rhythms[i].length, rhythms[i].program, rhythms[i].note, rhythms[i].velocity);
        }
    }

    write_theme(&w->sequence, &w->theme, &w->piece[ALSP], program, COUNT(program));
}

/* --- the spectral piece with the sounds of Dumah's area --- */

/* ucsp has five programs of the piece. The other four are silent there, or have a sound of
 * another pitch. They come from other areas, with the waves that ucsp has too, over
 * programs and tones that no sequence of ucsp uses. */
static void fit_spectral_piece(Work *w)
{
    static const struct { int file, program, tone, tones, newProgram, newTone, wave; } moved[] =
    {
        { MLSP, 1, 1, 2, 4, 5, 1 },
        { ALSP, 3, 5, 1, 3, 7, 2 },
        { ALSP, 27, 46, 2, 5, 8, 15 },
        { ALSP, 39, 78, 1, 39, 70, 9 }
    };
    AadProgramAtr *programs = (AadProgramAtr *)(w->piece[UCSP].file + sizeof(AadSoundBankHdr));
    AadToneAtr *tones = (AadToneAtr *)(w->piece[UCSP].file + w->piece[UCSP].is.tones);
    int i, k;

    for (i = 0; i < COUNT(moved); i++)
    {
        const Piece *from = &w->piece[moved[i].file];

        programs[moved[i].newProgram] = ((const AadProgramAtr *)(from->file + sizeof(AadSoundBankHdr)))[moved[i].program];
        programs[moved[i].newProgram].firstTone = moved[i].newTone;
        programs[moved[i].newProgram].numTones = moved[i].tones;

        for (k = 0; k < moved[i].tones; k++)
        {
            tones[moved[i].newTone + k] = ((const AadToneAtr *)(from->file + from->is.tones))[moved[i].tone + k];
            tones[moved[i].newTone + k].waveIndex = moved[i].wave;
        }

        set_program(&w->piece[ALSP], moved[i].program, moved[i].newProgram);
    }
}

int uncut_boss_music(UncutReadFile readMain, UncutReadFile readMay, UncutAddFile add, void *ctx,
                     char *report, size_t reportSize)
{
    static const MusicArea mlma = { { 5, 31, 26 }, 25, BATTLE_ROOM, IF_EQUAL, TUREL_COUNT, 1, 0, 1 };
    static const MusicArea mlsp = { { 5, 42, 37 }, 34, BATTLE_ROOM, IF_EQUAL, TUREL_COUNT, 1, 0, 1 };
    static const MusicArea ucma = { { 5 }, 19, BATTLE_ROOM, IF_EQUAL, 104, 1, .counts = 1, .beat = 6 };
    static const MusicArea ucsp = { { 5, 21 }, 19, BATTLE_ROOM, IF_LESS, 104, 2 };
    Work *w = calloc(1, sizeof(*w));
    int i, good;

    if (w == NULL)
    {
        snprintf(report, reportSize, "no memory");
        return 0;
    }

    for (i = 0; (i < FILES) && load_piece(&w->piece[i], files[i].name, files[i].sequence, (i == UNDRCTY1) ? readMay : readMain, ctx); i++)
    {
    }

    good = i == FILES;

    if (good)
    {
        const Piece *spectral = &w->piece[ALSP], *may = &w->piece[UNDRCTY1];
        Piece ma, sp;
        NewSequence turel, bosses = { spectral->sequence, spectral->length }, dumah = { may->sequence, may->length };

        read_notes(&w->notes[ALSP], spectral, LOOP_TO);
        read_notes(&w->notes[ALMA], &w->piece[ALMA], LOOP_TO);
        make_turel_theme(w);
        turel = (NewSequence){ w->sequence.data, w->sequence.size };
        ma = add_sequences(&w->file[0], &w->piece[MLMA], &mlma, &turel);
        sp = add_sequences(&w->file[1], &w->piece[MLSP], &mlsp, &bosses);
        serve_music(&ma, add, ctx);
        serve_music(&sp, add, ctx);
        ma = add_sequences(&w->file[0], &w->piece[UCMA], &ucma, &dumah);
        fit_spectral_piece(w);      /* it changes the piece, so mlsp comes first */
        sp = add_sequences(&w->file[1], &w->piece[UCSP], &ucsp, &bosses);
        uncut_area_forge_music(STONE_FORGE, &ma, &sp, readMain, NULL, add, ctx);
        snprintf(report, reportSize, "the themes of Turel and Dumah");
    }
    else
    {
        snprintf(report, reportSize, "no themes for Turel and Dumah: %s is missing or not as expected", files[i].name);
    }

    for (i = 0; i < FILES; i++)
    {
        free(w->piece[i].file);
    }

    free(w);

    return good;
}
