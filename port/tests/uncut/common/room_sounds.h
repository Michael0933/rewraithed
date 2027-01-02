/* What the test's rooms have for scripts: sound markers with their banks, and the signal of a load. Include
 * it after way_rooms.h, which has the rooms. */
#ifndef REWRAITHED_TEST_ROOM_SOUNDS_H
#define REWRAITHED_TEST_ROOM_SOUNDS_H

enum { WAVE = 8 };

static Bank sounds[FILES];

static void free_sounds(void)
{
    int i;

    for (i = 0; i < FILES; i++)
    {
        free(sounds[i].snf);
        free(sounds[i].smf);
    }

    memset(sounds, 0, sizeof(sounds));
}

/* the room's sound markers from `id` on. Each has `count` sounds of the sfx `sfx`, which is in its bank */
static void give_sounds(int file, const long *id, int ids, int sfx, int count)
{
    Drm *d = &level[file];
    Bank *b = &sounds[file];
    long markers = append(d, ids * SFXMKR_SIZE), data;
    unsigned char *wave;
    int i, k;

    for (i = 0; i < ids; i++)
    {
        data = append(d, 4 + count * 16);
        d->body[data] = 0xBE;
        d->body[data + 1] = 0xEF;
        d->body[data + 2] = (unsigned char)count;

        for (k = 0; k < count; k++)
        {
            d->body[data + 4 + k * 16] = d->body[data + 5 + k * 16] = 1;
            p16(d, data + 4 + k * 16 + 14, sfx);
        }

        point_at(d, markers + i * SFXMKR_SIZE, data);
        p32(d, markers + i * SFXMKR_SIZE + 4, id[i]);
    }

    p32(d, L_SOUNDS, ids);
    point_at(d, L_SOUND_LIST, markers);
    b->snfSize = 0x14 + 2 * 2;
    b->snf = (unsigned char *)calloc(1, (size_t)b->snfSize);
    b->snf[0x0A] = 1;
    *(short *)(b->snf + 0x14) = (short)sfx;
    b->smfSize = 0x10 + 0x18 + WAVE;
    b->smf = (unsigned char *)calloc(1, (size_t)b->smfSize);
    b->smf[0x08] = 1;
    wave = b->smf + 0x10;
    *(short *)wave = (short)sfx;
    *(short *)(wave + 2) = (short)(sfx - 30);      /* a wave has a number of its own */
    wave[0x14] = WAVE;
}

/* the signals that the game sets when the room is loaded: a script knows the first one as -4 */
static void give_loaded_signal(int file)
{
    point_at(&level[file], L_LOADED_SIGNAL, append(&level[file], 12));
}

#endif
