/*
 * The prototypes' discs (CD images: .bin, .img, or a .cue naming one) in the
 * "proto" folder next to the executables, or in the folder that the user chose
 * for them. They have what the July build lacks.
 * The April 14, 1999 disc has the Spirit Glyph's cast and icon
 * (port/src/uncut/uncut_files.c), the snow canyon and the way to the Oracle's Cave. The
 * February 4, 1999 disc has the canyon's entrance and the Undercity's pipe. The
 * February 16, 1999 disc has the two caves beside the canyon with their contents
 * (port/src/uncut/uncut_routes.c). The May 12, 1999 disc has Dumah's theme
 * (port/src/uncut/uncut_boss_music.c) and the tomb's piece for the Sound Glyph
 * (port/src/uncut/uncut_glyph_music.c). The launcher only checks that they are there.
 */
#ifndef REWRAITHED_PROTO_DISC_H
#define REWRAITHED_PROTO_DISC_H

#include <stddef.h>

#include "game_folders.h"  /* FOLDER_PATH */
#include "settings.h"      /* GAME_* */

/* The folders where the prototypes are looked for: "<folder of the running exe>\proto",
 * and the one that the user chose, if any ([Folders] in rewraithed.ini). Returns how
 * many. Only the first one is written to: the other is the user's own. */
#define PROTO_FOLDERS 2
int proto_folders(char folders[PROTO_FOLDERS][FOLDER_PATH]);

/* LOAD_HashName: the bigfile hash of a path like \kain2\object\x\x.crm */
long proto_hash_name(const char *path);

/* the discs that -uncut requires */
typedef enum
{
    PROTO_DISC_FEBRUARY,
    PROTO_DISC_FEBRUARY_16,
    PROTO_DISC_APRIL,
    PROTO_DISC_MAY,
    PROTO_DISC_COUNT
} ProtoDisc;

/* "April 14, 1999" */
const char *proto_disc_name(ProtoDisc disc);

/* the disc with the date "1999-04-14", or PROTO_DISC_COUNT */
ProtoDisc proto_disc_by_date(const char *date);

/* That disc in a proto folder or one of its folders. 1 and its image's path,
 * or 0 and what is wrong. Both buffers may be NULL. Files of its BIGFILE.DAT
 * that no other build has tell which disc it is. */
int proto_disc_locate(ProtoDisc disc, char *image, size_t imageSize, char *problem, size_t problemSize);

/* The day when a disc's build was made, "1999-04-14": the date that the disc has for
 * its BIGFILE.DAT. 0 if it has none. A player can name the image and its folder at will. */
#define PROTO_DATE_SIZE 16
int proto_disc_date(const char *image, char *date, size_t size);

/* What a disc must be to play a version of the game on it (GAME_*): the US release,
 * or the July 14, 1999 prototype. 1, or 0 and what is wrong with it, as sentences. */
int proto_disc_is_game(const char *image, int version, char *problem, size_t problemSize);

/* The first image in `folder` that is that game: 1 and its path. With none, 0: the
 * path of the first image there and what is wrong with it, or "" with no image. All
 * the buffers may be NULL. */
int proto_disc_game_image(const char *folder, int version, char *image, size_t imageSize, char *problem, size_t problemSize);

/* The disc of that day: 1 and its image's path. The folder with that name comes first,
 * then any disc with that date in a proto folder or one of its folders. */
int proto_disc_dated(const char *date, char *image, size_t imageSize);

/* A file of an image's BIGFILE.DAT by its game path: malloc'd, NULL if
 * absent or unreadable. */
unsigned char *proto_disc_read(const char *image, const char *gamePath, long *size);

/* The first disc image in `folder` that has a BIGFILE.DAT: 1 and its path. */
int proto_disc_image_in(const char *folder, char *image, size_t imageSize);

/* A prototype's BIGFILE.DAT, kept open for many reads. The builds up to
 * February 1999 have a flat file table and hash paths with their backslashes;
 * the later ones have one table per stream unit, as the July build. */
typedef struct ProtoBigFile ProtoBigFile;

ProtoBigFile *proto_bigfile_open(const char *image);
void proto_bigfile_close(ProtoBigFile *bf);
int proto_bigfile_early(const ProtoBigFile *bf);
int proto_bigfile_has(const ProtoBigFile *bf, const char *gamePath);
unsigned char *proto_bigfile_read(ProtoBigFile *bf, const char *gamePath, long *size);

#endif
