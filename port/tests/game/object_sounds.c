/*
 * The sounds of objects and of a room's markers keep the PlayStation's pace (fixups of
 * INSTANCE.c and GAMELOOP.c). SOUND.c counts their delays in frames, at 30 a second. At 60 the
 * pause of a burning enemy's scream was over before the fire, and it screamed again.
 * The records are this test's own.
 */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/MEMPACK.h"
#include "Game/PSX/AADSFX.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "Game/TIMER.h"
#include "Game/VOICEXA.h"
#include "settings.h"
#include "../common/check.h"
#include "../common/quiet_loop.h"

#include <string.h>

enum { SCREAM, SECOND_SCREAM, HUM, MARKER, SECOND_MARKER, CRASH, TONES };
enum { BURNING_ONLY = 0x80, ON_DEATH = 2, HAS_SOUNDS = 0x4 };
enum { SOUND_MS = 1500, FIRE_MS = 10000, RUN_MS = 14500 };

GameTracker gameTrackerX;
PortSettings port_settings;
Camera theCamera;
GlobalSaveTracker *GlobalSave;
short gEndGameNow;
long VRAM_NeedToUpdateMorph;
volatile int gameTimer;
int gamePadControllerOut;

void GAMELOOP_Process_psx(GameTracker *gameTracker);

/* --- the sound chip: each sound is SOUND_MS long --- */

typedef struct { int count, start[16], end[16]; } Played;

static int now;
static Played played[TONES];

unsigned long aadPlaySfx(unsigned int tone, int volume, int pan, int pitch)
{
    int n = played[tone].count++;

    (void)volume, (void)pan, (void)pitch;
    CHECK((tone < TONES) && (n < 16));
    played[tone].start[n] = now;
    played[tone].end[n] = now + SOUND_MS;

    return ((tone + 1) << 8) | n;
}

static int *end_of(unsigned long handle) { return &played[(handle >> 8) - 1].end[handle & 0xFF]; }
int aadIsSfxPlaying(unsigned long handle) { return now < *end_of(handle); }
int aadIsSfxPlayingOrRequested(unsigned long handle) { return now < *end_of(handle); }
unsigned long aadStopSfx(unsigned long handle) { *end_of(handle) = now; return 0; }

/* --- the game around it --- */

unsigned long TIMER_GetTimeMS() { return now; }
unsigned long TIMER_TimeDiff(unsigned long since) { (void)since; return 0; }
int GetRCnt(int counter) { (void)counter; return 0; }
G2Bool G2Anim_Install() { return 1; }
char *MEMPACK_Malloc(unsigned long size, unsigned char type) { (void)type; return calloc(1, size); }
void *port_prim_base(long size) { return calloc(1, size); }
int port_debug_key_pressed(void) { return 0; }
void SAVE_MarkDeadDead(Instance *instance) { (void)instance; }
int VOICEXA_IsPlayingOrPaused(void) { return 0; }
void GAMELOOP_DisplayFrame(GameTracker *gameTracker) { (void)gameTracker; }

/* an enemy that burns until the fire is out */
static uintptr_t enemy_query(Instance *enemy, unsigned long query)
{
    (void)enemy;

    return (query == queryPhysicalAbility) ? 0x20 : ((query == queryPhysicalMode) && (now < FIRE_MS)) ? 0x10000 : 0;
}

/* --- the room --- */

typedef struct
{
    unsigned char mark[4];      /* 190, 239, the number of sounds */
    ObjectPeriodicSound periodic;
    unsigned short tone;
} Sounds;

#define RECORD(name, tone, ...) static Sounds name = { { 190, 239, 1 }, { .numSfxIDs = 1, .maxVolume = 90, __VA_ARGS__ }, tone }

/* the longest pause that a record can have: it outlasts the fire */
RECORD(scream, SCREAM, .flags = BURNING_ONLY, .initialDelay = 12, .onTime = 60, .offTime = 255);
RECORD(second_scream, SECOND_SCREAM, .flags = BURNING_ONLY, .initialDelay = 12, .onTime = 60, .offTime = 255);
RECORD(hum, HUM, .initialDelay = 20, .onTime = 100, .offTime = 30);
RECORD(marker, MARKER, .initialDelay = 40, .onTime = 24, .offTime = 45);
RECORD(second_marker, SECOND_MARKER, .initialDelay = 40, .onTime = 24, .offTime = 45);

static struct { unsigned char mark[4]; ObjectOneShotSound once; unsigned short tone; } crash =
    { { 190, 239, 1 }, { .type = ON_DEATH, .numSfxIDs = 1, .maxVolume = 90 }, CRASH };

static Object object[4];
static Instance instance[4];
static SFXMkr markers[2];
static int frame;

/* a room with two enemies, a thing that hums, one that crashes when it breaks, and two markers */
static void start(const char *name, int limit)
{
    static void *const data[4] = { &scream, &second_scream, &hum, &crash };
    static BSPNode root;
    static BSPTree tree = { .bspRoot = &root };
    static Terrain terrain = { .BSPTreeArray = &tree };
    static Level level = { .terrain = &terrain, .NumberOfSFXMarkers = COUNT(markers), .SFXMarkerList = markers };
    static Instance raziel;
    InstanceList *list;
    int i;

    scenario = name;
    now = frame = 0;
    port_settings.fpsLimit = limit;
    memset(played, 0, sizeof(played));
    memset(instance, 0, sizeof(instance));
    memset(markers, 0, sizeof(markers));
    memset(&gameTrackerX, 0, sizeof(gameTrackerX));

    for (i = 0; i < 16; i++)
    {
        SndCloseSfxChannel(i);
    }

    GAMELOOP_InitGameTracker();
    list = gameTrackerX.instanceList;
    memset(list, 0, sizeof(*list));
    gameTrackerX.sound.gSfxOn = 1;
    gameTrackerX.playerInstance = &raziel;
    markers[0].soundData = (unsigned char *)&marker;
    markers[1].soundData = (unsigned char *)&second_marker;
    StreamTracker.StreamList[0].used = 2;
    StreamTracker.StreamList[0].level = &level;

    for (i = 0; i < COUNT(instance); i++)
    {
        object[i].oflags = 0x10000;     /* it is never put to sleep */
        object[i].oflags2 = HAS_SOUNDS;
        object[i].soundData = data[i];
        instance[i].object = &object[i];
        instance[i].flags = 0x100000;   /* it moves on no path */
        instance[i].queryFunc = (i < 2) ? enemy_query : NULL;
        instance[i].next = list->first;
        list->first = &instance[i];
        list->numInstances++;
    }
}

/* -uncut moves the markers of the Cathedral's pipes, before the game processes them, and in the same steps */
static int steps_told, markers_before;

void port_pipe_sound_frame(int ticks)
{
    steps_told += ticks;
    markers_before += markers[0].sfxTbl[0].state != 0;
}

/* until `end`, with `rate` frames a second */
static void play(int rate, int end)
{
    while (now < end)
    {
        now = ++frame * 1000 / rate;
        GAMELOOP_Process_psx(&gameTrackerX);
    }
}

static void test_pipes(void)
{
    start("the markers of the pipes move before their sounds", 60);
    steps_told = markers_before = 0;

    while (steps_told == 0)
    {
        CHECK(markers[0].sfxTbl[0].state == 0);
        play(60, now + 1);
    }

    CHECK((markers_before == 0) && (markers[0].sfxTbl[0].state != 0));
}

static void test_pace(void)
{
    static const struct { const char *name; int rate; } row[] =
    {
        { "60 FPS", 60 }, { "a limit of 60 FPS, and 20 are reached", 20 }
    };
    Played want[TONES];
    int i, tone, n;

    start("30 FPS", 30);
    play(30, RUN_MS);
    CHECK((played[SCREAM].count == 1) && (played[SECOND_SCREAM].count == 1));
    CHECK(played[SCREAM].start[0] == 14 * 1000 / 30);       /* the first frame, 12 of delay, the scream */
    CHECK((played[HUM].count > 3) && (played[MARKER].count > 3));
    memcpy(want, played, sizeof(want));

    for (i = 0; i < COUNT(row); i++)
    {
        start(row[i].name, 60);
        play(row[i].rate, RUN_MS);

        for (tone = 0; tone < TONES; tone++)
        {
            CHECK(played[tone].count == want[tone].count);

            for (n = 0; n < want[tone].count; n++)
            {
                int late = played[tone].start[n] - want[tone].start[n];

                CHECK(abs(late) < 100 + want[tone].start[n] / 50);      /* the game's clock has whole milliseconds */
            }
        }
    }
}

/* the death asks for two steps in one frame: the thing is gone in the next one */
static void test_death(void)
{
    start("a thing breaks at 60 FPS", 60);
    play(60, 500);
    CHECK(played[CRASH].count == 0);
    INSTANCE_PlainDeath(&instance[3]);
    CHECK(played[CRASH].count == 1);
}

int main(void)
{
    static MATRIX matrix;
    static GlobalSaveTracker save;

    theCamera.core.cwTransform2 = theCamera.core.wcTransform2 = &matrix;
    GlobalSave = &save;
    GAMELOOP_AllocStaticMemory();
    test_pace();
    test_pipes();
    test_death();

    return 0;
}
