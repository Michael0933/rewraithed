/* uncut_sound_forge.c: the wall of cathy42 opens into a passage, cathy43 is closed above
 * it, and the forge in cathy44 has its scene. The rooms are the test's own. Only the
 * places that the builder looks for are the game's. The file is included, for its table
 * of pictures. */
#include "../../../src/uncut/uncut_sound_forge.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"
#include "../common/way_rooms.h"
#include "../common/forge_scene.h"

#include <math.h>

/* the bell has a test of its own (sound_bell.c) */
static const ImageMove *bell_pictures;
static const Drm *bell_hall, *bell_room;
static int bell_fits = 1;

int sound_bell(Drm *forge, Drm *february, const ImageMove *picture)
{
    bell_hall = forge;
    bell_room = february;
    bell_pictures = picture;

    return bell_fits;
}

#define FLOORS(x, y, z) FLOOR(x, y, z), FLOOR((x) + 100, y, z), FLOOR((x) + 200, y, z), FLOOR((x) + 300, y, z), FLOOR((x) + 400, y, z), FLOOR((x) + 500, y, z)

/* the wall in front of the old doorway, three tiles wide and two high. Its last upper corner is 1 lower, as on the disc. Then five floors with the passage's pictures, and the doorway to cathy40 */
enum { WALL_PIECES = 6, SHOWN = WALL_PIECES, OTHER = SHOWN + 5 };
#define WALL(z0, z1, far)   { UPRIGHT(-5800, -3100, -5900, -2700, z0, z1), 0, NULL }, { UPRIGHT(-5900, -2700, -6000, -2200, z0, z1), 0, NULL }, \
    { { { -6000, -2200, z0 }, { -6100, -1700, z0 }, { -6100, -1700, far }, { -6000, -2200, z1 } }, 0, NULL }
static const Piece4 tower_piece[] =
{
    WALL(2600, 3200, 3200), WALL(3200, 3800, 3799), FLOORS(-4000, 0, 0), { UPRIGHT(-4000, -4000, -3000, -4000, 0, 900), 75, "cathy40,77" }
};

/* cathy43's edge round the doorway, from side to side. It has three corners on the floor, two at half the height, eight
 * rows of two, and the top */
#define RIM_X(y)        (1000 - ((y) - 16800) * 2 / 5)
#define EDGE(y0, z0, y1, z1)    { { { RIM_X(y0), y0, z0 }, { RIM_X(y1), y1, z1 }, { RIM_X(y1) - 900, y1, z1 }, { RIM_X(y0) - 900, y0, z0 } }, 0, NULL }
enum { SIDES, MIDDLE = 10, TOP_PIECE, FAR_FLOOR, FAR_WALL = FAR_FLOOR + 18, FORGE_FLOOR };
static const Piece4 passage_piece[] =
{
    EDGE(16900, 10960, 16850, 11600), EDGE(16900, 12240, 17000, 12340), EDGE(17050, 12560, 17000, 12780), EDGE(16900, 12880, 16860, 13500), EDGE(16900, 14100, 17100, 14600),
    EDGE(17900, 10960, 18200, 11600), EDGE(18200, 12240, 18000, 12340), EDGE(17950, 12560, 18000, 12780), EDGE(18200, 12880, 18220, 13500), EDGE(18200, 14100, 17900, 14600),
    EDGE(17400, 10960, 17400, 10960), EDGE(17550, 14780, 17550, 14780),
    FLOORS(-9000, 0, 0), FLOORS(-9000, 200, 0), FLOORS(-9000, 400, 0), { UPRIGHT(-9000, 700, -8000, 700, 12000, 12900), 0, NULL }, QUAD(-4700, 21690, 10710, -1500, 21690, 10710, -1500, 20000, 10710, -4700, 20000, 10710),
    { UPRIGHT(430, 18263, 1028, 16781, 10955, 14795), PASSAGE_DOORWAY, "cathy42,76" }, { UPRIGHT(-4700, 21700, -1500, 21700, 10700, 15000), FORGE_DOORWAY, "cathy44,80" },
    { UPRIGHT(-416, 22344, -416, 21064, 3606, 4886), 105, "cathy45,110" }, { UPRIGHT(5983, 18504, 5983, 17224, 3606, 4886), 106, "cathy41,107" }
};
enum { SLIT_NEAR = 25, SLIT_FAR, BESIDE, ROW };
static const Piece4 forge_piece[] =
{
    QUAD(-4700, 21710, 10710, -1500, 21710, 10710, -1500, 23000, 10710, -4700, 23000, 10710), FLOORS(0, 0, 0), FLOORS(0, 200, 0), FLOORS(0, 400, 0), FLOORS(0, 600, 0),
    /* the arch's two rims, 25 apart, and a wall 40 from the second */
    [SLIT_NEAR] = { UPRIGHT(4000, 30000, 3980, 30040, 13000, 13500), 0, NULL }, [SLIT_FAR] = { UPRIGHT(4025, 30000, 4025, 31000, 13000, 13500), 0, NULL },
    [BESIDE] = { UPRIGHT(4065, 30000, 4500, 30000, 13000, 13500), 0, NULL },
    /* three corners in a row, 20 apart */
    [ROW] = { UPRIGHT(5000, 32000, 5100, 32500, 13000, 13500), 0, NULL }, { UPRIGHT(5020, 32000, 5200, 32500, 13000, 13500), 0, NULL }, { UPRIGHT(5040, 32000, 5300, 32500, 13000, 13500), 0, NULL },
    { UPRIGHT(-1500, 21700, -4700, 21700, 10700, 15000), 80, "cathy43,79" }
};
static const Piece4 one_piece[] = { FLOOR(0, 0, 0) };

/* April's room has three of the scene's objects, and February's has the others. The scripts name them by April's numbers */
static const SmallObject start_object[] = { { "raziel", 1, 3300, { -1000, 17000, 10960 }, 0 } };
static const SmallObject forge_object[] = { { "raziel", 1, 3585, { 1, 2, 3 }, 0 }, { "campath", 2, 3589, { 4, 5, 6 }, 1 }, { "msound", 0, 3586, { 7, 8, 9 }, 0 } };
static const SmallObject february_object[] = { { "hostfor", 0, 41, { 10, 20, 30 }, 0 }, { "marker", 1, 42, { 40, 50, 60 }, 0 }, { "campath", 1, 43, { 70, 80, 90 }, 1 } };
static const SmallObject bell_object[] = { { "wallcr", 1, 54, { 0 }, 0 }, { "bellsc", 1, 56, { 0 }, 0 } };
static const ForgeIds old_ids = { 3587, 3588, 3589, 3590 }, new_ids = { 6678, 6679, 6676, 6680 };
enum { SOURCE_ID = 6677, BELL_ID = 6692 };

/* the bell in cathy40: its sound marker, and the two files of its sfx */
enum { BELL_SFX = 77, OTHER_SFX = 78, WAVE = 8 };
static Bank sounds[FILES];

/* The wall falls when he strikes the bell. The stroke is from the seventh statement to the twelfth, and the others are filler */
static void make_stroke(Drm *d)
{
    static const short struck[] = { IF, OBJ(0), ATTR(ATTR_ATTACKED), NUM(1), AND, ENDIF };
    static const short stroke[] =
    {
        DO, TIMER(2), OBJ(1), ATTR(ATTR_INTRO), NUM(1), SET, TIMER(3), TIMER(4), TIMER(5), TIMER(6), GAME, ATTR(ATTR_PAD_SHOCK), 9, 8, 7, 6, END,
        SOUND(0, 0, ATTR_START), END, TIMER(7), SOUND(0, 1, ATTR_START), END, SOUND(0, 0, ATTR_STOP), END, SOUND(0, 1, ATTR_STOP), END, DONE
    };
    long ev = add_event(d, 1), unit = g32(d, L_UNIT_ID);

    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 56);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 54);
    add_action(d, ev, struck, COUNT(struck), stroke, COUNT(stroke), NULL);
}

static void make_sounds(void)
{
    /* two sounds: the kind, the count of sfx, the settings, and the sfx */
    static const unsigned char data[] = { 0xBE, 0xEF, 2, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, BELL_SFX, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, BELL_SFX, 0 };
    Drm *d = &level[CATHY40];
    long marker = append(d, SFXMKR_SIZE), sound = append(d, sizeof(data));
    Bank *b = &sounds[CATHY40];
    int i;

    memcpy(d->body + sound, data, sizeof(data));
    point_at(d, marker, sound);
    p32(d, marker + 4, 55);
    p32(d, L_SOUNDS, 1);
    point_at(d, L_SOUNDS + 4, marker);

    for (i = 0; i < FILES; i++)
    {
        free(sounds[i].snf);
        free(sounds[i].smf);
        sounds[i] = (Bank){ 0 };
    }

    /* a header, the count, and the IDs. Then a header, and for each sfx its ID, the size of its wave at 0x14, and the wave */
    b->snfSize = 0x14 + 3 * 2;
    b->snf = (unsigned char *)calloc(1, (size_t)b->snfSize);
    b->snf[0x0A] = 2;
    b->snf[0x14] = OTHER_SFX;
    b->snf[0x16] = BELL_SFX;
    b->smfSize = 0x10 + 2 * (0x18 + WAVE);
    b->smf = (unsigned char *)calloc(1, (size_t)b->smfSize);
    b->smf[0x08] = 2;

    for (i = 0; i < 2; i++)
    {
        unsigned char *own = b->smf + 0x10 + i * (0x18 + WAVE);

        own[0] = (i == 0) ? OTHER_SFX : BELL_SFX;
        own[0x14] = WAVE;
        memset(own + 0x18, 0x40 + i, WAVE);
    }
}

static const SmallRoom plan[FILES] =
{
    [CATHY42] = { "cathy42", 0, tower_piece, COUNT(tower_piece), NULL, 0, 2, 0 },
    [CATHY43] = { "cathy43", 0, passage_piece, COUNT(passage_piece), start_object, 1, 0, 0 },
    [CATHY44] = { "cathy44", 0, forge_piece, COUNT(forge_piece), forge_object, COUNT(forge_object), 0, 0 },
    [CATHY40] = { "cathy40", 0, one_piece, 1, bell_object, COUNT(bell_object), 0, 0 },
    [FEBRUARY_CATHY44] = { "cathy44", 0, one_piece, 1, february_object, COUNT(february_object), 0, 0 }
};

#define OWN_WORD        (100 * BLOCK_W + 479)   /* no picture is there */
#define DRAW_CODE       52      /* the byte after a corner's colour: how it is drawn */
#define OWN_ORDER       (-30)   /* a face of the tower that is drawn over nearer ones */
#define LOW_ORDER(i)    (((i) % 3 == 0) ? 0 : -20 - (i) % 8)    /* of face `i` of the passage */
#define OLD_NORMAL      1       /* a normal of the spectral realm that differs from all of cathy43's */

/* These corners of cathy43 move in the spectral realm: one at the doorway, two at the forge, and two far behind the bars. The last one is in a wall,
 * and the others are in floors */
enum { MOVES_ON = 4 };      /* from this one on */
static const short moving[][7] =
{
    { 7, 8, 9, 0, RIM_X(16900), 16900, 10960 }, { 4, 5, 6, FORGE_FLOOR * 4, -4700, 21690, 10710 },
    { 3, 2, 1, FORGE_FLOOR * 4 + 2, -1500, 20000, 10710 }, { 1, 2, 3, FAR_FLOOR * 4, -9000, 0, 0 }, { 1, 2, 3, FAR_WALL * 4, -9000, 700, 12000 }, { 0, 0, 0, -1, 0, 0, 0 }
};

/* bellsc is an object. Its first model has a texture entry of 16 bytes for each of its pictures, and one that nobody needs */
static void make_bell(void)
{
    enum { ENTRIES = 3, OBJECT_ENTRY = 16 };
    Drm *d = &level[BELL];
    unsigned short *block = (unsigned short *)(room[BELL].image + CRM_HEADER);
    long list, model, entry;
    int i, k, n = 0;

    append(d, 0x40);
    list = append(d, 4);
    model = append(d, 0x40);
    entry = append(d, ENTRIES * OBJECT_ENTRY);
    point_at(d, 0x0C, list);
    point_at(d, list, model);
    point_at(d, model + 0x30, entry);
    point_at(d, model + 0x34, entry + ENTRIES * OBJECT_ENTRY);

    for (i = 0; i < COUNT(moves); i++)
    {
        Picture p = { moves[i].x, moves[i].y, 64, 64, 0, moves[i].clutX, moves[i].clutY, 0 };

        if (!(moves[i].of & (1 << BELL)))
        {
            continue;
        }

        put_picture(d->body + entry + n++ * OBJECT_ENTRY, &p, 64);

        for (k = 0; k < 16 * 64; k++)
        {
            block[(p.y + k / 16) * BLOCK_W + p.x + k % 16] = (unsigned short)((i & 15) * 0x1111);
        }

        block[p.clutY * BLOCK_W + p.clutX + (i & 15)] = (unsigned short)colour_of(i);
    }

    CHECK(n == ENTRIES - 1);
    put_picture(d->body + entry + n * OBJECT_ENTRY, &(Picture){ 0, 128, 64, 64, 0, 0, 200, 0 }, 64);
}

static void make_rooms(void)
{
    static const Picture beside = { 48, 100, 64, 64, 0, 400, 199, 0 };      /* in the column of the first picture */
    static const short picture[5][2] = { { STONE }, { DARK_STONE }, { WEB }, { THIN_WEB }, { HOLES } };
    Drm *tower = &level[CATHY42], *d = &level[CATHY43];
    long list, normals, i;

    empty_rooms(&sound_forge_route);
    list = append(d, sizeof(moving));
    normals = append(d, g32(d, T(d) + T_NUMFACES) * 2);
    point_at(d, T(d) + T_MORPHDIFF, list);
    point_at(d, T(d) + T_MORPHNORMALS, normals);

    for (i = 0; i < COUNT(moving) * 7; i++)
    {
        p16(d, list + i * 2, moving[i / 7][i % 7]);
    }

    for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        p16(d, normals + i * 2, OLD_NORMAL);
        p16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + 8, 2);
    }

    for (i = 0; i < WALL_PIECES * 4; i++)
    {
        tower->body[ptr(tower, T(tower) + T_VERTICES) + i * VERTEX_SIZE + 11] = DRAW_CODE;
    }

    put_picture(entry_at(tower, 0), &beside, 64);

    for (i = 0; i < COUNT(picture); i++)
    {
        Picture p = { picture[i][0], picture[i][1], 64, 64, 0, 400, (short)(200 + i), 0 };

        put_picture(entry_at(tower, SHOWN + i), &p, 64);
    }

    for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        d->body[ptr(d, T(d) + T_FACES) + i * FACE_SIZE + FIELD(TFace, sortPush)] = (unsigned char)LOW_ORDER(i);
    }

    tower->body[face_of(tower, &tower_piece[SHOWN], 0) + FIELD(TFace, sortPush)] = OWN_ORDER;
    paint(CATHY43, 0);
    paint(CATHY44, 0);
    make_bell();
    room[BELL].level = &level[BELL];        /* as uncut_routes.c does it */
    room[BELL].object = 1;
    room[BELL].some = 1;
    p32(tower, offsetof(Level, fogFar), 3000 << 16 | 7000);
    p32(tower, offsetof(Level, specturalColorR), 0x332211);
    p32(&level[CATHY44], offsetof(Level, fogFar), 8500 << 16 | 12000);
    make_stroke(&level[CATHY40]);
    make_sounds();
    p32(&level[CATHY44], L_UNIT_FLAGS, 2);
    add_object_name(d, "force");            /* the disc does not have April's objects */
    add_forge(&level[CATHY44], &old_ids, 17);

    for (i = 0; i < FILES; i++)     /* the block of each room has a word of its own */
    {
        ((unsigned short *)(room[i].image + CRM_HEADER))[OWN_WORD] = (unsigned short)(1000 + i);
    }
}

static int in_box(const int at[3], const short low[3], const short high[3])
{
    int k, in = 1;

    for (k = 0; k < 3; k++)
    {
        in = in && (at[k] >= low[k]) && (at[k] <= high[k]);
    }

    return in;
}

/* --- new faces --- */

#define MOST_FACES      64

typedef struct
{
    int at[MOST_FACES][3][3];
    long face[MOST_FACES];
    int faces;
} Sheet;

/* the faces from `first` on whose corners are all in one of the boxes a and b, with `least` or more of them in a */
static Sheet sheet_of(Drm *d, long first, const short a[2][3], const short b[2][3], int least)
{
    Sheet s = { .faces = 0 };
    long i;
    int k;

    for (i = first; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        int inA = 0, all = 1, at[3][3];

        for (k = 0; k < 3; k++)
        {
            corner(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE, k, at[k]);
            inA += in_box(at[k], a[0], a[1]);
            all = all && (in_box(at[k], a[0], a[1]) || in_box(at[k], b[0], b[1]));
        }

        if (all && (inA >= least) && !(g16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + 6) & 0xC0))
        {
            CHECK(s.faces < MOST_FACES);
            memcpy(s.at[s.faces], at, sizeof(at));
            s.face[s.faces++] = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        }
    }

    return s;
}

/* Two faces that meet have the edge in opposite directions, so no gap is between them, and both are seen from the same side. How many
 * edges have no other face: the outline */
static int outline_of(const Sheet *s)
{
    int alone = 0, i, j, k, n;

    for (i = 0; i < s->faces * 3; i++)
    {
        const int *from = s->at[i / 3][i % 3], *to = s->at[i / 3][(i + 1) % 3];

        for (j = 0, n = 0; j < s->faces * 3; j++)
        {
            k = (j + 1) % 3;
            n += (memcmp(from, s->at[j / 3][k], sizeof(s->at[0][0])) == 0) && (memcmp(to, s->at[j / 3][j % 3], sizeof(s->at[0][0])) == 0);
            CHECK((i == j) || (memcmp(from, s->at[j / 3][j % 3], sizeof(s->at[0][0])) != 0) || (memcmp(to, s->at[j / 3][k], sizeof(s->at[0][0])) != 0));
        }

        CHECK(n < 2);
        alone += (n == 0);
    }

    return alone;
}

/* axis `k` of the direction that the face looks to */
static long looks_to(int at[3][3], int k)
{
    int a = (k + 1) % 3, b = (k + 2) % 3;

    return (long)(at[1][a] - at[0][a]) * (at[2][b] - at[0][b]) - (long)(at[1][b] - at[0][b]) * (at[2][a] - at[0][a]);
}

/* the face looks to where its normal does. Returns the square of twice its area */
static double check_direction(Drm *d, long face, int at[3][3])
{
    long normal = ptr(d, T(d) + T_NORMALS) + abs(g16(d, face + 8)) * 6;
    double length = 0;
    int k;

    for (k = 0; k < 3; k++)
    {
        length += (double)looks_to(at, k) * looks_to(at, k);
    }

    for (k = 0; k < 3; k++)
    {
        int is = (k == 0) ? (short)(g16(d, normal) << 3) >> 3 : g16(d, normal + k * 2);

        is = (g16(d, face + 8) < 0) ? -is : is;
        CHECK((abs(is - (int)(looks_to(at, k) / sqrt(length) * 4096)) <= 2) || (abs(is) == 4096));
    }

    return length;
}

/* it also shows picture (x, y) with row 63 at the lower edge */
static void check_face(Drm *d, long face, int at[3][3], int x, int y)
{
    const unsigned char *entry = entry_of_face(d, face);
    double length = check_direction(d, face, at);
    int k, low = 0;
    Tex t;

    for (k = 0; k < 3; k++)
    {
        low = (at[k][2] < at[low][2]) ? k : low;
    }

    read_tex(entry, &t);
    CHECK((t.x0 == x) && (t.y0 == y) && (t.y1 == y + 63));
    CHECK((abs(looks_to(at, 2)) > 0.5 * sqrt(length)) || (entry[low * 4 + 1] == (y + 63)));
}

static const short wall_box[2][3] = { { -6100, -3100, 2600 }, { -5800, -1700, 3800 } };
static const short door_box[2][3] = { { -6813, -3321, 2560 }, { -6215, -1839, 3850 } };
static const short arch_box[2][3] = { { 430, 16781, 12240 }, { 1028, 18263, 14795 } };

static void check_doorway(Drm *d)
{
    long face = signal_face(d, TOWER_DOORWAY), portal = ptr(d, T(d) + T_PORTALS) + 4 + PORTAL_SIZE;
    int at[3][3], i, k, seen[4] = { 0 };

    for (i = 0; i < 2; i++)
    {
        for (k = 0; k < 3; k++)
        {
            corner(d, face + i * FACE_SIZE, k, at[k]);
            CHECK(((at[k][0] == -6813) && (at[k][1] == -1839)) || ((at[k][0] == -6215) && (at[k][1] == -3321)));
            CHECK((at[k][2] == 2560) || (at[k][2] == 6400));
            seen[(at[k][0] == -6813) + 2 * (at[k][2] == 6400)] = 1;
        }

        CHECK((looks_to(at, 0) > 0) && (looks_to(at, 1) > 0));
    }

    CHECK(seen[0] && seen[1] && seen[2] && seen[3] && (g32(d, portal + 0x10) == TOWER_DOORWAY));
    CHECK((g16(d, portal + 0x18) == -6813) && (g16(d, portal + 0x1A) == -3321) && (g16(d, portal + 0x1C) == 2560) && (g16(d, portal + 0x24) == 6400));
}

static void test_opening(void)
{
    const long old = COUNT(tower_piece) * 2;
    Drm *d = &level[CATHY42];
    Sheet s;
    int i, k, low = 0, high = 0, shared = 0, stone = 0;
    Tex t;

    make_rooms();
    CHECK((change_rooms(level, room, sounds) == NULL) && !d->bad && !level[CATHY43].bad && !level[CATHY44].bad);

    scenario = "the wall is open";
    CHECK(faces_in(d, wall_box[0], wall_box[1]) == 0);

    scenario = "a passage without a gap goes from the hole to the doorway";
    s = sheet_of(d, old, wall_box, door_box, 1);
    CHECK((s.faces == 18) && (outline_of(&s) == 10 + 8));       /* round the hole and round the doorway */

    for (i = 0; i < s.faces; i++)
    {
        int floor = 1, roof = 1;

        for (k = 0; k < 3; k++)
        {
            floor = floor && (s.at[i][k][2] <= 2600);
            roof = roof && (s.at[i][k][2] >= 3799);

            if (in_box(s.at[i][k], wall_box[0], wall_box[1]))   /* a corner of the wall that moves in the spectral realm takes the passage along */
            {
                CHECK((g16(d, s.face[i] + k * 2) & 0xFFFF) < WALL_PIECES * 4);
                shared++;
            }
        }

        if (floor)
        {
            read_tex(entry_of_face(d, s.face[i]), &t);
            stone += (t.x0 == 48) && (t.y0 == 192);
        }
        else if (!roof)
        {
            int upper = (s.at[i][0][2] + s.at[i][1][2] + s.at[i][2][2] > 3 * 3200);

            check_face(d, s.face[i], s.at[i], upper ? 208 : 192, upper ? 64 : 192);
        }

        low += floor;
        high += roof;
        CHECK((!floor || (looks_to(s.at[i], 2) > 0)) && (!roof || (looks_to(s.at[i], 2) < 0)));
    }

    CHECK((low == 5) && (high == 5) && (shared > 0) && (stone == 3));

    scenario = "its corners are drawn as the wall's";

    for (i = 0; i < 8; i++)
    {
        CHECK(d->body[ptr(d, T(d) + T_VERTICES) + (COUNT(tower_piece) * 4 + 4 + i) * VERTEX_SIZE + 11] == DRAW_CODE);
    }

    scenario = "the tower's doorway has the shape of cathy43's, and looks into the tower";
    check_doorway(d);

    scenario = "both sides of the doorway lead to each other, and nothing else is behind cathy43";
    CHECK(leads(d, TOWER_DOORWAY, "cathy43,78") && leads(&level[CATHY43], PASSAGE_DOORWAY, "cathy42,76") && leads(&level[CATHY43], FORGE_DOORWAY, "cathy44,80"));
    CHECK((signal_face(&level[CATHY43], 105) == 0) && (signal_face(&level[CATHY43], 106) == 0) && leads(d, 75, "cathy40,77"));
}

static void test_arch(void)
{
    static const short none[2][3] = { { 1, 1, 1 }, { 0, 0, 0 } };
    Drm *d = &level[CATHY43];
    Sheet s = sheet_of(d, COUNT(passage_piece) * 2, arch_box, none, 3);
    int i, k, right;

    scenario = "a wall without a gap closes cathy43 above the passage, up to its edge";
    CHECK((s.faces == 30) && (outline_of(&s) == 2 + 7 * 2 + 2));

    for (i = 0; i < s.faces; i++)
    {
        CHECK((looks_to(s.at[i], 0) < 0) && (looks_to(s.at[i], 1) < 0));       /* it is seen from the bars */
        check_face(d, s.face[i], s.at[i], (i < 12) ? 32 : (i < 20) ? 192 : 256, (i < 12) ? 128 : 0);

        for (k = 1, right = 0; k < 3; k++)
        {
            right = (s.at[i][k][1] < s.at[i][right][1]) ? k : right;
        }

        CHECK(entry_of_face(d, s.face[i])[right * 4] % 64 == 63);        /* the picture is not mirrored: its right side is at the lowest y */

        for (k = 0; k < 3; k++)
        {
            CHECK((s.at[i][k][1] != 17550) || (s.at[i][k][2] == 14780) || (s.at[i][k][0] == RIM_X(17550)));
        }
    }
}

/* The game finds the new faces: the last leaf of the group holds them, and a node leads to it */
static void check_leaf(Drm *d, long first, int faces)
{
    long tree = ptr(d, T(d) + T_TREES), leaf, node, i;
    int box[6], at[3], k, found = 0;

    for (leaf = ptr(d, tree + 4); (leaf < ptr(d, tree + 8)) && (ptr(d, leaf + 8) != ptr(d, T(d) + T_FACES) + first * FACE_SIZE); leaf += LEAF_SIZE)
    {
    }

    CHECK((leaf < ptr(d, tree + 8)) && (g16(d, leaf + 0xC) == faces));

    for (i = 0; i < faces * 3; i++)
    {
        corner(d, ptr(d, leaf + 8) + i / 3 * FACE_SIZE, (int)(i % 3), at);

        for (k = 0; k < 3; k++)
        {
            box[k] = ((i == 0) || (at[k] < box[k])) ? at[k] : box[k];
            box[3 + k] = ((i == 0) || (at[k] > box[3 + k])) ? at[k] : box[3 + k];
        }
    }

    for (k = 0; k < 6; k++)
    {
        CHECK(g16(d, leaf + 0x10 + k * 2) == box[k]);
    }

    for (node = ptr(d, tree); node < ptr(d, tree + 4); node += NODE_SIZE)
    {
        found += (ptr(d, node + 0x14) == leaf) + (ptr(d, node + 0x18) == leaf);
    }

    CHECK(found == 1);
}

static void test_copy(void)
{
    static const short low[3] = { -8000, -3700, 2560 }, high[3] = { -6150, -1000, 6500 };
    static const struct { const char *name; int piece, normal; } face[] =
    {
        { "one at the doorway stands still", 0, 2 }, { "a wall far away moves on", FAR_WALL, OLD_NORMAL }, { "one at the forge stands still", FORGE_FLOOR, 2 }, { "a floor far away stands still", FAR_FLOOR, 2 },
        { "one without such corners stays as it is", FAR_FLOOR + 1, OLD_NORMAL }
    };
    Drm *d = &level[CATHY43];
    long list = ptr(d, T(d) + T_MORPHDIFF);
    int i, k;

    scenario = "the game finds the new faces in both rooms";
    check_leaf(&level[CATHY42], COUNT(tower_piece) * 2 + 2, 18);        /* after the doorway's */
    check_leaf(d, COUNT(passage_piece) * 2, 30);

    scenario = "the tower has the passage up to the bars, and not what is behind them";
    CHECK(faces_in(&level[CATHY42], low, high) == (TOP_PIECE + 1) * 2 + 30);
    CHECK(g32(&level[CATHY42], T(&level[CATHY42]) + T_NUMTREES) == plan[CATHY42].groups + 2);     /* a save has a record of each */

    scenario = "the floor and the corners near the two doorways do not move in the spectral realm";

    for (i = 0; i < COUNT(moving) - 1; i++)
    {
        for (k = 0; k < 3; k++)
        {
            CHECK(g16(d, list + i * MORPH_SIZE + k * 2) == ((i >= MOVES_ON) ? moving[i][k] : 0));
        }
    }

    for (i = 0; i < COUNT(face); i++)
    {
        long at = (face_of(d, &passage_piece[face[i].piece], 0) - ptr(d, T(d) + T_FACES)) / FACE_SIZE;

        scenario = face[i].name;
        CHECK(g16(d, ptr(d, T(d) + T_MORPHNORMALS) + at * 2) == face[i].normal);
    }
}

static void test_order(void)
{
    Drm *d = &level[CATHY43], *tower = &level[CATHY42];
    int kept = 0;
    long i;

    scenario = "the cave is drawn where it is: not over the forge or his feet, and a near wall does not vanish";

    for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        const long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        CHECK(push_of(d, face) == (is_drawn(d, face) ? 0 : LOW_ORDER(i)));
        kept += !is_drawn(d, face) && (LOW_ORDER(i) != 0);
    }

    CHECK(kept > 0);        /* a face that is not drawn keeps its value */

    scenario = "so is the part of it that the tower has, and the tower's own faces keep their order";

    for (i = 0; i < g32(tower, T(tower) + T_NUMFACES); i++)
    {
        const long face = ptr(tower, T(tower) + T_FACES) + i * FACE_SIZE;

        CHECK(push_of(tower, face) == ((face == face_of(tower, &tower_piece[SHOWN], 0)) ? OWN_ORDER : 0));
    }
}

static void test_light(void)
{
    Drm *d = &level[CATHY43];
    int far[6], door[6], wall[6], behind[6], forge[6];

    scenario = "cathy43 is half as bright, and nothing in it is black in the spectral realm";
    get_light(d, FAR_FLOOR * 4 + 16, far);
    CHECK((far[0] == (unsigned char)(CATHY43 * 10 + FAR_FLOOR * 4 + 16) / 2) && (far[1] == (200 - FAR_FLOOR * 4 - 16) / 2));
    CHECK((far[3] == 2) && (far[4] == 8) && (far[5] == 8));

    scenario = "the light goes on over both doorways";
    get_light(d, 0, door);
    get_light(&level[CATHY42], 4 * 4 + 2, wall);        /* the highest corner of the hole gives the passage its light */
    CHECK(memcmp(door, wall, sizeof(door)) == 0);
    get_light(d, FORGE_FLOOR * 4, behind);
    get_light(&level[CATHY44], 0, forge);
    CHECK(memcmp(behind, forge, sizeof(forge)) == 0);

    scenario = "the passage has the tower's fog, and from the forge's doorway he sees its end";
    CHECK((g32(d, offsetof(Level, fogFar)) == (3000 << 16 | 7000)) && (g32(&level[CATHY44], offsetof(Level, fogFar)) == (8500 << 16 | 12000)));

    scenario = "behind the fog of both is the tower's colour in the spectral realm";
    CHECK((g32(d, offsetof(Level, specturalColorR)) == 0x332211) && (g32(&level[CATHY44], offsetof(Level, specturalColorR)) == 0x332211));
}

static void test_forge(void)
{
    static const struct { const char *name; int num, x, y, z; } object[] =
    {
        { "raziel", 1, 1, 2, 3 }, { "campath", 2, 4, 5, 6 }, { "msound", 0, 7, 8, 9 }, { "marker", 1, 40, 50, 11117 }, { "campath", 1, 70, 80, 90 }, { "hostfor", 0, 10, 20, 30 }
    };
    Drm *d = &level[CATHY44];
    int i;

    scenario = "the forge has the objects of both prototypes, with new UniqueIDs";
    CHECK(g32(d, T(d) + 0x08) == COUNT(object));

    for (i = 0; i < COUNT(object); i++)
    {
        long it = find_intro(d, object[i].name, object[i].num);

        CHECK((it != 0) && (g32(d, it + 0x14) == 6675 + i) && (g16(d, it + 0x20) == object[i].x) && (g16(d, it + 0x22) == object[i].y) && (g16(d, it + 0x24) == object[i].z));
    }

    CHECK(has_object(d, "hostfor") && has_object(d, "msound") && !has_object(&level[CATHY43], "force"));
    CHECK(g32(&level[CATHY43], find_intro(&level[CATHY43], "raziel", 1) + 0x14) == 6681);

    scenario = "it plays the forges' music, with the sounds of its area";
    CHECK((g32(d, L_UNIT_FLAGS) == 0x102) && (strcmp(sound_forge_route.file[CATHY44].music, "wc") == 0));
    check_forge(d, &new_ids, 17, 1);

    scenario = "February's bell comes into the forge, with the first pictures of the list";
    CHECK((bell_hall == d) && (bell_room == &level[FEBRUARY_CATHY44]) && (bell_pictures == moves));
}

/* the frames that the script waits, from word `from` to `to` */
static int waits(const short *w, int from, int to)
{
    static const short timer[] = { GAME, ATTR(ATTR_TIMER) };
    int sum = 0, i;

    for (i = from; ((i = find_statement(w, to, i, timer, COUNT(timer))) >= 0) && (i < to); i++)
    {
        sum += w[i + 3];
    }

    return sum;
}

static void test_strike(void)
{
    Drm *d = &level[CATHY44];
    const Bank *b = &sounds[CATHY44];
    long marker = ptr(d, L_SOUNDS + 4);
    short w[256];
    int n, lunge, strike, ring;

    scenario = "after the lunge he strikes with msound's clip, and the bell rings when the arm is in front";
    n = words_of(d, -1, E_ACTIONS, 0, w, COUNT(w));
    lunge = AFTER(PLAYER, ATTR(ATTR_ENABLEABILITY));
    strike = find_statement(w, n, lunge, (const short[]){ PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE) }, 5);
    ring = AFTER(CALL(ANY));
    CHECK((strike > lunge) && (named(d, -1, w[strike + 6]) == SOURCE_ID));
    CHECK((named(d, -1, w[ring + 1]) == -2) && (waits(w, strike, ring) == 24) && (waits(w, lunge, strike) >= 50));
    strike = find_statement(w, n, strike + 1, (const short[]){ PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START) }, 5);
    CHECK((strike > 0) && (strike < ring));

    scenario = "the strike and its ring take the scene's last wait, and no longer";
    CHECK(waits(w, lunge, n) == 150);

    scenario = "a later strike rings it too, 24 frames after its start";
    n = words_of(d, 2, E_CONDITIONS, 0, w, COUNT(w));
    CHECK(named(d, 2, w[AFTER(OBJ(ANY), ATTR(ATTR_INTERACTED), NUM(1), AND) + 1]) == SOURCE_ID);
    n = words_of(d, 2, E_ACTIONS, 0, w, COUNT(w));
    ring = AFTER(CALL(ANY));
    CHECK((named(d, 2, w[ring + 1]) == -2) && (waits(w, 0, ring) == 24 - 5));

    scenario = "it rings as the bell in cathy40 does, and no wall falls";
    n = words_of(d, -2, E_ACTIONS, 0, w, COUNT(w));
    CHECK((w[0] == 8) && (w[n - 1] == DONE) && (waits(w, 0, n) == 7) && (n < 60) && (ptr(d, ptr(d, find_event(d, -2) + E_CONDITIONS)) == 0));
    AFTER(GAME, ATTR(ATTR_PAD_SHOCK), 9, 8, 7, 6, END);
    ring = AFTER(OBJ(ANY), ATTR(ATTR_SOUND), 1, ATTR(ATTR_START));
    CHECK((named(d, -2, w[ring + 1]) == BELL_ID) && (AFTER(OBJ(ANY), ATTR(ATTR_SOUND), 0, ATTR(ATTR_START)) < ring) && (AFTER(OBJ(ANY), ATTR(ATTR_SOUND), 0, ATTR(ATTR_STOP)) > ring) && (AFTER(OBJ(ANY), ATTR(ATTR_SOUND), 1, ATTR(ATTR_STOP)) > ring));

    scenario = "the forge has the bell's sound marker, and its sfx and no other";
    CHECK((g32(d, L_SOUNDS) == 1) && (g32(d, marker + 4) == BELL_ID) && (d->body[ptr(d, marker)] == 0xBE) && (d->body[ptr(d, marker) + 2] == 2));
    CHECK((abs(g16(d, marker + 0x14) + 3109) < 200) && (abs(g16(d, marker + 0x16) - 29531) < 200));
    CHECK((b->snf[0x0A] == 1) && (b->snf[0x14] == BELL_SFX) && (b->smf[0x08] == 1) && (b->smf[0x10] == BELL_SFX) && (b->smfSize == 0x10 + 0x18 + WAVE) && (b->smf[0x28] == 0x41));
}

static void test_slit(void)
{
    static const Piece4 now = { UPRIGHT(4025, 30000, 3980, 30040, 13000, 13500), 0, NULL };
    Drm *d = &level[CATHY44];
    int at[3][3], k;
    long face;
    long near = SLIT_NEAR * 4, far = SLIT_FAR * 4, other = BESIDE * 4, vertices = ptr(d, T(d) + T_VERTICES);

    scenario = "the two rims of the arch meet";
    CHECK((g16(d, vertices + near * VERTEX_SIZE) == 4025) && (g16(d, vertices + (near + 3) * VERTEX_SIZE) == 4025) && (g16(d, vertices + far * VERTEX_SIZE) == 4025));

    scenario = "the face looks to where it stands now";
    face = face_of(d, &now, 0);

    for (k = 0; k < 3; k++)
    {
        corner(d, face, k, at[k]);
    }

    check_direction(d, face, at);

    scenario = "a corner moves one time, so it never goes further than the slit is wide";
    CHECK(g16(d, vertices + ROW * 4 * VERTEX_SIZE) == 5020);

    scenario = "a corner that is further away stays";
    CHECK((g16(d, vertices + (near + 1) * VERTEX_SIZE) == 3980) && (g16(d, vertices + other * VERTEX_SIZE) == 4065) && (g16(d, vertices + (far + 1) * VERTEX_SIZE) == 4025));
}

static void test_pictures(void)
{
    int i;

    test_blocks();

    scenario = "the two new blocks start as the tower's";

    for (i = CATHY43; i <= CATHY44; i++)
    {
        CHECK(((unsigned short *)(room[i].image + CRM_HEADER))[OWN_WORD] == 1000 + CATHY42);
    }
}

/* --- rooms that are not as expected --- */

static void smaller_wall(void) { move_corner(CATHY42, 0, -5000); }
static void other_wall(void) { move_corner(CATHY42, 1, -5890); }        /* the tile beside it keeps the old one */
static void wall_with_hole(void) { p16(&level[CATHY42], ptr(&level[CATHY42], T(&level[CATHY42]) + T_VERTICES) + 6 * VERTEX_SIZE, -5000); }     /* the tiles beside it keep the corner */
static void narrow_rim(void) { move_corner(CATHY43, TOP_PIECE, 100); p16(&level[CATHY43], ptr(&level[CATHY43], T(&level[CATHY43]) + T_VERTICES) + (TOP_PIECE * 4 + 1) * VERTEX_SIZE, 100); }
static void odd_rim(void) { move_corner(CATHY43, FAR_FLOOR, 700); p16(&level[CATHY43], ptr(&level[CATHY43], T(&level[CATHY43]) + T_VERTICES) + FAR_FLOOR * 4 * VERTEX_SIZE + 2, 17000); p16(&level[CATHY43], ptr(&level[CATHY43], T(&level[CATHY43]) + T_VERTICES) + FAR_FLOOR * 4 * VERTEX_SIZE + 4, 12000); }
static void no_stone(void) { entry_at(&level[CATHY42], SHOWN)[1] = 5; entry_at(&level[CATHY42], SHOWN)[5] = 5; entry_at(&level[CATHY42], SHOWN)[9] = 5; }
static void no_passage(void) { other_number(CATHY43, PASSAGE_DOORWAY); }
static void no_side_way(void) { other_number(CATHY43, 105); }
static void no_forge_doorway(void) { p32(&level[CATHY43], ptr(&level[CATHY43], T(&level[CATHY43]) + T_PORTALS) + 4 + PORTAL_SIZE + 0x10, 99); }     /* the second portal */
static void dark_forge(void) { cut_pointer(&level[CATHY44], T(&level[CATHY44]) + T_MORPHCOLOR); }
static void no_marker(void) { rename_object(FEBRUARY_CATHY44, "marker", 1); }
static void no_host(void) { rename_object(FEBRUARY_CATHY44, "hostfor", 0); }
static void no_source(void) { rename_object(CATHY44, "msound", 0); }
static void one_more(void) { put_intro(&level[CATHY44], grow_intros(&level[CATHY44], 1) + 3 * INTRO_SIZE, "soul", 1, 9, start_object[0].at); }
static void no_scene(void) { p16(&level[CATHY44], find_event(&level[CATHY44], -1), 7); }
/* each piece from the slit on is 100 from the one before it */
static void no_slit(void)
{
    long v = ptr(&level[CATHY44], T(&level[CATHY44]) + T_VERTICES) + SLIT_NEAR * 4 * VERTEX_SIZE;
    int i;

    for (i = 0; i < (ROW + 3 - SLIT_NEAR) * 4; i++)
    {
        p16(&level[CATHY44], v + i * VERTEX_SIZE, 6000 + i / 4 * 100);
    }
}
static void other_bell(void) { bell_fits = 0; }
static void silent_bell(void) { p32(&level[CATHY40], L_SOUNDS, 0); }
static void no_stroke(void) { p16(&level[CATHY40], find_event(&level[CATHY40], 1), 7); }
static void no_bank(void) { sounds[CATHY40].snfSize = 4; }
static void other_picture(void) { entry_at(&level[CATHY44], 1)[2]++; }

static void test_refusals(void)
{
    static const struct { const char *name; void (*spoil)(void); const char *why; } row[] =
    {
        { "a wall with a corner somewhere else", smaller_wall, "wall of cathy42" }, { "a wall with a corner more", other_wall, "wall of cathy42" }, { "a wall with a tile less", wall_with_hole, "wall of cathy42" },
        { "an edge with a corner less", narrow_rim, "wall of cathy42" }, { "an edge with a corner more", odd_rim, "wall of cathy42" }, { "a tower without the floor's picture", no_stone, "wall of cathy42" },
        { "a passage without its doorway", no_passage, "wall of cathy42" }, { "a passage without a doorway that closes", no_side_way, "wall of cathy42" },
        { "a passage without the forge's doorway", no_forge_doorway, "light of cathy43" }, { "a forge without light", dark_forge, "light of cathy43" },
        { "a February room without the marker", no_marker, "contents of cathy44" }, { "a February room without the host", no_host, "contents of cathy44" }, { "a forge without the source of the element", no_source, "contents of cathy44" }, { "a forge with an object more", one_more, "contents of cathy44" },
        { "a forge without the scene", no_scene, "contents of cathy44" }, { "a forge with another picture", other_picture, "textures" }, { "a forge without the slit", no_slit, "arch of cathy44" }, { "a room without the bell", other_bell, "bell of cathy44" },
        { "a cathy40 without the bell's sound marker", silent_bell, "bell of cathy40" }, { "a cathy40 without its sfx", no_bank, "bell of cathy40" }, { "a cathy40 without the bell's stroke", no_stroke, "bell of cathy40" }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        const char *why;

        scenario = row[i].name;
        make_rooms();
        row[i].spoil();
        why = change_rooms(level, room, sounds);
        bell_fits = 1;
        CHECK((why != NULL) && (strstr(why, row[i].why) != NULL));
    }
}

int main(void)
{
    test_opening();
    test_arch();
    test_copy();
    test_order();
    test_light();
    test_forge();
    test_strike();
    test_slit();
    test_pictures();
    test_refusals();
    free_rooms();
    puts("PASS sound forge");

    return 0;
}
