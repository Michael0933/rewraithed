/* uncut_fire_forge.c with invented rooms: the hall of one room round the stand of another
 * one, with no gap in both realms. Also the doorway, the objects, the names and the pictures.
 * The file is included, for its table. */
#include "../../../src/uncut/uncut_fire_forge.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"
#include "../common/way_rooms.h"

/* places in the new room */
#define IN_HALL(x, y, z)    { (x) - 1600, (y) + 9280, (z) + 5600 }
#define IN_FORGE(x, y, z)   { y, -(x), z }

enum { HALL_PICTURES = 18, STAND_PICTURES = 5 };
enum { FRONT, ENTRANCE, OLD_STAND, WALL };              /* the hall's pieces. The rest are walls */
enum { STEP, TOP, BOWL, SKIRT, OLD_FLOOR, TRIGGER, FORGE_PIECES };      /* aluka47's */

/* the hall's floor ends at its own stand, which is lower at the front than aluka47's */
static Piece4 hall_piece[HALL_PICTURES] =
{
    [FRONT] = { { IN_HALL(-560, 5280, -157), IN_HALL(560, 5280, -157), IN_HALL(561, 5520, -78), IN_HALL(-560, 5520, -78) }, 0, NULL },
    [ENTRANCE] = { { IN_HALL(-678, -1280, -160), IN_HALL(679, -1280, -160), IN_HALL(679, 100, -160), IN_HALL(-678, 100, -160) }, 0, NULL },
    [OLD_STAND] = { { IN_HALL(-560, 5680, 80), IN_HALL(560, 5680, 80), IN_HALL(560, 6900, 80), IN_HALL(-560, 6900, 80) }, 0, NULL }
};
static const Piece4 forge_piece[FORGE_PIECES] =
{
    [STEP] = { { IN_FORGE(-560, 5519, -55), IN_FORGE(559, 5520, -55), IN_FORGE(560, 5680, 8), IN_FORGE(-560, 5680, 8) }, 0, NULL },
    [TOP] = { { IN_FORGE(-560, 5680, 80), IN_FORGE(560, 5680, 80), IN_FORGE(560, 6900, 80), IN_FORGE(-560, 6900, 80) }, 0, NULL },
    [BOWL] = { { IN_FORGE(-200, 6300, 262), IN_FORGE(200, 6300, 262), IN_FORGE(200, 6700, 262), IN_FORGE(-200, 6700, 262) }, 0, NULL },
    [SKIRT] = { { IN_FORGE(-560, 5680, 8), IN_FORGE(560, 5680, 8), IN_FORGE(560, 5680, 80), IN_FORGE(-560, 5680, 80) }, 0, NULL },
    [OLD_FLOOR] = { { IN_FORGE(-560, 100, -79), IN_FORGE(560, 100, -79), IN_FORGE(560, 5520, -79), IN_FORGE(-560, 5519, -79) }, 0, NULL },
    [TRIGGER] = { { IN_FORGE(500, 0, 0), IN_FORGE(-500, 0, 0), IN_FORGE(-500, 0, 1000), IN_FORGE(500, 0, 1000) }, 41, "aluka14,9" }
};
static const Piece4 host_piece[] =
{
    FLOOR(-4278, 10360, 5440),
    { { { -4278, 10460, 5440 }, { -2921, 10460, 5440 }, { -2921, 10560, 5440 }, { -4278, 10560, 5440 } }, 0, NULL },
    { { { -4640, 10559, 5360 }, { -2560, 10560, 5360 }, { -2560, 10560, 7440 }, { -4640, 10559, 7440 } }, 26, "huba18,27" }
};

static const SmallObject forge_object[] =
{
    { "portal", 1, 6375, IN_FORGE(850, 648, -81), 0 }, { "healthr", 1, 6376, IN_FORGE(-776, 704, -80), 0 }, { "marker", 1, 6364, IN_FORGE(0, 6116, 0), 1 }
};

static const Piece4 small_piece[] = { FLOOR(0, 0, 0) };

#define MUSIC_ROOM(name)     { name, 0, small_piece, COUNT(small_piece), NULL, 0, 0, 0 }

static const SmallRoom plan[FILES] =
{
    [HALL] = { "huba12", 0, hall_piece, HALL_PICTURES, NULL, 0, 0, 0 },
    [FORGE] = { "aluka47", 0, forge_piece, FORGE_PIECES, forge_object, COUNT(forge_object), 0, 1 },
    [HUBA11] = { "huba11", 0, host_piece, COUNT(host_piece), NULL, 0, 0, 0 },
    [ONLY_MUSIC] = MUSIC_ROOM("fire1"), MUSIC_ROOM("fire2"), MUSIC_ROOM("fire3"), MUSIC_ROOM("fire4"), MUSIC_ROOM("fire5"), MUSIC_ROOM("fire6"), MUSIC_ROOM("fire7"),
    MUSIC_ROOM("fire8"), MUSIC_ROOM("fire9"), MUSIC_ROOM("huba5"), MUSIC_ROOM("huba10")
};

static Bank sounds[FILES];

typedef struct { int piece, corner, by[3]; } Bend;

/* these corners move in the spectral realm. In the hall's own frame, or aluka47's */
static const Bend hall_bend[] = { { FRONT, 0, { 0, -65, 0 } }, { FRONT, 2, { -46, 110, 0 } }, { FRONT, 3, { -50, -70, 0 } }, { OLD_STAND, 0, { -82, -72, 0 } }, { WALL, 2, { 30, 40, 50 } },
    { ENTRANCE, 1, { 9, 9, 9 } }, { ENTRANCE, 2, { 0, 7, 8 } } };
static const Bend forge_bend[] = { { STEP, 0, { 0, 0, -24 } }, { BOWL, 0, { -3, 36, 117 } } };

static void put_bends(Drm *d, const Bend *bend, int bends)
{
    long nf = g32(d, T(d) + T_NUMFACES), at = append(d, (bends + 1) * MORPH_SIZE + 2), normals = append(d, nf * 2), i;
    int k;

    point_at(d, T(d) + T_MORPHDIFF, at);
    point_at(d, T(d) + T_MORPHNORMALS, normals);

    for (i = 0; i < nf; i++)
    {
        p16(d, normals + i * 2, g16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + F_NORMAL));
    }

    for (; bends > 0; bends--, bend++, at += MORPH_SIZE)
    {
        int v = bend->piece * 4 + bend->corner;

        for (k = 0; k < 3; k++)
        {
            p16(d, at + k * 2, bend->by[k]);
            p16(d, at + MORPH_PLACE + k * 2, g16(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + k * 2));
        }

        p16(d, at + MORPH_CORNER, v);
    }

    p16(d, at + MORPH_CORNER, -1);
}

/* piece `piece` shows the picture of row `i`, which has one colour of its own */
static void paint_piece(int r, int piece, int i)
{
    const ImageMove *m = &moves[i];
    const Picture p = { m->x, m->y, m->w, m->h, m->mode, m->clutX, m->clutY, 0 };
    unsigned short *block = (unsigned short *)(room[r].image + CRM_HEADER);
    int texel = (m->mode == 0) ? (i & 15) * 0x1111 : (m->mode == 1) ? i * 0x101 : 100 + i, k, w = (m->w + (4 >> m->mode) - 1) / (4 >> m->mode);

    put_picture(entry_at(&level[r], piece), &p, p.h);

    for (k = 0; k < w * m->h; k++)
    {
        block[(m->y + k / w) * BLOCK_W + m->x + k % w] = (unsigned short)texel;
    }

    if (m->mode != 2)
    {
        block[m->clutY * BLOCK_W + m->clutX + ((m->mode == 0) ? (i & 15) : i)] = (unsigned short)(100 + i);
    }
}

static void make_rooms(void)
{
    static const char name[] = "aluka47";
    Drm *d = &level[FORGE];
    long at;
    int i;

    for (i = WALL; i < HALL_PICTURES; i++)
    {
        hall_piece[i] = (Piece4){ { IN_HALL(-1500, i * 200, 0), IN_HALL(-1500, i * 200 + 150, 0), IN_HALL(-1500, i * 200 + 150, 600), IN_HALL(-1500, i * 200, 600) }, 0, NULL };
    }

    empty_rooms(&fire_forge_route);

    for (i = ONLY_MUSIC; i < FILES; i++)
    {
        p32(&level[i], FIELD(Level, unitFlags), ~0L);
    }

    put_bends(&level[HALL], hall_bend, COUNT(hall_bend));
    put_bends(d, forge_bend, COUNT(forge_bend));

    for (i = 0; i < COUNT(moves); i++)
    {
        paint_piece((i < HALL_PICTURES) ? HALL : FORGE, (i < HALL_PICTURES) ? i : i - HALL_PICTURES, i);
    }

    point_at(d, L_NAME, at = append(d, sizeof(name)));
    memcpy(d->body + at, name, sizeof(name));
    memset(sounds, 0, sizeof(sounds));
    sounds[FORGE].snfSize = 32;
}

static const char *build(void)
{
    return fire_forge_route.change(level, room, sounds);
}

/* the piece at its place in the new room */
static Piece4 placed(const Piece4 *old, int file)
{
    Piece4 p = *old;
    int i;

    for (i = 0; i < 4; i++)
    {
        const short hall[3] = { old->at[i][0] + 1600, old->at[i][1] - 9280, old->at[i][2] - 5600 }, forge[3] = { -old->at[i][1], old->at[i][0], old->at[i][2] };

        memcpy(p.at[i], (file == HALL) ? hall : forge, sizeof(hall));
    }

    return p;
}

/* the step's lower corners are the hall's */
static Piece4 new_step(void)
{
    Piece4 p = placed(&forge_piece[STEP], FORGE);

    p.at[0][1] = 5520;
    p.at[1][0] = 561;
    p.at[0][2] = p.at[1][2] = -78;

    return p;
}

/* how far a corner moves in the spectral realm */
static void move_of(Drm *d, long v, int by[3])
{
    long at;
    int k;

    by[0] = by[1] = by[2] = 0;

    for (at = ptr(d, T(d) + T_MORPHDIFF); g16(d, at + MORPH_CORNER) >= 0; at += MORPH_SIZE)
    {
        for (k = 0; (k < 3) && (g16(d, at + MORPH_CORNER) == v); k++)
        {
            by[k] = g16(d, at + k * 2);
            CHECK(g16(d, at + MORPH_PLACE + k * 2) == g16(d, ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + k * 2));
        }
    }
}

static int moves_by(Drm *d, const Piece4 *piece, int corner_, int x, int y, int z)
{
    int half = (corner_ == 3), by[3];

    move_of(d, g16(d, face_of(d, piece, half) + ((corner_ == 0) ? 0 : corner_ - half) * 2), by);

    return (by[0] == x) && (by[1] == y) && (by[2] == z);
}

static void test_room(void)
{
    static const short lowest[3] = { -0x8000, -0x8000, -0x8000 }, highest[3] = { 0x7FFF, 0x7FFF, 0x7FFF };
    const unsigned short *block = (const unsigned short *)(room[HALL].image + CRM_HEADER);
    Drm *d = &level[HALL];
    Piece4 p;
    int i, half;

    scenario = "the new hall is round aluka47's stand, and nothing else is there";
    CHECK(faces_in(d, lowest, highest) == 2 * (HALL_PICTURES - 1 + STAND_PICTURES - 1));

    scenario = "each face shows its picture, also with huba11's block";
    CHECK(memcmp(block, room[HUBA11].image + CRM_HEADER, CRM_SIZE - CRM_HEADER) == 0);

    for (i = 0; i < COUNT(moves); i++)
    {
        p = (i < HALL_PICTURES) ? placed(&hall_piece[i], HALL) : (i == HALL_PICTURES + STEP) ? new_step() : placed(&forge_piece[i - HALL_PICTURES], FORGE);

        for (half = 0; (half < 2) && (i != OLD_STAND) && (i != HALL_PICTURES + OLD_FLOOR); half++)
        {
            CHECK(colour_at(entry_of_face(d, face_of(d, &p, half)), block, 5, 5) == 100 + i);
        }
    }

    CHECK(first_clash(moves, COUNT(moves), NULL, 0, HUBA11) == -1);
}

static void test_joint(void)
{
    Drm *d = &level[HALL];
    Piece4 front = placed(&hall_piece[FRONT], HALL), step = new_step(), top = placed(&forge_piece[TOP], FORGE), bowl = placed(&forge_piece[BOWL], FORGE);
    Piece4 wall = placed(&hall_piece[WALL], HALL), entrance = placed(&hall_piece[ENTRANCE], HALL);

    scenario = "no gap at the step after a shift";
    CHECK(moves_by(d, &front, 0, 0, 0, 0) && moves_by(d, &front, 2, 0, 0, 0) && moves_by(d, &front, 3, 0, 0, 0));
    CHECK(moves_by(d, &step, 0, 0, 0, 0) && moves_by(d, &step, 1, 0, 0, 0));

    scenario = "the stand does not move as the hall's own stand did";
    CHECK(moves_by(d, &top, 0, 0, 0, 0));

    scenario = "the rest of the hall and the bowl move as before";
    CHECK(moves_by(d, &entrance, 2, 0, 7, 8) && moves_by(d, &wall, 2, 30, 40, 50) && moves_by(d, &bowl, 0, -36, -3, 117));

    scenario = "the doorway does not move";
    CHECK(moves_by(d, &entrance, 1, 0, 0, 0));
}

static void test_doorway(void)
{
    static const short low[3] = { -1040, -1281, -240 }, high[3] = { 1040, -1280, 1840 };     /* huba11's, at its place in this room */
    Drm *d = &level[HALL], *host = &level[HUBA11];
    Piece4 entrance = placed(&hall_piece[ENTRANCE], HALL);
    long portal = portal_to(d, "huba11"), face = face_of(d, &entrance, 0);
    int light_there[6], light_here[6], k;

    scenario = "the doorway leads to huba11 and back";
    CHECK(leads(d, 41, "huba11,26") && leads(host, 26, "huba12,41"));
    CHECK((g32(d, portal + P_UNIT) == hash_unit("huba11")) && (g32(host, portal_to(host, "huba12") + P_UNIT) == hash_unit("huba12")));

    scenario = "the doorway has the shape of huba11's";

    for (k = 0; k < 3; k++)
    {
        CHECK((g16(d, portal + P_LOW + k * 2) == low[k]) && (g16(d, portal + P_HIGH + k * 2) == high[k]));
    }

    scenario = "the corners at the doorway have huba11's light, and the next ones their own";
    get_light(host, 1 * 4 + 3, light_there);
    get_light(d, g16(d, face), light_here);
    CHECK(memcmp(light_here, light_there, sizeof(light_here)) == 0);
    get_light(d, g16(d, face + 4), light_here);
    CHECK((light_here[0] == ENTRANCE * 4 + 2) && (light_here[3] == ENTRANCE * 4 + 2));
}

static void test_contents(void)
{
    static const struct { const char *name; int x, y, z; long id; } place[] = { { "portal", 850, 648, -130, 6375 }, { "healthr", -776, 704, -137, 6376 }, { "marker", 0, 6116, 0, 6364 } };
    Drm *d = &level[HALL];
    long tree = ptr(d, T(d) + T_TREES) + 2 * TREE_SIZE;
    int i;

    scenario = "the objects turned with the room, and two of them are on the hall's floor";

    for (i = 0; i < COUNT(place); i++)
    {
        long it = find_intro(d, place[i].name, 1);

        CHECK((it == ptr(d, T(d) + T_INTROS) + i * INTRO_SIZE) && (g32(d, it + I_ID) == place[i].id));
        CHECK((g16(d, it + I_PLACE) == place[i].x) && (g16(d, it + I_PLACE + 2) == place[i].y) && (g16(d, it + I_PLACE + 4) == place[i].z));
    }

    scenario = "the room is huba12, also for its scripts";
    CHECK((strcmp((const char *)d->body + ptr(d, L_NAME), "huba12") == 0) && (g32(d, L_UNIT_ID) == hash_unit("huba12")));
    CHECK(g32(d, ptr(d, ptr(d, find_event(d, 1) + E_OBJECTS)) + O_UNIT) == hash_unit("huba12"));

    scenario = "it has as many terrain groups as an old save";
    CHECK((g32(d, T(d) + T_NUMTREES) == 3) && (g16(d, ptr(d, tree) + LEAF_COUNT) == 0) && (find_tree(d, -1) == tree - TREE_SIZE));

    scenario = "its sounds are aluka47's";
    CHECK((sounds[HALL].snfSize == 32) && (sounds[FORGE].snfSize == 0));
}

/* --- rooms that are not as expected --- */

static void no_object(int i) { rename_object(FORGE, forge_object[i].name, 1); }
static void other_door(int file) { other_number(file, (file == FORGE) ? 41 : 26); }
static void other_name(int letter) { level[FORGE].body[ptr(&level[FORGE], L_NAME)] = (unsigned char)letter; }
static void camera(int count) { p32(&level[FORGE], FIELD(Level, numCameras), count); }
static void no_picture(int file) { entry_at(&level[file], 0)[6] ^= 0x80; }

/* the hall's own stand, or aluka47's, is far above its place */
static void no_stand(int file)
{
    const int first = (file == HALL) ? OLD_STAND : STEP, last = (file == HALL) ? OLD_STAND : STAND_PICTURES - 1;
    int v;

    for (v = first * 4; v < (last + 1) * 4; v++)
    {
        p16(&level[file], ptr(&level[file], T(&level[file]) + T_VERTICES) + v * VERTEX_SIZE + 4, 9000);
    }
}

static void test_files(void)
{
    static const struct { const char *name; int parts; } file[FILES] =
    {
        [HALL] = { "huba12", NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS }, [FORGE] = { "aluka47", READ_SOUNDS }, [HUBA11] = { "huba11", NEW_LEVEL | NEW_BLOCK },
        [ONLY_MUSIC] = { "fire1", NEW_LEVEL }, { "fire2", NEW_LEVEL }, { "fire3", NEW_LEVEL }, { "fire4", NEW_LEVEL }, { "fire5", NEW_LEVEL },
        { "fire6", NEW_LEVEL }, { "fire7", NEW_LEVEL }, { "fire8", NEW_LEVEL }, { "fire9", NEW_LEVEL }, { "huba5", NEW_LEVEL }, { "huba10", NEW_LEVEL }
    };
    const int served = NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS | READ_SOUNDS;
    int i;

    scenario = "huba12 goes out with its block and its sounds, huba11 with its block, and the rooms that only change their music as levels";

    for (i = 0; i < FILES; i++)
    {
        CHECK((strcmp(fire_forge_route.file[i].name, file[i].name) == 0) && ((fire_forge_route.file[i].parts & served) == file[i].parts));
    }

    scenario = "all rooms that go out have Kain's music";

    for (i = 0; i < FILES; i++)
    {
        const char *music = fire_forge_route.file[i].music;

        CHECK((i == FORGE) ? (music == NULL) : ((music != NULL) && (strcmp(music, "kn") == 0)));
    }
}

/* after a load in a room with this flag, Kain's music plays all its lines at once */
static void test_puzzle_flag(void)
{
    const long flags = FIELD(Level, unitFlags);
    int i;

    scenario = "no room asks for a puzzle's music, and none loses another flag";

    for (i = ONLY_MUSIC; i < FILES; i++)
    {
        CHECK(g32(&level[i], flags) == ~0x20L);
    }
}

static void test_refusals(void)
{
    static const char textures[] = "the textures of huba12 or aluka47 are not as expected", contents[] = "the contents of aluka47 are not as expected";
    static const char doorway[] = "the doorway of aluka47 or huba11 is not as expected", hall[] = "the hall of huba12 or the stand of aluka47 is not as expected";
    static const struct { const char *name; void (*change)(int value); int value; const char *why; } refusals[] =
    {
        { "a picture of the hall is another one", no_picture, HALL, textures }, { "a picture of the stand is another one", no_picture, FORGE, textures },
        { "aluka47 has another name", other_name, 'x', contents }, { "aluka47 has a camera", camera, 1, contents }, { "aluka47 has no portal", no_object, 0, contents }, { "aluka47 has no recharger", no_object, 1, contents },
        { "aluka47 has another doorway", other_door, FORGE, doorway }, { "huba11 has another doorway", other_door, HUBA11, doorway },
        { "the hall has no stand", no_stand, HALL, hall }, { "aluka47 has no stand", no_stand, FORGE, hall }
    };
    int i;

    for (i = 0; i < COUNT(refusals); i++)
    {
        const char *why;

        scenario = refusals[i].name;
        make_rooms();
        refusals[i].change(refusals[i].value);
        why = build();
        CHECK((why != NULL) && (strcmp(why, refusals[i].why) == 0));
    }
}

int main(void)
{
    scenario = "the Fire Forge";
    make_rooms();
    CHECK((build() == NULL) && !level[HALL].bad && !level[FORGE].bad && !level[HUBA11].bad);
    test_room();
    test_joint();
    test_doorway();
    test_contents();
    test_files();
    test_puzzle_flag();
    test_refusals();
    free_rooms();
    puts("PASS fire forge");

    return 0;
}
