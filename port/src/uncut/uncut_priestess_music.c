/*
 * -uncut: the Priestess has a piece of her own, in the scenes before her fight.
 *
 * It is the composition of the first Kain fight. The disc has it for the Pillars: plma's sequence 3, and plsp's 4 for
 * the spectral realm. Here it gets the sounds of the Human Citadel, whose music the Undercity has. It plays from the
 * shutting gate of undrct17 until Raziel can move in her first wave. Then the area's own battle music plays until she
 * is dead (music_change.c).
 *
 * The files of the area get the Spirit Forge's music too. The game takes one file for a path, so uncut_forge_music.c
 * calls this one first, and serves them.
 *
 * Called from uncut_forge_music.c at start-up.
 */
#include <stdlib.h>
#include <string.h>

#include "common.h"

#include "uncut_music.h"
#include "uncut_priestess_music.h"

#define LOOP_FROM   (16 * BEAT)         /* a quiet start is before it */
#define LOOP_TO     (176 * BEAT)
#define PLACE       (BEAT / 24)
#define LATE        99                  /* ticks. Some lines of the spectral piece are so much before the beat */

enum { MATERIAL, SPECTRAL, PIECES };

/* A line of a piece gets a program of the area. note: the new note, or 0 for the disc's with these steps. loudness:
 * of 1024, and 0 ends a list. The first line that has a note at a place wins. */
typedef struct { int piece, channel, low, high, late, program, note, steps, loudness; } Line;

static const Line material[] =
{
    { MATERIAL, 0, 36, 39, 0, 2, 0, 12, 746 },
    { SPECTRAL, 14, 24, 27, 0, 2, 0, 12, 868 },
    { SPECTRAL, 14, 36, 53, 0, 2, 0, 12, 699 },
    { SPECTRAL, 7, 48, 51, 0, 1, 0, 0, 1170 },
    { SPECTRAL, 7, 60, 63, 0, 17, 0, 0, 761 },
    { MATERIAL, 2, 60, 69, 0, 6, 0, 0, 1007 },
    { MATERIAL, 4, 0, 127, 0, 17, 0, 0, 1090 },
    { MATERIAL, 1, 36, 39, 0, 4, 0, 12, 885 },
    { MATERIAL, 1, 48, 51, 0, 4, 0, 12, 577 },
    { MATERIAL, 2, 36, 51, 0, 4, 0, 12, 560 },
    { MATERIAL, 9, 89, 89, 0, 10, 0, -46, 1480 },
    { MATERIAL, 9, 91, 103, 0, 10, 0, -46, 867 },
    { MATERIAL, 3, 27, 27, 0, 10, 0, 26, 1172 },
    { MATERIAL, 15, 0, 127, 0, 11, 0, 31, 1172 },
    { MATERIAL, 3, 27, 27, BEAT / 4, 14, 0, 1, 699 },
    { SPECTRAL, 7, 31, 31, 0, 15, 0, 0, 812 },
    { SPECTRAL, 10, 52, 52, LATE, 11, 50, 0, 746 },
    { SPECTRAL, 10, 58, 58, LATE, 11, 50, 0, 746 },
    { SPECTRAL, 10, 66, 67, LATE, 11, 50, 0, 746 },
    { SPECTRAL, 10, 56, 56, LATE, 12, 36, 0, 1197 },
    { SPECTRAL, 12, 0, 127, LATE, 14, 0, -6, 1170 },
    { SPECTRAL, 6, 62, 62, 0, 16, 0, 0, 945 },
    { SPECTRAL, 6, 50, 50, 0, 16, 0, 0, 812 },
    { 0 }
};

/* the disc's spectral piece as it is. Two of its programs have other numbers in this area, and one is missing: a sound that is alike */
static const Line spectral[] =
{
    { SPECTRAL, 0, 0, 127, 0, 1, 0, 0, 1024 },
    { SPECTRAL, 1, 0, 51, 0, 51, 0, 0, 1024 },
    { SPECTRAL, 14, 0, 51, 0, 51, 0, 0, 1024 },
    { SPECTRAL, 14, 53, 53, 0, 1, 0, 0, 1024 },
    { SPECTRAL, 2, 0, 127, 0, 3, 0, 0, 1024 },
    { SPECTRAL, 4, 0, 127, 0, 27, 0, 0, 1024 },
    { SPECTRAL, 6, 50, 50, 0, 9, 60, 0, 1020 },
    { SPECTRAL, 6, 60, 62, 0, 9, 0, -2, 1020 },
    { SPECTRAL, 7, 0, 127, 0, 33, 0, 0, 1024 },
    { SPECTRAL, 8, 0, 127, 0, 23, 0, 0, 1024 },
    { SPECTRAL, 9, 0, 127, 0, 21, 0, 0, 1024 },
    { SPECTRAL, 10, 0, 127, 0, 26, 0, 0, 1024 },
    { SPECTRAL, 11, 0, 127, 0, 22, 0, 0, 1024 },
    { SPECTRAL, 12, 0, 127, 0, 24, 0, 0, 1024 },
    { 0 }
};

typedef struct
{
    Piece piece[PIECES];
    Notes notes[PIECES];
    Theme theme;
    Out sequence;
} Work;

/* a line of the port's own: the deep note of the quiet start, which is another one on the disc */
static void add_start(Theme *t)
{
    enum { PAD = 1, DEEP = 41, SOFT = 78 };

    add_note(t, 0, 8 * BEAT, PAD, DEEP, SOFT);
    add_note(t, 8 * BEAT, 8 * BEAT, PAD, DEEP, SOFT);
}

static void add_line(Theme *t, const Line *line, const Notes *notes)
{
    int k;

    for (k = 0; k < notes->count; k++)
    {
        const Note *n = &notes->note[k];

        if ((n->channel == line->channel) && (n->note >= line->low) && (n->note <= line->high) && (n->at + line->late < LOOP_TO))
        {
            add_note(t, (n->at + line->late + PLACE / 2) / PLACE * PLACE, n->length, line->program,
                (line->note != 0) ? line->note : n->note + line->steps, ((n->loudness * line->loudness + 0x10000) >> 17) - 1);
        }
    }
}

/* the area's file with the piece. Its control track is `control` */
static Piece add_piece(Work *w, const Line *line, int loopFrom, const Piece *control, int volume, Out *o)
{
    /* where the area's control track waits, and where it starts again, in both files */
    const MusicArea area = { { 5, 51, 46 }, 45, PRIESTESS_MUSIC, IF_EQUAL, PRIESTESS_MUSIC, 1, .volume = volume };
    const Line *l;
    unsigned char program[16];
    int programs = 0;
    NewSequence music;

    w->theme.events = 0;
    w->theme.loopFrom = loopFrom;
    w->theme.loopTo = LOOP_TO;

    for (l = line; l->loudness != 0; l++)
    {
        if (memchr(program, l->program, programs) == NULL)
        {
            program[programs++] = (unsigned char)l->program;
        }

        add_line(&w->theme, l, &w->notes[l->piece]);
    }

    if (line == material)
    {
        add_start(&w->theme);
    }

    write_theme(&w->sequence, &w->theme, &w->piece[SPECTRAL], program, programs);
    music = (NewSequence){ w->sequence.data, w->sequence.size };

    return add_sequences(o, control, &area, &music);
}

void uncut_priestess_music(Piece control[2], Out file[2], UncutReadFile read, void *ctx)
{
    Work *w = calloc(1, sizeof(*w));

    if ((w != NULL) && load_piece(&w->piece[MATERIAL], "plma", 3, read, ctx) && load_piece(&w->piece[SPECTRAL], "plsp", 4, read, ctx))
    {
        read_notes(&w->notes[MATERIAL], &w->piece[MATERIAL], LOOP_TO);
        read_notes(&w->notes[SPECTRAL], &w->piece[SPECTRAL], LOOP_TO);
        control[0] = add_piece(w, material, LOOP_FROM, &control[0], 100, &file[0]);
        control[1] = add_piece(w, spectral, 0, &control[1], 120, &file[1]);
    }

    if (w != NULL)
    {
        free(w->piece[MATERIAL].file);
        free(w->piece[SPECTRAL].file);
        free(w);
    }
}
