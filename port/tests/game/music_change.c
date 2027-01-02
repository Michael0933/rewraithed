/*
 * The music when Raziel changes area, solves a glyph, meets a boss or loads a game
 * (music_change.c). The game's own music code and sequencer run in virtual time, with
 * banks that this test makes. As on the disc, a bank has a control track: it reads the
 * music's variables and starts one of the bank's themes.
 */
#include "common.h"
#include "Game/LOAD3D.h"
#include "Game/MEMPACK.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "Game/STRMLOAD.h"
#include "Game/PSX/AADLIB.h"
#include "Game/PSX/AADVOICE.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "event_variable.h"
#include "settings.h"
#include "uncut_routes.h"
#include "../common/check.h"
#include "../common/quiet_chip.h"

#include <signal.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

GameTracker gameTrackerX;
PortSettings port_settings;
extern MusicLoadInfo musicInfo;

void RAZIEL_StartNewGame();
void ProcessInteractiveMusic(Instance *instance);
void port_music_set(int variable, int value);
void port_music_after_skip(void);

static int uncut;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }

enum { STONE11 = 6450, TOWER8 = -7531, SOUNDG5 = -17475 };      /* the puzzles of glyphs whose theme starts in a room before */

enum { DUMAH_HALL = -27789, DUMAH_DIES = -27820, TUREL_ARENA = -10922 };      /* nightb3, nighta4 with its furnace, and mrlock6 */

/* the Pinnacle's valve, one of these puzzles, and Dumah's death: in the room or in the save (event_variable.c) */
static int way = 1, valve, glyph_state, dumah_dead;
static long glyph_unit;

int uncut_way_made(UncutWay asked) { CHECK(asked == WAY_PINNACLE); return way; }

int __wrap_port_event_variable(long unit, int event, int variable)
{
    if ((glyph_unit != 0) && (unit == glyph_unit))
    {
        CHECK((event == 1) && (variable == 0));
        return glyph_state;
    }

    if (unit == DUMAH_DIES)
    {
        CHECK((event == 2) && (variable == 1));
        return dumah_dead;
    }

    CHECK((unit == -4743) && (event == 4) && (variable == 0));

    return valve;
}

/* the music's variables */
enum { MOOD = 0, PLAY_ON = 3, BEATS = 8, FADE = 11, DUMAH_COUNT = 104, SKINNER_COUNT, RAHAB_COUNT = 107, ZEPHON_COUNT, UNDERWORLD_DONE = 110, SMOKESTACK_DONE, STONE_DONE, GLYPH_DONE = 114, WATER_DONE, FORGE_DONE, TUREL_COUNT, SOLVED = 120, GLYPH_SEEN = 122, IN_BATTLE = 124, IN_GLYPH, IN_FORGE, END_NOW };

enum { COMBAT = 0x10, FORGE_ROOM = 0x100, GLYPH_ROOM = 0x200, BATTLE_ROOM = 0x400, SHAFT = 0x4000 };

#define UPDATES     4       /* of the sequencer in a frame, at 30 frames a second */
#define BEAT        12      /* updates. 48 ticks, 0.1 s */
#define BAR         (4 * BEAT)
#define LOAD_FRAMES 3       /* for each of a bank's two files */

static int now;     /* updates of the sequencer */

/* --- the banks --- */

enum { CONTROL, ROOM, GLYPH, GLYPH_SOLVED, BATTLE, ENEMIES, SEQUENCES };

static const char *const theme_names[] = { "", " room", " glyph", " solved", " battle", " combat" };

static unsigned char bank[2048], *track, *track_start;
static unsigned long labels[16];
static int next_time;       /* ticks before the next command */

static void put(int count, const unsigned char *bytes)
{
    *track++ = 0x80 | (next_time >> 7);
    *track++ = next_time & 0x7F;
    memcpy(track, bytes, count);
    track += count;
    next_time = 0;
}

static void command(int number, int count, int a, int b, int c)
{
    put(3 + count, (const unsigned char[]){ 0xFF, number, count, a, b, c });
}

/* the sequencer's commands, by their place in midiMetaEventFunction */
static void stop(void) { command(9, 0, 0, 0, 0); }
static void theme(int number) { command(1, 1, 1, 0, 0); stop(); command(2, 1, number, 0, 0); command(8, 0, 0, 0, 0); }
static void loop(int turns) { command(46, 1, turns, 0, 0); }
static void loop_end(void) { command(47, 0, 0, 0, 0); }
static void go(int label) { command(50, 1, label, 0, 0); }
static void set(int variable, int value) { command(51, 2, value, variable, 0); }
static void add_one(int variable) { command(53, 2, 1, variable, 0); }
static void subtract(int variable, int value) { command(54, 2, value, variable, 0); }
static void if_equal(int variable, int value, int label) { command(57, 3, variable, value, label); }
static void if_differ(int variable, int other, int label) { command(66, 0, 0, 0, 0); command(58, 3, variable, other, label); }
static void if_less(int variable, int value, int label) { command(59, 3, variable, value, label); }
static void if_more(int variable, int value, int label) { command(60, 3, variable, value, label); }
static void if_bits(int variable, int bits, int label) { command(63, 3, variable, bits, label); }
static void end(void) { stop(); set(END_NOW, 0); command(68, 0, 0, 0, 0); }
static void here(int label) { labels[label] = track - track_start; }

/* The bank ends at a bar, after 32 beats or more of its room's theme. Its themes of glyphs,
 * battles and combat do not end for another area. After combat, that theme fades for 16 beats.
 * A glyph room that is solved goes from CHECK to CHANGE and back, and no time passes. So
 * the bank goes round without an end while 125 and its copy in 122 are different.
 * In the shaft next to the glyph room its theme plays on: the bank sets 125 again. */
static void area_control(void)
{
    enum { START, AGAIN, CHECK, IN_COMBAT, CALM, CHANGE, WAIT_GLYPH, OUT_OF_GLYPH, TAKE_GLYPH, FIGHT, WAIT_FIGHT, TAKE_FIGHT, LEAVE };

    here(START);
    set(GLYPH_SEEN, 0);
    set(BEATS, 0);
    here(AGAIN);
    set(FADE, 120);
    theme(ROOM);
    here(CHECK);
    if_differ(IN_GLYPH, GLYPH_SEEN, CHANGE);
    if_equal(IN_BATTLE, 1, FIGHT);
    if_equal(MOOD, 4, IN_COMBAT);
    next_time = 48;
    add_one(BEATS);
    if_bits(BEATS, 3, CHECK);
    if_less(BEATS, 32, CHECK);
    if_equal(END_NOW, 1, LEAVE);
    go(CHECK);

    here(IN_COMBAT);
    theme(ENEMIES);
    here(CALM);
    next_time = 48;
    add_one(BEATS);
    if_equal(MOOD, 4, CALM);
    subtract(FADE, 5);
    if_more(FADE, 40, CALM);
    go(AGAIN);

    here(CHANGE);
    set(GLYPH_SEEN, 1);
    if_equal(GLYPH_DONE, 1, CHECK);
    theme(GLYPH);
    here(WAIT_GLYPH);
    next_time = 48;
    if_equal(SOLVED, 1, TAKE_GLYPH);
    if_equal(IN_GLYPH, 0, OUT_OF_GLYPH);
    go(WAIT_GLYPH);
    here(OUT_OF_GLYPH);
    if_equal(PLAY_ON, 0, START);
    set(IN_GLYPH, 1);
    go(WAIT_GLYPH);
    here(TAKE_GLYPH);
    theme(GLYPH_SOLVED);
    set(SOLVED, 0);
    set(GLYPH_DONE, 1);
    go(WAIT_GLYPH);

    here(FIGHT);
    theme(BATTLE);
    here(WAIT_FIGHT);
    next_time = 48;
    if_equal(SOLVED, 1, TAKE_FIGHT);
    if_equal(IN_BATTLE, 0, START);
    go(WAIT_FIGHT);
    here(TAKE_FIGHT);
    add_one(SKINNER_COUNT);
    set(SOLVED, 0);
    go(WAIT_FIGHT);

    here(LEAVE);
    end();
}

/* the piece between two areas: 32 beats, then it waits for the end of a bar */
static void transition_control(void)
{
    enum { WAIT, LEAVE };

    set(BEATS, 0);
    theme(ROOM);
    here(WAIT);
    next_time = 48;
    add_one(BEATS);
    if_bits(BEATS, 3, WAIT);
    if_less(BEATS, 32, WAIT);
    if_equal(END_NOW, 1, LEAVE);
    go(WAIT);
    here(LEAVE);
    end();
}

/* The transition's notes, in phrases of 16 beats, without an end: a long note, or a pulse
 * that goes round 8 times. */
enum { PULSE = 1, LONG_NOTES, TRACKS, PHRASES = 3, PULSE_KEY = 60, LONG_KEY = 40 };

static void transition_notes(int kind)
{
    int i;

    put(2, (const unsigned char[]){ 0xC0 | kind, 0 });
    loop(0);

    for (i = 0; i < PHRASES; i++)
    {
        int key = ((kind == PULSE) ? PULSE_KEY : LONG_KEY) + i;

        if (kind == PULSE)
        {
            loop(8);
        }

        put(3, (const unsigned char[]){ 0x90 | kind, key, 100 });
        next_time = (kind == PULSE) ? 48 : 16 * 48;
        put(2, (const unsigned char[]){ key, 0 });      /* the same status byte: the note's end */

        if (kind == PULSE)
        {
            next_time = 48;
            loop_end();
        }
    }

    loop_end();
    command(68, 0, 0, 0, 0);
}

static unsigned char *make_bank(int transition, int damaged)
{
    AadSoundBankHdr *header = (AadSoundBankHdr *)bank;
    unsigned long *offsets, *label_offsets;
    AadProgramAtr *program = (AadProgramAtr *)&header[1];
    AadToneAtr *tone = (AadToneAtr *)&program[1];
    unsigned char *first;
    int i, k;

    memset(bank, 0, sizeof(bank));
    *header = (AadSoundBankHdr){ .bankID = damaged ? 0 : 0x61534E44 /* aSND */, .headerSize = sizeof(*header), .bankVersion = 262,
        .numPrograms = 1, .numTones = 1, .numSequences = SEQUENCES, .numLabels = COUNT(labels) };
    program->numTones = 1;
    tone->maxNote = 127;
    offsets = (unsigned long *)&tone[1];
    label_offsets = &offsets[SEQUENCES];
    track = first = (unsigned char *)&label_offsets[COUNT(labels)];

    for (i = 0; i < SEQUENCES; i++)
    {
        AadSequenceHdr *sequence = (AadSequenceHdr *)(((uintptr_t)track + 3) & ~3);

        unsigned long *tracks = (unsigned long *)&sequence[1];

        offsets[i] = (unsigned char *)sequence - first;
        *sequence = (AadSequenceHdr){ .quarterNoteTime = 100000, .ppqn = 48, .numTracks = (transition && (i == ROOM)) ? TRACKS : 1 };
        track = track_start = (unsigned char *)&tracks[sequence->numTracks];
        tracks[0] = track - (unsigned char *)sequence;

        if (i != CONTROL)
        {
            static const unsigned char never[] = { 0xFF, 0xFF, 0x7F, 0xFF, 49, 0 };     /* a label after 2 million ticks */

            memcpy(track, never, sizeof(never));
            track += sizeof(never);

            for (k = PULSE; k < sequence->numTracks; k++)
            {
                tracks[k] = track - (unsigned char *)sequence;
                transition_notes(k);
            }
        }
        else if (transition)
        {
            transition_control();
        }
        else
        {
            area_control();
        }
    }

    CHECK(track <= bank + sizeof(bank));
    memcpy(label_offsets, labels, sizeof(labels));

    return memcpy(malloc(sizeof(bank)), bank, sizeof(bank));
}

/* --- the disc: area "zz" has no file, and the one of "dd" is damaged --- */

static struct { char name[32]; void (*done)(); void *data, **place; int frames; } file;
static char bank_name[2][3];
static int realm;           /* 0 material, 1 spectral: the banks that must come */
static int load_frames, bank_loaded;    /* and when the last bank was there, in updates */
static int transition_damaged;

static void load(const char *name, void *done, void *data, void **place)
{
    CHECK(file.frames == 0);
    snprintf(file.name, sizeof(file.name), "%s", strrchr(name, '\\') + 1);
    file.done = done;
    file.data = data;
    file.place = place;
    file.frames = load_frames;
}

void LOAD_NonBlockingFileLoad(char *fileName, void *retFunc, void *retData, void *retData2, void **retPointer, int memType)
{
    (void)retData2, (void)memType;
    load(fileName, retFunc, retData, retPointer);
}

void LOAD_NonBlockingBufferedLoad(char *fileName, void *retFunc, void *retData, void *retData2)
{
    (void)retData2;
    load(fileName, retFunc, retData, NULL);
}

static void disc(void)
{
    int transition = strncmp(file.name, "uwtr", 4) == 0;

    if ((file.frames == 0) || (--file.frames != 0))
    {
        return;
    }

    bank_loaded = now;

    if (file.place == NULL)
    {
        file.done(bank, 16, 1, file.data, NULL);
        return;
    }

    CHECK(transition || (strncmp(&file.name[2], realm ? "sp." : "ma.", 3) == 0));
    memcpy(bank_name[transition], file.name, 2);
    *file.place = make_bank(transition, transition ? transition_damaged : (strncmp(file.name, "dd", 2) == 0));
    file.done(*file.place, file.data, NULL);
}

int STREAM_PollLoadQueue(void)
{
    disc();

    return file.frames;
}

long LOAD_DoesFileExist(char *fileName) { return strstr(fileName, "\\zz") == NULL; }
void MEMPACK_Free(char *address) { free(address); }
char *MEMPACK_Malloc(unsigned long size, unsigned char type) { (void)size, (void)type; CHECK(!"called"); return NULL; }

/* --- the chip and the interrupt --- */

static unsigned char locked[128], unlocked[128];        /* the variables at the start and at the end of the last critical section */
static int held;

int EnterCriticalSection(void)
{
    if (aadMem != NULL)
    {
        memcpy(locked, aadMem->userVariables, sizeof(locked));
        held = 1;
    }

    return 1;
}

void ExitCriticalSection(void)
{
    if (held)
    {
        memcpy(unlocked, aadMem->userVariables, sizeof(unlocked));
        held = 0;
    }
}

void SpuGetAllKeysStatus(char *status) { memset(status, 0, 24); }

static struct { int key, time; } notes[256];
static int noteCount;

AadSynthVoice *aadAllocateVoice(int priority) { (void)priority; return &aadMem->synthVoice[0]; }

void aadPlayTone(AadToneAtr *toneAtr, unsigned long waveStartAddr, AadProgramAtr *progAtr, int midiNote, int volume, int masterVolume, int masterPan, int slotVolume, int masterMasterVol, AadSynthVoice *voice, int pitchOffset)
{
    CHECK(noteCount < COUNT(notes));
    notes[noteCount].key = midiNote;
    notes[noteCount++].time = now + 1;
}

long port_daylight_music(Level *room) { return room->unitFlags & SHAFT; }

/* --- the game --- */

static Level level;
static Level *moved_level;      /* it is there instead, or NULL */
static Instance raziel;
static char heard[256], playing[16];    /* the themes so far, and the one that plays now */
static int started[16], themes;         /* when each began, in updates */

Level *STREAM_GetLevelWithID(long id)
{
    if (moved_level != NULL)
    {
        return moved_level;
    }

    CHECK(id == level.streamUnitID);

    return &level;
}

static void listen(void)
{
    AadSequenceSlot *slot = aadMem->sequenceSlots[1];
    char name[16] = "";

    if ((slot->status & 0x1))
    {
        snprintf(name, sizeof(name), "%s%s", bank_name[slot->sequenceAssignedDynamicBank],
            (slot->sequenceAssignedDynamicBank == 1) ? "" : theme_names[slot->sequenceNumberAssigned]);
    }

    if (strcmp(name, playing) != 0)
    {
        strcpy(playing, name);

        if (name[0] != 0)
        {
            CHECK((themes < COUNT(started)) && (strlen(heard) + strlen(name) + 3 < sizeof(heard)));
            strcat(strcat(heard, (heard[0] != 0) ? ", " : ""), name);
            started[themes++] = now;
        }
    }
}

static void frames(int count)
{
    int i;

    while (count-- > 0)
    {
        for (i = 0; i < UPDATES; i++)
        {
            aadSlotUpdate();
            now++;
            listen();
        }

        disc();
        ProcessInteractiveMusic(&raziel);
        SOUND_UpdateSound();
    }
}

static void beats(int count) { frames(count * BEAT / UPDATES); }

static void enter(const char *music, long flags)
{
    level.dynamicMusicName = (char *)music;
    level.unitFlags = flags;
}

static void forget_heard(void)
{
    heard[0] = 0;
    playing[0] = 0;
    themes = 0;
    noteCount = 0;
}

static void until_the_transition(void)
{
    while (strcmp(playing, "uw") != 0)
    {
        frames(1);
    }
}

/* a theme's length in beats. The next one can start one frame late */
static int length(int theme)
{
    int updates = started[theme + 1] - started[theme];

    CHECK(updates % BEAT <= UPDATES);

    return updates / BEAT;
}

/* a start of the program, and Raziel in an area with its theme */
static void start(void)
{
    int i;

    for (i = 0; (aadMem != NULL) && (i < 2); i++)
    {
        free(aadMem->dynamicSoundBankData[i]);
    }

    aadMem = NULL;
    file.frames = 0;
    load_frames = LOAD_FRAMES;
    transition_damaged = 0;
    realm = gameTrackerX.gameData.asmData.MorphType = 0;
    port_settings.quickMusic = 0;
    level.PuzzleInstances = NULL;
    level.streamUnitID = raziel.currentStreamUnitID = 1;
    gameTrackerX.playerInstance = &raziel;
    RAZIEL_StartNewGame();
    SOUND_Init();
    forget_heard();
    enter("aa", 0);
    beats(8);
    CHECK(strcmp(heard, "aa room") == 0);
}

static void solve(void) { SOUND_SetMusicModifier(SOUND_MODIFIER_PROBLEM_SOLVED); }

static int is_heard(const char *expected)
{
    if (strcmp(heard, expected) != 0)
    {
        fprintf(stderr, "heard: %s\n", heard);
    }

    return strcmp(heard, expected) == 0;
}

static void never_ends(int signal)
{
    (void)signal;
    fprintf(stderr, "%s %s: the music goes round without an end\n", VARIANT, scenario);
    _exit(1);
}

/* --- the scenarios --- */

static void test_glyph_room(void)
{
    int i;

    scenario = "out of a glyph room";
    start();
    enter("aa", GLYPH_ROOM);
    beats(4);
    enter("aa", 0);
    beats(4);
    CHECK(is_heard("aa room, aa glyph, aa room"));

    scenario = "out of a solved glyph room, two times";
    enter("aa", GLYPH_ROOM);
    beats(4);
    solve();
    beats(4);

    for (i = 0; i < 2; i++)
    {
        enter("aa", 0);
        beats(4);
        CHECK(strcmp(playing, "aa room") == 0);
        enter("aa", GLYPH_ROOM);
        beats(4);
    }

    CHECK(is_heard("aa room, aa glyph, aa room, aa glyph, aa solved, aa room"));

    scenario = "the sequencer's interrupt in the doorway of a solved glyph room";
    CHECK((aadMem->userVariables[IN_GLYPH] == 1) && (aadMem->userVariables[GLYPH_SEEN] == 1));
    SOUND_ResetMusicModifier(SOUND_MODIFIER_GLYPH_ROOM);
    CHECK((locked[IN_GLYPH] == 1) && (locked[GLYPH_SEEN] == 1));
    CHECK((unlocked[IN_GLYPH] == 0) && (unlocked[GLYPH_SEEN] == 0));
}

static void into_the_shaft(int solved)
{
    start();
    enter("aa", GLYPH_ROOM);
    beats(4);

    if (solved)
    {
        solve();
        beats(4);
    }

    enter("aa", SHAFT);
    beats(8);
    CHECK(is_heard(solved ? "aa room, aa glyph, aa solved" : "aa room, aa glyph"));
}

static void test_shaft(void)
{
    scenario = "out of the glyph room by its shaft";
    into_the_shaft(0);
    enter("aa", 0);
    beats(4);
    CHECK(is_heard("aa room, aa glyph, aa room"));

    scenario = "by the shaft to another area";
    into_the_shaft(0);
    enter("bb", 0);
    beats(80);
    CHECK(is_heard("aa room, aa glyph, aa room, uw, bb room"));

    scenario = "into the shaft and back";
    into_the_shaft(0);
    enter("aa", GLYPH_ROOM);
    beats(8);
    solve();
    beats(4);
    CHECK(is_heard("aa room, aa glyph, aa solved"));

    scenario = "the glyph is solved, and the realm changes in the shaft";
    into_the_shaft(1);
    realm = gameTrackerX.gameData.asmData.MorphType = 1;
    SOUND_PlaneShift(1);
    beats(20);
    enter("aa", 0);
    beats(4);
    CHECK(is_heard("aa room, aa glyph, aa solved, aa room"));
}

static void test_solved_flag(void)
{
    static const struct { long flag; int variable; } rooms[] = { { GLYPH_ROOM, IN_GLYPH }, { FORGE_ROOM, IN_FORGE }, { BATTLE_ROOM, IN_BATTLE } };
    int i;

    for (i = 0; i < COUNT(rooms); i++)
    {
        scenario = "a flag of an earlier room";
        start();
        solve();
        beats(4);
        CHECK(aadMem->userVariables[SOLVED] == 1);
        enter("aa", rooms[i].flag);
        frames(1);
        CHECK((aadMem->userVariables[rooms[i].variable] == 1) && (aadMem->userVariables[SOLVED] == 0));

        scenario = "a flag stays when Raziel goes out";
        solve();
        enter("aa", 0);
        frames(1);
        CHECK(aadMem->userVariables[SOLVED] == 1);
    }

    scenario = "a glyph room with a flag of an earlier room";
    start();
    solve();
    enter("aa", GLYPH_ROOM);
    beats(4);
    CHECK(is_heard("aa room, aa glyph"));
    solve();
    beats(4);
    CHECK(is_heard("aa room, aa glyph, aa solved"));

    scenario = "solved, and at once into the puzzle's next room";
    start();
    enter("aa", GLYPH_ROOM);
    beats(4);
    solve();
    enter("aa", GLYPH_ROOM | 0x1);
    beats(4);
    CHECK(is_heard("aa room, aa glyph, aa solved"));

    scenario = "solved while the realm changes";
    start();
    enter("aa", GLYPH_ROOM);
    beats(4);
    realm = gameTrackerX.gameData.asmData.MorphType = 1;
    SOUND_PlaneShift(1);

    while (playing[0] != 0)
    {
        frames(1);
    }

    solve();
    beats(8);
    CHECK(is_heard("aa room, aa glyph, aa glyph, aa solved"));
}

static void test_next_area(void)
{
    static const struct
    {
        const char *name;
        const char *music;      /* where he goes at this beat of the transition */
        int beat[2];            /* and with the short one */
        const char *heard;
    } move[] =
    {
        { "stays", "bb", { 10, 2 }, "aa room, uw, bb room" },
        { "goes on at once", "cc", { 1, 1 }, "aa room, uw, cc room" },
        { "goes on", "cc", { 12, 2 }, "aa room, uw, cc room" },
        { "goes back", "aa", { 12, 2 }, "aa room, uw, aa room" },
        { "goes on just before the last bar", "cc", { 25, 3 }, "aa room, uw, cc room" },
        { "goes on in the last bar", "cc", { 30, 6 }, "aa room, uw, bb room, uw, cc room" },
        { "goes to an area without music", NULL, { 12, 2 }, "aa room, uw, bb room" },
        { "goes to an area without a file", "zz", { 12, 2 }, "aa room, uw, bb room" },
        { "goes to an area with a damaged file", "dd", { 12, 2 }, "aa room, uw" }
    };
    int i, spectral, quick;

    for (i = 0; i < COUNT(move) * 4; i++)
    {
        const char *music = move[i / 4].music;

        scenario = move[i / 4].name;
        spectral = i & 1;
        quick = (i >> 1) & 1;
        start();
        port_settings.quickMusic = quick;

        if (spectral)
        {
            realm = gameTrackerX.gameData.asmData.MorphType = 1;
            SOUND_PlaneShift(1);
            beats(20);
            forget_heard();
            listen();
        }

        enter("bb", 0);
        until_the_transition();
        beats(move[i / 4].beat[quick]);
        CHECK(strcmp(playing, "uw") == 0);
        enter(music, 0);
        beats(120);
        CHECK(is_heard(move[i / 4].heard));
        CHECK((musicInfo.state == MUSIC_STATE_IDLE) && ((playing[0] != 0) == (music != NULL)));

        if (themes > 2)
        {
            CHECK(length(1) == (quick ? 8 : 32));
        }
    }
}

static void test_two_moves(void)
{
    scenario = "goes on, and on again while the last bar begins";
    start();
    enter("bb", 0);
    until_the_transition();
    beats(27);
    enter("cc", 0);
    beats(1);
    enter("aa", 0);
    beats(30);
    CHECK(is_heard("aa room, uw, aa room"));
}

/* the option "Faster music change between areas" */
static void test_quick(void)
{
    int quick, wait;

    for (quick = 0; quick < 2; quick++)
    {
        scenario = quick ? "the old theme ends at its next bar" : "the old theme plays its 32 beats";
        start();
        port_settings.quickMusic = quick;
        enter("bb", 0);

        while (musicInfo.state != MUSIC_STATE_WAIT_FOR_MAIN_MUSIC_END)
        {
            frames(1);
        }

        wait = now;
        until_the_transition();
        CHECK(quick ? ((length(0) % 4 == 0) && (started[1] - wait <= BAR + UPDATES)) : (length(0) == 32));

        scenario = "a theme that starts while the music waits";
        start();
        port_settings.quickMusic = quick;
        enter("aa", GLYPH_ROOM);
        beats(4);
        enter("bb", GLYPH_ROOM);
        beats(50);
        CHECK(is_heard("aa room, aa glyph") && (musicInfo.state == MUSIC_STATE_WAIT_FOR_MAIN_MUSIC_END));
        enter("bb", 0);
        beats(80);
        CHECK(is_heard("aa room, aa glyph, aa room, uw, bb room"));
        CHECK((length(2) == (quick ? 4 : 32)) && (length(3) == (quick ? 8 : 32)));

        scenario = "the old theme after combat";
        start();
        port_settings.quickMusic = quick;
        enter("aa", COMBAT);
        beats(4);
        enter("bb", COMBAT);
        beats(50);
        CHECK(is_heard("aa room, aa combat") && (musicInfo.state == MUSIC_STATE_WAIT_FOR_MAIN_MUSIC_END));
        enter("bb", 0);
        wait = now;
        until_the_transition();
        CHECK(is_heard("aa room, aa combat, aa room, uw"));
        CHECK(quick ? (now - wait <= 2 * BAR) : (now - wait > 4 * BAR));

        /* 60 frames: the two files need 40 beats */
        for (wait = 1; wait <= 60; wait++)
        {
            int bars, least = quick ? 2 : 8;

            scenario = "a slow disc";
            start();
            port_settings.quickMusic = quick;
            load_frames = wait;
            enter("bb", 0);

            while (themes < 3)
            {
                frames(1);
            }

            bars = (bank_loaded - started[1]) / BAR + 1;
            CHECK(is_heard("aa room, uw, bb room"));
            CHECK((length(0) % 4 == 0) && (length(1) == 4 * ((bars > least) ? bars : least)));
        }
    }

    scenario = "the sequencer's interrupt while the theme ends";
    start();
    port_settings.quickMusic = 1;
    enter("bb", 0);

    while (musicInfo.state != MUSIC_STATE_WAIT_FOR_MAIN_MUSIC_END)
    {
        frames(1);
    }

    CHECK(aadMem->userVariables[BEATS] < 32);
    frames(1);
    CHECK((locked[BEATS] < 32) && (unlocked[BEATS] == locked[BEATS] + 32));
    CHECK(aadMem->userVariables[BEATS] == unlocked[BEATS]);
}

/* the transition's phrases: 16 beats, or 4 with the option */
static void test_phrases(void)
{
    int i, k;

    for (i = 0; i < 4; i++)
    {
        int quick = i & 1, phrase = quick ? 4 : 16, count[2] = { 0, 0 };

        scenario = (i < 2) ? "the transition plays its first two phrases to the end" : "a slow disc: no phrase is cut";
        start();
        port_settings.quickMusic = quick;
        load_frames = (i < 2) ? LOAD_FRAMES : 30;
        enter("bb", 0);

        while (themes < 3)
        {
            frames(1);
        }

        for (k = 0; k < noteCount; k++)
        {
            int beat = (notes[k].time - started[1] + BEAT / 2) / BEAT, pulse = notes[k].key >= PULSE_KEY;

            CHECK(notes[k].key == (pulse ? PULSE_KEY : LONG_KEY) + beat / phrase % PHRASES);
            CHECK(beat == count[pulse] * (pulse ? 2 : phrase));
            count[pulse]++;
        }

        CHECK((length(1) % phrase == 0) && (count[0] == length(1) / phrase) && (count[1] == length(1) / 2));
        CHECK((i < 2) ? (count[0] == 2) : ((length(1) == (quick ? 24 : 32))));
    }

    scenario = "a damaged transition";
    start();
    port_settings.quickMusic = 1;
    transition_damaged = 1;
    enter("bb", 0);
    beats(60);
    CHECK(is_heard("aa room") && (musicInfo.state == MUSIC_STATE_IDLE));
}

static void load_game(int new_realm)
{
    SOUND_ShutdownMusic();
    realm = gameTrackerX.gameData.asmData.MorphType = new_realm;
    forget_heard();
}

static void test_load_game(void)
{
    static const unsigned char zero[128];
    int i, spectral;

    /* 210 frames: the wait, the two loads, the end of the old theme and the transition */
    for (i = 0; i < 210; i += 5)
    {
        scenario = "a load at each moment of a change";
        start();
        enter("bb", 0);
        frames(i);
        load_game(0);
        CHECK(memcmp(aadMem->userVariables, zero, sizeof(zero)) == 0);
        CHECK(aadMem->endSequenceCallback == NULL);
        CHECK(musicInfo.state == MUSIC_STATE_IDLE);
        enter("cc", 0);
        beats(20);
        CHECK(is_heard("cc room"));
        enter("aa", 0);
        beats(80);
        CHECK(is_heard("cc room, uw, aa room"));
    }

    scenario = "a load in a solved glyph room";
    start();
    enter("aa", GLYPH_ROOM);
    beats(4);
    solve();
    beats(4);
    load_game(0);
    beats(8);
    CHECK(is_heard("aa glyph"));

    for (spectral = 0; spectral < 2; spectral++)
    {
        scenario = "a start in the other realm";
        start();
        load_game(1);
        beats(8);
        load_game(spectral);
        beats(8);
        CHECK(is_heard("aa room"));

        scenario = "a load just after the realm changes";
        SOUND_PlaneShift(!spectral);
        load_game(spectral);
        beats(20);
        CHECK(is_heard("aa room"));
    }
}

/* How many "solved" flags a boss's scenes raise until its script has this value. A bank
 * counts them, and picks the battle's theme by the count. */
static void test_battle(void)
{
    static const struct { const char *name; long unit; int event, variable, music, count[3]; } room[] =
    {
        { "skinnr9, Melchiah", 21001, 1, 0, 105, { 0, 1, 2 } },
        { "cathy55, Zephon", -4744, 4, 4, 108, { 0, 2, 3 } },
        { "nightb3, Dumah", DUMAH_HALL, 3, 1, 104, { 0, 2, 2 } },
        { "boss2", 6738, 2, 0, 106, { 0, 1, 1 } },
        { "pillars1, Kain", 31442, 1, 4, 109, { 0, 0, 1 } },
        { "another room", 7008, 1, 0, 105, { 9, 9, 9 } }
    };
    static Event events[3];
    static struct { long count; Event *event[3]; } list = { 3, { &events[0], &events[1], &events[2] } };
    int i, value, k;

    for (i = 0; i < COUNT(room); i++)
    {
        for (value = -1; value <= 3; value++)
        {
            scenario = room[i].name;
            start();
            level.streamUnitID = raziel.currentStreamUnitID = room[i].unit;
            level.PuzzleInstances = (EventPointers *)&list;

            for (k = 0; k < 3; k++)
            {
                events[k] = (Event){ .eventNumber = room[i].event + k - 1, .eventVariables = { 2, 2, 2, 2, 2 } };
            }

            events[1].eventVariables[room[i].variable] = value;
            memset(&aadMem->userVariables[103], 9, 15);
            enter("aa", BATTLE_ROOM);
            frames(1);

            for (k = 104; k <= 117; k++)
            {
                /* a damaged save can have any value: no change */
                int expected = ((k == room[i].music) && (value >= 0) && (value < 3)) ? room[i].count[value] : 9;

                CHECK(aadMem->userVariables[k] == expected);
            }
        }
    }

    /* mrlock6: event 7 has Turel's scene and event 8 his death. Their order in the file does not count */
    for (i = 0; i < 12; i++)
    {
        static const struct { const char *name; int scene, death, count; } turel[] =
        {
            { "Turel, before his scene", 0, 0, 0 }, { "Turel, in his fight", 1, 0, 2 }, { "Turel is dead", 1, 1, 3 },
            { "Turel is dead, and no scene is known", 0, 1, 3 }, { "Turel, a damaged save", 1, 3, 2 }, { "Turel, no value fits", -1, -1, 9 }
        };
        int first = i & 1;

        scenario = turel[i / 2].name;
        start();
        level.streamUnitID = raziel.currentStreamUnitID = TUREL_ARENA;
        level.PuzzleInstances = (EventPointers *)&list;
        events[first] = (Event){ .eventNumber = 7, .eventVariables = { turel[i / 2].scene, 2, 2, 2, 2 } };
        events[!first] = (Event){ .eventNumber = 8, .eventVariables = { 2, 2, 2, 2, turel[i / 2].death } };
        events[2] = (Event){ .eventNumber = 6, .eventVariables = { 2, 2, 2, 2, 2 } };
        aadMem->userVariables[117] = 9;
        enter("aa", BATTLE_ROOM);
        frames(1);
        CHECK(aadMem->userVariables[117] == turel[i / 2].count);
    }

    /* The doorway to Rahab (aluka46) sets variable 1 of event 3 to 1 each time. Variable 4 is 1 from the frame in which his
     * first scene starts, and this can be the frame that reads the count. Variable 4 of event 1 is 4 when he is dead. */
    for (i = 0; i < 6; i++)
    {
        static const struct { const char *name; int doorway, met, scene, dead, count; } rahab[] =
        {
            { "Rahab, through the doorway", 1, 0, 0, 0, 0 }, { "Rahab, his scene has just started", 1, 1, 1, 0, 0 },
            { "Rahab, a load in his fight", 1, 1, 0, 0, 1 }, { "Rahab, five of his windows are open", 1, 1, 0, 1, 1 },
            { "Rahab is dead", 2, 1, 0, 4, 2 }, { "Rahab is dead, and the doorway again", 1, 1, 0, 4, 2 }
        };

        scenario = rahab[i].name;
        start();
        level.streamUnitID = raziel.currentStreamUnitID = 21388;
        level.PuzzleInstances = (EventPointers *)&list;
        events[0] = (Event){ .eventNumber = -2, .processingPuppetShow = rahab[i].scene };
        events[1] = (Event){ .eventNumber = 3, .eventVariables = { 0, rahab[i].doorway, 0, 1, rahab[i].met } };
        events[2] = (Event){ .eventNumber = 1, .eventVariables = { 0, 0, 0, 0, rahab[i].dead } };
        aadMem->userVariables[RAHAB_COUNT] = 9;
        enter("aa", BATTLE_ROOM);
        frames(1);
        CHECK(aadMem->userVariables[RAHAB_COUNT] == rahab[i].count);
    }

    /* nighta4's event 2 says that Dumah is dead. His hall has the area's music then, with any count: from the fight, or after a load */
    for (i = 0; i < 4; i++)
    {
        scenario = (i & 1) ? "Dumah's hall after his death, on the way back" : "Dumah's hall after his death, after a load";
        start();
        uncut = i >> 1;
        level.streamUnitID = raziel.currentStreamUnitID = DUMAH_HALL;
        level.PuzzleInstances = (EventPointers *)&list;
        events[1] = (Event){ .eventNumber = 3, .eventVariables = { 1, 1 } };
        aadMem->userVariables[DUMAH_COUNT] = (i & 1) ? 2 : 0;
        dumah_dead = 1;
        enter("aa", BATTLE_ROOM);
        beats(8);
        CHECK(is_heard("aa room") && (aadMem->userVariables[IN_BATTLE] == 0));
        port_music_set(MOOD, 3);
        CHECK(aadMem->userVariables[MOOD] == 3);

        scenario = "another boss's room after Dumah's death";
        level.streamUnitID = raziel.currentStreamUnitID = 21001;
        port_music_set(IN_BATTLE, 1);
        CHECK(aadMem->userVariables[IN_BATTLE] == 1);
        dumah_dead = 0;
    }

    uncut = 0;

    scenario = "a boss's room without its script";
    start();
    level.streamUnitID = raziel.currentStreamUnitID = room[0].unit;
    aadMem->userVariables[SKINNER_COUNT] = 1;
    enter("aa", BATTLE_ROOM);
    beats(4);
    CHECK(is_heard("aa room, aa battle") && (aadMem->userVariables[SKINNER_COUNT] == 1));

    scenario = "a boss's room without its event";
    start();
    level.streamUnitID = raziel.currentStreamUnitID = room[0].unit;
    level.PuzzleInstances = (EventPointers *)&list;
    events[0].eventNumber = events[1].eventNumber = events[2].eventNumber = 7;
    aadMem->userVariables[SKINNER_COUNT] = 1;
    enter("aa", BATTLE_ROOM);
    beats(4);
    CHECK(aadMem->userVariables[SKINNER_COUNT] == 1);

    scenario = "Melchiah's scene";
    start();
    level.streamUnitID = raziel.currentStreamUnitID = room[0].unit;
    level.PuzzleInstances = (EventPointers *)&list;
    events[1].eventNumber = 1;
    events[1].eventVariables[0] = 0;
    enter("aa", BATTLE_ROOM);
    beats(4);
    solve();
    beats(4);
    enter("aa", BATTLE_ROOM | 0x8);     /* an enemy is near */
    beats(4);
    CHECK((aadMem->userVariables[0] == 3) && (aadMem->userVariables[SKINNER_COUNT] == 1));
    events[1].eventVariables[0] = 1;
    beats(4);
    CHECK(aadMem->userVariables[SKINNER_COUNT] == 1);
    load_game(0);
    beats(8);
    CHECK(is_heard("aa battle") && (aadMem->userVariables[SKINNER_COUNT] == 1));
}

/* The music of an area remembers one solved forge and one solved glyph room. With
 * -uncut two puzzles have the same bank, so each room says by its script if it is solved. */
static void test_forge(void)
{
    enum { NO_CHANGE = 9 };
    static const struct { const char *name; long unit, flag; int uncut, variable, value, expected, glyph, smokestack; } room[] =
    {
        { "the altar, before the glyph", 1006, FORGE_ROOM, 1, 4, 0, 0 },
        { "the altar, with the beams on", 1006, FORGE_ROOM, 1, 4, 1, 0 },
        { "the altar, he has the glyph", 1006, FORGE_ROOM, 1, 4, 2, 1 },
        { "the Fire Forge, before the fire", 7008, FORGE_ROOM, 1, 0, 0, 0 },
        { "the Fire Forge, in its scene", 7008, FORGE_ROOM, 1, 0, 1, 1 },
        { "the Fire Forge, he has the fire", 7008, FORGE_ROOM, 1, 0, 2, 1 },
        { "the Water Forge, in its scene", 21429, FORGE_ROOM, 1, 0, 1, 1 },
        { "the Spirit Forge, before its scene", 3408, FORGE_ROOM, 1, 0, 0, 0 },
        { "the Spirit Forge, in its scene and after it", 3408, FORGE_ROOM, 1, 0, 1, 1 },
        { "the Sunlight Forge, before its scene", 18356, FORGE_ROOM, 1, 0, 0, 0 },
        { "the Sunlight Forge, after its scene", 18356, FORGE_ROOM, 1, 0, 1, 1 },
        { "the Sound Forge, before its scene", -4755, FORGE_ROOM, 1, 0, 0, 0 },
        { "the Sound Forge, after its scene", -4755, FORGE_ROOM, 1, 0, 1, 1 },
        { "the Stone Forge, before its scene", -27785, FORGE_ROOM, 1, 0, 0, 0 },
        { "the Stone Forge, after its scene", -27785, FORGE_ROOM, 1, 0, 1, 1 },
        { "a forge without a puzzle", 1, FORGE_ROOM, 1, 0, 2, 0 },
        { "the disc's altar is a glyph's room", 1006, GLYPH_ROOM, 0, 4, 2, NO_CHANGE },
        { "the disc's Fire Forge", 21429, FORGE_ROOM, 0, 0, 2, NO_CHANGE },
        { "a glyph's room with -uncut", 1006, GLYPH_ROOM, 1, 4, 2, NO_CHANGE },
        { "the Fire Glyph's room, before the glyph", 1480, GLYPH_ROOM, 1, 2, 1, NO_CHANGE, 1 },
        { "the Fire Glyph's room, he has the glyph", 1480, GLYPH_ROOM, 1, 2, 2, NO_CHANGE, 2 },
        { "the disc's Fire Glyph", 1480, GLYPH_ROOM, 0, 2, 2, NO_CHANGE },
        { "the Spirit Glyph's altar, before the sacrifice", -10920, GLYPH_ROOM, 1, 3, 0, NO_CHANGE, 0, 1 },
        { "the Spirit Glyph's altar, with the glyph on it", -10920, GLYPH_ROOM, 1, 0, 1, NO_CHANGE, 0, 1 },
        { "the Spirit Glyph's altar, he has the glyph", -10920, GLYPH_ROOM, 1, 3, 1, NO_CHANGE, 0, 2 },
        { "the Sunlight Glyph's room, in its puzzle", 9100, GLYPH_ROOM, 1, 0, 1, NO_CHANGE, 1, 1 },
        { "the Sunlight Glyph's room, before the glyph", 9100, GLYPH_ROOM, 1, 0, 2, NO_CHANGE, 1, 1 },
        { "the Sunlight Glyph's room, he has the glyph", 9100, GLYPH_ROOM, 1, 0, 3, NO_CHANGE, 2, 2 },
        { "the disc's Sunlight Glyph", 9100, GLYPH_ROOM, 0, 0, 3, NO_CHANGE },
        { "a damaged save: solved", 9100, GLYPH_ROOM, 1, 0, 4, NO_CHANGE, 2, 2 }
    };
    static Event event;
    static struct { long count; Event *event[1]; } list = { 1, { &event } };
    int i;

    for (i = 0; i < COUNT(room); i++)
    {
        scenario = room[i].name;
        start();
        uncut = room[i].uncut;
        level.streamUnitID = raziel.currentStreamUnitID = room[i].unit;
        level.PuzzleInstances = (EventPointers *)&list;
        event = (Event){ .eventNumber = 1 };
        event.eventVariables[room[i].variable] = room[i].value;
        aadMem->userVariables[FORGE_DONE] = aadMem->userVariables[UNDERWORLD_DONE] = aadMem->userVariables[SMOKESTACK_DONE] = NO_CHANGE;
        enter("aa", room[i].flag);
        frames(1);
        CHECK(aadMem->userVariables[FORGE_DONE] == room[i].expected);
        CHECK(aadMem->userVariables[UNDERWORLD_DONE] == ((room[i].glyph != 0) ? room[i].glyph - 1 : NO_CHANGE));       /* `glyph` is one more */
        CHECK(aadMem->userVariables[SMOKESTACK_DONE] == ((room[i].smokestack != 0) ? room[i].smokestack - 1 : NO_CHANGE));
    }

    uncut = 0;
}

/* The flag of these glyphs is in the rooms before too, and the script that knows of the glyph is in the last one */
static void test_rooms_before(void)
{
    enum { NO_CHANGE = 9 };
    static const struct { const char *name; long unit, of; int variable, uncut, state, expected; } room[] =
    {
        { "soundg4, before the glyph", -17476, SOUNDG5, GLYPH_DONE, 1, 2, 0 }, { "soundg4, he has the glyph", -17476, SOUNDG5, GLYPH_DONE, 1, 3, 1 },
        { "the disc's soundg4", -17476, SOUNDG5, GLYPH_DONE, 0, 3, NO_CHANGE },
        { "soundg5, before the glyph", SOUNDG5, SOUNDG5, GLYPH_DONE, 1, 2, 0 }, { "soundg5, he has the glyph", SOUNDG5, SOUNDG5, GLYPH_DONE, 1, 3, 1 },
        { "the disc's soundg5", SOUNDG5, SOUNDG5, GLYPH_DONE, 0, 3, NO_CHANGE },
        { "stone9, before the glyph", 6448, STONE11, STONE_DONE, 1, 1, 0 }, { "stone9, he has the glyph", 6448, STONE11, STONE_DONE, 1, 2, 1 },
        { "stone10, before the glyph", 6449, STONE11, STONE_DONE, 1, 1, 0 }, { "stone10, he has the glyph", 6449, STONE11, STONE_DONE, 1, 2, 1 },
        { "stone11, before the glyph", STONE11, STONE11, STONE_DONE, 1, 1, 0 }, { "stone11, he has the glyph", STONE11, STONE11, STONE_DONE, 1, 2, 1 },
        { "the disc's Stone Glyph", STONE11, STONE11, STONE_DONE, 0, 2, NO_CHANGE }, { "a room beside the Stone Glyph's", 6447, STONE11, STONE_DONE, 1, 2, NO_CHANGE },
        { "tower7, before the glyph", -7532, TOWER8, WATER_DONE, 1, 1, 0 }, { "tower7, he has the glyph", -7532, TOWER8, WATER_DONE, 1, 2, 1 },
        { "tower8, before the glyph", TOWER8, TOWER8, WATER_DONE, 1, 1, 0 }, { "tower8, he has the glyph", TOWER8, TOWER8, WATER_DONE, 1, 2, 1 },
        { "the disc's Water Glyph", TOWER8, TOWER8, WATER_DONE, 0, 2, NO_CHANGE }, { "a room beside the Water Glyph's", -7533, TOWER8, WATER_DONE, 1, 2, NO_CHANGE }
    };
    static Event event;
    static struct { long count; Event *event[1]; } list = { 1, { &event } };
    int i;

    for (i = 0; i < COUNT(room); i++)
    {
        scenario = room[i].name;
        start();
        uncut = room[i].uncut;
        glyph_unit = room[i].of;
        glyph_state = room[i].state;
        event = (Event){ .eventNumber = 1, .eventVariables = { (room[i].unit == room[i].of) ? room[i].state : 5 - room[i].state } };     /* soundg4's own event 1 is about its gate */
        level.streamUnitID = raziel.currentStreamUnitID = room[i].unit;
        level.PuzzleInstances = (EventPointers *)&list;
        aadMem->userVariables[room[i].variable] = NO_CHANGE;
        enter("aa", GLYPH_ROOM);
        frames(1);
        CHECK(aadMem->userVariables[room[i].variable] == room[i].expected);
    }

    glyph_unit = 0;
    uncut = 0;
}

/* The way to the Pinnacle with -uncut: the files of these rooms name Kain's theme, and he hears it from the valve on */
static void test_pinnacle(void)
{
    static const long silent[] = { 80, 81, -4743 };         /* treat13, treat14, cathy56 */
    static struct { char before[40]; Level level; char name[4]; } copy;
    int quick, i;

    for (i = 0; i < 2 * COUNT(silent); i++)
    {
        const long unit = silent[i / 2];

        quick = i % 2;
        scenario = "before the valve there is no music in the Pinnacle, on its bridge and before that";
        start();
        port_settings.quickMusic = quick;
        uncut = 1;
        valve = 0;
        level.streamUnitID = raziel.currentStreamUnitID = unit;
        enter("bb", 0);
        beats(120);
        CHECK(is_heard("aa room") && (playing[0] == 0));

        scenario = "after it his theme plays within two seconds, with no other music before it";
        valve = 1;
        frames(60);
        CHECK(is_heard("aa room, bb room") && (level.dynamicMusicName != NULL));
        beats(120);
        CHECK(strcmp(playing, "bb room") == 0);

        scenario = "a load in such a room, whose file is at another place in the memory";
        start();
        port_settings.quickMusic = quick;
        uncut = 1;
        copy.level = level;
        strcpy(copy.name, "bb");
        copy.level.dynamicMusicName = copy.name;
        copy.level.streamUnitID = raziel.currentStreamUnitID = unit;
        moved_level = &copy.level;
        valve = 0;
        frames(5);
        CHECK(copy.level.dynamicMusicName == NULL);
        valve = 1;
        frames(1);
        CHECK(copy.level.dynamicMusicName == copy.name);
        moved_level = NULL;

        scenario = "without that way the room has its music";
        start();
        port_settings.quickMusic = quick;
        uncut = 1;
        way = valve = 0;
        level.streamUnitID = raziel.currentStreamUnitID = unit;
        enter("bb", 0);
        frames(5);
        CHECK(level.dynamicMusicName != NULL);
        way = 1;

        scenario = "without -uncut nothing hides the music of that room";
        start();
        port_settings.quickMusic = quick;
        uncut = 0;
        level.streamUnitID = raziel.currentStreamUnitID = unit;
        enter("bb", 0);
        frames(5);
        CHECK(level.dynamicMusicName != NULL);

        scenario = "another room has its music";
        uncut = 1;
        level.streamUnitID = raziel.currentStreamUnitID = (unit == -4743) ? -4744 : 79;
        frames(5);
        CHECK(level.dynamicMusicName != NULL);
    }

    scenario = "from one such room to the next, before the valve and after it: each has its own name again";
    start();
    uncut = 1;
    valve = 0;
    level.streamUnitID = raziel.currentStreamUnitID = 80;
    enter("bb", 0);
    frames(1);
    copy.level.dynamicMusicName = copy.name;
    copy.level.streamUnitID = raziel.currentStreamUnitID = 81;
    moved_level = &copy.level;
    frames(1);
    CHECK((level.dynamicMusicName == NULL) && (copy.level.dynamicMusicName == NULL));
    valve = 1;
    frames(1);
    CHECK(copy.level.dynamicMusicName == copy.name);
    moved_level = NULL;
    raziel.currentStreamUnitID = 80;
    frames(1);
    CHECK((level.dynamicMusicName != NULL) && (strncmp(level.dynamicMusicName, "bb", 2) == 0));

    uncut = 0;
}

/* With -uncut the fights of Turel and Dumah have the area's combat music in each mood. The count is the one after the boss's scene */
static void test_fights(void)
{
    static const int moods[] = { 0, 3, 4, 2, 1 };
    static const struct { const char *name; long unit; int variable, count, uncut, combat; } row[] =
    {
        { "Turel's scene", TUREL_ARENA, TUREL_COUNT, 1, 1, 0 }, { "Turel's fight", TUREL_ARENA, TUREL_COUNT, 2, 1, 1 }, { "Turel is dead", TUREL_ARENA, TUREL_COUNT, 3, 1, 0 },
        { "Dumah's scene", DUMAH_HALL, DUMAH_COUNT, 1, 1, 0 }, { "Dumah's fight", DUMAH_HALL, DUMAH_COUNT, 2, 1, 1 }, { "Dumah's fight on the disc", DUMAH_HALL, DUMAH_COUNT, 2, 0, 0 },
        { "Rahab's hall, when Turel still lives", 21388, TUREL_COUNT, 2, 1, 0 },
        { "Dumah's fight, in another room", DUMAH_DIES, DUMAH_COUNT, 2, 1, 0 }, { "Zephon's fight is as on the disc", -4744, ZEPHON_COUNT, 2, 1, 0 },
        { "Melchiah's fight is as on the disc", 21001, SKINNER_COUNT, 2, 1, 0 }
    };
    int i, k;

    for (i = 0; i < COUNT(row) * 2; i++)
    {
        const long unit = row[i / 2].unit;

        scenario = row[i / 2].name;
        start();
        uncut = row[i / 2].uncut;
        level.streamUnitID = raziel.currentStreamUnitID = unit;
        enter("aa", (unit != DUMAH_DIES) ? BATTLE_ROOM : 0);

        if (i & 1)
        {
            realm = gameTrackerX.gameData.asmData.MorphType = 1;
            SOUND_PlaneShift(1);
            beats(20);
        }

        frames(1);
        aadMem->userVariables[row[i / 2].variable] = row[i / 2].count;
        frames(1);

        for (k = 0; k < COUNT(moods); k++)
        {
            port_music_set(MOOD, moods[k]);
            CHECK(aadMem->userVariables[MOOD] == (row[i / 2].combat ? 4 : moods[k]));
        }
    }

    scenario = "the flag at the end of his scene: the music that starts at the next bar has the mood of the fight";
    start();
    uncut = 1;
    level.streamUnitID = raziel.currentStreamUnitID = TUREL_ARENA;
    enter("aa", BATTLE_ROOM);
    frames(1);
    aadMem->userVariables[TUREL_COUNT] = 1;
    SOUND_UpdateSound();
    CHECK(aadMem->userVariables[MOOD] == 0);
    solve();
    SOUND_UpdateSound();
    CHECK(aadMem->userVariables[MOOD] == 4);

    scenario = "the boss dies, and the mood that the game wants comes back";
    start();
    uncut = 1;
    level.streamUnitID = raziel.currentStreamUnitID = TUREL_ARENA;
    enter("aa", BATTLE_ROOM | 0x8);     /* danger */
    frames(1);
    aadMem->userVariables[TUREL_COUNT] = 2;
    frames(1);
    CHECK(aadMem->userVariables[MOOD] == 4);
    aadMem->userVariables[TUREL_COUNT] = 3;
    frames(1);
    CHECK(aadMem->userVariables[MOOD] == 3);

    scenario = "he leaves the boss's room in the fight";
    aadMem->userVariables[TUREL_COUNT] = 2;
    frames(1);
    CHECK(aadMem->userVariables[MOOD] == 4);
    level.streamUnitID = raziel.currentStreamUnitID = 77;
    enter("aa", 0x8);
    frames(1);
    CHECK(aadMem->userVariables[MOOD] == 3);

    scenario = "the main menu after a fight: there is no Raziel";
    start();
    uncut = 1;
    level.streamUnitID = raziel.currentStreamUnitID = TUREL_ARENA;
    enter("aa", BATTLE_ROOM);
    frames(1);
    aadMem->userVariables[TUREL_COUNT] = 2;
    frames(1);
    CHECK(aadMem->userVariables[MOOD] == 4);
    gameTrackerX.playerInstance = NULL;
    SOUND_UpdateSound();
    CHECK(aadMem->userVariables[MOOD] == 0);

    uncut = 0;
}

/* A skipped scene raises its flags in one picture, and the music takes one at a bar. The script says how many there were */
static void test_skipped_scene(void)
{
    static const struct { const char *name; long unit; int event, variable, value, music, flag, count, waits, counted, still; } row[] =
    {
        { "Dumah's revival, skipped at its start", DUMAH_HALL, 3, 1, 1, DUMAH_COUNT, BATTLE_ROOM, 0, 1, 1, 1 },
        { "Dumah's revival, skipped after his theme has started", DUMAH_HALL, 3, 1, 1, DUMAH_COUNT, BATTLE_ROOM, 1, 1, 1, 1 },
        { "Dumah's revival, and the music has taken the only flag it saw", DUMAH_HALL, 3, 1, 1, DUMAH_COUNT, BATTLE_ROOM, 1, 0, 1, 1 },
        { "Dumah's revival, the music has both flags", DUMAH_HALL, 3, 1, 1, DUMAH_COUNT, BATTLE_ROOM, 2, 0, 2, 0 },
        { "Turel's scene, skipped at its start", TUREL_ARENA, 7, 0, 1, TUREL_COUNT, BATTLE_ROOM, 0, 1, 1, 1 },
        { "the scene of Turel's death, skipped", TUREL_ARENA, 8, 4, 1, TUREL_COUNT, BATTLE_ROOM, 2, 0, 2, 1 },
        { "Zephon's scene, skipped at its start", -4744, 4, 4, 1, ZEPHON_COUNT, BATTLE_ROOM, 0, 1, 1, 1 },
        { "Rahab's scene, skipped", 21388, 3, 4, 1, RAHAB_COUNT, BATTLE_ROOM, 0, 0, 0, 1 },
        { "the scene of Rahab's death, skipped", 21388, 1, 4, 4, RAHAB_COUNT, BATTLE_ROOM, 1, 0, 1, 1 },
        { "a room that is no battle room now", DUMAH_HALL, 3, 1, 1, DUMAH_COUNT, 0, 0, 1, 0, 1 }
    };
    static Event event;
    static struct { long count; Event *event[1]; } list = { 1, { &event } };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        start();
        level.streamUnitID = raziel.currentStreamUnitID = row[i].unit;
        enter("aa", row[i].flag);
        frames(1);
        level.PuzzleInstances = (EventPointers *)&list;
        event = (Event){ .eventNumber = row[i].event };
        event.eventVariables[row[i].variable] = row[i].value;
        aadMem->userVariables[row[i].music] = row[i].count;
        aadMem->userVariables[SOLVED] = row[i].waits;
        port_music_after_skip();
        CHECK((aadMem->userVariables[row[i].music] == row[i].counted) && (aadMem->userVariables[SOLVED] == row[i].still));
    }
}

/* undrct17: event 3 has the entrance, and event 4 the fight (its step, and the waves so far) */
static void test_priestess(void)
{
    enum { HALL = -29835, PIECE = 102 };
    static const struct { const char *name; int uncut, entrance, step, wave, mood, piece, plays; } row[] =
    {
        { "he comes into the hall", 1, 0, 0, 0, 0, 0, 0 }, { "the gate shuts", 1, 1, 0, 0, 0, 1, 0 }, { "the talk", 1, 1, 2, 0, 3, 1, 3 },
        { "he sees her first servant", 1, 1, 4, 0, 4, 1, 4 }, { "he can move", 1, 1, 10, 1, 0, 0, 4 }, { "nobody sees him", 1, 1, 5, 1, 3, 0, 4 },
        { "her last run", 1, 1, 8, 3, 0, 0, 4 }, { "the blow", 1, 1, 11, 3, 0, 0, 0 }, { "she is dead", 1, 1, 9, 3, 3, 0, 3 }, { "without -uncut", 0, 1, 5, 1, 3, 0, 3 }
    };
    static Event events[2];
    static struct { long count; Event *event[2]; } list = { 2, { &events[0], &events[1] } };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        start();
        uncut = row[i].uncut;
        level.streamUnitID = raziel.currentStreamUnitID = HALL;
        level.PuzzleInstances = (EventPointers *)&list;
        events[0] = (Event){ .eventNumber = 3, .eventVariables = { row[i].entrance } };
        events[1] = (Event){ .eventNumber = 4, .eventVariables = { row[i].step, row[i].wave } };
        enter("aa", 0);
        frames(1);
        port_music_set(MOOD, row[i].mood);
        CHECK((aadMem->userVariables[PIECE] == row[i].piece) && (aadMem->userVariables[MOOD] == row[i].plays));
    }

    scenario = "the battle music ends with her, and the mood that the game wants comes back";
    start();
    uncut = 1;
    level.streamUnitID = raziel.currentStreamUnitID = HALL;
    level.PuzzleInstances = (EventPointers *)&list;
    events[1] = (Event){ .eventNumber = 4, .eventVariables = { 5, 1 } };
    enter("aa", 0x8);         /* danger: the game sends it one time */
    frames(2);
    CHECK(aadMem->userVariables[MOOD] == 4);
    events[1].eventVariables[0] = 11;
    frames(1);
    CHECK(aadMem->userVariables[MOOD] == 3);
    port_music_set(MOOD, 0);
    CHECK(aadMem->userVariables[MOOD] == 0);

    scenario = "he goes out of the hall, as after a death";
    events[1].eventVariables[0] = 5;
    frames(1);
    CHECK(aadMem->userVariables[MOOD] == 4);
    level.streamUnitID = raziel.currentStreamUnitID = 77;
    frames(1);
    port_music_set(MOOD, 3);
    CHECK((aadMem->userVariables[MOOD] == 3) && (aadMem->userVariables[PIECE] == 0));

    scenario = "the main menu: there is no Raziel";
    gameTrackerX.playerInstance = NULL;
    frames(1);
    port_music_set(MOOD, 0);
    CHECK((aadMem->userVariables[MOOD] == 0) && (aadMem->userVariables[PIECE] == 0));
    gameTrackerX.playerInstance = &raziel;

    uncut = 0;
}

int main(void)
{
    static const struct itimerval limit = { .it_value.tv_sec = 5 };     /* of the processor's time */

    signal(SIGVTALRM, never_ends);
    setitimer(ITIMER_VIRTUAL, &limit, NULL);

    test_glyph_room();
    test_shaft();
    test_solved_flag();
    test_next_area();
    test_two_moves();
    test_quick();
    test_phrases();
    test_load_game();
    test_battle();
    test_skipped_scene();
    test_forge();
    test_rooms_before();
    test_pinnacle();
    test_priestess();
    test_fights();

    return 0;
}
