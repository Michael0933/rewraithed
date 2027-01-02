/* Music files of the test's own, with invented notes, and the game's sequencer (AADLIB.c)
 * that plays them. For the tests of the builders that add music to an area's file.
 *
 * The test has an enum with MAY (the first file of May's disc, or -1) and FILES. May's files are the last ones.
 * The test defines what is declared here as its own, and calls new_files. A file's control track is
 * sequence 0 of a file with a place for its start. */
#ifndef REWRAITHED_TEST_MUSIC_FILE_H
#define REWRAITHED_TEST_MUSIC_FILE_H

#include "common.h"
#include "Game/PSX/AADLIB.h"
#include "Game/PSX/AADVOICE.h"
#include "../../common/check.h"
#include "../../common/quiet_chip.h"
#include "uncut_image.h"

#include <string.h>

enum { BEAT = 480, UPDATES = 60 };      /* ticks and updates of the sequencer in a beat of 0.5 s */
enum { FILE_SIZE = 0xB000, SOUND = 64, MAX_FILES = 14, AREA_VOLUME = 90 };

/* the music's variables */
enum { MOOD = 0, PLACE = 3, BEATS = 8, LAST_MOOD = 4, LOOKS = 50, SOLVED = 120, OLD_ROOM, BATTLE_ROOM = 124, GLYPH_ROOM, FORGE_ROOM };

typedef struct { const char *name; int size; unsigned long sum; int programs, tones, waves, sequences, labels; } MusicShape;

/* The labels of a control track. The area's music starts at the first one. It waits at the
 * others: calm, in danger, in combat, and while PLACE is 1. 0: no wait. `count`: the
 * variable that gets one more with each "solved" flag, or 0.
 * entry: in a room with the flag `room` a theme starts there, the sequence `first`, or 0. Once `solved` is 1, it goes to the
 * area's music. second: the part after the solving starts there, the sequence behind `first`, or 0. loop: 1 when the sequence
 * behind `first` is its loop, in slot 2. Then the part after the solving is behind that one, in slot 3.
 * slow: the calm wait counts its beats at this label, and looks at the variables each 8 beats (LOOKS has how often). Or 0: each 4 */
typedef struct { int start, calm, danger, combat, count, place, entry, second, room, solved, first, loop, slow; } MusicPlaces;

/* the test's own */
static MusicShape shape_of(int file);
static MusicPlaces places_of(int file);
static AadSequenceHdr sequence_of(int file, int sequence);      /* its tempo (quarterNoteTime) and numTracks */
static void write_track(int file, int sequence, int number);

static int is_mays(int file) { return (MAY >= 0) && (file >= MAY); }

/* --- a music file --- */

static unsigned char image[MAX_FILES][FILE_SIZE], *track, *track_start;
static long length[MAX_FILES];
static unsigned long labels[64];

static void put(long delta, int count, int a, int b, int c, int d, int e, int f)
{
    const int bytes[] = { a, b, c, d, e, f };
    int i;

    for (i = 14; i > 0; i -= 7)
    {
        *track++ = 0x80 | (delta >> i);
    }

    *track++ = delta & 0x7F;

    for (i = 0; i < count; i++)
    {
        *track++ = bytes[i];
    }
}

static void command(long delta, int number, int count, int a, int b, int c) { put(delta, 3 + count, 0xFF, number, count, a, b, c); }
static void note(long delta, int channel, int key, int velocity) { put(delta, 3, 0x90 | channel, key, velocity, 0, 0, 0); }
static void program(int channel, int number) { put(0, 2, 0xC0 | channel, number, 0, 0, 0, 0); }
static void volume(int channel, int value) { put(0, 3, 0xB0 | channel, 7, value, 0, 0, 0); }
static void loop(int turns) { command(0, 46, 1, turns, 0, 0); }
static void loop_end(long delta) { command(delta, 47, 0, 0, 0, 0); }
static void go(int label) { command(0, 50, 1, label, 0, 0); }
static void set(int variable, int value) { command(0, 51, 2, value, variable, 0); }
static void add_one(int variable) { command(0, 53, 2, 1, variable, 0); }
static void if_equal(int variable, int value, int label) { command(0, 57, 3, variable, value, label); }
static void end(void) { command(1000 * BEAT, 68, 0, 0, 0, 0); }
static void here(int label) { labels[label] = track - track_start; }

/* what an area plays: this key on each second beat */
static void plain_track(int key)
{
    program(2, 9);
    volume(2, 100);
    loop(0);
    note(0, 2, key, 100);
    note(BEAT, 2, key, 0);
    loop_end(BEAT);
    end();
}

static void slot(int number) { command(0, 1, 1, number, 0, 0); }

/* Raziel comes into the theme's room, or goes out of it */
static void if_room_changes(MusicPlaces p)
{
    if (p.entry != 0)
    {
        command(0, 66, 0, 0, 0, 0);         /* the next byte 2 is a variable */
        command(0, 58, 3, p.room, p.room - 3, p.entry);
    }
}

/* as in the disc's files: the entry sets up both parts, and starts the first one */
static void theme_control(MusicPlaces p)
{
    enum { ON = 6, OUT };
    int i;

    here(p.entry);
    command(0, 52, 2, p.room, p.room - 3, 0);

    if (p.room == GLYPH_ROOM)
    {
        command(0, 67, 0, 0, 0, 0);         /* the next byte 3 is a variable */
    }

    if_equal(p.solved, 1, (p.room == GLYPH_ROOM) ? 0 : p.calm);

    for (i = 1; i <= 3; i++)
    {
        slot(i);
        command(0, 9, 0, 0, 0, 0);
    }

    for (i = 0; i <= 1; i++)
    {
        slot(i);
        command(0, 6, 1, p.first, 0, 0);
    }

    command(0, 2, 1, p.first, 0, 0);
    command(0, 8, 0, 0, 0, 0);

    if (p.second != 0)
    {
        slot(2);
        command(0, 6, 1, p.first, 0, 0);
        command(0, 2, 1, p.first + 1, 0, 0);
    }

    command(0, 49, 1, ON, 0, 0);
    here(ON);
    command(4 * BEAT, 49, 1, 0, 0, 0);

    if (p.second != 0)
    {
        if_equal(SOLVED, 1, p.second);
    }

    if_equal(p.room, 0, OUT);
    go(ON);

    if (p.second != 0)
    {
        here(p.second);
        slot(1);
        command(0, 9, 0, 0, 0, 0);
        slot(2);

        if (p.loop)
        {
            command(0, 9, 0, 0, 0, 0);
            slot(3);
            command(0, 6, 1, p.first, 0, 0);
            command(0, 2, 1, p.first + 2, 0, 0);
        }

        command(0, 8, 0, 0, 0, 0);
        set(p.solved, 1);
        set(SOLVED, 0);
        go(ON);
    }

    here(OUT);

    for (i = 1; i <= 3; i++)
    {
        slot(i);
        command(0, 9, 0, 0, 0, 0);
    }

    command(0, 52, 2, p.room, p.room - 3, 0);
    go(p.start);
}

static void area_control(MusicPlaces p)
{
    enum { COUNT_ONE = 1 };
    int i;

    here(p.start);

    for (i = 0; i <= 3; i++)
    {
        command(0, 1, 1, i, 0, 0);
        command(0, 6, 1, 1, 0, 0);

        if (i != 0)
        {
            command(0, 2, 1, i, 0, 0);
            command(0, 14, 1, AREA_VOLUME, 0, 0);
            command(0, 8, 0, 0, 0, 0);
        }
    }

    here(p.calm);

    if (p.slow != 0)
    {
        add_one(LOOKS);
    }

    if (p.count != 0)
    {
        if_equal(SOLVED, 1, COUNT_ONE);
    }

    if (p.place != 0)
    {
        if_equal(PLACE, 1, p.place);
    }

    if_room_changes(p);
    if_equal(MOOD, 3, (p.danger != 0) ? p.danger : 4);
    if_equal(MOOD, 4, p.combat);
    here(4);

    if (p.slow != 0)
    {
        here(p.slow);
        command(BEAT / 10, 53, 2, 1, BEATS + 1, 0);
        command(0, 59, 3, BEATS + 1, 10, p.slow);
        set(BEATS + 1, 0);
        add_one(BEATS);
        command(0, 63, 3, BEATS, 7, p.slow);
    }
    else
    {
        command(4 * BEAT, 49, 1, 0, 0, 0);
    }

    go(p.calm);

    for (i = 3; i <= 4; i++)
    {
        int label = (i == 3) ? p.danger : p.combat;

        if (label != 0)
        {
            here(label);
            command(4 * BEAT, 49, 1, 0, 0, 0);
            if_room_changes(p);
            if_equal(MOOD, i, label);
            go(p.calm);
        }
    }

    if (p.place != 0)
    {
        here(p.place);
        command(4 * BEAT, 49, 1, 0, 0, 0);
        if_equal(PLACE, 1, p.place);
        go(p.calm);
    }

    here(COUNT_ONE);
    add_one(p.count);
    set(SOLVED, 0);
    go(p.calm);

    if (p.entry != 0)
    {
        theme_control(p);
    }

    end();
}

static void put32(unsigned char *p, unsigned long v) { memcpy(p, &v, 4); }

static void make_file(int file)
{
    MusicShape is = shape_of(file);
    int counts[] = { is.programs, is.tones, is.waves, is.sequences, is.labels };
    int header = is_mays(file) ? 128 : 40, i, k;
    unsigned long sum = is.sum;
    unsigned char *d = image[file], *at = d + header, *body;

    memset(d, 0, FILE_SIZE);
    memset(labels, 0, sizeof(labels));
    memcpy(d, "DNSa", 4);
    put32(d + 4, header);

    put32(d + 8, 262);

    for (i = 0; i < 5; i++)
    {
        put32(d + 12 + i * 4, counts[i]);
    }

    /* A program has the tone with its number. The tone's volume is the file, and its center
     * is its number. */
    for (i = 0; i < counts[0]; i++, at += 8)
    {
        *(AadProgramAtr *)at = (AadProgramAtr){ .numTones = 1, .firstTone = i, .volume = 100 + file, .panPosition = 64 };
    }

    for (i = 0; i < counts[1]; i++, at += 16)
    {
        *(AadToneAtr *)at = (AadToneAtr){ .volume = file, .centerNote = i, .maxNote = 127, .waveIndex = i % 10 };
    }

    for (i = 0; i < counts[2]; i++, at += 4)
    {
        put32(at, i * SOUND);
    }

    body = at + (counts[3] + counts[4]) * 4;
    track = body;

    for (i = 0; i < counts[3]; i++, at += 4)
    {
        AadSequenceHdr *s = (AadSequenceHdr *)(((uintptr_t)track + 3) & ~3);
        unsigned long *tracks = (unsigned long *)&s[1];

        *s = sequence_of(file, i);
        s->ppqn = BEAT;
        s->version = 262;
        put32(at, (unsigned char *)s - body);
        track = (unsigned char *)&tracks[s->numTracks];

        for (k = 0; k < s->numTracks; k++)
        {
            track_start = track;
            tracks[k] = track - (unsigned char *)s;

            if ((i == 0) && (places_of(file).start != 0))
            {
                area_control(places_of(file));
            }
            else
            {
                write_track(file, i, k);
            }
        }
    }

    memcpy(at, labels, counts[4] * 4);
    length[file] = is.size;
    CHECK(track - d <= length[file] - 4);

    /* the last word gives the file the sum of the disc's */
    for (i = 0; i < length[file] / 4 - 1; i++)
    {
        sum -= ((unsigned long *)d)[i];
    }

    put32(d + length[file] - 4, sum);
}

/* --- the discs --- */

static struct { unsigned char *data; long size; } served[MAX_FILES];
static int without;     /* a file that the disc does not have, or -1 */
static char report[300];

static int file_of(const char *path)
{
    char expected[64];
    int i;

    for (i = 0; i < FILES; i++)
    {
        snprintf(expected, sizeof(expected), "\\kain2\\music\\%s\\%s.snd", shape_of(i).name, shape_of(i).name);

        if (strcmp(path, expected) == 0)
        {
            return i;
        }
    }

    CHECK(!"another file");
    return -1;
}

static unsigned char *read_file(int may, const char *path, long *size)
{
    int file = file_of(path);

    CHECK(may == is_mays(file));

    if (file == without)
    {
        return NULL;
    }

    *size = length[file];

    return memcpy(malloc(*size), image[file], *size);
}

static unsigned char *read_main(void *ctx, const char *path, long *size) { (void)ctx; return read_file(0, path, size); }
static unsigned char *read_may(void *ctx, const char *path, long *size) { (void)ctx; return read_file(1, path, size); }

static void add_file(void *ctx, const char *path, const unsigned char *data, long size)
{
    int file = file_of(path);

    (void)ctx;
    CHECK((served[file].data == NULL) && (size > 0));
    served[file].data = memcpy(malloc(size), data, size);
    served[file].size = size;
}

static void new_files(void)
{
    int i;

    without = -1;

    for (i = 0; i < FILES; i++)
    {
        make_file(i);
    }
}

static void forget_served(void)
{
    int i;

    for (i = 0; i < FILES; i++)
    {
        free(served[i].data);
        served[i].data = NULL;
    }
}

/* spoils one of the files, by the number of the try: it is missing, has one more word, or has one other bit */
static int spoil_file(int number)
{
    int file = number % FILES;

    srand(number);

    if (number < FILES)
    {
        without = file;
    }
    else if (number < FILES * 2)
    {
        length[file] += 4;
    }
    else
    {
        image[file][rand() % length[file]] ^= 1 << (rand() % 8);
    }

    return file;
}

/* --- the chip and the loader --- */

typedef struct { long update; int program, key, velocity, center, file, bank; unsigned long wave; } Played;     /* file, bank: where the tone and the program come from */
static Played played[4096];
static int playedCount;
static long now;

AadSynthVoice *aadAllocateVoice(int priority) { static int next; (void)priority; return &aadMem->synthVoice[next++ % 24]; }

void aadPlayTone(AadToneAtr *toneAtr, unsigned long waveStartAddr, AadProgramAtr *progAtr, int midiNote, int volume, int masterVolume, int masterPan, int slotVolume, int masterMasterVol, AadSynthVoice *voice, int pitchOffset)
{
    (void)masterVolume, (void)masterPan, (void)slotVolume, (void)masterMasterVol, (void)voice, (void)pitchOffset;
    CHECK(playedCount < COUNT(played));
    played[playedCount++] = (Played){ now, progAtr - aadMem->dynamicProgramAtr[0], midiNote, volume, toneAtr->centerNote, toneAtr->volume, progAtr->volume - 100, waveStartAddr };
}

int EnterCriticalSection(void) { return 0; }

void ExitCriticalSection(void) { }
void SpuGetAllKeysStatus(char *status) { memset(status, 1, 24); }

static void unused(void) { CHECK(!"called"); }

/* --- the game --- */

static void updates(int count)
{
    while (count-- > 0)
    {
        now++;
        aadSlotUpdate();
    }
}

static void beats(int count)
{
    updates(count * UPDATES);
}

/* the area's served file starts, as after a load */
static void start(int file)
{
    static unsigned char memory[0x4000];
    static unsigned char *bank;
    AadInitAttr attributes = { 1, 4, unused, unused, (void *(*)())unused, unused };

    CHECK((aadGetMemorySize(&attributes) <= sizeof(memory)) && (aadInit(&attributes, memory) == 0));
    CHECK(served[file].data != NULL);
    free(bank);
    bank = memcpy(malloc(served[file].size), served[file].data, served[file].size);
    CHECK(aadOpenDynamicSoundBank(bank, 0) == 0);
    aadMem->dynamicBankStatus[0] = 2;
    CHECK(aadAssignDynamicSequence(0, 0, 0) == 0);
    aadStartSlot(0);
    now = playedCount = 0;
}

#endif
