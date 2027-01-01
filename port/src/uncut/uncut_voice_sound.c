/*
 * -uncut: a part of a voice of the player's disc becomes a sound of a bank. A voice of the disc plays from the drive,
 * one at a time, and the music goes down for it. As a sound, a cry in a fight plays at a place, over the music, and
 * without a wait for the drive.
 *
 * The voice (VOICE*.XA) is decoded, cut, made three times slower in its rate, and coded for the sound chip. Both
 * formats guess a sample from the last two. spu.c has the same decoder for playback, but its tables are `static`, and
 * a feature does not attach to that file.
 *
 * Called from uncut_priestess_object.c at start-up.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

#include "port/cd_drive.h"
#include "uncut_voice_sound.h"

#define PI              3.14159265358979323846

/* --- a voice --- */

/* a sector of a .XA file: 18 groups, with eight units of 28 samples each */
enum
{
    SECTOR = 2352, SECTOR_DATA = 2048, CHANNEL = 17, SUBMODE = 18, CODING = 19, FIRST_GROUP = 24,
    GROUPS = 18, GROUP = 128, UNITS = 8, UNIT_HEADERS = 4, UNIT_DATA = 16, BLOCK = 28
};

#define IS_AUDIO        0x4         /* of the submode */
#define NOT_AS_VOICES   0x5         /* of the coding: stereo, or half the rate */
#define RATIO           3           /* the voice has so many samples for one of the sound */
#define HALF_FILTER     48          /* samples of the voice to each side */
#define PASSES          0.92        /* of the sound's highest tone */

/* the filters: the last sample, and the one before it, in parts of 64 */
#define FILTERS         5
#define VOICE_FILTERS   4
static const int last[FILTERS] = { 0, 60, 115, 98, 122 }, before[FILTERS] = { 0, 0, -52, -55, -60 };

typedef struct
{
    short *sample;
    long samples;
    int number;             /* voice + 1, or 0 */
} Voice;

static int guess(int filter, int s1, int s2)
{
    return (s1 * last[filter] + s2 * before[filter] + 32) >> 6;
}

static int clip(long value)
{
    return (value < -32768) ? -32768 : (value > 32767) ? 32767 : (int)value;
}

/* 1, or 0 for a disc without it. The caller frees v->sample. */
static int read_voice(Voice *v, int number)
{
    unsigned char raw[SECTOR];
    char name[32];
    CdlFILE file;
    int s1 = 0, s2 = 0, lba, sectors, s, group, unit, i;

    snprintf(name, sizeof(name), "\\VOICE\\VOICE%02d.XA;1", number >> 4);

    if (CdSearchFile(&file, name) == NULL)
    {
        return 0;
    }

    lba = CdPosToInt(&file.pos);
    sectors = (int)(file.size / SECTOR_DATA);
    free(v->sample);
    v->sample = (short *)malloc((size_t)sectors * GROUPS * UNITS * BLOCK * sizeof(short));
    v->samples = 0;
    v->number = number + 1;

    for (s = 0; (v->sample != NULL) && (s < sectors) && port_cd_read_raw(lba + s, raw); s++)
    {
        if ((raw[CHANNEL] != (number & 0xF)) || !(raw[SUBMODE] & IS_AUDIO))
        {
            continue;
        }

        if (raw[CODING] & NOT_AS_VOICES)
        {
            return 0;
        }

        for (group = 0; group < GROUPS; group++)
        {
            const unsigned char *g = raw + FIRST_GROUP + group * GROUP;

            for (unit = 0; unit < UNITS; unit++)
            {
                const int header = g[UNIT_HEADERS + unit], filter = (header >> 4) % VOICE_FILTERS;
                const int shift = ((header & 0xF) <= 12) ? 12 - (header & 0xF) : 3;

                for (i = 0; i < BLOCK; i++)
                {
                    const int two = g[UNIT_DATA + i * 4 + unit / 2], four = (unit & 1) ? two >> 4 : two & 0xF;
                    const int value = clip(((four ^ 8) - 8) * (1 << shift) + guess(filter, s1, s2));

                    s2 = s1;
                    s1 = value;
                    v->sample[v->samples++] = (short)value;
                }
            }
        }
    }

    return v->samples > 0;
}

/* --- the sound --- */

#define FADES_IN        40          /* samples */
#define FADES_OUT       500

/* sample `at` of the sound, without the tones that its rate cannot have */
static double slower(const Voice *v, const double *weight, long at)
{
    double sum = 0;
    long i;

    for (i = -HALF_FILTER; i <= HALF_FILTER; i++)
    {
        const long k = at * RATIO + i;

        sum += ((k >= 0) && (k < v->samples)) ? v->sample[k] * weight[HALF_FILTER + i] : 0;
    }

    return sum;
}

static void make_filter(double *weight)
{
    double sum = 0;
    int i;

    for (i = 0; i <= 2 * HALF_FILTER; i++)
    {
        const double x = PI * PASSES * (i - HALF_FILTER) / RATIO, turn = PI * i / HALF_FILTER;

        weight[i] = ((i == HALF_FILTER) ? 1 : sin(x) / x) * (0.42 - 0.5 * cos(turn) + 0.08 * cos(2 * turn));
        sum += weight[i];
    }

    for (i = 0; i <= 2 * HALF_FILTER; i++)
    {
        weight[i] /= sum;
    }
}

/* 28 samples as the sound chip has them (16 bytes), with the filter and the shift that come nearest. `s` has the last
 * two samples, as the chip will decode them. */
static void code_block(unsigned char *out, const int *sample, int *s, int ends)
{
    double least = HUGE_VAL;
    int best[2] = { s[0], s[1] };
    int filter, shift, i;

    for (filter = 0; filter < FILTERS; filter++)
    {
        for (shift = 0; shift <= 12; shift++)
        {
            int s1 = s[0], s2 = s[1], four[BLOCK];
            double error = 0;

            for (i = 0; (i < BLOCK) && (error < least); i++)
            {
                const int from = guess(filter, s1, s2), step = 1 << (12 - shift), n = (int)rint((double)(sample[i] - from) / step);
                int value;

                four[i] = (n < -8) ? -8 : (n > 7) ? 7 : n;
                value = clip(four[i] * step + from);
                error += (double)(value - sample[i]) * (value - sample[i]);
                s2 = s1;
                s1 = value;
            }

            if (error < least)
            {
                least = error;
                best[0] = s1;
                best[1] = s2;
                out[0] = (unsigned char)(filter << 4 | shift);

                for (i = 0; i < BLOCK; i += 2)
                {
                    out[2 + i / 2] = (unsigned char)((four[i] & 0xF) | (four[i + 1] & 0xF) << 4);
                }
            }
        }
    }

    out[1] = (unsigned char)ends;       /* the chip stops here */
    s[0] = best[0];
    s[1] = best[1];
}

#define CODED           16          /* bytes of a block */

/* A sound starts with a silent block. How many it has: */
static long blocks_of(const VoiceCut *cut)
{
    return 1 + (cut->to - cut->from + BLOCK - 1) / BLOCK;
}

static void code_sound(unsigned char *out, const Voice *v, const VoiceCut *cut)
{
    const long samples = cut->to - cut->from, blocks = blocks_of(cut);
    double weight[2 * HALF_FILTER + 1];
    int s[2] = { 0, 0 }, sample[BLOCK];
    long block, k;
    int i;

    make_filter(weight);

    for (block = 0; block < blocks; block++)
    {
        for (i = 0; i < BLOCK; i++)
        {
            k = (block - 1) * BLOCK + i;
            sample[i] = 0;

            if ((k >= 0) && (k < samples))
            {
                double value = slower(v, weight, cut->from + k);

                value *= (samples - 1 - k < FADES_OUT) ? (double)(samples - 1 - k) / (FADES_OUT - 1) : 1;
                value *= (k < FADES_IN) ? (double)k / (FADES_IN - 1) : 1;
                sample[i] = clip(lrint(value));
            }
        }

        code_block(out + block * CODED, sample, s, block == blocks - 1);
    }
}

/* The tone of a sound that plays one time and at once, at VOICE_SOUND_RATE with pitch 0. The chip's own rate is
 * 44,100, so the note 60 is 21.69 half tones under the center. */
static const AadToneAtr tone =
{
    .priority = 100, .parentProgram = 0xFF, .volume = 127, .panPosition = 64,
    .centerNote = 82, .centerFine = 40, .minNote = 60, .maxNote = 60, .mode = 1, .pitchBendMax = 12, .adsr1 = 0x870F, .adsr2 = 0x5FC7
};

/* a bank with this sound alone, for bank_add */
static int add_cut(Bank *to, const Voice *v, const VoiceCut *cut)
{
    enum { HEADER = 16 };       /* of a .smf. Its count of sounds is at 8 */
    const long wave = blocks_of(cut) * CODED;
    AadDynSfxAttr record = { (unsigned short)cut->sfx, (unsigned short)cut->sfx, tone, (unsigned long)wave };
    Bank one = { NULL, NULL, 0, HEADER + (long)sizeof(record) + wave };
    int ok;

    if ((cut->to * RATIO > v->samples) || ((one.smf = (unsigned char *)calloc(1, (size_t)one.smfSize)) == NULL))
    {
        return 0;
    }

    one.smf[8] = 1;
    memcpy(one.smf + HEADER, &record, sizeof(record));
    code_sound(one.smf + HEADER + sizeof(record), v, cut);
    ok = bank_add(to, &one, cut->sfx);
    free(one.smf);

    return ok;
}

int voice_sounds(Bank *to, const VoiceCut *cut, int cuts)
{
    Voice v = { NULL, 0, 0 };
    int ok = 1, i;

    for (i = 0; ok && (i < cuts); i++)
    {
        ok = ((v.number == cut[i].voice + 1) || read_voice(&v, cut[i].voice)) && add_cut(to, &v, &cut[i]);
    }

    free(v.sample);

    return ok;
}
