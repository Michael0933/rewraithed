/*
 * The files that the game loads (mod_files.c) and the builders of -uncut that make some
 * of them (uncut_files.c), for each choice of areas. The disc and the game folder are
 * invented. With "Load Lost Levels" on, a room that the disc also has comes from the
 * disc, as its neighbours do. Each start of the game is a process, as the list of served
 * files is made once. The builders are stubs that note their turn and what they can read.
 */
#include "common.h"
#include "Game/LOAD3D.h"
#include "port/cd_drive.h"
#include "mod_folders.h"
#include "../../src/mod_files.h"
#include "proto_disc.h"
#include "proto_areas.h"
#include "settings.h"
#include "achievement_pictures.h"
#include "native/uncut_map_files.h"
#include "uncut_boss_music.h"
#include "uncut_forge_music.h"
#include "uncut_forges.h"
#include "uncut_glyph_music.h"
#include "uncut_guard_scene.h"
#include "uncut_ids.h"
#include "uncut_kain2.h"
#include "uncut_lost_music.h"
#include "uncut_monster_clip.h"
#include "uncut_priestess_object.h"
#include "uncut_ramp_clips.h"
#include "uncut_reaver_icons.h"
#include "uncut_spirit_relic.h"
#include "bc7.h"
#include "uncut_ending.h"
#include "uncut_pipe_views.h"
#include "uncut_routes.h"
#include "uncut_solved_music.h"
#include "uncut_spirit_cast.h"
#include "uncut_turel_scene.h"
#include "../common/check.h"

#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MRLOCK  "\\kain2\\area\\mrlock\\bin\\"

enum { SECTOR = 2048, BIGFILE = 40, SECTORS = 80, HEAD = 4, ENTRY = 16 };

/* the first byte of a file says where it comes from */
enum
{
    NOWHERE = '-', DISC = 'd', LOST_FOLDER = 'l', EDIT = 'e', UNCUT = 'u', SUNLIGHT = 's', VISION = 'v', MODS = 'm', BUILT = 'b', FIGHT = 'f', HUNT = 'h',
    CHOSEN = 'c', BRIDGE = 'p', MUSIC = 'n', DOOR = 'a', REED = 'r'
};

/* the builders in the order of their calls: the first file for a path is the one that the game gets */
#define FORGES          "sunlight-forge water-forge "
#define DISC_WAYS       "relic pillars smokestack sound-glyph sunlight-glyph force-glyph sound-forge cathedral reed tower "
#define KAIN2           "kain2 tomb-guard "
#define TUREL           "turel priestess "
#define UNDERCITY       "undercity citadel spirit-forge fire-forge pinnacle last-rush "
#define PROTO_FILES     "boss-music glyph-music forge-music solved-music cast worshipper icons ramps sparks "

#define NO_FIGHT        2
#define NO_PINNACLE     3
#define OLD_DEMO        4

static const struct
{
    const char *what, *areas;
    int lostReady, uncut, discs, made;      /* the prototypes' discs are there, the builders make their files. NO_FIGHT, NO_PINNACLE: all but that one. OLD_DEMO: the demo is from an older version */
    const char *builders;
} starts[] =
{
    { "the game", "", 1, 0, 1, 1, "" },
    { "-uncut", "", 1, 1, 1, 1, FORGES DISC_WAYS KAIN2 TUREL "retreat pipe-views " UNDERCITY "kain3 seal ending lost-music maps " PROTO_FILES },
    { "-uncut without the Lost Levels", "", 0, 1, 1, 1, DISC_WAYS KAIN2 "maps " PROTO_FILES },
    { "the Lost Levels", "lost", 1, 0, 1, 1, "" },
    { "the Lost Levels with -uncut", "lost", 1, 1, 1, 1, TUREL "retreat " UNDERCITY "kain3 seal lost-music " PROTO_FILES },
    { "-uncut, no builder can make its files", "", 1, 1, 1, 0,
        FORGES DISC_WAYS KAIN2 TUREL "retreat pipe-views " UNDERCITY "kain3 ending lost-music maps " PROTO_FILES },
    { "-uncut without the prototypes", "", 1, 1, 0, 1, FORGES "tower " KAIN2 TUREL "retreat pipe-views citadel last-rush kain3 seal ending lost-music maps forge-music solved-music " },
    { "April's areas with -uncut", APRIL, 1, 1, 1, 1, TUREL "retreat kain3 seal lost-music " PROTO_FILES },
    { "-uncut, the third Kain fight is refused", "", 1, 1, 1, NO_FIGHT,
        FORGES DISC_WAYS KAIN2 TUREL "retreat pipe-views " UNDERCITY "kain3 ending lost-music maps " PROTO_FILES },
    { "-uncut, the Pinnacle is refused", "", 1, 1, 1, NO_PINNACLE,
        FORGES DISC_WAYS KAIN2 TUREL "retreat pipe-views " UNDERCITY "kain3 seal ending lost-music maps " PROTO_FILES },
    { "the E3 demo", E3_AREAS, 1, 0, 1, 1, "" },
    { "the E3 demo with -uncut", E3_AREAS, 1, 1, 1, 1, TUREL "retreat kain3 seal lost-music " PROTO_FILES },
    { "an old conversion of the E3 demo", E3_AREAS, 1, 0, 1, OLD_DEMO, "" },
};

#define FIRST_FILE      "\\kain2\\object\\first\\first.drm"
#define LOST_FILE       "\\kain2\\object\\second\\second.drm"
#define THEME_FILE      "\\kain2\\object\\third\\third.drm"
#define BRIDGE_FILE     "\\kain2\\area\\treat\\bin\\treat14.drm"
#define NEST_FILE       "\\kain2\\area\\cathy\\bin\\cathy55.drm"
#define DOOR_FILE       "\\kain2\\area\\treat\\bin\\treat11.drm"
#define REED_ROOM(file) "\\kain2\\area\\cathy\\bin\\" file     /* what the reed changes after the pipes */
#define LAST_FILE       "\\kain2\\object\\last\\last.drm"
#define WAITS           "\\kain2\\area\\retreat\\bin\\retreat3.drm"
#define WAITS_TOO       "\\kain2\\area\\retreat\\bin\\retreat6.drm"

static const struct
{
    const char *what, *path;
    int onDisc;
    const char *folders;        /* the folders that have it: LOST_FOLDER, EDIT, UNCUT, SUNLIGHT, VISION, MODS, and CHOSEN for the chosen maps */
    char from[COUNT(starts) + 1];       /* where the game gets it, for each start */
} cases[] =
{
    { "a room that the disc lacks", MRLOCK "mrlock12.drm", 0, "l", "-l-lllllll-l-" },
    { "a room that the disc has", MRLOCK "mrlock1.drm", 1, "l", "ddddddddddddd" },
    { "the pictures of a room that the disc has", MRLOCK "mrlock1.crm", 1, "l", "ddddddddddddd" },
    { "a starting place that the disc also has", "\\kain2\\area\\city\\bin\\city4.drm", 1, "l", "dddlldddddddd" },
    { "an object", "\\kain2\\object\\grate\\grate.drm", 0, "l", "-l-lllllll-l-" },
    { "the player's edit of a room that the disc has", MRLOCK "mrlock2.drm", 1, "le", "dddeedddddddd" },
    { "a room of the disc that -uncut changes", "\\kain2\\area\\aluka\\bin\\aluka47.drm", 1, "u", "dudduuuuuudud" },
    { "the pictures of a chosen room that -uncut changes", "\\kain2\\area\\aluka\\bin\\aluka14.crm", 1, "uc", "dudduuucuuccd" },
    { "an object of a chosen room that -uncut and the Lost Levels have too", "\\kain2\\object\\funnel\\funnel.drm", 0, "ulc", "-u-luuuuuucc-" },
    { "a room of the disc in the mods folder", MRLOCK "mrlock7.drm", 1, "lm", "mmmmmmmmmmmmm" },
    { "the Lost Levels' forge, whose pictures move for -uncut", "\\kain2\\area\\forge\\bin\\forge6.drm", 0, "ls", "-l-lllllll-l-" },
    { "a vision, which is only for a builder", "\\kain2\\area\\movie\\bin\\movie4.drm", 0, "v", "-------------" },
    { "a voice of a dub, which the game opens by itself", "\\voices\\de\\FEMALE10.OGG", 0, "l", "-------------" },
    { "a text of a voice, which the game opens by itself", "\\text\\de\\FEMALE10.TXT", 0, "l", "-------------" },
    { "a file of the builders that come first", FIRST_FILE, 0, "ulem", "mbbebubbbbmbm" },
    { "a file of the Lost Levels' builders", LOST_FILE, 0, "lem", "mbmebebbbbmbm" },
    { "a room of the Retreat that the third Kain fight changes", WAITS, 0, "l", "-f-lflffbf-f-" },
    { "a room that waits for the fight, which leaves it", WAITS_TOO, 0, "l", "-b-lblbbbb-b-" },
    { "the room of the door that opens after the fight. Without the fight it has no door", DOOR_FILE, 0, "l", "-a-lalaaba-a-" },
    { "a theme that the player has too", THEME_FILE, 0, "m", "mmmmmmmmmmmmm" },
    { "an object of April that the player has too", UNCUT_MORLOCK_DRM, 0, "m", "mmmmmmmmmmmmm" },
    { "an object of April", LAST_FILE, 0, "", "-bb-b--bbb-b-" },
    { "the Spirit Glyph's relic, which waits for the way with its altar", UNCUT_ISPIRIT_DRM, 0, "", "-bb-----bb---" },
    { "its picture", UNCUT_ISPIRIT_CRM, 0, "", "-bb-----bb---" },
    { "a room that lends its directory", "\\kain2\\area\\pillars\\bin\\pillars6.drm", 1, "", "ddddddddddddd" },
    { "a room that lends it to two rooms", "\\kain2\\area\\nightb\\bin\\nightb11.drm", 1, "", "ddddddddddddd" },
    { "the room that lends it to the Sound Glyph's", "\\kain2\\area\\soundg\\bin\\soundg3.drm", 1, "", "ddddddddddddd" },
    { "the room that lends it to the Sunlight Glyph's", "\\kain2\\area\\cathy\\bin\\cathy72.drm", 1, "", "ddddddddddddd" },
    { "the room that lends it to the Sound Forge's", "\\kain2\\area\\cathy\\bin\\cathy42.drm", 1, "", "ddddddddddddd" },
    { "the room that lends it to the Undercity's", "\\kain2\\area\\city\\bin\\city11.drm", 1, "", "ddddddddddddd" },
    { "the bridge, which the way over it changes after another builder", BRIDGE_FILE, 0, "l", "-p-lpnbbpb-b-" },
    { "Zephon's room, which it changes too", NEST_FILE, 1, "m", "mpbmpmmmpbmmm" },
    { "the reed's room, which has the ring before that", REED_ROOM("cathy65.drm"), 1, "", "drrdddddrrddd" },
    { "its pictures", REED_ROOM("cathy65.crm"), 1, "", "drrdddddrrddd" },
    { "the fans' room, which has a pipe before that, and vampires after it", REED_ROOM("cathy19.drm"), 1, "", "dhrdhdhdhhddd" },
    { "a room with a pipe and with vampires", REED_ROOM("cathy38.drm"), 1, "", "dhbdhdhdhhddd" },
    { "the fans' pictures", REED_ROOM("cathy19.crm"), 1, "", "drrdddddrrddd" },
    { "the pictures of a room that shows both", REED_ROOM("cathy21.crm"), 1, "", "drrdddddrrddd" },
};

/* the new rooms, whose directory each one borrows, and the builder that makes them */
static const struct { const char *unit, *source, *builder; } borrowed[] =
{
    { "huba12", "aluka47", "fire-forge" }, { "pillars7", "pillars6", "pillars" }, { "adda1", "nightb11", "smokestack" },
    { "adda2", "nightb11", "smokestack" }, { "nightb7", "nightb11", "smokestack" }, { "soundg1", "soundg3", "sound-glyph" }, { "soundg2", "soundg3", "sound-glyph" },
    { "train10", "cathy72", "sunlight-glyph" }, { "fill5", "cathy72", "sunlight-glyph" }, { "cathy43", "cathy42", "sound-forge" },
    { "cathy44", "cathy42", "sound-forge" }, { "city12", "city11", "undercity" }, { "city16", "city11", "undercity" },
    { "cathy56", "cathy55", "pinnacle" }, { "cathy63", "cathy55", "pinnacle" }, { "view1", "cathy55", "pipe-views" }, { "view7", "cathy55", "pipe-views" },
    { "end1", "cathy55", "ending" }, { "end13", "cathy55", "ending" }
};

/* small files in the mods folder, each with its number in 3 bytes, for the start with the most files of its own. Their paths have a length that no other file has, so no hash is the same */
#define MANY_FILES  5000
#define MANY_START  1

PortSettings port_settings;

static int now;             /* the start */
static char root[] = "/tmp/lost_rooms.XXXXXX";
static unsigned char disc[SECTORS][SECTOR];

/* --- the disc: one directory for each room or object, then the files, a sector each --- */

static void put32(int at, long v)
{
    memcpy((unsigned char *)disc + at, &v, 4);
}

static void put_directory(int dir, const char *path, int list, int file)
{
    char unit[16];

    snprintf(unit, sizeof(unit), "%s", strrchr(path, '\\') + 1);
    *strchr(unit, '.') = '\0';
    put32(HEAD + dir * 8, (LOAD_HashUnit(unit) & 0xFFFF) | (1 << 16));
    put32(HEAD + dir * 8 + 4, list);
    put32(list, 1);
    put32(list + HEAD, LOAD_HashName((char *)path));
    put32(list + HEAD + 4, 4);
    put32(list + HEAD + 8, file);
}

static void make_disc(void)
{
    int i, dirs = 0, file = (2 + COUNT(cases)) * SECTOR;

    for (i = 0; i < COUNT(cases); i++, file += SECTOR)
    {
        if (cases[i].onDisc)
        {
            put_directory(dirs++, cases[i].path, (1 + i) * SECTOR, file);
            put32(file, DISC);
        }
    }

    CHECK(file <= (int)sizeof(disc));
    put32(0, dirs);
}

int port_cd_image_sectors(void) { return BIGFILE + SECTORS; }

int port_cd_read_data(int lba, unsigned char *out)
{
    CHECK((lba >= BIGFILE) && (lba < BIGFILE + SECTORS));
    memcpy(out, disc[lba - BIGFILE], SECTOR);
    return 1;
}

CdlFILE *__wrap_CdSearchFile(CdlFILE *fp, char *name)
{
    (void)name;
    CdIntToPos(BIGFILE, &fp->pos);
    return fp;
}

/* the loader itself: it has read no directory yet */
void __wrap_LOAD_InitCdLoader_psx(char *bigFile, char *voiceFile) { (void)bigFile, (void)voiceFile; }
BigFileEntry *__wrap_LOAD_GetBigFileEntryByHash_psx(long hash) { (void)hash; return NULL; }

/* --- the settings and the prototypes' discs. The name of a disc's image is its number --- */

const char *port_arg(const char *name) { return (strcmp(name, "-earlierareas") == 0) ? starts[now].areas : NULL; }
int port_has_flag(const char *name) { return starts[now].uncut && (strcmp(name, "-uncut") == 0); }
int __wrap_lost_levels_ready(void) { return starts[now].lostReady; }
int mod_folders_list(FolderMod *out, int max) { (void)out, (void)max; return 0; }
int e3_levels_ready(void) { return starts[now].made != OLD_DEMO; }
void proto_areas_folder(const char *date, char *out, size_t size) { (void)date; snprintf(out, size, "%s\\chosen", root); }

/* the disc comes before a prototype's objects, but not before those of the demo */
int proto_areas_read(const char *date, ProtoAreasUnit unit, ProtoAreasFile file, void *ctx)
{
    int i, demo = strcmp(date, E3_AREAS) == 0;

    (void)unit;
    CHECK(demo || (strcmp(date, APRIL) == 0));

    for (i = 0; (file != NULL) && (i < COUNT(cases)); i++)
    {
        if (strchr(cases[i].folders, CHOSEN) != NULL)
        {
            file(ctx, cases[i].path, 1, 0, !demo && (strstr(cases[i].path, "\\object\\") != NULL));
        }
    }

    return 1;
}

int proto_disc_locate(ProtoDisc disc, char *out, size_t size, char *problem, size_t problemSize)
{
    snprintf(out, size, "%d", disc);
    snprintf(problem, problemSize, "not here");
    return starts[now].discs;
}

ProtoDisc proto_disc_by_date(const char *date)
{
    return (strcmp(date, APRIL) == 0) ? PROTO_DISC_APRIL : (strcmp(date, FEBRUARY) == 0) ? PROTO_DISC_FEBRUARY : PROTO_DISC_COUNT;
}

unsigned char *proto_disc_read(const char *image, const char *path, long *size)
{
    unsigned char *data = malloc(1);

    (void)path;
    CHECK((data != NULL) && starts[now].discs);
    *size = 1;
    data[0] = image[0];

    return data;
}

/* --- the builders --- */

static char called[600], reports[600];

/* where a reader that looks in the places of `order` finds file `i` */
static int found_in(const char *order, int i)
{
    for (; *order != '\0'; order++)
    {
        if ((*order == DISC) ? cases[i].onDisc : (strchr(cases[i].folders, *order) != NULL))
        {
            return *order;
        }
    }

    return NOWHERE;
}

static int origin(unsigned char *data)
{
    int from = (data != NULL) ? data[0] : NOWHERE;

    free(data);

    return from;
}

static int makes(const char *name)
{
    int made = starts[now].made;

    return (made > 1) ? (strcmp(name, (made == NO_FIGHT) ? "kain3" : "pinnacle") != 0) : made;
}

/* `adds` is the file that it makes. Each file that it can ask for comes from the first place in `order` that has it */
static int build(const char *name, UncutReadFile read, const char *order, UncutAddFile add, const char *adds, void *ctx,
    char *report, size_t size)
{
    static const unsigned char mark[] = { BUILT };
    int i;

    strcat(strcat(called, name), " ");
    scenario = name;

    for (i = 0; (read != NULL) && (i < COUNT(cases)); i++)
    {
        long length;

        CHECK(origin(read(ctx, cases[i].path, &length)) == found_in(order, i));
    }

    if (makes(name) && (add != NULL))
    {
        add(ctx, adds, mark, sizeof(mark));
    }

    if (report != NULL)
    {
        snprintf(report, size, "%s %s", name, makes(name) ? "made" : "refused");
        strcat(strcat(reports, report), "\n");
    }

    return makes(name);
}

#define BUILDER(function, name, order, adds) \
    int function(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size) \
    { \
        return build(name, read, order, add, adds, ctx, report, size); \
    }

BUILDER(uncut_sunlight_forge, "sunlight-forge", "sd", FIRST_FILE)
BUILDER(uncut_water_forge, "water-forge", "u", FIRST_FILE)
BUILDER(uncut_kain2, "kain2", "d", FIRST_FILE)
BUILDER(uncut_guard_scene, "tomb-guard", "d", FIRST_FILE)
BUILDER(uncut_turel_scene, "turel", "ld", FIRST_FILE)
BUILDER(uncut_priestess_object, "priestess", "ld", FIRST_FILE)
BUILDER(uncut_forge_music, "forge-music", "d", THEME_FILE)
BUILDER(uncut_solved_music, "solved-music", "d", THEME_FILE)

static void add_mark(UncutAddFile add, const char *path, int from, void *ctx)
{
    const unsigned char mark[] = { (unsigned char)from };

    add(ctx, path, mark, sizeof(mark));
}

/* it also names the music of the bridge, which counts when the way to the Retreat did not make that room */
void uncut_lost_music(UncutReadFile read, UncutAddFile add)
{
    build("lost-music", read, "el", add, LOST_FILE, NULL, NULL, 0);
    add_mark(add, BRIDGE_FILE, MUSIC, NULL);
}

static int waiting[COUNT(cases)];       /* what the ways made of a file that waits for the last of them */

static int views_made, end_made;

/* They read the rooms with the changes of the ways before, and then the places of `order` */
static void reads_changed(UncutReadFile read, void *ctx, const char *order)
{
    int i;

    for (i = 0; i < COUNT(cases); i++)
    {
        int built = starts[now].made && ((strcmp(cases[i].path, FIRST_FILE) == 0) || (strcmp(cases[i].path, LOST_FILE) == 0));
        long length;

        CHECK(origin(read(ctx, cases[i].path, &length)) == (waiting[i] ? waiting[i] : built ? BUILT : found_in(order, i)));
    }
}

int uncut_pipe_views(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    reads_changed(read, ctx, "ud");

    return views_made = build("pipe-views", NULL, "", add, LOST_FILE, ctx, report, size);
}

/* it has also rooms that only the Lost Levels have */
int uncut_ending(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    reads_changed(read, ctx, "udel");

    return end_made = build("ending", NULL, "", add, LOST_FILE, ctx, report, size);
}

int ending_made(void) { return end_made; }
void ending_room_name(int i, char *name, size_t size) { snprintf(name, size, "end%d", i + 1); }
int pipe_views_made(void) { return views_made; }
void pipe_view_name(int room, char *name, size_t size) { snprintf(name, size, "view%d", room + 1); }

static int ways_made[UNCUT_WAYS];

int uncut_way_made(UncutWay way)
{
    return ways_made[way];
}

int uncut_way(UncutWay way, RouteRead read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    static const char *const name[UNCUT_WAYS] =
    {
        [WAY_SMOKESTACK] = "smokestack", [WAY_UNDERCITY] = "undercity", [WAY_CITADEL] = "citadel", [WAY_SPIRIT_FORGE] = "spirit-forge", [WAY_FIRE_FORGE] = "fire-forge",
        [WAY_SOUND_GLYPH] = "sound-glyph", [WAY_SUNLIGHT_GLYPH] = "sunlight-glyph", [WAY_FORCE_GLYPH] = "force-glyph",
        [WAY_SOUND_FORGE] = "sound-forge", [WAY_PILLARS] = "pillars", [WAY_RETREAT] = "retreat", [WAY_KAIN3] = "kain3", [WAY_RETREAT_SEAL] = "seal",
        [WAY_CATHEDRAL] = "cathedral", [WAY_REED] = "reed", [WAY_PINNACLE] = "pinnacle", [WAY_LAST_RUSH] = "last-rush", [WAY_TOWER] = "tower"
    };
    /* the files that wait until all ways have run, and what each way makes of them */
    static const struct { UncutWay way; const char *path; int from; } changes[] =
    {
        { WAY_PILLARS, NEST_FILE, BUILT }, { WAY_RETREAT, WAITS, BUILT }, { WAY_RETREAT, WAITS_TOO, BUILT }, { WAY_RETREAT, BRIDGE_FILE, BUILT }, { WAY_RETREAT, DOOR_FILE, BUILT },
        { WAY_KAIN3, WAITS, FIGHT }, { WAY_RETREAT_SEAL, DOOR_FILE, DOOR }, { WAY_PINNACLE, BRIDGE_FILE, BRIDGE }, { WAY_PINNACLE, NEST_FILE, BRIDGE },
        { WAY_CATHEDRAL, REED_ROOM("cathy65.drm"), BUILT }, { WAY_CATHEDRAL, REED_ROOM("cathy65.crm"), BUILT }, { WAY_CATHEDRAL, REED_ROOM("cathy19.drm"), BUILT },
        { WAY_CATHEDRAL, REED_ROOM("cathy19.crm"), BUILT }, { WAY_CATHEDRAL, REED_ROOM("cathy21.crm"), BUILT },
        { WAY_REED, REED_ROOM("cathy65.drm"), REED }, { WAY_REED, REED_ROOM("cathy65.crm"), REED }, { WAY_REED, REED_ROOM("cathy19.drm"), REED },
        { WAY_REED, REED_ROOM("cathy19.crm"), REED }, { WAY_REED, REED_ROOM("cathy21.crm"), REED },
        { WAY_CATHEDRAL, REED_ROOM("cathy38.drm"), BUILT }, { WAY_LAST_RUSH, REED_ROOM("cathy38.drm"), HUNT }, { WAY_LAST_RUSH, REED_ROOM("cathy19.drm"), HUNT }
    };
    int alone = (way == WAY_RETREAT) || (way == WAY_KAIN3) || (way == WAY_RETREAT_SEAL) || (way == WAY_CITADEL) || (way == WAY_LAST_RUSH);
    int lost = alone || (way == WAY_UNDERCITY) || (way == WAY_SPIRIT_FORGE) || (way == WAY_FIRE_FORGE) || (way == WAY_PINNACLE);
    int i, k, made = build(name[way], NULL, "", add, lost ? LOST_FILE : FIRST_FILE, ctx, report, size);

    for (i = 0; i < COUNT(cases); i++)
    {
        const char *path = cases[i].path;
        long length;

        CHECK(origin(read(ctx, NULL, path, &length)) == (waiting[i] ? waiting[i] : found_in("delv", i)));
        CHECK(origin(read(ctx, LOST, path, &length)) == found_in("elv", i));

        if (!alone && (way != WAY_TOWER))         /* those six start without the prototypes' discs */
        {
            CHECK(origin(read(ctx, APRIL, path, &length)) == '0' + PROTO_DISC_APRIL);
            CHECK(origin(read(ctx, FEBRUARY, path, &length)) == '0' + PROTO_DISC_FEBRUARY);
        }
    }

    ways_made[way] = made;

    for (i = 0; made && (i < COUNT(changes)); i++)
    {
        if (changes[i].way == way)
        {
            add_mark(add, changes[i].path, changes[i].from, ctx);

            for (k = 0; k < COUNT(cases); k++)
            {
                waiting[k] = (strcmp(cases[k].path, changes[i].path) == 0) ? changes[i].from : waiting[k];
            }
        }
    }

    return made;
}

static int build_from(int proto, const char *name, UncutReadFile read, UncutReadFile readProto, UncutAddFile add, const char *adds,
    void *ctx, char *report, size_t size)
{
    long length;
    int made = build(name, read, "d", add, adds, ctx, report, size);

    CHECK(origin(readProto(ctx, LAST_FILE, &length)) == '0' + proto);

    return made;
}

#define PROTO_BUILDER(function, proto, name, adds) \
    int function(UncutReadFile read, UncutReadFile readProto, UncutAddFile add, void *ctx, char *report, size_t size) \
    { \
        return build_from(proto, name, read, readProto, add, adds, ctx, report, size); \
    }

PROTO_BUILDER(uncut_boss_music, PROTO_DISC_MAY, "boss-music", THEME_FILE)
PROTO_BUILDER(uncut_glyph_music, PROTO_DISC_MAY, "glyph-music", THEME_FILE)
PROTO_BUILDER(uncut_spirit_cast_anim, PROTO_DISC_APRIL, "cast", LAST_FILE)
PROTO_BUILDER(uncut_monster_clip, PROTO_DISC_APRIL, "morlock", LAST_FILE)
PROTO_BUILDER(uncut_worshipper_clip, PROTO_DISC_APRIL, "worshipper", LAST_FILE)
PROTO_BUILDER(uncut_reaver_icons, PROTO_DISC_APRIL, "icons", LAST_FILE)
PROTO_BUILDER(uncut_ramp_clips, PROTO_DISC_APRIL, "ramps", LAST_FILE)
PROTO_BUILDER(uncut_spirit_sparks, PROTO_DISC_APRIL, "sparks", LAST_FILE)

/* The Remaster is there for some starts. The relic gets its picture then */
static int has_remaster(void) { return starts[now].made == 1; }

int __wrap_lost_levels_find_remaster(char *out, size_t size)
{
    snprintf(out, size, "remaster");
    return has_remaster();
}

unsigned char *port_bc7_read(const char *path, int width, int height)
{
    CHECK(has_remaster() && (strcmp(path, "remaster\\TEX\\GSPIRIT_1_D.DDS") == 0) && (width == SPIRIT_SKIN_SIDE) && (height == SPIRIT_SKIN_SIDE));
    return malloc(1);
}

int uncut_spirit_relic(UncutReadFile read, UncutReadFile readProto, UncutAddFile add, void *ctx, const unsigned char *skin, char *report, size_t size)
{
    int i, made = build_from(PROTO_DISC_APRIL, "relic", read, readProto, add, UNCUT_ISPIRIT_DRM, ctx, report, size);

    CHECK((skin != NULL) == has_remaster());

    if (made)
    {
        add_mark(add, UNCUT_ISPIRIT_CRM, BUILT, ctx);
    }

    for (i = 0; i < COUNT(cases); i++)
    {
        waiting[i] = (made && (strncmp(cases[i].path, UNCUT_ISPIRIT_DRM, strlen(UNCUT_ISPIRIT_DRM) - 4) == 0)) ? BUILT : waiting[i];
    }

    return made;
}

int uncut_new_ids(const char *path, unsigned char *data, long size) { (void)path, (void)data, (void)size; return 0; }
void uncut_map_files_add(const char *path, const unsigned char *data, long size) { (void)path, (void)data, (void)size; }
int uncut_map_files_write(char *report, size_t size) { return build("maps", NULL, "", NULL, NULL, NULL, report, size); }

static int pictures_made;

/* It reads the disc before the game does: each file that is there, and no other one */
int port_achievement_pictures(UncutReadFile readMain, UncutReadFile readServed, unsigned char *rgba)
{
    int i;

    (void)rgba;
    pictures_made++;
    CHECK((readServed != NULL) == (starts[now].uncut != 0));

    for (i = 0; i < COUNT(cases); i++)
    {
        long size = 0;
        unsigned char *data = readMain(NULL, cases[i].path, &size);

        CHECK((data != NULL) == (cases[i].onDisc != 0));
        CHECK((data == NULL) || ((size == 4) && (data[0] == DISC)));
        free(data);

        if (readServed == NULL)
        {
            continue;
        }

        data = readServed(NULL, cases[i].path, &size);
        CHECK((data != NULL) == (port_mod_has_file(cases[i].path) != 0));
        CHECK((data == NULL) || ((data[0] == port_mod_file_data(cases[i].path, &size)[0]) && (data != port_mod_file_data(cases[i].path, &size))));
        free(data);
    }

    return 0;
}

/* --- the game folder --- */

static const char *folder_of(int from)
{
    return (from == LOST_FOLDER) ? "lost" : (from == EDIT) ? "lost/mods" : (from == UNCUT) ? "lost/uncut" :
        (from == SUNLIGHT) ? "lost/sunlight" : (from == VISION) ? "lost/movie" : (from == CHOSEN) ? "chosen" : "mods";
}

static void make_folder(void)
{
    char file[300], command[400], *c;
    const char *from;
    FILE *f;
    int i;

    CHECK(mkdtemp(root) != NULL);

    for (i = 0; i < COUNT(cases); i++)
    {
        for (from = cases[i].folders; *from != '\0'; from++)
        {
            snprintf(file, sizeof(file), "%s/%s%s", root, folder_of(*from),
                ((*from == SUNLIGHT) || (*from == VISION)) ? strrchr(cases[i].path, '\\') : cases[i].path);

            for (c = file; *c != '\0'; c++)
            {
                *c = (*c == '\\') ? '/' : *c;
            }

            snprintf(command, sizeof(command), "mkdir -p $(dirname %s)", file);
            CHECK(system(command) == 0);
            CHECK((f = fopen(file, "wb")) != NULL);
            fputc(*from, f);
            fclose(f);
        }
    }
}

static void make_many_files(void)
{
    char text[64];
    FILE *f;
    int i;

    snprintf(text, sizeof(text), "mkdir -p %s/mods/many", root);
    CHECK(system(text) == 0);

    for (i = 0; i < MANY_FILES; i++)
    {
        snprintf(text, sizeof(text), "%s/mods/many/%04d.bin", root, i);
        CHECK((f = fopen(text, "wb")) != NULL);
        CHECK(fwrite(&i, 3, 1, f) == 1);
        fclose(f);
    }
}

/* a sector of the bigfile as the game gets it */
static const unsigned char *sector(long pos)
{
    const unsigned char *data = port_mod_sector(BIGFILE + pos / SECTOR);

    return (data != NULL) ? data : disc[pos / SECTOR];
}

static long get32(const unsigned char *at)
{
    long v;

    memcpy(&v, at, 4);

    return v;
}

/* the file as the game finds it: by its hash, then its first sector */
static int loaded_from(const char *path)
{
    BigFileEntry *entry = LOAD_GetBigFileEntryByHash(LOAD_HashName((char *)path));

    return (entry != NULL) ? sector(entry->filePos)[0] : NOWHERE;
}

/* how many of the small files the game does not have, as one word each */
static int lost_files(void)
{
    int i, lost = 0;

    for (i = 0; i < MANY_FILES; i++)
    {
        const unsigned char *data;
        char path[16];
        long size;

        snprintf(path, sizeof(path), "\\many\\%04d.bin", i);
        data = port_mod_file_data(path, &size);
        lost += (data == NULL) || (size != sizeof(i)) || (memcmp(data, &i, sizeof(i)) != 0);
    }

    return lost;
}

/* the directory of `unit` has the one file of `source`, or there is none */
static int borrows(const char *unit, const char *source)
{
    unsigned char head[SECTOR];
    int i;

    memcpy(head, disc[0], SECTOR);
    port_mod_patch_sector(BIGFILE, head);

    for (i = 0; i < get32(head); i++)
    {
        if ((short)get32(head + HEAD + i * 8) == (short)LOAD_HashUnit((char *)unit))
        {
            const unsigned char *list = sector(get32(head + HEAD + i * 8 + 4));
            char path[64];

            snprintf(path, sizeof(path), "\\kain2\\area\\%.*s\\bin\\%s.drm", (int)strcspn(source, "0123456789"), source, source);
            CHECK(get32(list + HEAD) == LOAD_HashName(path));
            CHECK((get32(list) == 1) && ((get32(head + HEAD + i * 8) >> 16) == 1));
            return 1;
        }
    }

    return 0;
}

/* each report is the end of one line of -uncut in the log */
static void check_log(const char *file)
{
    static const char *const waits[] =
    {
        "-uncut's ways between the areas replaces " WAITS, "-uncut's ways between the areas replaces " WAITS_TOO,
        "-uncut's ways between the areas replaces " BRIDGE_FILE, "-uncut's ways between the areas replaces " DOOR_FILE
    };
    static char text[1000000];
    char *report, *line, *next;
    size_t length;
    int i;
    FILE *f = fopen(file, "rb");

    CHECK(f != NULL);
    length = fread(text, 1, sizeof(text), f);
    CHECK(length < sizeof(text));
    text[length] = '\0';
    fclose(f);

    for (i = 0; i < COUNT(waits); i++)
    {
        line = strstr(text, waits[i]);
        CHECK((line != NULL) == (strstr(starts[now].builders, "retreat") && starts[now].made));
        CHECK((line == NULL) || (strstr(line + 1, waits[i]) == NULL));      /* it goes to the game one time */
    }

    for (report = strtok_r(reports, "\n", &next); report != NULL; report = strtok_r(NULL, "\n", &next))
    {
        char end[64];

        scenario = report;
        snprintf(end, sizeof(end), "%s\n", report);
        CHECK((line = strstr(text, end)) != NULL);
        CHECK(strstr(line + 1, end) == NULL);

        while ((line > text) && (line[-1] != '\n'))
        {
            line--;
        }

        CHECK(strncmp(line, "[rewraithed] -uncut: ", 21) == 0);
    }
}

static int start(void)
{
    char log[64];
    int i, lost, faults = 0;

    if (now == MANY_START)
    {
        make_many_files();
    }

    snprintf(log, sizeof(log), "%s/log", root);
    CHECK(freopen(log, "wb", stdout) != NULL);
    LOAD_InitCdLoader("\\BIGFILE.DAT;1", "\\VOICE.XA;1");
    fflush(stdout);
    scenario = starts[now].what;
    CHECK(pictures_made == PORT_RETAIL);

    if (strcmp(called, starts[now].builders) != 0)
    {
        fprintf(stderr, "%s %s: the builders are %s, not %s\n", VARIANT, scenario, called, starts[now].builders);
        faults++;
    }

    CHECK(loaded_from("\\movie\\movie4.drm") == NOWHERE);        /* a vision by its place in the lost folder */

    for (i = 0; i < COUNT(cases); i++)
    {
        int expected = cases[i].from[now], from = loaded_from(cases[i].path);

        if (from != expected)
        {
            fprintf(stderr, "%s %s: %s: from '%c', not '%c'\n", VARIANT, scenario, cases[i].what, from, expected);
            faults++;
        }
    }

    if ((now == MANY_START) && ((lost = lost_files()) != 0))
    {
        fprintf(stderr, "%s %s: %d of %d files are lost\n", VARIANT, scenario, lost, MANY_FILES);
        faults++;
    }

    for (i = 0; i < COUNT(borrowed); i++)
    {
        int expected = makes(borrowed[i].builder) && (strstr(starts[now].builders, borrowed[i].builder) != NULL);

        CHECK(borrows(borrowed[i].unit, borrowed[i].source) == expected);
    }

    check_log(log);

    return faults;
}

int main(void)
{
    char text[300];
    int status, faults = 0;
    ssize_t n;

    scenario = "lost rooms";
    make_disc();
    make_folder();

    /* the folder of the game is that of the AppImage */
    n = readlink("/proc/self/exe", text, sizeof(text) - 1);
    CHECK(n > 0);
    text[n] = '\0';
    *strrchr(text, '/') = '\0';
    setenv("APPDIR", text, 1);
    snprintf(text, sizeof(text), "%s/Rewraithed", root);
    setenv("APPIMAGE", text, 1);

    for (now = 0; now < COUNT(starts); now++)
    {
        pid_t child = fork();

        if (child == 0)
        {
            _exit(start() != 0);
        }

        CHECK((waitpid(child, &status, 0) == child) && WIFEXITED(status));
        faults += WEXITSTATUS(status);
        snprintf(text, sizeof(text), "rm -rf %s/mods/many", root);
        CHECK(system(text) == 0);
    }

    snprintf(text, sizeof(text), "rm -rf %s", root);
    CHECK(system(text) == 0);

    return faults != 0;
}
