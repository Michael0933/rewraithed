/*
 * When files of the user's own aren't where the launcher looks for them, it
 * asks where they are instead of only saying so: a folder picker, until the
 * folder chosen has them. The folder is remembered ([Folders] in
 * rewraithed.ini, game_folders.h) for the launcher and the game.
 */
#ifndef REWRAITHED_FIND_FOLDER_H
#define REWRAITHED_FIND_FOLDER_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "settings.h"

/* 1 if what's wanted is in the folder of its kind now (game_folder) */
typedef int (*FolderCheck)(void *ctx);

/* `what` says what was missing, as a sentence or two. Asks whether to look
 * for it. Then a folder picker comes until `found` is satisfied or the player
 * gives up. Each question shows `what`, which `found` can write again.
 * The player can also pick a game folder: the folder in it with the default
 * name comes first ("proto", or "1999-07-14" in a proto folder). The folder
 * that has the files goes into s->folders and rewraithed.ini. On giving up,
 * the folder is left as it was. Returns 1 if found. */
int find_folder(HWND owner, PortSettings *s, int which, const wchar_t *title, const wchar_t *what,
    FolderCheck found, void *ctx);

/* Only the folder picker, starting in `start` (or NULL). 1 and the folder in
 * `out` if one was chosen. */
int pick_folder(HWND owner, const wchar_t *title, const char *start, char *out, size_t size);

/* Keeps the folder of a kind in s and in rewraithed.ini, "" for the default. */
void remember_folder(PortSettings *s, int which, const char *folder);

/* 1 if `folder` has a disc image as the game opens one (.cue, .bin or .img) */
int disc_image_in_folder(const char *folder);

/* Checks for find_folder: the US release's disc, the July 14 prototype's. The
 * first one writes what is wrong to `message` (FOLDER_MESSAGE characters, or NULL). */
#define FOLDER_MESSAGE 1024
int retail_disc_found(void *message);
int july14_disc_found(void *ctx);

#endif
