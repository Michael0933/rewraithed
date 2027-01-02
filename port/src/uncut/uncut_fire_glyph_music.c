/*
 * -uncut: the Fire Glyph's room, fire4, has its piece with the sounds of Kain's music, which plays on the way to it.
 *
 * The disc has the piece with the Underworld's sounds: uwma's sequence 3 until Raziel has the glyph, and 4 after that.
 * As on the disc, the second part plays one time, and then the first part's loop until he goes out. On each return with
 * the glyph, and after a load, it plays in the same way. In the spectral realm the piece is uwsp's sequence 3. That one
 * has no second part, and plays with the glyph too.
 *
 * Kain's files get the Fire Forge's music too. The game takes one file for a path, so uncut_forge_music.c calls this
 * one first, and serves them.
 *
 * Called from uncut_forge_music.c at start-up. The room's music and flags are in uncut_fire_forge.c.
 */
#include <stdlib.h>

#include "common.h"

#include "uncut_music.h"
#include "uncut_fire_glyph_music.h"

#define LOOP_FROM       (32 * BEAT)
#define LOOP_TO         (96 * BEAT)
#define SOLVED_LENGTH   (48 * BEAT)     /* of the second part, before the loop */

enum { PUZZLE, SOLVED, SPECTRAL, PIECES };

static const struct { const char *name; int sequence; long end; } pieces[PIECES] =
{
    { "uwma", 3, LOOP_TO }, { "uwma", 4, SOLVED_LENGTH }, { "uwsp", 3, LOOP_TO }
};

/* Both material parts use this table. The disc plays a scale of some hits. Kain's drums have none, so those lines
 * have one note. */
static const Line material[] =
{
    { 0, 0, 0, 127, 0, 1, 0, 0, 994 },
    { 0, 7, 0, 127, 0, 3, 0, 0, 1108 },
    { 0, 4, 0, 127, 0, 3, 0, 0, 1319 },
    { 0, 5, 0, 127, 0, 2, 0, 0, 851, 1 },       /* the second part's first note comes before its program, and is not heard */
    { 0, 12, 0, 127, 0, 6, 0, 12, 1775 },
    { 0, 8, 83, 90, 0, 9, 61, 0, 956 },
    { 0, 8, 91, 104, 0, 9, 63, 0, 985 },
    { 0, 8, 105, 113, 0, 13, 72, 0, 1315 },
    { 0, 8, 114, 120, 0, 12, 61, 0, 1732 },
    { 0, 10, 52, 78, 0, 11, 0, 0, 1030 },
    { 0, 10, 24, 24, 0, 11, 0, 0, 946 },
    { 0, 10, 30, 36, 0, 11, 0, 10, 878 },
    { 0, 11, 60, 62, 0, 12, 0, 0, 1024 },
    { 0, 11, 54, 59, 0, 12, 63, 0, 969 },
    { 0, 11, 0, 53, 0, 12, 65, 0, 1178 },
    { 0, 11, 63, 84, 0, 12, 65, 0, 759 },
    { 0, 1, 0, 52, 0, 5, 0, 0, 981 },
    { 0, 1, 53, 54, 0, 11, 60, 0, 1136 },
    { 0, 1, 55, 55, 0, 11, 61, 0, 1076 },
    { 0 }
};

static const Line spectral[] =
{
    { 0, 0, 0, 127, 0, 2, 0, 0, 1093 },
    { 0, 7, 0, 127, 0, 3, 0, 0, 931 },
    { 0, 4, 0, 127, 0, 27, 0, 0, 928 },
    { 0, 13, 0, 127, 0, 24, 0, 0, 1472 },
    { 0, 11, 0, 127, 0, 22, 0, 0, 1107 },
    { 0, 8, 0, 60, 0, 22, 0, 0, 1037 },
    { 0, 8, 61, 127, 0, 22, 0, -48, 3395 },
    { 0, 10, 0, 24, 0, 7, 0, 24, 1535 },
    { 0, 5, 0, 127, 0, 3, 0, 12, 596 },
    { 0, 12, 0, 127, 0, 3, 0, 0, 781 },
    { 0 }
};

typedef struct
{
    Piece piece[PIECES];
    Notes notes[PIECES];
    Theme theme;
    Out sequence[PIECES];
} Work;

/* behind the second part, the first part's loop */
static void add_loop(Notes *solved, const Notes *puzzle)
{
    int i;

    for (i = 0; i < puzzle->count; i++)
    {
        Note n = puzzle->note[i];

        if (n.at >= LOOP_FROM)
        {
            n.at += SOLVED_LENGTH - LOOP_FROM;
            solved->note[solved->count++] = n;
        }
    }
}

static NewSequence make_part(Work *w, int part)
{
    w->theme.events = 0;
    w->theme.loopFrom = (part == SOLVED) ? SOLVED_LENGTH : LOOP_FROM;
    w->theme.loopTo = w->theme.loopFrom + LOOP_TO - LOOP_FROM;

    return write_lines(&w->sequence[part], &w->theme, (part == SPECTRAL) ? spectral : material, &w->notes[part], &w->piece[part]);
}

const char *uncut_fire_glyph_music(Piece control[2], Out file[2], UncutReadFile read, void *ctx)
{
    /* volume: on average 1.5 dB softer than Kain's calm music, with its loudest hits 1.5 dB over that one's */
    static const MusicArea knma = { { 5, 26, 21, 33 }, 17, GLYPH_ROOM, IF_LESS, GLYPH_SOLVED, ALWAYS, .solved = 1, .volume = 106 };
    static const MusicArea knsp = { { 5, 27, 22, 33 }, 18, GLYPH_ROOM, IF_LESS, GLYPH_SOLVED, ALWAYS, .volume = 121 };
    Work *w = calloc(1, sizeof(*w));
    const char *wrong = (w == NULL) ? pieces[PUZZLE].name : NULL;
    int i;

    for (i = 0; (i < PIECES) && (wrong == NULL); i++)
    {
        if (load_piece(&w->piece[i], pieces[i].name, pieces[i].sequence, read, ctx))
        {
            read_notes(&w->notes[i], &w->piece[i], pieces[i].end);
        }
        else
        {
            wrong = pieces[i].name;
        }
    }

    if (wrong == NULL)
    {
        NewSequence music[PIECES];

        add_loop(&w->notes[SOLVED], &w->notes[PUZZLE]);

        for (i = 0; i < PIECES; i++)
        {
            music[i] = make_part(w, i);
        }

        control[0] = add_sequences(&file[0], &control[0], &knma, &music[PUZZLE]);
        control[1] = add_sequences(&file[1], &control[1], &knsp, &music[SPECTRAL]);
    }

    for (i = 0; (i < PIECES) && (w != NULL); i++)
    {
        free(w->piece[i].file);
    }

    free(w);

    return wrong;
}
