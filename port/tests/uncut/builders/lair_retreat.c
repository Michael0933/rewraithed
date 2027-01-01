/* uncut_lair_retreat.c: the way from the Smokestack to Kain's Retreat. The
 * test makes small rooms in the layout of the Lost Levels', with only the
 * doorways, textures and scripts that the builder looks for. The cathedral's
 * rooms have short scenes of the test's own, with each object that the
 * builder replaces. skinnr14 has a sound marker and its files. The built rooms
 * go through the game's loader (LOAD_RelocBinaryData). The game's code then
 * crosses the triggers (COLLIDE.c), finds the signals (SIGNAL.c), reads the
 * paths (SPLINE.c) and runs the scripts (EVENT.c). The stubs write what the
 * scripts do into a trace. */
#include "../../../src/uncut/uncut_lair_retreat.c"
#include "../common/fog.h"
#include "../common/image_moves.h"
#include "uncut_link.h"
#include "../common/level_image.h"
#include "Game/COLLIDE.h"
#include "Game/SIGNAL.h"

/* the offsets the builder writes at */
_Static_assert(offsetof(Level, SignalListEnd) == 0xD4, "Level");
_Static_assert(sizeof(BSPTree) == 0x24 && offsetof(BSPTree, flags) == 0x12 && offsetof(BSPTree, ID) == 0x1A &&
               offsetof(BSPTree, splineID) == 0x1C, "BSPTree");
_Static_assert(sizeof(BSPLeaf) == 0x30 && sizeof(TFace) == FACE_SIZE && sizeof(TVertex) == VERTEX_SIZE &&
               sizeof(StreamUnitPortal) == PORTAL_SIZE, "Terrain");

long COLLIDE_LineWithSignals(SVector *startPoint, SVector *endPoint, MultiSignal **signalList, long maxSignals, Level *level);

/* --- small rooms --- */

static const char *const room_path[ROOMS] =
{
    "\\kain2\\area\\lair\\bin\\lair2", "\\kain2\\area\\lair\\bin\\lair32", "\\kain2\\area\\lair\\bin\\lair33", "\\kain2\\area\\retreat\\bin\\retreat6",
    "\\kain2\\area\\retreat\\bin\\retreat7", "\\kain2\\area\\retreat\\bin\\retreat8", "\\kain2\\area\\treat\\bin\\treat10",
    "\\kain2\\area\\retreat\\bin\\retreat1", "\\kain2\\area\\retreat\\bin\\retreat2", "\\kain2\\area\\retreat\\bin\\retreat3",
    "\\kain2\\area\\retreat\\bin\\retreat4", "\\kain2\\area\\retreat\\bin\\retreat5", "\\kain2\\area\\treat\\bin\\treat11",
    "\\kain2\\area\\treat\\bin\\treat12", "\\kain2\\area\\treat\\bin\\treat13", "\\kain2\\area\\treat\\bin\\treat14",
    "\\kain2\\area\\retreat\\bin\\retreat9"
};

typedef struct
{
    unsigned char *file;
    long size;
} File;

enum { IN_CATHY15, IN_CATHY8, IN_SKINNR14, DISC_ROOMS, IN_SKINNR14_SNF = DISC_ROOMS, IN_SKINNR14_SMF, DISC_FILES };

static const char *const disc_path[DISC_FILES] =
{
    "\\kain2\\area\\cathy\\bin\\cathy15.drm", "\\kain2\\area\\cathy\\bin\\cathy8.drm", "\\kain2\\area\\skinnr\\bin\\skinnr14.drm",
    "\\kain2\\area\\skinnr\\bin\\skinnr14.snf", "\\kain2\\area\\skinnr\\bin\\skinnr14.smf"
};

enum { SNF = 2, KINDS = 4 };

static const char *const kind[KINDS] = { ".drm", ".crm", ".snf", ".smf" };

static SoundFile stone[2];              /* skinnr14's .snf and .smf */
static Drm rooms[LEVELS], disc[DISC_ROOMS];      /* the body and its pointers, as uncut_image.c saves them */
static unsigned short blocks[ROOMS][BLOCK_H][BLOCK_W];
static File built[ROOMS][KINDS];
static int added, missing, cut;         /* a file that is not there, one that ends early */
static int silent, objects;             /* the disc's gate has no sounds. How many objects were served */

static void point_at(Drm *d, long at, long target)
{
    p32(d, at, target);
    add_reloc(d, at);
}

/* A textured face, then the faces of the triggers `num` (0: none): two each,
 * 200 wide and 400 high, at x 1000, 3000 and 5000. */
typedef struct
{
    int num[3], linked;
    const unsigned char (*entry)[ENTRY_SIZE];
    int entries;
} Shape;

static void make_room(int room, const Shape *shape)
{
    static const int corner[2][3][2] = { { { 0, 0 }, { 1, 0 }, { 1, 1 } }, { { 0, 0 }, { 1, 1 }, { 0, 1 } } };
    Drm *d = &rooms[room];
    int triggers = (shape->num[0] == 0) ? 0 : (shape->num[2] == 0) ? 2 : 3, faces = shape->entries + triggers * 2, i, k, c;
    long t, vertices, list, normals, trees, signals, units, names;

    memset(d, 0, sizeof(*d));
    append(d, sizeof(Level));
    t = append(d, sizeof(Terrain));
    point_at(d, offsetof(Level, terrain), t);
    p32(d, offsetof(Level, streamUnitID), hash_unit(strrchr(room_path[room], '\\') + 1));
    p32(d, offsetof(Level, vramSize), 0);

    units = append(d, 4 + 3 * PORTAL_SIZE);
    p32(d, units, shape->linked ? triggers : 0);
    point_at(d, t + T_PORTALS, units);
    signals = append(d, 3 * 40);
    point_at(d, t + T_SIGNALS, signals);
    point_at(d, offsetof(Level, SignalListStart), signals);
    point_at(d, offsetof(Level, SignalListEnd), signals);
    vertices = append(d, faces * 3 * VERTEX_SIZE);
    point_at(d, t + T_VERTICES, vertices);
    p32(d, t + T_NUMVERTICES, faces * 3);
    list = append(d, faces * FACE_SIZE);
    point_at(d, t + T_FACES, list);
    p32(d, t + T_NUMFACES, faces);
    normals = append(d, 3 * 6);
    p16(d, normals + 2, 4096);
    p16(d, normals + 2 * 6 + 4, 4096);      /* the last one points up */
    point_at(d, t + offsetof(Terrain, normalList), normals);
    p32(d, t + offsetof(Terrain, numNormals), 3);
    point_at(d, t + T_MORPHCOLOR, append(d, faces * 3 * 2));
    point_at(d, t + T_MORPHNORMALS, append(d, faces * 2));

    /* The first corner of each face is black, the others are 40 and 80 bright. In lair2 and
     * retreat6 green rises by 5 with that, in treat13 blue by 3. The rest has no light. */
    for (i = 0; i < faces * 3; i++)
    {
        int bright = i % 3;

        memset(d->body + vertices + i * VERTEX_SIZE + 8, bright * 40, 3);
        p16(d, g32(d, t + T_MORPHCOLOR) + i * 2, ((room == LAIR2) || (room == RETREAT6)) ? (2 + bright * 5) << 5 : (room == TREAT13) ? (4 + bright * 3) << 10 : 0x1084);
    }

    point_at(d, t + T_TEXSTART, append(d, shape->entries * ENTRY_SIZE));
    point_at(d, t + T_TEXEND, g32(d, t + T_TEXSTART) + shape->entries * ENTRY_SIZE);
    for (i = 0; i < shape->entries; i++)
    {
        memcpy(d->body + g32(d, t + T_TEXSTART) + i * ENTRY_SIZE, shape->entry[i], ENTRY_SIZE);
        p16(d, list + i * FACE_SIZE + 10, i * ENTRY_SIZE);

        for (c = 0; c < 3; c++)
        {
            p16(d, list + i * FACE_SIZE + c * 2, i * 3 + c);
        }
    }

    for (i = 0; i < triggers; i++)
    {
        long signal = signals + i * (shape->linked ? 40 : 12);
        long end = signal + (shape->linked ? 36 : 8);

        p16(d, signal + 4, shape->num[i]);
        p32(d, end, SIGNAL_END);
        if (shape->linked)
        {
            long portal = units + 4 + i * PORTAL_SIZE;

            set_name16(d, portal, "lair33,52");
            p32(d, portal + 0x10, shape->num[i]);
            p32(d, portal + 0x14, hash_unit("retreat6"));
            p32(d, signal, 1);
            p32(d, signal + 8, SIGNAL_STREAM);
            set_name16(d, signal + 20, "lair33,52");
        }
        point_at(d, offsetof(Level, SignalListEnd), end + 4);
        for (k = 0; k < 2; k++)
        {
            long f = list + (shape->entries + i * 2 + k) * FACE_SIZE;

            for (c = 0; c < 3; c++)
            {
                int v = (shape->entries + i * 2 + k) * 3 + c;

                p16(d, f + c * 2, v);
                p16(d, vertices + v * VERTEX_SIZE, 1000 + i * 2000);
                p16(d, vertices + v * VERTEX_SIZE + 2, corner[k][c][0] * 200);
                p16(d, vertices + v * VERTEX_SIZE + 4, 2784 + corner[k][c][1] * 400);
            }
            d->body[f + 6] = 0x44;
            p16(d, f + 8, (shape->num[i] == 52) ? 2 : 1);    /* the bottom faces up */
            p16(d, f + 10, (int)(signal - signals));
        }
    }

    /* the drawn faces' tree, and the signals' (ID -1): one leaf each */
    trees = append(d, 2 * sizeof(BSPTree));
    point_at(d, t + T_TREES, trees);
    p32(d, t + T_NUMTREES, 2);
    for (i = 0; i < 2; i++)
    {
        long leaf = append(d, sizeof(BSPLeaf));

        point_at(d, leaf + 8, list + ((i == 0) ? 0 : shape->entries * FACE_SIZE));
        p16(d, leaf + 0xC, (i == 0) ? shape->entries : triggers * 2);
        p16(d, leaf + 0xE, 2);
        for (k = 0; k < 3; k++)
        {
            point_at(d, trees + i * sizeof(BSPTree) + k * 4, leaf + ((k == 2) ? sizeof(BSPLeaf) : 0));
        }
        p16(d, trees + i * sizeof(BSPTree) + 0x1A, -i);
    }
    names = append(d, 20);
    d->body[names] = 255;
    point_at(d, offsetof(Level, objectNameList), names);
}

/* retreat7's door is a part of its walls: a strip of triangles that looks to the steps */
enum { DOOR_FACE = 2, DOOR_FACES = 17 };

static void put_corner(Drm *d, int face, int c, int step)
{
    long at = g32(d, g32(d, 0) + T_VERTICES) + (face * 3 + c) * VERTEX_SIZE;

    p16(d, at, 7300 + step * 40);
    p16(d, at + 2, -450 + step * 40);
    p16(d, at + 4, (step & 1) ? 2700 : 700);
}

static void make_door(Drm *d)
{
    static const int box[6] = { 3000, -5000, 0, 12000, 5000, 6000 };       /* the door is in it wherever it goes */
    long t = g32(d, 0), normal = g32(d, t + T_NORMALS) + 6, signal = append(d, 12);
    int i;

    p16(d, normal, 2896);       /* away from the steps */
    p16(d, normal + 2, -2896);
    for (i = DOOR_FACE; i < DOOR_FACE + DOOR_FACES; i++)
    {
        put_corner(d, i, 0, i);
        put_corner(d, i, 1, i + 1 + (i & 1));
        put_corner(d, i, 2, i + 2 - (i & 1));
        p16(d, g32(d, t + T_FACES) + i * FACE_SIZE + 8, -1);
        p16(d, g32(d, t + T_MORPHNORMALS) + i * 2, -1);
    }
    put_bounds(d, g32(d, g32(d, t + T_TREES)), box);

    p16(d, signal + 4, -1);
    p32(d, signal + 8, SIGNAL_END);
    point_at(d, offsetof(Level, startUnitLoadedSignal), signal);
}

/* 64 x 63 texels at (u, 0 or 63) of a page (64 words) with a colour table,
 * and the blend mode 2 */
#define ENTRY(page, mode, u, v, cx, cy) \
    { u, v, ((cx) + 512) / 16 | ((cy) << 6 & 255), (cy) >> 2, (u) + 62, v, (page) + 8 | 0x40 | ((mode) << 7 & 255), (mode) >> 1, (u) + 62, (v) + 62, 0, 0 }

/* The shaft's image. The Retreat's: one that both rooms have, one with 256
 * colours and one with none. */
static const unsigned char shaft_entry[1][ENTRY_SIZE] = { ENTRY(0, 0, 0, 63, 16, 254) };
static const unsigned char retreat6_entry[2][ENTRY_SIZE] = { ENTRY(4, 0, 0, 0, 192, 255), ENTRY(1, 1, 0, 0, 0, 253) };
static const unsigned char retreat7_entry[2][ENTRY_SIZE] = { ENTRY(4, 0, 0, 0, 192, 255), ENTRY(7, 2, 0, 0, -512, 0) };

/* After these, one room has each picture that the builder moves or puts in more blocks */
enum { ENTRIES = 80 };

static struct
{
    unsigned char entry[ENTRIES][ENTRY_SIZE];
    int rooms[ENTRIES];         /* the blocks that must have it */
    int entries;
} pictures[ROOMS];

static void add_picture(int room, Picture p, int from)
{
    CHECK(pictures[room].entries < ENTRIES);
    pictures[room].rooms[pictures[room].entries] = from;
    put_picture(pictures[room].entry[pictures[room].entries++], &p, p.h);
}

static int first_of(int rooms)
{
    int room = 0;

    while (!(rooms & (1 << room)))
    {
        room++;
    }

    return room;
}

static void make_pictures(void)
{
    int i;

    memset(pictures, 0, sizeof(pictures));
    memcpy(pictures[LAIR2].entry, shaft_entry, sizeof(shaft_entry));
    memcpy(pictures[LAIR32].entry, shaft_entry, sizeof(shaft_entry));
    memcpy(pictures[LAIR33].entry, shaft_entry, sizeof(shaft_entry));
    memcpy(pictures[RETREAT6].entry, retreat6_entry, sizeof(retreat6_entry));
    memcpy(pictures[RETREAT7].entry, retreat7_entry, sizeof(retreat7_entry));
    pictures[LAIR2].entries = pictures[LAIR32].entries = pictures[LAIR33].entries = 1;
    pictures[RETREAT6].entries = pictures[RETREAT7].entries = 2;

    /* a face whose picture stays: treat13 has no other */
    memcpy(pictures[TREAT13].entry, shaft_entry, sizeof(shaft_entry));
    pictures[TREAT13].entries = 1;

    for (i = 0; i < COUNT(moves); i++)
    {
        const ImageMove *m = &moves[i];

        add_picture(first_of(m->of), (Picture){ m->x, m->y, m->w, m->h, m->mode, m->clutX, m->clutY, 0 }, m->rooms);
    }

    for (i = 0; i < COUNT(copies); i++)
    {
        const SharedImage *c = &copies[i];
        int mode = (c->colours == 0) ? 2 : (c->colours == 256);

        add_picture(c->from, (Picture){ c->x, c->y, c->w * (4 >> mode), c->h, mode, c->clutX, c->clutY, 0 }, c->rooms | (1 << c->from));
    }
}

typedef struct
{
    int type;                   /* EVENT_ID_* */
    const char *name;           /* an instance: its intro, new in the room. NULL for an intro of lair33 */
    int num;
    long id;
} Thing;

typedef struct
{
    const short *w;
    int n;
} Words;

/* an event of `actions` actions, each with a condition or none, and its objects in the room's intro list */
static void make_event(Drm *d, int number, const Thing *thing, int things, const Words (*script)[2], int actions)
{
    long unit = g32(d, offsetof(Level, streamUnitID)), t = g32(d, 0), list = append(d, 8), ev = append(d, sizeof(Event));
    long objects = append(d, things * 4), field[2] = { append(d, actions * 4), append(d, actions * 4) };
    long intros = append(d, things * INTRO_SIZE), it = intros;
    int i, k, m;

    p32(d, list, 1);
    point_at(d, list + 4, ev);
    point_at(d, offsetof(Level, PuzzleInstances), list);
    p16(d, ev, number);
    p16(d, ev + 2, things);
    d->body[ev + 4] = actions;
    point_at(d, ev + offsetof(Event, instanceList), objects);
    point_at(d, ev + offsetof(Event, conditionalList), field[0]);
    point_at(d, ev + offsetof(Event, actionList), field[1]);
    for (i = 0; i < things; i++)
    {
        long ob = append(d, sizeof(EventInstanceObject));
        int instance = (thing[i].type == EVENT_ID_INSTANCE);

        p16(d, ob, thing[i].type);
        p16(d, ob + 2, instance ? 0 : thing[i].num);
        p32(d, ob + 4, (instance && (thing[i].name == NULL)) ? hash_unit("lair33") : unit);
        p32(d, ob + 8, thing[i].id);
        point_at(d, objects + i * 4, ob);
        if (instance && (thing[i].name != NULL))
        {
            strcpy((char *)d->body + it, thing[i].name);
            p32(d, it + offsetof(Intro, intronum), thing[i].num);
            p32(d, it + offsetof(Intro, UniqueID), thing[i].id);
            if (strcmp(thing[i].name, "campath") == 0)
            {
                point_at(d, it + offsetof(Intro, multiSpline), append(d, sizeof(MultiSpline)));
            }
            it += INTRO_SIZE;
        }
    }
    for (i = 0; i < actions * 2; i++)
    {
        const Words *words = &script[i / 2][i % 2];
        long code = append(d, 8);

        if (words->w != NULL)
        {
            p16(d, code, words->n);
            point_at(d, code + 4, append(d, words->n * 2));
            for (m = 0; m < words->n; m++)
            {
                p16(d, g32(d, code + 4) + m * 2, words->w[m]);
            }
            point_at(d, field[i % 2] + i / 2 * 4, code);
        }
    }
    k = (int)((it - intros) / INTRO_SIZE);
    p32(d, offsetof(Level, numIntros), k);
    point_at(d, offsetof(Level, introList), intros);
    p32(d, t + offsetof(Terrain, numIntros), k);
    point_at(d, t + offsetof(Terrain, introList), intros);
}

#define SCRIPT(w)       { w, COUNT(w) }
#define MOVE_TO(o)      PLAYER, ATTR(ATTR_SETPOSITION), OBJ(o), ATTR(ATTR_POSITION), SET
#define FLOOR(o, off)   OBJ(o), ATTR(ATTR_NOCOLLIDE), NUM(off), SET
#define PATH(o, a, n)   OBJ(o), ATTR(ATTR_SPLINE), ATTR(a), NUM(n), SET
#define CAMERA_TO(a, o) CAMERA(a), OBJ(o), SET
#define FILM(c, t)      CAMERA_TO(ATTR_SPLINE1, t), CAMERA(ATTR_SMOOTH), NUM(0), SET, CAMERA_TO(ATTR_SPLINE0, c), CAMERA(ATTR_MODE), NUM(5), SET
#define CONTROL(a)      PLAYER, ATTR(a), END

static void make_fan(void)
{
    static const Thing thing[] =
    {
        { EVENT_ID_EVENT, NULL, 7 }, { EVENT_ID_INSTANCE, "blade", 1, 433 }, { EVENT_ID_INSTANCE, NULL, 0, 436 },
        { EVENT_ID_INSTANCE, "campath", 7, 455 }, { EVENT_ID_INSTANCE, "campath", 8, 454 }
    };
    /* a condition with no action, then the fan's start with one that is never true */
    static const short ready[] = { IF, VARIABLE(0, 1), NUM(1), AND, ENDIF };
    static const short never[] = { IF, VARIABLE(0, 2), NUM(1), AND, ENDIF };
    static const short start[] = { DO, OBJ(1), ATTR(ATTR_UNHIDE), NUM(1), SET, OBJ(2), ATTR(ATTR_UNHIDE), NUM(1), SET, DONE };
    static const Words script[][2] = { { SCRIPT(ready) }, { SCRIPT(never), SCRIPT(start) } };

    make_event(&rooms[LAIR2], 7, thing, COUNT(thing), script, COUNT(script));
}

/* skinnr14's marker of the wall that lifts, with two sounds of one sfx each */
enum { STONE = 2312, STONE_SFX = 61, GRIND_SFX = 62 };

static void make_stone(void)
{
    Drm *d = &disc[IN_SKINNR14];
    long marker = append(d, SFXMKR_SIZE), sounds = append(d, 4 + 2 * 16);

    p32(d, L_SOUNDS, 1);
    point_at(d, L_SOUNDS + 4, marker);
    point_at(d, marker, sounds);
    p32(d, marker + 4, STONE);
    memcpy(d->body + sounds, "\xBE\xEF\x02", 3);
    for (int i = 0; i < 2; i++)
    {
        memset(d->body + sounds + 4 + i * 16, 1, 2);        /* the kind, and one sfx */
        p16(d, sounds + 18 + i * 16, STONE_SFX + i);
    }

    memset(stone, 0, sizeof(stone));
    snf(&stone[0], STONE_SFX, GRIND_SFX, 0);
    smf(&stone[1], STONE_SFX, 8, 7);
    smf(&stone[1], GRIND_SFX, 12, 5);
}

static void make_disc_rooms(void)
{
    enum { SELF, UP, DOWN, F1, F2, F3, S1, S2, S3, C7, C6, C200, C201, M2, M4, M5, M6, M7 };
    static const Thing shaft[] =
    {
        { EVENT_ID_EVENT, NULL, 1 }, { EVENT_ID_SIGNAL, NULL, 400 }, { EVENT_ID_SIGNAL, NULL, 500 },
        { EVENT_ID_TGROUP, NULL, 1 }, { EVENT_ID_TGROUP, NULL, 2 }, { EVENT_ID_TGROUP, NULL, 3 },
        { EVENT_ID_INSTANCE, "spldus", 1, 31 }, { EVENT_ID_INSTANCE, "spldum", 2, 32 }, { EVENT_ID_INSTANCE, "spldus", 2, 33 },
        { EVENT_ID_INSTANCE, "campath", 7, 34 }, { EVENT_ID_INSTANCE, "campath", 6, 35 }, { EVENT_ID_INSTANCE, "campath", 200, 36 },
        { EVENT_ID_INSTANCE, "campath", 201, 37 }, { EVENT_ID_INSTANCE, "marker", 2, 38 }, { EVENT_ID_INSTANCE, "marker", 4, 39 },
        { EVENT_ID_INSTANCE, "marker", 5, 40 }, { EVENT_ID_INSTANCE, "marker", 6, 41 }, { EVENT_ID_INSTANCE, "marker", 7, 42 }
    };
    static const short up_if[] = { IF, OBJ(UP), ATTR(ATTR_CROSSED), NUM(1), AND, VARIABLE(SELF, 4), NUM(0), AND, ENDIF };
    static const short up_do[] =
    {
        DO, FLOOR(F1, 0), MOVE_TO(M2), PATH(S1, ATTR_PLAYTO, 77), TIMER(15), FLOOR(F2, 0), FILM(C200, C201), MOVE_TO(M4),
        PATH(S2, ATTR_PLAYTO, 44), TIMER(3), FLOOR(F1, 1), FLOOR(F2, 1), MOVE_TO(M5), TIMER(9), PATH(S1, ATTR_FRAME, 1), VARIABLE(SELF, 4), NUM(1), SET,
        CAMERA(ATTR_SMOOTH), NUM(60), SET, CAMERA(ATTR_DISTANCE), NUM(3700), SET, CAMERA(ATTR_TILT), NUM(12), SET, CAMERA(ATTR_MODE), NUM(13), SET, DONE
    };
    static const short down_if[] = { IF, OBJ(DOWN), ATTR(ATTR_CROSSED), NUM(1), AND, ENDIF };
    static const short down_do[] = { DO, FLOOR(F3, 0), MOVE_TO(M6), PATH(S3, ATTR_FRAME, 5), TIMER(4), FILM(C7, C6), MOVE_TO(M7), DONE };
    static const Words rides[6][2] = { [1] = { SCRIPT(down_if), SCRIPT(down_do) }, [5] = { SCRIPT(up_if), SCRIPT(up_do) } };
    static const Thing hall[] =
    {
        { EVENT_ID_EVENT, NULL, 1 }, { EVENT_ID_INSTANCE, "ventsc", 1, 23 }, { EVENT_ID_INSTANCE, "campath", 2, 22 },
        { EVENT_ID_INSTANCE, "dust", 1, 24 }, { EVENT_ID_INSTANCE, "campath", 1, 21 }
    };
    static const short vents[] =
    {
        DO, CONTROL(ATTR_STOPCONTROL), FILM(4, 2), VARIABLE(0, 3), NUM(1), SET, PATH(1, ATTR_PLAYTO, 9), TIMER(8),
        OBJ(3), ATTR(ATTR_UNHIDE), NUM(1), SET, TIMER(7), CONTROL(ATTR_STARTCONTROL), DONE
    };
    static const Words opening[4][2] = { [3] = { { NULL, 0 }, SCRIPT(vents) } };
    int i;

    for (i = 0; i < DISC_ROOMS; i++)
    {
        drm_free(&disc[i]);
        memset(&disc[i], 0, sizeof(disc[i]));
        append(&disc[i], sizeof(Level));
        point_at(&disc[i], offsetof(Level, terrain), append(&disc[i], sizeof(Terrain)));
        p32(&disc[i], offsetof(Level, streamUnitID), 100 + i);
    }
    make_event(&disc[IN_CATHY15], 1, shaft, COUNT(shaft), rides, COUNT(rides));
    make_event(&disc[IN_CATHY8], 1, hall, COUNT(hall), opening, COUNT(opening));
    make_stone();
}

/* The blocks: noise that differs in each room, then the images. Neighbouring
 * colours of a table are alike, as in a real picture. */
static void make_blocks(void)
{
    int room, x, y;

    srand(7);
    for (room = 0; room < ROOMS; room++)
    {
        for (y = 0; y < BLOCK_H; y++)
        {
            for (x = 0; x < BLOCK_W; x++)
            {
                blocks[room][y][x] = (unsigned short)rand();
            }
        }
    }
    for (x = 0; x < 16; x++)
    {
        blocks[LAIR33][254][16 + x] = (unsigned short)(x * 2 | (x << 5));
        blocks[RETREAT6][255][192 + x] = blocks[RETREAT7][255][192 + x] = (unsigned short)((x == 0) ? 0 : 0x8000 | (31 - x));
    }
    for (room = 0; room < LEVELS; room++)
    {
        for (y = 0; y < pictures[room].entries; y++)
        {
            const unsigned char *e = pictures[room].entry[y];
            int clut = e[2] | (e[3] << 8);

            for (x = 0; ((((e[6] | (e[7] << 8)) >> 7) & 3) == 1) && (x < 256); x++)
            {
                blocks[room][clut >> 6][(clut & 63) * 16 - BLOCK_W + x] = (unsigned short)(0x8000 | (x >> 4) | ((x >> 4) + (x >> 6)) << 5);
            }
        }
    }
    for (y = 0; y < 63; y++)
    {
        memcpy(&blocks[RETREAT7][y][256], &blocks[RETREAT6][y][256], 16 * 2);
        for (x = 0; x < 64; x++)
        {
            blocks[RETREAT7][y][448 + x] = (unsigned short)((x >> 3) | (y >> 3) << 10);
        }
    }
}

static int lair2_tiles;

/* uncut_tiles.c has a test of its own. Here only lair2 goes through it, and it says how many tiles were repaired. */
int straighten_tiles(Drm *d, Drm *like)
{
    CHECK((like == NULL) && (g32(d, L_UNIT_ID) == hash_unit("lair2")));

    return lair2_tiles;
}

/* uncut_lair_doors.c and uncut_lair_scenes.c have tests of their own too */
static int lair2_door, lair2_levers;

int lair2_doors(Drm *d)
{
    CHECK(g32(d, L_UNIT_ID) == hash_unit("lair2"));

    return lair2_door;
}

int lair2_scenes(Drm *d, Bank *sounds, const Bank *disc)
{
    CHECK((g32(d, L_UNIT_ID) == hash_unit("lair2")) && (disc->snf[0x14] == get16(stone[0].data + 0x14)));

    return bank_seed(sounds, disc) && lair2_levers;
}

/* so has uncut_story_lines.c */
static int summit_line;

int story_line(Drm *d, StoryBoss boss)
{
    CHECK((g32(d, L_UNIT_ID) == hash_unit("retreat1")) && (boss == AFTER_KAIN3));

    return summit_line;
}

static void make_images(void)
{
    static const Shape doors[LEVELS] = { [LAIR33] = { { 74, 76, 52 }, 1 }, [RETREAT6] = { { 75, 77 } } };
    int room;

    missing = cut = -1;
    silent = 0;
    lair2_tiles = 45;
    lair2_door = lair2_levers = summit_line = 1;
    make_pictures();
    for (room = 0; room < LEVELS; room++)
    {
        drm_free(&rooms[room]);
        Shape shape = doors[room];

        shape.entry = pictures[room].entry;
        shape.entries = pictures[room].entries;
        make_room(room, &shape);
    }
    make_door(&rooms[RETREAT7]);
    make_fan();
    make_disc_rooms();
    make_blocks();
}

/* --- the builder --- */

static int room_of(const char *path, int *image)
{
    int room = 0;

    while ((room < ROOMS) && (strncmp(path, room_path[room], strlen(room_path[room])) != 0 || path[strlen(room_path[room])] != '.'))
    {
        room++;
    }
    CHECK(room < ROOMS);
    for (*image = 0; (*image < KINDS) && (strcmp(path + strlen(room_path[room]), kind[*image]) != 0); (*image)++)
    {
    }
    CHECK(*image < KINDS);
    return room;
}

/* skgate, ldoora and ldoore: an object with two sounds */
static unsigned char *gate_file(long *size)
{
    unsigned char *file;
    Drm d = { 0 };
    long at;

    append(&d, sizeof(Object));
    at = append(&d, 36);
    point_at(&d, offsetof(Object, soundData), at);
    p32(&d, at, silent ? 0 : 0x02EFBE);
    p16(&d, at + 4, 0x0101);
    p16(&d, at + 20, 0x0101);
    file = drm_save(&d, size);
    drm_free(&d);
    return file;
}

/* the rooms are the Lost Levels', and the others the disc's */
static unsigned char *read_file(void *ctx, const char *build, const char *path, long *size)
{
    int image, room, i;
    unsigned char *file;

    CHECK(ctx == built);
    for (i = 0; i < DISC_FILES; i++)
    {
        if (strcmp(path, disc_path[i]) == 0)
        {
            CHECK(build == NULL);
            if (missing == ROOMS * 2 + i)
            {
                return NULL;
            }
            if (i < DISC_ROOMS)
            {
                return drm_save(&disc[i], size);
            }
            *size = stone[i - IN_SKINNR14_SNF].size;
            return memcpy(malloc((size_t)*size), stone[i - IN_SKINNR14_SNF].data, (size_t)*size);
        }
    }
    if (strncmp(path, "\\kain2\\object\\", 14) == 0)
    {
        return gate_file(size);
    }
    if (strncmp(path, "\\kain2\\area\\skinnr\\bin\\skinnr9.", 31) == 0)
    {
        i = (path[33] == 'm');          /* .snf or .smf */
        *size = stone[i].size;
        return memcpy(malloc((size_t)*size), stone[i].data, (size_t)*size);
    }
    CHECK((build != NULL) && (strcmp(build, LOST) == 0));
    room = room_of(path, &image);
    if (missing == room * 2 + image)
    {
        return NULL;
    }
    if (!image)
    {
        return drm_save(&rooms[room], size);
    }
    *size = (cut == room) ? CRM_SIZE - 4 : CRM_SIZE;
    file = calloc(1, CRM_SIZE);
    memcpy(file + CRM_HEADER, blocks[room], sizeof(blocks[room]));
    return file;
}

static void add_file(void *ctx, const char *path, const unsigned char *data, long size)
{
    int image, room;

    CHECK(ctx == built);
    if (strncmp(path, "\\kain2\\object\\ldoor", 19) == 0)
    {
        objects++;
        return;
    }
    room = room_of(path, &image);
    free(built[room][image].file);
    built[room][image].file = malloc((size_t)size);
    memcpy(built[room][image].file, data, (size_t)size);
    built[room][image].size = size;
    added++;
}

static int build(char *report, size_t size)
{
    added = objects = 0;
    return uncut_way(WAY_RETREAT, read_file, add_file, built, report, size);
}

/* --- the game around the rooms --- */

enum { UNIT_COUNT = LEVELS, INSTANCES = 4 };

/* the builder that this test includes has these names too, for files */
#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

static int voice_length(int number)
{
    (void)number;
    CHECK(!"a voice");
    return 0;
}

/* the floors that carry him: 1 solid, 0 not */
static const char *floors(void)
{
    static char solid[] = " floors 000";

    for (int i = 0; i < levels[LAIR33]->terrain->numBSPTrees; i++)
    {
        BSPTree *tree = &levels[LAIR33]->terrain->BSPTreeArray[i];

        if (tree->ID > 0)
        {
            CHECK(tree->ID <= 3);
            solid[7 + tree->ID] = (tree->flags & 2) ? '0' : '1';
        }
    }
    return solid;
}

/* the rooms that main() built, loaded, with lair2's blade and each of the three splines */
static void start_game(const char *name)
{
    static const Prop prop[INSTANCES] = { { LAIR2, 433 }, { LAIR33, 6513 }, { LAIR33, 6514 }, { LAIR33, 6519 } };

    scenario = name;
    for (int room = 0; room < LEVELS; room++)
    {
        load_unit(room, built[room][0].file, built[room][0].size);
    }
    start_units(prop);
    place_note = floors;
}

/* --- the link --- */

static MultiSignal *crossed(int room, int x, int y, int from, int to)
{
    SVector start = { (short)x, (short)y, (short)from, 0 }, end = { (short)x, (short)y, (short)to, 0 };
    MultiSignal *list[8];
    long count = COLLIDE_LineWithSignals(&start, &end, list, COUNT(list), levels[room]);

    CHECK(count <= 1);
    return (count == 1) ? list[0] : NULL;
}

/* portal `index` and both faces of its trigger, after the drawn faces */
static void check_portal(int room, int index, int num, const char *to)
{
    Terrain *terrain = levels[room]->terrain;
    StreamUnitPortal *portal = &((StreamUnitPortal *)((long *)terrain->StreamUnits + 1))[index];
    int i;

    CHECK((portal->MSignalID == num) && (strcmp(portal->tolevelname, to) == 0));
    for (i = 0; i < 2; i++)
    {
        MultiSignal *signal = (MultiSignal *)((char *)terrain->signals + terrain->faceList[pictures[room].entries + index * 2 + i].textoff);

        CHECK((signal->signalNum == num) && (signal->numSignals == 1) && (signal->signalList[0].id == SIGNAL_STREAM));
        CHECK(strcmp(signal->signalList[0].data.StreamLevel.toname, to) == 0);
    }
}

static void check_link(void)
{
    StreamUnitPortal *portal;

    start_game("the link");
    check_portal(LAIR33, 0, 74, "retreat6,75");
    check_portal(LAIR33, 1, 76, "retreat6,77");
    check_portal(RETREAT6, 0, 75, "lair33,74");
    check_portal(RETREAT6, 1, 77, "lair33,76");
    CHECK(*(long *)levels[RETREAT6]->terrain->StreamUnits == 2);
    portal = (StreamUnitPortal *)((long *)levels[RETREAT6]->terrain->StreamUnits + 1);
    CHECK((portal->streamID == levels[LAIR33]->streamUnitID) && (portal[1].streamID == portal->streamID));
    CHECK((portal[1].minx == 3000) && (portal[1].maxy == 200) && (portal[1].minz == 2784) && (portal[1].maxz == 3184));
    CHECK((portal[1].t1[2].x == 3000) && (portal[1].t1[2].z == 3184) && (portal[1].t2[2].y == 0) && (portal[1].t2[2].z == 3184));
}

/* each trigger works from one side, all over the shaft */
static void check_triggers(void)
{
    int i;

    start_game("the triggers");
    for (i = -1; i <= 1; i++)
    {
        MultiSignal *up = crossed(LAIR33, i * 3500 + 40, i * 3600, -11600, -11200), *down = crossed(LAIR33, i * 3500 + 40, i * 3600, 900, 500);

        CHECK((up != NULL) && (up == SIGNAL_FindSignal(levels[LAIR33], 400)));
        CHECK((down != NULL) && (down == SIGNAL_FindSignal(levels[LAIR33], 500)));
        CHECK(crossed(LAIR33, i * 3500 + 40, i * 3600, -11200, -11600) == NULL);
        CHECK(crossed(LAIR33, i * 3500 + 40, i * 3600, 500, 900) == NULL);
    }
}

/* --- the scenes --- */

static void check_path(long id, int frame, int x, int y, int z)
{
    Spline *path = find_intro(LAIR33, id)->multiSpline->positional;
    SVector point;

    CHECK((SplineSetDef2FrameNumber(path, &spline_def, (short)frame) == 0) && (SplineGetData(path, &spline_def, &point) != 0));
    CHECK((abs(point.x - x) <= 1) && (abs(point.y - y) <= 1) && (abs(point.z - z) <= 1));
}

static void check_paths(void)
{
    BSPTree *tree;
    int i, found = 0;

    start_game("the paths and floors");
    /* the rise is slow at its ends: a fifth of the frames is a tenth of the way */
    check_path(6514, 0, 2642, -418, 1065);
    check_path(6514, 10, 2642, -418, 1065 + 2484 * 104 / 1000);
    check_path(6514, 25, 2642, -418, 1065 + 1242);
    check_path(6513, 0, 0, 37, -11021);
    check_path(6519, 0, 0, 382, -1338);
    for (i = 0; i < levels[LAIR33]->terrain->numBSPTrees; i++)
    {
        static const struct { long spline; int x, z; } floor[3] = { { 6513, 0, -11154 }, { 6514, 2642, 1019 }, { 6519, 0, -1032 } };

        tree = &levels[LAIR33]->terrain->BSPTreeArray[i];
        if (tree->ID > 0)
        {
            BSPLeaf *leaf = (BSPLeaf *)tree->bspRoot;
            TVertex *v = &levels[LAIR33]->terrain->vertexList[leaf->faceList->face.v0];

            CHECK((tree->flags == 3) && (tree->splineID == floor[tree->ID - 1].spline) && (leaf->numFaces == 2));
            CHECK((leaf->faceList->textoff == 0xFFFF) && (leaf->sphere.position.x == floor[tree->ID - 1].x));
            CHECK((v->vertex.z == floor[tree->ID - 1].z) && (leaf->box.minZ == v->vertex.z) && (leaf->box.minX < v->vertex.x + 1));
            found++;
        }
    }
    CHECK(found == 3);
    CHECK((find_intro(LAIR33, 6522)->rotation.z == 713) && (find_intro(RETREAT6, 6526)->position.z == 3873));
    CHECK(strcmp(levels[LAIR33]->objectNameList, "spldum") == 0);
}

static void cross(int signal, int ticks)
{
    SIGNAL_FindSignal(levels[LAIR33], signal)->flags |= 1;
    run(1);
    SIGNAL_FindSignal(levels[LAIR33], signal)->flags &= ~1;
    run(ticks - 1);
}

/* the cathedral's scene with this room's objects, the ledge's fog and the way through the doorway */
static void check_ride(void)
{
    start_game("the ride up");
    cross(400, 100);
    expect("position raziel 0 0 -11220 floors 100\n"
           "play spldum#1 to 77\n"
           "wait 14\n"
           "camera campath#200 campath#201\n"
           "position raziel 2642 -418 1044 floors 110\n"
           "play spldum#2 to 44\n"
           "wait 3\n"
           "position raziel 4195 -983 3873 floors 000\n"
           "wait 22\n"
           "walk raziel 4607 -1084 3873\n"
           "wait 6\n"
           "position raziel 4428 -1040 3873 floors 000\n"
           "wait 2\n"
           "spline spldum#1 frame 1\n"
           "camera smooth 60\n"         /* no room of the Retreat takes a far camera back */
           "camera distance 1600\n"
           "camera tilt 5\n"
           "camera mode 13\n");
    CHECK(raziel.currentStreamUnitID == levels[RETREAT6]->streamUnitID);
    CHECK((levels[RETREAT6]->fogFar == 11000) && (levels[RETREAT6]->fogNear == 8671));
    cross(400, 5);
    expect("");             /* its condition: variable 4 */
    CHECK(gameTrackerX.wipeTime == 0);
}

static void check_fall(void)
{
    start_game("the way down");
    cross(500, 20);
    expect("position raziel 0 0 -775 floors 001\n"
           "spline spldum#3 frame 5\n"
           "wait 3\n"
           "camera campath#7 campath#6\n"
           "position raziel 0 0 -11894 floors 001\n");
    CHECK(gameTrackerX.wipeTime == 0);
}

static void check_fan(void)
{
    Event *fan;

    start_game("the fan");
    fan = levels[LAIR2]->PuzzleInstances->eventInstances[0];
    props[0].flags = 0x800;
    run(5);
    CHECK((props[0].flags & 0x800) && (gameTrackerX.gameFlags == 0));      /* off until lair9's puzzle */
    trace[0] = 0;
    waited = 0;
    fan->eventVariables[1] = 1;
    run(200);
    expect("post raziel 4000e 1\n"
           "camera campath#7 campath#8\n"
           "wait 150\n"
           "post raziel 4000e 0\n");
    CHECK(!(props[0].flags & 0x800) && (fan->eventVariables[3] == 1));

    /* a return: event 4 hides the blade as the room loads, and the scene is over */
    props[0].flags = 0x800;
    run(2);
    expect("");
    CHECK(!(props[0].flags & 0x800));
    CHECK(gameTrackerX.wipeTime == 0);
}

/* --- the door of retreat7 --- */

enum { LIFTED = 2106, DOOR_SOUND_ID = 6695 };

/* its group is the last one of the list */
static BSPTree *door_group(void)
{
    Terrain *terrain = levels[RETREAT7]->terrain;

    return &terrain->BSPTreeArray[terrain->numBSPTrees - 1];
}

/* 1 if a line through the doorway meets something, `up` over its middle: from the steps, or
 * from treat10. In both realms */
static int blocked(int steps, int up)
{
    int hits[2], realm;

    for (realm = 0; realm < 2; realm++)
    {
        SVECTOR in = { 7550, 0, (short)(1700 + up), 0 }, out = { 7750, -200, (short)(1700 + up), 0 };
        PCollideInfo line = { .newPoint = steps ? &out : &in, .oldPoint = steps ? &in : &out };
        LCollideInfo hit;

        gameTrackerX.gameData.asmData.MorphTime = 1000;
        gameTrackerX.gameData.asmData.MorphType = realm;
        hits[realm] = (COLLIDE_PointAndTerrainFunc(levels[RETREAT7]->terrain, &line, 0, NULL, 0, 0, &hit) != NULL);
    }
    CHECK(hits[0] == hits[1]);
    return hits[0];
}

static void stand(int room, int x, int y, int z)
{
    raziel.currentStreamUnitID = levels[room]->streamUnitID;
    raziel.position.x = (short)x;
    raziel.position.y = (short)y;
    raziel.position.z = (short)z;
}

/* The group has the door's faces, then their backs. A back shows at each corner what the front shows there. */
static void check_shut_door(void)
{
    Terrain *terrain;
    BSPLeaf *leaf;

    start_game("the shut door");
    CHECK(blocked(1, 0) && blocked(0, 0));
    terrain = levels[RETREAT7]->terrain;
    leaf = door_group()->startLeaves;
    CHECK((door_group()->ID == terrain->numBSPTrees - 1) && (door_group()->flags == 0));    /* COLLIDE_GetBSPTreeFlag has the number as the place */
    CHECK((leaf->numFaces == 2 * DOOR_FACES) && (terrain->BSPTreeArray[0].startLeaves->numFaces == pictures[RETREAT7].entries - DOOR_FACES));

    for (int i = 0; i < DOOR_FACES; i++)
    {
        TFace *front = &leaf->faceList[i], *back = front + DOOR_FACES;
        const TextureFT3 *there = (TextureFT3 *)((char *)terrain->StartTextureList + front->textoff), *here = (TextureFT3 *)((char *)terrain->StartTextureList + back->textoff);
        const short *spectral = &terrain->morphNormalIdx[front - terrain->faceList];

        CHECK((front->face.v0 == (DOOR_FACE + i) * 3) && (front->face.v1 == front->face.v0 + 1) && (front->face.v2 == front->face.v0 + 2));
        CHECK((back->face.v0 == front->face.v0) && (back->face.v1 == front->face.v2) && (back->face.v2 == front->face.v1));
        CHECK(((short)front->normal == -1) && ((short)back->normal == 1) && (spectral[0] == -1) && (spectral[DOOR_FACES] == 1));
        CHECK((here < (TextureFT3 *)terrain->EndTextureList) && (here->clut == there->clut) && (here->tpage == there->tpage));
        CHECK((here->u0 == there->u0) && (here->v0 == there->v0) && (here->u1 == there->u2) && (here->v1 == there->v2) && (here->u2 == there->u1) && (here->v2 == there->v1));
    }
}

/* one lift, with the two sounds */
static void check_near_door(void)
{
    BSPTree *group;
    Event *event;

    start_game("he comes up to the door");
    group = door_group();
    event = find_event(RETREAT7, 1);
    stand(RETREAT7, 5500, 2126, 80);        /* the foot of the steps */
    run(20);
    stand(RETREAT6, 7230, 396, 640);
    run(20);
    expect("");
    CHECK((group->localOffset.z == 0) && (event->eventVariables[0] == 0));

    stand(RETREAT7, 7230, 396, 640);
    run(50);
    expect("sound 6695 0 start\nsound 6695 1 start\n");
    CHECK((group->localOffset.z > LIFTED / 3) && (group->localOffset.z < LIFTED * 2 / 3) && (event->eventVariables[0] == 1));
    CHECK((gameTrackerX.gameFlags == 0) && blocked(1, group->localOffset.z));
    run(52);
    CHECK((group->localOffset.z == LIFTED) && (group->globalOffset.z == LIFTED));
    CHECK(!blocked(1, 0) && !blocked(0, 0) && blocked(1, LIFTED) && blocked(0, LIFTED));

    stand(RETREAT7, 5500, 2126, 80);
    run(5);
    stand(RETREAT7, 7230, 396, 640);
    run(50);
    expect("");
    CHECK(group->localOffset.z == LIFTED);
}

/* the room loads: the event has the variable of the save */
static void load_door(int opened)
{
    start_game(opened ? "he comes back to the open door" : "he comes back to the shut door");
    stand(RETREAT6, 0, 0, 0);
    find_event(RETREAT7, 1)->eventVariables[0] = (short)opened;
    levels[RETREAT7]->startUnitLoadedSignal->flags |= 1;
    run(1);
    levels[RETREAT7]->startUnitLoadedSignal->flags &= ~1;
    run(3);
    expect("");
    CHECK(door_group()->localOffset.z == (opened ? LIFTED : 0));
    CHECK((blocked(1, 0) == !opened) && (blocked(0, 0) == !opened));
}

static void check_door_sounds(void)
{
    const unsigned char *ids = built[RETREAT7][SNF].file;
    SFXMkr *marker;

    start_game("the door's sounds");
    marker = levels[RETREAT7]->SFXMarkerList;
    CHECK((levels[RETREAT7]->NumberOfSFXMarkers == 1) && (marker->uniqueID == DOOR_SOUND_ID));
    CHECK((abs(marker->pos.x - marker->pos.y - 7750) < 100) && (marker->pos.x > 7300) && (marker->pos.x < 8000));      /* in the doorway */
    CHECK((get16(ids + 0x0A) == 2) && (get16(ids + 0x14) == STONE_SFX) && (get16(ids + 0x16) == GRIND_SFX));
}

/* --- textures --- */

/* image `index` of `room` looks as before with the block of each room of `from` */
static void check_image(int room, int index, const unsigned char *before, unsigned int from, int exact)
{
    const unsigned char *after = (const unsigned char *)levels[room]->terrain->StartTextureList + index * ENTRY_SIZE;
    int there, u, v, k;

    CHECK((after[6] & 0x60) == (before[6] & 0x60));
    for (there = 0; there < ROOMS; there++)
    {
        const unsigned short *block = (const unsigned short *)(built[there][1].file + CRM_HEADER);
        long wrong = 0, texels = 0;

        if (!(from & (1u << there)))
        {
            continue;
        }
        for (v = 0; v <= before[9] - before[1]; v++)
        {
            for (u = 0; u <= before[4] - before[0]; u++, texels++)
            {
                int old = colour_at(before, blocks[room][0], u, v), new = colour_at(after, block, u, v);

                CHECK(((old == 0) == (new == 0)) && ((old & 0x8000) == (new & 0x8000)));
                for (k = 0; k < 15; k += 5)
                {
                    wrong += abs(((old >> k) & 31) - ((new >> k) & 31));
                }
            }
        }
        CHECK(exact ? (wrong == 0) : (wrong < texels * 3 / 2));    /* under half a step for each channel */
    }
}

/* The game draws no face that is 12288 away. The fog must end before that. */
static void check_fogs(void)
{
    start_game("the far walls are behind a fog, in both realms");
    check_fog(levels[LAIR2], 7000, 10000);
    check_fog(levels[RETREAT1], 8671, 11000);
    check_fog(levels[RETREAT2], 8671, 11000);
    check_fog(levels[RETREAT3], 10000, 11500);
    check_fog(levels[RETREAT4], 0, 0);          /* its own stays, which is empty here */
}

static void check_textures(void)
{
    start_game("the textures and the music");
    CHECK((memcmp(levels[LAIR32]->dynamicMusicName, "ml", 3) == 0) && (memcmp(levels[LAIR33]->dynamicMusicName, "ml", 3) == 0));
    for (int room = LAIR33; room < LEVELS; room++)
    {
        CHECK(first_clash(moves, COUNT(moves), copies, COUNT(copies), room) < 0);
        CHECK((room == LAIR33) || (memcmp(levels[room]->dynamicMusicName, "kn", 3) == 0));
        for (int i = (room == LAIR33) ? 1 : (room <= RETREAT7) ? 2 : 0; i < pictures[room].entries; i++)
        {
            check_image(room, i, pictures[room].entry[i], pictures[room].rooms[i], !(pictures[room].entry[i][6] & 0x80) && !(pictures[room].entry[i][7] & 1));      /* 16 colours */
        }
    }
    check_image(LAIR33, 0, shaft_entry[0], 1 << LAIR33 | 1 << RETREAT6, 1);
    check_image(RETREAT6, 0, retreat6_entry[0], 1 << LAIR33 | 1 << RETREAT6 | 1 << RETREAT7, 1);
    check_image(RETREAT6, 1, retreat6_entry[1], 1 << LAIR33 | 1 << RETREAT6 | 1 << RETREAT7, 0);
    check_image(RETREAT7, 0, retreat7_entry[0], 1 << RETREAT6 | 1 << RETREAT7 | 1 << RETREAT8, 1);
    check_image(RETREAT7, 1, retreat7_entry[1], 1 << RETREAT6 | 1 << RETREAT7 | 1 << RETREAT8 | 1 << TREAT10, 0);
}

/* the three rooms have light as the ones beside them */
static void check_light(void)
{
    static const int dark[] = { LAIR32, LAIR33, TREAT14 };

    scenario = "light in the spectral realm";
    for (int i = 0; i < COUNT(dark); i++)
    {
        Terrain *terrain = levels[dark[i]]->terrain;

        for (int v = 0; v < 3; v++)
        {
            CHECK(terrain->vertexList[v].r0 == v * 40);
            CHECK((terrain->MorphColorList[v].morphColor15 & 0x7FFF) == ((dark[i] == TREAT14) ? (4 + v * 3) << 10 : (2 + v * 5) << 5));
        }
    }
}

/* --- refusals --- */

static long textures_of(int room) { return g32(&rooms[room], g32(&rooms[room], 0) + T_TEXSTART); }
static long signals_of(int room) { return g32(&rooms[room], g32(&rooms[room], 0) + T_SIGNALS); }
static long intros_of(int room) { return g32(&disc[room], offsetof(Level, introList)); }
static long event_of(Drm *d) { return g32(d, g32(d, offsetof(Level, PuzzleInstances)) + 4); }

static void no_file(int file) { missing = file; }
static void short_textures(int room) { cut = room; }
static void other_doorway(int num) { p16(&rooms[LAIR33], signals_of(LAIR33) + 40 + 4, num); }
static void other_trigger(int num) { p16(&rooms[RETREAT6], signals_of(RETREAT6) + 12 + 4, num); }
static void other_image(int room) { rooms[room].body[textures_of(room) + 2] ^= 1; }
static void other_depth(int bits) { rooms[RETREAT7].body[textures_of(RETREAT7) + 6] ^= bits; }
static void own_event(int room) { point_at(&rooms[room], offsetof(Level, PuzzleInstances), append(&rooms[room], 4)); }
static void own_group(int id) { p16(&rooms[LAIR33], g32(&rooms[LAIR33], g32(&rooms[LAIR33], 0) + T_TREES) + 0x1A, id); }
static void other_ride(int letter) { disc[IN_CATHY15].body[intros_of(IN_CATHY15)] = letter; }
/* a ride that ends without this statement of the camera */
static void other_end(int attribute)
{
    static const short distance[] = { CAMERA(ATTR_DISTANCE), 12, 3700 }, mode[] = { CAMERA(ATTR_MODE), 12, 13 };
    const short *words = (attribute == ATTR_DISTANCE) ? distance : mode;
    Drm *d = &disc[IN_CATHY15];
    long at = 0;

    while ((at + (long)sizeof(distance) < d->size) && (memcmp(d->body + at, words, sizeof(distance)) != 0))
    {
        at += 2;
    }
    CHECK(at + (long)sizeof(distance) < d->size);
    p16(d, at + 4 * 2, ATTR_SMOOTH);
}
static void other_opening(int letter) { disc[IN_CATHY8].body[intros_of(IN_CATHY8) + INTRO_SIZE] = letter; }
static void other_unit(int id) { p32(&disc[IN_CATHY8], g32(&disc[IN_CATHY8], g32(&disc[IN_CATHY8], event_of(&disc[IN_CATHY8]) + offsetof(Event, instanceList))) + 4, id); }
static void fewer_actions(int actions) { disc[IN_CATHY8].body[event_of(&disc[IN_CATHY8]) + 4] = actions; }
static void no_objects(int room) { p32(&rooms[room], offsetof(Level, objectNameList), 0); }
static void more_objects(int count) { p32(&rooms[LAIR2], g32(&rooms[LAIR2], 0) + offsetof(Terrain, numIntros), count); }
static void lost_objects(int past) { p32(&rooms[LAIR2], offsetof(Level, objectNameList), rooms[LAIR2].size + past); }
static void more_events(int count) { p32(&disc[IN_CATHY8], g32(&disc[IN_CATHY8], offsetof(Level, PuzzleInstances)), count); }
static void one_colour(int room)
{
    Drm *d = &rooms[room];

    for (long v = 0; v < g32(d, g32(d, 0) + T_NUMVERTICES); v++)
    {
        memset(d->body + g32(d, g32(d, 0) + T_VERTICES) + v * VERTEX_SIZE + 8, 40, 3);
    }
}

/* a face of the door goes on outside it, or one more is in it */
static void less_door(int face) { put_corner(&rooms[RETREAT7], face, 0, 100); }
static void more_door(int face) { for (int c = 0; c < 3; c++) { put_corner(&rooms[RETREAT7], face, c, c); } }
static void no_signal(int room) { p32(&rooms[room], offsetof(Level, startUnitLoadedSignal), 0); }
static void other_stone(int id) { p32(&disc[IN_SKINNR14], g32(&disc[IN_SKINNR14], L_SOUNDS + 4) + 4, id); }

static void other_tiles(int count) { lair2_tiles = count; }
static void other_leaf(int ok) { lair2_door = ok; }
static void other_lever(int ok) { lair2_levers = ok; }
static void other_line(int ok) { summit_line = ok; }
static void no_gate(int object) { silent = object; }
static void other_fan(int number) { p16(&rooms[LAIR2], event_of(&rooms[LAIR2]), number); }

#define NO_FILE(room)   room " is missing or not as expected"
#define NO_DOORWAY  "the doorways are not as expected"
#define NO_IMAGE    "the textures are not as expected"
#define NO_RIDE     "lair33 has scenes already, or its triggers or the disc's cathy15 are not as expected"
#define NO_FAN      "lair2's fan or the disc's cathy8 is not as expected"
#define NO_LEAF     "the doors of lair2 are not as expected"
#define NO_DOOR     "retreat7's door or the disc's skinnr14 is not as expected"

static const Refusal refusals[] =
{
    { "no retreat7", no_file, RETREAT7 * 2, NO_FILE("retreat7") },
    { "no textures of treat10", no_file, TREAT10 * 2 + 1, NO_FILE("treat10") },
    { "textures of retreat8 that end early", short_textures, RETREAT8, NO_FILE("retreat8") },
    { "another doorway in lair33", other_doorway, 78, NO_DOORWAY },
    { "another trigger in retreat6", other_trigger, 78, NO_DOORWAY },
    { "another image in retreat7", other_image, RETREAT7, NO_IMAGE },
    { "an image of retreat7 with more colours", other_depth, 0x80, NO_IMAGE },
    { "another image in treat14", other_image, TREAT14, NO_IMAGE },
    { "an event in lair33", own_event, LAIR33, NO_RIDE },
    { "a terrain group 2 in lair33", own_group, 2, NO_RIDE },
    { "no event 7 in lair2", other_fan, 8, NO_FAN },
    { "lair2 has one turned tile more", other_tiles, 46, "the tiles of lair2 are not as expected" },
    { "another door in lair2", other_leaf, 0, NO_LEAF },
    { "another scene of lair2's levers", other_lever, 0, NO_LEAF },
    { "no place for the scene in retreat1", other_line, 0, "retreat1 has no place for the scene after the third Kain fight" },
    { "a gate without sounds", no_gate, 1, NO_LEAF },
    { "no cathy8", no_file, ROOMS * 2 + IN_CATHY8, NO_FILE("cathy8") },
    { "another object in cathy15's scene", other_ride, 'x', NO_RIDE },
    { "no distance at the end of cathy15's scene", other_end, ATTR_DISTANCE, NO_RIDE },
    { "no mode at the end of cathy15's scene", other_end, ATTR_MODE, NO_RIDE },
    { "another camera in cathy8's scene", other_opening, 'x', NO_FAN },
    { "another unit's event in cathy8's scene", other_unit, 7, NO_FAN },
    { "fewer actions in cathy8", fewer_actions, 3, NO_FAN },
    { "more objects than bytes in lair2", more_objects, 100000, NO_FILE("lair2") },
    { "lair2's object list is outside the file", lost_objects, 4, NO_FILE("lair2") },
    { "more events than bytes in cathy8", more_events, 0x7FFFFFFF, NO_FILE("cathy8") },
    { "a treat13 of one colour", one_colour, TREAT13, "the light of lair32, lair33 or treat14 is not as expected" },
    { "no object list in lair33", no_objects, LAIR33, "lair33 is not as expected" },
    { "a door of 16 faces", less_door, DOOR_FACE, NO_DOOR },
    { "a door of 18 faces", more_door, DOOR_FACE + DOOR_FACES, NO_DOOR },
    { "an event in retreat7", own_event, RETREAT7, NO_DOOR },
    { "no signal when retreat7 loads", no_signal, RETREAT7, NO_DOOR },
    { "no skinnr14", no_file, ROOMS * 2 + IN_SKINNR14, NO_FILE("skinnr14") },
    { "no sfx list of skinnr14", no_file, ROOMS * 2 + IN_SKINNR14_SNF, NO_FILE("skinnr14") },
    { "no sfx of skinnr14", no_file, ROOMS * 2 + IN_SKINNR14_SMF, NO_FILE("skinnr14") },
    { "another sound marker in skinnr14", other_stone, 2313, NO_DOOR },
};

int main(void)
{
    char report[256];

    scenario = "the report";
    make_images();
    CHECK((build(report, sizeof(report)) == 1) && (strcmp(report, "two doorways, the ride up and the way down, lair2's fan, and retreat7's door") == 0));
    CHECK((added == LEVELS + ROOMS - 2 + 4) && (objects == 2));      /* lair2 and lair32 keep their blocks. lair2 and retreat7 have sounds */
    check_link();
    check_triggers();
    check_paths();
    check_ride();
    check_fall();
    check_fan();
    check_shut_door();
    check_near_door();
    load_door(1);
    load_door(0);
    check_door_sounds();
    check_textures();
    check_fogs();
    check_light();
    for (int i = 0; i < COUNT(refusals); i++)
    {
        check_refusal(&refusals[i]);
    }
    free_units();
    return 0;
}
