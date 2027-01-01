/* uncut_voice_sound.c: a part of a voice of the disc becomes a sound of a bank. The voice files here are the
 * test's own: a tone in one channel, noise in the others. The test decodes the sound as the sound chip does. */
#include "uncut_voice_sound.h"
#include "../../common/check.h"

#include <libcd.h>
#include <math.h>
#include <string.h>

enum { SECTOR = 2352, CHANNELS = 4, SECTORS = 160, SAMPLES = 18 * 8 * 28, LBA = 5000, VOICE = 0x23, OTHER = 0x22, SFX = 480 };
#define VOICE_RATE  37800
#define LOUD        6000

typedef struct { const char *name; double tone; int coding, video, missing, sectors; } Disc;

static const Disc *disc;

CdlFILE *__wrap_CdSearchFile(CdlFILE *file, char *name)
{
    /* 16 voices in a file */
    CHECK(strcmp(name, "\\VOICE\\VOICE02.XA;1") == 0);

    if (disc->missing)
    {
        return NULL;
    }

    CdIntToPos(LBA, &file->pos);
    file->size = SECTORS * 2048;

    return file;
}

/* sector `lba` of the file: the voices take turns. Each sample has the filter 0, and four bits of a step of 1,024 */
int port_cd_read_raw(int lba, unsigned char *raw)
{
    const int s = lba - LBA, channel = s % CHANNELS, voice = channel + 1;
    int group, unit, i;

    CHECK((s >= 0) && (s < SECTORS));
    memset(raw, 0, SECTOR);

    if (s >= disc->sectors)
    {
        return 0;
    }

    raw[17] = (unsigned char)voice;
    raw[18] = (disc->video && (voice == (VOICE & 0xF))) ? 0x2 : 0x64;
    raw[19] = (unsigned char)disc->coding;

    for (group = 0; group < 18; group++)
    {
        unsigned char *g = raw + 24 + group * 128;

        for (unit = 0; unit < 8; unit++)
        {
            g[4 + unit] = 2;

            for (i = 0; i < 28; i++)
            {
                const long at = (long)(s / CHANNELS) * SAMPLES + (group * 8 + unit) * 28 + i;
                const double value = (voice == (VOICE & 0xF)) ? LOUD * sin(2 * 3.14159265358979 * disc->tone * at / VOICE_RATE) : (at * 7919 % 13 - 6) * 1024;

                g[16 + i * 4 + unit / 2] |= ((int)rint(value / 1024) & 0xF) << ((unit & 1) * 4);
            }
        }
    }

    return 1;
}

/* how loud a tone is in the sound, from sample `from` to `to` */
static double loud(const short *sample, int from, int to, double tone)
{
    double x = 0, y = 0;
    int i;

    for (i = from; i < to; i++)
    {
        x += sample[i] * sin(2 * 3.14159265358979 * tone * i / VOICE_SOUND_RATE);
        y += sample[i] * cos(2 * 3.14159265358979 * tone * i / VOICE_SOUND_RATE);
    }

    return 2 * sqrt(x * x + y * y) / (to - from);
}

/* how much of the sound is not that tone, of 1 */
static double noise(const short *sample, int from, int to, double tone)
{
    const double part = loud(sample, from, to, tone);
    double all = 0;
    int i;

    for (i = from; i < to; i++)
    {
        all += (double)sample[i] * sample[i];
    }

    return sqrt(fabs(all / (to - from) - part * part / 2)) / LOUD;
}

/* the bytes of a sound, as the chip decodes them */
static void decode(const unsigned char *in, int blocks, short *out)
{
    static const int last[] = { 0, 60, 115, 98, 122 }, before[] = { 0, 0, -52, -55, -60 };
    int s1 = 0, s2 = 0, b, i;

    for (b = 0; b < blocks; b++, in += 16)
    {
        CHECK(((in[0] >> 4) < 5) && ((in[0] & 0xF) <= 12) && (in[1] == ((b == blocks - 1) ? 1 : 0)));

        for (i = 0; i < 28; i++)
        {
            const int four = (in[2 + i / 2] >> ((i & 1) * 4)) & 0xF;
            const int value = ((four ^ 8) - 8) * (1 << (12 - (in[0] & 0xF))) + ((s1 * last[in[0] >> 4] + s2 * before[in[0] >> 4] + 32) >> 6);

            s2 = s1;
            s1 = value;
            CHECK((value >= -32768) && (value <= 32767));
            out[b * 28 + i] = (short)value;
        }
    }
}

static Bank seed(void)
{
    static unsigned char snf[0x20], smf[0x20];
    const Bank empty = { snf, smf, sizeof(snf), sizeof(smf) };
    Bank to;

    CHECK(bank_seed(&to, &empty));

    return to;
}

static void drop(Bank *bank)
{
    free(bank->snf);
    free(bank->smf);
}

static void test_tones(void)
{
    static const Disc discs[] =
    {
        { "a tone of the voice", 400, 0x0, .sectors = SECTORS }, { "a higher one", 3000, 0x0, .sectors = SECTORS },
        { "a tone that the sound cannot have goes, or it would come back as another one", 9000, 0x0, .sectors = SECTORS }
    };
    enum { FROM = 4040, LENGTH = 5600, BLOCKS = 1 + LENGTH / 28 };
    static const VoiceCut cut[] = { { SFX, VOICE, FROM, FROM + LENGTH }, { SFX + 1, VOICE, 0, 1000 } };
    static short sound[BLOCKS * 28];
    int i, k;

    for (i = 0; i < COUNT(discs); i++)
    {
        const double tone = discs[i].tone, back = (tone > VOICE_SOUND_RATE / 2) ? VOICE_SOUND_RATE - tone : tone;
        Bank bank = seed();
        const unsigned char *record;

        scenario = discs[i].name;
        disc = &discs[i];
        CHECK(voice_sounds(&bank, cut, COUNT(cut)) && bank_has(&bank, SFX) && bank_has(&bank, SFX + 1));
        record = bank.smf + 0x10;
        CHECK((record[0] | record[1] << 8) == SFX);
        CHECK((record[0x14] | record[0x15] << 8) == BLOCKS * 16);
        decode(record + 0x18, BLOCKS, sound);

        for (k = 0; k < 28; k++)
        {
            CHECK(sound[k] == 0);           /* the chip starts with silence */
        }

        /* no click at the start and at the end */
        CHECK((abs(sound[28]) < 200) && (abs(sound[BLOCKS * 28 - 1]) < 200));

        if (tone == back)
        {
            CHECK((loud(sound, 200, 5000, tone) > 0.95 * LOUD) && (loud(sound, 200, 5000, tone) < 1.05 * LOUD) && (loud(sound, 200, 5000, tone * 1.3) < 0.03 * LOUD));
            CHECK(noise(sound, 200, 5000, tone) < ((tone < 1000) ? 0.0235 : 0.05));     /* most of it is from the steps of the voice */
        }
        else
        {
            CHECK(loud(sound, 200, 5000, back) < 0.05 * LOUD);          /* the steps of the voice leave a little there */
        }

        drop(&bank);
    }
}

static void test_refusals(void)
{
    static const VoiceCut good = { SFX, VOICE, 0, 1000 }, late = { SFX, VOICE, 0, SAMPLES * (SECTORS / CHANNELS) / 3 + 1 }, other = { SFX, OTHER, 0, 1000 };
    static const struct { Disc disc; const VoiceCut *cut; int works; } row[] =
    {
        { { "a voice", 400, 0x0, .sectors = SECTORS }, &good, 1 }, { { "its neighbour in the file", 400, 0x0, .sectors = SECTORS }, &other, 1 },
        { { "a disc without the file", 400, 0x0, .missing = 1, .sectors = SECTORS }, &good, 0 }, { { "a voice in stereo", 400, 0x1, .sectors = SECTORS }, &good, 0 },
        { { "a voice at half the rate", 400, 0x4, .sectors = SECTORS }, &good, 0 }, { { "a channel with no sound", 400, 0x0, .video = 1, .sectors = SECTORS }, &good, 0 },
        { { "a cut after the end of the voice", 400, 0x0, .sectors = SECTORS }, &late, 0 }, { { "an image that ends too early", 400, 0x0, .sectors = 2 }, &good, 0 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        Bank bank = seed();

        scenario = row[i].disc.name;
        disc = &row[i].disc;
        CHECK(voice_sounds(&bank, row[i].cut, 1) == row[i].works);
        drop(&bank);
    }
}

int main(void)
{
    test_tones();
    test_refusals();

    return 0;
}
