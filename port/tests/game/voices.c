/*
 * Voices in another language (voices.c, voice_files.c) with the game's voices (VOICEXA.c), the drive (cd_drive.c)
 * and the mixer (spu.c). The disc, the Remaster and the decoder are invented: each frame of a file has its number, so
 * the test knows which frame it hears. Time moves with the mixer's output.
 */
#include "common.h"
#include "port/cd_drive.h"
#include "settings.h"
#include "subtitle_files.h"
#include "uncut_content.h"
#include "voice_files.h"
#include "voices.h"
#include "Game/GAMELOOP.h"
#include "Game/VOICEXA.h"
#include "Game/PSX/AADLIB.h"
#include "../common/game_folder.h"
#include "../common/psycross.h"

#include <SDL.h>

#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

enum { VOICES_ON = 0x80000, WAITS = 0, PLAYS = 2, STOP = 1, FULL = 127 };
enum { RATE = 44100, SECTOR = 294, CHUNK = 512, LATEST = 10 };      /* frames, and the sectors that the game leaves out at most */
enum { LINE = 8, OTHER = 11, TOWNSMAN = 23 };                       /* voices: FEMALE10, RONIN04, and the other recording of MALEA08 */
enum { VOICE_FILE = 96, FILE_STEP = 32, MOVIE = 1600, MOVIE_SECTORS = 600, DISC_SECTORS = 2300, DISC_LENGTH = 300 };
enum { SHORT = RATE, LONG = 3 * RATE + 7, INTRO_FRAMES = MOVIE_SECTORS * SECTOR * 101 / 100 };        /* of the files: a line of the disc has 2 s */
enum { DISC_VOICE = 2, DISC_MOVIE = 3 };                            /* the disc's sound: always the same sample */

void CINE_Play(char *strfile, unsigned short mask, int buffers);
void putVoiceCommand(XAVoiceTracker *vt, unsigned char voiceCmd, unsigned char nextVoiceStatus, int voiceCmdParam);
void port_SpuInit(void);
void port_cd_set_image(const char *path);

extern XAVoiceTracker voiceTracker;

static XAVoiceListEntry list[SUBTITLE_VOICES];

GameTracker gameTrackerX;
PortSettings port_settings;
XAVoiceListEntry *voiceList = list;
InterfaceItem InterfaceItems[6];
unsigned int port_rc1_ticks;
long DoMainMenu;
int devstation;

void aadStartMusicMasterVolFade(int volume, int step, void (*done)()) { (void)volume, (void)step, (void)done; }
void port_subtitles_voice(int voice) { (void)voice; }
void port_achievements_frame(void) { }
void port_irq_handler_begin(void) { }
void port_irq_handler_end(void) { }
void port_mod_patch_sector(int lba, unsigned char *data) { (void)lba, (void)data; }
int port_has_flag(const char *name) { (void)name; return 0; }
int port_sr2_movie_play(const char *name, unsigned short mask) { (void)name, (void)mask; return 0; }
int port_dc_movie_play(const char *name, unsigned short mask) { (void)name, (void)mask; return 0; }
int port_pc_movie_play(const char *name, unsigned short mask) { (void)name, (void)mask; return 0; }

/* a voice that -uncut ends early: its sectors for each language that is heard. -1: none */
static int cut_voice = -1;
static const int cut_end[LANGUAGE_COUNT] = { [LANGUAGE_ENGLISH] = 170, [LANGUAGE_GERMAN] = 240 };

int port_uncut_voice_end(int voice, int language, int sectors) { return (voice == cut_voice) ? cut_end[language] : sectors; }

/* --- the decoder. A file is "VOICE <frames> <rate> <sign>" --- */

struct stb_vorbis { int frames, rate, sign, place; };

static int decoders;
static stb_vorbis *last;                    /* that was opened */

stb_vorbis *stb_vorbis_open_memory(const unsigned char *data, int size, int *error, const stb_vorbis_alloc *alloc)
{
    stb_vorbis v = { 0 }, *file;
    char text[40];

    (void)alloc;
    *error = 0;
    snprintf(text, sizeof(text), "%.*s", size, data);

    if (sscanf(text, "VOICE %d %d %d", &v.frames, &v.rate, &v.sign) != 3)
    {
        return NULL;
    }

    file = malloc(sizeof(*file));
    *file = v;
    decoders++;
    last = file;
    return file;
}

void stb_vorbis_close(stb_vorbis *f) { decoders -= (f != NULL); free(f); }
stb_vorbis_info stb_vorbis_get_info(stb_vorbis *f) { return (stb_vorbis_info){ .sample_rate = f->rate, .channels = 1 }; }
unsigned int stb_vorbis_stream_length_in_samples(stb_vorbis *f) { return f->frames; }
int stb_vorbis_seek(stb_vorbis *f, unsigned int sample) { f->place = sample; return sample < (unsigned int)f->frames; }

/* As the real one, it gives less than it is asked for only at the end. */
int stb_vorbis_get_samples_short_interleaved(stb_vorbis *f, int channels, short *buffer, int num_shorts)
{
    int count = MIN(num_shorts / channels, f->frames - f->place), i;

    CHECK(channels == 2);

    for (i = 0; i < count; i++, f->place++)
    {
        buffer[i * 2] = f->sign * (f->place % 100 + 1) * 300;
        buffer[i * 2 + 1] = f->place / 100 * 16;
    }

    return count;
}

/* --- time, and what is heard --- */

static double now, frozen_at;               /* seconds */
static int frozen;                          /* no vblank comes */
static int chunk = CHUNK;
static double vblanks = 60;                 /* in a second of the mixer */
static SDL_AudioCallback mixer;
static short heard[RATE * 12][2];
static int count;                           /* of heard */

int VSync(int mode)
{
    (void)mode;
    frozen_at = frozen ? frozen_at : now;
    return (int)(frozen_at * vblanks);
}

SDL_AudioDeviceID __wrap_SDL_OpenAudioDevice(const char *device, int capture, const SDL_AudioSpec *want, SDL_AudioSpec *have, int changes)
{
    (void)device, (void)capture, (void)have, (void)changes;
    CHECK((want->freq == RATE) && (want->channels == 2));
    mixer = want->callback;
    return 1;
}

static void sound(int milliseconds)
{
    double end = now + milliseconds / 1000.0;

    while (now < end)
    {
        CHECK(count + chunk <= COUNT(heard));
        mixer(NULL, (Uint8 *)heard[count], chunk * sizeof(heard[0]));
        count += chunk;
        now += (double)chunk / RATE;
    }
}

static void play(int milliseconds)
{
    int i;

    for (i = 0; i < milliseconds; i += 33)
    {
        VOICEXA_Tick();
        port_cd_pump();
        sound(33);
    }
}

/* the sample before the mixer's volumes */
static double level(int i, int side) { return heard[i][side] * (32768.0 / (FULL << 8)) * (16384.0 / 16383); }
static int quiet(int i) { return (heard[i][0] == 0) && (heard[i][1] == 0); }

static int first_sound(int i)
{
    while ((i < count) && quiet(i))
    {
        i++;
    }

    return i;
}

/* the frames of a file from `first` on, without a gap: how many */
static int check_frames(int from, int first, int sign)
{
    int start = first_sound(from), i;

    for (i = start; (i < count) && !quiet(i); i++)
    {
        int number = (int)(level(i, 1) / 16 + 0.5) * 100 + (int)(level(i, 0) * sign / 300 + 0.5) - 1;

        if (number != first + i - start)
        {
            fprintf(stderr, "%s %s: frame %d, not %d\n", VARIANT, scenario, number, first + i - start);
            abort();
        }
    }

    CHECK(first_sound(i) == count);
    return i - start;
}

/* only the disc: the filter of the drive needs some samples, and lowers the level a bit */
static int check_disc(int from, int sound)
{
    int start = first_sound(from), i, whole = 0;

    for (i = start; i < count; i++)
    {
        double share = level(i, 0) / (sound << 12);

        CHECK(heard[i][0] == heard[i][1]);
        CHECK((share > -0.3) && (share < 1.3));
        whole += (share > 0.88) && (share < 0.93);
    }

    return whole;
}

/* --- the disc --- */

static void write_disc(void)
{
    static unsigned char sector[2352];
    FILE *f = __real_port_fopen(in_folder("disc.bin"), "wb");
    int lba, i;

    for (lba = 0; lba < DISC_SECTORS; lba++)
    {
        int movie = (lba >= MOVIE), sample = movie ? DISC_MOVIE : DISC_VOICE;

        memset(sector, 0, sizeof(sector));
        CdIntToPos(lba, (CdlLOC *)&sector[12]);
        sector[15] = 2;
        sector[16] = 1;
        sector[17] = movie ? 1 : lba % 16;
        sector[18] = (movie && (lba % 8 != 0)) ? 0x08 : 0x64;
        sector[19] = movie;             /* stereo, so a part is for 8 sectors. A voice has one of 16 */

        for (i = 0; (i < 18 * 128) && (sector[18] & 4); i++)
        {
            sector[24 + i] = (i % 128 < 16) ? 0 : sample * 0x11;
        }

        CHECK(fwrite(sector, sizeof(sector), 1, f) == 1);
    }

    fclose(f);
}

CdlFILE *__wrap_CdSearchFile(CdlFILE *file, char *name)
{
    (void)name;
    CdIntToPos(MOVIE, &file->pos);
    file->size = MOVIE_SECTORS * 2048;
    return file;
}

/* the player of the movies, as far as the drive sees it */
void CINE_Play_psx(char *name, unsigned short mask, int buffers)
{
    SpuCommonAttr volume = { .mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX };
    CdlFILE file;

    (void)mask, (void)buffers;
    volume.cd.volume.left = volume.cd.volume.right = FULL << 8;
    volume.cd.mix = 1;
    SpuSetCommonAttr(&volume);
    CdSearchFile(&file, name);
    CdControl(CdlSetloc, (u_char *)&file.pos, NULL);
    CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT | CdlModeSize1);
    sound(MOVIE_SECTORS * 1000 / 150);
    CdControl(CdlPause, NULL, NULL);
    sound(100);
}

/* --- the Remaster and the copy --- */

static void shell(const char *command, const char *name)
{
    char line[400];

    snprintf(line, sizeof(line), "%s '%s'", command, in_folder(name));
    CHECK(system(line) == 0);
}

static void write_sound(const char *name, int frames, int rate, int sign)
{
    char bytes[40];

    snprintf(bytes, sizeof(bytes), "VOICE %d %d %d", frames, rate, sign);
    write_bytes(name, bytes);
}

/* the Remaster's German sound of a voice */
static const char *track(const char *name)
{
    static char path[200];

    snprintf(path, sizeof(path), REMASTER "/1/TRACKS/DE/%s.OGG", name);
    return path;
}

/* The sounds without a text have names of these forms. */
static void make_remaster(void)
{
    static const char *const others[] =
    {
        "ACLALU", "ALUKA", "FEMALE", "KANKRT", "KANORC", "KANPIL", "MALEA", "MALEB", "MCLMOR", "MORLOC", "RAZCLS",
        "RAZKRT", "RAZMSC", "RAZOPN", "RCLASH", "RONIN", "SCLSKN", "SKINER", "SLUAGH", "WALLCR", "WCLCAT", "WRAITH"
    };
    enum { NUMBERS = 30 };

    char name[200];
    int i;

    make_folders(REMASTER "/1/AREA");
    make_folders(REMASTER "/1/TRACKS/DE");
    make_folders(REMASTER "/1/TEXT/DE");
    write_bytes(REMASTER "/1/TEXTURES.BIG", "");
    write_sound(track("KAININT"), SHORT, RATE, 1);

    for (i = 0; i < SUBTITLE_VOICES; i++)
    {
        if (subtitle_names[i][0] != '\0')
        {
            snprintf(name, sizeof(name), REMASTER "/1/TEXT/DE/%s.TXT", subtitle_names[i]);
            write_bytes(name, subtitle_names[i]);
            write_sound(track(subtitle_names[i]), SHORT, RATE, 1);
        }
    }

    for (i = 0; i < COUNT(others) * NUMBERS; i++)
    {
        snprintf(name, sizeof(name), "%s%02d", others[i / NUMBERS], i % NUMBERS);
        write_sound(track(name), SHORT, RATE, 1);
    }
}

#define COPY(name) "lost/voices/de/" name

/* The game starts with this choice: no line, all sliders at 10 */
static void start(const char *name, int language)
{
    int i;

    scenario = name;
    memset(&gameTrackerX, 0, sizeof(gameTrackerX));
    memset(&voiceTracker, 0, sizeof(voiceTracker));
    gameTrackerX.debugFlags = VOICES_ON;
    gameTrackerX.sound.gVoiceOn = 1;
    gameTrackerX.sound.gVoiceVol = FULL;

    for (i = 0; i < COUNT(voiceTracker.xaFileInfo); i++)
    {
        voiceTracker.xaFileInfo[i].startPos = VOICE_FILE + i * FILE_STEP;
    }

    for (i = 0; i < SUBTITLE_VOICES; i++)
    {
        list[i].length = DISC_LENGTH;
    }

    port_voices_use(LANGUAGE_ENGLISH);
    CdControl(CdlPause, NULL, NULL);
    port_settings_defaults(&port_settings);
    CHECK(port_settings.voices == LANGUAGE_ENGLISH);
    port_settings.voices = language;
    port_voices_start();
    sound(50);
    count = 0;
}

static void speak(int voice, int milliseconds)
{
    count = 0;
    VOICEXA_Play(voice, 0);
    play(milliseconds);
}

/* A line from its start to its end: this language is heard, and the game waits for so many frames. */
static void whole_line(int voice, int language, int frames, int sign)
{
    int i;

    speak(voice, 300);      /* each command of the drive takes one frame of the game */
    CHECK((voiceTracker.voiceStatus == PLAYS) && (port_voices_spoken() == language));

    for (i = 0; (i < 200) && (voiceTracker.voiceStatus != WAITS); i++)
    {
        play(33);
    }

    CHECK(voiceTracker.voiceStatus == WAITS);
    CHECK(abs(count - frames) < 8 * RATE / 30 + LATEST * SECTOR);
    play(100);

    if (language == LANGUAGE_ENGLISH)
    {
        CHECK(check_disc(0, DISC_VOICE) > frames - RATE / 4);
    }
    else
    {
        int length = check_frames(0, 0, sign), late = (voice == cut_voice) ? RATE / 30 : 0;     /* the game ends it with a tick */

        CHECK((length <= frames + late) && (length > frames - LATEST * SECTOR));
    }
}

#define ENGLISH_LINE(voice)     whole_line(voice, LANGUAGE_ENGLISH, DISC_LENGTH * SECTOR, 1)
#define GERMAN_LINE(voice)      whole_line(voice, LANGUAGE_GERMAN, LONG, 1)

/* --- the player's files --- */

static void test_no_files(void)
{
    start("no Remaster and no copy: English, and no file is opened for a voice", LANGUAGE_ENGLISH);
    CHECK(!port_voices_found());
    opened = 0;
    ENGLISH_LINE(LINE);
    CHECK((opened == 0) && !has("lost"));

    start("the setting is German: the same, and it stays", LANGUAGE_GERMAN);
    CHECK(!port_voices_found() && (port_voices() == LANGUAGE_ENGLISH) && (port_settings.voices == LANGUAGE_GERMAN));
    opened = 0;
    ENGLISH_LINE(LINE);
    CHECK((opened == 0) && !has("lost"));
}

static void test_copy(void)
{
    make_remaster();
    start("the Remaster, and the voices are English: no copy", LANGUAGE_ENGLISH);
    CHECK(port_voices_found() && !has("lost"));
    opened = 0;
    ENGLISH_LINE(LINE);
    CHECK(opened == 0);

    remove(in_folder(track("RONIN04")));
    scenario = "a Remaster that lacks a file: the copy does not count";
    CHECK(!port_voices_use(LANGUAGE_GERMAN) && has(COPY("FEMALE10.OGG")) && !has(COPY("COMPLETE.TXT")) && (port_voices() == LANGUAGE_ENGLISH));

    scenario = "no room on the disk";
    shell("rm -r", "lost/voices");
    write_bytes("lost/voices", "");
    write_sound(track("RONIN04"), SHORT, RATE, 1);
    CHECK(!port_voices_use(LANGUAGE_GERMAN));
    remove(in_folder("lost/voices"));

    /* the sounds that the other tests play */
    write_sound(track("FEMALE10"), LONG, RATE, 1);
    write_sound(track("RONIN04"), SHORT, RATE, -1);
    write_sound(track("MALEB08"), LONG + 1000, RATE, -1);
    write_sound(track("RAZMSC08"), SHORT, RATE, -1);
    write_sound(track("KAININT"), INTRO_FRAMES, RATE, 1);

    start("the next try copies all files, and only of this language", LANGUAGE_GERMAN);
    CHECK((port_voices() == LANGUAGE_GERMAN) && has(COPY("COMPLETE.TXT")) && has(COPY("KAININT.OGG")) && has(COPY("FEMALE10.TXT")) && !has("lost/voices/fr"));
    CHECK(!has("lost/text"));
    GERMAN_LINE(LINE);

    scenario = "the texts";
    {
        char text[SUBTITLE_FILE_SIZE];

        CHECK(voice_file_text(LINE, LANGUAGE_GERMAN, text) && (strcmp(text, "FEMALE10") == 0));
        CHECK(voice_file_text(TOWNSMAN, LANGUAGE_GERMAN, text) && (strcmp(text, "MALEA08") == 0));
        CHECK(!voice_file_text(0, LANGUAGE_GERMAN, text));
    }

    scenario = "each recording has its own sound";
    whole_line(TOWNSMAN, LANGUAGE_GERMAN, LONG + 1000, -1);
    whole_line(TOWNSMAN + 1, LANGUAGE_GERMAN, SHORT, 1);
    whole_line(0, LANGUAGE_GERMAN, SHORT, -1);

    remove(in_folder(REMASTER "/1/TEXTURES.BIG"));
    start("the copy is enough, without the Remaster", LANGUAGE_GERMAN);
    CHECK(port_voices_found() && !port_voices_use(LANGUAGE_FRENCH) && (port_voices() == LANGUAGE_GERMAN));
    GERMAN_LINE(LINE);

    remove(in_folder(COPY("COMPLETE.TXT")));
    start("a copy that was cut off", LANGUAGE_GERMAN);
    ENGLISH_LINE(LINE);
    write_bytes(COPY("COMPLETE.TXT"), "");
}

/* One file of the copy is not right: only that line is English, with the length of the disc. */
static void test_damaged(void)
{
    static const struct { const char *name, *bytes; } row[] =
    {
        { "no file", NULL }, { "an empty file", "" }, { "a damaged file", "OggS" }, { "another rate", "VOICE 50000 48000 1" },
        { "no length", "VOICE 0 44100 1" }, { "a length that cannot be right", "VOICE 2000000000 44100 1" },
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        start(row[i].name, LANGUAGE_GERMAN);
        write_text(COPY("FEMALE10.OGG"), row[i].bytes);
        ENGLISH_LINE(LINE);
        whole_line(OTHER, LANGUAGE_GERMAN, SHORT, -1);
    }

    write_sound(COPY("FEMALE10.OGG"), LONG, RATE, 1);
}

/* --- play --- */

static void test_play(void)
{
    int before, stopped, place, length, i;

    start("no gap, whenever the line starts, and with each size of the output's blocks", LANGUAGE_GERMAN);

    for (i = 0; i < 60; i++)
    {
        chunk = CHUNK << i % 3;
        now += i / 60.0 / 60;
        GERMAN_LINE(LINE);
    }

    chunk = CHUNK;

    scenario = "a line of another file takes the place of one that has just been asked for";

    for (i = 1; i <= 8; i++)
    {
        count = 0;
        VOICEXA_Play(LINE, 0);
        play(33 * i);
        whole_line(TOWNSMAN, LANGUAGE_GERMAN, LONG + 1000, -1);
    }

    scenario = "the drive stops: the sound does not go on for long";
    speak(LINE, 500);
    stopped = count;
    frozen = 1;
    sound(1000);

    for (i = stopped; (i < count) && !quiet(i); i++)
    {
    }

    CHECK((i < stopped + RATE / 4) && (first_sound(i) == count));
    frozen = 0;

    start("a pause: the line goes on at the drive's place, to the sample", LANGUAGE_GERMAN);
    speak(LINE, 1000);
    VOICEXA_Pause();
    play(330);
    before = check_frames(0, 0, 1);
    place = (CdPosToInt(&voiceTracker.currentPos) - VOICE_FILE) * SECTOR;
    CHECK((place > RATE / 2) && (abs(before - place) < RATE / 10));
    stopped = count;
    play(330);
    CHECK(first_sound(stopped) == count);
    VOICEXA_Resume();
    play(3000);
    length = check_frames(stopped, place, 1);
    CHECK((voiceTracker.voiceStatus == WAITS) && (place + length > LONG - LATEST * SECTOR));

    scenario = "the player skips a line";
    speak(LINE, 1000);
    putVoiceCommand(&voiceTracker, STOP, WAITS, 0);
    play(100);
    stopped = count;
    play(500);
    CHECK((first_sound(stopped) == count) && (voiceTracker.voiceStatus == WAITS));
    GERMAN_LINE(LINE);

    scenario = "the lowest level of speech is silent, and the line goes on";
    gameTrackerX.sound.gVoiceVol = 0;
    speak(LINE, 1000);
    CHECK((first_sound(0) == count) && (voiceTracker.voiceStatus == PLAYS));
    gameTrackerX.sound.gVoiceVol = FULL;

    scenario = "a line in place of one that still plays";
    speak(LINE, 500);
    whole_line(OTHER, LANGUAGE_GERMAN, SHORT, -1);

    scenario = "a line from the queue";
    speak(OTHER, 500);
    VOICEXA_Play(LINE, 1);
    play(700);
    count = 0;
    play(500);
    CHECK((voiceTracker.voiceStatus == PLAYS) && (first_sound(0) == 0) && (level(0, 0) > 0));

    scenario = "the player changes the row in the middle of a line: it counts from the next one on";
    speak(LINE, 500);
    CHECK(port_voices_use(LANGUAGE_ENGLISH) && (port_voices_spoken() == LANGUAGE_GERMAN));
    play(500);
    CHECK(check_frames(0, 0, 1) > RATE * 9 / 10);
    ENGLISH_LINE(LINE);
    speak(LINE, 500);
    CHECK(port_voices_use(LANGUAGE_GERMAN) && (port_voices_spoken() == LANGUAGE_ENGLISH));
    play(500);
    CHECK(check_disc(0, DISC_VOICE) > RATE / 2);
    GERMAN_LINE(LINE);
}

/* A voice ends before its sound does, at the place for the language that is heard. The next one is whole. */
static void test_early_end(void)
{
    start("an early end: an English line", LANGUAGE_ENGLISH);
    cut_voice = LINE;
    whole_line(LINE, LANGUAGE_ENGLISH, cut_end[LANGUAGE_ENGLISH] * SECTOR, 1);
    ENGLISH_LINE(OTHER);

    start("an early end: a dub", LANGUAGE_GERMAN);
    whole_line(LINE, LANGUAGE_GERMAN, cut_end[LANGUAGE_GERMAN] * SECTOR, 1);
    whole_line(OTHER, LANGUAGE_GERMAN, SHORT, -1);

    scenario = "an early end: the dub has no file, so the line is English";
    write_text(COPY("FEMALE10.OGG"), NULL);
    whole_line(LINE, LANGUAGE_ENGLISH, cut_end[LANGUAGE_ENGLISH] * SECTOR, 1);
    write_sound(COPY("FEMALE10.OGG"), LONG, RATE, 1);
    cut_voice = -1;
    GERMAN_LINE(LINE);
}

/* The place in the intro's file, from the right side: 100 frames have one value */
static void check_intro(void)
{
    int first = first_sound(0), i, last = 0;

    CHECK(first < RATE / 20);

    for (i = first; (i < count) && !quiet(i); i++)
    {
        last = (int)(level(i, 1) / 16 * 100);
        CHECK(abs(last - (i - first) * 1.01) < 250);
    }

    CHECK((i > (MOVIE_SECTORS - 10) * SECTOR) && (last > INTRO_FRAMES - 10 * SECTOR));
}

/* The drive's clock is not that of the sound card. In minutes the sound stays near the drive, without a gap */
static void test_clocks(void)
{
    static const double rates[] = { 60, 59.91, 60.09 };
    int i, t;

    for (i = 0; i < COUNT(rates); i++)
    {
        double start_time;

        start("a long sound, and a drive that is a bit slow or fast", LANGUAGE_GERMAN);
        write_sound(COPY("FEMALE10.OGG"), 240 * RATE, RATE, 1);
        vblanks = rates[i];
        speak(LINE, 300);
        start_time = now - (last->place / (double)RATE);

        for (t = 0; t < 40; t++)
        {
            int from, steady;

            count = 0;
            sound(5000);

            for (from = 0; (from < count) && !quiet(from); from++)
            {
            }

            steady = (int)((now - start_time) * vblanks / 60 * RATE);
            CHECK(from == count);
            CHECK(abs(last->place - steady) < RATE / 8);
        }
    }

    vblanks = 60;
    write_sound(COPY("FEMALE10.OGG"), LONG, RATE, 1);
}

static void test_movies(void)
{
    int stopped;

    start("the intro is as long as the movie of the disc", LANGUAGE_GERMAN);
    CINE_Play("\\KAININT.STR;1", 0xFFFF, 2);
    check_intro();

    scenario = "a line after it has its own speed";
    GERMAN_LINE(LINE);

    scenario = "a movie after a line in German has the sound of the disc";
    speak(LINE, 500);
    count = 0;
    CINE_Play("\\CRYLOGO.STR;1", 0xFFFF, 2);
    CHECK(check_disc(CHUNK, DISC_MOVIE) > 3 * RATE);

    scenario = "the line before the movie ends when the movie is chosen";
    speak(LINE, 500);
    stopped = count;
    port_voices_movie("\\CRYLOGO.STR;1");
    sound(200);
    CHECK(first_sound(stopped) == count);

    scenario = "the intro when the voices are English";
    port_voices_use(LANGUAGE_ENGLISH);
    count = 0;
    CINE_Play("\\KAININT.STR;1", 0xFFFF, 2);
    CHECK(check_disc(0, DISC_MOVIE) > 3 * RATE);

    start("the intro without its file", LANGUAGE_GERMAN);
    write_text(COPY("KAININT.OGG"), NULL);
    CINE_Play("\\KAININT.STR;1", 0xFFFF, 2);
    CHECK(check_disc(0, DISC_MOVIE) > 3 * RATE);
}

int main(void)
{
    scenario = "start";
    CHECK(mkdtemp(folder) != NULL);
    setenv("HOME", in_folder("home"), 1);
    setenv("SDL_AUDIODRIVER", "dummy", 1);      /* a CI machine has no sound device */
    make_folders("home");
    write_disc();
    port_cd_set_image(in_folder("disc.bin"));
    port_SpuInit();

    test_no_files();
    test_copy();
    test_damaged();
    test_play();
    test_early_end();
    test_clocks();
    test_movies();

    scenario = "each file is closed but the last";
    CHECK(decoders <= 1);
    shell("rm -r", "");
    puts("PASS voices " VARIANT);

    return 0;
}
