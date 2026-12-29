/* Turel's object as the builders of his scene read it: a small walk as clip 13, a model with
 * three segments and a table of rows. For the tests of uncut_turel_stand.c and uncut_turel_scene.c.
 * Include it after level_image.h. */
#ifndef REWRAITHED_TEST_TUREL_WALK_H
#define REWRAITHED_TEST_TUREL_WALK_H

#include "Game/MONSTER/MONSTER.h"

enum { WALK_CLIP = 13, WALK_KEYS = 113, WALK_SEGMENTS = 3, HIPS_AHEAD = 300, TUREL_ROWS = 12, OLD_CLIP = 7, OLD_SPEED = 3072 };
enum { ROOT_WAY, HIPS_TURN, HIPS_SIDE, HIPS_UP, ARM_BEND, ARM_LIFT, WALK_CHANNELS };

/* what is wrong with the walk */
enum { GOOD_WALK, SHORT_WALK, TWO_SECTIONS, HIPS_GO_AHEAD, ROOT_STAYS, PLAIN_CHANNEL, FAR_HIPS, NO_ROWS, MORE_SEGMENTS, HUGE_COUNT };

/* a value that goes a different way after each 28 keys, from `base` */
static void line_channel(unsigned short *w, int base, int a, int b, int c, int d)
{
    const int step[] = { a, b, c, d };

    w[0] = 0x6000 | 5;
    w[1] = (unsigned short)base;
    for (int i = 0; i < 4; i++)
    {
        w[2 + i] = (unsigned short)((28 << 11) | (step[i] & 0x7FF));
    }
}

/* The object `im` gets the model, the rows and the walk. The walk has one section and all three
 * kinds of channels that the disc's has: one value, a value and steps, and lines. */
static void make_walk(Image *im, int wrong)
{
    enum { FLAG_BYTES = 8 };
    const int keys = (wrong == SHORT_WALK) ? 36 : WALK_KEYS, steps = (keys + 3) / 4;
    /* the kinds of channels (turns and places, no sizes), then a bit for each: 16 for the turns, 16 for the places */
    unsigned char flags[FLAG_BYTES] = { 0x05, 1 << 3 | 1 << 7, 1 << 0, 1 << 1 | 1 << 3 | 1 << 5 };
    long model = reserve(im, sizeof(Model)), models = reserve(im, 4), segments = reserve(im, WALK_SEGMENTS * (long)sizeof(Segment));
    long rows = reserve(im, TUREL_ROWS * (long)sizeof(MonsterAnim)), data = (long)get32(im->body + offsetof(Object, data));
    long clip = reserve(im, offsetof(G2AnimKeylist, sectionData) + 4 + FLAG_BYTES), at;
    unsigned short w[2 * WALK_KEYS];
    int n = 0;

    put16(im->body + offsetof(Object, numModels), 1);
    pointer(im, offsetof(Object, modelList), models);
    pointer(im, models, model);
    put32(im->body + model + offsetof(Model, numSegments), (wrong == MORE_SEGMENTS) ? 10 : (wrong == HUGE_COUNT) ? 0x40000000 : WALK_SEGMENTS);
    pointer(im, model + offsetof(Model, segmentList), segments);
    for (int i = 0; i < WALK_SEGMENTS; i++)
    {
        put16(im->body + segments + i * sizeof(Segment) + offsetof(Segment, px), (unsigned int)(10 + i));
        put16(im->body + segments + i * sizeof(Segment) + offsetof(Segment, py), (unsigned int)((i == 1) ? ((wrong == FAR_HIPS) ? 0x1FFF : HIPS_AHEAD) : 20 + i));
        put16(im->body + segments + i * sizeof(Segment) + offsetof(Segment, pz), (unsigned int)(30 + i));
    }

    im->body[data + offsetof(MonsterAttributes, numAnims)] = TUREL_ROWS;
    if (wrong != NO_ROWS)
    {
        pointer(im, data + offsetof(MonsterAttributes, animList), rows);
    }
    for (int i = 0; i < TUREL_ROWS; i++)
    {
        MonsterAnim *row = (MonsterAnim *)(im->body + rows + i * (long)sizeof(MonsterAnim));

        row->playSpeed = OLD_SPEED;
        row->startFrame = 3;
        row->index[0] = OLD_CLIP;
    }

    /* the way of the root is not the same in two keys. In the stream the channels are in the order of the segments */
    w[n++] = 0x4000 | 20;
    w[n++] = 40;
    for (int i = 0; i < steps; i++)
    {
        w[n++] = 0x9121;
    }
    if (wrong == ROOT_STAYS)
    {
        n = 0;
        flags[3] &= ~(1 << 1);
    }
    w[n++] = (wrong == PLAIN_CHANNEL) ? 0 : 0x2000;
    w[n++] = 77;
    line_channel(&w[n], -50, 90, -40, 300, -300);
    n += 6;
    if (wrong == HIPS_GO_AHEAD)
    {
        flags[3] |= 1 << 4;
        w[n++] = 0x2000;
        w[n++] = 5;
    }
    w[n++] = 0x2000;
    w[n++] = (unsigned short)-88;
    w[n++] = 0x4000 | 30;
    w[n++] = (unsigned short)-900;
    for (int i = 0; i < steps; i++)
    {
        w[n++] = 0x2A13;
    }
    line_channel(&w[n], 1000, 560, 620, -700, 5);
    n += 6;

    im->body[clip + offsetof(G2AnimKeylist, sectionCount)] = (wrong == TWO_SECTIONS) ? 2 : 1;
    im->body[clip + offsetof(G2AnimKeylist, s0TailTime)] = 50;
    put16(im->body + clip + offsetof(G2AnimKeylist, keyCount), (unsigned int)keys);
    put16(im->body + clip + offsetof(G2AnimKeylist, timePerKey), 100);
    memcpy(im->body + clip + offsetof(G2AnimKeylist, sectionData) + 4, flags, sizeof(flags));
    at = reserve(im, n * 2);
    memcpy(im->body + at, w, (size_t)n * 2);
    pointer(im, clip + offsetof(G2AnimKeylist, sectionData), at);
    /* clip 13 has a place in the list already: a pointer to a clip with no data */
    put32(im->body + get32(im->body + offsetof(Object, animList)) + WALK_CLIP * 4, (unsigned long)clip);
}

#endif
