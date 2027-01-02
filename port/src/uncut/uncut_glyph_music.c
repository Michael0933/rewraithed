/*
 * -uncut: the Sound Glyph has the music of the tomb at the Pillars, where the way to it starts.
 *
 * The glyph's piece plays from the door of its hall on. When Raziel takes the glyph, the second
 * part plays one time, and then the first part's loop until he goes out. On each return with the
 * glyph, and after a load, it plays in the same way.
 *
 * May's disc has the piece with the sounds of the tomb's area, and both parts in one loop. Here
 * each part is a sequence of its own, as at the disc's other glyphs. In the spectral realm the
 * piece is the one that the disc has at the Sound Glyph. That one has no second part, and plays with the glyph too.
 *
 * The Sunlight Forge has the music of the same area, and the game takes one file for a path. So
 * the forge's piece (uncut_forge_music.c) comes into the two files too.
 *
 * Called from uncut_files.c at start-up. SOUND_ProcessMusicLoad (SOUND.c) loads the files,
 * and AADSQCMD.c runs the control track.
 */
#include <stdio.h>
#include <stdlib.h>

#include "common.h"

#include "uncut_forge_music.h"
#include "uncut_glyph_music.h"
#include "uncut_music.h"

enum { PILLAR1, SNSP, PLMA, PLSP, FILES };

static const struct { const char *name; int sequence; } files[FILES] =
{
    { "pillar1", 3 }, { "snsp", 3 }, { "plma", 0 }, { "plsp", 0 }
};

/* Where the pieces are cut: at beats 32 and 96 */
static const TrackPart glyph[] = { { 0, 1273, 360 }, { 1279, 3249, 10 } };
static const TrackPart solved[] =
{
    { 0, 118 },                 /* the programs and the volumes */
    { 3249, 5012 },
    { 5017, 5025, 20 },         /* two notes end behind the disc's jump */
    { 1279, 3249, 10 }
};
static const TrackPart spectral[] = { { 0, 1485, 10 }, { 1490, 3976, 6 } };

typedef struct
{
    Piece piece[FILES];
    Out sequence[3], file[2];
} Work;

int uncut_glyph_music(UncutReadFile readMain, UncutReadFile readMay, UncutAddFile add, void *ctx,
                      char *report, size_t reportSize)
{
    static const MusicArea plma = { { 5, 36, 31 }, 27, GLYPH_ROOM, IF_LESS, TOMB_SOLVED, ALWAYS, .solved = 1 };
    static const MusicArea plsp = { { 5, 35, 30 }, 27, GLYPH_ROOM, IF_LESS, TOMB_SOLVED, ALWAYS, .volume = 102 };
    Work *w = calloc(1, sizeof(*w));
    const char *wrong = NULL;
    int i;

    if (w == NULL)
    {
        snprintf(report, reportSize, "no memory");
        return 0;
    }

    for (i = 0; (i < FILES) && (wrong == NULL); i++)
    {
        wrong = load_piece(&w->piece[i], files[i].name, files[i].sequence, (i == PILLAR1) ? readMay : readMain, ctx) ? NULL : files[i].name;
    }

    if (wrong == NULL)
    {
        const NewSequence music[] =
        {
            cut_piece(&w->sequence[0], &w->piece[PILLAR1], glyph, COUNT(glyph)),
            cut_piece(&w->sequence[1], &w->piece[PILLAR1], solved, COUNT(solved))
        };
        const NewSequence spectralMusic = cut_piece(&w->sequence[2], &w->piece[SNSP], spectral, COUNT(spectral));
        const Piece ma = add_sequences(&w->file[0], &w->piece[PLMA], &plma, music);
        const Piece sp = add_sequences(&w->file[1], &w->piece[PLSP], &plsp, &spectralMusic);

        wrong = uncut_area_forge_music(SUNLIGHT_FORGE, &ma, &sp, readMain, readMay, add, ctx);
    }

    snprintf(report, reportSize, (wrong == NULL) ? "the tomb's piece" : "no piece: %s is missing or not as expected", wrong);

    for (i = 0; i < FILES; i++)
    {
        free(w->piece[i].file);
    }

    free(w);

    return wrong == NULL;
}
