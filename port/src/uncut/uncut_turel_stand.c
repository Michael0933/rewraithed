/*
 * -uncut: Turel stands upright and breathes while he talks to Raziel.
 *
 * He has no such clip: the scene left him on the last key of his walk for half a minute. The
 * other bosses have one, and their scenes play it in a loop (Dumah's: 6 keys in 2.3 seconds).
 *
 * In the middle of his upright walk (clip 13) both of his feet are on the floor and only his
 * body moves on. The new clip goes through those keys and back, in the time of Dumah's. Its
 * poses are the walk's own. It has the walk's channels with one plain value for each key.
 *
 * The walk moves the whole object ahead, and the game rounds each such move down. In half a
 * minute, a clip that goes on and back would push him 800 units to a side. So here his hips
 * move, which carry the rest of him, and the object stays in its place.
 *
 * Called from uncut_turel_scene.c.
 */
#include <stddef.h>
#include <string.h>

#include "common.h"
#include "Game/G2/ANMDECMP.h"
#include "Game/MONSTER/MONSTER.h"

#include "uncut_script.h"       /* COUNT */
#include "uncut_spirit_cast.h"  /* list_keylist, and the fields of an object */
#include "uncut_turel_stand.h"

/* ANMDECMP.c. Its header lacks these */
void _G2Anim_InitializeChannel_AdaptiveDelta(G2AnimDecompressChannelInfo *dcInfo, G2AnimChanStatus *status);
void _G2Anim_InitializeChannel_Linear(G2AnimDecompressChannelInfo *dcInfo, G2AnimChanStatus *status);
void _G2Anim_DecompressChannel_Linear(G2AnimDecompressChannelInfo *dcInfo, G2AnimChanStatus *status);

/* Segment fields */
#define SEGMENT_SIZE    SIZE(Segment)
#define S_PLACE         FIELD(Segment, px)              /* x, y and z from its parent */

/* G2AnimKeylist fields, and the kind of a channel, which its first word has */
#define K_SECTIONS      FIELD(G2AnimKeylist, sectionCount)
#define K_TAIL          FIELD(G2AnimKeylist, s0TailTime)
#define K_KEY_TIME      FIELD(G2AnimKeylist, timePerKey)
#define K_FLAGS         (KEYLIST_DATA + 4)              /* the channel flags, after a list of one section */
#define KIND            0xE000
#define KIND_VALUE      0x2000
#define KIND_DELTA      0x4000
#define KIND_LINE       0x6000

#define WALK            13
#define KEY_TIME        860     /* 3000 is a second */
#define TAIL_TIME       100     /* from the last key to the first one, which is the same */
#define BLEND           12      /* frames, from the walk and to the next row */

/* slow at the two ends, as a breath */
static const int keys[] = { 26, 27, 31, 35, 36, 35, 31, 27, 26 };

/* a channel of a clip in a level or an object file */
typedef struct
{
    G2AnimKeylist *keylist;
    unsigned short *data;
} Channel;

/* the channel after this one, or NULL for a kind that the walk does not have */
static unsigned short *next_channel(const Channel *channel)
{
    G2AnimDecompressChannelInfo info = { channel->keylist, channel->data, -1, 0 };
    G2AnimChanStatus status;

    switch (channel->data[0] & KIND)
    {
    case KIND_VALUE:
        return channel->data + 2;
    case KIND_DELTA:
        _G2Anim_InitializeChannel_AdaptiveDelta(&info, &status);
        return info.chanData;
    case KIND_LINE:
        _G2Anim_InitializeChannel_Linear(&info, &status);
        return info.chanData;
    default:
        return NULL;
    }
}

static int channel_value(const Channel *channel, int key)
{
    G2AnimDecompressChannelInfo info = { channel->keylist, channel->data, -1, key };
    G2AnimChanStatus status;

    switch (channel->data[0] & KIND)
    {
    case KIND_VALUE:
        return (short)channel->data[1];
    case KIND_DELTA:
        _G2Anim_InitializeChannel_AdaptiveDelta(&info, &status);
        info.chanData = channel->data;
        _G2Anim_DecompressChannel_AdaptiveDelta(&info, &status);
        break;
    default:
        _G2Anim_DecompressChannel_Linear(&info, &status);
        break;
    }

    return status.keyData;
}

/* What the root moves from the walk's key `from` to `to`. A key has the way to the next one. */
static int root_way(const Channel *channel, int from, int to)
{
    int way = 0;

    for (; from < to; from++)
    {
        way += channel_value(channel, from);
    }

    return way;
}

/* the bit of the walk's flags for a channel: rotations of all segments, scales, then places */
static int has_channel(Drm *d, long flags, int bit)
{
    return (d->body[flags + (bit >> 3)] >> (bit & 7)) & 1;
}

/* The new clip's values of a channel, one for each key: those of the walk's, or with `isWay` the
 * way of that channel from `start`. 1, or 0 for a value that the first key cannot have: there it
 * would be another kind of channel. */
static int put_keys(Drm *d, long to, const Channel *channel, int isWay, int start)
{
    int k, value;

    for (k = 0; (k < COUNT(keys)) && (channel->data != NULL); k++, to += 2)
    {
        value = isWay ? start + root_way(channel, keys[0], keys[k]) : channel_value(channel, keys[k]);

        if ((value < -0x2000) || (value >= 0x2000))
        {
            return 0;
        }

        p16(d, to, value);
    }

    return k == COUNT(keys);
}

/* the clip at the end of the object: its place, or 0 for a walk that is not as expected */
static long add_clip(Drm *d)
{
    enum { ROTATION, SCALE, PLACE, KINDS };
    enum { ROOT, HIPS };        /* the first two segments */
    enum { AHEAD = 1 };         /* the axis of his way */
    const long walk = ptr(d, ptr(d, ANIM_LIST) + WALK * 4), channels = ptr(d, walk + KEYLIST_DATA), flags = walk + K_FLAGS, model = ptr(d, ptr(d, MODEL_LIST));
    const long segments = g32(d, model + NUM_SEGMENTS), flagBits = (channels - flags) * 8;
    Channel way = { NULL, NULL };
    long clip, at = channels, to;
    int seg, kind, axis, first, bits, k, hips, count = 0;

    if (d->bad || (d->body[walk + K_SECTIONS] != 1) || (g16(d, walk + KEYLIST_KEYS) <= keys[COUNT(keys) / 2]) || (channels <= flags) || (channels > d->size) || (segments <= HIPS) || (segments > flagBits / 3))
    {
        return 0;
    }

    bits = (segments * 3 + 7) & ~7;

    if (8 + bits * (has_channel(d, flags, ROTATION) + has_channel(d, flags, SCALE) + has_channel(d, flags, PLACE)) > flagBits)
    {
        return 0;
    }

    for (k = 8; k < flagBits; k++)
    {
        count += has_channel(d, flags, k);
    }

    clip = append(d, channels - walk);
    to = append(d, count * COUNT(keys) * 2);

    if (d->bad)
    {
        return 0;
    }

    hips = g16(d, ptr(d, model + SEGMENT_LIST) + HIPS * SEGMENT_SIZE + S_PLACE + AHEAD * 2);
    memcpy(d->body + clip, d->body + walk, (size_t)(channels - walk));
    d->body[clip + K_TAIL] = TAIL_TIME;
    p16(d, clip + KEYLIST_KEYS, COUNT(keys));
    p16(d, clip + K_KEY_TIME, KEY_TIME);
    p32(d, clip + KEYLIST_FX, 0);
    p32(d, clip + KEYLIST_DATA, to);
    add_reloc(d, clip + KEYLIST_DATA);

    for (seg = 0; seg < segments; seg++)
    {
        for (kind = ROTATION, first = 8; kind < KINDS; kind++)
        {
            for (axis = 0; (axis < 3) && has_channel(d, flags, kind); axis++)
            {
                const int bit = first + seg * 3 + axis, isWalks = has_channel(d, flags, bit), isHips = (seg == HIPS) && (kind == PLACE) && (axis == AHEAD);
                const Channel channel = { (G2AnimKeylist *)(d->body + walk), (unsigned short *)(d->body + at) };

                if (isWalks)
                {
                    unsigned char *next = (unsigned char *)next_channel(&channel);

                    if (isHips || (next == NULL) || (next > d->body + clip))
                    {
                        return 0;
                    }

                    at = next - d->body;
                }

                if (isWalks && (seg == ROOT) && (kind == PLACE))
                {
                    way = (axis == AHEAD) ? channel : way;
                    d->body[clip + K_FLAGS + (bit >> 3)] &= ~(1 << (bit & 7));
                }
                else if (isWalks || isHips)
                {
                    if (!put_keys(d, to, isHips ? &way : &channel, isHips, hips))
                    {
                        return 0;
                    }

                    d->body[clip + K_FLAGS + (bit >> 3)] |= 1 << (bit & 7);
                    to += COUNT(keys) * 2;
                }
            }

            first += has_channel(d, flags, kind) ? bits : 0;
        }
    }

    return d->bad ? 0 : clip;
}

int uncut_turel_stand(Drm *d)
{
    const long data = ptr(d, O_DATA), rows = ptr(d, data + offsetof(MonsterAttributes, animList)), row = rows + UNCUT_TUREL_STAND * (long)sizeof(MonsterAnim);
    long clip;

    if (d->bad || (rows == 0) || (row + (long)sizeof(MonsterAnim) > d->size) || (g16(d, NUM_ANIMS) <= WALK) || (d->body[data + offsetof(MonsterAttributes, numAnims)] <= UNCUT_TUREL_STAND) || ((clip = add_clip(d)) == 0))
    {
        return 0;
    }

    /* the row was his fight's walk at 3/4 of its speed, which nothing plays */
    p16(d, row + offsetof(MonsterAnim, playSpeed), 4096);
    d->body[row + offsetof(MonsterAnim, interpFrames)] = BLEND;
    d->body[row + offsetof(MonsterAnim, startFrame)] = 0;
    d->body[row + offsetof(MonsterAnim, interpOut)] = BLEND;
    clip = list_keylist(d, clip);       /* it can move the body */
    d->body[row + offsetof(MonsterAnim, index)] = (unsigned char)clip;

    return !d->bad;
}
