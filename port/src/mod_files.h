/*
 * The files that the game gets in place of the disc's (mod_files.c). uncut/uncut_files.c
 * makes some of them at start-up. The first file for a path is the one that the game gets.
 */
#ifndef REWRAITHED_MOD_FILES_H
#define REWRAITHED_MOD_FILES_H

/* serves a copy of `bytes`. `from` says in the log where it comes from */
void port_mod_add_data(const char *game_path, const unsigned char *bytes, long size, const char *from);

/* 1 if the list has the file */
int port_mod_has_file(const char *game_path);

/* its bytes, or NULL */
const unsigned char *port_mod_file_data(const char *game_path, long *size);

/* A room that the disc lacks gets a directory: the one of `source`, an existing
 * room. Without one, the game stops when it loads the room. */
void port_mod_new_unit(const char *unit, const char *source);

/* A file of the running game's disc, or of the prototype's disc image `image`, by its
 * game path: malloc'd, or NULL */
unsigned char *port_mod_read_disc(void *ctx, const char *path, long *size);
unsigned char *port_mod_read_proto(void *image, const char *path, long *size);

/* a copy of a file that the game gets in place of the disc's, or NULL */
unsigned char *port_mod_read_served(void *ctx, const char *path, long *size);

/* 1 if the player chose no earlier areas. port_earlier_areas_on is not the opposite: it
 * is 0 for the Lost Levels. */
int port_mod_disc_areas(void);
int port_earlier_areas_on(void);

#endif
