/*
 * -uncut: the effects of Kain's death in the Retreat are red, as his soul is. The disc has the clips and the bursts
 * in blue, violet and green, for other scenes. The particle object of the disc has a red entry of each
 * kind. So a copy of the object has other numbers in its effect lists, and all else is as it was.
 *
 * Called from uncut_kain3.c, whose route serves the copies under new names.
 */
#include "uncut_red_effects.h"
#include "uncut_spirit_cast.h"     /* ANIM_LIST, KEYLIST_FX */

/* the kinds of an effect (FX_StartInstanceEffect) */
enum { NOTHING, SPARKS = 5, GLOW = 7, BOLT = 14, RING = 15, FLASH = 16 };

typedef struct
{
    unsigned char kind, number, newKind, newNumber;
    unsigned char ticks;        /* how long it goes on. 0: as the disc has it */
    unsigned char once;         /* 1: a clip or a list keeps only the first one. More of them add up to yellow */
} Swap;

static const Swap pillars[] =
{
    { FLASH, 28, NOTHING, 0 }, { GLOW, 38, GLOW, 25, 0, 1 }, { SPARKS, 251, SPARKS, 239 }, { SPARKS, 254, NOTHING, 0 }, { SPARKS, 250, SPARKS, 230 },
    { FLASH, 29, FLASH, 5 }, { FLASH, 22, NOTHING, 0 }, { BOLT, 49, SPARKS, 239, 3 }
};
static const Swap souls[] = { { FLASH, 0, NOTHING, 0 }, { SPARKS, 157, SPARKS, 181 }, { SPARKS, 178, SPARKS, 108 }, { BOLT, 27, SPARKS, 239, 3 } };
static const Swap blow[] = { { SPARKS, 231, SPARKS, 230 } };

/* This object has one segment, so no entry for another one can come here */
static const Swap blast[] =
{
    { SPARKS, 13, SPARKS, 252, 6 }, { SPARKS, 20, SPARKS, 57, 10 }, { SPARKS, 21, SPARKS, 198, 24 }, { SPARKS, 215, SPARKS, 239, 3 },
    { SPARKS, 216, SPARKS, 198, 3 }, { RING, 19, RING, 2 }, { RING, 11, RING, 3 }
};

static const struct { const Swap *swap; int swaps; } table[] =
{
    [RED_PILLARS] = { pillars, COUNT(pillars) }, [RED_SOULS] = { souls, COUNT(souls) }, [RED_BLOW] = { blow, COUNT(blow) }, [RED_BLAST] = { blast, COUNT(blast) }
};

#define NO_START_FX     0x100   /* Object.oflags2: the game starts none of the effects when the object comes into the room (INSTANCE_InitEffects) */
#define FX_EFFECT       1       /* G2AnimFxHeader.type */
#define FX_SIZE         0xF0    /* its size, times 4 */

/* The effect at `at` gets its row's numbers. `seen` has a bit for each row that the list used */
static void swap_effect(Drm *d, long at, RedCopy copy, unsigned *seen)
{
    int i;

    g32(d, at);         /* `bad` for one outside the file */

    for (i = 0; (i < table[copy].swaps) && !d->bad; i++)
    {
        const Swap *s = &table[copy].swap[i];
        unsigned char *effect = d->body + at;

        if ((effect[0] == s->kind) && (effect[1] == s->number))
        {
            effect[0] = (s->once && ((*seen >> i) & 1)) ? NOTHING : s->newKind;
            effect[1] = s->newNumber;
            effect[3] = (s->ticks != 0) ? s->ticks : effect[3];
            *seen |= 1u << i;
            return;
        }
    }
}

int red_copy(Drm *d, RedCopy copy)
{
    long list = ptr(d, FIELD(Object, effectList)), clips = ptr(d, ANIM_LIST), at;
    int effects = g16(d, FIELD(Object, numberOfEffects)), count = g16(d, NUM_ANIMS), i;
    unsigned all = 0, seen = 0;

    for (i = 0; (list != 0) && (i < effects) && !d->bad; i++)
    {
        swap_effect(d, list + i * SIZE(ObjectEffect), copy, &all);
    }

    for (i = 0; (clips != 0) && (i < count) && !d->bad; i++, all |= seen)
    {
        seen = 0;

        for (at = ptr(d, ptr(d, clips + i * 4) + KEYLIST_FX); at != 0; at += (d->body[at] & FX_SIZE) >> 2)
        {
            g32(d, at);

            if (d->bad || ((signed char)d->body[at + FIELD(G2AnimFxHeader, type)] == -1) || !(d->body[at] & FX_SIZE))
            {
                break;
            }

            if (d->body[at + FIELD(G2AnimFxHeader, type)] == FX_EFFECT)
            {
                swap_effect(d, at + SIZE(G2AnimFxHeader), copy, &seen);
            }
        }
    }

    if (copy == RED_BLAST)
    {
        p32(d, FIELD(Object, oflags2), g32(d, FIELD(Object, oflags2)) | NO_START_FX);
    }

    return !d->bad && (all == (1u << table[copy].swaps) - 1);
}
