/* Small rooms for builders/kain3.c and kain3_scenes.c. All places, times and pictures are the test's own,
 * but for the few by which the builder finds a thing:
 *
 *  - the boxes of the windows and the bells, the size of the dish and the pool, and the passage to retreat5
 *  - the places of the pictures in the blocks of mrlock8 and cathy3
 *  - the numbers of the statements at the ends of each block that a scene takes
 *  - the numbers of the effects that become red */
#include "kain3_rooms.h"
#include "reaver_door.h"
#include "small_room.h"
#include "uncut_kain3.h"
#include "uncut_routes.h"

#include <math.h>
#include <stdio.h>

enum
{
    RETREAT3, RETREAT6, RETREAT7, CHRONO1, MOVIE4, CATHY55, TOMPIL3, CATHY44, ALUKA6, SOULS, MRLOCK8, CATHY3, PILLARS2, PILLARS1,
    PILHOST, BOSHOST, PRTHSTR, COMBLST, UNITS,
    SKINNR13 = UNITS, TOWER2, RETREAT5, FILES       /* only their pictures */
};

static const char *const unit_name[FILES] =
{
    "retreat3", "retreat6", "retreat7", "chrono1", "movie4", "cathy55", "tompil3", "cathy44", "aluka6", "nighta4", "mrlock8", "cathy3", "pillars2", "pillars1",
    "pilhost", "boshost", "prthstr", "comblst", "skinnr13", "tower2", "retreat5"
};

static Drm room[UNITS];
static unsigned short block[FILES][CRM_SIZE / 2];
static Bank bank[UNITS];
static const char *gone[4];                 /* files that are not there: "unit.ext" */
static int gone_count;

/* --- pieces of a room --- */

#define MOST_PIECES     64
static Piece4 piece[MOST_PIECES];
static int pieces;

/* a flat piece: a corner, and the two ways along it */
static void flat(const double at[3], const double x[3], const double y[3])
{
    Piece4 *p = &piece[pieces++];
    int k;

    CHECK(pieces <= MOST_PIECES);
    memset(p, 0, sizeof(*p));

    for (k = 0; k < 3; k++)
    {
        p->at[0][k] = (short)floor(at[k] + 0.5);
        p->at[1][k] = (short)floor(at[k] + x[k] + 0.5);
        p->at[2][k] = (short)floor(at[k] + x[k] + y[k] + 0.5);
        p->at[3][k] = (short)floor(at[k] + y[k] + 0.5);
    }
}

#define FLAT(...)       flat(__VA_ARGS__)
#define AT(...)         (const double[3]){ __VA_ARGS__ }

/* the picture of piece `n`, at a place of the block */
static void picture(Drm *d, int n, int x, int y, int clutX, int clutY)
{
    unsigned char *e = d->body + ptr(d, T(d) + T_TEXSTART) + n * ENTRY_SIZE;
    int k, clut = (clutY << 6) | ((BLOCK_W + clutX) / 16);

    for (k = 0; k < 3; k++)
    {
        e[k * 4] = (unsigned char)(x % 64 * 4 + ((k == 0) ? 0 : 63));
        e[k * 4 + 1] = (unsigned char)(y + ((k == 2) ? 0 : 63));
    }

    e[2] = (unsigned char)clut;
    e[3] = (unsigned char)(clut >> 8);
    e[6] = (unsigned char)((BLOCK_W + x) / 64);
}

static void make(int n, const SmallObject *object, int objects, int groups)
{
    Drm *d = &room[n];
    SmallRoom r = { unit_name[n], 0, piece, 0, object, objects, groups, 0 };
    long i;

    if (pieces == 0)
    {
        FLAT(AT(0, 0, -900), AT(100, 0, 0), AT(0, 100, 0));
    }

    r.pieces = pieces;
    small_room(d, &r);
    point_at(d, T(d) + T_MORPHCOLOR, append(d, pieces * 4 * 2));

    for (i = 0; i < pieces * 4; i++)        /* each corner has a light of its own */
    {
        memset(d->body + ptr(d, T(d) + T_VERTICES) + i * VERTEX_SIZE + 8, 16 + (int)i % 8 * 16, 3);
    }

    /* a path takes time */
    for (i = 0; i < objects; i++)
    {
        if (object[i].path)
        {
            p16(d, ptr(d, ptr(d, ptr(d, find_intro(d, object[i].name, object[i].num) + I_PATH))), 300);
        }
    }

    pieces = 0;
}

/* --- the arena --- */

static const struct { int angle, middle[3]; } window[6] =
{
    { -45, { 17750, -2630, 6200 } }, { -90, { 14880, -4040, 6300 } }, { 35, { 17850, 2690, 6300 } }, { 90, { 14870, 3970, 6250 } }, { 140, { 11750, 2550, 6200 } }, { -145, { 11730, -2580, 6200 } }
};

static void make_arena(void)
{
    static const SmallObject object[] =
    {
        { "raziel", 0, 1360, { 8000, 0, 3200 }, 0 }, { "flameb", 1, 598, { 18500, 1380, 3400 }, 0 }, { "flameb", 0, 599, { 18500, -1390, 3400 }, 0 }
    };
    static const double slope[2][2] = { { 60, -820 }, { -60, 820 } };
    Drm *d = &room[RETREAT3];
    int i, k, glass, passage, lights, list;

    /* three panes in each window, and its frame, which stays */
    for (i = 0; i < 6; i++)
    {
        double way = window[i].angle * M_PI / 180, x = -sin(way) * 200, y = cos(way) * 200;
        const int *m = window[i].middle;

        for (k = 0; k < 4; k++)
        {
            FLAT(AT(m[0] - x / 2, m[1] - y / 2, m[2] - 600 + k * 300), AT(x, y, 0), AT(0, 0, 300));
        }
    }

    glass = pieces;
    FLAT(AT(10700, 1200, 3450), AT(0, 100, 0), AT(0, 0, 200));
    FLAT(AT(10700, -1300, 3450), AT(0, 100, 0), AT(0, 0, 200));
    FLAT(AT(14220, -500, 3132), AT(1000, 0, 0), AT(0, 1000, 0));           /* the dish. Then the slope round it, and the floor */

    for (i = 0; i < 2; i++)
    {
        FLAT(AT(14720 + slope[i][0], slope[i][1], 3132), AT(-2 * slope[i][0], 0, 0), AT(0, slope[i][1] * .12, 67));
    }

    FLAT(AT(15800, -500, 3199), AT(1000, 0, 0), AT(0, 1000, 0));
    passage = pieces;                                                       /* to retreat5: its walls and its floor */

    for (i = 0; i < 2; i++)
    {
        const int side = (i == 0) ? 1 : -1;

        FLAT(AT((side > 0) ? 9615 : 8920, side * 640, 3199), AT(side * -695, 0, 0), AT(0, 0, 1602));
    }

    FLAT(AT(8920, -640, 3199), AT(695, 0, 0), AT(0, 1280, 0));
    make(RETREAT3, object, COUNT(object), 0);

    for (i = passage; i < passage + PASSAGE_PIECES; i++)
    {
        unsigned char *e = d->body + ptr(d, T(d) + T_TEXSTART) + i * ENTRY_SIZE;

        picture(d, i, 160, 126, 96, 252);
        e[1]--;                     /* a picture of 63 lines */
        e[5]--;
    }

    for (i = 0; i < glass; i++)
    {
        picture(d, i, 128, 0, 256, (i % 4 == 3) ? 200 : 252);

        if (i % 4 != 3)
        {
            p16(d, ptr(d, T(d) + T_TEXSTART) + i * ENTRY_SIZE + 2, 16168);         /* the palette of the glass */
        }
    }

    point_at(d, L_LOADED_SIGNAL, append(d, 12));
    lights = (int)append(d, 12);
    list = (int)append(d, 2 * 64);
    point_at(d, 4, lights);
    p32(d, lights + 4, 1);
    point_at(d, lights + 8, list);
    p16(d, list, 3000);
    p16(d, list + 2, 77);
}

/* the pool of the cave: 24 tiles between the water's wall and the edge, and a nozzle in a group of its own */
static void make_cave(void)
{
    static const short picture_at[9][4] =
    {
        { 448, 192, 80, 195 }, { 464, 128, 0, 228 }, { 320, 128, 80, 209 }, { 0, 0, 80, 203 }, { 48, 64, 80, 206 }, { 48, 128, 80, 205 }, { 48, 0, 80, 207 },
        { 304, 192, 80, 203 }, { 112, 64, 416, 213 }
    };
    static const SmallObject object[] = { { "ftain", 1, 6272, { 5131, -5920, 1935 }, 0 } };
    Drm *d = &room[MRLOCK8];
    long tree, leaf;
    int i, x, y;

    for (i = 0; i < 24; i++)
    {
        double a = i * M_PI / 12, b = a + M_PI / 12;

        FLAT(AT(5131 + 650 * cos(a), -5920 + 650 * sin(a), 2095), AT(190 * cos(a), 190 * sin(a), 0), AT(650 * (cos(b) - cos(a)), 650 * (sin(b) - sin(a)), 0));
    }

    FLAT(AT(5100, -5940, 1950), AT(60, 0, 0), AT(0, 40, 0));
    FLAT(AT(5100, -5940, 1990), AT(60, 0, 0), AT(0, 40, 0));
    FLAT(AT(7000, -5900, 1935), AT(500, 0, 0), AT(0, 500, 0));             /* the cave's floor */
    make(MRLOCK8, object, COUNT(object), 2);

    for (i = 0; i < 27; i++)
    {
        const short *p = picture_at[i % 9];

        picture(d, i, p[0], p[1], p[2], p[3]);
    }

    for (i = 0; i < 9; i++)                 /* one colour each */
    {
        const short *p = picture_at[i];
        unsigned short *b = block[MRLOCK8] + CRM_HEADER / 2;

        for (y = 0; y < 64; y++)
        {
            for (x = 0; x < 16; x++)
            {
                b[(p[1] + y) * BLOCK_W + p[0] + x] = 0x1111;
            }
        }

        b[p[3] * BLOCK_W + p[2] + 1] = (unsigned short)(0x4000 + p[3]);
    }

    /* the first group has all but the nozzle, which is group 2's */
    tree = find_tree(d, 2);
    leaf = append(d, LEAF_SIZE);
    memcpy(d->body + leaf, d->body + ptr(d, tree), LEAF_SIZE);
    point_at(d, leaf + LEAF_FACES, ptr(d, T(d) + T_FACES) + 48 * FACE_SIZE);
    p16(d, leaf + LEAF_COUNT, 4);
    p32(d, tree, leaf);
    p32(d, tree + 4, leaf);
    p32(d, tree + 8, leaf + LEAF_SIZE);

    for (i = 48; i < 50; i++)               /* the floor's two faces come before the nozzle's four */
    {
        unsigned char face[FACE_SIZE];
        long a = ptr(d, T(d) + T_FACES) + i * FACE_SIZE, b = a + 4 * FACE_SIZE;

        memcpy(face, d->body + a, FACE_SIZE);
        memcpy(d->body + a, d->body + b, FACE_SIZE);
        memcpy(d->body + b, face, FACE_SIZE);
    }

    leaf = append(d, LEAF_SIZE);
    memcpy(d->body + leaf, d->body + ptr(d, find_tree(d, 0)), LEAF_SIZE);
    point_at(d, leaf + LEAF_FACES, ptr(d, T(d) + T_FACES));
    p16(d, leaf + LEAF_COUNT, 50);
    point_at(d, ptr(d, find_tree(d, 2) + 4) + LEAF_FACES, ptr(d, T(d) + T_FACES) + 50 * FACE_SIZE);

    for (i = 0; i < 3; i++)
    {
        p32(d, find_tree(d, 0) + i * 4, leaf + ((i == 2) ? LEAF_SIZE : 0));
    }

    p16(d, find_tree(d, 2) + TREE_FLAGS, 2);

    for (i = 1; i < 54; i += 2)             /* the second half of a tile */
    {
        p16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + F_FLAGS, 2);
    }
}

/* the door of cathy3, with its three pictures in turn. Each has one colour */
static void make_cathedral(void)
{
    static const short picture_at[3][4] = { { 352, 64, 80, 219 }, { 112, 64, 80, 212 }, { 352, 0, 80, 220 } };
    Drm *d = &room[CATHY3];
    int i, k;

    memcpy(piece, door_piece, sizeof(door_piece));
    pieces = COUNT(door_piece);
    make(CATHY3, door_object, COUNT(door_object), 2);

    for (i = 0; i < COUNT(door_piece); i++)
    {
        const short *p = picture_at[i % 3];

        picture(d, i, p[0], p[1], p[2], p[3]);
    }

    for (i = 0; i < 3; i++)
    {
        const short *p = picture_at[i];
        unsigned short *b = block[CATHY3] + CRM_HEADER / 2;

        for (k = 0; k < 16 * 64; k++)
        {
            b[(p[1] + k / 16) * BLOCK_W + p[0] + k % 16] = (unsigned short)(0x1111 * (i + 1));
        }

        b[p[3] * BLOCK_W + p[2] + i + 1] = (unsigned short)(0x6000 + i);
    }

    give_door(d);
}

/* --- objects with effects --- */

typedef struct { unsigned char kind, number, ticks; } Effect;

/* a clip has a sound with the same bytes as its first effect before the effects */
static long add_clip(Drm *d, const Effect *effect, int effects)
{
    long clip = append(d, SIZE(G2AnimKeylist)), list = append(d, 8 * (effects + 1) + 4), at;
    int i;

    point_at(d, clip + FIELD(G2AnimKeylist, fxList), list);

    for (i = 0; i <= effects; i++)
    {
        const Effect *e = &effect[(i == 0) ? 0 : i - 1];

        at = list + i * 8;
        d->body[at] = 0x20;                     /* 8 bytes */
        d->body[at + 1] = (i == 0) ? 0 : 1;
        d->body[at + 4] = e->kind;
        d->body[at + 5] = e->number;
        d->body[at + 7] = e->ticks;
    }

    d->body[list + i * 8 + 1] = 0xFF;

    return clip;
}

/* the object has the effects in its own list, or in two clips: the last effect of the first clip comes there two times */
static void make_object(int n, const Effect *effect, int effects, int in_clips)
{
    Drm *d = &room[n];
    long list;
    int i;

    append(d, SIZE(Object));

    if (!in_clips)
    {
        list = append(d, effects * 4);
        point_at(d, FIELD(Object, effectList), list);
        p16(d, FIELD(Object, numberOfEffects), effects);

        for (i = 0; i < effects; i++)
        {
            d->body[list + i * 4] = effect[i].kind;
            d->body[list + i * 4 + 1] = effect[i].number;
            d->body[list + i * 4 + 3] = effect[i].ticks;
        }

        return;
    }

    list = append(d, 2 * 4);
    point_at(d, FIELD(Object, animList), list);
    p16(d, FIELD(Object, numAnims), 2);

    for (i = 0; i < 2; i++)
    {
        point_at(d, list + i * 4, add_clip(d, effect, effects));
    }
}

static void make_objects(void)
{
    /* The last one of each is none of those that become red. pilhost has its glow two times */
    static const Effect blade[] = { { 16, 28, 9 }, { 7, 38, 9 }, { 7, 38, 9 }, { 5, 251, 9 }, { 5, 254, 9 }, { 5, 250, 9 }, { 16, 29, 9 }, { 16, 22, 9 }, { 14, 49, 9 }, { 7, 99, 9 } };
    static const Effect takes[] = { { 16, 0, 9 }, { 5, 157, 9 }, { 5, 178, 9 }, { 14, 27, 9 }, { 5, 99, 9 } }, strikes[] = { { 5, 231, 9 }, { 5, 99, 9 } };
    static const Effect bursts[] = { { 5, 13, 9 }, { 5, 20, 9 }, { 5, 21, 9 }, { 5, 215, 9 }, { 5, 216, 9 }, { 15, 19, 9 }, { 15, 11, 9 }, { 16, 99, 9 } };

    make_object(PILHOST, blade, COUNT(blade), 1);
    make_object(BOSHOST, takes, COUNT(takes), 1);
    make_object(PRTHSTR, strikes, COUNT(strikes), 1);
    make_object(COMBLST, bursts, COUNT(bursts), 0);
    p32(&room[COMBLST], FIELD(Object, oflags2), 0x40000);
}

/* --- the visions and the Chronoplast --- */

static short word_of[2000];
static int words, statements;

static void statement(const short *w, int n)
{
    memcpy(word_of + words, w, (size_t)n * sizeof(short));
    words += n;
    statements++;
}

#define SAYS(...)       do { static const short w_[] = { __VA_ARGS__ }; statement(w_, COUNT(w_)); } while (0)
#define TO(n)           while (statements < (n)) SAYS(TIMER(1))

/* The blow. Its times are the test's own, and a line of voice is in each gap between the blocks. */
static void make_blow(void)
{
    static const SmallObject object[] =
    {
        { "Ariel", 0, 10, { 100, 200, 300 }, 0 }, { "prthstr", 0, 11, { 0, 0, 0 }, 0 }, { "comblst", 1, 12, { 0, 0, 0 }, 0 }, { "campath", 1, 13, { 400, 300, 900 }, 1 },
        { "campath", 2, 14, { 500, 200, 800 }, 1 }, { "marker", 2, 15, { 100, 200, 300 }, 0 }
    };
    enum { ARIEL, CLIPS, FLASH, EYE, TARGET, SPOT };
    Drm *d = &room[MOVIE4];
    long ev;
    int i;

    make(MOVIE4, object, COUNT(object), 0);
    ev = add_event(d, -1);

    for (i = 0; i < COUNT(object); i++)
    {
        event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), object[i].id);
    }

    words = statements = 0;
    SAYS(DO);
    SAYS(OBJ(SPOT), ATTR(ATTR_HIDE), END);
    TO(18);
    SAYS(VOICE(901));
    SAYS(CAMERA(ATTR_SMOOTH), NUM(0), SET);
    SAYS(CAMERA(ATTR_SPLINE0), OBJ(EYE), SET);
    SAYS(CAMERA(ATTR_SPLINE1), OBJ(TARGET), SET);
    SAYS(CAMERA_START);
    SAYS(TIMER(31));
    TO(30);
    SAYS(PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE), OBJ(CLIPS), SET);
    TO(34);
    SAYS(PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAY), END);
    SAYS(VOICE(902));
    SAYS(OBJ(ARIEL), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(7), SET);
    TO(39);
    SAYS(OBJ(ARIEL), ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAY), END);
    SAYS(VOICE(903));
    SAYS(VOICE(904));
    SAYS(OBJ(FLASH), ATTR(ATTR_STARTEFFECT), NUM(1), SET);
    SAYS(VOICE(905));
    SAYS(VOICE(906));
    SAYS(PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(3), SET);
    SAYS(PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(12), SET);
    SAYS(VOICE(907));
    SAYS(CAMERA(ATTR_SHAKE), 9, 9, END);
    TO(55);
    SAYS(OBJ(ARIEL), ATTR(ATTR_HIDE), END);
    SAYS(VOICE(908));
    SAYS(PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE), OBJ(CLIPS), SET);
    TO(61);
    SAYS(PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAY), END);
    SAYS(VOICE(909));
    SAYS(DONE);
    add_action(d, ev, NULL, 0, word_of, words, NULL);
}

/* The room has these sound markers. Each has four sounds, and the bank has their sfx, from `sfx` on */
static void add_markers(int n, const short *id, int ids, int sfx)
{
    Drm *d = &room[n];
    long list = append(d, ids * SFXMKR_SIZE), sound;
    unsigned char *smf;
    int i, k;

    for (k = 0; k < ids; k++)
    {
        sound = append(d, 4 + 4 * 16);
        memcpy(d->body + sound, "\xBE\xEF\4", 3);

        for (i = 0; i < 4; i++)
        {
            unsigned char *one = d->body + sound + 4 + i * 16;

            memset(one, 5, 16);
            one[0] = one[1] = 1;
            one[14] = (unsigned char)(sfx + k * 4 + i);
            one[15] = 3;
        }

        point_at(d, list + k * SFXMKR_SIZE, sound);
        p32(d, list + k * SFXMKR_SIZE + 4, id[k]);
    }

    p32(d, L_SOUNDS, ids);
    point_at(d, L_SOUNDS + 4, list);
    bank[n].snfSize = 0x14 + (4 * ids + 2) * 2;
    bank[n].snf = calloc(1, (size_t)bank[n].snfSize);
    bank[n].snf[0x0A] = (unsigned char)(4 * ids);
    bank[n].smfSize = 16 + 4 * ids * (24 + 8);
    bank[n].smf = smf = calloc(1, (size_t)bank[n].smfSize);
    smf[8] = (unsigned char)(4 * ids);

    for (i = 0; i < 4 * ids; i++)
    {
        bank[n].snf[0x14 + i * 2] = smf[16 + i * 32] = (unsigned char)(sfx + i);
        bank[n].snf[0x15 + i * 2] = smf[17 + i * 32] = 3;
        smf[16 + i * 32 + 0x14] = 8;
    }
}

/* The pieces of a scene that the fight takes, with voices between them that it must not take */
static void make_break(void)
{
    static const short nothing[] = { DO, DONE };
    Drm *d = &room[ALUKA6];
    long ev = add_event(d, 1);
    int i;

    event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), 54);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), 4751);

    for (i = 0; i < 10; i++)
    {
        add_action(d, ev, NULL, 0, nothing, COUNT(nothing), NULL);
    }

    words = statements = 0;
    SAYS(DO);
    TO(3);
    SAYS(VOICE(911));
    SAYS(OBJ(0), ATTR(ATTR_UNHIDE), END);
    SAYS(OBJ(0), ATTR(ATTR_DESTROY), NUM(6), SET);
    SAYS(VOICE(912));
    SAYS(SOUND(1, 0, ATTR_START), END);
    SAYS(SOUND(1, 1, ATTR_START), END);
    SAYS(SOUND(1, 2, ATTR_START), END);
    SAYS(VOICE(913));
    SAYS(VOICE(914));
    SAYS(OBJ(0), ATTR(ATTR_HIDE), END);
    SAYS(VOICE(915));
    SAYS(DONE);
    add_action(d, ev, NULL, 0, word_of, words, NULL);
}

static void make_leap(void)
{
    Drm *d = &room[CHRONO1];
    long ev = add_event(d, -1);
    int i;

    event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), 28);
    words = statements = 0;
    SAYS(DO);

    for (i = 0; i < 2; i++)
    {
        const short clip[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(41 + i), SET };

        TO(241 + i * 11);
        SAYS(VOICE(921));
        SAYS(PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE), OBJ(0), SET);
        statement(clip, COUNT(clip));
        SAYS(PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_INTERPFRAMES), NUM(2), SET);
        SAYS(PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_FRAME), NUM(0), SET);
        SAYS(PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAY), END);
        SAYS(VOICE(922));
    }

    SAYS(DONE);
    add_action(d, ev, NULL, 0, word_of, words, NULL);
}

/* The door that slams. The times are the test's own, and a voice is in each gap that the opening must not take */
static void make_slam(void)
{
    Drm *d = &room[PILLARS1];
    long ev = add_event(d, -5);

    event_object(d, ev, EVENT_ID_INSTANCE, 0, hash_unit("pillars2"), 4900);
    words = statements = 0;
    SAYS(DO);
    TO(21);
    SAYS(VOICE(931));
    SAYS(TIMER(44));
    SAYS(SOUND(0, 1, ATTR_START), END);
    SAYS(VOICE(932));
    TO(29);
    SAYS(VOICE(933));
    SAYS(SOUND(0, 0, ATTR_START), END);
    SAYS(TIMER(12));
    SAYS(VOICE(934));
    TO(37);
    SAYS(VOICE(935));
    SAYS(TIMER(7));
    SAYS(SOUND(0, 0, ATTR_STOP), END);
    SAYS(SOUND(0, 1, ATTR_START), END);
    SAYS(VOICE(936));
    SAYS(SHAKES(4, 11));
    SAYS(VOICE(937));
    SAYS(DONE);
    add_action(d, ev, NULL, 0, word_of, words, NULL);
}

static void make_pillars(void)
{
    static const SmallObject pillars[] =
    {
        { "marker", 57, 71, { 700, 900, 50 }, 0 }, { "campath", 126, 72, { 1500, 1600, 1200 }, 1 }, { "campath", 127, 73, { 700, 900, 400 }, 1 }
    };

    FLAT(AT(0, 0, 0), AT(100, 0, 0), AT(0, 100, 0));

    while (pieces < MOST_PIECES)            /* the builder keeps the parts of the walls here */
    {
        piece[pieces++] = piece[0];
    }

    make(PILLARS2, NULL, 0, 0);
    add_markers(PILLARS2, (const short[]){ 4900 }, 1, 29);
    make(PILLARS1, pillars, COUNT(pillars), 0);
    add_markers(PILLARS1, (const short[]){ 4942, 4943, 5028 }, 3, 33);
    make_slam();
}

static void make_donors(void)
{
    static const SmallObject chrono[] =
    {
        { "Kain", 0, 21, { 0, 0, 0 }, 0 }, { "mealthr", 1, 24, { 0, 0, 0 }, 0 }, { "portal", 1, 25, { 0, 0, 0 }, 0 },
        { "vwraith", 1, 26, { 0, 0, 0 }, 0 }, { "vwraith", 2, 27, { 0, 0, 0 }, 0 }, { "cronhstr", 0, 28, { 0, 0, 0 }, 0 }
    };
    static const SmallObject fire[] = { { "walfire", 1, 51, { 0, 0, 0 }, 0 } }, stone[] = { { "boldasc", 1, 52, { 0, 0, 0 }, 0 } };
    static const SmallObject sound[] = { { "msound", 0, 53, { 0, 0, 0 }, 0 } }, glass[] = { { "expldc", 1, 54, { 0, 0, 0 }, 0 } };
    static const short souls[] = { DO, SOUND(0, 3, ATTR_START), END, DONE };
    Drm *d = &room[SOULS];
    long ev;

    make(CHRONO1, chrono, COUNT(chrono), 0);
    make_leap();
    make(CATHY55, fire, COUNT(fire), 0);
    make(TOMPIL3, stone, COUNT(stone), 0);
    make(CATHY44, sound, COUNT(sound), 0);
    make(ALUKA6, glass, COUNT(glass), 0);
    add_markers(ALUKA6, (const short[]){ 4751 }, 1, 21);
    make_break();
    make(SOULS, NULL, 0, 0);
    add_markers(SOULS, (const short[]){ 61, 4335, 4371 }, 3, 21);
    ev = add_event(d, -1);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), 61);
    add_action(d, ev, NULL, 0, souls, COUNT(souls), NULL);

    /* the door, one that slams, and a new blade */
    add_markers(CATHY3, (const short[]){ DOOR_MARKER }, 1, 25);
    make_pillars();
}

/* the hall as uncut_retreat_door.c leaves it: its door is group 1, event 1 lifts it, and it has sounds. The only piece has the stone */
static void make_hall(void)
{
    static const SmallObject hall[] = { { "raziel", 0, 546, { 5000, 2800, 0 }, 0 }, { "marker", 1, 6694, { 7687, -61, 640 }, 0 } };
    static const SmallObject climb[] = { { "raziel", 0, 485, { 8300, -2900, 0 }, 0 } };
    static const short is_open[] = { IF, OBJ(1), ATTR(ATTR_CROSSED), END, VARIABLE(0, 0), NUM(1), AND, ENDIF }, up[] = { DO, OBJ(2), ATTR(ATTR_MOVEZ), 700, 1, END, DONE };
    static const short is_near[] = { IF, VARIABLE(0, 0), NUM(0), AND, ENDIF }, lifts[] = { DO, VARIABLE(0, 0), NUM(1), SET, OBJ(2), ATTR(ATTR_MOVEZ), 700, 30, END, DONE };
    Drm *d = &room[RETREAT7];
    long ev;

    make(RETREAT7, hall, COUNT(hall), 1);
    picture(d, 0, 112, 63, 288, 250);
    d->body[ptr(d, T(d) + T_TEXSTART) + 1] = d->body[ptr(d, T(d) + T_TEXSTART) + 5] = 63 + 62;     /* it has a line less than the others */
    memset(d->body + ptr(d, T(d) + T_MORPHCOLOR) + 2, 0x21, 3 * 2);     /* spectral light, but none at the first corner */
    p16(d, FIELD(Level, holdFogNear), HALL_FOG);
    p16(d, FIELD(Level, holdFogFar), HALL_FOG + 2000);
    p16(d, FIELD(Level, fogNear), HALL_FOG);
    p16(d, FIELD(Level, fogFar), HALL_FOG + 2000);
    add_markers(RETREAT7, (const short[]){ 6695 }, 1, 45);
    point_at(d, L_LOADED_SIGNAL, append(d, 12));
    ev = add_event(d, 1);
    event_object(d, ev, EVENT_ID_EVENT, 1, g32(d, L_UNIT_ID), 0);
    event_object(d, ev, EVENT_ID_SIGNAL, -4, g32(d, L_UNIT_ID), 0);
    event_object(d, ev, EVENT_ID_TGROUP, 1, g32(d, L_UNIT_ID), 0);
    add_action(d, ev, is_open, COUNT(is_open), up, COUNT(up), NULL);
    add_action(d, ev, is_near, COUNT(is_near), lifts, COUNT(lifts), NULL);
    FLAT(AT(1700, 5700, 2000), AT(400, 400, 0), AT(0, 0, 900));
    piece[0].num = CLIMB_DOORWAY;
    make(RETREAT6, climb, COUNT(climb), 0);
    CHECK(link_doorway(&room[RETREAT6], CLIMB_DOORWAY, "retreat7", 12));
}

/* --- the files --- */

unsigned char *kain3_built[BUILT_ROOMS];
long kain3_size[BUILT_ROOMS];
unsigned char *kain3_red[KAIN3_REDS];
long kain3_red_size[KAIN3_REDS];
int kain3_sounds;
static int kain3_added;
unsigned short *kain3_blocks[2];

void free_kain3_rooms(void)
{
    int i;

    for (i = 0; i < BUILT_ROOMS; i++)
    {
        free(kain3_built[i]);
        kain3_built[i] = NULL;
    }

    for (i = 0; i < KAIN3_REDS; i++)
    {
        free(kain3_red[i]);
        kain3_red[i] = NULL;
    }

    for (i = 0; i < UNITS; i++)
    {
        drm_free(&room[i]);
        free(bank[i].snf);
        free(bank[i].smf);
    }

    memset(bank, 0, sizeof(bank));
}

unsigned char *kain3_disc_object(int n, long *size)
{
    return drm_save(&room[PILHOST + n], size);
}

void make_kain3_rooms(void)
{
    int i;

    free_kain3_rooms();
    memset(block, 0, sizeof(block));
    memset(block[RETREAT3], 0x22, sizeof(block[0]));
    memset(block[RETREAT5], 0x22, sizeof(block[0]));
    gone_count = 0;
    make_arena();
    make_cave();
    make_cathedral();
    make_objects();
    make_blow();
    make_donors();
    make_hall();

    /* the water's picture and the light's, each with one colour */
    for (i = 0; i < 64; i++)
    {
        block[TOWER2][CRM_HEADER / 2 + (64 + i) * BLOCK_W + 112] = 0x1111;
        block[SKINNR13][CRM_HEADER / 2 + (192 + i) * BLOCK_W + 112] = 0x1111;
    }

    block[TOWER2][CRM_HEADER / 2 + 250 * BLOCK_W + 417] = 0x5001;
    block[SKINNR13][CRM_HEADER / 2 + 93 * BLOCK_W + 257] = 0x5002;
}

static unsigned char *file_of(const char *unit, const char *ext, long *size)
{
    char name[32];
    unsigned char *copy;
    const void *from;
    int i, n;

    for (n = 0; (n < FILES) && (strcmp(unit_name[n], unit) != 0); n++)
    {
    }

    CHECK(n < FILES);
    snprintf(name, sizeof(name), "%s.%s", unit, ext);

    for (i = 0; i < gone_count; i++)
    {
        if (strcmp(gone[i], name) == 0)
        {
            return NULL;
        }
    }

    if (strcmp(ext, "drm") == 0)
    {
        CHECK((n < UNITS) && !room[n].bad);

        return drm_save(&room[n], size);
    }

    CHECK((strcmp(ext, "crm") == 0) || ((n < UNITS) && (bank[n].snf != NULL)));
    from = (ext[0] == 'c') ? (const void *)block[n] : (ext[1] == 'n') ? bank[n].snf : bank[n].smf;
    *size = (ext[0] == 'c') ? CRM_SIZE : (ext[1] == 'n') ? bank[n].snfSize : bank[n].smfSize;
    copy = malloc((size_t)*size);
    memcpy(copy, from, (size_t)*size);

    return copy;
}

int spoil_kain3_room(const char *unit, const char *what)
{
    static char name[4][32];
    long it, i;
    int n, k;

    for (n = 0; (n < FILES) && (strcmp(unit_name[n], unit) != 0); n++)
    {
    }

    if ((n == FILES) || (what[0] == '.'))
    {
        snprintf(name[gone_count], sizeof(name[0]), "%s%s", unit, what);
        gone[gone_count] = name[gone_count];
        gone_count++;

        return n < FILES;
    }

    if ((what[0] == '-') || (what[0] == '+'))           /* a scene goes, or is there already */
    {
        it = find_event(&room[n], atoi(what + ((what[0] == '+') ? 1 : 0)));

        if (what[0] == '+')
        {
            add_event(&room[n], atoi(what + 1));
        }
        else if (it != 0)
        {
            p16(&room[n], it, 99);
        }

        return (what[0] == '+') || (it != 0);
    }

    if (strcmp(what, "event1") == 0)
    {
        it = find_event(&room[n], 1);
        p16(&room[n], it, 99);

        return it != 0;
    }

    if (strcmp(what, "doorway") == 0)                   /* the first one leads to another room */
    {
        set_name16(&room[n], ptr(&room[n], T(&room[n]) + T_PORTALS) + 4, "nowhere,0");

        return 1;
    }

    if (strcmp(what, "stone") == 0)                     /* the first picture is another one */
    {
        room[n].body[ptr(&room[n], T(&room[n]) + T_TEXSTART) + 6] ^= 1;

        return 1;
    }

    if (strcmp(what, "sounds") == 0)
    {
        p32(&room[n], L_SOUNDS, 0);

        return 1;
    }

    if (strncmp(what, "effect", 6) == 0)                /* the effect `n` of its list, or of the first clip and the second one, is another one */
    {
        k = atoi(what + 6);

        for (i = 0; (i < 2) && (ptr(&room[n], FIELD(Object, animList)) != 0); i++)
        {
            it = ptr(&room[n], ptr(&room[n], ptr(&room[n], FIELD(Object, animList)) + i * 4) + FIELD(G2AnimKeylist, fxList));
            room[n].body[it + (k + 1) * 8 + 5] = 98;
        }

        if ((it = ptr(&room[n], FIELD(Object, effectList))) != 0)
        {
            room[n].body[it + k * 4 + 1] = 98;
        }

        return 1;
    }

    if (strncmp(what, "leaf", 4) == 0)                  /* a corner of the door is somewhere else */
    {
        p16(&room[n], ptr(&room[n], T(&room[n]) + T_VERTICES), 10400);

        return 1;
    }

    if (strncmp(what, "sound", 5) == 0)                 /* the sound marker with this UniqueID has another one */
    {
        for (i = 0; i < g32(&room[n], L_SOUNDS); i++)
        {
            it = ptr(&room[n], L_SOUND_LIST) + i * SFXMKR_SIZE + SFXMKR_ID;

            if (g32(&room[n], it) == atoi(what + 5))
            {
                p32(&room[n], it, 1);

                return 1;
            }
        }

        return 0;
    }

    if (strcmp(what, "signal") == 0)
    {
        cut_pointer(&room[n], L_LOADED_SIGNAL);

        return 1;
    }

    if (strncmp(what, "stops", 5) == 0)                 /* a camera's first key has no time */
    {
        it = find_intro(&room[n], "campath", atoi(what + 5));

        if (it != 0)
        {
            p16(&room[n], ptr(&room[n], ptr(&room[n], ptr(&room[n], it + I_PATH))), 0);
        }

        return it != 0;
    }

    if (strcmp(what, "lights") == 0)                    /* more lights than the file can have */
    {
        p32(&room[n], ptr(&room[n], 4) + 4, 67108863);

        return 1;
    }

    if (strcmp(what, "side") == 0)                      /* a corner of the pool's wall is gone: the tiles beside it lie on the next ones */
    {
        unsigned char *wall = room[n].body + ptr(&room[n], T(&room[n]) + T_VERTICES);

        memcpy(wall, wall + 4 * VERTEX_SIZE, 4 * VERTEX_SIZE);
        memcpy(wall + 23 * 4 * VERTEX_SIZE, wall + 22 * 4 * VERTEX_SIZE, 4 * VERTEX_SIZE);

        return 1;
    }

    if (strncmp(what, "piece", 5) == 0)                 /* a piece of terrain is somewhere else */
    {
        k = atoi(what + 5);

        for (i = 0; i < 4; i++)
        {
            p16(&room[n], ptr(&room[n], T(&room[n]) + T_VERTICES) + (k * 4 + i) * VERTEX_SIZE, 30000);
        }

        return 1;
    }

    k = (int)strcspn(what, "0123456789");
    snprintf(name[3], sizeof(name[3]), "%.*s", k, what);
    it = find_intro(&room[n], name[3], atoi(what + k));

    if (it != 0)
    {
        set_name16(&room[n], it, "nothing");
    }

    return it != 0;
}

/* --- the builder --- */

static unsigned char *read_file(void *ctx, const char *build, const char *path, long *size)
{
    char unit[32];
    const char *name = strrchr(path, '\\') + 1;

    CHECK((ctx == room) && ((strstr(path, "\\movie\\") != NULL) ? (strcmp(build, LOST) == 0) : (build == NULL)));
    snprintf(unit, sizeof(unit), "%.*s", (int)strcspn(name, "."), name);

    return file_of(unit, strchr(name, '.') + 1, size);
}

static Bank arena_bank, hall_bank;
static unsigned char arena_blocks[2][CRM_SIZE];

/* the files that the game gets */
static void add_file(void *ctx, const char *path, const unsigned char *data, long size)
{
    static const struct { const char *name; unsigned char **to; long *size; } file[] =
    {
        { "retreat3.drm", &kain3_built[BUILT_ARENA], &kain3_size[BUILT_ARENA] }, { "retreat6.drm", &kain3_built[BUILT_CLIMB], &kain3_size[BUILT_CLIMB] },
        { "retreat7.drm", &kain3_built[BUILT_HALL], &kain3_size[BUILT_HALL] }, { "retreat3.snf", &arena_bank.snf, &arena_bank.snfSize },
        { "retreat3.smf", &arena_bank.smf, &arena_bank.smfSize }, { "retreat7.snf", &hall_bank.snf, &hall_bank.snfSize },
        { "retreat7.smf", &hall_bank.smf, &hall_bank.smfSize },
        { "redpil.drm", &kain3_red[0], &kain3_red_size[0] }, { "redbos.drm", &kain3_red[1], &kain3_red_size[1] },
        { "redstr.drm", &kain3_red[2], &kain3_red_size[2] }, { "redblst.drm", &kain3_red[3], &kain3_red_size[3] }
    };
    const char *name = strrchr(path, '\\') + 1;
    int i;

    CHECK(ctx == room);
    kain3_added++;

    if (strcmp(name, "redblst.crm") == 0)           /* the pictures of comblst */
    {
        CHECK((size == CRM_SIZE) && (memcmp(data, block[COMBLST], CRM_SIZE) == 0));
        return;
    }

    if (strstr(name, ".crm") != NULL)
    {
        CHECK((size == CRM_SIZE) && ((strcmp(name, "retreat3.crm") == 0) || (strcmp(name, "retreat5.crm") == 0)));
        memcpy(arena_blocks[name[7] == '5'], data, CRM_SIZE);
        return;
    }

    for (i = 0; (i < COUNT(file)) && (strcmp(file[i].name, name) != 0); i++)
    {
    }

    CHECK(i < COUNT(file));
    free(*file[i].to);
    *file[i].to = memcpy(malloc((size_t)size), data, (size_t)size);
    *file[i].size = size;
}

/* the other ways, which nobody asks for here */
const Route oracle_route, smokestack_route, lair_light_route, undercity_route, citadel_route, tower_window_route, last_rush_route, spirit_forge_route, fire_forge_route, sound_way_route, sunlight_way_route, force_altar_route,
    sound_forge_route, pillars_way_route, lair_retreat_route, retreat_seal_route, cathedral_route, cathedral_reed_route, pinnacle_route;

int build_kain3_rooms(void)
{
    char report[700];
    int i, made;

    kain3_added = kain3_sounds = 0;
    made = uncut_way(WAY_KAIN3, read_file, add_file, room, report, sizeof(report));
    CHECK(kain3_added == (made ? 14 : 0));

    for (i = 0; made && bank_has(&arena_bank, 0x315 + i); i++)
    {
        kain3_sounds++;
    }

    for (i = 0; i < 2; i++)
    {
        kain3_blocks[i] = (unsigned short *)(arena_blocks[i] + CRM_HEADER);
    }

    return made;
}
