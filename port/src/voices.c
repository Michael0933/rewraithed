/*
 * Voices in another language. A line, or the intro movie, plays from a file of the player's
 * Soul Reaver 1 & 2 Remastered (voice_files.c) in place of the disc's sound. English, a
 * language without files, and a file that is missing or does not open play from the disc.
 *
 *  - port_voices_line chooses the sound of a line, and returns how long it plays. So the game's queue, the
 *    scenes and the subtitles wait for the line that is heard. Called from voiceCmdPlay (VOICEXA.c, fixup).
 *  - port_voices_movie chooses the sound of a movie of the disc. Called from CINE_Play (main_hooks.c).
 *  - port_voices_start, port_voices_found and port_voices_use are for the player's choice. Called from
 *    pc_main.c, and from the page "sound" of the options (game_options.c).
 *
 * The CD input plays the file (port_xa_source in spu.c), so the volume, a pause and a skip are the game's.
 */
#include "common.h"

#include "port/cd_drive.h"
#include "port/spu_hooks.h"
#include "Game/VOICEXA.h"
#include "settings.h"
#include "uncut_content.h"
#include "voice_files.h"
#include "voices.h"

#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    RATE = 44100,
    SECTOR_FRAMES = RATE / 150,     /* the drive has 150 sectors in a second */
    LONGEST = 300 * RATE,           /* no voice is near it: the length in the file is damaged */
    BLOCK = 1024,
    FAR = 10,                       /* sectors. Less comes from the steps of the drive's place, and from the output's blocks */
    WAIT = 2 * FAR
};

extern XAVoiceTracker voiceTracker;

static int language;        /* the player's choice, when it has files */
static int spoken;          /* of the line that plays */
static int found;

/* --- the file that plays. The audio thread reads it --- */

static struct
{
    unsigned char *data;
    stb_vorbis *file;
    int start;                  /* the drive's place at its first frame */
    double ratio;               /* its length for the length that the disc has */
    double speed;               /* its frames for each one that is heard: about the ratio */
    double place;
    int over;                   /* no place to go on from */
    short block[BLOCK + 1][2];  /* `count` frames, from the frame `first` on */
    int first, count;
} dub;

/* A frame, or NULL after the end. The one before it stays in the block.
 *
 * The clock of the sound card and that of the drive differ a little, which adds up in a long sound. So the
 * sound gets a bit faster or slower, too little to hear, when it is far from the drive. It waits for a
 * drive that stands still. */
static const short *frame(int number)
{
    while (number >= dub.first + dub.count)
    {
        double ahead = dub.place / dub.ratio / SECTOR_FRAMES - (port_cd_position() - dub.start);
        int kept = (dub.count > 0), more;

        if (ahead > WAIT)
        {
            return NULL;
        }

        dub.speed = dub.ratio * ((ahead > FAR) ? 0.998 : (ahead < -FAR) ? 1.002 : 1);

        if (kept)
        {
            memcpy(dub.block[0], dub.block[dub.count - 1], sizeof(dub.block[0]));
            dub.first += dub.count - 1;
        }

        more = stb_vorbis_get_samples_short_interleaved(dub.file, 2, dub.block[kept], BLOCK * 2);
        dub.count = kept + more;

        if (more == 0)
        {
            return NULL;
        }
    }

    return dub.block[number - dub.first];
}

static int next_frame(short *l, short *r)
{
    int number = (int)dub.place;
    double part = dub.place - number;
    const short *at = dub.over ? NULL : frame(number);

    if (at == NULL)
    {
        return 0;
    }

    *l = at[0];
    *r = at[1];
    dub.place += dub.speed;

    if ((part > 0) && ((at = frame(number + 1)) != NULL))
    {
        *l += (short)((at[0] - *l) * part);
        *r += (short)((at[1] - *r) * part);
    }

    return 1;
}

static void go_to_frame(int number)
{
    dub.place = number * dub.ratio;
    dub.first = (int)dub.place;
    dub.count = 0;
    dub.over = (number < 0) || !stb_vorbis_seek(dub.file, dub.first);
}

/* --- which sound plays --- */

static void play_disc(void)
{
    port_xa_source(NULL, NULL, 0);     /* before the file goes away */
    stb_vorbis_close(dub.file);
    free(dub.data);
    dub.file = NULL;
    dub.data = NULL;
    spoken = LANGUAGE_ENGLISH;
}

/* `sectors` is the length of the sound on the disc. The file plays in that time, or with 0 in its own.
 * It returns the file's frames, or 0 when the disc plays. */
static int play_file(int voice, int start, int sectors)
{
    unsigned int frames = 0;
    long size = 0;
    int error;

    play_disc();

    if (language == LANGUAGE_ENGLISH)
    {
        return 0;
    }

    dub.data = voice_file_sound(voice, language, &size);
    dub.file = (dub.data != NULL) ? stb_vorbis_open_memory(dub.data, (int)size, &error, NULL) : NULL;

    if ((dub.file != NULL) && (stb_vorbis_get_info(dub.file).sample_rate == RATE))
    {
        frames = stb_vorbis_stream_length_in_samples(dub.file);
    }

    if ((frames == 0) || (frames > LONGEST))
    {
        printf("[rewraithed] voice %d is English: its %s file is missing, or does not open\n", voice, port_language_names[language]);
        return 0;
    }

    dub.start = start;
    dub.ratio = (sectors > 0) ? (double)frames / (sectors * SECTOR_FRAMES) : 1;
    spoken = language;
    port_xa_source(next_frame, go_to_frame, start);

    return (int)frames;
}

int port_voices_line(int voice, int sectors)
{
    int frames = play_file(voice, voiceTracker.xaFileInfo[voice >> 4].startPos, 0);

    return port_uncut_voice_end(voice, spoken, (frames > 0) ? (frames + SECTOR_FRAMES - 1) / SECTOR_FRAMES : sectors);
}

void port_voices_movie(char *name)
{
    CdlFILE movie;

    if ((strcmp(name, "\\KAININT.STR;1") == 0) && (CdSearchFile(&movie, name) != NULL))
    {
        play_file(VOICE_INTRO, CdPosToInt(&movie.pos), movie.size / 2048);     /* two of them are 0.1 % too slow for the pictures */
    }
    else
    {
        play_disc();
    }
}

int port_voices_spoken(void)
{
    return spoken;
}

/* --- the choice --- */

int port_voices_found(void)
{
    return found;
}

int port_voices(void)
{
    return language;
}

int port_voices_use(int wanted)
{
    if ((wanted != LANGUAGE_ENGLISH) && !voice_files_get(wanted))
    {
        return 0;
    }

    language = wanted;

    return 1;
}

void port_voices_start(void)
{
    int i;

    found = 0;

    for (i = LANGUAGE_ENGLISH + 1; i < LANGUAGE_COUNT; i++)
    {
        found = found || voice_files_found(i);
    }

    if (!port_voices_use(port_settings.voices))
    {
        printf("[rewraithed] the voices are English: %s needs the files of Soul Reaver 1 & 2 Remastered\n", port_language_names[port_settings.voices]);
    }
}
