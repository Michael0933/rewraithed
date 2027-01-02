/*
 * Subtitles and the language (subtitles.c, language.c, subtitle_files.c, game_options.c) with the game's
 * voices (VOICEXA.c), texts (LOCALSTR.c), menus (MENU.c, MENUDEFS.c) and letters (FONT.c). The texts are invented,
 * in an invented Remaster and Steam library. The test moves the drive's head, and reads the letters that come out.
 */
#include "common.h"
#include "language.h"
#include "lost_levels.h"
#include "settings.h"
#include "subtitle_files.h"
#include "subtitles.h"
#include "uncut_content.h"
#include "Game/VOICEXA.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MENU/MENUDEFS.h"
#include "Game/PSX/AADLIB.h"
#include "../common/game_folder.h"
#include "../common/letters.h"
#include "../common/menu_page.h"
#include "../common/psycross.h"

enum { VOICES_ON = 0x80000, PAUSED = 6, PLAYS = 2, FILE_START = 1000, SECOND = 150, SECONDS = 4 };
enum { UP = 1, DOWN = 2, CROSS = 0x80 };
enum { LINE = 8, OTHER = 10, NO_TEXT = 0 };     /* voices of the first file: with a name, and without */

int options_menu(void *gt, int index);
void putVoiceCommand(XAVoiceTracker *vt, unsigned char voiceCmd, unsigned char nextVoiceStatus, int voiceCmdParam);

extern XAVoiceTracker voiceTracker;
extern XAVoiceListEntry *voiceList;

GameTracker gameTrackerX;
PortSettings port_settings;

static char ini[100];
static PrimPool pool;
static unsigned long *table[4];
static int boxes, dual_shock;
static int spoken, dub;     /* the language that is heard, and its sectors */
static int early_end;       /* the sectors of a voice that -uncut ends before its sound does. 0: none */
static struct { int x[4], y[4]; } box[4];

const char *port_ini_path(void) { return ini; }
void port_osd_draw(void) { }
void MENUFACE_ChangeStateRandomly(int index) { (void)index; }
void GAMEPAD_DisplayControllerStatus(int ypos) { (void)ypos; }
int GAMEPAD_ControllerIsDualShock(void) { return dual_shock; }
int GAMEPAD_DualShockEnabled(void) { return 1; }
void SpuSetCommonAttr(SpuCommonAttr *attr) { (void)attr; }
int port_voices_spoken(void) { return spoken; }
static int sound_length(int sectors) { return (spoken == LANGUAGE_ENGLISH) ? sectors : dub; }
int port_voices_line(int voice, int sectors) { (void)voice; return early_end ? early_end : sound_length(sectors); }
int port_uncut_voice_whole(int voice, int sectors) { return early_end ? sound_length(voiceList[voice].length) : sectors; }
unsigned long SndPlay(unsigned int sample) { (void)sample; return 0; }
int *port_daylight_option(void) { return &port_settings.dayNight; }
void port_daylight_update(void) { }
void port_daylight_restore(void) { }
void aadStartMusicMasterVolFade(int volume, int step, void (*done)()) { (void)volume, (void)step, (void)done; }

/* the disc's table: "disc <number>" for each text, and the voices */
long *LOAD_ReadFileFromCD(char *name, int type)
{
    static struct { LocalizationHeader header; int at[LOCALSTR_NUM_ITEMS]; char text[LOCALSTR_NUM_ITEMS][10]; XAVoiceListEntry voices[SUBTITLE_VOICES]; } table;
    int i;

    (void)name, (void)type;
    table.header.XATableOffset = offsetof(__typeof__(table), voices);
    table.header.numStrings = LOCALSTR_NUM_ITEMS;

    for (i = 0; i < LOCALSTR_NUM_ITEMS; i++)
    {
        table.at[i] = offsetof(__typeof__(table), text) + i * sizeof(table.text[0]);
        snprintf(table.text[i], sizeof(table.text[i]), "disc %d", i);
    }

    strcpy(table.text[LOCALSTR_done], "done");
    return (long *)&table;
}

/* a part of the box, behind the letters. Each part comes two times, which makes it darker */
void DRAW_TranslucentQuad(short x0, short y0, short x1, short y1, short x2, short y2, short x3, short y3, short r, short g, short b, short abr, PrimPool *primPool, unsigned long **ot)
{
    int x[4] = { x0, x1, x2, x3 }, y[4] = { y0, y1, y2, y3 };

    CHECK((primPool == &pool) && (ot == &table[1]) && (r + g + b + abr == 0) && (boxes < COUNT(box)));
    memcpy(box[boxes].x, x, sizeof(x));
    memcpy(box[boxes++].y, y, sizeof(y));
}

/* --- the drive: it completes each command at once, and the test moves its head --- */

static int head;
static CdlCB complete;

CdlCB CdSyncCallback(CdlCB func)
{
    CdlCB old = complete;

    complete = func;
    return old;
}

int CdControl(u_char com, u_char *param, u_char *result)
{
    (void)com, (void)param;
    complete(CdlComplete, result);
    return 1;
}

int CdControlB(u_char com, u_char *param, u_char *result)
{
    (void)param;
    CHECK(com == CdlGetlocL);
    CdIntToPos(head, (CdlLOC *)result);
    result[3] = 2;
    return 1;
}

/* --- files --- */

/* in the game's folder, with the separators of Windows */
static const char *in_windows(const char *name)
{
    static char path[300];
    char *at;

    snprintf(path, sizeof(path), "%s", in_folder(name));

    for (at = path; *at != '\0'; at++)
    {
        *at = (*at == '/') ? '\\' : *at;
    }

    return path;
}

/* the Remaster's text of LINE and of OTHER, in the game's folder, and the player's own files */
#define LINE_FILE   "lost/text/en/FEMALE10.TXT"
#define OTHER_FILE  "lost/text/en/RONIN05.TXT"
#define OWN_LINE    "subtitles/en/8.txt"
#define OWN_NO_TEXT "subtitles/en/0.txt"

/* --- play --- */

static void tick(void)
{
    VOICEXA_Tick();
    VOICEXA_Tick();     /* a command goes through the queue of the voices, then through the drive's */
}

static void frame(void)
{
    const unsigned long *at;

    pool.nextPrim = pool.prim;
    pool.lastPrim = pool.prim + COUNT(pool.prim);
    boxes = letters = 0;
    port_subtitles_draw();

    for (at = pool.prim; at < pool.nextPrim; at += getlen(at) + 1)
    {
        read_letter((const POLY_FT4 *)at);
    }
}

/* the head is so many milliseconds after the start of the line */
static void hear(int time)
{
    head = FILE_START + time * SECOND / 1000;
    tick();
    frame();
}

static void speak(int voice)
{
    VOICEXA_Play(voice, 0);
    tick();
    hear(0);
    CHECK(voiceTracker.voiceStatus == PLAYS);
}

/* The box of a hint around the letters: two halves, each with a point at half the height. It is
 * below the letters of a hint, and in English also below its box, which ends at 213. In one row an accent is a bit above it */
static void check_box(int x0, int x1, int y0, int y1)
{
    int left = box[0].x[2], top = box[0].y[2], right = box[0].x[3], bottom = box[0].y[3], i;

    CHECK((boxes == 4) && (memcmp(&box[0], &box[2], 2 * sizeof(box[0])) == 0));
    CHECK((left <= x0) && (right >= x1) && (top <= y0 + (bottom - top < 16)) && (bottom >= y1));
    CHECK((left - 14 >= 0) && (right + 14 <= 512) && (top >= (port_language() ? 211 : 213)) && (bottom <= 240));
    CHECK((box[0].x[1] == left) && (box[0].y[1] == bottom));
    CHECK((box[1].x[0] == left) && (box[1].y[0] == top) && (box[1].x[1] == right) && (box[1].y[1] == bottom));
    CHECK((box[1].x[2] == right) && (box[1].y[2] == top));
    CHECK((box[0].x[0] == left - 14) && (box[1].x[3] == right + 14));

    for (i = 0; i < 2; i++)
    {
        CHECK(abs(2 * box[i].y[3 * i] - top - bottom) <= 1);
    }
}

/* a frame shows exactly this text, in so many rows */
static void check_text(const char *text, int rows, int line)
{
    int x0 = 512, x1 = 0, y0 = 240, y1 = 0, i;

    if (*text == '\0')
    {
        if ((letters != 0) || (boxes != 0))
        {
            fprintf(stderr, "%s %s (%d): a text\n", VARIANT, scenario, line);
            abort();
        }

        return;
    }

    for (i = 0; i < letters; i++)
    {
        x0 = MIN(x0, letter[i].x0), x1 = MAX(x1, letter[i].x1);
        y0 = MIN(y0, letter[i].y0), y1 = MAX(y1, letter[i].y1);
    }

    if (shows(text, ANY) != 2)
    {
        fprintf(stderr, "%s %s (%d): not \"%s\"\n", VARIANT, scenario, line, text);
        abort();
    }

    CHECK(letters == text_parts(text));
    check_box(x0, x1, y0, y1);
    CHECK((x0 >= 30) && (x1 <= 482) && (abs(x0 + x1 - 512) <= 8));
    CHECK((y0 >= 211) && (y1 <= 239) && ((y1 - y0 > 14) == (rows == 2)));
}

#define SHOWS(text)         check_text(text, 1, __LINE__)
#define SHOWS_TWO(text)     check_text(text, 2, __LINE__)
#define SHOWS_NOTHING()     check_text("", 0, __LINE__)

/* no voice, and subtitles on, which is the default */
static void begin(const char *name)
{
    int i;

    scenario = name;
    memset(&gameTrackerX, 0, sizeof(gameTrackerX));
    memset(&voiceTracker, 0, sizeof(voiceTracker));
    gameTrackerX.debugFlags = VOICES_ON;
    gameTrackerX.sound.gVoiceOn = 1;
    gameTrackerX.primPool = &pool;
    gameTrackerX.drawOT = table;
    gameTrackerX.fps30Count = 500;
    voiceTracker.xaFileInfo[0].startPos = FILE_START;
    port_settings_defaults(&port_settings);
    CHECK(port_settings.subtitles);

    for (i = 0; i < SUBTITLE_VOICES; i++)
    {
        voiceList[i].length = SECONDS * SECOND;
    }
}

/* --- the forms of a file --- */

#define TWENTY      "abcdefghij klmnopqr "
#define HUNDRED     TWENTY TWENTY TWENTY TWENTY TWENTY
#define THOUSAND    HUNDRED HUNDRED HUNDRED HUNDRED HUNDRED HUNDRED HUNDRED HUNDRED HUNDRED HUNDRED

static void test_files(void)
{
    static const char timed[] = "[0:00:000] first\r\n[0:01:250] second\r\n[0:02:000]\r\n[0:03:000] last";
    static const char mixed[] = "first\r\n[0:02:500] second\r\n";
    static const struct { const char *name, *bytes; int time; const char *text; } row[] =
    {
        { "one text for the whole line", "a line", 3900, "a line" },
        { "a list: the first text", timed, 1200, "first" },
        { "a list: the second text at its time", timed, 1260, "second" },
        { "a list: an empty text", timed, 2500, "" },
        { "a list that starts later", "[0:01:000] late", 900, "" },
        { "a list whose first text has no time", mixed, 2600, "second" },
        { "line ends of Linux", "[0:00:000] first\n[0:01:000] second\n\n", 1100, "second" },
        { "capitals and signs that the font lacks", "Kain \xE2\x80\x93 No; Go\xE2\x82\xAC oN", 0, "kain - no, go on" },
        { "accents, also at the start of a word", "\xC3\x89l \xC3\xA9 \xC2\xBFQu\xC3\xA9? Stra\xC3\x9F" "e \xC5\x93uf\xE2\x80\xA6 no", 0, "Cl C YquC? straGe oeuf... no" },
        { "an accent that is cut off", "si \xC3", 0, "si" },
        { "the mark of UTF-8 before the first time", "\xEF\xBB\xBF[0:01:000] second", 900, "" },
        { "minutes", "first\n[1:00:000] second", 3900, "first" },
        { "a long file", THOUSAND "\n[0:01:000] second", 1100, "second" },
        { "no file", NULL, 0, "" },
        { "an empty file", "", 0, "" },
        { "a file with only an end of line", "\r\n", 0, "" },
        { "a time that is cut off", "[0:0", 0, "" },
        { "a damaged time between two good ones", "[0:00:000] first\n[x:01:000] no\n[0:02:000] second", 1500, "first" },
        { "the text after a damaged time", "[0:00:000] first\n[x:01:000] no\n[0:02:000] second", 2100, "second" },
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        begin(row[i].name);
        write_text(LINE_FILE, row[i].bytes);
        speak(LINE);
        hear(row[i].time);
        SHOWS(row[i].text);
    }

    begin("a voice that has no text");
    speak(NO_TEXT);
    SHOWS_NOTHING();

    begin("a voice after the last one of the table");
    port_subtitles_voice(SUBTITLE_VOICES);
    frame();
    SHOWS_NOTHING();

    begin("a long text has two rows");
    write_text(LINE_FILE, "this text is so long that one row of the screen does not have the room for all of its words");
    speak(LINE);
    SHOWS_TWO("this text is so long that one row of the screen does not have the room for all of its words");

    begin("a text for three rows becomes two texts, each for half of the time");
    write_text(LINE_FILE, "[0:00:000] first\n[0:01:000] " HUNDRED "x " TWENTY "\n[0:03:000] last");
    speak(LINE);
    hear(1900);
    SHOWS_TWO(TWENTY TWENTY TWENTY "abcdefghij");
    hear(2100);
    SHOWS("klmnopqr " TWENTY "x abcdefghij klmnopqr");
    hear(3100);
    SHOWS("last");

    begin("the same at the end of the voice");
    write_text(LINE_FILE, HUNDRED "x " TWENTY);
    speak(LINE);
    hear(SECONDS * 500 - 50);
    SHOWS_TWO(TWENTY TWENTY TWENTY "abcdefghij");
    hear(SECONDS * 500 + 50);
    CHECK(shows("x abcdefghij klmnopqr", ANY) == 2);

    begin("a full list, and its last texts need three rows");
    {
        static char bytes[2048];

        for (i = 0; i < SUBTITLE_ENTRIES; i++)
        {
            snprintf(bytes + strlen(bytes), sizeof(bytes) - strlen(bytes), "[0:01:%03d] %s\n", i, (i < SUBTITLE_ENTRIES - 4) ? "short" : HUNDRED "x " TWENTY);
        }

        write_text(LINE_FILE, bytes);
        speak(LINE);
        hear(1010);
        SHOWS("short");
    }

    begin("a list that is far too long");
    {
        static char bytes[21 * 200 + 1];

        for (i = 0; i < 200; i++)
        {
            snprintf(bytes + strlen(bytes), 22, "[0:00:%03d] number %02d\n", i, i % 100);
        }

        write_text(LINE_FILE, bytes);
        speak(LINE);
        SHOWS("number 00");
        hear(20);
        SHOWS("number 20");
        hear(3000);
        CHECK(letters > 0);
    }
}

/* The player's own files. Here the Remaster's file has a text for LINE, and none for NO_TEXT. */
static void test_own_files(void)
{
    static const struct { const char *name; int voice; const char *file, *bytes, *text; } row[] =
    {
        { "a text for a voice that has none", NO_TEXT, OWN_NO_TEXT, "[0:00:000] his own", "his own" },
        { "his own text in place of the Remaster's", LINE, OWN_LINE, "his own", "his own" },
        { "an empty file takes the text away", LINE, OWN_LINE, "", "" },
        { "without his file the Remaster's is back", LINE, OWN_LINE, NULL, "a line" },
    };
    int i;

    make_folders("subtitles/en");
    write_text(LINE_FILE, "a line");

    for (i = 0; i < COUNT(row); i++)
    {
        begin(row[i].name);
        write_text(row[i].file, row[i].bytes);
        speak(row[i].voice);
        SHOWS(row[i].text);
    }
}

/* --- the clock --- */

static void test_clock(void)
{
    static const char list[] = "[0:00:000] first\n[0:02:000] second";

    begin("a line that waits in the queue has no text yet");
    write_text(LINE_FILE, "a line");
    write_text(OTHER_FILE, "another one");
    speak(LINE);
    VOICEXA_Play(OTHER, 1);
    hear(1000);
    SHOWS("a line");

    scenario = "the next line takes the place of the one before";
    head = FILE_START + SECONDS * SECOND;
    tick();
    CHECK(voiceTracker.voiceStatus == 0);
    tick();
    frame();
    SHOWS("another one");

    scenario = "and stays for its own second";
    gameTrackerX.fps30Count += 100;
    hear(3990);
    tick();
    CHECK(voiceTracker.voiceStatus == 0);
    frame();
    SHOWS("another one");

    begin("a new line starts at its first text, before the drive is there");
    write_text(LINE_FILE, list);
    speak(LINE);
    hear(3000);
    SHOWS("second");
    VOICEXA_Play(LINE, 0);
    VOICEXA_Tick();
    CHECK(voiceTracker.voiceStatus == 1);
    frame();
    SHOWS("first");

    begin("a pause stops the text");
    speak(LINE);
    hear(1000);
    VOICEXA_Pause();
    tick();
    gameTrackerX.gameMode = PAUSED;
    gameTrackerX.fps30Count += 300;
    frame();
    SHOWS_NOTHING();
    gameTrackerX.gameMode = 0;
    VOICEXA_Resume();
    VOICEXA_Tick();
    frame();
    SHOWS("first");
    hear(2100);
    SHOWS("second");

    begin("the last text stays for a second after the voice");
    speak(LINE);
    hear(3990);
    tick();
    CHECK(voiceTracker.voiceStatus == 0);
    frame();
    SHOWS("second");
    gameTrackerX.fps30Count += 29;
    frame();
    SHOWS("second");
    gameTrackerX.fps30Count++;
    frame();
    SHOWS_NOTHING();
    gameTrackerX.fps30Count = 500;
    frame();
    SHOWS_NOTHING();

    begin("an empty text after the voice takes the last one away");
    write_text(LINE_FILE, "a line\n[0:04:500]");
    speak(LINE);
    hear(3990);
    tick();
    frame();
    gameTrackerX.fps30Count += 14;
    frame();
    SHOWS("a line");
    gameTrackerX.fps30Count += 3;
    frame();
    SHOWS_NOTHING();

    begin("a new level takes it away at once");
    write_text(LINE_FILE, "a line");
    speak(LINE);
    hear(3990);
    tick();
    frame();
    SHOWS("a line");
    gameTrackerX.fps30Count = 0;
    frame();
    SHOWS_NOTHING();

    begin("a voice that is stopped takes its text with it");
    speak(LINE);
    hear(1000);
    SHOWS("a line");
    putVoiceCommand(&voiceTracker, 1, 0, 0);
    tick();
    frame();
    SHOWS_NOTHING();

    begin("off: no text, and no file is read");
    port_settings.subtitles = 0;
    opened = 0;
    speak(LINE);
    hear(1000);
    SHOWS_NOTHING();
    CHECK(opened == 0);

    scenario = "on in the middle of a line";
    port_settings.subtitles = 1;
    frame();
    SHOWS("a line");
    CHECK(opened == 1);
    hear(1100);
    CHECK(opened == 1);
}

/* --- the option, its page and the copy --- */

/* its file of a voice, or of the menus */
static const char *remaster_file(int language, const char *name)
{
    static char path[200];

    snprintf(path, sizeof(path), REMASTER "/1/TEXT/%s/%s.TXT", language_folder[language], name);
    return path;
}

/* Each text is the name of its file, with the language when it is not English. */
static void make_remaster(void)
{
    char bytes[20];
    int l, i;

    make_folders(REMASTER "/1/AREA");
    write_bytes(REMASTER "/1/TEXTURES.BIG", "");

    for (l = 0; l < LANGUAGE_COUNT; l++)
    {
        make_folders(l == 0 ? REMASTER "/1/TEXT/EN" : l == 1 ? REMASTER "/1/TEXT/FR" : l == 2 ? REMASTER "/1/TEXT/DE" : l == 3 ? REMASTER "/1/TEXT/IT" : REMASTER "/1/TEXT/ES");
        write_bytes(remaster_file(l, "OTHER"), "not of a voice");
        write_bytes(remaster_file(l, "STRINGS"), "");

        for (i = 0; i < SUBTITLE_VOICES; i++)
        {
            if (subtitle_names[i][0] != '\0')
            {
                snprintf(bytes, sizeof(bytes), "%s%s%s", subtitle_names[i], (l > 0) ? " " : "", (l > 0) ? language_folder[l] : "");
                write_bytes(remaster_file(l, subtitle_names[i]), bytes);
            }
        }
    }
}

/* 1: all texts of this language are in the game's folder */
static int copied(int language)
{
    static const char *const complete[LANGUAGE_COUNT] =
    {
        "lost/text/en/COMPLETE.TXT", "lost/text/fr/COMPLETE.TXT", "lost/text/de/COMPLETE.TXT", "lost/text/it/COMPLETE.TXT", "lost/text/es/COMPLETE.TXT"
    };

    return has(complete[language]);
}

/* what the file has for the subtitles, and nothing else of it changed */
static int saved(void)
{
    static PortSettings file;

    port_settings_defaults(&file);
    CHECK(port_settings_load(&file, ini) && !file.vsync && (file.cameraSensitivity == 9));

    return file.subtitles;
}

/* The game starts with this file. Its texts, as the player sees them on the page */
static void start_game(const char *name)
{
    begin(name);
    CHECK(port_settings_load(&port_settings, ini));
    port_language_start();
    port_subtitles_start();
    menu = (menu_t){ .opaque = &gameTrackerX, .nmenus = 1 };
    gameTrackerX.menu = &menu;
    menu_push(&menu, options_menu);
    press_line(port_text(TEXT_GAME), menu_ctrl_engage);
}

/* a button of the pad: the line of the cursor after it */
static const char *key(int button)
{
    gameTrackerX.controlCommand[0][1] = button;
    menu_build(&menu);
    menu_run(&menu);
    menu_build(&menu);

    return menu.items[menu.stack[menu.nmenus - 1].index].text;
}

#define PAGE_OF(language, subtitles) "day/night cycle: off, language: " language ", subtitles: " subtitles ", hints: on, done"
#define PAGE(subtitles) PAGE_OF("english", subtitles)
#define CURSOR(button, line) CHECK(strcmp(key(button), line) == 0)

static void remove_texts(void)
{
    char shell[100];

    snprintf(shell, sizeof(shell), "rm -rf %s/lost/text", folder);
    CHECK(system(shell) == 0);
}

static void test_option(void)
{
    static const char settings[] = "[Display]\nVSync=No\n[Controls]\nCameraSensitivity=9\n";
    static char bytes[sizeof(settings) + 1];
    FILE *f;

    remove_texts();
    make_folders("lost/text/en");
    write_bytes("rewraithed.ini", settings);
    write_text(LINE_FILE, "a copy that was cut off");
    write_text(OWN_LINE, "his own");

    start_game("no Remaster: the cursor cannot reach the row, no text, and the file stays as it is");
    SHOWS_LINES(PAGE_OF("no files", "no files"));
    CURSOR(0, "day/night cycle: off");
    CURSOR(DOWN, "hints: on");
    CURSOR(DOWN, "done");
    CURSOR(DOWN, "day/night cycle: off");
    CURSOR(UP, "done");
    CURSOR(UP, "hints: on");
    CURSOR(UP, "day/night cycle: off");
    opened = 0;
    speak(LINE);
    SHOWS_NOTHING();
    CHECK(opened == 0);
    f = __real_port_fopen(ini, "rb");
    CHECK((f != NULL) && (fread(bytes, 1, sizeof(bytes), f) == strlen(settings)) && (strcmp(bytes, settings) == 0));
    fclose(f);
    write_text(OWN_LINE, NULL);

    make_remaster();
    remove(in_folder(remaster_file(LANGUAGE_ENGLISH, subtitle_names[478])));
    start_game("a Remaster that lacks a file: the same, and the copy does not count");
    SHOWS_LINES(PAGE("no files"));
    CHECK(!copied(LANGUAGE_ENGLISH));

    make_remaster();
    start_game("the Remaster is there at the next start: on, with a copy of the voices' files only");
    SHOWS_LINES(PAGE("on"));
    CHECK(saved() && copied(LANGUAGE_ENGLISH));
    CHECK(has("lost/text/en/RAZORC30.TXT") && has(LINE_FILE) && !has("lost/text/en/OTHER.TXT"));
    speak(LINE);
    SHOWS("female10");

    scenario = "off";
    CURSOR(DOWN, "language: english");
    CURSOR(DOWN, "subtitles: on");
    CURSOR(CROSS, "subtitles: off");
    CHECK(!port_settings.subtitles && !saved());
    frame();
    SHOWS_NOTHING();

    remove_texts();
    start_game("the player's own no stays, and copies nothing");
    SHOWS_LINES(PAGE("off"));
    CHECK(!has("lost/text"));

    scenario = "on again: now it copies";
    press_line("subtitles", menu_ctrl_right);
    SHOWS_LINES(PAGE("on"));
    CHECK(saved() && copied(LANGUAGE_ENGLISH));

    remove(in_folder(REMASTER "/1/TEXTURES.BIG"));
    start_game("the copy is enough, without the Remaster. There is only English");
    SHOWS_LINES(PAGE_OF("no files", "on"));
    press_line("subtitles", menu_ctrl_left);
    press_line("subtitles", menu_ctrl_left);
    SHOWS_LINES(PAGE_OF("no files", "on"));
    press_line("subtitles", menu_ctrl_left);

    remove_texts();
    make_remaster();
    remove(in_folder(remaster_file(LANGUAGE_ENGLISH, subtitle_names[478])));
    start_game("the copy fails when he turns it on: the cursor leaves the row, and the next start tries again");
    CURSOR(DOWN, "language: english");
    CURSOR(DOWN, "subtitles: off");
    CURSOR(CROSS, "hints: on");
    SHOWS_LINES(PAGE("no files"));
    CHECK(saved());
    CURSOR(UP, "language: english");
    make_remaster();
    start_game("the next start");
    SHOWS_LINES(PAGE("on"));
}

/* --- the language --- */

#define MANIFEST    "home/.local/share/Steam/steamapps/appmanifest_2521380.acf"

static void write_language(const char *line)
{
    char bytes[200];

    snprintf(bytes, sizeof(bytes), "\"AppState\"\n{\n\t\"name\"\t\t\"english\"\n%s}\n", line);
    write_text(MANIFEST, bytes);
}

/* the language of the first start */
static void test_first_language(void)
{
    static const struct { const char *name, *line, *setting; int language; } row[] =
    {
        { "Steam's language", "\t\"language\"\t\t\"french\"\n", "Auto", LANGUAGE_FRENCH },
        { "the last one", "\t\"language\"\t\t\"spanish\"\n", "Auto", LANGUAGE_SPANISH },
        { "one that the game does not have", "\t\"language\"\t\t\"russian\"\n", "Auto", LANGUAGE_ENGLISH },
        { "Steam does not tell", "", "Auto", LANGUAGE_ENGLISH },
        { "the player's choice comes first", "\t\"language\"\t\t\"french\"\n", "German", LANGUAGE_GERMAN },
        { "his choice is English", "\t\"language\"\t\t\"french\"\n", "English", LANGUAGE_ENGLISH },
        { "a damaged setting", "\t\"language\"\t\t\"italian\"\n", "x", LANGUAGE_ITALIAN },
    };
    char settings[60];
    int i;

    make_remaster();

    for (i = 0; i < COUNT(row); i++)
    {
        write_language(row[i].line);
        snprintf(settings, sizeof(settings), "Language=%s\nVSync=No\nCameraSensitivity=9\n", row[i].setting);
        write_text("rewraithed.ini", settings);
        start_game(row[i].name);
        CHECK((port_language() == row[i].language) && ((int)localstr_get_language() == row[i].language));
        CHECK(copied(row[i].language));
    }

    remove(in_folder(MANIFEST));
    write_text("rewraithed.ini", "VSync=No\nCameraSensitivity=9\n");
    start_game("no file of Steam");
    CHECK(port_language() == LANGUAGE_ENGLISH);
}

/* the texts of the menus and hints. The line is that of the Remaster's list */
static void test_texts(void)
{
#define LONG_LINE THOUSAND "end"
    static const struct { int id, line; const char *bytes, *text; } row[] =
    {
        { LOCALSTR_back, 3, "Atr\xC3\xA1s", "atrTs" },
        { LOCALSTR_format_card, 1, "", "formatear la tarjeta de memoria" },
        { LOCALSTR_choose_load_file, 5, "", "disc 5" },
        { LOCALSTR_done, 14, "Listo", "atrTs" },          /* the line of the one above */
        { LOCALSTR_press_start, 34, "Pulsa", "pulsa start" },
        { LOCALSTR_vibration_off, 49, "vibraci\xC3\xB3n: no", "vibraciVn: no" },
        { LOCALSTR_vibration_on, 53, "vibraci\xC3\xB3n: s\xC3\xAD", "vibraciVn: sU" },
        { LOCALSTR_voice, 57, "voz:", "voz" },
        { LOCALSTR_yes, 60, "s\xC3\xAD", "sU" },
        { LOCALSTR_Hint0, 181, "", "disc 55" },
        { LOCALSTR_Hint1, 182, "@ACT5: uno", "[: uno" },
        { LOCALSTR_Hint10, 191, "@ACTb + @ACT0 @ACT2 @ACT1 @ACT3 y @ACT4: dos", "\x13 + ^ | < > y }: dos" },
        { LOCALSTR_Hint12, 193, "Pulsa: @ACTC", "pulsa: \x16" },
        { LOCALSTR_Hint31, 212, "@ACT7: tres", "\x12+\x14 + ]: tres" },
        { LOCALSTR_Hint32, 213, "50 % @ACT", "50  " },
        { LOCALSTR_Hint34, 215, "@ACT5: cuatro", "}: cuatro" },
        { LOCALSTR_Hint43, 224, "@ACTD @ACT9 @ACT6", "\x12/\x14 \x11 {" },
        { LOCALSTR_Hint51, 232, "@ACTA: \xC2\xBFqu\xC3\xA9?", "\x12+\x14: YquC?" },
        { LOCALSTR_Hint52, 233, "", "cargando" },
        { LOCALSTR_no_controller, 236, "not translated", "no hay mando en el puerto 1" },
        { TEXT_ON, 290, "s\xC3\xAD", "sU" },
        { TEXT_OFF, 291, "no", "no" },
        { TEXT_HINTS, 293, "pistas:", "pistas" },
        { TEXT_DAY_NIGHT, 295, "ciclo:", "ciclo" },
        { TEXT_SUBTITLES, 298, "textos:", "textos" },
        { TEXT_LANGUAGE, 299, "idioma:", "idioma" },
        { TEXT_SENSITIVITY, 307, "sensible:", "sensible" },
        { TEXT_INVERT_Y, 308, "eje y:", "eje y" },
        { TEXT_INVERT_X, 309, "eje x:", "eje x" },
        { TEXT_GAME, -1, NULL, "juego" },               /* line 236 is not its own */
        { TEXT_CONTROLS, -1, NULL, "controles" },
        { TEXT_CLASSIC, -1, NULL, "clTsico" },
        { TEXT_ACHIEVEMENTS, -1, NULL, "logros" },
        { TEXT_ICONS, -1, NULL, "iconos" },
        { TEXT_KEYBOARD, 84, "teclas", "teclas" },
        { TEXT_SKIP, -1, NULL, "omitir" },
        { LOCALSTR_Hint44, 225, THOUSAND, HUNDRED "abcdefghij klmnopqr" },     /* as much as a hint has room for */
    };
    static char bytes[8000];
    int line, i;

    scenario = "the lines of the Remaster";
    bytes[0] = '\0';
    strcat(bytes, "\xEF\xBB\xBF");

    for (line = 0; line <= 411; line++)
    {
        for (i = 0; i < COUNT(row); i++)
        {
            strcat(bytes, (row[i].line == line) && (strlen(row[i].bytes) < 500) ? row[i].bytes : (row[i].line == line) ? HUNDRED HUNDRED : "");
        }

        strcat(bytes, "\r\n");
    }

    write_text(remaster_file(LANGUAGE_SPANISH, "STRINGS"), bytes);
    remove_texts();
    CHECK(port_language_use(LANGUAGE_SPANISH));

    for (i = 0; i < COUNT(row); i++)
    {
        const char *text = (row[i].id < LOCALSTR_NUM_ITEMS) ? localstr_get(row[i].id) : port_text(row[i].id);

        if (strncmp(text, row[i].text, 119) != 0 || (strlen(text) > 119))
        {
            fprintf(stderr, "%s %s: text %d is \"%s\"\n", VARIANT, scenario, row[i].id, text);
            abort();
        }
    }

    scenario = "a number after the last text";
    CHECK(strcmp(port_language_text(TEXT_COUNT, "english"), "english") == 0);
    CHECK(strcmp(port_language_text(155, "english"), "english") == 0);

    scenario = "accents in our own French words";
    CHECK(port_language_use(LANGUAGE_FRENCH));
    CHECK((strcmp(port_text(TEXT_ACHIEVEMENTS), "succJs") == 0) && (strcmp(port_language_name(LANGUAGE_FRENCH), "franAais") == 0));

    scenario = "back in English";
    CHECK(port_language_use(LANGUAGE_ENGLISH));
    CHECK((strcmp(localstr_get(LOCALSTR_back), "disc 3") == 0) && (strcmp(port_text(TEXT_CLASSIC), "classic") == 0));
    CHECK((strcmp(port_text(TEXT_ACHIEVEMENTS), "achievements") == 0) && (strcmp(port_text(TEXT_DAY_NIGHT), "day/night cycle") == 0));
    CHECK(strcmp(port_text(TEXT_SKIP), "skip") == 0);

    scenario = "a list that is cut off, or gone: the game's words and ours";
    write_text("lost/text/es/STRINGS.TXT", "\r\n\r\n\r\nVol");
    CHECK(port_language_use(LANGUAGE_SPANISH));
    CHECK((strcmp(localstr_get(LOCALSTR_back), "vol") == 0) && (strcmp(localstr_get(LOCALSTR_cancel), "disc 4") == 0));

    scenario = "a list with empty lines";
    memset(bytes, '\n', 40);
    bytes[40] = '\0';
    write_text("lost/text/es/STRINGS.TXT", bytes);
    CHECK(port_language_use(LANGUAGE_SPANISH));
    CHECK(strcmp(localstr_get(LOCALSTR_press_start), "disc 34") == 0);

    scenario = "no list";
    write_text("lost/text/es/STRINGS.TXT", NULL);
    CHECK(port_language_use(LANGUAGE_SPANISH));
    CHECK((strcmp(localstr_get(LOCALSTR_back), "disc 3") == 0) && (strcmp(port_text(TEXT_CLASSIC), "clTsico") == 0));

    scenario = "a Remaster without the list";
    remove_texts();
    write_text(remaster_file(LANGUAGE_SPANISH, "STRINGS"), NULL);
    CHECK(!port_language_use(LANGUAGE_SPANISH) && !copied(LANGUAGE_SPANISH));
}

/* a sound file with this length in its last page */
static void write_sound(int language, int voice, int samples)
{
    char name[200], bytes[200] = "OggS";
    FILE *f;

    snprintf(name, sizeof(name), REMASTER "/1/TRACKS/%s/", language_folder[language]);
    make_folders(name);
    snprintf(name, sizeof(name), REMASTER "/1/TRACKS/%s/%s.OGG", language_folder[language], subtitle_names[voice]);
    memset(&bytes[6], 77, 8);
    memcpy(&bytes[100], "OggS\0\4", 6);
    memset(&bytes[106], 0, 8);
    memcpy(&bytes[106], &samples, 4);
    f = __real_port_fopen(in_folder(name), "wb");
    CHECK((f != NULL) && (fwrite(bytes, 1, sizeof(bytes), f) == sizeof(bytes)) && (fclose(f) == 0));
}

/* The copy of a dub has the times of the English voice. One voice for each row */
static void test_times(void)
{
    static const struct { const char *name; int voice; const char *text; int samples; const char *english; int english_samples; const char *copy; } row[] =
    {
        { "twice as long in English, and the second text starts with the English one", 8, "[0:00:000] uno\n[0:01:100] dos\n[0:01:400] tres", 1000,
            "[0:00:000] one\n[0:02:000] two", 2000, "[0:00:000] uno\n[0:02:000] dos\n[0:02:800] tres\n" },
        { "the nearer one of two takes it", 9, "[0:01:000] uno\n[0:01:300] dos", 1000, "[0:01:250] one", 1000, "[0:01:000] uno\n[0:01:250] dos\n" },
        { "two seconds are too far", 10, "[0:03:000] uno\n[0:07:000] dos", 1000, "[0:01:000] one\n[0:05:001] two", 1000, "[0:03:000] uno\n[0:05:001] dos\n" },
        { "no English text", 11, "uno\n[0:01:000] dos", 1000, "", 500, "[0:00:000] uno\n[0:00:500] dos\n" },
        { "no sound", 14, "uno\n[0:01:000] dos", 0, "one", 0, "[0:00:000] uno\n[0:01:000] dos\n" },
        { "more than a minute, and the text that clears the screen", 15, "[0:50:000] uno\n[0:55:000]", 1000, "", 1200, "[1:00:000] uno\n[1:06:000] \n" },
        { "an empty text is no start for a text, and it does not hide the one after it", 18, "[0:01:000] uno\r\n[0:02:000]\r\n[0:02:200] dos\r\n", 1000,
            "[0:01:100]\r\n[0:01:300] one\r\n[0:01:900] two\r\n", 1000, "[0:01:300] uno\n[0:01:900] \n[0:01:900] dos\n" },
    };
    char name[100], bytes[300];
    int i;

    make_remaster();
    remove_texts();

    for (i = 0; i < COUNT(row); i++)
    {
        write_text(remaster_file(LANGUAGE_SPANISH, subtitle_names[row[i].voice]), row[i].text);
        write_text(remaster_file(LANGUAGE_ENGLISH, subtitle_names[row[i].voice]), row[i].english);

        if (row[i].samples > 0)
        {
            write_sound(LANGUAGE_SPANISH, row[i].voice, row[i].samples);
            write_sound(LANGUAGE_ENGLISH, row[i].voice, row[i].english_samples);
        }
    }

    CHECK(subtitle_files_copy(in_windows(REMASTER "/1"), LANGUAGE_SPANISH) && copied(LANGUAGE_SPANISH));

    for (i = 0; i < COUNT(row); i++)
    {
        FILE *f;

        scenario = row[i].name;
        snprintf(name, sizeof(name), "lost/text/es/%s.TXT", subtitle_names[row[i].voice]);
        f = __real_port_fopen(in_folder(name), "rb");
        CHECK(f != NULL);
        bytes[fread(bytes, 1, sizeof(bytes) - 1, f)] = '\0';
        fclose(f);

        if (strcmp(bytes, row[i].copy) != 0)
        {
            fprintf(stderr, "%s %s: %s", VARIANT, scenario, bytes);
            abort();
        }
    }
}

static void test_language_option(void)
{
    make_remaster();
    remove_texts();
    write_text("rewraithed.ini", "VSync=No\nCameraSensitivity=9\n");
    start_game("a change in the middle of a line, and the saved choice");
    speak(LINE);
    hear(1000);
    SHOWS("female10");
    press_line("language", menu_ctrl_left);
    CHECK((port_language() == LANGUAGE_SPANISH) && saved());
    frame();
    SHOWS("female10 es");
    SHOWS_LINES("day/night cycle: off, language: espaXol, subtitles: on, hints: on, done");
    write_text("lost/text/es/FEMALE10.TXT", "");
    press_line("subtitles", menu_ctrl_left);
    press_line("subtitles", menu_ctrl_left);
    scenario = "a line that has no text in this language has none";
    frame();
    SHOWS_NOTHING();
    make_folders("subtitles/es");
    write_text("subtitles/es/8.txt", "\xC3\x89l est\xC3\xA1 aqu\xC3\xAD, y este texto tiene tantas palabras que no hay sitio para todas en la primera fila de \xC3\xA9l");
    speak(LINE);
    SHOWS_TWO("Cl estT aquU, y este texto tiene tantas palabras que no hay sitio para todas en la primera fila de Cl");
    write_text("subtitles/es/8.txt", "suyo");
    write_text(OWN_LINE, "his own");
    speak(LINE);
    SHOWS("suyo");
    write_text(OWN_LINE, NULL);

    scenario = "the list goes round";
    press_line("language", menu_ctrl_right);
    CHECK(port_language() == LANGUAGE_ENGLISH);
    press_line("language", menu_ctrl_engage);
    CHECK((port_language() == LANGUAGE_FRENCH) && copied(LANGUAGE_FRENCH));

    start_game("the choice is there at the next start");
    CHECK(port_language() == LANGUAGE_FRENCH);

    remove(in_folder(remaster_file(LANGUAGE_GERMAN, subtitle_names[LINE])));
    scenario = "it goes past a language that lacks a file";
    press_line("language", menu_ctrl_right);
    CHECK(port_language() == LANGUAGE_ITALIAN);

    remove(in_folder(REMASTER "/1/TEXTURES.BIG"));
    write_text("lost/text/es/COMPLETE.TXT", NULL);
    start_game("without the Remaster, only the languages with a copy");
    CHECK(port_language() == LANGUAGE_ITALIAN);
    press_line("language", menu_ctrl_left);
    CHECK(port_language() == LANGUAGE_FRENCH);

    remove_texts();
    start_game("neither a copy nor the Remaster: English, and the choice stays for later");
    CHECK(port_language() == LANGUAGE_ENGLISH);
    SHOWS_LINES(PAGE_OF("no files", "no files"));
    make_remaster();
    start_game("the Remaster is back");
    CHECK(port_language() == LANGUAGE_FRENCH);
}

/* The voice speaks another language than English, for 8 s and not 4. Its own text is in lost/voices. */
static void test_dub(void)
{
#define DUB_LINE    "lost/voices/es/FEMALE10.TXT"
#define DUB_TEXT    "[0:00:000] hola\n[0:05:000] adi\xC3\xB3s"

    static const struct { const char *name; int language; const char *copied, *own, *heard; int voice, time; const char *before, *after; } row[] =
    {
        { "text and voice in one language: the words that are heard, at their times", LANGUAGE_SPANISH, "uno\n[0:01:000] dos", NULL, DUB_TEXT, LINE, 5000, "hola", "adiVs" },
        { "also when the player has a file for it", LANGUAGE_SPANISH, "uno", "his own", DUB_TEXT, LINE, 5000, "hola", "adiVs" },
        { "two languages: the text starts with the nearest one of the voice", LANGUAGE_ENGLISH, "one\n[0:02:000] two", NULL, DUB_TEXT, LINE, 5000, "one", "two" },
        { "none is near: the length of the two voices gives the time", LANGUAGE_ENGLISH, "one\n[0:01:000] two", NULL, DUB_TEXT, LINE, 2000, "one", "two" },
        { "the player's own file, for a voice of another language", LANGUAGE_ENGLISH, "one", "his\n[0:02:000] own", DUB_TEXT, LINE, 5000, "his", "own" },
        { "a voice without a text of its own", LANGUAGE_SPANISH, NULL, "his\n[0:02:000] own", NULL, NO_TEXT, 4000, "his", "own" },
        { "a long text has two halves of the longer voice", LANGUAGE_SPANISH, NULL, NULL, HUNDRED "x " TWENTY, LINE, 4000, TWENTY TWENTY TWENTY "abcdefghij", "x abcdefghij klmnopqr" },
    };
    char name[100];
    int i;

    make_remaster();
    make_folders("subtitles/es");
    make_folders("lost/voices/es");
    spoken = LANGUAGE_SPANISH;
    dub = 2 * SECONDS * SECOND;

    for (i = 0; i < COUNT(row); i++)
    {
        begin(row[i].name);
        CHECK(port_language_use(row[i].language));
        port_subtitles_start();
        write_text((row[i].language == LANGUAGE_ENGLISH) ? LINE_FILE : "lost/text/es/FEMALE10.TXT", row[i].copied);
        snprintf(name, sizeof(name), "subtitles/%s/%d.txt", (row[i].language == LANGUAGE_ENGLISH) ? "en" : "es", row[i].voice);
        write_text(name, row[i].own);
        write_text(DUB_LINE, row[i].heard);
        speak(row[i].voice);
        hear(row[i].time - 50);
        CHECK(shows(row[i].before, ANY) == 2);
        hear(row[i].time + 50);
        CHECK(shows(row[i].after, ANY) == 2);
        hear(2 * SECONDS * 1000 - 100);
        CHECK(voiceTracker.voiceStatus == PLAYS);
        write_text(name, NULL);
    }

    begin("the text changes its language in the middle of a line");
    write_text(DUB_LINE, DUB_TEXT);
    write_text(LINE_FILE, "one\n[0:02:000] two");
    speak(LINE);
    hear(1000);
    SHOWS("hola");
    CHECK(port_language_use(LANGUAGE_ENGLISH));
    port_subtitles_start();
    hear(5050);
    SHOWS("two");

    spoken = LANGUAGE_ENGLISH;
    scenario = "the next line is English";
    speak(LINE);
    hear(1950);
    SHOWS("one");
    hear(2050);
    SHOWS("two");
}

/* The voice ends before its last words: after 3 s of 4, and a dub after 5 s of 8 */
static void test_early_end(void)
{
    static const struct { const char *name; int language, end; const char *text; int second; } row[] =
    {
        { "the voice ends early: no text from its end on", LANGUAGE_ENGLISH, 3000, "one\n[0:02:000] two\n[0:03:000] three\n[0:03:500]", 2000 },
        { "a dub ends early: the whole dub gives the times", LANGUAGE_SPANISH, 5000, "one\n[0:02:000] two\n[0:02:600] three", 4000 },
    };
    int i, k;

    write_text(DUB_LINE, NULL);

    for (i = 0; i < COUNT(row); i++)
    {
        begin(row[i].name);
        spoken = row[i].language;
        early_end = row[i].end * SECOND / 1000 + 8;     /* the game ends a voice 8 sectors early */
        write_text(LINE_FILE, row[i].text);
        speak(LINE);
        hear(row[i].second - 50);
        SHOWS("one");
        hear(row[i].second + 50);
        SHOWS("two");
        hear(row[i].end - 20);
        SHOWS("two");
        CHECK(voiceTracker.voiceStatus == PLAYS);
        hear(row[i].end + 20);
        tick();
        CHECK(voiceTracker.voiceStatus == 0);

        for (k = 0; k < 30; k++)
        {
            frame();
            SHOWS("two");
            gameTrackerX.fps30Count++;
        }

        frame();
        SHOWS_NOTHING();
    }

    early_end = 0;
    spoken = LANGUAGE_ENGLISH;
}

int main(void)
{
    char command[100];

    scenario = "start";
    CHECK(mkdtemp(folder) != NULL);
    snprintf(ini, sizeof(ini), "%s/rewraithed.ini", folder);
    setenv("HOME", in_folder("home"), 1);
    make_folders("lost/text/en");
    write_bytes("lost/text/en/COMPLETE.TXT", "");
    localstr_set_language(language_default);
    port_subtitles_start();
    fontTracker.font_tpage = 5;
    accents = 1;

    test_files();
    test_own_files();
    test_clock();
    test_option();
    test_first_language();
    test_texts();
    test_times();
    test_language_option();
    test_dub();
    test_early_end();

    snprintf(command, sizeof(command), "rm -r %s", folder);
    CHECK(system(command) == 0);
    puts("PASS subtitles " VARIANT);

    return 0;
}
