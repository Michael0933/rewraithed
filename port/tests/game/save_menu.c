/*
 * The menus that save and load, with card files in an invented game folder. The
 * game's menu overlay (mcardx.c) and its save (SAVEINFO.c) run on the port's card
 * (memcard.c). The saves of retail and of -uncut stay apart, and the old saves of
 * -uncut move to its own card one time (uncut_saves.c).
 */
#include "common.h"
#include "Game/EVENT.h"
#include "Game/GAMELOOP.h"
#include "Game/GAMEPAD.h"
#include "Game/LOAD3D.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MCARD/MEMCARD.h"
#include "Game/MEMPACK.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUDEFS.h"
#include "Game/MENU/MENUFACE.h"
#include "Game/PSX/MAIN.h"
#include "Game/RELMOD.h"
#include "Game/SAVEINFO.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "../common/check.h"
#include "daylight.h"

#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { CARD = 0x20000, BLOCK = 0x2000, FRAME = 128, BLOCKS = 15, FREE = 0xA0, FIRST = 0x51, MIDDLE = 0x52, LAST = 0x53 };
enum { SAVE = 0, LOAD = 1 };
enum { RETAIL = SAVE_NOT_UNCUT >> SAVE_MINUTE_SHIFT };      /* with the minute of a retail save */

#define RETAIL_ID   "BASLUS-00708"
#define DEFAULT     "memcard1.mcd"
#define UNCUT       "memcard1-uncut.mcd"
#define BACKUP      "memcard1-before-uncut.mcd"

extern const mcmenu_table_t ovl_mcardx_D_88000000;
extern long DoMainMenu;

void SAVE_Init_psx(GameTracker *gt);

GameTracker gameTrackerX;
static int started;                 /* the game plays: a new one, or the save */
static int uncut, minute;           /* the minute of the day, in a save with the day and night cycle */
static char named[100];             /* -memcard1, or empty */
static char folder[] = "/tmp/save_menu.XXXXXX";

const char *port_arg(const char *name) { return ((named[0] != '\0') && (strcmp(name, "-memcard1") == 0)) ? named : NULL; }
int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
void port_exe_folder(char *out, size_t size) { snprintf(out, size, "%s", folder); }

GameTracker *GAMELOOP_GetGT(void) { return &gameTrackerX; }
void MAIN_StartGame(void) { started = 1; }
language_t localstr_get_language(void) { CHECK(!"a name of a save has no language"); return language_english; }

/* the lines of a menu that the test reads. The others have a dot */
char *localstr_get(localstr_t id)
{
    switch (id)
    {
    case LOCALSTR_start_new_game: return "new";
    case LOCALSTR_create_file: return "create";
    case LOCALSTR_go_back: return "back";
    case LOCALSTR_overwrite_game: return "overwrite";
    case LOCALSTR_continue: return "continue";
    case LOCALSTR_save_ok: return "saved";
    case LOCALSTR_load_failed: return "load failed";
    case LOCALSTR_card_full: return "full";
    case LOCALSTR_card_not_enough_blocks: return "not enough";
    case LOCALSTR_no_card: return "no card";
    default: return ".";
    }
}

/* the overlay is linked, so there is nothing to load */
void *LOAD_LoadToAddress(char *fileName, void *loadAddr, long relocate)
{
    (void)fileName, (void)relocate;
    ((Object *)loadAddr)->relocModule = (void *)&ovl_mcardx_D_88000000;
    return loadAddr;
}

void RELMOD_InitModulePointers(intptr_t baseaddr, int *relocs) { (void)baseaddr, (void)relocs; }
void MEMPACK_Free(char *address) { (void)address; }

char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    static long save[SAVE_BYTES / 4], overlay[10000];

    CHECK(allocSize <= ((memType == MEMORY_TYPE_SAVEINFO) ? sizeof(save) : sizeof(overlay)));
    return (char *)((memType == MEMORY_TYPE_SAVEINFO) ? save : overlay);
}

/* the rest of the game does not matter here */
void do_check_controller(void *gt) { (void)gt; }
void MENUFACE_ChangeStateRandomly(int index) { (void)index; }
int STREAM_PollLoadQueue(void) { return 0; }
void GAMELOOP_RequestLevelChange(char *name, short number, GameTracker *gameTracker) { (void)name, (void)number, (void)gameTracker; }
int GAMEPAD_DualShockEnabled(void) { return 1; }     /* a flag of its own in each save */
void GAMEPAD_EnableDualShock(void) { }
void SOUND_SetSfxVolume(int newVol) { (void)newVol; }
void SOUND_SetMusicVolume(int newVol) { (void)newVol; }
void SOUND_SetVoiceVolume(int newVol) { (void)newVol; }

void port_daylight_restore(void) { }
void port_daylight_save(void) { GlobalSave->flags |= minute << SAVE_MINUTE_SHIFT; }

/* --- the card files, read and written without the port's code --- */

typedef unsigned char CardFile[CARD];

static CardFile before;     /* the card, as it was */
static int size;            /* 0: there was no file */

static const char *path_of(const char *file)
{
    static char path[100];

    snprintf(path, sizeof(path), "%s/%s", folder, file);
    return path;
}

static int read_file(const char *file, unsigned char *out)
{
    FILE *f = fopen(path_of(file), "rb");
    int bytes = 0;

    if (f != NULL)
    {
        bytes = (int)fread(out, 1, CARD, f);
        fclose(f);
    }

    return bytes;
}

static void write_file(const char *file, const unsigned char *data, int bytes)
{
    FILE *f = fopen(path_of(file), "wb");

    CHECK((f != NULL) && (fwrite(data, 1, bytes, f) == (size_t)bytes));
    fclose(f);
}

/* the file has these bytes, and no more. No file: 0 bytes */
static int has(const char *file, const unsigned char *data, int bytes)
{
    static CardFile now;

    return (read_file(file, now) == bytes) && (memcmp(now, data, bytes) == 0);
}

static unsigned char checksum(const unsigned char *frame)
{
    unsigned char sum = 0;
    int i;

    for (i = 0; i < FRAME - 1; i++)
    {
        sum ^= frame[i];
    }

    return sum;
}

/* Changes one part of the card. A frame of the directory gets its checksum again. */
static void spoil(int at, const void *data, int bytes)
{
    static CardFile card;
    unsigned char *frame = &card[at / FRAME * FRAME];

    CHECK(read_file(DEFAULT, card) == CARD);
    memcpy(&card[at], data, bytes);

    if (at < (BLOCKS + 1) * FRAME)
    {
        frame[FRAME - 1] = checksum(frame);
    }

    write_file(DEFAULT, card, CARD);
}

/* A start of the game. Its menu keeps the last line from one card to the next. */
static void start(void)
{
    DoMainMenu = 1;
    SAVE_Init_psx(&gameTrackerX);
}

static void empty_folder(void)
{
    char command[100];

    snprintf(command, sizeof(command), "rm -rf %s/*", folder);
    CHECK(system(command) == 0);
    named[0] = '\0';
    uncut = minute = 0;
    start();
}

/* another game's file, in the last blocks of the card */
static void other_game(int blocks)
{
    static CardFile card;
    int i, first = BLOCKS + 1 - blocks, fileSize = blocks * BLOCK;

    CHECK(read_file(DEFAULT, card) == CARD);

    for (i = first; i <= BLOCKS; i++)
    {
        unsigned char *frame = &card[i * FRAME];

        CHECK(frame[0] == FREE);
        frame[0] = (i == first) ? FIRST : (i == BLOCKS) ? LAST : MIDDLE;
        frame[8] = (i < BLOCKS) ? i : 0xFF;
        frame[9] = (i < BLOCKS) ? 0 : 0xFF;
        frame[FRAME - 1] = checksum(frame);
        memset(&card[i * BLOCK], 0xE0 + i, BLOCK);
    }

    write_file(DEFAULT, card, CARD);
    spoil(first * FRAME + 4, &fileSize, 4);
    spoil(first * FRAME + 10, "BASLUS-99999OTHER", 18);
}

/* the other game's file is as it was */
static int other_stays(const unsigned char *after, int blocks)
{
    int block = BLOCKS + 1 - blocks;

    return (memcmp(&before[block * FRAME], &after[block * FRAME], blocks * FRAME) == 0) &&
           (memcmp(&before[block * BLOCK], &after[block * BLOCK], blocks * BLOCK) == 0);
}

/* --- the player --- */

static menu_t menu;

/* a line that can be chosen, or NULL. A save has its letter only */
static const char *line_of(int i)
{
    const char *text = menu.items[i].text;

    return (menu.items[i].fn == NULL) ? NULL : (strncmp(text, "soul reaver ", 12) == 0) ? &text[12] : text;
}

/* the lines of the menu after some frames */
static const char *lines(void)
{
    static char text[200];
    int i;

    for (i = 0; !started && (i < 40); i++)
    {
        menu_build(&menu);
    }

    text[0] = '\0';

    if (started)
    {
        return "started";
    }

    for (i = 0; i < menu.nitems; i++)
    {
        if (line_of(i) != NULL)
        {
            strcat(text, (text[0] != '\0') ? " " : "");
            strcat(text, line_of(i));
        }
    }

    return text;
}

static void check_lines(const char *shown, const char *expected, int line)
{
    if (strcmp(shown, expected) != 0)
    {
        fprintf(stderr, "%s %s (%d): the menu has \"%s\", not \"%s\"\n", VARIANT, scenario, line, shown, expected);
        abort();
    }
}

#define SHOWS(expected)         check_lines(lines(), expected, __LINE__)
#define TITLE(expected)         (lines(), check_lines(menu.items[0].text, expected, __LINE__))
#define LISTS(load, expected)   check_lines(listed(load), expected, __LINE__)

static void open_menu(int load)
{
    started = 0;
    memset(&menu, 0, sizeof(menu));
    menu.opaque = &gameTrackerX;
    menu.nmenus = 1;
    menu_push(&menu, load ? memcard_main_menu : memcard_pause_menu);
}

static void choose(const char *line)
{
    int i;

    lines();

    for (i = 0; i < menu.nitems; i++)
    {
        if ((line_of(i) != NULL) && (strcmp(line_of(i), line) == 0))
        {
            menu.items[i].fn(&gameTrackerX, menu.items[i].parameter, menu_ctrl_engage);
            return;
        }
    }

    CHECK(!"the menu has no such line");
}

/* what the menu has. It closes again */
static const char *listed(int load)
{
    static char text[200];

    open_menu(load);
    strcpy(text, lines());

    if (!started)
    {
        choose("back");
        CHECK(menu.nmenus == 1);
    }

    return text;
}

/* A game of so many seconds goes to a new file, or over the one with this letter. */
static void save(const char *line, int seconds)
{
    SAVE_ClearMemory(&gameTrackerX);
    gameTrackerX.currentTime = seconds;
    open_menu(SAVE);
    choose(line);

    if (strcmp(line, "create") != 0)
    {
        choose("overwrite");
    }

    SHOWS("continue");
    TITLE("saved");
    choose("continue");
}

/* the seconds of the game that starts */
static int load(const char *line)
{
    SAVE_ClearMemory(&gameTrackerX);
    gameTrackerX.currentTime = 0;
    open_menu(LOAD);
    choose(line);
    SHOWS("started");

    return (int)gameTrackerX.currentTime;
}

/* --- one kind of save --- */

static void test_card(void)
{
    static CardFile after;
    int i;

    scenario = "no card file: a new game starts, and the card is there";
    empty_folder();
    LISTS(LOAD, "started");
    CHECK((read_file(DEFAULT, after) == CARD) && (memcmp(after, "MC", 2) == 0));

    scenario = "the first save";
    LISTS(SAVE, "create back");
    save("create", 100);
    LISTS(LOAD, "a new back");
    LISTS(SAVE, "a create back");
    CHECK((read_file(DEFAULT, after) == CARD) && (memcmp(&after[FRAME + 10], RETAIL_ID "kain a", 19) == 0));

    scenario = "three saves, each with its own game";
    save("create", 200);
    save("create", 300);
    LISTS(LOAD, "a b c new back");
    LISTS(SAVE, "a b c back");
    CHECK((load("a") == 100) && (load("b") == 200) && (load("c") == 300));

    scenario = "a save over another";
    save("b", 250);
    LISTS(LOAD, "a b c new back");
    CHECK((load("a") == 100) && (load("b") == 250) && (load("c") == 300));

    scenario = "another game's file stays";
    empty_folder();
    LISTS(LOAD, "started");
    other_game(9);
    CHECK(read_file(DEFAULT, before) == CARD);
    save("create", 100);
    save("create", 200);
    LISTS(SAVE, "a b back");
    CHECK(read_file(DEFAULT, after) == CARD);
    CHECK(other_stays(after, 9));

    scenario = "another game's file leaves too little room, or none";

    for (i = 13; i <= 15; i += 2)
    {
        empty_folder();
        LISTS(LOAD, "started");
        other_game(i);
        open_menu(SAVE);
        TITLE((i == 15) ? "full" : "not enough");
        choose("back");
    }

    scenario = "a file that is no card stays as it is";
    empty_folder();
    memset(before, 'x', sizeof(before));
    write_file(DEFAULT, before, 1000);
    open_menu(SAVE);
    TITLE("no card");
    choose("back");
    CHECK(has(DEFAULT, before, 1000));

    scenario = "a card that the player names";
    empty_folder();
    strcpy(named, path_of("mine.mcd"));
    save("create", 100);
    CHECK(load("a") == 100);
    CHECK((read_file("mine.mcd", after) == CARD) && (read_file(DEFAULT, after) == 0));
}

#ifdef VERSION_RETAIL

/* --- two kinds of save --- */

static void play(int withUncut)
{
    uncut = withUncut;
    start();
}

static void test_apart(void)
{
    static const struct { const char *name; int card; } row[] =
    {
        { "each has its own card", 0 }, { "both on a card that the player names", 1 }
    };
    static CardFile card;
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        empty_folder();

        if (row[i].card)
        {
            strcpy(named, path_of("mine.mcd"));
        }

        save("create", 100);
        save("create", 200);
        play(1);
        LISTS(LOAD, "started");
        LISTS(SAVE, "create back");
        minute = 700;
        save("create", 1100);
        LISTS(LOAD, "a new back");
        CHECK(load("a") == 1100);

        play(0);
        LISTS(LOAD, "a b new back");
        CHECK((load("a") == 100) && (load("b") == 200));
        minute = 0;
        save("a", 150);

        play(1);
        LISTS(LOAD, "a new back");
        CHECK(load("a") == 1100);
        save("a", 1150);

        play(0);
        CHECK((load("a") == 150) && (load("b") == 200));
        CHECK(read_file(UNCUT, card) == (row[i].card ? 0 : CARD));
        CHECK(read_file(DEFAULT, card) == (row[i].card ? 0 : CARD));
    }

    scenario = "a card of the other kind, given by its name";
    empty_folder();
    save("create", 100);
    play(1);
    minute = 700;
    save("create", 1100);
    strcpy(named, path_of(DEFAULT));
    LISTS(LOAD, "started");
    play(0);
    strcpy(named, path_of(UNCUT));
    LISTS(LOAD, "started");
}

/* A card from before, when both had the same name. Each save has its minute. 0: retail without the cycle */
static void old_card(int a, int b, int c)
{
    int minutes[] = { a, b, c };
    int i;

    empty_folder();

    for (i = 0; (i < 3) && (minutes[i] >= 0); i++)
    {
        minute = minutes[i];
        save("create", (i + 1) * 100);
    }

    minute = 0;
    size = read_file(DEFAULT, before);
}

static void test_move(void)
{
    static const struct { const char *name; int minutes[3]; const char *uncut, *retail; } row[] =
    {
        { "the first save is from -uncut", { 33, 0, 0 }, "a new back", "b c new back" },
        { "the first and the last minute of the day", { 1, 0, 1439 }, "a c new back", "b new back" },
        { "all are from -uncut", { 700, 800, 900 }, "a b c new back", "started" },
        { "retail saves with the time of day", { RETAIL | 700, 800, RETAIL }, "b new back", "a c new back" },
        { "retail saves with the first and the last minute", { RETAIL | 1, RETAIL | 1439, 1 }, "c new back", "a b new back" },
        { "none is from -uncut", { 0, 0, 0 }, "started", "a b c new back" },
        { "a card without saves", { -1, -1, -1 }, "started", "started" }
    };
    static CardFile card, moved;
    int i, j;

    for (i = 0; i < COUNT(row); i++)
    {
        int moves = 0;

        scenario = row[i].name;
        old_card(row[i].minutes[0], row[i].minutes[1], row[i].minutes[2]);
        play(1);
        LISTS(LOAD, row[i].uncut);
        CHECK(read_file(UNCUT, moved) == CARD);
        CHECK(read_file(DEFAULT, card) == size);

        for (j = 0; j <= BLOCKS * FRAME; j += FRAME)
        {
            CHECK((moved[j + FRAME - 1] == checksum(&moved[j])) && (!size || (card[j + FRAME - 1] == checksum(&card[j]))));
        }

        for (j = 0; (j < 3) && (row[i].minutes[j] >= 0); j++)
        {
            int fromUncut = (row[i].minutes[j] > 0) && (row[i].minutes[j] < RETAIL);
            const unsigned char *there = fromUncut ? moved : card;
            char letter[] = { (char)('a' + j), '\0' };

            /* the save has the same bytes at the same place, and is free on the other card */
            CHECK(memcmp(&there[(1 + j * 3) * BLOCK], &before[(1 + j * 3) * BLOCK], 3 * BLOCK) == 0);
            CHECK(((fromUncut ? card : moved)[(1 + j * 3) * FRAME] & 0xF0) == FREE);
            play(fromUncut);
            CHECK(load(letter) == (j + 1) * 100);
            moves += fromUncut;
        }

        play(0);
        LISTS(LOAD, row[i].retail);

        /* the way back, and no write when nothing moves */
        CHECK(has(BACKUP, before, moves ? CARD : 0));
        CHECK(moves || !size || has(DEFAULT, before, CARD));
    }

    scenario = "the saves move one time";
    old_card(33, 0, 0);
    play(1);
    LISTS(LOAD, "a new back");
    play(0);
    minute = 50;
    save("create", 400);        /* an old version of the port saves on this card again */
    play(1);
    LISTS(LOAD, "a new back");
    CHECK(load("a") == 100);

    scenario = "the freed blocks have room for new saves";
    old_card(33, 34, 0);
    play(1);
    save("create", 500);
    LISTS(SAVE, "a b c back");
    CHECK((load("a") == 100) && (load("b") == 200) && (load("c") == 500));
    play(0);
    save("create", 600);
    save("create", 700);
    LISTS(SAVE, "a b c back");
    CHECK((load("a") == 600) && (load("b") == 700) && (load("c") == 300));

    scenario = "another game's file stays on the old card";
    old_card(33, -1, -1);
    other_game(9);
    read_file(DEFAULT, before);
    play(1);
    LISTS(SAVE, "a create back");
    CHECK((read_file(DEFAULT, card) == CARD) && (read_file(UNCUT, moved) == CARD));
    CHECK(other_stays(card, 9));
    CHECK((moved[7 * FRAME] == (FREE | 1)) && (moved[15 * FRAME] == (FREE | 3)));

    scenario = "with a card that the player names, nothing moves";
    old_card(33, 0, 0);
    play(1);
    strcpy(named, path_of("mine.mcd"));
    LISTS(LOAD, "started");
    CHECK(has(DEFAULT, before, CARD) && has(UNCUT, before, 0));
}

static void test_faults(void)
{
    static const struct { const char *name; int block; const char *next; } chain[] =
    {
        { "a chain that has no end", 3, "\0" }, { "a chain that leads to its middle", 3, "\1" },
        { "a chain that leaves the card", 2, "\xF0\xFF" }, { "a chain into the next save", 3, "\3" }
    };
    static const struct { const char *name; int at; const char *value; int bytes, size; } stays[] =
    {
        { "a file with the time's bits that is no save of the game", FRAME + 10, "BASLUS-00708OTHER", 18, CARD },
        { "a save of another version", BLOCK + 384 + 6, "\0", 2, CARD },
        { "the old card is cut off after its first save", 0, "MC", 2, 4 * BLOCK }
    };
    static CardFile card;
    int i;

    for (i = 0; i < COUNT(chain); i++)
    {
        scenario = chain[i].name;
        old_card(33, 0, -1);
        spoil(chain[i].block * FRAME + 8, chain[i].next, 2);
        play(1);
        LISTS(LOAD, "a new back");
        play(0);
        LISTS(LOAD, "b new back");
        CHECK(load("b") == 200);
    }

    for (i = 0; i < COUNT(stays); i++)
    {
        scenario = stays[i].name;
        old_card(33, 0, -1);
        spoil(stays[i].at, stays[i].value, stays[i].bytes);
        read_file(DEFAULT, before);
        write_file(DEFAULT, before, stays[i].size);
        play(1);
        LISTS(LOAD, "started");
        CHECK(has(DEFAULT, before, stays[i].size) && has(BACKUP, before, 0) && (read_file(UNCUT, card) == CARD));
    }

    scenario = "a save with a chain that leaves the card does not load, and the other save does";
    old_card(0, 0, -1);
    spoil(2 * FRAME + 8, "\xF0\xFF", 2);
    open_menu(LOAD);
    choose("a");
    TITLE("load failed");
    choose("continue");
    CHECK(load("b") == 200);

    scenario = "saves of two languages have the same letter";
    old_card(33, 34, 0);
    spoil(4 * FRAME + 10, "BESLES-02024kain a", 18);
    play(1);
    LISTS(LOAD, "a new back");
    CHECK(load("a") == 100);
    CHECK((read_file(DEFAULT, card) == CARD) && (card[FRAME] == (FREE | 1)) && (card[4 * FRAME] == FIRST));

    scenario = "the new card cannot be written: the old one stays as it is";
    old_card(33, 0, 0);
    CHECK(symlink("/no such folder/card", path_of(UNCUT)) == 0);
    play(1);
    LISTS(LOAD, "started");
    CHECK(has(DEFAULT, before, CARD) && has(BACKUP, before, 0));

    scenario = "no copy of the old card can be written: the old one stays as it is";
    old_card(33, 0, 0);
    CHECK(mkdir(path_of(BACKUP), 0755) == 0);
    play(1);
    LISTS(LOAD, "a new back");
    CHECK(has(DEFAULT, before, CARD));
}

#endif

int main(void)
{
    static InstanceList none;

    scenario = "the game folder";
    CHECK(mkdtemp(folder) != NULL);
    gameTrackerX.instanceList = &none;
    gameTrackerX.menu = &menu;

    test_card();
#ifdef VERSION_RETAIL
    test_apart();
    test_move();
    test_faults();
#endif

    empty_folder();
    CHECK(rmdir(folder) == 0);

    return 0;
}
