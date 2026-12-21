/*
 * -uncut: Raziel's Spirit Glyph cast (uncut_spirit.c). It goes in the main
 * disc's raziel.drm as one more keylist. mod_files.c serves the file as a
 * mods file.
 *
 * April's StateHandlerGlyphs casts the Spirit Glyph with keylist 117. Its
 * ring trigger is at 5800 of 8668 units. July and Retail removed it, but it
 * fits their Raziel. April's keylist 119 equals their keylist 113 (the Stone
 * Glyph's cast). Their particle object has its effects.
 *
 * The copy goes at the end of the .drm body, so nothing else moves. It holds
 * the keylist, its fx list, then a new animList with one more entry.
 * MEMPACK_RelocateObjectType relocates the copy with the object. The fx
 * list adds the Sunlight Glyph's chimes, rumble and ring sound (keylists 111
 * and 206). It also adds the Sound and Stone Glyphs' flash. Each event comes
 * at the same time before the ring trigger as in the Sunlight Glyph's cast.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_spirit_cast.h"

#define APRIL_CAST      117
#define SOUND_CAST      179     /* the disc's cast with the same sections */
#define MAX_RELOCS      65536
#define MAX_EVENTS      128
#define TABLE_WORDS(n)  ((((n) + 512) / 512) * 512)

#define OBJECT_SIZE     0x4C
#define NUM_MODELS      0x08
#define NUM_ANIMS       0x0A
#define MODEL_LIST      0x0C
#define ANIM_LIST       0x10
#define NUM_SEGMENTS    0x18
#define KEYLIST_FX      0x10
#define KEYLIST_DATA    0x14
#define RING_TRIGGER    8

typedef struct
{
    long count;
    const unsigned char *reloc;
    const unsigned char *body;
    long bodySize;
} DrmFile;

typedef struct
{
    long start;
    long end;
    int sections;
    long data[16];
    long fx;
} CastKeylist;

/* an fx list entry (G2AnimFxHeader, then its data) */
typedef struct
{
    unsigned int keyframe;
    int size;
    unsigned char bytes[60];
} FxEvent;

/* the Sunlight Glyph's cast feedback, in units before its ring trigger:
 * sounds (AnimSoundData), effects (ObjectEffect) and alarms (AlarmData) */
enum
{
    SOUND = 0,
    EFFECT = 1,
    ALARM = 2,
};

static const struct
{
    int before;
    int section;
    int type;
    int data[4];
} feedback[] = {
    {3400, 1, SOUND, {48, 100, 600, 3500}},
    {3250, 0, EFFECT, {19, 1, 5, 0}},       /* GAMEPAD_Shock0(1, 5 * 4096) */
    {3100, 1, SOUND, {48, 90, 480, 3500}},
    {2650, 1, SOUND, {48, 100, 480, 3500}},
    {2500, 0, EFFECT, {20, 80, 35, 0}},     /* GAMEPAD_Shock1(80, 35 * 4096) */
    {2200, 1, SOUND, {48, 90, 680, 3500}},
    {1750, 1, SOUND, {48, 80, 480, 3500}},
    {1450, 0, EFFECT, {19, 1, 5, 0}},
    {1300, 1, SOUND, {48, 70, 680, 3500}},
    {850, 1, SOUND, {48, 60, 480, 3500}},
    {0, 0, EFFECT, {16, 0, 0, 0}},          /* flash 0 */
    {0, 0, ALARM, {11, 1}},                 /* the Sunlight Glyph's ring sound */
};

#define FEEDBACK ((int)(sizeof(feedback) / sizeof(feedback[0])))

static unsigned long get32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static void put32(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

static int parse_drm(DrmFile *drm, unsigned char *file, long size)
{
    long table;
    long i;

    memset(drm, 0, sizeof(*drm));

    if (file == NULL || size < 4 || (drm->count = (long)get32(file)) > MAX_RELOCS)
    {
        return 0;
    }

    table = TABLE_WORDS(drm->count) * 4;

    if (table + OBJECT_SIZE > size)
    {
        return 0;
    }

    drm->reloc = file + 4;
    drm->body = file + table;
    drm->bodySize = size - table;

    for (i = 0; i < drm->count; i++)
    {
        unsigned long at = get32(drm->reloc + 4 * i);

        if ((at & 3) || (long)at > drm->bodySize - 4 || (long)get32(drm->body + at) > drm->bodySize)
        {
            return 0;
        }
    }

    return 1;
}

/* the pointer at `at`, or -1 if the relocation table does not list `at` */
static long pointer(const DrmFile *drm, long at)
{
    long i;

    for (i = 0; at >= 0 && at <= drm->bodySize - 4 && i < drm->count; i++)
    {
        if ((long)get32(drm->reloc + 4 * i) == at)
        {
            return (long)get32(drm->body + at);
        }
    }

    return -1;
}

static int num_anims(const DrmFile *drm)
{
    return (short)(drm->body[NUM_ANIMS] | (drm->body[NUM_ANIMS + 1] << 8));
}

static long segments(const DrmFile *drm)
{
    long models = pointer(drm, MODEL_LIST);
    long model = (models >= 0 && drm->body[NUM_MODELS] != 0) ? pointer(drm, models) : -1;

    return (model >= 0 && model + NUM_SEGMENTS + 4 <= drm->bodySize) ? (long)get32(drm->body + model + NUM_SEGMENTS) : -1;
}

/* Keylist `id` and its extent: 1. 0 if a section is outside the keylist or a
 * pointer from elsewhere points into it. */
static int find_keylist(const DrmFile *drm, int id, CastKeylist *k)
{
    long list = pointer(drm, ANIM_LIST);
    long header;
    long i;

    memset(k, 0, sizeof(*k));

    if (list < 0 || id >= num_anims(drm) || (k->start = pointer(drm, list + 4 * id)) < 0 ||
        k->start + KEYLIST_DATA > drm->bodySize)
    {
        return 0;
    }

    k->sections = drm->body[k->start];
    header = k->start + KEYLIST_DATA + 4 * k->sections;
    k->fx = get32(drm->body + k->start + KEYLIST_FX) ? pointer(drm, k->start + KEYLIST_FX) : 0;

    if (k->sections == 0 || k->sections > 16 || header > drm->bodySize || k->fx < 0)
    {
        return 0;
    }

    k->end = header;

    for (i = 0; i < k->sections; i++)
    {
        if ((k->data[i] = pointer(drm, k->start + KEYLIST_DATA + 4 * i)) < header)
        {
            return 0;
        }

        if (k->data[i] > k->end)
        {
            k->end = k->data[i];
        }
    }

    /* The last section ends where the next target of an outside pointer
     * starts. In April's keylist 117, the last section has no data. */
    {
        long next = drm->bodySize;

        for (i = 0; i < drm->count; i++)
        {
            long at = (long)get32(drm->reloc + 4 * i);
            long target = (long)get32(drm->body + at);

            if (target >= k->end && target < next && (at < k->start || at >= header))
            {
                next = target;
            }
        }

        k->end = next;
    }

    for (i = 0; i < drm->count; i++)
    {
        long at = (long)get32(drm->reloc + 4 * i);
        long target = (long)get32(drm->body + at);
        int s;
        int ok = (target <= k->start || target >= k->end);

        for (s = 0; s < k->sections && !ok; s++)
        {
            ok = (target == k->data[s]);
        }

        if (at >= k->start && at < k->end)
        {
            ok = ok && ((at == k->start + KEYLIST_FX && k->fx != 0) || (at >= k->start + KEYLIST_DATA && at < header));
        }

        if (!ok)
        {
            return 0;
        }
    }

    return 1;
}

/* The keylist's events, then the feedback, in time order: the count, or -1.
 * `trigger` gets the ring trigger's keyframe. */
static int build_events(const DrmFile *drm, const CastKeylist *k, FxEvent *events, unsigned int *trigger)
{
    int s0 = drm->body[k->start + 1];
    long at = k->fx;
    int count = 0;
    int found = 0;
    int i;

    while (at != 0)
    {
        int size;

        if (at + 4 > drm->bodySize || drm->body[at + 1] == 0xFF)
        {
            break;
        }

        size = (drm->body[at] & 0xF0) >> 2;

        if (size < 4 || at + size > drm->bodySize || count >= MAX_EVENTS - FEEDBACK)
        {
            return -1;
        }

        events[count].keyframe = drm->body[at + 2] | (drm->body[at + 3] << 8);

        if (drm->body[at + 1] == 1 && size >= 5 && drm->body[at + 4] == RING_TRIGGER && (drm->body[at] & 0xF) == 0 && !found)
        {
            found = 1;
            *trigger = events[count].keyframe;
        }

        events[count].size = size;
        memcpy(events[count].bytes, drm->body + at, (size_t)size);
        count++;

        at += size;
    }

    if (!found || s0 == 0)
    {
        return -1;
    }

    for (i = 0; i < FEEDBACK; i++)
    {
        long time = (long)*trigger * s0 - feedback[i].before;
        FxEvent *e = &events[count++];
        int size = (feedback[i].type == SOUND) ? 12 : 8;
        int d;

        e->keyframe = (time <= 0) ? 0 : (unsigned int)((time + s0 / 2) / s0);
        e->size = size;
        e->bytes[0] = (unsigned char)((size << 2) | feedback[i].section);
        e->bytes[1] = (unsigned char)feedback[i].type;
        e->bytes[2] = (unsigned char)e->keyframe;
        e->bytes[3] = (unsigned char)(e->keyframe >> 8);

        /* an effect's data are bytes, a sound's and an alarm's are shorts */
        for (d = 0; d < size - 4; d++)
        {
            int value = feedback[i].data[(feedback[i].type == EFFECT) ? d : d / 2];

            e->bytes[4 + d] = (unsigned char)((feedback[i].type == EFFECT || !(d & 1)) ? value : value >> 8);
        }
    }

    /* stable: the keylist's own events first at the same keyframe */
    for (i = 1; i < count; i++)
    {
        FxEvent e = events[i];
        int j = i;

        while (j > 0 && events[j - 1].keyframe > e.keyframe)
        {
            events[j] = events[j - 1];
            j--;
        }

        events[j] = e;
    }

    return count;
}

static int fail(char *report, size_t reportSize, const char *why)
{
    snprintf(report, reportSize, "%s", why);
    return 0;
}

int uncut_spirit_cast_anim(UncutReadFile readMain, UncutReadFile readApril, UncutAddFile add, void *ctx,
                           char *report, size_t reportSize)
{
    static FxEvent events[MAX_EVENTS];
    unsigned char *mainFile;
    unsigned char *aprilFile = NULL;
    unsigned char *out;
    long mainSize = 0;
    long aprilSize = 0;
    DrmFile disc;
    DrmFile april;
    CastKeylist k;
    unsigned int trigger = 0;
    int anims;
    int eventCount;
    int ok = 0;

    mainFile = readMain(ctx, UNCUT_RAZIEL_DRM, &mainSize);

    if (!parse_drm(&disc, mainFile, mainSize))
    {
        fail(report, reportSize, "the disc's raziel.drm is not as expected");
        goto done;
    }

    if (readApril == NULL || (aprilFile = readApril(ctx, UNCUT_RAZIEL_DRM, &aprilSize)) == NULL)
    {
        fail(report, reportSize, "no raziel.drm from the April disc");
        goto done;
    }

    anims = num_anims(&disc);

    if (!parse_drm(&april, aprilFile, aprilSize) || segments(&april) != segments(&disc) || segments(&disc) <= 0)
    {
        fail(report, reportSize, "April's raziel.drm does not fit the disc's Raziel");
        goto done;
    }

    if (anims <= SOUND_CAST || anims >= 255)
    {
        fail(report, reportSize, "the disc's raziel.drm has an unexpected keylist count");
        goto done;
    }

    {
        CastKeylist sound;

        if (!find_keylist(&disc, SOUND_CAST, &sound) ||
            !find_keylist(&april, APRIL_CAST, &k) || k.sections != sound.sections)
        {
            fail(report, reportSize, "the cast keylist is not as expected");
            goto done;
        }
    }

    eventCount = build_events(&april, &k, events, &trigger);

    if (eventCount < 0)
    {
        fail(report, reportSize, "the cast keylist has no ring trigger");
        goto done;
    }

    {
        long copy = (k.end - k.start + 3) & ~3L;
        long fxSize = 4;
        long body = (disc.bodySize + 3) & ~3L;
        long keylist;
        long fx;
        long list;
        long newBody;
        long count;
        long table;
        long at;
        long oldList = pointer(&disc, ANIM_LIST);
        int i;

        for (i = 0; i < eventCount; i++)
        {
            fxSize += events[i].size;
        }

        keylist = body;
        fx = keylist + copy;
        list = fx + ((fxSize + 3) & ~3L);
        newBody = list + 4 * (anims + 1);
        count = disc.count + 1 + k.sections + anims + 1;
        table = TABLE_WORDS(count) * 4;

        out = (unsigned char *)calloc(1, (size_t)(table + newBody));

        if (out == NULL)
        {
            fail(report, reportSize, "out of memory");
            goto done;
        }

        /* the relocation table: the disc's entries, then the new pointers */
        put32(out, (unsigned long)count);
        memcpy(out + 4, disc.reloc, (size_t)disc.count * 4);
        at = 4 + disc.count * 4;
        put32(out + at, (unsigned long)(keylist + KEYLIST_FX));
        at += 4;

        for (i = 0; i < k.sections; i++, at += 4)
        {
            put32(out + at, (unsigned long)(keylist + KEYLIST_DATA + 4 * i));
        }

        for (i = 0; i <= anims; i++, at += 4)
        {
            put32(out + at, (unsigned long)(list + 4 * i));
        }

        /* the body, the keylist, its fx list and the new animList */
        {
            unsigned char *b = out + table;

            memcpy(b, disc.body, (size_t)disc.bodySize);
            memcpy(b + keylist, april.body + k.start, (size_t)(k.end - k.start));
            put32(b + keylist + KEYLIST_FX, (unsigned long)fx);

            for (i = 0; i < k.sections; i++)
            {
                put32(b + keylist + KEYLIST_DATA + 4 * i, (unsigned long)(keylist + k.data[i] - k.start));
            }

            for (at = fx, i = 0; i < eventCount; i++)
            {
                memcpy(b + at, events[i].bytes, (size_t)events[i].size);
                at += events[i].size;
            }

            b[at + 1] = 0xFF;

            memcpy(b + list, disc.body + oldList, (size_t)anims * 4);
            put32(b + list + 4 * anims, (unsigned long)keylist);
            put32(b + ANIM_LIST, (unsigned long)list);
            b[NUM_ANIMS] = (unsigned char)(anims + 1);
            b[NUM_ANIMS + 1] = 0;
        }

        add(ctx, UNCUT_RAZIEL_DRM, out, table + newBody);
        free(out);
    }

    snprintf(report, reportSize, "keylist %d from the April prototype's keylist %d (ring at %u units)", anims,
             APRIL_CAST, trigger * april.body[k.start + 1]);

    ok = 1;

done:
    free(mainFile);
    free(aprilFile);
    return ok;
}
