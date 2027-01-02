/*
 * -uncut: a forge or a glyph's room that was used keeps its solved theme, where the disc's own music has that theme.
 *
 * These are the Water Forge, and the Force, Spirit, Sunlight, Stone and Water Glyphs. The theme plays on each return
 * and after a load, as right after the solving. A glyph's reward piece plays one time, and then the room's loop. A
 * forge has its second part. In the spectral realm, a room without a second part has its only piece. On the disc, a
 * used room has the area's music.
 *
 * The part for this is in uncut_music.c (solved_rooms). Here are the files that no other builder makes, and the
 * others for a player without May's disc. The game takes the first file for a path, so this builder is the last one.
 *
 * Called from uncut_files.c at start-up.
 */
#include <stdio.h>
#include <stdlib.h>

#include "uncut_music.h"
#include "uncut_solved_music.h"

int uncut_solved_music(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    int i, n = snprintf(report, reportSize, "the solved theme on each return");
    int made = 1;

    for (i = 0; i < SOLVED_ROOMS; i++)
    {
        Piece p;

        if (load_piece(&p, solved_rooms[i].name, 0, read, ctx))
        {
            serve_music(&p, add, ctx);
        }
        else
        {
            n += snprintf(report + n, reportSize - n, "%s%s", made ? ", but not with these files, which are missing or not as expected: " : ", ", solved_rooms[i].name);
            made = 0;
        }

        free(p.file);
    }

    return made;
}
