/* uncut_smokestack.c: the canyon's door, its script and its place for each
 * texture. The file is included, for its static functions and its table. */
#include "../../../src/uncut/uncut_smokestack.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"

/* An object's file with one model: the lists have room, and are empty. Returns the offset of its corners. */
static long make_model(Drm *d, int corners, int segments)
{
    long model, list;

    memset(d, 0, sizeof(*d));
    append(d, 0x40);
    model = append(d, 0x40);
    list = append(d, 4);
    point_at(d, 0x0C, list);
    point_at(d, list, model);
    p32(d, model, corners);
    point_at(d, model + 0x04, append(d, corners * 8));
    p32(d, model + 0x08, 1);
    point_at(d, model + 0x0C, append(d, 6));
    p32(d, model + 0x18, segments);
    point_at(d, model + 0x1C, append(d, segments * 0x18));

    return ptr(d, model + 0x04);
}

static void put_corner(Drm *d, long at, double x, double y, int z)
{
    p16(d, at, (int)rint(x));
    p16(d, at + 2, (int)rint(y));
    p16(d, at + 4, z);
}

/* --- the door's shape --- */

#define ROWS            5
#define COLUMNS         8       /* four on each side of the door */

/* a slab as wide as the disc's, at its angle and with its origin at a corner */
static void make_slab(Drm *d, int corners)
{
    double c = cos(DOOR_TURN * TURN), s = sin(DOOR_TURN * TURN);
    static const short along[4] = { 3, 636, 1270, 1903 }, up[ROWS] = { 0, 640, 1280, 1916, 1920 };
    long at = make_model(d, corners, 1);
    int i;

    for (i = 0; i < corners; i++)
    {
        double x = along[i % 4], y = (i % COLUMNS < 4) ? 0 : 310;

        put_corner(d, at + i * 8, x * c + y * s, y * c - x * s, up[i / COLUMNS]);
    }
}

static void test_shape(void)
{
    double c = cos(DOOR_TURN * TURN), s = sin(DOOR_TURN * TURN);
    Drm d;
    int i;

    scenario = "the door has the arch's shape";
    make_slab(&d, ROWS * COLUMNS);
    CHECK(fit_arch(&d));

    for (i = 0; i < ROWS * COLUMNS; i++)
    {
        long v = ptr(&d, ptr(&d, ptr(&d, 0x0C)) + 4) + i * 8;
        int x = g16(&d, v), y = g16(&d, v + 2), z = g16(&d, v + 4), column = i % 4;
        double along = x * c - y * s - DOOR_MIDDLE, across = x * s + y * c;
        double want = (column == 1) ? 636 - DOOR_MIDDLE : (column == 2) ? 1270 - DOOR_MIDDLE : ((column == 0) ? -1 : 1) * (960 - z / 4.0);

        CHECK(fabs(along - want) <= 1.5);
        CHECK(fabs(across - ((i % COLUMNS < 4) ? 0 : 310)) <= 1.5);
    }

    drm_free(&d);
    scenario = "another model";
    make_slab(&d, ROWS * COLUMNS - 1);
    CHECK(!fit_arch(&d));
    drm_free(&d);
}

/* --- the door's script --- */

static const SmallObject lair_object[] = { { "plswtch", 0, 541, { 0 }, 0 }, { "dndoor", 3, 542, { 100, 200, 300 }, 0 } };
static const SmallObject canyon_object[] = { { "raziel", 0, 1, { 0 }, 0 }, { "", 0, 0, { 0 }, 0 }, { "", 0, 0, { 0 }, 0 }, { "", 0, 0, { 0 }, 0 }, { "", 0, 0, { 0 }, 0 } };
static const SmallRoom lair = { "lair7", 0, NULL, 0, lair_object, COUNT(lair_object), 0, 0 };
static const SmallRoom new_canyon = { "mrlock2", 0, NULL, 0, canyon_object, COUNT(canyon_object), 0, 1 };

enum { O_SWITCH, O_SCENE, O_DOOR };

static void make_lair(Drm *d)
{
    static const short pulled[] = { IF, OBJ(O_SWITCH), ATTR(ATTR_SWITCHON), NUM(1), AND, ENDIF };
    static const short open[] = { DO, VARIABLE(O_SCENE, 0), NUM(6), SET, OBJ(O_DOOR), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(40), SET, DONE };
    long ev, unit = hash_unit("lair7");

    small_room(d, &lair);
    ev = add_event(d, 2);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 541);
    event_object(d, ev, EVENT_ID_EVENT, 2, unit, 0);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, 542);
    add_action(d, ev, pulled, COUNT(pulled), open, COUNT(open), NULL);
}

static long object_of(Drm *d, int event, int i)
{
    return ptr(d, ptr(d, find_event(d, event) + E_OBJECTS) + i * 4);
}

/* where the statement is in the scene. It is there one time. */
static int only_place(const short *w, int n, const short *statement, int words)
{
    int at = find_statement(w, n, 0, statement, words);

    CHECK((at > 0) && (find_statement(w, n, statement_end(w, n, at), statement, words) < 0));

    return at;
}

/* the end of the path of the object with that ID, from the first key (0) or the last one (1) */
static void path_end(Drm *d, long id, int last, int at[3])
{
    long keys = ptr(d, ptr(d, ptr(d, intro_of(d, id) + I_PATH)));
    int k;

    CHECK(g16(d, keys) == 120);

    for (k = 0; k < 3; k++)
    {
        at[k] = g16(d, keys + last * 0x20 + 2 + k * 2);
    }
}

/* The frame of the scene in which the statement runs. It is there one time. */
static int frame_of(const short *w, int n, const short *statement, int words)
{
    static const short timer[] = { GAME, ATTR(ATTR_TIMER) };
    int place = only_place(w, n, statement, words), frame = 0, at = -1;

    while (((at = find_statement(w, n, (at < 0) ? 0 : statement_end(w, n, at), timer, COUNT(timer))) >= 0) && (at < place))
    {
        frame += w[at + 3];
    }

    return frame;
}

/* The door opens and grinds from the pull on, while the camera goes from the switch to it. It is
 * open when the camera arrives. Then he gets his controls back. */
static void check_pan(Drm *d)
{
    static const short start[] = { CAMERA_START }, stop[] = { PLAYER, ATTR(ATTR_STOPCONTROL), END }, open[] = { OBJ(O_DOOR), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(40), SET };
    static const short grinds[] = { SOUND(O_DOOR, 0, ATTR_START), END }, again[] = { SOUND(O_DOOR, 1, ATTR_START), END };
    static const short restore[] = { CAMERA(ATTR_RESTOREMODE), END }, control[] = { PLAYER, ATTR(ATTR_STARTCONTROL), END };
    static const short halt[] = { GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END }, resume[] = { GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END };
    static const short bars[] = { GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END }, no_bars[] = { GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END };
    static const short path[] = { CAMERA(ATTR_SPLINE0), OBJ(ANY), SET }, target[] = { CAMERA(ATTR_SPLINE1), OBJ(ANY), SET };
    short w[128];
    int n = words_of(d, 2, E_ACTIONS, 0, w, COUNT(w)), at[4][3], second, k;

    scenario = "the door opens and grinds as soon as the switch is on";
    CHECK((frame_of(w, n, open, COUNT(open)) == 0) && (frame_of(w, n, grinds, COUNT(grinds)) == 0));
    second = frame_of(w, n, again, COUNT(again));
    CHECK((second > 0) && (second < DOOR_FRAMES));

    scenario = "the camera goes from the switch to the open door";
    CHECK(only_place(w, n, path, COUNT(path)) < only_place(w, n, start, COUNT(start)));
    CHECK(only_place(w, n, start, COUNT(start)) < only_place(w, n, stop, COUNT(stop)));     /* or one frame shows Raziel */
    CHECK((frame_of(w, n, start, COUNT(start)) == 0) && (frame_of(w, n, stop, COUNT(stop)) == 0) && (frame_of(w, n, halt, COUNT(halt)) == 0));
    CHECK(frame_of(w, n, restore, COUNT(restore)) > 120);
    CHECK(only_place(w, n, restore, COUNT(restore)) < only_place(w, n, control, COUNT(control)));
    CHECK(only_place(w, n, halt, COUNT(halt)) < only_place(w, n, resume, COUNT(resume)));
    CHECK(only_place(w, n, bars, COUNT(bars)) < only_place(w, n, no_bars, COUNT(no_bars)));
    CHECK((w[0] == 8) && (w[n - 1] == DONE));

    CHECK(g32(d, object_of(d, 2, w[only_place(w, n, path, COUNT(path)) + COUNT(path) - 3]) + 8) == 6538);
    CHECK(g32(d, object_of(d, 2, w[only_place(w, n, target, COUNT(target)) + COUNT(target) - 3]) + 8) == 6539);

    for (k = 0; k < 4; k++)
    {
        path_end(d, 6538 + k % 2, k / 2, at[k]);
    }

    /* The canyon's fog starts at 6500. He looks at the switch first, and at the middle of the door at the end */
    CHECK((abs(at[1][0] + 3357) < 50) && (abs(at[1][1] + 7870) < 50) && (abs(at[1][2] - 2941) < 100) && (at[1][1] - at[0][1] < 6500));
    CHECK((at[3][0] == -3688) && (at[3][1] == -13055) && (at[3][2] > FLOOR_Z) && (at[3][2] < FLOOR_Z + 1920) && (at[3][1] - at[2][1] < 6500) && (at[2][2] > FLOOR_Z));
}

static void test_door(void)
{
    Drm d, lair7;
    long it, keys;
    short w[128];
    int n, i;

    scenario = "the switch opens the door";
    make_lair(&lair7);
    small_room(&d, &new_canyon);
    CHECK(add_door(&d, ptr(&d, T(&d) + 0x0C) + INTRO_SIZE, &lair7));

    it = find_intro(&d, NEW_DOOR, 0);
    CHECK((it != 0) && (g32(&d, it + 0x14) == DOOR_ID) && (g16(&d, it + 0x1C) == DOOR_TURN) && (g16(&d, it + 0x24) == FLOOR_Z));
    CHECK((g16(&d, it + 0x20) + DOOR_MIDDLE == -3688) && (g16(&d, it + 0x22) > -13364) && (g16(&d, it + 0x22) + 320 < -11384));    /* in the tunnel */
    keys = ptr(&d, ptr(&d, ptr(&d, it + 0x38)));
    CHECK((g16(&d, keys) == DOOR_FRAMES) && (g16(&d, keys + 6) == FLOOR_Z) && (g16(&d, keys + 0x20 + 6) < FLOOR_Z - 1920));
    it = find_intro(&d, "plswtch", 0);
    CHECK((it != 0) && (g32(&d, it + 0x14) == 6536) && (g16(&d, it + 0x20) == -3357) && (g16(&d, it + 0x24) == 2561));
    CHECK((g16(&d, it + 0x22) > -7893) && (g16(&d, it + 0x22) < -7846));       /* on the balcony's new wall, which leans back */

    CHECK(d.body[find_event(&d, 2) + 4] == 2);
    words_of(&d, 2, E_CONDITIONS, 0, w, COUNT(w));
    CHECK((g32(&d, object_of(&d, 2, w[3]) + 8) == SWITCH_ID) && (g32(&d, object_of(&d, 2, w[3]) + 4) == hash_unit("mrlock2")));
    check_pan(&d);

    scenario = "an open door is open after a return";
    n = words_of(&d, 2, E_ACTIONS, 1, w, COUNT(w));
    {
        const short want[] = { DO, OBJ(w[3]), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(DOOR_FRAMES), SET, DONE };

        CHECK((n == COUNT(want)) && (memcmp(w, want, sizeof(want)) == 0) && (g32(&d, object_of(&d, 2, w[3]) + 8) == DOOR_ID));
    }
    words_of(&d, 2, E_CONDITIONS, 1, w, COUNT(w));
    CHECK((g16(&d, object_of(&d, 2, w[3]) + 2) == -4) && (g16(&d, object_of(&d, 2, w[8]) + 2) == 2) && (w[13] == 1));

    scenario = "the Smokestack's doors sink";
    CHECK(!sink_door(&lair7, 2) && sink_door(&lair7, 3));
    it = find_intro(&lair7, "dndoor", 3);
    keys = ptr(&lair7, ptr(&lair7, ptr(&lair7, it + 0x38)));
    CHECK(g32(&lair7, it + 0x14) == 542);

    for (i = 0; i < 3; i++)
    {
        CHECK((g16(&lair7, it + 0x20 + i * 2) == 100 * (i + 1)) && (g16(&lair7, keys + 2 + i * 2) == 100 * (i + 1)));
    }

    CHECK((g16(&lair7, keys + 0x26) < 300 - 1920) && !sink_door(&lair7, 3));    /* one path is enough */

    drm_free(&d);
    drm_free(&lair7);
}

/* the disc's canyon: Raziel's start, the objects that come along, and six that do not */
static void test_heights(void)
{
    enum { ALL = 1 + COUNT(contents) + MARKERS };
    static const struct { const char *name; int num, up; } want[] = { { "sluagh", 1, -640 }, { "sluagh", 2, -640 }, { "ronin", 1, -15 }, { "ronin", 2, -355 },
        { "boldasd", 1, 0 }, { "boldasd", 2, 166 }, { "boldasd", 5, 188 }, { "boldasd", 6, 121 }, { "blaze", 2, -721 }, { "blaze", 3, -721 } };
    SmallObject all[ALL] = { { "raziel", 0, 1, { 0 }, 0 } };
    SmallRoom before = { "mrlock2", 0, NULL, 0, all, ALL, 0, 0 }, after = { "mrlock2", 9, NULL, 0, all, 1, 0, 1 };
    Drm d, disc;
    int i;

    for (i = 1; i < ALL; i++)
    {
        all[i] = (SmallObject){ (i <= COUNT(contents)) ? contents[i - 1].name : "gone", (i <= COUNT(contents)) ? contents[i - 1].num : i, 100 + i, { i, i, -5000 }, 0 };
    }

    scenario = "the objects stand on April's floor";
    small_room(&disc, &before);
    small_room(&d, &after);
    CHECK(take_place(&d, &disc, "mrlock2", &canyon, 0, 2) != 0);

    for (i = 0; i < COUNT(want); i++)
    {
        CHECK(g16(&d, find_intro(&d, want[i].name, want[i].num) + 0x24) == -5000 + want[i].up);
    }

    drm_free(&d);
    drm_free(&disc);
}

/* The disc's fires have their fireplaces in the groups 2, 3 and 5. In the new room each fire is somewhere else. */
static void test_fireplaces(void)
{
#define HEARTH(x, y, z)     { { { (x) - 300, y, z }, { (x) + 300, y, z }, { (x) + 300, y, (z) + 200 }, { (x) - 300, y, (z) + 200 } }, 0, NULL }
    static const Piece4 floor[] = { HEARTH(0, 0, 0) }, disc_piece[] = { HEARTH(0, 0, 0), HEARTH(-9000, -9000, 100), HEARTH(-9000, -9100, 100), HEARTH(-1500, -13000, 900), HEARTH(-4500, -9900, 900) };
    static const SmallObject old_fire[] = { { "blaze", 1, 1, { -9000, -9000, 130 }, 0 }, { "blaze", 2, 2, { -1500, -13000, 1130 }, 0 }, { "blaze", 3, 3, { -4500, -9900, 1130 }, 0 } };
    static const SmallObject fire[] = { { "blaze", 1, 1, { -9000, -9000, 130 }, 0 }, { "blaze", 2, 2, { 700, 800, 330 }, 0 }, { "blaze", 3, 3, { -700, 800, 330 }, 0 } };
    static const SmallRoom before = { "mrlock2", 0, disc_piece, COUNT(disc_piece), old_fire, 3, 5, 0 }, after = { "mrlock2", 0, floor, 1, fire, 3, 0, 0 };
    static const struct { int group, face, faces, x, y, z; } want[] = { { 2, 2, 2, -9000, -9000, 100 }, { 3, 4, 2, -9000, -9100, 100 }, { 5, 6, 4, 700, 800, 100 }, { 5, 6, 4, -700, 800, 100 } };
    static const int box[6] = { -10000, -14000, 0, 0, 0, 2000 };
    Drm d, disc;
    int i, k, at[3];

    scenario = "a flame has its fireplace under it";
    small_room(&disc, &before);
    small_room(&d, &after);
    add_empty_groups(&d, 0, 5);

    for (i = 0; i < 3; i++)     /* the disc's groups have these faces */
    {
        put_tree(&disc, want[i].group, want[i].face, want[i].faces, box, 0, want[i].group);
    }

    CHECK(add_fireplaces(&d, &disc) && !d.bad && (g32(&d, T(&d) + T_NUMFACES) == 2 + 8));

    for (i = 0; i < COUNT(want); i++)
    {
        long tree = find_tree(&d, want[i].group), leaf;
        int seen = 0;

        for (leaf = ptr(&d, tree + 4); leaf < ptr(&d, tree + 8); leaf += LEAF_SIZE)
        {
            for (k = 0; k < g16(&d, leaf + 0xC); k++)
            {
                corner(&d, ptr(&d, leaf + 8) + k * FACE_SIZE, 0, at);
                seen += (at[0] == want[i].x - 300) && (at[1] == want[i].y) && (at[2] == want[i].z);
            }
        }

        CHECK(seen == 2);       /* both halves of a piece start at its low corner */
    }

    drm_free(&d);

    scenario = "a canyon without a fire";
    small_room(&d, &after);
    add_empty_groups(&d, 0, 5);
    p32(&d, find_intro(&d, "blaze", 3) + 0x10, 9);
    CHECK(!add_fireplaces(&d, &disc));
    drm_free(&d);
    drm_free(&disc);
}

/* An object's file with two sounds that a script starts, as in SOUND.c. Returns the offset of the sounds. */
static long make_grinder(Drm *d)
{
    long at;
    int i;

    memset(d, 0, sizeof(*d));
    append(d, 0x40);
    at = append(d, 36);
    point_at(d, 0x28, at);
    p32(d, 0x2C, 4);
    d->body[at] = 190;
    d->body[at + 1] = 239;
    d->body[at + 2] = 2;

    for (i = 0; i < 2; i++)
    {
        p16(d, at + 4 + i * 16, 0x101);     /* an event's sound, with one ID */
        p16(d, at + 10 + i * 16, -500 - i);
        p16(d, at + 18 + i * 16, 31 + i);
    }

    return at;
}

/* the sounds of the door's copy */
static void test_sounds(void)
{
    static const struct { const char *name; short at, value; } wrong[] =
    {
        { "no sound data", 0, 0 }, { "three sounds", 2, 3 }, { "a first sound that repeats", 4, 0x100 }, { "a second sound that repeats", 20, 0x100 },
        { "a first sound with two IDs", 4, 0x201 }, { "a second sound with two IDs", 20, 0x201 }
    };
    Drm door, disc;
    long at, from;
    int i;

    scenario = "the door has the two sounds of the disc's";
    from = make_grinder(&disc);
    make_model(&door, 1, 1);
    p32(&door, 0x2C, 0x100);
    CHECK(take_sounds(&door, &disc));
    at = ptr(&door, 0x28);
    CHECK((at > 0) && (memcmp(door.body + at, disc.body + from, 36) == 0) && (g32(&door, 0x2C) == 0x104));
    drm_free(&door);
    drm_free(&disc);

    for (i = 0; i < COUNT(wrong); i++)
    {
        scenario = wrong[i].name;
        from = make_grinder(&disc);
        make_model(&door, 1, 1);
        p16(&disc, from + wrong[i].at, wrong[i].value);
        CHECK(!take_sounds(&door, &disc));
        drm_free(&door);
        drm_free(&disc);
    }

    scenario = "sounds that go past the end of the file";
    make_grinder(&disc);
    make_model(&door, 1, 1);
    disc.size -= 4;
    CHECK(!take_sounds(&door, &disc));
    drm_free(&door);

    scenario = "an object without sounds";
    make_model(&door, 1, 1);
    p32(&disc, 0x28, 0);
    CHECK(!take_sounds(&door, &disc));
    drm_free(&door);
    drm_free(&disc);
}

/* the places where ronin 2 walks, and the door's name */
static void test_walk_and_name(void)
{
    static const SmallRoom plan = { "mrlock2", 0, NULL, 0, NULL, 0, 0, 0 };
    static const short place[3] = { -3700, -12000, -4990 };
    Drm d, disc;
    int i;

    scenario = "ronin 2 walks on April's floor";
    small_room(&disc, &plan);
    small_room(&d, &plan);

    for (i = 0; i < 6; i++)
    {
        CHECK(!add_walk(&d, &disc));        /* the disc has six places */
        disc.bad = 0;
        add_plan_marker(&disc, place, 1 + i);
    }

    p32(&d, L_PLAN_MARKERS, 0);
    CHECK(add_walk(&d, &disc) && (g32(&d, L_PLAN_MARKERS) == 6));

    for (i = 0; i < 6; i++)
    {
        static const short z[6] = { -5574, -4692, -5149, -5298, -5173, -5230 };
        long at = ptr(&d, L_PLAN_MARKERS + 4) + i * 8;

        CHECK((g16(&d, at) == -3700) && (g16(&d, at + 2) == ((i == 0) ? -14000 : -12000)) && (g16(&d, at + 4) == z[i]) && (g16(&d, at + 6) == 1 + i));
    }

    drm_free(&d);
    drm_free(&disc);

    scenario = "the door's copy has its own name";
    memset(&d, 0, sizeof(d));
    append(&d, 24);
    CHECK(!rename_door(&d));
    memcpy(d.body + 8, "dndoor__dndoor", 14);
    CHECK(rename_door(&d) && (memcmp(d.body + 8, NEW_DOOR "_dndoor", 14) == 0));
    drm_free(&d);
}

/* lair9 has a wall with light and the doors, which have none. February's doors show the grates. */
static void test_grates(void)
{
    enum { DOORS = GRATE_FACES / 2, FAR = DOORS + 1 };
    Piece4 piece[DOORS + 2];
    const SmallRoom plan = { "lair9", 0, piece, COUNT(piece), NULL, 0, 0, 0 };
    const Picture old = { 128, 0, 64, 64, 0, 432, 0, 0 }, grate = { GRATE->toX, GRATE->toY, GRATE->w, GRATE->h, 0, GRATE->toClutX, GRATE->toClutY, 0 };
    Drm d, february;
    Drm *const both[] = { &d, &february };
    int i, k;

    for (i = 0; i < COUNT(piece); i++)      /* the last two are the walls outside the box */
    {
        short x = (short)((i == DOORS) ? -3300 : (i == FAR) ? 5000 : -2900 + i * 80);

        piece[i] = (Piece4){ { { x, 0, 0 }, { x, 90, 0 }, { x, 90, 190 }, { x, 0, 190 } }, 0, NULL };
    }

    scenario = "lair9's doors are grates, with the light of the wall beside them";

    for (k = 0; k < 2; k++)
    {
        small_room(both[k], &plan);
        point_at(both[k], T(both[k]) + T_MORPHCOLOR, append(both[k], COUNT(piece) * 4 * 2));

        for (i = 0; i < COUNT(piece); i++)
        {
            put_picture(both[k]->body + ptr(both[k], T(both[k]) + T_TEXSTART) + i * ENTRY_SIZE, (k == 0) ? &old : &grate, 31);
        }

        for (i = 0; i < COUNT(piece) * 4; i++)
        {
            /* 4 of 31 in all three colours is no light. The near wall is green, and the far one blue. */
            put_light(both[k], i, (int[6]){ 50, 60, 70, 4, (i / 4 == DOORS) ? 20 : 4, (i / 4 == FAR) ? 20 : 4 });
        }
    }

    CHECK(take_grates(&d, &february) && !d.bad);

    for (i = 0; i < COUNT(piece) * 2; i++)
    {
        long face = ptr(&d, T(&d) + T_FACES) + i * FACE_SIZE;
        const unsigned char *e = d.body + ptr(&d, T(&d) + T_TEXSTART) + (g16(&d, face + 10) & 0xFFFF);
        const unsigned char *want = ((i / 2 < DOORS) ? &february : &d)->body + ptr((i / 2 < DOORS) ? &february : &d, T((i / 2 < DOORS) ? &february : &d) + T_TEXSTART) + i / 2 * ENTRY_SIZE;
        int light[6];

        CHECK(memcmp(e, want, ENTRY_SIZE) == 0);
        get_light(&d, g16(&d, face), light);
        CHECK((light[0] == 50) && (light[1] == 60) && (light[2] == 70) && (light[3] == 4));
        CHECK((i / 2 >= DOORS) || (light[4] + light[5] == 24));
    }

    {
        int near[6], far[6];

        get_light(&d, 0, near);
        get_light(&d, (DOORS - 1) * 4, far);
        CHECK((near[4] == 20) && (far[5] == 20));       /* the first door is at -2900, the last one at 2060 */
    }

    scenario = "a door that February does not have";
    drm_free(&d);
    small_room(&d, &plan);
    point_at(&d, T(&d) + T_MORPHCOLOR, append(&d, COUNT(piece) * 4 * 2));
    put_picture(february.body + ptr(&february, T(&february) + T_TEXSTART), &old, 31);
    CHECK(!take_grates(&d, &february));
    drm_free(&d);
    drm_free(&february);
}

/* --- the solid device and dials --- */

#define ARMS            640     /* their height */

/* A body for the drum. Its foot has a corner in each of the `sides` directions. Over it are a narrower ring,
 * and arms that are wider than the foot. One more corner is wide too, but it is between two directions. */
static void make_body(Drm *d, int segments, int sides, int radius)
{
    static const struct { short up, more; } ring[] = { { 0, 0 }, { 130, -40 }, { ARMS, 500 } };
    long at = make_model(d, COUNT(ring) * sides + 1, segments);
    int i;

    for (i = 0; i < COUNT(ring) * sides; i++, at += 8)
    {
        double turn = i % sides * TURN * 4096 / sides, r = radius + ring[i / sides].more;

        put_corner(d, at, r * cos(turn), r * sin(turn), ring[i / sides].up);
    }

    put_corner(d, at, (radius + 200) * cos(TURN * 2048 / sides), (radius + 200) * sin(TURN * 2048 / sides), 0);
}

/* the corner `k` of a face of the drum */
static void drum_corner(Drm *d, long face, int k, int at[3])
{
    long v = ptr(d, ptr(d, ptr(d, 0x0C)) + 4) + g16(d, face + k * 2) * 8;
    int i;

    for (i = 0; i < 3; i++)
    {
        at[i] = g16(d, v + i * 2);
    }
}

static void test_drum(void)
{
    static const struct { int segments, sides, radius, top; } body[] = { { 2, 10, 700, 900 }, { 1, 6, 250, 360 } };
    Drm d;
    int n, i, k;

    for (n = 0; n < COUNT(body); n++)
    {
        long model, info, faces;
        int edges[64][64] = { { 0 } }, foot = 0;

        scenario = "a closed drum round the body";
        make_body(&d, body[n].segments, body[n].sides, body[n].radius);
        model = ptr(&d, ptr(&d, 0x0C));
        CHECK(add_drum(&d, body[n].sides, ARMS - 1, body[n].top));
        info = ptr(&d, ptr(&d, model + 0x1C) + (body[n].segments - 1) * 0x18 + 0x14);
        faces = ptr(&d, info + 4);
        CHECK((info != 0) && (g32(&d, info) == body[n].sides * 3) && (g32(&d, info + 8) == 0) && (g32(&d, info + 16) == 0));
        CHECK((body[n].segments == 1) || (g32(&d, ptr(&d, model + 0x1C) + 0x14) == 0));

        for (i = 0; i < g32(&d, info); i++)
        {
            long face = faces + i * FACE_SIZE, number = g16(&d, face + 8), at = ptr(&d, model + 0x0C) + labs(number) * 6;
            int c[3][3], sign = (number < 0) ? -1 : 1, x = g16(&d, at) & 0x1FFF, axis = (g16(&d, at) >> 13) & 7;
            double normal[3] = { sign * x, sign * g16(&d, at + 2), sign * g16(&d, at + 4) }, out[3], length;

            CHECK((labs(number) >= 1) && (labs(number) < g32(&d, model + 8)) && (d.body[face + 6] == 0));

            for (k = 0; k < 3; k++)
            {
                int from = g16(&d, face + k * 2), to = g16(&d, face + (k + 1) % 3 * 2);

                CHECK((from >= body[n].sides * 3 + 1) && (from < g32(&d, model)));
                edges[from - body[n].sides * 3 - 1][to - body[n].sides * 3 - 1]++;
                drum_corner(&d, face, k, c[k]);
                CHECK((c[k][2] == 0) || (c[k][2] == body[n].top));
                CHECK(((c[k][0] == 0) && (c[k][1] == 0)) || (fabs(hypot(c[k][0], c[k][1]) - body[n].radius) < 2));
            }

            /* the normal is the way that the corners turn, from the axis outwards or up, and its main axis is right */
            corners_normal(c, out);
            length = sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);

            for (k = 0; k < 3; k++)
            {
                CHECK(fabs(out[k] / length * 4096 - normal[k]) < 2);
                CHECK(fabs(normal[k]) <= fabs(normal[axis]));
            }

            CHECK((normal[2] > 4000) || (normal[0] * c[0][0] + normal[1] * c[0][1] > 0));
            foot += (normal[2] == 0) && (c[2][2] == 0);
        }

        for (i = 0; i < 64; i++)        /* closed but for the foot: each edge has a face on its two sides */
        {
            for (k = 0; k < 64; k++)
            {
                foot += edges[i][k] != edges[k][i];
                CHECK((edges[i][k] <= 1) && (edges[k][i] <= 1));
            }
        }

        CHECK(foot == body[n].sides * 2);
        scenario = "a body that is solid already";
        CHECK(!add_drum(&d, body[n].sides, ARMS - 1, body[n].top));
        drm_free(&d);
    }

    scenario = "a body with a direction that has no corner";
    make_body(&d, 1, 6, 250);
    CHECK(!add_drum(&d, 12, ARMS - 1, 360));
    drm_free(&d);
}

/* --- the dial's path --- */

static void test_dial(void)
{
    static const SmallObject still[] = { { "lrdial", 0, 8301, { 100, 200, 300 }, 0 } }, turns[] = { { "lrdial", 0, 8302, { 100, 200, 300 }, 1 } };
    static const SmallRoom lost = { "lair7", 0, NULL, 0, still, 1, 0, 0 }, old = { "lair7", 0, NULL, 0, turns, 1, 0, 0 }, empty = { "lair7", 0, NULL, 0, NULL, 0, 0, 0 };
    Drm d, february;
    long it;

    scenario = "the dial has February's path";
    small_room(&d, &lost);
    small_room(&february, &old);
    CHECK(turn_dial(&d, &february));
    it = find_intro(&d, "lrdial", 0);
    CHECK((g32(&d, it + 0x14) == 8301) && (g16(&d, it + 0x20) == 100));      /* the scripts know it by this ID */
    CHECK((ptr(&d, it + 0x38) != 0) && (ptr(&d, ptr(&d, it + 0x38) + 4) != 0));

    scenario = "a dial that has a path, and a room with none to give";
    CHECK(!turn_dial(&d, &february));
    drm_free(&d);
    small_room(&d, &lost);
    CHECK(!turn_dial(&february, &d) && !turn_dial(&d, &d));
    drm_free(&d);

    scenario = "a room without a dial";
    small_room(&d, &empty);
    CHECK(!turn_dial(&d, &february));
    drm_free(&d);
    drm_free(&february);
}

/* --- the device's scene, with the game's script and camera --- */

enum { DEVICE_ID = 8100, PART_B, PART_C, PART_D, PATH_ID };

enum { CHAMBER, FAN_ROOM, UNIT_COUNT, INSTANCES = 4 };

/* the clips of the scenes */
#define TURNS           6
#define MOVES           4
#define RUNS            7

#define CLIP(o, n)      OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(n), SET, OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END

/* A scene for two circles round the device, when the dials from `first` to `last` are done. Without the
 * builder, each one has the camera and the control. */
typedef struct
{
    short number, first, last;
    short clip, ticks;
    long part;                  /* it moves too, or 0 */
} DeviceScene;

static int join(short *w, int n, const short *more, int count)
{
    memcpy(w + n, more, (size_t)count * sizeof(*w));

    return n + count;
}

static long add_device_scene(Drm *d, const DeviceScene *s)
{
    long unit = hash_unit("lair9"), ev = add_event(d, s->number);
    const int device = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, DEVICE_ID), path = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, PATH_ID);
    const short circles[] = { IF, OBJ(device), ATTR(ATTR_CONSTRICT), NUM(1), AND }, endif[] = { ENDIF }, done[] = { DONE };
    const short start[] = { DO, CAMERA_PATH(path), PLAYER, ATTR(ATTR_STOPCONTROL), END, CLIP(device, s->clip) };
    const short shown[] = { CAMERA_START, TIMER(s->ticks), CAMERA(ATTR_RESTOREMODE), END, PLAYER, ATTR(ATTR_STARTCONTROL), END };
    short condition[64], w[96];
    int n = join(condition, 0, circles, COUNT(circles)), m = join(w, 0, start, COUNT(start)), dial;

    for (dial = s->first; dial <= s->last; dial++)
    {
        const short is_done[] = { VARIABLE(event_object(d, ev, EVENT_ID_EVENT, 2, unit, 0), dial), NUM(1), AND };

        n = join(condition, n, is_done, COUNT(is_done));
    }

    if (s->part != 0)
    {
        const short moves_too[] = { CLIP(event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, s->part), MOVES) };

        m = join(w, m, moves_too, COUNT(moves_too));
    }

    m = join(w, m, shown, COUNT(shown));

    if (s->number == 5)
    {
        const short fan[] = { VARIABLE(event_object(d, ev, EVENT_ID_EVENT, 7, hash_unit("lair2"), 0), 1), NUM(1), SET };

        m = join(w, m, fan, COUNT(fan));
    }

    n = join(condition, n, endif, 1);
    m = join(w, m, done, 1);
    add_action(d, ev, condition, n, w, m, NULL);

    return ev;
}

/* The last scene has two conditions. The first one has no action of its own, so the game takes the next. */
static void make_chamber(Drm *d)
{
    static const SmallObject object[] =
    {
        { "trifrca", 0, DEVICE_ID, { 0 }, 0 }, { "trifrcb", 0, PART_B, { 0 }, 0 }, { "trifrcc", 0, PART_C, { 0 }, 0 },
        { "trifrcd", 0, PART_D, { 0 }, 0 }, { "campath", 9, PATH_ID, { 10, 20, 30 }, 1 }
    };
    static const SmallRoom room = { "lair9", 0, NULL, 0, object, COUNT(object), 0, 0 };
    static const DeviceScene last = { 5, 2, 4, RUNS, 110, 0 };
    static const DeviceScene scene[] = { { 1, 0, -1, TURNS, 40, 0 }, { 2, 3, 3, TURNS, 70, PART_B }, { 3, 4, 4, TURNS, 70, PART_C }, { 4, 2, 2, TURNS, 70, PART_D } };
    long unit = hash_unit("lair9"), ev;
    int device, i, n;
    short *w;

    small_room(d, &room);
    point_at(d, offsetof(Level, startUnitLoadedSignal), append(d, sizeof(MultiSignal)));
    ev = add_device_scene(d, &last);
    w = script_words(d, ptr(d, ptr(d, ev + E_ACTIONS)), &n);
    {
        const short never[] = { IF, VARIABLE(event_object(d, ev, EVENT_ID_EVENT, 2, unit, 0), 0), NUM(9), AND, ENDIF };

        add_action(d, ev, never, COUNT(never), w, n, NULL);
    }
    free(w);
    cut_pointer(d, ptr(d, ev + E_ACTIONS));

    for (i = 0; i < COUNT(scene); i++)
    {
        add_device_scene(d, &scene[i]);
    }

    ev = add_event(d, 6);       /* a device that runs on does so after a load */
    device = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, DEVICE_ID);
    {
        const short loaded[] = { IF, OBJ(event_object(d, ev, EVENT_ID_SIGNAL, -4, unit, 0)), ATTR(ATTR_CROSSED), END,
            VARIABLE(event_object(d, ev, EVENT_ID_EVENT, 5, unit, 0), 2), NUM(1), AND, ENDIF };
        const short runs[] = { DO, CLIP(device, RUNS), DONE };

        add_action(d, ev, loaded, COUNT(loaded), runs, COUNT(runs), NULL);
    }
    CHECK(!d->bad);
}

static Drm chamber;
static int added;

static void make_images(void)
{
    drm_free(&chamber);
    make_chamber(&chamber);
}

static int build(char *report, size_t size)
{
    added = one_scene(&chamber);
    snprintf(report, size, "%s", "");

    return added;
}

/* rooms that lack something */
static void lose_event(int number)
{
    p16(&chamber, find_event(&chamber, number), 40);
}

static void lose_part(int id)
{
    p32(&chamber, intro_of(&chamber, id) + 0x10, 1);
}

/* the last scene starts something else */
static void lose_fan(int number)
{
    p16(&chamber, find_object(&chamber, find_event(&chamber, 5), EVENT_ID_EVENT, O_NUMBER, 7) + O_NUMBER, number);
}

/* the attribute is another one in the event's action */
static void lose_word(int row)
{
    static const struct { short event, word, with; } spoil[] = { { 1, ATTR_TIMER, ATTR_VOICEPLAY }, { 4, ATTR_MODE, ATTR_SMOOTH } };
    long ev = find_event(&chamber, spoil[row].event);
    int n, k;
    short *w = script_words(&chamber, ptr(&chamber, ptr(&chamber, ev + E_ACTIONS)), &n);

    for (k = 1; k < n; k++)
    {
        w[k] = ((w[k - 1] == 2) && (w[k] == spoil[row].word)) ? spoil[row].with : w[k];
    }

    set_script(&chamber, ev, E_ACTIONS, 0, w, n);
    free(w);
}

/* the builder's header has these names too, for files */
#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

static int voice_length(int number)
{
    CHECK(!"called");
    return number;
}

/* the animations and poses of the trace since the last call */
static void trace_animations(const char *want)
{
    char seen[sizeof(trace)] = "", *line;

    for (line = strtok(trace, "\n"); line != NULL; line = strtok(NULL, "\n"))
    {
        if ((strncmp(line, "animation ", 10) == 0) || (strncmp(line, "pose ", 5) == 0))
        {
            strcat(strcat(seen, line), "\n");
        }
    }

    strcpy(trace, seen);
    expect(want);
}

long cameraMode, playerCameraMode;      /* DEBUG.c */

/* the room's fog, which the camera sets */
void LIGHT_CalcDQPTable(Level *level)
{
    (void)level;
}

#define CONTROL_OFF     0x10    /* gameFlags */

static SplineKey old_key[2];
static Spline old_points = { .key = old_key, .numkeys = 2 };
static MultiSpline old_path = { .positional = &old_points };    /* of a door's scene in another room */

/* The game has the chamber with `dials` of the three dials done. The room was entered with this many scenes on
 * the camera's stack: the digits of `stack`, of base 3, are the modes. */
static void enter_chamber(int dials, int depth, int stack)
{
    static const Prop prop[INSTANCES] = { { CHAMBER, DEVICE_ID }, { CHAMBER, PART_B }, { CHAMBER, PART_C }, { CHAMBER, PART_D } };
    static const SmallRoom fan_room = { "lair2", 0, NULL, 0, NULL, 0, 0, 0 };
    static const short modes[3] = { 5, 12, 13 };
    Drm fan;
    long size;
    unsigned char *file = drm_save(&chamber, &size);
    int i;

    load_unit(CHAMBER, file, size);
    free(file);
    small_room(&fan, &fan_room);
    add_event(&fan, 7);
    file = drm_save(&fan, &size);
    load_unit(FAN_ROOM, file, size);
    free(file);
    drm_free(&fan);
    start_units(prop);
    theCamera.mode = 13;
    theCamera.focusInstance = &raziel;
    theCamera.targetStack = -1;
    theCamera.stack = (short)(depth - 1);

    for (i = 0; i < depth; i++, stack /= 3)
    {
        theCamera.savedMode[i] = modes[stack % 3];
        theCamera.savedCinematic[i].posSpline = (modes[stack % 3] == 5) ? &old_path : NULL;
    }

    for (i = 0; i < dials; i++)
    {
        find_event(CHAMBER, 2)->eventVariables[2 + i] = 1;
    }
}

/* two circles round the device: the count is there for one frame */
static void circle_device(void)
{
    props[0].constrictAngle = 2;
    run(1);
    props[0].constrictAngle = 0;
}

static void test_scene(void)
{
#define TURN_LINE       "animation trifrca#0 6 frames 0 mode 1\n"
#define RUN_LINE        "animation trifrca#0 7 frames 0 mode 1\n"
#define MOVE_LINE(part) "animation trifrc" part "#0 4 frames 0 mode 1\n"
    /* what comes after a STOPCONTROL waits for the end of the frame, so the device is the last */
    static const char *const clips[4] = { TURN_LINE, MOVE_LINE("d") TURN_LINE, MOVE_LINE("b") MOVE_LINE("d") TURN_LINE, RUN_LINE };
    static const int all[4] = { 1, 3, 9, 27 };
    int dials, depth, stack;

    make_images();
    CHECK(one_scene(&chamber));

    for (dials = 0; dials <= 3; dials++)
    {
        for (depth = 0; depth <= 3; depth++)
        {
            for (stack = 0; stack < all[depth]; stack++)
            {
                scenario = "the camera and the control come back together, for each stack that doors leave";
                enter_chamber(dials, depth, stack);
                circle_device();
                CHECK((theCamera.mode == 5) && (theCamera.data.Cinematic.posSpline != &old_path) && (gameTrackerX.gameFlags & CONTROL_OFF));
                CHECK(find_event(CHAMBER, 5)->eventVariables[2] == (dials == 3));       /* a save in the scene has the end */
                CHECK(find_event(FAN_ROOM, 7)->eventVariables[1] == (dials == 3));
                run(100);
                CHECK((theCamera.mode == 5) && (gameTrackerX.gameFlags & CONTROL_OFF));
                run(20);        /* a full stack has lost its oldest entry */
                CHECK((theCamera.mode == 13) && (theCamera.stack == ((depth < 3) ? depth : 2) - 1) && !(gameTrackerX.gameFlags & CONTROL_OFF));
            }
        }

        scenario = "each part moves one time, and a device that runs on does not stop";
        enter_chamber(dials, 0, 0);
        circle_device();
        trace_animations(clips[dials]);
        run(200);
        trace_animations("");
        circle_device();
        trace_animations((dials == 3) ? "" : clips[dials]);
        CHECK((theCamera.mode == 13) == (dials == 3));
    }
}

/* the room is loaded again */
static void test_poses(void)
{
    static const char *const poses[4] =
    {
        "", "pose trifrcd#0 0 frame 38\n", "pose trifrcb#0 0 frame 38\npose trifrcd#0 0 frame 38\n",
        "pose trifrcb#0 0 frame 38\npose trifrcc#0 0 frame 38\npose trifrcd#0 0 frame 38\n"
    };
    int dials;

    scenario = "the parts stay as they were after a return";
    make_images();
    CHECK(one_scene(&chamber));

    for (dials = 0; dials <= 4; dials++)        /* the last one is after the end */
    {
        enter_chamber((dials < 4) ? dials : 3, 0, 0);
        find_event(CHAMBER, 5)->eventVariables[2] = (dials == 4);
        levels[CHAMBER]->startUnitLoadedSignal->flags |= 1;
        run(1);
        trace_animations((dials < 4) ? poses[dials] : RUN_LINE);
    }
}

static void test_other_chambers(void)
{
    static const Refusal refusal[] =
    {
        { "no scene of the device", lose_event, 1, "" }, { "no scene of a part", lose_event, 3, "" }, { "no last scene", lose_event, 5, "" },
        { "no event at the load", lose_event, 6, "" }, { "no part", lose_part, PART_C, "" }, { "a scene with no time", lose_word, 0, "" },
        { "a scene with no camera", lose_word, 1, "" }, { "a last scene with no fan", lose_fan, 8, "" }
    };
    int i;

    for (i = 0; i < COUNT(refusal); i++)
    {
        check_refusal(&refusal[i]);
    }

    drm_free(&chamber);
    free_units();
}

/* the caves beside the canyon have the Smokestack's music, so it plays before the altar */
static void test_music(void)
{
    static const struct { const char *unit, *music; } room[] = { { "mrlock1", "uw" }, { "mrlock2", "uw" }, { "mrlock7", "ml" }, { "mrlock8", "ml" }, { "mrlock4", "ml" } };
    int i, k;

    for (i = 0; i < COUNT(room); i++)
    {
        scenario = room[i].unit;

        for (k = 0; (k < smokestack_route.files) && (strcmp(smokestack_route.file[k].name, room[i].unit) != 0); k++)
        {
        }

        CHECK((k < smokestack_route.files) && (strcmp(smokestack_route.file[k].music, room[i].music) == 0));
    }

    scenario = "the altar's room goes out with the sounds of its scene, which come from the Sunlight Glyph's room";
    CHECK((smokestack_route.file[MRLOCK8].parts & NEW_SOUNDS) && (strcmp(smokestack_route.file[SUNLIGHT].name, "sunrm1") == 0) &&
          (smokestack_route.file[SUNLIGHT].parts == (READ_LEVEL | READ_SOUNDS)));
}

int main(void)
{
    int r;

    test_music();
    test_shape();
    test_door();
    test_heights();
    test_fireplaces();
    test_sounds();
    test_walk_and_name();
    test_grates();
    test_drum();
    test_dial();
    test_scene();
    test_poses();
    test_other_chambers();
    scenario = "each image has its own place";

    for (r = 0; r < FILES; r++)
    {
        CHECK(first_clash(moves, COUNT(moves), copies, COUNT(copies), r) == -1);
    }

    puts("PASS smokestack");

    return 0;
}
