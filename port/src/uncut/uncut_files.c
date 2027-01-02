/*
 * -uncut: starts the builders at each start of the game. They make its rooms, objects and
 * music from the player's discs. The log says what they made.
 *
 * Each builder is in a file of its own. It gets a reader for its files, and gives what it
 * makes to mod_files.c. The first file for a path is the one that the game gets, so the
 * order of the builders counts.
 *
 * Called from LOAD_InitCdLoader and the code that serves the Lost Levels (mod_files.c).
 */
#include "common.h"
#include "lost_levels.h"
#include "proto_disc.h"
#include "../mod_files.h"
#include "uncut_boss_music.h"
#include "uncut_ending.h"
#include "uncut_files.h"
#include "uncut_forge_music.h"
#include "uncut_forges.h"
#include "uncut_glyph_music.h"
#include "uncut_kain2.h"
#include "uncut_lost_music.h"
#include "uncut_monster_clip.h"
#include "uncut_pipe_views.h"
#include "uncut_priestess_object.h"
#include "uncut_ramp_clips.h"
#include "uncut_reaver_icons.h"
#include "uncut_routes.h"
#include "uncut_solved_music.h"
#include "uncut_spirit_cast.h"
#include "uncut_turel_scene.h"
#include "port_options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- what the builders read --- */

/* a file of the lost folder, by its path in the folder */
static unsigned char *read_lost(const char *path, long *size)
{
    char file[FOLDER_PATH * 2];
    unsigned char *data;

    lost_levels_folder(file, FOLDER_PATH);
    snprintf(file + strlen(file), sizeof(file) - strlen(file), "%s", path);
    data = lost_levels_read_file(file, size);

    if ((data != NULL) && (*size <= 0))
    {
        free(data);
        data = NULL;
    }

    return data;
}

/* the Lost Levels' file, but first the level editor's edit of it (lost\mods) */
static unsigned char *read_lost_or_edit(void *ctx, const char *path, long *size)
{
    char edit[FOLDER_PATH];
    unsigned char *data;

    (void)ctx;
    snprintf(edit, sizeof(edit), "\\mods%s", path);
    data = read_lost(edit, size);

    return (data != NULL) ? data : read_lost(path, size);
}

/* Turel's sound banks and the units that give sounds are the disc's */
static unsigned char *read_lost_or_disc(void *ctx, const char *path, long *size)
{
    unsigned char *data = read_lost(path, size);

    return (data != NULL) ? data : port_mod_read_disc(ctx, path, size);
}

/* The files of the area `area` are in the folder `folder` of the lost folder, without their paths. Load Lost Levels
 * made them for a builder, not for the game. `others` reads those of the other areas. */
static unsigned char *read_own(const char *area, const char *folder, const char *path, long *size, UncutReadFile others)
{
    char bin[64], file[FOLDER_PATH];
    int length = snprintf(bin, sizeof(bin), "\\kain2\\area\\%s\\bin\\", area);

    if (_strnicmp(path, bin, length) != 0)
    {
        return others(NULL, path, size);
    }

    snprintf(file, sizeof(file), "\\%s\\%s", folder, path + length);

    return read_lost(file, size);
}

/* forge6's textures at places in conecte1's block too */
static unsigned char *read_sunlight(void *ctx, const char *path, long *size)
{
    (void)ctx;

    return read_own("forge", "sunlight", path, size, port_mod_read_disc);
}

/* Five ways change rooms of earlier builders: the third Kain fight, the door behind it, the way over the
 * bridge, the reed of the Cathedral, and the hunt in it. The first file for a path is the one that the game
 * gets. So these files wait until all ways have run. A way reads the one that waits in place of the
 * disc's, and a later file replaces it. */
static struct
{
    const char *path, *from;
    unsigned char *data;
    long size;
} waiting[] =
{
    { "\\kain2\\area\\retreat\\bin\\retreat3.drm" }, { "\\kain2\\area\\retreat\\bin\\retreat3.crm" }, { "\\kain2\\area\\retreat\\bin\\retreat5.crm" },
    { "\\kain2\\area\\retreat\\bin\\retreat6.drm" }, { "\\kain2\\area\\retreat\\bin\\retreat7.drm" },
    { "\\kain2\\area\\retreat\\bin\\retreat7.snf" }, { "\\kain2\\area\\retreat\\bin\\retreat7.smf" },
    { "\\kain2\\area\\retreat\\bin\\retreat1.crm" }, { "\\kain2\\area\\treat\\bin\\treat11.drm" }, { "\\kain2\\area\\treat\\bin\\treat11.crm" },
    { "\\kain2\\area\\treat\\bin\\treat12.crm" },
    { "\\kain2\\area\\treat\\bin\\treat14.drm" }, { "\\kain2\\area\\treat\\bin\\treat14.crm" }, { "\\kain2\\area\\cathy\\bin\\cathy55.drm" },
    { "\\kain2\\area\\cathy\\bin\\cathy65.drm" }, { "\\kain2\\area\\cathy\\bin\\cathy65.crm" }, { "\\kain2\\area\\cathy\\bin\\cathy19.drm" },
    { "\\kain2\\area\\cathy\\bin\\cathy19.crm" }, { "\\kain2\\area\\cathy\\bin\\cathy21.crm" },
    { "\\kain2\\area\\cathy\\bin\\cathy8.drm" }, { "\\kain2\\area\\cathy\\bin\\cathy38.drm" }, { "\\kain2\\area\\cathy\\bin\\cathy40.drm" },
    { "\\kain2\\area\\cathy\\bin\\cathy67.drm" }, { "\\kain2\\area\\cathy\\bin\\cathy68.drm" }, { "\\kain2\\area\\cathy\\bin\\cathy69.drm" },
    { "\\kain2\\area\\cathy\\bin\\cathy56.drm" }
};

#define WAITING     ((int)(sizeof(waiting) / sizeof(waiting[0])))

/* the place of a file that waits, or -1 */
static int find_waiting(const char *path)
{
    int i;

    for (i = WAITING - 1; (i >= 0) && (_stricmp(waiting[i].path, path) != 0); i--)
    {
    }

    return i;
}

static unsigned char *copy_of(const unsigned char *data, long size)
{
    unsigned char *copy = (unsigned char *)malloc((size_t)size + 1);

    return (copy != NULL) ? memcpy(copy, data, (size_t)size) : NULL;
}

/* the files that waited go to the game */
static void end_waiting(void)
{
    int i;

    for (i = 0; i < WAITING; i++)
    {
        if (waiting[i].data != NULL)
        {
            port_mod_add_data(waiting[i].path, waiting[i].data, waiting[i].size, waiting[i].from);
            free(waiting[i].data);
            waiting[i].data = NULL;
        }
    }
}

/* a copy of a file that waits, or NULL */
static unsigned char *read_waiting(const char *path, long *size)
{
    const int i = find_waiting(path);

    if ((i < 0) || (waiting[i].data == NULL))
    {
        return NULL;
    }

    *size = waiting[i].size;

    return copy_of(waiting[i].data, *size);
}

/* a room with the changes of the ways before, or the disc's */
static unsigned char *read_changed(void *ctx, const char *path, long *size)
{
    unsigned char *data = read_waiting(path, size);
    const unsigned char *served = (data == NULL) ? port_mod_file_data(path, size) : NULL;

    return (data != NULL) ? data : (served != NULL) ? copy_of(served, *size) : port_mod_read_disc(ctx, path, size);
}

/* the same, and the rooms that only the Lost Levels have */
static unsigned char *read_changed_or_lost(void *ctx, const char *path, long *size)
{
    unsigned char *data = read_changed(ctx, path, size);

    return (data != NULL) ? data : read_lost_or_edit(ctx, path, size);
}

/* the Water Forge is in lost\uncut */
static unsigned char *read_water(void *ctx, const char *path, long *size)
{
    char file[FOLDER_PATH];

    (void)ctx;
    snprintf(file, sizeof(file), "\\uncut%s", path);

    return read_lost(file, size);
}

/* the disc's or the Lost Levels' file, or that of a prototype. `ctx` has the images of all their discs */
static unsigned char *read_way(void *ctx, const char *build, const char *path, long *size)
{
    char (*image)[600] = ctx;
    unsigned char *data = (build == NULL) ? read_waiting(path, size) : NULL;

    if (data != NULL)
    {
        return data;
    }

    if ((build != NULL) && (strcmp(build, LOST) != 0))
    {
        return proto_disc_read(image[proto_disc_by_date(build)], path, size);
    }

    data = (build != NULL) ? NULL : port_mod_read_disc(NULL, path, size);

    /* the Lost Levels' vision of Ariel is for the third Kain fight only */
    return (data != NULL) ? data : read_own("movie", "movie", path, size, read_lost_or_edit);
}

/* --- what they make --- */

static const char *served_from;     /* the running builder's name for the log. Not all builders pass a context */

static void add(void *ctx, const char *path, const unsigned char *data, long size)
{
    int i = find_waiting(path);
    unsigned char *copy = (i >= 0) ? copy_of(data, size) : NULL;

    (void)ctx;

    if (copy != NULL)
    {
        free(waiting[i].data);
        waiting[i].data = copy;
        waiting[i].size = size;
        waiting[i].from = served_from;
        return;
    }

    port_mod_add_data(path, data, size, served_from);
}

/* A prototype's areas and the Lost Levels have rooms of their own */
#define DISC_AREAS  1
#define LOST_READY  2       /* reads the Lost Levels */

typedef struct
{
    int (*build)(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize);
    UncutReadFile read;
    int needs;
    const char *from, *made, *off;      /* for the log */
} Builder;

/* before the Lost Levels' own forge6, whose directory it uses (their units.txt) */
static const Builder sunlight_forge = { uncut_sunlight_forge, read_sunlight, DISC_AREAS | LOST_READY,
    "-uncut's Sunlight Forge", "the Sunlight Forge, ", "no Sunlight Forge: " };

/* before the Lost Levels' own aluka47 (add_uncut_lost_files) */
static const Builder water_forge = { uncut_water_forge, read_water, DISC_AREAS | LOST_READY,
    "-uncut's Water Forge", "the Water Forge, ", "the Water Forge is as the Lost Levels have it: " };

static const Builder kain2 = { uncut_kain2, port_mod_read_disc, DISC_AREAS,
    "-uncut's second Kain fight", "after the second Kain fight, ", "the second Kain fight ends the game: " };

/* also with a prototype's areas or the Lost Levels chosen: the arena and all rooms beside it are the Lost Levels' */
static const Builder turel = { uncut_turel_scene, read_lost_or_disc, LOST_READY,
    "-uncut's Turel fight", "Turel's fight, ", "no Turel fight: " };

static const Builder priestess = { uncut_priestess_object, read_lost_or_disc, LOST_READY, "-uncut's Priestess", "", "" };

/* after the Cathedral's pipes, and before the Pinnacle, whose scene shows them */
static const Builder pipe_views = { uncut_pipe_views, read_changed, DISC_AREAS,
    "-uncut's views of the Cathedral", "views of the Cathedral for the Pinnacle, ", "no views of the Cathedral for the Pinnacle: " };

/* after all ways, which change its rooms */
static const Builder ending = { uncut_ending, read_changed_or_lost, DISC_AREAS | LOST_READY, "-uncut's ending", "the ending: ", "the pipes do not end the story: " };

/* a music file in the mods folder comes first */
static const Builder forge_music = { uncut_forge_music, port_mod_read_disc, 0, "-uncut's music", "the forges' music: ", "the forges' music: " };

/* after the other music, which has some of the same files with more in them */
static const Builder solved_music = { uncut_solved_music, port_mod_read_disc, 0, "-uncut's music", "the used forges and glyph rooms: ", "the used forges and glyph rooms: " };

static void start(const Builder *b)
{
    char report[256];
    int made;

    if (((b->needs & DISC_AREAS) && !port_mod_disc_areas()) || ((b->needs & LOST_READY) && !lost_levels_ready()))
    {
        return;
    }

    served_from = b->from;
    made = b->build(b->read, add, NULL, report, sizeof(report));
    printf("[rewraithed] -uncut: %s%s\n", made ? b->made : b->off, report);
}

/* The ways between rooms as in the prototypes (uncut_routes.c). `unit` are the rooms that
 * the disc lacks: they borrow the directory of `source` */
typedef struct
{
    UncutWay way;
    const char *made, *off;
    const char *unit[3], *source;
    int noPrototype;                    /* 1: it reads the disc and the Lost Levels only */
} Way;

static const Way disc_ways[] =
{
    { WAY_PILLARS, "", "Kain comes before Zephon", { "pillars7" }, "pillars6" },      /* first: others ask for it */
    { WAY_SMOKESTACK, "", "no way to the Smokestack", { "adda1", "adda2", "nightb7" }, "nightb11" },     /* adda1 takes nightb11's place */
    { WAY_SOUND_GLYPH, "", "no way from the Pillars to the Sound Glyph", { "soundg1", "soundg2" }, "soundg3" },
    { WAY_SUNLIGHT_GLYPH, "", "no way from the Underworld to the Sunlight Glyph", { "train10", "fill5" }, "cathy72" },
    { WAY_FORCE_GLYPH, "", "no way from the Drowned Abbey to the Force Glyph" },
    { WAY_SOUND_FORGE, "", "no Sound Forge", { "cathy43", "cathy44" }, "cathy42" },
    { WAY_CATHEDRAL, "", "the sounding pipes of the Cathedral stay shut" },    /* before the Pinnacle, which asks for its webs */
    { WAY_REED, "", "no reed in the Cathedral" },             /* after them (waiting) */
    { WAY_TOWER, "", "no window in the Water Glyph's tower", .noPrototype = 1 }      /* before WAY_CITADEL, which also has its tower1 */
};

/* these also change the Lost Levels' own rooms */
static const Way lost_ways[] =
{
    { WAY_UNDERCITY, "the Undercity in the Human Citadel: ", "no way to the Undercity", { "city12", "city16" }, "city11" },
    { WAY_CITADEL, "", "no worshippers in the Human Citadel at night", .noPrototype = 1 },
    { WAY_SPIRIT_FORGE, "", "no Spirit Forge" },
    { WAY_FIRE_FORGE, "", "no Fire Forge", { "huba12" }, "aluka47" },
    /* last: it changes what two builders made (waiting) */
    { WAY_PINNACLE, "", "no way from Kain's Retreat to the Cathedral's Pinnacle", { "cathy56", "cathy63" }, "cathy55" },
    { WAY_LAST_RUSH, "", "no vampires on the way down from the Pinnacle", .noPrototype = 1 }       /* after it (waiting) */
};

/* also with a prototype's areas chosen */
static const Way retreat_way = { WAY_RETREAT, "from the Smokestack to Kain's Retreat: ", "no way from the Smokestack to Kain's Retreat", .noPrototype = 1 };
static const Way kain3_way = { WAY_KAIN3, "", "no third Kain fight", .noPrototype = 1 };       /* after it (waiting) */

static const Way seal_way = { WAY_RETREAT_SEAL, "", "no door before the bridge to the Pinnacle", .noPrototype = 1 };

static void start_ways(const Way *way, int count)
{
    char report[700];
    char image[PROTO_DISC_COUNT][600];
    int i, made;

    served_from = "-uncut's ways between the areas";

    for (; count > 0; count--, way++)
    {
        for (i = 0, made = 1; made && !way->noPrototype && (i < PROTO_DISC_COUNT); i++)
        {
            made = proto_disc_locate(i, image[i], sizeof(image[i]), report, sizeof(report));
        }

        if (!made || !uncut_way(way->way, read_way, add, image, report, sizeof(report)))
        {
            printf("[rewraithed] -uncut: %s: %s\n", way->off, report);
            continue;
        }

        for (i = 0; (i < COUNT(way->unit)) && (way->unit[i] != NULL); i++)
        {
            port_mod_new_unit(way->unit[i], way->source);
        }

        printf("[rewraithed] -uncut: %s%s\n", way->made, report);
    }
}

/* The music from the disc and May's disc. Before forge_music, which has some of the same files without
 * the bosses' themes and the Sound Glyph's piece. A music file in the mods folder comes first. */
static void start_may_music(void)
{
    static const struct
    {
        int (*build)(UncutReadFile readMain, UncutReadFile readMay, UncutAddFile add, void *ctx, char *report, size_t reportSize);
        const char *name;
    } music[] = { { uncut_boss_music, "the bosses' music" }, { uncut_glyph_music, "the Sound Glyph's music" } };
    char image[600];
    char report[700];
    int found = proto_disc_locate(PROTO_DISC_MAY, image, sizeof(image), report, sizeof(report));
    int i;

    served_from = "-uncut's music";

    for (i = 0; i < (int)(sizeof(music) / sizeof(music[0])); i++)
    {
        if (found)
        {
            music[i].build(port_mod_read_disc, port_mod_read_proto, add, image, report, sizeof(report));
        }

        printf("[rewraithed] -uncut: %s: %s\n", music[i].name, report);
    }
}

/* Objects of the disc that get something from the April disc. An object in the mods folder
 * comes first. Without the cast, the Spirit Glyph is off (uncut_spirit.c). Without the
 * arms, a possessed Turelim or worshipper works a lever as he stands. */
static void start_april_objects(void)
{
    static const struct
    {
        const char *path;
        int (*build)(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx, char *report, size_t reportSize);
        const char *made, *off;
    } object[] =
    {
        { UNCUT_RAZIEL_DRM, uncut_spirit_cast_anim, "the Spirit Glyph's cast, ", "the Spirit Glyph is off: " },
        { UNCUT_MORLOCK_DRM, uncut_monster_clip, "", "" },
        { UNCUT_WRSHP_DRM, uncut_worshipper_clip, "", "" },
        { UNCUT_SREAVR_DRM, uncut_reaver_icons, "", "" },
        { UNCUT_PATHS_DRM, uncut_ramp_clips, "", "ramps stop the blocks: " }
    };
    char image[600];
    char report[700];
    int i, made;

    served_from = "-uncut's object";

    for (i = 0; i < (int)(sizeof(object) / sizeof(object[0])); i++)
    {
        if (!port_mod_has_file(object[i].path))
        {
            made = proto_disc_locate(PROTO_DISC_APRIL, image, sizeof(image), report, sizeof(report)) &&
                object[i].build(port_mod_read_disc, port_mod_read_proto, add, image, report, sizeof(report));
            printf("[rewraithed] -uncut: %s%s\n", made ? object[i].made : object[i].off, report);
        }
    }
}

/* --- the Spirit Glyph's icon (uncut_spirit.c) ---
 * The menu draws it from the eighth cell of the glyph icon sheet, an unused swirl. That
 * cell and its palette get the Spirit Glyph's icon from April's sheet (its fifth cell).
 * A glphicon.crm in the mods folder comes first. tools/uncut_spirit_icon.py does the same. */
#define ICON_SHEET          "\\kain2\\object\\glphicon\\glphicon.crm"
#define ICON_SHEET_SIZE     8228
#define ICON_HEADER         36      /* file header and the image block's */
#define ICON_ROW            32      /* 64 4-bit texels, or a 16-colour palette */
#define ICON_CELL_ROWS      31
#define ICON_SWIRL          7
#define ICON_APRIL_SPIRIT   4

static int icon_sheet_ok(const unsigned char *sheet, long size)
{
    return (sheet != NULL) && (size == ICON_SHEET_SIZE) &&
           ((sheet[ICON_HEADER - 8] | (sheet[ICON_HEADER - 7] << 8)) == 16) &&
           ((sheet[ICON_HEADER - 4] | (sheet[ICON_HEADER - 3] << 8)) == 256);
}

static void make_spirit_icon(void)
{
    char image[600];
    char problem[700];
    unsigned char *sheet;
    unsigned char *april;
    long sheetSize = 0;
    long aprilSize = 0;

    if (port_mod_has_file(ICON_SHEET))
    {
        return;
    }

    if (!proto_disc_locate(PROTO_DISC_APRIL, image, sizeof(image), problem, sizeof(problem)))
    {
        printf("[rewraithed] -uncut: no Spirit Glyph icon: %s\n", problem);
        return;
    }

    sheet = port_mod_read_disc(NULL, ICON_SHEET, &sheetSize);
    april = proto_disc_read(image, ICON_SHEET, &aprilSize);

    if (icon_sheet_ok(sheet, sheetSize) && icon_sheet_ok(april, aprilSize))
    {
        memcpy(sheet + ICON_HEADER + ICON_SWIRL * ICON_CELL_ROWS * ICON_ROW,
            april + ICON_HEADER + ICON_APRIL_SPIRIT * ICON_CELL_ROWS * ICON_ROW, ICON_CELL_ROWS * ICON_ROW);
        memcpy(sheet + ICON_HEADER + (255 - ICON_SWIRL) * ICON_ROW,
            april + ICON_HEADER + (255 - ICON_APRIL_SPIRIT) * ICON_ROW, ICON_ROW);

        port_mod_add_data(ICON_SHEET, sheet, sheetSize, "the Spirit Glyph icon from the April prototype");
    }
    else
    {
        printf("[rewraithed] -uncut: no Spirit Glyph icon: the glyph icon sheets are not as expected\n");
    }

    free(sheet);
    free(april);
}

/* --- the three turns --- */

void port_uncut_files_first(void)
{
    if (!port_has_flag("-uncut"))
    {
        return;
    }

    start(&sunlight_forge);
    start(&water_forge);

    if (port_mod_disc_areas())
    {
        start_ways(disc_ways, sizeof(disc_ways) / sizeof(disc_ways[0]));
    }

    start(&kain2);
    start(&turel);
    start(&priestess);

    if (!lost_levels_ready())
    {
        end_waiting();          /* port_uncut_files_lost does not come */
    }
}

/* The units that only scenes show. They are in the directory of a unit that the disc has */
static void name_units(int count, void (*name_of)(int i, char *name, size_t size))
{
    char name[16];
    int i;

    for (i = 0; i < count; i++)
    {
        name_of(i, name, sizeof(name));
        port_mod_new_unit(name, "cathy55");
    }
}

void port_uncut_files_lost(void)
{
    if (!port_has_flag("-uncut"))
    {
        return;
    }

    start_ways(&retreat_way, 1);
    start(&pipe_views);

    if (pipe_views_made())
    {
        name_units(PIPE_ROOMS, pipe_view_name);
    }

    /* a prototype's areas have rooms of their own */
    if (!port_earlier_areas_on())
    {
        start_ways(lost_ways, sizeof(lost_ways) / sizeof(lost_ways[0]));
    }

    start_ways(&kain3_way, 1);

    if (uncut_way_made(WAY_KAIN3))      /* else nothing could open it */
    {
        start_ways(&seal_way, 1);
    }

    start(&ending);

    if (ending_made())
    {
        name_units(ENDING_ROOMS + ENDING_VIEWS, ending_room_name);
    }

    end_waiting();

    /* after the ways, whose rooms name their music */
    served_from = "-uncut's music";
    uncut_lost_music(read_lost_or_edit, add);
    end_waiting();              /* the bridge with its music, when no builder made it */
}

void port_uncut_files_last(void)
{
    if (port_has_flag("-uncut"))
    {
        make_spirit_icon();
        start_may_music();
        start(&forge_music);
        start(&solved_music);
        start_april_objects();
    }
}
