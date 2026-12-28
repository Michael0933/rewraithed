/*
 * The port's own achievements: the list, what unlocks a row, and the file that keeps
 * them. The menus show it (achievement_menu.c).
 *
 *  - Most rows look at what a save has: the variables of the events, Raziel's abilities,
 *    and the pieces of health and energy that are gone. So a loaded save unlocks them.
 *  - The challenges look at the monsters and at Raziel in each frame. No save has them.
 *  - A row stays unlocked, also in a new game. Retail and -uncut each have a file, beside
 *    the memory card, with one ID on each line.
 *
 * Nothing unlocks after a cheat code. The same is true of a session that starts elsewhere
 * or with what a row asks for (port_achievement_list_off).
 *
 * Called from GAMELOOP_Process (cutscene_hooks.c) and process_cheat_codes (DEBUG.c, fixup).
 */
#include "common.h"
#include "achievement_list.h"
#include "settings.h"
#include "uncut_possession.h"
#include "Game/INSTANCE.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern GameTracker gameTrackerX;

int port_has_flag(const char *name);            /* pc_main.c */
const char *port_arg(const char *name);
void port_exe_folder(char *out, size_t size);   /* port/src/native */
int port_replace_file(const char *from, const char *to);
void port_osd_note(const char *fmt, ...);       /* osd.c */
int port_osd_showing(void);
void *port_ra_raziel(void);                     /* fixup: RAZIEL.c's static Raziel */

/* --- the list --- */

/* the rooms whose events the list reads, by stream unit ID */
enum
{
    ADD6 = 390, ALUKA6 = 21388, ALUKA43 = 21425, ALUKA47 = 21429, BOSS2 = 6738, CATHY8 = -4791,
    CATHY36 = -4763, CATHY55 = -4744, CATHY58 = -4741, CATHY62 = -4737, CHRONO1 = -23395,
    CHRONO3 = -23393, CHRONO5 = -23391, CHRONO7 = -23389, CHRONO9 = -23387, CHRONO11 = -23385,
    CHRONO13 = -23383, CHRONO17 = -23379, CITY6 = 3410, CITY9 = 3413, CITYOUT3 = 21858,
    CITYOUT5 = 21860, CLFPIL3 = 15047, CLIFF1 = 18513, FILL1 = 1869, FILL3 = 1871, HUBA6 = 7002,
    HUBA8 = 7004, HUBA12 = 7008, HUBB4 = 7032, MRLOCK2 = -10926, MRLOCK6 = -10922, NIGHTA1 = -27823,
    NIGHTA4 = -27820, ORACLE1 = -26875, ORACLE10 = -26866, ORACLE13 = -26863, OUT1 = 992,
    OUT10 = 1001, PILLARS1 = 31442, PILLARS9 = 31450, SKINNR9 = 21001, STONE1 = 6440,
    STONE15 = 6454, TOMB1 = -1703, TRAIN9 = 1534, UNDER3 = -9232, UNDRCT3 = -29849,
    UNDRCT5 = -29847, UNDRCT12 = -29840, UNDRCT17 = -29835
};

/* the rows, in the order of the menu, then the parts of ROW_BODY4, which only the file has.
 * The five ways of ROW_K_ALL and the four parts stay side by side (all_unlocked). */
enum
{
    ROW_FLESH, ROW_PILLARS, ROW_NECROPOLIS, ROW_MELCHIAH, ROW_KAIN, ROW_CATHEDRAL, ROW_ZEPHON,
    ROW_TOMB, ROW_GUARD, ROW_RAHAB, ROW_DUMAHIM, ROW_DUMAH, ROW_ORACLE, ROW_VISIONS, ROW_END,
    ROW_LAKE, ROW_STRONGHOLD, ROW_RETREAT, ROW_LIGHTHOUSE, ROW_CITADEL, ROW_DRAIN, ROW_WIND,
    ROW_LENSES, ROW_GATE2, ROW_GATES, ROW_MERCY,
    ROW_FORCE, ROW_STONE, ROW_SOUND, ROW_WATER, ROW_FIRE, ROW_SUN, ROW_GLYPHS, ROW_REAVER6,
    ROW_HEALTH5, ROW_HEALTH15, ROW_ENERGY,
    ROW_K_STAKE, ROW_K_FIRE, ROW_K_SUN, ROW_K_WATER, ROW_K_STONE, ROW_K_ALL, ROW_K_GLYPH3,
    ROW_K_BLADE10, ROW_BODY1, ROW_BODY4,
    ROW_U_SMOKE, ROW_U_TUREL, ROW_U_UNDER, ROW_U_PRIESTESS, ROW_U_ARENA, ROW_U_ORDER, ROW_U_SPIRIT,
    ROW_U_GLYPHS, ROW_U_R3, ROW_U_R4, ROW_U_R5, ROW_U_R7, ROW_U_R8, ROW_U_REAVERS, ROW_U_POSSESS,
    ROW_U_AGONY, ROW_U_SHATTER,
    ROW_BODY_MELCHIAH, ROW_BODY_ZEPHON, ROW_BODY_RAHAB, ROW_BODY_DUMAH,
    ROW_COUNT
};

enum { SHOWN, HIDDEN };
enum { RETAIL = 1, UNCUT = 2, BOTH = RETAIL | UNCUT, PART = 4 };

typedef struct
{
    short unit;
    unsigned char event, variable;
    short least;
} EventVariable;

/* A row needs all that it names. One that names nothing is a challenge. */
typedef struct
{
    const char *id, *title, *text;
    unsigned char points, hidden, modes, picture;
    const EventVariable *variables;
    unsigned char count, enough;    /* how many of the variables there are, and must be true */
    unsigned long abilities;
    unsigned char health, energy;   /* pieces */
    signed char opinion;            /* of the humans */
} Achievement;

#define ABILITY(n)      (1UL << (n))
#define VARIABLES(...)  .variables = (const EventVariable[]){ __VA_ARGS__ }, .count = sizeof((EventVariable[]){ __VA_ARGS__ }) / sizeof(EventVariable)
#define ALL_OF(...)     VARIABLES(__VA_ARGS__), .enough = sizeof((EventVariable[]){ __VA_ARGS__ }) / sizeof(EventVariable)
#define ONE_OF(...)     VARIABLES(__VA_ARGS__), .enough = 1

static const Achievement list[ROW_COUNT] =
{
    /* --- story --- */
    [ROW_FLESH] = { "flesh", "Become Manifest", "Take a body in the material realm for the first time",
      5, SHOWN, BOTH, PICTURE_GLYPH_BLANK, ALL_OF({ TRAIN9, 1, 0, 1 }) },
    [ROW_PILLARS] = { "pillars", "End of an Age", "Find the court of the Pillars",
      5, SHOWN, BOTH, PICTURE_GATE_UNDER3, ALL_OF({ PILLARS9, 1, 0, 1 }) },
    [ROW_NECROPOLIS] = { "necropolis", "Charnel House", "Enter the Necropolis",
      5, SHOWN, BOTH, PICTURE_GATE_OUT10, ONE_OF({ OUT1, 2, 0, 1 }, { OUT1, 4, 0, 1 }) },
    [ROW_MELCHIAH] = { "melchiah", "Released", "Defeat Melchiah",
      10, HIDDEN, BOTH, PICTURE_MELCHIAH, ALL_OF({ SKINNR9, 1, 0, 2 }) },
    [ROW_KAIN] = { "kain", "Wayward Son", "Survive the duel with Kain at the Pillars",
      10, HIDDEN, BOTH, PICTURE_KAIN, ALL_OF({ PILLARS1, 1, 4, 2 }) },
    [ROW_CATHEDRAL] = { "cathedral", "Holy Weapon", "Enter the Silenced Cathedral",
      5, SHOWN, BOTH, PICTURE_GATE_CATHY58, ALL_OF({ CATHY8, 2, 0, 1 }) },
    [ROW_ZEPHON] = { "zephon", "Step Forward, Morsel", "Defeat Zephon",
      10, HIDDEN, BOTH, PICTURE_ZEPHON, ALL_OF({ CATHY55, 4, 4, 2 }) },
    [ROW_TOMB] = { "tomb", "Murderers Enshrined", "Open the Tomb of the Sarafan",
      10, HIDDEN, BOTH, PICTURE_GATE_ADD6, ALL_OF({ TOMB1, 1, 0, 1 }) },
    [ROW_GUARD] = { "guard", "You Shall Not Pass", "Take the power of the tomb's guard",
      10, HIDDEN, BOTH, PICTURE_MORLOCK, ALL_OF({ BOSS2, 1, 4, 1 }) },
    [ROW_RAHAB] = { "rahab", "Undone", "Defeat Rahab",
      10, HIDDEN, BOTH, PICTURE_RAHAB, ALL_OF({ ALUKA6, 1, 4, 4 }) },
    [ROW_DUMAHIM] = { "dumahim", "Silent City", "Enter the ruined city of the Dumahim",
      5, SHOWN, BOTH, PICTURE_GATE_HUBB4, ALL_OF({ NIGHTA1, 1, 2, 1 }) },
    [ROW_DUMAH] = { "dumah", "Burned with Shame", "Defeat Dumah",
      10, HIDDEN, BOTH, PICTURE_DUMAH, ALL_OF({ NIGHTA4, 2, 1, 1 }) },
    [ROW_ORACLE] = { "oracle", "Pot of Visions", "Reach the heart of the Oracle's Cave",
      10, SHOWN, BOTH, PICTURE_GATE_ORACLE1, ALL_OF({ ORACLE10, 3, 0, 1 }) },
    [ROW_VISIONS] = { "visions", "Echo of Future Events", "See each of the six visions on the way through the Chronoplast",
      10, SHOWN, BOTH, PICTURE_GATE_CHRONO17, ALL_OF(
          { CHRONO3, 1, 0, 1 }, { CHRONO5, 1, 0, 1 }, { CHRONO7, 1, 0, 1 }, { CHRONO9, 1, 0, 1 },
          { CHRONO11, 1, 0, 1 }, { CHRONO13, 1, 0, 1 }) },
    [ROW_END] = { "end", "Time-Spanned Soul", "Follow Kain to the end",
      25, HIDDEN, BOTH, PICTURE_GATE_CHRONO17, ALL_OF({ CHRONO1, 4, 3, 2 }) },

    /* --- world --- */
    [ROW_LAKE] = { "lake", "Beyond the Maelstrom", "Come back to the Lake of the Dead",
      5, SHOWN, BOTH, PICTURE_GATE_CLFPIL3, ALL_OF({ CLIFF1, 1, 0, 1 }) },
    [ROW_STRONGHOLD] = { "stronghold", "Utter Desolation", "Stand in the hall of your own clan",
      5, HIDDEN, BOTH, PICTURE_GATE_HUBA8, ALL_OF({ HUBA6, 1, 0, 1 }) },
    [ROW_RETREAT] = { "retreat", "Guardian of the Mind", "Enter Nupraptor's Retreat",
      5, SHOWN, BOTH, PICTURE_GATE_STONE15, ALL_OF({ STONE1, 1, 1, 1 }) },
    [ROW_LIGHTHOUSE] = { "lighthouse", "Beacon for No One", "Find the Lighthouse",
      5, SHOWN, BOTH, PICTURE_GATE_FILL3, ALL_OF({ FILL1, 1, 4, 1 }) },
    [ROW_CITADEL] = { "citadel", "Vampire Plague", "Find the Human Citadel",
      5, SHOWN, BOTH, PICTURE_GATE_CITY6, ONE_OF({ CITYOUT3, 1, 1, 1 }, { CITYOUT5, 1, 0, 1 }) },
    [ROW_DRAIN] = { "drain", "Thin as Air", "Drain the great hall of the Human Citadel",
      10, SHOWN, RETAIL, PICTURE_GATE_CITY6, ALL_OF({ CITY9, 1, 1, 2 }) },
    [ROW_WIND] = { "wind", "Deadly Hymn", "Give the wind back to all three pipes in the Silenced Cathedral",
      10, SHOWN, BOTH, PICTURE_GATE_CATHY62, ALL_OF({ CATHY36, 1, 0, 3 }) },
    [ROW_LENSES] = { "lenses", "Currents of Time", "Lead the light through all lenses of the Oracle's Cave",
      10, SHOWN, BOTH, PICTURE_GATE_ORACLE1, ALL_OF({ ORACLE13, 4, 3, 3 }) },
    [ROW_GATE2] = { "gate2", "Laying a Path", "Wake a warp gate outside the Underworld",
      5, SHOWN, BOTH, PICTURE_GATE_CLFPIL3, ONE_OF(
          { CLFPIL3, 1, 0, 1 }, { HUBA8, 1, 0, 1 }, { OUT10, 1, 0, 1 }, { CITY6, 1, 0, 1 },
          { CATHY58, 1, 0, 1 }, { CATHY62, 1, 0, 1 }, { STONE15, 1, 0, 1 }, { ADD6, 1, 0, 1 },
          { ALUKA43, 1, 0, 1 }, { FILL3, 1, 0, 1 }, { HUBB4, 1, 0, 1 }, { ORACLE1, 1, 0, 1 },
          { CHRONO17, 1, 0, 1 }) },
    [ROW_GATES] = { "gates", "Across Great Spans", "Wake all fourteen warp gates",
      25, SHOWN, BOTH, PICTURE_GATE_ADD6, ALL_OF(
          { UNDER3, 1, 0, 1 }, { CLFPIL3, 1, 0, 1 }, { HUBA8, 1, 0, 1 }, { OUT10, 1, 0, 1 },
          { CITY6, 1, 0, 1 }, { CATHY58, 1, 0, 1 }, { CATHY62, 1, 0, 1 }, { STONE15, 1, 0, 1 },
          { ADD6, 1, 0, 1 }, { ALUKA43, 1, 0, 1 }, { FILL3, 1, 0, 1 }, { HUBB4, 1, 0, 1 },
          { ORACLE1, 1, 0, 1 }, { CHRONO17, 1, 0, 1 }) },
    [ROW_MERCY] = { "mercy", "Become Like Gods", "Leave humans alone until they kneel before you",
      10, SHOWN, BOTH, PICTURE_WORSHIPPER, .opinion = 25 },

    /* --- powers --- */
    [ROW_FORCE] = { "force", "Lore of Force", "Find the Force Glyph",
      5, SHOWN, BOTH, PICTURE_GLYPH_FORCE, .abilities = ABILITY(18) },
    [ROW_STONE] = { "stone", "Lore of Stone", "Find the Stone Glyph",
      10, SHOWN, BOTH, PICTURE_GLYPH_STONE, .abilities = ABILITY(19) },
    [ROW_SOUND] = { "sound", "Lore of Sound", "Find the Sound Glyph",
      10, SHOWN, BOTH, PICTURE_GLYPH_SOUND, .abilities = ABILITY(20) },
    [ROW_WATER] = { "water", "Lore of Water", "Find the Water Glyph",
      10, SHOWN, BOTH, PICTURE_GLYPH_WATER, .abilities = ABILITY(21) },
    [ROW_FIRE] = { "fire", "Lore of Fire", "Find the Fire Glyph",
      10, SHOWN, BOTH, PICTURE_GLYPH_FIRE, .abilities = ABILITY(22) },
    [ROW_SUN] = { "sun", "Lore of Sunlight", "Find the Sunlight Glyph",
      10, SHOWN, BOTH, PICTURE_GLYPH_SUNLIGHT, .abilities = ABILITY(23) },
    [ROW_GLYPHS] = { "glyphs", "Elemental Lore", "Find all six glyphs",
      25, SHOWN, RETAIL, PICTURE_GLYPH_BLANK,
      .abilities = ABILITY(18) | ABILITY(19) | ABILITY(20) | ABILITY(21) | ABILITY(22) | ABILITY(23) },
    [ROW_REAVER6] = { "reaver6", "Baptized in Fire", "Forge the Fire Reaver",
      10, SHOWN, BOTH, PICTURE_MEDAL_FIRE, .abilities = ABILITY(15), ONE_OF(
          { ALUKA47, 1, 0, 2 }, { HUBA12, 1, 0, 2 }) },
    [ROW_HEALTH5] = { "health5", "Complete the Emblem", "Find five health pieces",
      10, SHOWN, BOTH, PICTURE_HEALTH, .health = 5 },
    [ROW_HEALTH15] = { "health15", "Augment Your Strength", "Find all fifteen health pieces",
      25, SHOWN, BOTH, PICTURE_HEALTH, .health = 15 },
    [ROW_ENERGY] = { "energy", "Sparingly and Wisely", "Find all five energy upgrades",
      25, SHOWN, BOTH, PICTURE_ENERGY, .energy = 5 },

    /* --- challenges --- */
    [ROW_K_STAKE] = { "k_stake", "Immortal Flesh", "Kill a vampire with a spear, a staff or a spike",
      5, SHOWN, BOTH, PICTURE_HUNTER },
    [ROW_K_FIRE] = { "k_fire", "Primordial Flame", "Burn a vampire to death",
      5, SHOWN, BOTH, PICTURE_FLAME },
    [ROW_K_SUN] = { "k_sun", "Sunlight's Touch", "Kill a vampire with sunlight",
      5, SHOWN, BOTH, PICTURE_MEDAL_SUNLIGHT },
    [ROW_K_WATER] = { "k_water", "Like Acid", "Kill a vampire with water",
      5, SHOWN, BOTH, PICTURE_MEDAL_WATER },
    [ROW_K_STONE] = { "k_stone", "Reduced to Ruin", "Turn a vampire to stone and break it",
      10, SHOWN, BOTH, PICTURE_MEDAL_STONE },
    [ROW_K_ALL] = { "k_all", "Opponents' Weaknesses", "Do all of the five above",
      10, SHOWN, BOTH, PICTURE_SKINNER },
    [ROW_K_GLYPH3] = { "k_glyph3", "Petty Sorceries", "Kill three enemies with one glyph",
      10, SHOWN, BOTH, PICTURE_MEDAL_SOUND },
    [ROW_K_BLADE10] = { "k_blade10", "Devourer of Souls", "Kill ten enemies in a row while the Reaver stays lit",
      25, SHOWN, BOTH, PICTURE_GLYPH_SPIRIT },
    [ROW_BODY1] = { "body1", "Fragile Matter", "Defeat a brother without losing your body",
      10, SHOWN, BOTH, PICTURE_GATE_HUBA8 },
    [ROW_BODY4] = { "body4", "Did It Trouble You?",
      "Defeat Melchiah, Zephon, Rahab and Dumah, each without losing your body",
      50, SHOWN, BOTH, PICTURE_KAIN },

    /* --- uncut --- */
    [ROW_U_SMOKE] = { "u_smoke", "Frozen Wastes", "Open the way from the snow canyon to the Smokestack",
      5, SHOWN, UNCUT, PICTURE_RONIN, ALL_OF({ MRLOCK2, 2, 0, 1 }) },
    [ROW_U_TUREL] = { "u_turel", "Into the Abyss", "Defeat Turel",
      25, HIDDEN, UNCUT, PICTURE_MEDAL_FORCE, ALL_OF({ MRLOCK6, 1, 0, 2 }) },
    [ROW_U_UNDER] = { "u_under", "Human Architects", "Open all three gates of the Undercity",
      25, SHOWN, UNCUT, PICTURE_GATE_CITY6, ALL_OF(
          { UNDRCT3, 1, 0, 3 }, { UNDRCT5, 1, 0, 3 }, { UNDRCT12, 1, 0, 3 }) },
    [ROW_U_PRIESTESS] = { "u_priestess", "Long Service", "Defeat the Priestess",
      10, HIDDEN, UNCUT, PICTURE_WORSHIPPER, .abilities = ABILITY(7), ALL_OF({ UNDRCT17, 1, 0, 1 }) },
    [ROW_U_ARENA] = { "u_arena", "Well-Fortified", "Get through the Undercity",
      10, SHOWN, UNCUT, PICTURE_HUNTER, ALL_OF({ UNDRCT17, 1, 0, 3 }) },
    [ROW_U_ORDER] = { "u_order", "Free Will", "Defeat Zephon before you meet Kain",
      10, HIDDEN, UNCUT, PICTURE_ZEPHON },
    [ROW_U_SPIRIT] = { "u_spirit", "Lore of Spirit", "Find the Spirit Glyph",
      10, HIDDEN, UNCUT, PICTURE_GLYPH_SPIRIT, .abilities = ABILITY(25) },
    [ROW_U_GLYPHS] = { "u_glyphs", "Forbidden Truths", "Find all seven glyphs",
      25, HIDDEN, UNCUT, PICTURE_GLYPH_BLANK,
      .abilities = ABILITY(18) | ABILITY(19) | ABILITY(20) | ABILITY(21) | ABILITY(22) | ABILITY(23) | ABILITY(25) },
    [ROW_U_R3] = { "u_r3", "Baptized in Sunlight", "Forge the Sunlight Reaver",
      10, SHOWN, UNCUT, PICTURE_REAVER_SUNLIGHT, .abilities = ABILITY(12) },
    [ROW_U_R4] = { "u_r4", "Baptized in Water", "Forge the Water Reaver",
      10, SHOWN, UNCUT, PICTURE_REAVER_WATER, .abilities = ABILITY(13) },
    [ROW_U_R5] = { "u_r5", "Baptized in Stone", "Forge the Stone Reaver",
      10, SHOWN, UNCUT, PICTURE_REAVER_STONE, .abilities = ABILITY(14) },
    [ROW_U_R7] = { "u_r7", "Baptized in Spirit", "Forge the Spirit Reaver",
      10, SHOWN, UNCUT, PICTURE_REAVER_SPIRIT, .abilities = ABILITY(16) },
    [ROW_U_R8] = { "u_r8", "Baptized in Sound", "Forge the Sound Reaver",
      10, SHOWN, UNCUT, PICTURE_REAVER_SOUND, .abilities = ABILITY(17) },
    [ROW_U_REAVERS] = { "u_reavers", "Elemental Fonts", "Forge all six Reavers",
      50, SHOWN, UNCUT, PICTURE_REAVER_SPECTRAL,
      .abilities = ABILITY(12) | ABILITY(13) | ABILITY(14) | ABILITY(15) | ABILITY(16) | ABILITY(17) },
    [ROW_U_POSSESS] = { "u_possess", "Flesh and Bones", "Possess a monster and kill another with it",
      10, SHOWN, UNCUT, PICTURE_SLUAGH },
    [ROW_U_AGONY] = { "u_agony", "Your Demise", "Kill three enemies with one Spirit Glyph",
      10, HIDDEN, UNCUT, PICTURE_GLYPH_SPIRIT },
    [ROW_U_SHATTER] = { "u_shatter", "Colossal Instrument", "Shatter a vampire with sound",
      5, SHOWN, UNCUT, PICTURE_GLYPH_SOUND },

    /* --- the parts of ROW_BODY4 --- */
    [ROW_BODY_MELCHIAH] = { .id = "body_melchiah", .modes = PART }, [ROW_BODY_ZEPHON] = { .id = "body_zephon", .modes = PART },
    [ROW_BODY_RAHAB] = { .id = "body_rahab", .modes = PART }, [ROW_BODY_DUMAH] = { .id = "body_dumah", .modes = PART }
};

#define LISTED_ABILITIES 0x2FFFC80UL    /* Possession, the Reaver, its elements and the glyphs */

static const short health_pieces[] = { 4817, 1492, 6022, 4552, 789, 4194, 1605, 6263, 5868, 859, 994, 2973, 917, 3170, 3923 };
static const short energy_pieces[] = { 2598, 5211, 2218, 4202, 2334 };

#define HEALTH_HUBA18   4194
#define HEALTH_HUBA16   6453    /* the same piece with -uncut (uncut_huba16.c). An old save can have either */

static unsigned char unlocked[ROW_COUNT];

static int in_mode(int i)
{
    return (list[i].modes & (port_has_flag("-uncut") ? UNCUT : RETAIL)) != 0;
}

int port_achievement_list_rows(void)
{
    int i, rows = 0;

    for (i = 0; i < ROW_COUNT; i++)
    {
        rows += in_mode(i);
    }

    return rows;
}

/* --- the file --- */

static char *file_text;         /* also the lines that this version does not know */
static size_t file_size;
static int file_read, file_locked;

static void file_path(char *out, size_t size, const char *extension)
{
    char folder[1024];

    port_exe_folder(folder, sizeof(folder));
    snprintf(out, size, "%s/achievements%s.%s", folder, port_has_flag("-uncut") ? "-uncut" : "", extension);
}

static void read_lines(void)
{
    size_t at, end;
    int i;

    for (at = 0; at < file_size; at = end + 1)
    {
        size_t length;

        for (end = at; (end < file_size) && (file_text[end] != '\n'); end++)
        {
        }

        length = end - at;

        if ((length > 0) && (file_text[end - 1] == '\r'))
        {
            length--;
        }

        for (i = 0; i < ROW_COUNT; i++)
        {
            if ((strlen(list[i].id) == length) && (memcmp(list[i].id, &file_text[at], length) == 0))
            {
                unlocked[i] = 1;
            }
        }
    }
}

/* The port does not write over a file that it cannot read, so the player loses nothing. */
static void read_file(void)
{
    char path[1100];
    FILE *f;
    long size;

    if (file_read)
    {
        return;
    }

    file_read = 1;
    file_path(path, sizeof(path), "txt");
    f = fopen(path, "rb");

    if (f == NULL)
    {
        file_locked = (errno != ENOENT);
    }
    else
    {
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        rewind(f);
        file_text = (size > 0) ? (char *)malloc(size) : NULL;
        file_locked = (size < 0) || ((size > 0) && ((file_text == NULL) || (fread(file_text, 1, size, f) != (size_t)size)));
        file_size = file_locked ? 0 : size;
        fclose(f);
    }

    if (file_locked)
    {
        fprintf(stderr, "[rewraithed] achievements: cannot read '%s'\n", path);
    }

    read_lines();
}

static void add_line(const char *id)
{
    size_t length = strlen(id);
    char *text = (char *)realloc(file_text, file_size + length + 2);

    if (text == NULL)
    {
        return;
    }

    file_text = text;

    if ((file_size > 0) && (text[file_size - 1] != '\n'))
    {
        text[file_size++] = '\n';
    }

    memcpy(&text[file_size], id, length);
    text[file_size + length] = '\n';
    file_size += length + 1;
}

/* The new file takes the old one's place only when it is whole. */
static void write_file(void)
{
    char path[1100];
    char next[1100];
    FILE *f;
    int done;

    if (file_locked)
    {
        return;
    }

    file_path(path, sizeof(path), "txt");
    file_path(next, sizeof(next), "new");
    f = fopen(next, "wb");
    done = (f != NULL) && (fwrite(file_text, 1, file_size, f) == file_size);

    if ((f != NULL) && (fclose(f) != 0))
    {
        done = 0;
    }

    if (!done || !port_replace_file(next, path))
    {
        fprintf(stderr, "[rewraithed] achievements: cannot write '%s'\n", path);
    }
}

AchievementRow port_achievement_list_row(int row)
{
    AchievementRow r = { 0 };
    int i;

    read_file();

    for (i = 0; i < ROW_COUNT; i++)
    {
        if (in_mode(i) && (row-- == 0))
        {
            r.title = list[i].title;
            r.text = list[i].text;
            r.points = list[i].points;
            r.hidden = list[i].hidden;
            r.unlocked = unlocked[i];
            r.picture = (AchievementPicture)list[i].picture;
        }
    }

    return r;
}

/* --- unlock --- */

#define MOST_NOTICES    3       /* more get one together, as with a loaded save */

static unsigned char notice[ROW_COUNT];     /* the player does not know yet */
static int file_changed;
static int cheated;

const char *port_achievement_list_off(void)
{
    const char *mask = port_arg("-abilities");

    if (cheated)
    {
        return "a cheat code";
    }

    if ((port_arg("-earlierareas") != NULL) || (port_settings.earlierAreas[0] != '\0'))
    {
        return "Earlier Areas";
    }

    if ((port_arg("-area") != NULL) || (port_settings.area[0] != '\0'))
    {
        return "a chosen start area";
    }

    if (port_has_flag("-allwarp"))
    {
        return "open warp gates";
    }

    if (port_has_flag("-allglyphs") || port_has_flag("-reaver") || ((mask != NULL) && (strtoul(mask, NULL, 0) & LISTED_ABILITIES)))
    {
        return "given abilities";
    }

#if !defined(NDEBUG)
    if (port_settings.debugMenu || port_has_flag("-debugmenu"))
    {
        return "the debug menu";
    }
#endif

    return NULL;
}

void port_achievement_list_cheat(void)
{
    cheated = 1;
}

static void unlock(int i)
{
    if (unlocked[i] || !(in_mode(i) || (list[i].modes == PART)))
    {
        return;
    }

    unlocked[i] = 1;
    notice[i] = (list[i].modes != PART);
    add_line(list[i].id);
    file_changed = 1;
}

static int all_unlocked(int first, int last)
{
    while ((first <= last) && unlocked[first])
    {
        first++;
    }

    return first > last;
}

static void tell(void)
{
    int i, first = -1, waiting = 0;

    if (port_osd_showing())
    {
        return;         /* one of RetroAchievements, or an own one */
    }

    for (i = ROW_COUNT - 1; i >= 0; i--)
    {
        if (notice[i])
        {
            first = i;
            waiting++;
        }
    }

    if (waiting > MOST_NOTICES)
    {
        port_osd_note("%d achievements unlocked", waiting);
        memset(notice, 0, sizeof(notice));
    }
    else if (waiting > 0)
    {
        port_osd_note("Achievement unlocked: %s", list[first].title);
        notice[first] = 0;
    }
}

/* --- what a save has --- */

/* The room in memory is newer than its record in the save. */
static int event_variable(const EventVariable *v)
{
    Level *level = STREAM_GetLevelWithID(v->unit);
    SavedBasic *saved;
    int i;

    if ((level != NULL) && (level->PuzzleInstances != NULL))
    {
        for (i = 0; i < level->PuzzleInstances->numPuzzles; i++)
        {
            Event *event = level->PuzzleInstances->eventInstances[i];

            if (event->eventNumber == v->event)
            {
                return event->eventVariables[v->variable];
            }
        }
    }

    saved = SAVE_GetSavedEvent(v->unit, v->event);

    if (saved == NULL)
    {
        return 0;
    }

    return (saved->savedID == SAVED_ID_EVENT) ? ((SavedEvent *)saved)->eventVariables[v->variable]
                                              : (signed char)((SavedEventSmallVars *)saved)->eventVariables[v->variable];
}

static int is_reached(const EventVariable *v)
{
    return event_variable(v) >= v->least;
}

/* how many of these pieces are gone */
static int pieces_taken(const short *piece, int count)
{
    int i, taken = 0;

    for (i = 0; i < count; i++)
    {
        taken += SAVE_IsUniqueIDDeadDead(piece[i]) || ((piece[i] == HEALTH_HUBA18) && SAVE_IsUniqueIDDeadDead(HEALTH_HUBA16));
    }

    return taken;
}

static int is_true(const Achievement *a)
{
    unsigned long abilities = INSTANCE_Query(gameTrackerX.playerInstance, queryRazielAbilities);
    int i, reached = 0;

    if ((a->count == 0) && (a->abilities == 0) && (a->health == 0) && (a->energy == 0) && (a->opinion == 0))
    {
        return 0;
    }

    if (((abilities & a->abilities) != a->abilities) || ((a->opinion != 0) && (GlobalSave->humanOpinionOfRaziel < a->opinion)) ||
        ((a->health != 0) && (pieces_taken(health_pieces, sizeof(health_pieces) / sizeof(health_pieces[0])) < a->health)) ||
        ((a->energy != 0) && (pieces_taken(energy_pieces, sizeof(energy_pieces) / sizeof(energy_pieces[0])) < a->energy)))
    {
        return 0;
    }

    for (i = 0; (i < a->count) && (reached < a->enough); i++)
    {
        reached += is_reached(&a->variables[i]);
    }

    return reached >= a->enough;
}

/* --- the challenges --- */

#define VAMPIRE         0x2         /* MonsterAttributes.whatAmI */
#define HUMAN           0x8
#define SPIRIT          0x1800      /* a sluagh or a wraith, which have the vampires' bit too */
#define BOSS            0x10000
#define DAMAGE_HIT      0x100       /* MonsterVars.damageType: a monster's or a weapon's hit */
#define ENTRY_WAITS     0x1         /* mvFlags: the state is new, and it has not set the cause yet */
#define HOLDS_REAVER    0x1000      /* Senses.heldClass */
#define CAST_MS         6000        /* how long a glyph's victims count */
#define CAST_KILLS      3
#define BLADE_KILLS     10

enum { ABSENT, ALIVE, DYING };

/* what the challenges remember from frame to frame, until a load */
static struct
{
    unsigned long last_frame;
    unsigned char monster[MAX_INSTANCES];
    int last_mana;
    int cast;                   /* a glyph, at cast_time */
    unsigned long cast_time;
    int glyph_kills, spirit_kills, blade_kills;
    long body_unit;             /* Raziel's room, and is he whole since he came into it? */
    int body_whole, brother_lives;
} state;

static void monster_dies(Instance *instance, const Instance *possessed)
{
    /* 0: the way has no row (ROW_FLESH is none) */
    static const unsigned char way[MONSTER_CAUSEOFDEATH_DAMAGE + 1] =
    {
        [MONSTER_CAUSEOFDEATH_IMPALE] = ROW_K_STAKE, [MONSTER_CAUSEOFDEATH_FIRE] = ROW_K_FIRE, [MONSTER_CAUSEOFDEATH_SUN] = ROW_K_SUN,
        [MONSTER_CAUSEOFDEATH_WATER] = ROW_K_WATER, [MONSTER_CAUSEOFDEATH_SOUND] = ROW_U_SHATTER, [MONSTER_CAUSEOFDEATH_STONE] = ROW_K_STONE
    };
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    int general = (instance->currentMainState == MONSTER_STATE_GENERALDEATH);
    int cause = general ? mv->causeOfDeath : MONSTER_CAUSEOFDEATH_IMPALE;

    if ((INSTANCE_Query(instance, queryWhatAmI) & VAMPIRE) && (cause <= MONSTER_CAUSEOFDEATH_DAMAGE) && (way[cause] != 0))
    {
        unlock(way[cause]);
    }

    if (state.cast && ((gameTrackerX.currentMaterialTime - state.cast_time) < CAST_MS))
    {
        /* fire, sunlight, water, sound or spirit */
        state.glyph_kills += (cause >= MONSTER_CAUSEOFDEATH_FIRE) && (cause <= MONSTER_CAUSEOFDEATH_SPIRIT);
        state.spirit_kills += (cause == MONSTER_CAUSEOFDEATH_SPIRIT);
    }

    state.blade_kills++;

    /* its enemy can still be Raziel, so the hit tells who it was */
    if (general && (mv->damageType == DAMAGE_HIT) && (possessed != NULL) && (mv->messageData != NULL) &&
        (((evMonsterHitData *)mv->messageData)->sender == possessed))
    {
        unlock(ROW_U_POSSESS);
    }
}

static int is_dying(const Instance *instance)
{
    switch (instance->currentMainState)
    {
    case MONSTER_STATE_MISSILEHIT:          /* a thrown spear always kills */
    case MONSTER_STATE_IMPALEDEATH:
    case MONSTER_STATE_GENERALDEATH:
    case MONSTER_STATE_TERRAINIMPALEDEATH:
        return !(((MonsterVars *)instance->extraData)->mvFlags & ENTRY_WAITS);
    default:
        return 0;
    }
}

/* The brothers have deaths of their own, and rows of their own. A spirit's death has no cause. */
static void look_at_monsters(void)
{
    unsigned char now[MAX_INSTANCES] = { ABSENT };
    Instance *instance, *possessed = NULL;

    for (instance = gameTrackerX.instanceList->first; instance != NULL; instance = instance->next)
    {
        if (port_uncut_is_possessed(instance))
        {
            possessed = instance;
        }
    }

    for (instance = gameTrackerX.instanceList->first; instance != NULL; instance = instance->next)
    {
        int i = instance - gameTrackerX.instancePool->instance;
        unsigned long what = INSTANCE_Query(instance, queryWhatAmI);

        if (!(what & (VAMPIRE | HUMAN)) || (what & (SPIRIT | BOSS)) || (instance->extraData == NULL) || (instance->currentMainState == MONSTER_STATE_DEAD))
        {
            continue;
        }

        now[i] = is_dying(instance) ? DYING : ALIVE;

        if ((now[i] == DYING) && (state.monster[i] == ALIVE))
        {
            monster_dies(instance, possessed);
        }
    }

    memcpy(state.monster, now, sizeof(state.monster));
}

/* Did Raziel keep his body from the brother's room to the brother's end? */
static void look_at_brothers(const Player *raziel)
{
    static const struct { unsigned char end, part; } brother[] =
    {
        { ROW_MELCHIAH, ROW_BODY_MELCHIAH }, { ROW_ZEPHON, ROW_BODY_ZEPHON }, { ROW_RAHAB, ROW_BODY_RAHAB }, { ROW_DUMAH, ROW_BODY_DUMAH },
        { ROW_U_TUREL, ROW_BODY1 }      /* ROW_BODY4 does not ask for him */
    };
    long unit = gameTrackerX.playerInstance->currentStreamUnitID;
    int i;

    if (unit != state.body_unit)
    {
        state.body_unit = unit;
        state.body_whole = 1;
        state.brother_lives = 0;
    }

    state.body_whole &= (raziel->CurrentPlane == 1);

    for (i = 0; i < (int)(sizeof(brother) / sizeof(brother[0])); i++)
    {
        const EventVariable *end = list[brother[i].end].variables;

        if (end->unit == unit)
        {
            int dead = is_reached(end);

            if (dead && state.brother_lives && state.body_whole)
            {
                unlock(brother[i].part);
                unlock(ROW_BODY1);
            }

            state.brother_lives = !dead;
        }
    }

    if (all_unlocked(ROW_BODY_MELCHIAH, ROW_BODY_DUMAH))
    {
        unlock(ROW_BODY4);
    }
}

static void look_at_challenges(void)
{
    const Player *raziel = (const Player *)port_ra_raziel();

    if (gameTrackerX.frameCount < state.last_frame)
    {
        memset(&state, 0, sizeof(state));       /* the game starts again, or a save */
    }

    state.last_frame = gameTrackerX.frameCount;

    if (raziel->GlyphManaBalls < state.last_mana)
    {
        state.cast = 1;
        state.cast_time = gameTrackerX.currentMaterialTime;     /* it stands still in the pause */
        state.glyph_kills = state.spirit_kills = 0;
    }

    state.last_mana = raziel->GlyphManaBalls;

    look_at_monsters();

    if ((raziel->CurrentPlane != 1) || (raziel->Senses.heldClass != HOLDS_REAVER))
    {
        state.blade_kills = 0;
    }

    if (state.glyph_kills >= CAST_KILLS)
    {
        unlock(ROW_K_GLYPH3);
    }

    if (state.spirit_kills >= CAST_KILLS)
    {
        unlock(ROW_U_AGONY);
    }

    if (state.blade_kills >= BLADE_KILLS)
    {
        unlock(ROW_K_BLADE10);
    }

    if (all_unlocked(ROW_K_STAKE, ROW_K_STONE))
    {
        unlock(ROW_K_ALL);
    }

    look_at_brothers(raziel);

    if (is_true(&list[ROW_ZEPHON]) && !is_true(&list[ROW_KAIN]))
    {
        unlock(ROW_U_ORDER);    /* only -uncut has this way (uncut_pillars_story.c) */
    }
}

void port_achievement_list_frame(void)
{
    int i;

    if (!PORT_RETAIL || (gameTrackerX.playerInstance == NULL) || (port_achievement_list_off() != NULL))
    {
        return;
    }

    read_file();

    for (i = 0; i < ROW_COUNT; i++)
    {
        if (!unlocked[i] && is_true(&list[i]))
        {
            unlock(i);
        }
    }

    look_at_challenges();

    if (file_changed)
    {
        file_changed = 0;
        write_file();
    }

    tell();
}
