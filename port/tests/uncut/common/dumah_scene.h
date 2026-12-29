/* A small nighta4 with the statements, the props and the sound marker of Dumah's reward
 * scene that the builders take: uncut_kain2.c and uncut_priestess_story.c. */
#ifndef REWRAITHED_TEST_DUMAH_SCENE_H
#define REWRAITHED_TEST_DUMAH_SCENE_H

#include "level_image.h"

enum { DUMAH_OTHER_ID = 300, DUMAH_SOUND_ID, DUMAH_ID };

/* the sfx of nighta4's marker: in both banks, only in nighta4's, in no bank */
enum { SHARED_SFX = 702, DUMAH_SFX = 701, NO_SFX = 703 };

/* The sound data of nighta4's marker (SOUND.c): 0xBE 0xEF and the count, then the sounds.
 * Each has a header of 14 bytes (type 1, the count of its sfx) and its sfx IDs. */
static const unsigned char sound_data[] =
{
    0xBE, 0xEF, 2, 0,
    1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, SHARED_SFX & 255, SHARED_SFX >> 8,
    1, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, NO_SFX & 255, NO_SFX >> 8, DUMAH_SFX & 255, DUMAH_SFX >> 8,
};

/* the first and the last statement of each block */
static const short dumah_blocks[][2] =
{
    { 145, 149 }, { 151, 152 }, { 182, 183 }, { 185, 188 }, { 190, 195 }, { 200, 206 }, { 208, 214 }, { 218, 239 }, { 243, 252 }
};

/* The words of nighta4's event -1. The reward scene takes the nine blocks,
 * which have each object one time. Object 8 is Dumah. */
static void make_dumah_scene(int stranger)
{
#define BLOCKS dumah_blocks, COUNT(dumah_blocks)
    long_count = long_statement = 0;
    AT(0, DO);
    /* the data words have the values of script words (END and an object) */
    AT(2, CAMERA(ATTR_SHAKE), 5, 1, END);
    AT(145, GAME, ATTR(ATTR_PAD_SHOCK), 1, 2, 3, 4, END);
    AT(146, EFFECT(3, 5));
    AT(147, OBJ(2), ATTR(ATTR_UNHIDE), END);
    AT(149, EFFECT(2, 6));
    AT(151, OBJ(1), ATTR(ATTR_SOUND), 2, ATTR(ATTR_START), END);
    AT(152, OBJ(1), ATTR(ATTR_SOUND), 3, ATTR(ATTR_START), END);
    AT(182, CAMERA(ATTR_SMOOTH), NUM(0), SET);
    AT(183, CAMERA(ATTR_SPLINE0), OBJ(6), SET);
    AT(185, CAMERA(ATTR_MODE), NUM(5), SET);
    AT(188, OBJ(1), ATTR(ATTR_SOUND), 1, ATTR(ATTR_SET_PITCH), 6, 7, END);
    AT(190, EFFECT(3, 7));
    if (stranger)
    {
        AT(191, OBJ(8), ATTR(ATTR_HIDE), END);
    }
    AT(195, EFFECT(3, 8));
    AT(200, RAZIEL(ATTR_HOSTINSTANCE), OBJ(5), SET);
    AT(201, RAZIEL(ATTR_ANIMATION), NUM(7), SET);
    AT(202, RAZIEL(ATTR_START), END);
    AT(206, CAMERA(ATTR_SPLINE0), OBJ(7), SET);
    AT(208, CAMERA(ATTR_MODE), NUM(5), SET);
    AT(214, TIMER(9));
    AT(218, OBJ(2), ATTR(ATTR_HIDE), END);
    AT(221, EFFECT(4, 2));
    AT(239, TIMER(12));
    AT(243, RAZIEL(ATTR_ANIMATION), NUM(8), SET);
    AT(252, RAZIEL(ATTR_PLAYLOOP), END);
    AT(255, OBJ(8), ATTR(ATTR_HIDE), END);
    AT(256, DONE);
#undef BLOCKS
}

/* nighta4: event -1 starts sound 3 of its second sound marker. `magic` is
 * the first byte of that marker's sound data. With `stranger` a block of the
 * scene has Dumah in it. */
static void make_dumah(Image *im, int magic, int stranger)
{
    static const struct { const char *name; short num; } prop[] =
    {
        { "walsoul", 4 }, { "comblst", 1 }, { "comblst", 2 }, { "boshost", 0 }, { "campath", 36 }, { "campath", 38 }, { "dumah", 0 }
    };
    long objects[2 + COUNT(prop)], list;

    level(im, "nighta4", 1);
    list = sound_markers(im, 2);
    sound_marker(im, list, 0, DUMAH_OTHER_ID, NULL, 0);
    sound_marker(im, list, 1, DUMAH_SOUND_ID, sound_data, sizeof(sound_data));
    im->body[get32(im->body + list + sizeof(SFXMkr))] = (unsigned char)magic;
    objects[0] = object(im, EVENT_ID_INSTANCE, 0, im->unit, DUMAH_OTHER_ID);
    objects[1] = object(im, EVENT_ID_INSTANCE, 0, im->unit, DUMAH_SOUND_ID);
    for (int i = 0; i < COUNT(prop); i++)
    {
        intro(im, prop[i].name, prop[i].num, DUMAH_ID + i, 0, 0, 0);
        objects[2 + i] = object(im, EVENT_ID_INSTANCE, 0, im->unit, DUMAH_ID + i);
    }
    make_dumah_scene(stranger);
    scene(im, -1, objects, COUNT(objects), long_words, long_count);
    finish(im);
}

#endif
