/*
 * The Lost Levels: the areas cut from the game that Soul Reaver 1 & 2
 * Remastered brings back (its Bonus menu's Undercity, Smokestack, Retreat
 * and Forges).
 *
 * The launcher's "Load Lost Levels" finds the Remaster's Steam installation,
 * converts those areas' units into the port's folder "lost" next to the game
 * (lost\kain2\area\<area>\bin\<unit>.drm and .crm, as the PSX game reads
 * them), copies the objects they need that the disc lacks, and writes
 * lost\units.txt for the units the disc lacks (port/src/mod_files.c). The
 * game serves those files while LostLevels is on in rewraithed.ini.
 *
 * area_convert.h converts the units and their textures.
 *
 * One more comes from Legacy of Kain: Defiance Remastered: Cathedral
 * Pinnacle, the cut cathy56 (defiance_level.h). The others don't need it,
 * -uncut does.
 */
#ifndef REWRAITHED_LOST_LEVELS_H
#define REWRAITHED_LOST_LEVELS_H

#include <stddef.h>

typedef struct
{
    const char *group;      /* "Undercity" */
    const char *name;       /* "Main Chamber" */
    const char *unit;       /* where it starts: "undrct17" */
} LostLevel;

#define LOST_LEVEL_COUNT 15
extern const LostLevel lost_levels[LOST_LEVEL_COUNT];

/* The level that starts in that unit, or NULL */
const LostLevel *lost_level_by_unit(const char *unit);

/* "<exe folder>\lost" */
void lost_levels_folder(char *out, size_t size);

/* the whole file: malloc'd, or NULL. An empty one has the size 0 */
unsigned char *lost_levels_read_file(const char *path, long *size);

/* a file of `a` and then `b` (NULL, 0 for none), and the folders on its way: 1, or 0 when a part of it failed */
int lost_levels_write_file(const char *path, const void *a, size_t aSize, const void *b, size_t bSize);

/* the number by which the game finds a unit (LOAD_HashUnit) */
int lost_levels_unit_number(const char *name);

/* the version in a conversion's index (<folder>\index.txt), or 0 if it is not finished */
int lost_levels_index_version(const char *folder);

/* 1 if the Lost Levels are converted already, by this version of the
 * conversion. -uncut requires it (port/src/pc_main.c). */
int lost_levels_ready(void);

/* The Remaster's folder with TEXTURES.BIG ("...\Soul Reaver I-II\1"), from
 * Steam's libraries. 0 if it isn't installed. */
int lost_levels_find_remaster(char *out, size_t size);

/* A game's folder in Steam's libraries (<library>\steamapps\common\<common>)
 * that has `file`: 1 and the folder, 0 if none has. */
int lost_levels_find_steam_game(const char *common, const char *file, char *out, size_t size);

/* 1 if `folder` is (or holds, in "1") the Remaster's files; `out` gets the
 * folder with TEXTURES.BIG. */
int lost_levels_check_remaster(const char *folder, char *out, size_t size);

/* Converts the Lost Levels from the Remaster folder. `progress` gets a line
 * per step. Returns 1 when done; `report` says what went wrong if not. */
typedef void (*LostLevelsProgress)(void *ctx, const char *text);
int lost_levels_extract(const char *remaster, LostLevelsProgress progress, void *ctx, char *report, size_t reportSize);

#endif
