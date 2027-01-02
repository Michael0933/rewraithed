/* uncut_image.c: which levels it loads. uncut_link.c: doorways that get another room's shape, and a part
 * of the next room. uncut_place.c: a prototype's room with its own objects, and the quarter turn.
 * uncut_textures.c: the pictures that move. uncut_routes.c is included with two small ways of the test's own. */
#include "../../../src/uncut/uncut_routes.c"
#include "../../common/check.h"
#include "../common/small_room.h"

#include <math.h>

/* --- doorways --- */

/* A doorway along x with a wall under it, whose upper corners are its rim. The
 * other room's is 40 narrower on each side. The rooms are 5000 apart. */
#define WAY(x0, x1, y, z, num)  { { { x0, y, z }, { x1, y, z }, { x1, y, (z) + 900 }, { x0, y, (z) + 900 } }, num, NULL }
#define SILL(x0, x1, y, z)      { { { x0, y, (z) - 300 }, { x1, y, (z) - 300 }, { x1, y, z }, { x0, y, z } }, 0, NULL }

static const Piece4 wide_piece[] = { SILL(100, 1100, 700, 0), WAY(100, 1100, 700, 0, 5), WAY(100, 1100, 3000, 0, 6) };
static const Piece4 narrow_piece[] = { SILL(5140, 6060, 900, 10), WAY(5140, 6060, 900, 10, 8) };
static const SmallRoom wide = { "wide", 1, wide_piece, COUNT(wide_piece), NULL, 0, 0, 0 };
static const SmallRoom narrow = { "narrow", 2, narrow_piece, COUNT(narrow_piece), NULL, 0, 0, 0 };
static const short shift[3] = { -5000, -200, -10 };

/* the direction of a face along y: its corners' and its normal's */
static void looks(Drm *d, long face, int *corners, int *normal)
{
    int at[3][3], k, index = g16(d, face + 8);

    for (k = 0; k < 3; k++)
    {
        corner(d, face, k, at[k]);
    }

    *corners = ((long)(at[1][2] - at[0][2]) * (at[2][0] - at[0][0]) - (long)(at[1][0] - at[0][0]) * (at[2][2] - at[0][2]) > 0) ? 1 : -1;
    k = g16(d, ptr(d, T(d) + T_NORMALS) + abs(index) * 6 + 2);
    *normal = (abs(k) < 4000) ? 0 : ((k > 0) == (index > 0)) ? 1 : -1;
}

static void test_doorways(void)
{
    Drm d, from;
    long face, leaf, portal;
    int at[3], i, k, a, b, c;

    scenario = "the rim goes to the other room's";
    small_room(&d, &wide);
    small_room(&from, &narrow);
    CHECK(!fit_rim(&d, 7, &from, shift, 60) && !fit_rim(&d, 5, &from, shift, 30));      /* no such doorway, too far */
    CHECK(fit_rim(&d, 5, &from, shift, 60));

    for (i = 0; i < 6; i++)
    {
        corner(&d, ptr(&d, T(&d) + T_FACES) + (i / 3) * FACE_SIZE, i % 3, at);
        CHECK((at[2] == 0) ? ((at[0] == 140) || (at[0] == 1060)) : ((at[2] == -300) && ((at[0] == 100) || (at[0] == 1100))));
    }

    looks(&d, ptr(&d, T(&d) + T_FACES), &a, &b);
    CHECK((b != 0) && (a == b));
    p16(&d, ptr(&d, T(&d) + T_FACES), 30000);       /* a corner that is not there */
    fit_rim(&d, 5, &from, shift, 60);
    drm_free(&d);

    scenario = "the doorway gets the other one's shape";
    small_room(&d, &wide);
    CHECK(!fit_doorway(&d, 7, 9, &from, 8, shift) && !fit_doorway(&d, 5, 9, &from, 7, shift));
    CHECK(fit_doorway(&d, 5, 9, &from, 8, shift) && !d.bad);
    CHECK((signal_face(&d, 5) == 0) && (signal_face(&d, 6) != 0) && ((face = signal_face(&d, 9)) != 0));
    leaf = signal_leaf(&d);

    for (i = 0; i < 6; i++)
    {
        corner(&d, face + (i / 3) * FACE_SIZE, i % 3, at);
        CHECK(((at[0] == 140) || (at[0] == 1060)) && (at[1] == 700) && ((at[2] == 0) || (at[2] == 900)));

        for (k = 0; k < 3; k++)
        {
            CHECK((g16(&d, leaf + 0x10 + k * 2) <= at[k]) && (g16(&d, leaf + 0x16 + k * 2) >= at[k]));
        }
    }

    for (i = 0; i < 2; i++)                         /* it is seen from this side */
    {
        looks(&d, face + i * FACE_SIZE, &a, &b);
        looks(&from, signal_face(&from, 8) + i * FACE_SIZE, &c, &k);
        CHECK((a == -c) && (a == b));
    }

    portal = ptr(&d, T(&d) + T_PORTALS) + 4;
    CHECK((g32(&d, portal + 0x10) == 9) && (g16(&d, portal + 0x18) == 140) && (g16(&d, portal + 0x20) == 1060) &&
          (g16(&d, portal + 0x1A) == 700) && (g16(&d, portal + 0x24) == 900));
    CHECK(g32(&d, ptr(&d, T(&d) + T_SIGNALS) + g16(&d, face + 10) + 12) == 9);
    drm_free(&d);

    scenario = "a dead trigger gets a number";
    {
        static const short there[3] = { 1100, 3000, 900 }, nowhere[3] = { 1100, 3000, 901 };

        small_room(&d, &wide);
        face = signal_face(&d, 6);
        p16(&d, face + 10, -1);
        p16(&d, face + FACE_SIZE + 10, -1);
        CHECK((signal_face(&d, 6) == 0) && !number_trigger(&d, nowhere, 6) && number_trigger(&d, there, 77));
        CHECK((signal_face(&d, 77) == ptr(&d, T(&d) + T_FACES) + 4 * FACE_SIZE) && (signal_face(&d, 5) != 0));
        CHECK(link_doorway(&d, 77, "narrow", 8) && (g32(&d, ptr(&d, T(&d) + T_PORTALS)) == 3));
        CHECK(!number_trigger(&d, there, 78));      /* it has one now */
    }

    drm_free(&d);
    drm_free(&from);

    scenario = "a room with no list of signals gets no way out";
    small_room(&d, &wide);
    p32(&d, ptr(&d, T(&d) + T_SIGNALS) + 8, SIGNAL_END);
    cut_pointer(&d, 0xD0);
    cut_pointer(&d, 0xD4);
    CHECK(!link_doorway(&d, 5, "narrow", 8) && d.bad);
    drm_free(&d);
}

/* The IDs of the disc's rooms. The fixtures ask hash_unit too, so a fault there shows only here. */
static void test_unit_ids(void)
{
    static const struct { const char *name; long id; } unit[] = { { "cathy8", -4791 }, { "cathy15", -4784 }, { "lair33", -4575 }, { "retreat6", -29623 } };
    int i;

    for (i = 0; i < COUNT(unit); i++)
    {
        scenario = unit[i].name;
        CHECK(hash_unit(unit[i].name) == unit[i].id);
    }
}

/* The rim moves by at most 40, so all that the game asks before it draws or hits a face reaches 40 further. */
static void test_moved_bounds(void)
{
    static const int moved[6] = { -40, -40, -40, 40, 40, 40 };
    Drm d, from;
    long node, tree;
    int i;

    scenario = "the bounds follow the rim";
    small_room(&d, &wide);
    small_room(&from, &narrow);
    node = append(&d, NODE_SIZE + LEAF_SIZE);       /* a plane in front of a leaf */
    tree = ptr(&d, T(&d) + T_TREES);
    memcpy(d.body + node + NODE_SIZE, d.body + ptr(&d, tree), LEAF_SIZE);
    add_reloc(&d, node + NODE_SIZE + 8);

    for (i = 0; i < 3; i++)
    {
        p32(&d, tree + i * 4, node + ((i > 0) ? NODE_SIZE : 0) + ((i > 1) ? LEAF_SIZE : 0));
    }

    CHECK(fit_rim(&d, 5, &from, shift, 60) && !d.bad);
    check_bounds(&d, node + NODE_SIZE, moved, 40);
    CHECK((g16(&d, node + 6) == 40) && (g16(&d, node + 0x22) == 40));

    for (i = 0; i < 4; i++)
    {
        CHECK(g16(&d, node + 0x24 + i * 2) == ((i & 1) ? -40 : 40));
    }

    drm_free(&d);
    drm_free(&from);
}

/* A terrain group's leaves can end where the list of the objects starts, as can the texture entries and the
 * signals. The list moves when it grows, and they keep their ends. Else the game walks from the last leaf on,
 * up to the new list. A leaf's own list of its objects (BSPLeaf.introList) goes with them. */
static void test_object_list(void)
{
    static const SmallObject object[] = { { "first", 1, 501, { 1, 2, 3 }, 1 }, { "second", 2, 502, { 4, 5, 6 }, 0 } };
    static const SmallRoom room = { "wide", 1, wide_piece, COUNT(wide_piece), object, COUNT(object), 1, 0 };
    Drm d;
    long leaf, old, list, it, path, shown;

    scenario = "a group that ends at the list of the objects";
    small_room(&d, &room);
    old = ptr(&d, L_INTROS);
    path = ptr(&d, old + I_PATH);
    shown = append(&d, 2 * 4);
    leaf = append(&d, LEAF_SIZE);
    list = append(&d, 2 * INTRO_SIZE);
    CHECK(list == leaf + LEAF_SIZE);
    memcpy(d.body + list, d.body + old, 2 * INTRO_SIZE);
    p32(&d, old + I_PATH, 0);
    add_reloc(&d, list + I_PATH);
    p32(&d, L_INTROS, list);
    p32(&d, T(&d) + T_INTROS, list);
    p32(&d, ptr(&d, T(&d) + T_TREES) + TREE_SIZE + 4, leaf);
    p32(&d, ptr(&d, T(&d) + T_TREES) + TREE_SIZE + 8, list);
    p32(&d, T(&d) + T_TEXEND, list);
    p32(&d, L_SIGNALS_END, list);
    point_at(&d, shown, list);
    point_at(&d, shown + 4, list + INTRO_SIZE);

    it = grow_intros(&d, 3);
    CHECK((it != 0) && (it != list) && !d.bad);
    CHECK((ptr(&d, L_INTROS) == it) && (ptr(&d, T(&d) + T_INTROS) == it));
    CHECK((g32(&d, L_NUMINTROS) == 5) && (g32(&d, T(&d) + T_NUMINTROS) == 5));
    CHECK((find_intro(&d, "second", 2) == it + INTRO_SIZE) && (ptr(&d, it + I_PATH) == path));
    CHECK(ptr(&d, ptr(&d, T(&d) + T_TREES) + TREE_SIZE + 8) == leaf + LEAF_SIZE);
    CHECK((ptr(&d, T(&d) + T_TEXEND) == list) && (ptr(&d, L_SIGNALS_END) == list));
    CHECK((ptr(&d, shown) == it) && (ptr(&d, shown + 4) == it + INTRO_SIZE));

    drm_free(&d);
}

/* the faces that the game reaches from the node or leaf `at` on: each adds 1 to its place in `seen` */
static void reach(Drm *d, long at, int *seen)
{
    int i;

    if (g16(d, at + 0xE) & 2)
    {
        for (i = 0; i < g16(d, at + 0xC); i++)
        {
            seen[(ptr(d, at + 8) - ptr(d, T(d) + T_FACES)) / FACE_SIZE + i]++;
        }

        return;
    }

    CHECK((g16(d, at + 0xE) == 1) && (ptr(d, at + 0x14) != 0) && (ptr(d, at + 0x18) != 0));
    reach(d, ptr(d, at + 0x14), seen);
    reach(d, ptr(d, at + 0x18), seen);
}

/* A node that divides nothing: its plane is 0, and its margins let the game go
 * to both sides. Its spheres have the middle of the old root's, and hold that
 * sphere and the leaf. */
static void check_node(Drm *d, long node, long root, long leaf)
{
    int i, k;

    for (k = 0; k < 4; k++)
    {
        CHECK((g16(d, node + 8 + k * 2) == (k == 3)) && (g16(d, node + 0x24 + k * 2) == ((k & 1) ? -1 : 1)));
    }

    CHECK(g32(d, node + 0x10) == 0);

    for (i = 0; i < 2; i++)
    {
        int radius = g16(d, node + i * 0x1C + 6) & 0xFFFF;
        double far = 0;

        for (k = 0; k < 3; k++)
        {
            int by = g16(d, leaf + k * 2) - g16(d, root + i * 0x1C + k * 2);

            CHECK(g16(d, node + i * 0x1C + k * 2) == g16(d, root + i * 0x1C + k * 2));
            far += (double)by * by;
        }

        CHECK((radius >= sqrt(far) + g16(d, leaf + 6)) && (radius >= (g16(d, root + i * 0x1C + 6) & 0xFFFF)));
    }
}

/* A room and a part of the next one. In the game they are 5000 apart, and their
 * doorways' lowest corners meet. Each room has a tree of a node and two leaves,
 * and light in both realms that has the vertex's number. */
static void part_rooms(Drm *d, Drm *from)
{
    static const Piece4 here_piece[] = { SILL(100, 1100, 700, 0), WAY(100, 1100, 700, 0, 5) };
    /* behind the plane, in front of it, across it, in front but for 5 (a ring is not flat), the doorway */
    static const Piece4 part_piece[] = { SILL(5100, 6100, 1500, 300), SILL(4000, 4900, 800, 300), SILL(4000, 6100, 900, 300),
        SILL(1100, 5105, 600, 300), WAY(5100, 6100, 900, 10, 8) };
    static const SmallRoom here = { "here", 1, here_piece, COUNT(here_piece), NULL, 0, 2, 0 };
    static const SmallRoom part = { "part", 2, part_piece, COUNT(part_piece), NULL, 0, 0, 0 };
    static const int sphere[2][4] = { { 11, 22, 33, 50 }, { 44, 55, 66, 40000 } };       /* the material realm, the spectral one */
    long node, leaves;
    int i, k;

    small_room(d, &here);
    small_room(from, &part);
    node = split_group(d, ptr(d, T(d) + T_TREES), 2);
    p16(d, node + 0xE, 1);

    for (i = 0; i < 8; i++)
    {
        p16(d, node + (i / 4) * 0x1C + (i % 4) * 2, sphere[i / 4][i % 4]);
    }

    split_group(from, ptr(from, T(from) + T_TREES), 4);
    leaves = ptr(from, ptr(from, T(from) + T_TREES) + 4);
    p16(from, leaves + LEAF_SIZE + 0xC, 4);         /* without the doorway */

    for (i = 0; i < 2; i++)
    {
        Drm *r = i ? from : d;
        long n = g32(r, T(r) + T_NUMVERTICES), list = append(r, n * 2);

        point_at(r, T(r) + T_MORPHCOLOR, list);

        for (k = 0; k < n; k++)
        {
            p16(r, list + k * 2, 100 * (i + 1) + k);
            p32(r, ptr(r, T(r) + T_VERTICES) + k * VERTEX_SIZE + 8, 1000 * (i + 1) + k);
        }
    }

    from->body[ptr(from, T(from) + T_FACES) + 7 * FACE_SIZE + 6] = 2;
}

/* the leaf's box is that of its faces */
static void check_box(Drm *d, long leaf)
{
    int box[6] = { 32767, 32767, 32767, -32768, -32768, -32768 }, at[3], i, k;

    CHECK(g16(d, leaf + 0xC) > 0);

    for (i = 0; i < g16(d, leaf + 0xC) * 3; i++)
    {
        corner(d, ptr(d, leaf + 8) + (i / 3) * FACE_SIZE, i % 3, at);

        for (k = 0; k < 3; k++)
        {
            box[k] = (at[k] < box[k]) ? at[k] : box[k];
            box[3 + k] = (at[k] > box[3 + k]) ? at[k] : box[3 + k];
        }
    }

    check_bounds(d, leaf, box, g16(d, leaf + 6));
}

/* what makes copy_part refuse: a face of the part, a list or the tree of the room */
static void other_corner(Drm *d, Drm *from) { (void)d; p16(from, ptr(from, T(from) + T_FACES) + 6 * FACE_SIZE + 2, (int)g32(from, T(from) + T_NUMVERTICES) + 1); }
static void other_entry(Drm *d, Drm *from) { (void)d; p16(from, ptr(from, T(from) + T_FACES) + 6 * FACE_SIZE + 10, 5000 * 4); }
static void no_pictures(Drm *d, Drm *from) { (void)from; p32(d, T(d) + T_TEXEND, ptr(d, T(d) + T_TEXSTART)); }
static void no_leaves(Drm *d, Drm *from) { long tree = ptr(d, T(d) + T_TREES); (void)from; p32(d, tree + 4, ptr(d, tree + 8)); }

/* the other room's faces in front of a plane also go into this one */
static void test_part(void)
{
    static const short at[3] = { 5100, 0, 0 }, look[3] = { -3, 0, 0 }, nowhere[3] = { 100, 0, 0 };
    static const short low[3] = { 0, 700, 0 }, down[3] = { 0, -3, 0 };
    static const int move[3] = { -5000, -200, -10 }, taken[4] = { 2, 3, 6, 7 };     /* the faces of the second piece and the fourth */
    static const struct { const char *name; void (*spoil)(Drm *d, Drm *from); } spoiled[] =
    {
        { "a corner that is not there", other_corner }, { "a texture entry that is not there", other_entry },
        { "a room with no pictures", no_pictures }, { "a room with no leaf", no_leaves }
    };
    int seen[16] = { 0 }, a[3], b[3], i, k;
    long trees, root, leaves, vertices, morph, entry;
    Drm d, from;

    scenario = "a part of the next room";
    part_rooms(&d, &from);
    trees = g32(&d, T(&d) + T_NUMTREES);
    CHECK(!copy_part(&d, 6, &from, 8, at, look) && !copy_part(&d, 5, &from, 7, at, look));      /* no such doorway */
    CHECK(!copy_part(&d, 5, &from, 8, nowhere, look) && (g32(&d, T(&d) + T_NUMFACES) == 4));     /* nothing there */
    CHECK(copy_part(&d, 5, &from, 8, at, look) && !d.bad && !from.bad);
    CHECK((g32(&d, T(&d) + T_NUMFACES) == 4 + 4) && (g32(&d, T(&d) + T_NUMVERTICES) == 8 + 8) && (g32(&d, T(&d) + T_NUMTREES) == trees));

    /* two new nodes, the old one, two old leaves, two new ones */
    root = ptr(&d, ptr(&d, T(&d) + T_TREES));
    leaves = ptr(&d, ptr(&d, T(&d) + T_TREES) + 4);
    CHECK((leaves == root + 3 * NODE_SIZE) && (ptr(&d, ptr(&d, T(&d) + T_TREES) + 8) == leaves + 4 * LEAF_SIZE));

    for (i = 0; i < 4; i++)
    {
        check_node(&d, root + (i / 2) * NODE_SIZE, root + 2 * NODE_SIZE, leaves + (2 + i % 2) * LEAF_SIZE);
        check_box(&d, leaves + (2 + i % 2) * LEAF_SIZE);
    }

    reach(&d, root, seen);

    for (i = 0; i < 8; i++)
    {
        CHECK(seen[i] == 1);
    }

    vertices = ptr(&d, T(&d) + T_VERTICES);
    morph = ptr(&d, T(&d) + T_MORPHCOLOR);

    for (i = 0; i < 4; i++)
    {
        long face = ptr(&d, T(&d) + T_FACES) + (4 + i) * FACE_SIZE, old = ptr(&from, T(&from) + T_FACES) + taken[i] * FACE_SIZE;

        for (k = 0; k < 3; k++)
        {
            int v = g16(&d, face + k * 2), w = g16(&from, old + k * 2);

            corner(&d, face, k, a);
            corner(&from, old, k, b);
            CHECK((a[0] == b[0] + move[0]) && (a[1] == b[1] + move[1]) && (a[2] == b[2] + move[2]));
            CHECK((g32(&d, vertices + v * VERTEX_SIZE + 8) == 2000 + w) && (g16(&d, morph + v * 2) == 200 + w));
        }

        looks(&d, face, &a[0], &a[1]);
        CHECK((a[0] == a[1]) && (g16(&d, face + 8) != 0));      /* normal 0 is of no face that the port adds */
        CHECK(g16(&d, face + 6) == g16(&from, old + 6));
        entry = ptr(&d, T(&d) + T_TEXSTART) + g16(&d, face + 10);
        CHECK((entry + ENTRY_SIZE <= ptr(&d, T(&d) + T_TEXEND)) && (g16(&d, face + 10) == (2 + i / 2) * ENTRY_SIZE));
        CHECK(memcmp(d.body + entry, from.body + ptr(&from, T(&from) + T_TEXSTART) + g16(&from, old + 10), ENTRY_SIZE) == 0);
    }

    drm_free(&d);
    drm_free(&from);

    /* one new node, the old one, two old leaves, the new one */
    scenario = "a part with no face of the first leaf";
    part_rooms(&d, &from);
    CHECK(copy_part(&d, 5, &from, 8, low, down) && (g32(&d, T(&d) + T_NUMFACES) == 4 + 2));
    leaves = ptr(&d, ptr(&d, T(&d) + T_TREES) + 4);
    CHECK(ptr(&d, ptr(&d, T(&d) + T_TREES) + 8) == leaves + 3 * LEAF_SIZE);
    check_box(&d, leaves + 2 * LEAF_SIZE);
    drm_free(&d);
    drm_free(&from);

    for (i = 0; i < COUNT(spoiled); i++)
    {
        scenario = spoiled[i].name;
        part_rooms(&d, &from);
        spoiled[i].spoil(&d, &from);
        CHECK(!copy_part(&d, 5, &from, 8, at, look));
        drm_free(&d);
        drm_free(&from);
    }
}

/* A group of the disc's with two leaves goes into an empty one of the prototype's
 * room, each half to a place of its own. */
static void test_group(void)
{
    static const Piece4 here_piece[] = { SILL(0, 1000, 500, 0) };
    static const Piece4 disc_piece[] = { SILL(0, 1000, 700, 0), SILL(3000, 4000, 700, 0) };
    static const SmallRoom here = { "here", 1, here_piece, COUNT(here_piece), NULL, 0, 0, 0 };
    static const SmallRoom disc_room = { "here", 1, disc_piece, COUNT(disc_piece), NULL, 0, 1, 0 };
    static const short at[3] = { 2000, 0, 0 }, low[3] = { -1, 0, 0 }, high[3] = { 1, 0, 0 }, every[3] = { 0 }, nowhere[3] = { 9000, 0, 0 };
    static const int to[2][3] = { { 10, 20, 30 }, { -500, 0, 7 } };
    long trees, group;
    int seen[8] = { 0 }, a[3], b[3], i, k;
    Drm d, disc;

    scenario = "an empty group gets the disc's faces";
    small_room(&disc, &disc_room);
    group = ptr(&disc, T(&disc) + T_TREES) + TREE_SIZE;
    split_group(&disc, group, 2);
    p16(&disc, group + 0x12, 2);
    p16(&disc, ptr(&disc, group - TREE_SIZE + 4) + 0xC, 2);     /* the first group has other faces */
    small_room(&d, &here);
    add_empty_groups(&d, 0, 2);
    CHECK(!take_group(&d, &disc, 7, at, low, to[0]) && !take_group(&d, &disc, 2, at, low, to[0]) && !take_group(&d, &disc, 1, nowhere, high, to[0]));
    CHECK(take_group(&d, &disc, 1, at, low, to[0]) && take_group(&d, &disc, 1, at, high, to[1]) && !d.bad && !disc.bad);
    CHECK((g32(&d, T(&d) + T_NUMTREES) == 4) && (g32(&d, T(&d) + T_NUMFACES) == 2 + 4));

    trees = ptr(&d, T(&d) + T_TREES);
    CHECK((g16(&d, trees + TREE_SIZE + 0x1A) == 1) && (g16(&d, trees + TREE_SIZE + 0x12) == 2) && (g16(&d, trees + 2 * TREE_SIZE + 0x1A) == 2));
    CHECK((ptr(&d, trees + TREE_SIZE + 8) - ptr(&d, trees + TREE_SIZE + 4)) / LEAF_SIZE == 2);
    reach(&d, ptr(&d, trees + TREE_SIZE), seen);

    for (i = 0; i < 6; i++)
    {
        CHECK(seen[i] == (i >= 2));
    }

    for (i = 0; i < 12; i++)
    {
        corner(&d, ptr(&d, T(&d) + T_FACES) + (2 + i / 3) * FACE_SIZE, i % 3, a);
        corner(&disc, ptr(&disc, T(&disc) + T_FACES) + (i / 3) * FACE_SIZE, i % 3, b);

        for (k = 0; k < 3; k++)
        {
            CHECK(a[k] == b[k] + to[i / 6][k]);
        }
    }

    scenario = "the other empty group stays empty";
    CHECK((ptr(&d, trees + 2 * TREE_SIZE + 8) - ptr(&d, trees + 2 * TREE_SIZE + 4) == LEAF_SIZE) &&
          (ptr(&d, trees + 2 * TREE_SIZE) == ptr(&d, trees + 2 * TREE_SIZE + 4)) && (g16(&d, ptr(&d, trees + 2 * TREE_SIZE) + 0xC) == 0));
    drm_free(&d);

    scenario = "a whole group";
    small_room(&d, &here);
    add_empty_groups(&d, 0, 1);
    CHECK(take_group(&d, &disc, 1, at, every, to[0]) && (g32(&d, T(&d) + T_NUMFACES) == 2 + 4));
    drm_free(&d);
    drm_free(&disc);
}

/* the picture of a face: piece 1 of a small room has the second one */
static int has_second_picture(Drm *d, long face) { return g16(d, face + F_ENTRY) == ENTRY_SIZE; }
static int has_third_picture(Drm *d, long face) { return g16(d, face + F_ENTRY) == 2 * ENTRY_SIZE; }

/* Pieces 1 and 2 of the first group are in the box */
static void test_faces_to_group(void)
{
    static const Piece4 piece[] = { SILL(0, 1000, 500, 0), SILL(2000, 3000, 500, 0), SILL(4000, 5000, 500, 0) };
    static const SmallRoom plan = { "here", 1, piece, COUNT(piece), NULL, 0, 0, 0 };
    static const short low[3] = { 1500, -3000, -1000 }, high[3] = { 6000, 3000, 2000 }, nowhere[3] = { 1600, 0, 0 };
    static const struct { const char *name; int (*goes)(Drm *d, long face); int backs, empty, faces; } row[] =
    {
        { "all faces in the box", NULL, 0, 0, 4 }, { "the faces that go", has_third_picture, 0, 0, 2 }, { "faces with their backs", NULL, 1, 0, 4 },
        { "faces into a group that is there", NULL, 0, 1, 4 }
    };
    int i, k, c, a[3], b[3];
    Drm d;

    for (i = 0; i < COUNT(row); i++)
    {
        long groups, tree, leaf, old, entries;
        int index;

        scenario = row[i].name;
        small_room(&d, &plan);
        point_at(&d, T(&d) + T_MORPHNORMALS, append(&d, 6 * 2));

        for (k = 0; k < 6; k++)
        {
            p16(&d, ptr(&d, T(&d) + T_MORPHNORMALS) + k * 2, 70 + k);
        }

        add_empty_groups(&d, 0, row[i].empty);
        groups = g32(&d, T(&d) + T_NUMTREES);
        entries = ptr(&d, T(&d) + T_TEXEND) - ptr(&d, T(&d) + T_TEXSTART);
        index = row[i].empty ? 1 : (int)groups;
        CHECK((faces_to_group(&d, index, low, high, row[i].goes, row[i].backs) == row[i].faces) && !d.bad);
        CHECK(g32(&d, T(&d) + T_NUMTREES) == groups + !row[i].empty);
        tree = find_tree(&d, index);
        CHECK(tree == ptr(&d, T(&d) + T_TREES) + index * TREE_SIZE);
        leaf = ptr(&d, tree);
        CHECK(g16(&d, leaf + LEAF_COUNT) == row[i].faces * (1 + row[i].backs));
        CHECK(g16(&d, ptr(&d, ptr(&d, T(&d) + T_TREES)) + LEAF_COUNT) == 6 - row[i].faces);     /* they left the first group */
        old = ptr(&d, T(&d) + T_FACES);

        for (k = 0; k < g16(&d, leaf + LEAF_COUNT); k++)
        {
            long face = ptr(&d, leaf + LEAF_FACES) + k * FACE_SIZE, number = (face - old) / FACE_SIZE;
            int back = (k >= row[i].faces), from = 6 - row[i].faces + k % row[i].faces;
            long picture = ptr(&d, T(&d) + T_TEXSTART) + g16(&d, face + F_ENTRY);

            CHECK(g16(&d, ptr(&d, T(&d) + T_MORPHNORMALS) + number * 2) == (back ? -1 : 1) * (70 + from));
            CHECK((g16(&d, face + F_ENTRY) >= entries) == back);        /* a back has a picture of its own, turned */
            CHECK(d.body[picture + (back ? 4 : 8) + 1] == 0);

            for (c = 0; c < 3; c++)
            {
                corner(&d, face, c, a);
                memcpy(b, (const int[3]){ piece[from / 2].at[(c == 0) ? 0 : c + from % 2][0], piece[from / 2].at[(c == 0) ? 0 : c + from % 2][1],
                    piece[from / 2].at[(c == 0) ? 0 : c + from % 2][2] }, sizeof(b));
                CHECK(back || (memcmp(a, b, sizeof(a)) == 0));
            }
        }

        CHECK(faces_to_group(&d, (int)g32(&d, T(&d) + T_NUMTREES), low, nowhere, NULL, 0) == 0);
        drm_free(&d);
    }

    scenario = "a face in the box that is not drawn would be lost";
    small_room(&d, &plan);
    p16(&d, ptr(&d, T(&d) + T_FACES) + 4 * FACE_SIZE + F_ENTRY, -1);
    CHECK(faces_to_group(&d, (int)g32(&d, T(&d) + T_NUMTREES), low, high, NULL, 0) == 0);
    drm_free(&d);
}

/* Only a part of the disc's group 1 joins group 2 */
static void test_take_some(void)
{
    static const Piece4 here_piece[] = { SILL(0, 1000, 500, 0) }, disc_piece[] = { SILL(0, 1000, 700, 0), SILL(3000, 4000, 700, 0) };
    static const SmallRoom here = { "here", 1, here_piece, COUNT(here_piece), NULL, 0, 0, 0 };
    static const SmallRoom disc_room = { "here", 1, disc_piece, COUNT(disc_piece), NULL, 0, 1, 0 };
    static const int shift[3] = { 10, 20, 30 };
    long group, face;
    int a[3], b[3], k;
    Drm d, disc;

    scenario = "the faces that go";
    small_room(&disc, &disc_room);
    group = ptr(&disc, T(&disc) + T_TREES) + TREE_SIZE;
    split_group(&disc, group, 2);
    p16(&disc, group + TREE_FLAGS, 2);
    small_room(&d, &here);
    add_empty_groups(&d, 0, 2);
    p16(&d, find_tree(&d, 2) + TREE_FLAGS, 8);
    CHECK(!take_some(&d, 2, &disc, 7, shift, NULL) && !take_some(&d, 7, &disc, 1, shift, NULL));
    CHECK(take_some(&d, 2, &disc, 1, shift, has_second_picture) && !d.bad && !disc.bad);
    group = find_tree(&d, 2);
    CHECK((g32(&d, T(&d) + T_NUMFACES) == 2 + 2) && (g32(&d, T(&d) + T_NUMVERTICES) == 4 + 4) && (g16(&d, group + TREE_FLAGS) == 8));
    face = ptr(&d, ptr(&d, group + 4) + LEAF_FACES);

    for (k = 0; k < 6; k++)
    {
        corner(&d, face + k / 3 * FACE_SIZE, k % 3, a);
        corner(&disc, ptr(&disc, T(&disc) + T_FACES) + (2 + k / 3) * FACE_SIZE, k % 3, b);
        CHECK((a[0] == b[0] + shift[0]) && (a[1] == b[1] + shift[1]) && (a[2] == b[2] + shift[2]));
    }

    drm_free(&d);
    drm_free(&disc);
}

/* a new wall: its normals look to +y, its picture stands upright, and its group has it in its bounds */
static void test_wall(void)
{
    static const Wall wall = { { 2000, 500, 100 }, 3, 2, 1, 1 };
    static const short like[3] = { 100, 700, -300 };
    static const int box[6] = { 2000, 500, 100, 2000 + 3 * TILE, 500, 100 + 2 * TILE };
    Drm d;
    long face, first, tree;
    int at[3][3], k, corners, normal;

    scenario = "a new wall";
    small_room(&d, &wide);
    first = g32(&d, T(&d) + T_NUMFACES);
    CHECK(add_wall(&d, &wall, like, 4) && !d.bad && (g32(&d, T(&d) + T_NUMFACES) == first + 5 * 2));

    for (face = ptr(&d, T(&d) + T_FACES) + first * FACE_SIZE; face < ptr(&d, T(&d) + T_FACES) + (first + 5 * 2) * FACE_SIZE; face += FACE_SIZE)
    {
        const unsigned char *image = d.body + ptr(&d, T(&d) + T_TEXSTART) + g16(&d, face + 10);
        int low = 30000, high = -30000;

        looks(&d, face, &corners, &normal);
        CHECK((corners == 1) && (normal == 1));

        for (k = 0; k < 3; k++)
        {
            corner(&d, face, k, at[k]);
            low = (at[k][0] < low) ? at[k][0] : low;
            high = (at[k][2] > high) ? at[k][2] : high;
        }

        for (k = 0; k < 3; k++)         /* its left edge is +x for the one who sees it, and its first line is at the top */
        {
            CHECK((image[k * 4] == ((at[k][0] == low) ? 63 : 0)) && (image[k * 4 + 1] == ((at[k][2] == high) ? 0 : 63)));
        }
    }

    tree = find_tree(&d, 4);
    CHECK((tree != 0) && (g16(&d, ptr(&d, tree) + 0xC) == 5 * 2) && (ptr(&d, ptr(&d, tree) + 8) == ptr(&d, T(&d) + T_FACES) + first * FACE_SIZE));
    check_bounds(&d, ptr(&d, tree), box, 1156);
    drm_free(&d);
}

/* A room's block starts as another one's. Its own picture goes to a new place there. */
static void test_base(void)
{
    static unsigned char image[2][CRM_SIZE];
    static const ImageMove move[] = { { 0, 0, 64, 64, 0, 0, 100, 64, 32, 16, 101, 2, 2 } };
    const unsigned short *block = (const unsigned short *)(image[1] + CRM_HEADER);
    LinkRoom room[2] = { { NULL, image[0], 0, 0, NULL }, { NULL, image[1], 0, 1, image[0] } };
    unsigned char *entry, first[ENTRY_SIZE];
    Drm d;
    int x, y;

    scenario = "a block starts as another room's";
    small_room(&d, &wide);

    for (entry = d.body + ptr(&d, T(&d) + T_TEXSTART); entry < d.body + ptr(&d, T(&d) + T_TEXEND); entry += ENTRY_SIZE)
    {
        entry[2] = BLOCK_W >> 4;                /* its colours at (0, 100), its picture at (0, 0) */
        entry[3] = 100 >> 2;
        entry[6] = 8;
    }

    room[1].level = &d;
    memset(image[0], 0x11, CRM_SIZE);
    memset(image[1], 0x22, CRM_SIZE);
    memcpy(first, d.body + ptr(&d, T(&d) + T_TEXSTART), ENTRY_SIZE);
    CHECK(move_images(room, 2, move, 1));

    for (y = 0; y < BLOCK_H; y++)
    {
        for (x = 0; x < BLOCK_W; x++)
        {
            int word = block[y * BLOCK_W + x], moved = (x >= 64) && (x < 80) && (y >= 32) && (y < 96);

            CHECK(moved ? (block[101 * BLOCK_W + 16 + (word & 15)] == 0x2222) : ((word == 0x1111) || ((y == 101) && (x >= 16) && (x < 32))));
        }
    }

    CHECK((image[1][0] == 0x22) && (image[0][CRM_HEADER + (32 * BLOCK_W + 64) * 2] == 0x11));
    memcpy(d.body + ptr(&d, T(&d) + T_TEXSTART), first, ENTRY_SIZE);
    CHECK(!move_images(room, 2, move, 1));      /* the other two pictures are not in the table now, and would be lost */

    scenario = "a picture of the table that no room has";
    {
        const ImageMove two[] = { move[0], { 128, 0, 64, 64, 0, 0, 100, 80, 32, 16, 102, 2, 2 } };

        room[1].base = NULL;                    /* so the other two can stay */
        memcpy(d.body + ptr(&d, T(&d) + T_TEXSTART), first, ENTRY_SIZE);
        CHECK(move_images(room, 2, two, 1));
        memcpy(d.body + ptr(&d, T(&d) + T_TEXSTART), first, ENTRY_SIZE);
        CHECK(!move_images(room, 2, two, 2));
    }
    drm_free(&d);
}

/* --- the two ways --- */

static const char *lost, *wrong;                    /* a file that is not there, and a way that refuses */
static int served;

static const char *change(Drm *level, LinkRoom *room, const char *name)
{
    if ((wrong != NULL) && (strcmp(wrong, name) == 0))
    {
        return "a door is not as expected";
    }

    CHECK((room[0].level == &level[0]) && (room[0].image != NULL) && (room[1].level == NULL) && (room[1].image != NULL));
    p32(&level[0], L_UNIT_ID, 1234);

    if (strcmp(name, "second") == 0)
    {
        name_music(&level[0], "own");
    }

    return NULL;
}

static const char *change_first(Drm *level, LinkRoom *room, Bank *sounds) { (void)sounds; CHECK(room[2].level == NULL); return change(level, room, "first"); }
static const char *change_second(Drm *level, LinkRoom *room, Bank *sounds) { (void)sounds; room[1].image[CRM_HEADER] = 5; return change(level, room, "second"); }

/* five1 is the second way's. This one goes on with what that made. */
static const char *change_third(Drm *level, LinkRoom *room, Bank *sounds)
{
    (void)sounds;
    CHECK((room[2].level == &level[2]) && room[2].some && (room[3].image != NULL) && (room[3].image[CRM_HEADER]++ == 5));

    return change(level, room, "third");
}

/* the other ways, which nobody asks for here */
const Route undercity_route, citadel_route, tower_window_route, last_rush_route, spirit_forge_route, fire_forge_route, sound_way_route, sunlight_way_route, force_altar_route, sound_forge_route, pillars_way_route, lair_retreat_route, retreat_seal_route, cathedral_route, cathedral_reed_route, kain3_route, pinnacle_route;

const Route oracle_route =
{
    { { "one1", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "uw" }, { "two1", NULL, NULL, NEW_BLOCK }, { "three1", NULL, NULL, READ_LEVEL } }, 3, change_first
};
const Route smokestack_route =
{
    { { "four1", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" }, { "five1", NULL, NULL, NEW_BLOCK }, { "door", "door2", NULL, NEW_LEVEL } }, 3, change_second
};

const Route lair_light_route =
{
    { { "six1", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" }, { "seven1", NULL, NULL, READ_BLOCK }, { "eight1", NULL, NULL, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
      { "five1", NULL, NULL, EARLIER_BLOCK } },
    4, change_third
};

static unsigned char *give(void *ctx, const char *build, const char *path, long *size)
{
    unsigned char *data = NULL;
    Drm d;

    (void)ctx;
    CHECK(build == NULL);

    if ((lost != NULL) && (strstr(path, lost) != NULL))
    {
        return NULL;
    }

    if (strstr(path, ".crm") != NULL)
    {
        *size = CRM_SIZE;
        return (unsigned char *)calloc(1, CRM_SIZE);
    }

    small_room(&d, &wide);
    data = drm_save(&d, size);
    drm_free(&d);

    return data;
}

static void take(void *ctx, const char *path, const unsigned char *data, long size)
{
    static const char *const want[] =
    {
        "\\kain2\\area\\one\\bin\\one1.drm", "\\kain2\\area\\one\\bin\\one1.crm", "\\kain2\\area\\two\\bin\\two1.crm",
        "\\kain2\\area\\four\\bin\\four1.drm", "\\kain2\\area\\four\\bin\\four1.crm", "\\kain2\\area\\five\\bin\\five1.crm",
        "\\kain2\\object\\door2\\door2.drm", "\\kain2\\area\\six\\bin\\six1.drm", "\\kain2\\area\\six\\bin\\six1.crm"
    };
    Drm d;

    (void)ctx;
    CHECK((served < COUNT(want)) && (strcmp(path, want[served]) == 0));
    CHECK((strstr(path, "five1") == NULL) || (data[CRM_HEADER] == 6));      /* both ways' changes, and one time */

    if ((strstr(path, "one1.drm") != NULL) || (strstr(path, "four1.drm") != NULL))
    {
        CHECK(drm_load(&d, data, size) && (g32(&d, L_UNIT_ID) == 1234));
        CHECK(strcmp((char *)d.body + ptr(&d, 0xF4), (served == 0) ? "uw" : "ml") == 0);     /* also in the place of a room's own */
        drm_free(&d);
    }

    served++;
}

static void test_routes(void)
{
    static const char *const file[] = { "one1.drm", "two1.crm", "three1.drm", "four1.crm", "five1.crm", "door.drm", "seven1.crm" };
    char report[200];
    int i;

    scenario = "the ways of a group are served";
    CHECK(uncut_way(WAY_SMOKESTACK, give, take, NULL, report, sizeof(report)) && (served == 9));

    for (i = 0; i < COUNT(file); i++)
    {
        char name[16];

        scenario = file[i];         /* it is missing: nothing is served, also of the way that has all of its files */
        served = 0;
        lost = file[i];
        snprintf(name, sizeof(name), "%.*s", (int)strcspn(file[i], "."), file[i]);
        CHECK(!uncut_way(WAY_SMOKESTACK, give, take, NULL, report, sizeof(report)) && (served == 0));
        CHECK((strncmp(report, name, strlen(name)) == 0) && (strstr(report, "is missing") != NULL));
    }

    lost = NULL;

    for (i = 0; i < 2; i++)
    {
        wrong = (i == 0) ? "second" : "third";
        scenario = wrong;           /* it refuses */
        CHECK(!uncut_way(WAY_SMOKESTACK, give, take, NULL, report, sizeof(report)) && (served == 0));
        CHECK(strcmp(report, "a door is not as expected") == 0);
    }

    wrong = NULL;
}

/* --- a prototype's room that keeps its own objects --- */

static const SmallObject door_object[] = { { "raziel", 0, 9001, { 0 }, 0 }, { "spldum", 0, 9002, { 0 }, 1 }, { "plswtch", 0, 9003, { 0 }, 0 } };
static const SmallObject old_object[] = { { "raziel", 0, 11, { 0 }, 0 } };

static void test_own_room(void)
{
    static const SmallRoom own = { "cave1", 61, wide_piece, COUNT(wide_piece), door_object, COUNT(door_object), 1, 1 };
    static const SmallRoom old = { "cave1", 0, wide_piece, COUNT(wide_piece), old_object, COUNT(old_object), 3, 0 };
    static const char *const objects[] = { "spldum" };
    static const int id[] = { -1, 1, 2, 3, -1 };       /* of the groups: the door is group 1 */
    long unit = hash_unit("cave1"), ev, trees;
    Drm d, disc;
    int i;

    scenario = "a room keeps its objects, with new IDs";
    small_room(&d, &own);
    small_room(&disc, &old);
    trees = ptr(&d, T(&d) + T_TREES);
    p32(&d, trees + TREE_SIZE + 0x1C, 9002);            /* BSPTree.splineID: what moves the door */
    ev = add_event(&d, 2);
    event_object(&d, ev, EVENT_ID_INSTANCE, 0, 61, 9003);
    event_object(&d, ev, EVENT_ID_EVENT, 1, 61, 0);
    p32(&disc, 0x13C, 77);
    CHECK(keep_place(&d, &disc, "cave1", 6700, objects, 1, 1) && !d.bad);
    CHECK((g32(&d, L_UNIT_ID) == unit) && (g32(&d, 0x13C) == 77) && has_object(&d, "spldum") && !has_object(&d, "plswtch"));

    for (i = 0; i < COUNT(door_object); i++)
    {
        CHECK(g32(&d, find_intro(&d, door_object[i].name, 0) + 0x14) == 6700 + i);
    }

    ev = find_event(&d, 2);
    CHECK((find_object(&d, ev, EVENT_ID_INSTANCE, O_ID, 6702) != 0) && (find_object(&d, ev, EVENT_ID_INSTANCE, O_UNIT, unit) != 0) &&
          (find_object(&d, ev, EVENT_ID_EVENT, O_UNIT, unit) != 0) && (find_object(&d, find_event(&d, 1), EVENT_ID_SIGNAL, O_UNIT, unit) != 0));

    scenario = "its door still knows what moves it";
    trees = ptr(&d, T(&d) + T_TREES);
    CHECK((g32(&d, T(&d) + T_NUMTREES) == 5) && (g32(&d, trees + TREE_SIZE + 0x1C) == 6701) && (g32(&d, trees + 0x1C) == 0));

    for (i = 1; i < COUNT(id); i++)
    {
        CHECK(g16(&d, trees + i * TREE_SIZE + 0x1A) == id[i]);
    }

    drm_free(&d);

    scenario = "a script that waits for another room";
    small_room(&d, &own);
    event_object(&d, find_event(&d, 1), EVENT_ID_SIGNAL, -5, 62, 0);
    CHECK(!keep_place(&d, &disc, "cave1", 6700, objects, 1, 1));
    drm_free(&d);

    scenario = "the disc's room has fewer groups";
    small_room(&d, &own);
    p32(&disc, T(&disc) + T_NUMTREES, 1);
    CHECK(!keep_place(&d, &disc, "cave1", 6700, objects, 1, 1));
    drm_free(&d);
    drm_free(&disc);
}

/* --- the light of a later room --- */

/* the colours of the material realm, and those of the spectral realm as 5 bits each */
static void set_light(Drm *d, long v, int r, int g, int b, int spectral)
{
    long at = ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + 8;

    d->body[at] = (unsigned char)r;
    d->body[at + 1] = (unsigned char)g;
    d->body[at + 2] = (unsigned char)b;
    p16(d, ptr(d, T(d) + T_MORPHCOLOR) + v * 2, spectral);
    p16(d, at - 2, (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));      /* as in all files of the game */
}

static int has_light(Drm *d, long v, int r, int g, int b, int spectral)
{
    long at = ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + 8;

    /* and the copy that comes back after a shift */
    return (d->body[at] == r) && (d->body[at + 1] == g) && (d->body[at + 2] == b) && (g16(d, at - 2) == ((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10))) &&
        ((g16(d, ptr(d, T(d) + T_MORPHCOLOR) + v * 2) & 0x7FFF) == spectral);
}

/* The later room is the older one without its last piece, 1000 further along x and
 * up to 2 units off. */
static void test_light(void)
{
    static const Piece4 piece[] = { SILL(0, 1000, 0, 0), SILL(2000, 3000, 0, 0), SILL(3040, 4000, 0, 0) };
    static const Piece4 later_piece[] = { SILL(1002, 1998, 1, 0), SILL(3000, 4000, 0, -2) };
    static const SmallRoom older = { "cave1", 0, piece, COUNT(piece), NULL, 0, 0, 0 }, later = { "cave1", 0, later_piece, COUNT(later_piece), NULL, 0, 0, 0 };
    static const int by[3] = { -1000, 0, 0 }, far[3] = { 3000, 0, 0 };
    Drm d, like;
    int v;

    scenario = "a room gets the later one's light";
    small_room(&d, &older);
    small_room(&like, &later);
    CHECK(!take_light(&d, &like, by, 1));                  /* no light for the spectral realm */
    point_at(&d, T(&d) + T_MORPHCOLOR, append(&d, g32(&d, T(&d) + T_NUMVERTICES) * 2));
    point_at(&like, T(&like) + T_MORPHCOLOR, append(&like, g32(&like, T(&like) + T_NUMVERTICES) * 2));

    for (v = 0; v < 12; v++)
    {
        set_light(&d, v, 100, (v < 8) ? 50 : 10, 20, (3 << 10) | (30 << 5) | 5);
    }

    for (v = 0; v < 8; v++)
    {
        set_light(&like, v, 110 + v, 30, 25, (4 << 10) | (31 << 5) | (6 + v));
    }

    CHECK(take_light(&d, &like, by, 1) && !d.bad);

    for (v = 0; v < 8; v++)
    {
        CHECK(has_light(&d, v, 110 + v, 30, 25, (4 << 10) | (31 << 5) | (6 + v)));
    }

    scenario = "a corner without a twin changes as the nearest one does";
    CHECK(has_light(&d, 8, 115, 0, 25, (4 << 10) | (31 << 5) | 11));        /* beside corner 5, and no colour is less than 0 */
    CHECK(has_light(&d, 11, 116, 0, 25, (4 << 10) | (31 << 5) | 12));       /* beside corner 6 */

    scenario = "a room gets the later one's light in the spectral realm only";
    set_light(&d, 2, 100, 50, 20, 0);
    CHECK(take_light(&d, &like, by, 0) && has_light(&d, 2, 100, 50, 20, (4 << 10) | (31 << 5) | 8));

    scenario = "a room of another shape gives no light";
    CHECK(!take_light(&d, &like, far, 1));
    drm_free(&d);
    drm_free(&like);
}

/* Eleven corners, so that the list of the spectral realm's normals starts between two multiples of 4, just behind the light. */
static void test_grown_light(void)
{
    static const Piece4 piece[] = { SILL(0, 1000, 0, 0), SILL(2000, 3000, 0, 0), SILL(3040, 4000, 0, 0) };
    static const SmallRoom room = { "cave1", 0, piece, COUNT(piece), NULL, 0, 0, 0 };
    static const int more[2][3] = { { 4, 1, 0 }, { 3, 2, 1 } };         /* corners, faces, groups */
    Drm d;
    long light, normals, size;
    int i, corners = 11, faces = 6;

    scenario = "a room that grows two times keeps its light and has no old lists";
    small_room(&d, &room);
    p32(&d, T(&d) + T_NUMVERTICES, corners);
    light = append(&d, (corners + faces) * 2 + 2);
    point_at(&d, T(&d) + T_MORPHCOLOR, light);
    point_at(&d, T(&d) + T_MORPHNORMALS, light + corners * 2);
    point_at(&d, T(&d) + T_MORPHDIFF, light + (corners + faces) * 2);

    for (i = 0; i <= corners + faces; i++)
    {
        p16(&d, light + i * 2, 100 + i);
    }

    size = d.size;

    for (i = 0; i < 2; i++)
    {
        grow_terrain(&d, more[i][0], more[i][1], more[i][2]);
        size += more[i][0] * VERTEX_SIZE + more[i][1] * FACE_SIZE + more[i][2] * TREE_SIZE + (more[i][0] + more[i][1]) * 2;
    }

    CHECK(!d.bad && (g32(&d, T(&d) + T_NUMVERTICES) == 18) && (g32(&d, T(&d) + T_NUMFACES) == 9));
    CHECK((d.size >= size) && (d.size <= size + 2 * 2 * 2));            /* each list ends up to 2 bytes later each time */
    light = ptr(&d, T(&d) + T_MORPHCOLOR);
    normals = ptr(&d, T(&d) + T_MORPHNORMALS);

    for (i = 0; i < 18; i++)
    {
        CHECK(g16(&d, light + i * 2) == ((i < corners) ? 100 + i : 0));
    }

    for (i = 0; i < 9; i++)
    {
        CHECK(g16(&d, normals + i * 2) == ((i < faces) ? 100 + corners + i : 0));
    }

    CHECK(g16(&d, ptr(&d, T(&d) + T_MORPHDIFF)) == 100 + corners + faces);
    CHECK((light + 18 * 2 <= normals) && (normals + 9 * 2 <= ptr(&d, T(&d) + T_MORPHDIFF)));
    drm_free(&d);
}

/* The light goes over a doorway. Under the next room's doorway is a wall with light. Its trigger has corners there too, which are black. */
static void test_joined_light(void)
{
    static const Piece4 piece[] = { SILL(100, 1100, 700, 0), WAY(100, 1100, 700, 0, 5) }, next_piece[] = { WAY(5100, 6100, 900, 10, 8), SILL(5140, 6060, 900, 10) };
    static const SmallRoom one = { "wide", 1, piece, COUNT(piece), NULL, 0, 0, 0 }, other = { "narrow", 2, next_piece, COUNT(next_piece), NULL, 0, 0, 0 };
    Drm d, from;
    int v;

    scenario = "the corners at a doorway get the next room's light";
    small_room(&d, &one);
    small_room(&from, &other);
    CHECK(!join_light(&d, 5, &from, 8, 50));            /* no light for the spectral realm */
    point_at(&d, T(&d) + T_MORPHCOLOR, append(&d, g32(&d, T(&d) + T_NUMVERTICES) * 2));
    point_at(&from, T(&from) + T_MORPHCOLOR, append(&from, g32(&from, T(&from) + T_NUMVERTICES) * 2));

    for (v = 0; v < 8; v++)
    {
        set_light(&d, v, 10, 10, 10, 1);
        set_light(&from, v, (v < 4) ? 0 : 100 + v, 0, 90, (v < 4) ? 0 : v);
    }

    CHECK(!join_light(&d, 6, &from, 8, 50) && !join_light(&d, 5, &from, 7, 50));    /* no such doorway */
    CHECK(!join_light(&d, 5, &from, 8, 30) && has_light(&d, 2, 10, 10, 10, 1));     /* the next corner is 40 away */
    CHECK(join_light(&d, 5, &from, 8, 50) && !d.bad);
    CHECK(has_light(&d, 2, 106, 0, 90, 6) && has_light(&d, 3, 107, 0, 90, 7));
    CHECK(has_light(&d, 0, 10, 10, 10, 1) && has_light(&d, 1, 10, 10, 10, 1));      /* the foot of the wall is not at the doorway */
    drm_free(&d);
    drm_free(&from);
}

/* --- rooms without light --- */

static void add_colours(Drm *d)
{
    point_at(d, T(d) + T_MORPHCOLOR, append(d, g32(d, T(d) + T_NUMVERTICES) * 2));
}

/* a piece of wall that is seen from +y */
#define PANEL(x0, x1, z0, z1)   { { { x1, 500, z0 }, { x0, 500, z0 }, { x0, 500, z1 }, { x1, 500, z1 } } }

/* The drawn face of the first group that has this place of the wall, and what its picture shows there: how many */
static int shown_at(Drm *d, double x, double z, double uv[2])
{
    long tree = ptr(d, T(d) + T_TREES), leaf;
    int i, k, found = 0;

    for (leaf = ptr(d, tree + 4); leaf < ptr(d, tree + 8); leaf += LEAF_SIZE)
    {
        for (i = 0; i < g16(d, leaf + 0xC); i++)
        {
            long face = ptr(d, leaf + 8) + i * FACE_SIZE;
            const unsigned char *image = d->body + ptr(d, T(d) + T_TEXSTART) + (g16(d, face + 10) & 0xFFFF);
            double part[3], all;
            int at[3][3];

            for (k = 0; k < 3; k++)
            {
                corner(d, face, k, at[k]);
            }

            all = (double)(at[1][0] - at[0][0]) * (at[2][2] - at[0][2]) - (double)(at[2][0] - at[0][0]) * (at[1][2] - at[0][2]);
            part[1] = ((x - at[0][0]) * (at[2][2] - at[0][2]) - (at[2][0] - at[0][0]) * (z - at[0][2])) / all;
            part[2] = ((at[1][0] - at[0][0]) * (z - at[0][2]) - (x - at[0][0]) * (at[1][2] - at[0][2])) / all;
            part[0] = 1 - part[1] - part[2];

            if ((d->body[face + 6] == 0) && (at[0][1] + at[1][1] + at[2][1] == 1500) && (part[0] > 0) && (part[1] > 0) && (part[2] > 0))
            {
                CHECK((all < 0) && ((g16(d, face + 8) == 1) || (g16(d, ptr(d, T(d) + T_NORMALS) + g16(d, face + 8) * 6 + 2) == 4096)));     /* seen from +y */
                found++;

                for (k = 0; k < 2; k++)
                {
                    uv[k] = part[0] * image[k] + part[1] * image[4 + k] + part[2] * image[8 + k];
                }
            }
        }
    }

    return found;
}

/* Four tiles of a wall end in the air. The first is whole. The second is a half, or has its foot under
 * its middle. The third has half the height and is over another tile. The fourth has a roof. A doorway beside it and a wall
 * far below stay as they are. */
static void test_raised_walls(void)
{
    static const Piece4 piece[] =
    {
        PANEL(0, 640, 0, 640), PANEL(640, 1280, 0, 640), PANEL(1280, 1920, 0, 320), PANEL(1280, 1920, 320, 640), PANEL(1920, 2560, 0, 640),
        { { { 1920, 500, 640 }, { 2560, 500, 640 }, { 2560, 900, 640 }, { 1920, 900, 640 } } }, PANEL(0, 640, -2000, -1360), WAY(2560, 3200, 500, 0, 7)
    };
    static const SmallRoom shape = { "tall", 3, piece, COUNT(piece), NULL, 0, 0, 0 };
    enum { FACES = COUNT(piece) * 2, MORE = 1 + (2 + 2 + 4) * 2 };
    static const unsigned char upper[6] = { 0, 63, 63, 0, 0, 0 };       /* the picture's places in the second half of a piece */
    Drm d;
    static const char *const name[] =
    {
        "walls go on over a tile that has only its lower left half", "walls go on over a tile that has only its lower right half",
        "walls go on over a tile that has its foot under its middle"
    };
    int half, x, z, i, k;

    for (half = 0; half < COUNT(name); half++)
    {
        int more = MORE - (half == 2), gone = (half == 2) ? 2 : 3, seen[FACES + MORE] = { 0 }, at[3];
        long entries, tree, leaf;

        scenario = name[half];
        small_room(&d, &shape);
        entries = ptr(&d, T(&d) + T_TEXEND);
        insert(&d, entries, COUNT(piece) * ENTRY_SIZE);

        for (i = 0; i < COUNT(piece) - 1; i++)
        {
            for (k = 0; k < 6; k++)
            {
                d.body[entries + i * ENTRY_SIZE + (k / 2) * 4 + k % 2] = upper[k];
            }

            p16(&d, ptr(&d, T(&d) + T_FACES) + (i * 2 + 1) * FACE_SIZE + 10, (COUNT(piece) + i) * ENTRY_SIZE);
        }

        if (half == 1)
        {
            p16(&d, ptr(&d, T(&d) + T_FACES) + 2 * FACE_SIZE + 4, 7);
            d.body[ptr(&d, T(&d) + T_TEXSTART) + ENTRY_SIZE + 8] = 0;
        }

        if (half == 2)          /* the lower left corner of its upper half goes to the middle, and its picture's too */
        {
            p16(&d, ptr(&d, T(&d) + T_VERTICES) + 4 * VERTEX_SIZE, 960);
            d.body[entries + ENTRY_SIZE] = 32;
        }

        CHECK(!raise_walls(&d, 100, 1920));             /* a room without colours for the spectral realm */
        add_colours(&d);

        set_light(&d, 3, 80, 160, 240, 1234);           /* the corners at x 640 */
        set_light(&d, 5, 80, 160, 240, 1234);
        set_light(&d, 6, 80, 160, 240, 1234);
        p16(&d, split_group(&d, ptr(&d, T(&d) + T_TREES), FACES - 2) + 0xE, 1);
        drop_face(&d, ptr(&d, ptr(&d, T(&d) + T_TREES) + 4), gone);
        CHECK(!raise_walls(&d, 700, 1920));             /* no wall is so high */
        CHECK(raise_walls(&d, 100, 1920) && !d.bad && (g32(&d, T(&d) + T_NUMFACES) == FACES + more));

        for (x = 43; x < 2560; x += 80)
        {
            for (z = 31; z < 2600; z += 77)
            {
                int height = (x / 640 == 2) ? 320 : 640, n;
                double uv[2] = { 0, 0 };

                if ((half == 2) && (x / 640 == 1) && (z < 640))
                {
                    continue;
                }

                n = shown_at(&d, x, z, uv);
                CHECK(n == (z < ((x / 640 == 3) ? 640 : 1920)));
                CHECK((n == 0) || ((fabs(uv[0] - 63 * (1 - x % 640 / 640.0)) < 1.5) && (fabs(uv[1] - 63 * (1 - z % height / (double)height)) < 1.5)));
            }
        }

        tree = ptr(&d, T(&d) + T_TREES);
        reach(&d, ptr(&d, tree), seen);

        for (i = 0; i < FACES + more; i++)
        {
            CHECK(seen[i] == (i != FACES - 3));     /* the last face of its leaf took the place of the missing half */
        }

        for (leaf = ptr(&d, tree + 4) + 2 * LEAF_SIZE; leaf < ptr(&d, tree + 8); leaf += LEAF_SIZE)
        {
            check_box(&d, leaf);
        }

        for (i = FACES * 3; i < (FACES + more) * 3; i++)
        {
            long face = ptr(&d, T(&d) + T_FACES) + (i / 3) * FACE_SIZE;

            corner(&d, face, i % 3, at);
            CHECK((at[2] <= 640) || ((at[0] == 640) ? has_light(&d, g16(&d, face + (i % 3) * 2), 80, 160, 240, 1234) : has_light(&d, g16(&d, face + (i % 3) * 2), 0, 0, 0, 0)));
        }

        drm_free(&d);
    }
}

/* The upper edge of a tile is not level, and the walls beside it are. All go on to one height, with no
 * gap. A wall that needs no more tiles gets no leaf. */
static void test_uneven_walls(void)
{
    static const Piece4 piece[] =
    {
        PANEL(0, 640, 0, 640), { { { 1280, 500, 0 }, { 640, 500, 0 }, { 640, 500, 640 }, { 1280, 500, 601 } } }, { { { 1920, 500, 0 }, { 1280, 500, 0 }, { 1280, 500, 601 }, { 1920, 500, 601 } } },
        PANEL(3000, 3640, 0, 640), PANEL(4000, 4640, 0, 640), PANEL(5000, 5640, 0, 640), PANEL(6000, 6640, 0, 640), PANEL(7000, 7640, 0, 640), PANEL(8000, 8640, 1260, 1900)
    };
    static const SmallRoom shape = { "uneven", 3, piece, COUNT(piece), NULL, 0, 0, 0 };
    enum { FACES = COUNT(piece) * 2, MORE = 8 * 2 * 2 };
    int seen[FACES + MORE] = { 0 }, x, z, i;
    double uv[2];
    long tree;
    Drm d;

    scenario = "walls go on over a tile with a slanted top";
    small_room(&d, &shape);
    add_colours(&d);
    CHECK(raise_walls(&d, 100, 1920) && !d.bad && (g32(&d, T(&d) + T_NUMFACES) == FACES + MORE));

    for (x = 43; x < 1920; x += 80)
    {
        for (z = 31; z < 1920; z += 77)
        {
            CHECK(shown_at(&d, x, z, uv) == 1);
        }
    }

    tree = ptr(&d, T(&d) + T_TREES);
    CHECK((ptr(&d, tree + 8) - ptr(&d, tree + 4)) / LEAF_SIZE == 1 + 8);        /* one for each wall that goes on */
    CHECK(d.body[ptr(&d, offsetof(Level, objectNameList))] == 255);     /* the list after the leaves */
    reach(&d, ptr(&d, tree), seen);

    for (i = 0; i < FACES + MORE; i++)
    {
        CHECK(seen[i] == 1);
    }

    drm_free(&d);
}

#define SPECTRAL(r, g, b)       ((r) | ((g) << 5) | ((b) << 10))

/* A dark tunnel between a red room at x 0 and a blue one at x 4000. Its middle is as
 * far from both. Corners 4 and 5 are brighter than the others. */
static void test_way(void)
{
    static const Piece4 tunnel_piece[] = { SILL(0, 4000, 0, 0), SILL(1900, 2100, 0, 0), WAY(-100, 100, 0, -600, 5), WAY(3900, 4100, 0, -600, 6) };
    static const Piece4 red_piece[] = { SILL(400, 600, 0, 0), SILL(9000, 9100, 0, 0), WAY(-100, 100, 0, -600, 7) };
    static const SmallRoom tunnel = { "tunnel", 0, tunnel_piece, COUNT(tunnel_piece), NULL, 0, 0, 0 }, red = { "red", 0, red_piece, COUNT(red_piece), NULL, 0, 0, 0 };
    WayEnd end[2];
    Drm d, one, other;
    int v;

    scenario = "the light goes from one end's to the other's";
    small_room(&d, &tunnel);
    small_room(&one, &red);
    small_room(&other, &red);
    CHECK(!way_end(&d, 5, &one, 7, &end[0]) && !light_way(&d, end));    /* no light for the spectral realm */
    add_colours(&d);
    add_colours(&one);
    add_colours(&other);

    for (v = 0; v < 8; v++)         /* the light far from the doorway does not count for it, nor does that of the trigger */
    {
        int bright = (v == 4) || (v == 5) ? 60 : 36;

        set_light(&d, v, bright - 20, bright, bright + 20, SPECTRAL(4, 4, 4));
        set_light(&one, v, (v < 4) ? 120 : 200, 40, 0, SPECTRAL((v < 4) ? 20 : 30, 10, 0));
        set_light(&other, v, 0, 40, 120, SPECTRAL(0, 10, 20));
    }

    CHECK(!way_end(&d, 9, &one, 7, &end[0]) && !way_end(&d, 5, &one, 9, &end[0]));      /* no such doorway */
    CHECK(way_end(&d, 5, &one, 7, &end[0]) && way_end(&d, 6, &other, 7, &end[1]));
    CHECK((end[0].at[0] == 0) && (end[0].at[2] == -150) && (end[1].at[0] == 4000) && (end[0].light[0] == 120) && (end[0].light[3] == 20) && (end[1].light[5] == 20));
    CHECK(light_way(&d, end) && !d.bad);
    /* the mean of the tunnel is 42. The ends are 150 from their corners, and 4,002.8 from the others'. */
    CHECK(has_light(&d, 0, 99, 34, 4, SPECTRAL(17, 9, 1)) && has_light(&d, 2, 4, 34, 99, SPECTRAL(1, 9, 17)));
    CHECK((d.body[ptr(&d, T(&d) + T_VERTICES) + 4 * VERTEX_SIZE + 8] > 85) && (d.body[ptr(&d, T(&d) + T_VERTICES) + 4 * VERTEX_SIZE + 8] < 92));     /* 60 * 1.43, a little nearer to the red end */

    scenario = "a dead end has the mean light of the room beside it";
    CHECK(far_end(&d, &end[0], &one, &end[1]) && (end[1].at[0] == 4000) && (end[1].light[0] == 160) && (end[1].light[3] == 25));
    drm_free(&d);
    drm_free(&one);
    drm_free(&other);
}

static void test_rule(void)
{
    static const Piece4 piece[] = { SILL(0, 1000, 0, 0), SILL(2000, 3000, 0, 0) };
    static const SmallRoom hall = { "hall", 0, piece, COUNT(piece), NULL, 0, 0, 0 };
    Drm d, one, other;
    Drm *const lit[] = { &one, &other };
    int v;

    scenario = "the spectral light follows the material light as in the rooms beside it";
    small_room(&d, &hall);
    small_room(&one, &hall);
    small_room(&other, &hall);
    CHECK(!light_like(&d, lit, 2));
    add_colours(&d);
    add_colours(&one);
    add_colours(&other);

    for (v = 0; v < 8; v++)         /* 240 more in all: green rises by 8, and blue falls by 10. Red is always 3 */
    {
        set_light(&d, v, v * 8, v * 16, v * 24, SPECTRAL(4, 4, 4));
        set_light(&one, v, 90, 100, 110, SPECTRAL(3, 12, 10));
        set_light(&other, v, 0, 20, 40, SPECTRAL(3, 4, 20));
    }

    CHECK(!light_like(&d, lit, 1));             /* one brightness shows no rule */
    CHECK(light_like(&d, lit, 2) && !d.bad);
    CHECK(has_light(&d, 0, 0, 0, 0, SPECTRAL(3, 2, 22)) && has_light(&d, 5, 40, 80, 120, SPECTRAL(3, 10, 12)));
    drm_free(&d);
    drm_free(&one);
    drm_free(&other);
}

/* --- bends and a railing --- */

static void add_moves(Drm *d, const short (*move)[7], int moves)
{
    long list = append(d, ((moves + 1) * MORPH_SIZE + 3) & ~3L);
    int i;

    for (i = 0; i < moves * 7; i++)
    {
        p16(d, list + i * 2, move[i / 7][i % 7]);
    }

    p16(d, list + moves * MORPH_SIZE + 6, -1);
    point_at(d, T(d) + T_MORPHDIFF, list);
    point_at(d, T(d) + T_MORPHNORMALS, append(d, g32(d, T(d) + T_NUMFACES) * 2));
}

#define DRAWN_CORNERS   12      /* then the trigger's, which stay */

/* how far the drawn corners at a place move: 1, or 0 where they do not agree */
static int moves_by(Drm *d, int x, int y, int z, int bx, int by, int bz)
{
    long v, m;
    int found = 0, ok = 1;

    for (v = 0; v < DRAWN_CORNERS; v++)
    {
        long at = ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE;
        int is[3] = { 0, 0, 0 };

        if ((g16(d, at) != x) || (g16(d, at + 2) != y) || (g16(d, at + 4) != z))
        {
            continue;
        }

        for (m = ptr(d, T(d) + T_MORPHDIFF); g16(d, m + 6) >= 0; m += MORPH_SIZE)
        {
            if (g16(d, m + 6) == v)
            {
                CHECK((g16(d, m + 8) == x) && (g16(d, m + 10) == y) && (g16(d, m + 12) == z));
                is[0] = g16(d, m);
                is[1] = g16(d, m + 2);
                is[2] = g16(d, m + 4);
            }
        }

        found++;
        ok = ok && (is[0] == bx) && (is[1] == by) && (is[2] == bz);
    }

    return ok && (found > 0);
}

/* Two walls with a common edge at x 1000. A floor is before the second one, and two doorways
 * are at the first one's end: 5 ends there, and 6 before it. The earlier room is 10 lower. */
static void test_bends(void)
{
    static const Piece4 piece[] =
    {
        SILL(0, 1000, 0, 0), SILL(1000, 2000, 0, 0), { { { 1000, -500, 0 }, { 2000, -500, 0 }, { 2000, 0, 0 }, { 1000, 0, 0 } }, 0, NULL }, WAY(-600, 0, 0, -300, 5),
        WAY(-700, -100, 0, -300, 6)
    };
    static const Piece4 next_piece[] = { SILL(5600, 6600, 0, 0), WAY(4900, 5500, 0, -300, 8), WAY(9000, 9300, 0, -300, 9) };
    static const SmallRoom hall = { "hall", 0, piece, COUNT(piece), NULL, 0, 0, 0 }, next = { "next", 0, next_piece, COUNT(next_piece), NULL, 0, 0, 0 };
    /* the move, a corner's number, its place. The wall's foot at 1000 has two corners in the
     * earlier room, and they part. */
    static const short move[][7] =
    {
        { 30, 40, 0, 0, 1000, 1, -310 }, { 0, -20, 0, 1, 1000, 0, -311 }, { 0, 60, 0, 2, 2000, 0, -10 }, { 0, 70, 0, 3, 0, 0, -310 }, { 0, 80, 0, 4, 0, 0, -10 },
        { 0, 90, 0, 5, 7000, 0, -10 }
    };
    static const int up[3] = { 0, 0, 10 };
    static const short middle[2] = { 2300, 200 }, beside_floor[2] = { 1200, -700 };        /* 361 from the end of the second wall, 283 from the floor */
    Drm d, from, beside;
    const Held edge = { 5, &beside, 9 }, shared = { 6, &beside, 8 };       /* the room beside has the wall's end by the second one only */
    long leaf, other, node, normals, n;
    int before;

    scenario = "a room bends where the earlier one does";
    small_room(&d, &hall);
    small_room(&from, &hall);
    small_room(&beside, &next);
    node = split_group(&d, ptr(&d, T(&d) + T_TREES), 2);
    add_moves(&from, move, COUNT(move));
    CHECK(!take_bends(&d, &from, up, 0, 1, NULL, 0));      /* no list */
    add_moves(&d, NULL, 0);
    normals = g32(&d, T(&d) + T_NUMNORMALS);
    CHECK(take_bends(&d, &from, up, 0, 1, NULL, 0) && !d.bad);
    CHECK(moves_by(&d, 1000, 0, -300, 30, 40, 0) && moves_by(&d, 2000, 0, 0, 0, 60, 0) && moves_by(&d, 0, 0, -300, 0, 70, 0) && moves_by(&d, 0, 0, 0, 0, 80, 0));
    CHECK(moves_by(&d, 1000, 0, 0, 0, 0, 0) && moves_by(&d, 1000, -500, 0, 0, 0, 0));
    /* the first wall leans now, but not in the material realm */
    CHECK((g32(&d, T(&d) + T_NUMNORMALS) > normals) && (abs(g16(&d, ptr(&d, T(&d) + T_MORPHNORMALS))) >= normals) && (g16(&d, ptr(&d, T(&d) + T_FACES) + 8) == 1));
    n = ptr(&d, T(&d) + T_NORMALS) + abs(g16(&d, ptr(&d, T(&d) + T_MORPHNORMALS))) * 6;
    /* of the corners 0 70 -300, 1030 40 -300 and 1000 0 0, as 4,096: 118, 4057, 553 */
    CHECK(((g16(&d, n) & 0x1FFF) == 118) && (abs(g16(&d, n + 2)) == 4057) && (abs(g16(&d, n + 4)) == 553) && (g16(&d, n + 2) * g16(&d, n + 4) > 0));

    /* no move is longer than 80 */
    leaf = ptr(&d, ptr(&d, T(&d) + T_TREES) + 4);
    CHECK((g16(&d, leaf + 6) == 0) && (g16(&d, leaf + 0x2E) == 80) && (g16(&d, leaf + 0x10) == 0) && (g16(&d, leaf + 0x1C) == -80) && (g16(&d, leaf + 0x22) == 80));
    CHECK((g16(&d, node + 6) == 0) && (g16(&d, node + 0x22) == 80) && (g16(&d, node + 0x24) == 80) && (g16(&d, node + 0x26) == -80));
    CHECK((g16(&d, node + 0x28) == 0) && (g16(&d, node + 0x2A) == 0));      /* the material realm's */
    CHECK(!take_bends(&d, &from, up, 0, 1, NULL, 0) && moves_by(&d, 1000, 0, -300, 30, 40, 0));       /* nothing new, and it keeps what it has */
    drm_free(&d);

    scenario = "a ring of corners moves to its middle, with the room's other bends";
    small_room(&d, &hall);
    split_group(&d, ptr(&d, T(&d) + T_TREES), 2);           /* else the two groups have one leaf */
    CHECK(bend_ring(&d, 0, middle, 400, 25) == 0);          /* no list */
    add_moves(&d, NULL, 0);
    CHECK((bend_ring(&d, 77, middle, 400, 25) == 0) && (bend_ring(&d, 0, middle, 350, 25) == 0) && (g16(&d, ptr(&d, T(&d) + T_MORPHDIFF) + 6) < 0));
    leaf = ptr(&d, ptr(&d, T(&d) + T_TREES) + 4);
    other = ptr(&d, ptr(&d, T(&d) + T_TREES) + TREE_SIZE + 4);
    before = g16(&d, other + 0x2E);
    CHECK((g16(&d, leaf + 0x2E) == 0) && (other != leaf));
    CHECK((bend_ring(&d, 0, middle, 400, 25) == 3) && !d.bad);          /* two of the second wall, and one of the floor */
    CHECK(moves_by(&d, 2000, 0, 0, 75, 50, 0) && moves_by(&d, 2000, 0, -300, 75, 50, 0) && moves_by(&d, 1000, 0, 0, 0, 0, 0));
    CHECK((g16(&d, leaf + 0x2E) == 91) && (g16(&d, other + 0x2E) == before));       /* only its own group gets wider */
    CHECK(take_bends(&d, &from, up, 0, 1, NULL, 0) && !d.bad);
    CHECK((bend_ring(&d, 0, beside_floor, 400, 25) == 1) && !d.bad);
    CHECK(moves_by(&d, 2000, 0, -300, 75, 50, 0) && moves_by(&d, 1000, 0, -300, 30, 40, 0) && moves_by(&d, 1000, -500, 0, 50, -50, 0));
    drm_free(&d);

    scenario = "a corner that came later stays";
    small_room(&d, &hall);
    add_moves(&d, NULL, 0);
    CHECK(take_bends(&d, &from, up, 4, 1, NULL, 0) && !d.bad);          /* the first wall's four can move */
    CHECK(moves_by(&d, 0, 0, -300, 0, 70, 0) && moves_by(&d, 2000, 0, 0, 0, 0, 0));
    drm_free(&d);

    scenario = "a floor and a doorway stay";
    small_room(&d, &hall);
    add_moves(&d, NULL, 0);
    CHECK(take_bends(&d, &from, up, 0, 0, &edge, 1) && !d.bad);
    CHECK(moves_by(&d, 2000, 0, 0, 0, 0, 0) && moves_by(&d, 0, 0, 0, 0, 0, 0) && moves_by(&d, 0, 0, -300, 0, 0, 0) && moves_by(&d, 1000, 0, -300, 30, 40, 0));
    drm_free(&d);

    scenario = "what the next room has too stays";
    small_room(&d, &hall);
    add_moves(&d, NULL, 0);
    CHECK(take_bends(&d, &from, up, 0, 1, &shared, 1) && !d.bad);
    CHECK(moves_by(&d, 0, 0, -300, 0, 0, 0) && moves_by(&d, 0, 0, 0, 0, 0, 0));
    CHECK(moves_by(&d, 1000, 0, -300, 30, 40, 0) && moves_by(&d, 2000, 0, 0, 0, 60, 0));       /* too far from the doorway */
    drm_free(&d);
    drm_free(&from);
    drm_free(&beside);
}

/* The earlier walkway has other planks and a rail on them. */
static void test_rail(void)
{
#define PLANK(x0, x1)   { { { x0, 0, 0 }, { x1, 0, 0 }, { x1, 500, 0 }, { x0, 500, 0 } }, 0, NULL }
    static const Piece4 piece[] = { PLANK(0, 2000), SILL(0, 2000, 0, 0) };
    static const Piece4 earlier_piece[] = { PLANK(0, 900), PLANK(900, 2000), SILL(0, 2000, 0, 0), SILL(0, 2000, 500, 300), SILL(0, 2000, 900, 300) };
    static const SmallRoom hall = { "hall", 0, piece, COUNT(piece), NULL, 0, 0, 0 }, earlier = { "hall", 0, earlier_piece, COUNT(earlier_piece), NULL, 0, 0, 0 };
    static const short low[3] = { 0, 0, -300 }, high[3] = { 2000, 500, 300 };
    static const int here[3] = { 0, 0, 0 };
    long tree, leaf;
    int faces = 0, v, i;
    Drm d, from;

    scenario = "the railing comes back, and the planks stay";
    small_room(&d, &hall);
    small_room(&from, &earlier);
    add_colours(&d);
    add_colours(&from);

    for (v = 0; v < 8; v++)
    {
        set_light(&d, v, 10 + v, 20, 30, 5);
    }

    CHECK(add_rail(&d, &from, low, high, here) && !d.bad);
    tree = ptr(&d, T(&d) + T_TREES);

    for (leaf = ptr(&d, tree + 4); leaf < ptr(&d, tree + 8); leaf += LEAF_SIZE)
    {
        faces += g16(&d, leaf + 0xC);
    }

    CHECK((faces == 6) && (g32(&d, T(&d) + T_NUMFACES) == 6) && (g32(&d, T(&d) + T_NUMVERTICES) == 12));       /* ours, and one piece */

    for (i = 4 * 3; i < 6 * 3; i++)     /* its foot is the plank's edge, corners 2 and 3. The rest has the light of these */
    {
        long at = ptr(&d, T(&d) + T_VERTICES);

        v = g16(&d, ptr(&d, T(&d) + T_FACES) + i / 3 * FACE_SIZE + i % 3 * 2);
        at += v * VERTEX_SIZE;
        CHECK((g16(&d, at + 2) == 500) && ((g16(&d, at + 4) == 0) ? (v == 2) || (v == 3) : (v >= 8)));
        CHECK(has_light(&d, v, (g16(&d, at) == 0) ? 13 : 12, 20, 30, 5));
    }

    drm_free(&from);
    small_room(&from, &earlier);
    add_colours(&from);
    CHECK(!add_rail(&d, &from, low, high, here));       /* it is there already */
    drm_free(&d);
    drm_free(&from);
}

/* --- faces that go --- */

#define WATER   8       /* TFace.attr: a surface of water */

static void test_dropped_faces(void)
{
    static const Piece4 piece[] = { SILL(0, 1000, 0, 0), SILL(2000, 3000, 0, 0), SILL(4000, 5000, 0, 0), SILL(6000, 7000, 0, 0) };
    static const SmallRoom hall = { "hall", 0, piece, COUNT(piece), NULL, 0, 0, 0 };
    static const short low[3] = { 0, 0, -300 }, high[3] = { 5000, 0, 0 }, short_high[3] = { 4999, 0, 0 };
    long leaf, faces, morph;
    int i, at[3];
    Drm d;

    scenario = "the faces in a box leave their leaves";
    small_room(&d, &hall);
    leaf = split_group(&d, ptr(&d, T(&d) + T_TREES), 3) + NODE_SIZE;
    point_at(&d, T(&d) + T_MORPHNORMALS, append(&d, 8 * 2));
    morph = ptr(&d, T(&d) + T_MORPHNORMALS);

    for (i = 0; i < 8; i++)
    {
        p16(&d, morph + i * 2, 70 + i);
        p16(&d, ptr(&d, T(&d) + T_FACES) + i * FACE_SIZE + 6, WATER);
    }

    CHECK(drop_faces(&d, low, short_high) == 4);        /* one corner of the third piece is outside */
    CHECK((g16(&d, leaf + 0xC) == 0) && (g16(&d, leaf + LEAF_SIZE + 0xC) == 4));
    faces = ptr(&d, T(&d) + T_FACES);

    for (i = 0; i < 4; i++)     /* those that stay are the first of their leaf, with their normals */
    {
        int old = g16(&d, morph + (3 + i) * 2) - 70;

        corner(&d, faces + (3 + i) * FACE_SIZE, 0, at);
        CHECK((old >= 4) && (at[0] == (old / 2) * 2000) && (g16(&d, faces + (3 + i) * FACE_SIZE + 10) != -1));
    }

    for (i = 0; i < 8; i++)
    {
        long face = faces + i * FACE_SIZE;
        int stays = (i >= 3) && (i < 7);

        CHECK(g16(&d, face + 6) == (stays ? WATER : 0));        /* a free place is no surface of water */
        CHECK(stays || (g16(&d, face + 10) == -1));             /* it shows nothing */
    }

    CHECK((drop_faces(&d, low, high) == 2) && (drop_faces(&d, low, high) == 0) && !d.bad);

    scenario = "a face that the leaf does not have";
    drop_face(&d, leaf + LEAF_SIZE, 2);
    CHECK(d.bad);
    drm_free(&d);
}

/* --- the check of a level at its load --- */

enum { LEVEL, TERRAIN, FACES, LEAF, NODE, PORTALS, PICTURES, PICTURE, EVENTS, EVENT, SCRIPTS, SCRIPT, FILE_END, PLACES, ZEROS = 256 };

/* A room with each list that level_load reads. Its first group has a node over
 * two leaves. The moving pictures are those of the level or of its terrain. The
 * file ends with zeros, which are an empty thing of each kind. */
static void whole_room(Drm *d, int ofLevel, long place[PLACES])
{
    static const SmallObject object[] = { { "marker", 1, 1, { 1, 2, 3 }, 0 } };
    static const SmallRoom room = { "wide", 1, wide_piece, COUNT(wide_piece), object, 1, 0, 1 };

    small_room(d, &room);
    place[LEVEL] = 0;
    place[TERRAIN] = T(d);
    place[FACES] = ptr(d, T(d) + T_FACES);
    point_at(d, T(d) + T_MORPHCOLOR, append(d, g32(d, T(d) + T_NUMVERTICES) * 2));
    point_at(d, T(d) + T_MORPHNORMALS, append(d, g32(d, T(d) + T_NUMFACES) * 2));
    place[NODE] = split_group(d, ptr(d, T(d) + T_TREES), 2);
    place[LEAF] = place[NODE] + NODE_SIZE;
    place[PORTALS] = ptr(d, T(d) + T_PORTALS);
    place[EVENTS] = ptr(d, L_EVENTS);
    place[EVENT] = ptr(d, place[EVENTS] + 4);
    place[SCRIPTS] = ptr(d, place[EVENT] + E_ACTIONS);
    place[SCRIPT] = ptr(d, place[SCRIPTS]);
    point_at(d, L_PLAN_MARKERS + 4, append(d, 8));
    p32(d, L_PLAN_MARKERS, 1);
    point_at(d, L_SOUNDS + 4, append(d, SFXMKR_SIZE));
    p32(d, L_SOUNDS, 1);
    point_at(d, 0x0C, append(d, 0x3C));
    p32(d, 0x08, 1);
    place[PICTURES] = append(d, 4 + 4);
    p32(d, place[PICTURES], 1);
    point_at(d, ofLevel ? 0x80 : T(d) + T_ANIMATED, place[PICTURES]);
    place[PICTURE] = append(d, ANI_SIZE + 2 * FRAME_SIZE);
    p32(d, place[PICTURE] + ANI_FRAMES, 2);
    point_at(d, place[PICTURES] + 4, place[PICTURE]);
    append(d, ZEROS);
    place[FILE_END] = d->size;
}

/* the room as a file, and its load after `value` is at `field` */
static int loads(Drm *d, long field, long value)
{
    long size, old = g32(d, field);
    unsigned char *file;
    Drm level;
    int ok;

    p32(d, field, value);
    file = drm_save(d, &size);
    ok = level_load(&level, file, size);
    p32(d, field, old);
    drm_free(&level);
    free(file);

    return ok;
}

/* the table of pointers before the level: their count, and their places */
static void test_table(void)
{
    static const struct { const char *name; int word; long value; int ok; } table[] =
    {
        { "the last word is a pointer", 1, -4, 1 }, { "a pointer over the end", 1, 0, 0 }, { "a pointer between two words", 1, -6, 0 },
        { "a place before the start", 1, -100000, 0 }, { "a place that is there two times", 1, -8, 0 }, { "no pointers", 0, 0, 0 }, { "fewer pointers than none", 0, -1, 0 },
        { "more pointers than words", 0, 0x7FFFFFFF, 0 },
    };
    long size, body, i;
    unsigned char *file;
    Drm d;

    small_room(&d, &wide);
    point_at(&d, append(&d, 8), 0);     /* the last pointer. The last word is 0 */
    body = d.size;
    file = drm_save(&d, &size);
    drm_free(&d);

    for (i = 0; i < COUNT(table); i++)
    {
        long *word = (long *)file + table[i].word, old = *word;

        scenario = table[i].name;
        *word = table[i].value + ((table[i].word == 1) ? body : 0);
        CHECK(drm_load(&d, file, size) == table[i].ok);
        drm_free(&d);
        *word = old;
    }

    scenario = "a file that ends in its table";
    CHECK(!drm_load(&d, file, 3) && !drm_load(&d, file, 2044));
    drm_free(&d);
    free(file);
}

/* a word of the room and its value, which is counted from the place `from` (LEVEL: a number) */
typedef struct
{
    const char *name;
    int place, field, from;
    long value;
} Word;

static void test_load(void)
{
    enum { MUCH = 0x7FFFFFFF };
    /* the last value that is right: the thing ends with the file, or with its list */
    static const Word last[] =
    {
        { "a pointer to the end", LEVEL, 0x8C, FILE_END, 0 },
        { "the objects", TERRAIN, 0x0C, FILE_END, -INTRO_SIZE },
        { "the vertices", TERRAIN, T_VERTICES, FILE_END, -12 * VERTEX_SIZE },
        { "their colours", TERRAIN, T_MORPHCOLOR, FILE_END, -12 * 2 },
        { "the spectral normals", TERRAIN, T_MORPHNORMALS, FILE_END, -6 * 2 },
        { "the normals", TERRAIN, T_NORMALS, FILE_END, -3 * 6 },
        { "the groups", TERRAIN, T_TREES, FILE_END, -2 * TREE_SIZE },
        { "the moving things", LEVEL, 0x0C, FILE_END, -0x3C },
        { "the places", LEVEL, L_PLAN_MARKERS + 4, FILE_END, -8 },
        { "the sounds", LEVEL, L_SOUNDS + 4, FILE_END, -SFXMKR_SIZE },
        { "the count of doorways", TERRAIN, T_PORTALS, FILE_END, -4 },
        { "a picture", PICTURES, 4, FILE_END, -ANI_SIZE },
        { "the frames", PICTURE, ANI_FRAMES, LEVEL, 2 + ZEROS / FRAME_SIZE },
        { "the faces of a leaf", LEAF, LEAF_SIZE + 0xC, LEVEL, 4 },
        { "the count of events", LEVEL, L_EVENTS, FILE_END, -4 },
        { "an event", EVENTS, 4, FILE_END, -EVENT_SIZE },
        { "an event's objects", EVENT, E_OBJECTS, FILE_END, -4 },
        { "an event's scripts", EVENT, E_ACTIONS, FILE_END, -4 },
        { "a script", SCRIPTS, 0, FILE_END, -8 },
        { "a script's words", SCRIPT, 4, FILE_END, -8 * 2 },
    };
    static const Word spoiled[] =
    {
        { "a pointer before the start", LEVEL, 0x8C, LEVEL, -4 },
        { "no terrain", LEVEL, 0, LEVEL, 0 },
        { "no vertices", TERRAIN, T_VERTICES, LEVEL, 0 },
        { "too many objects", TERRAIN, 0x08, LEVEL, MUCH },
        { "fewer objects than none", TERRAIN, 0x08, LEVEL, -1 },
        { "too many vertices", TERRAIN, T_NUMVERTICES, LEVEL, MUCH },
        { "too many faces", TERRAIN, T_NUMFACES, LEVEL, MUCH },
        { "too many normals", TERRAIN, T_NUMNORMALS, LEVEL, MUCH },
        { "too many groups", TERRAIN, T_NUMTREES, LEVEL, MUCH },
        { "too many moving things", LEVEL, 0x08, LEVEL, MUCH },
        { "too many places", LEVEL, L_PLAN_MARKERS, LEVEL, MUCH },
        { "too many sounds", LEVEL, L_SOUNDS, LEVEL, MUCH },
        { "too many doorways", PORTALS, 0, LEVEL, MUCH },
        { "the textures end before they start", TERRAIN, T_TEXEND, LEVEL, 4 },
        { "the signals end before they start", LEVEL, 0xD4, LEVEL, 4 },
        { "too many pictures", PICTURES, 0, LEVEL, MUCH },
        { "a node that leads to itself", NODE, 0x14, NODE, 0 },
        { "a node that leads into a leaf", NODE, 0x18, LEAF, 4 },
        { "a node that leads past its group", NODE, 0x18, LEAF, 2 * LEAF_SIZE },
        { "a leaf with fewer faces than none", LEAF, 0xC, LEVEL, 0xFFFF },
        { "a leaf that starts inside a face", LEAF, 8, FACES, 4 },
        { "too many events", EVENTS, 0, LEVEL, MUCH },
        { "an event with too many objects", EVENT, 0, LEVEL, 0x7FFF0000 },
        { "a script with too many words", SCRIPT, 0, LEVEL, 0xFFFF },
    };
    long place[PLACES];
    Drm d;
    int i, k;

    for (k = 0; k < 2; k++)
    {
        whole_room(&d, k, place);
        scenario = "a whole room";
        CHECK(!d.bad && loads(&d, 0x08, 1));

        for (i = 0; i < COUNT(last); i++)
        {
            long field = place[last[i].place] + last[i].field, value = place[last[i].from] + last[i].value;

            scenario = last[i].name;
            CHECK(loads(&d, field, value) && !loads(&d, field, value + 1));
        }

        for (i = 0; i < COUNT(spoiled); i++)
        {
            scenario = spoiled[i].name;
            CHECK(!loads(&d, place[spoiled[i].place] + spoiled[i].field, place[spoiled[i].from] + spoiled[i].value));
        }

        drm_free(&d);
    }
}

/* a February block has fewer columns, and an object's has fewer lines too */
static void test_block(void)
{
    enum { COLUMNS = 480 };
    static const struct { const char *name; int lines, missing, ok; } row[] =
    {
        { "a narrow block becomes a whole one", BLOCK_H, 0, 1 }, { "an object's block becomes a whole one", 195, 0, 1 },
        { "a block that ends too soon", BLOCK_H, 2, 0 }, { "a block with too many lines", BLOCK_H + 1, 0, 0 }, { "a block with no lines", 0, 0, 0 }
    };
    File block;
    int i, x;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        block.size = CRM_HEADER + COLUMNS * row[i].lines * 2 - row[i].missing;
        block.data = (unsigned char *)calloc(1, block.size + 2);
        block.data[28] = COLUMNS & 255;
        block.data[29] = COLUMNS >> 8;
        block.data[32] = row[i].lines & 255;
        block.data[33] = row[i].lines >> 8;

        for (x = 0; x < COLUMNS * row[i].lines; x++)
        {
            block.data[CRM_HEADER + x * 2] = 1 + x % COLUMNS % 100;
            block.data[CRM_HEADER + x * 2 + 1] = 1 + x / COLUMNS % 100;
        }

        CHECK(widen_block(&block) == row[i].ok);

        for (x = 0; row[i].ok && (x < BLOCK_W * BLOCK_H); x++)
        {
            int column = x % BLOCK_W, line = x / BLOCK_W, in = (column < COLUMNS) && (line < row[i].lines);

            CHECK(block.data[CRM_HEADER + x * 2] == (in ? 1 + column % 100 : 0));
            CHECK(block.data[CRM_HEADER + x * 2 + 1] == (in ? 1 + line % 100 : 0));
        }

        CHECK(!row[i].ok || ((block.size == CRM_SIZE) && (header_word(&block, 28) == BLOCK_W) && (header_word(&block, 32) == BLOCK_H)));
        free(block.data);
    }
}

/* Each place and each direction of the room gets a number of its own: (100 + i, 300 + i). */
static void test_turn(void)
{
    static const Piece4 piece[] = { SILL(0, 1000, 0, 0), { { { 0, 0, 0 }, { 0, 100, 0 }, { 0, 100, 100 }, { 0, 0, 100 } }, 7, "cave2,8" } };
    static const SmallObject object[] = { { "campath", 1, 5, { 1, 2, 3 }, 1 } };
    static const SmallRoom plan = { "cave1", 0, piece, COUNT(piece), object, 1, 0, 0 };
    static const short box[6] = { 10, 20, 30, 40, 60, 80 }, turned[6] = { -60, 10, 30, -20, 40, 80 };
    Drm d;
    long at[32], list, groups, thing, ways, way, node, leaf, morph, key, portal, it, tree;
    int n = 0, i, k;

    scenario = "a room turns with all that it has";
    small_room(&d, &plan);
    list = append(&d, 12);
    groups = append(&d, 0x40);
    point_at(&d, 0x04, list);
    p32(&d, list + 4, 1);
    point_at(&d, list + 8, groups);

    thing = append(&d, 0x3C);           /* something that moves: its places, one after the other */
    ways = append(&d, 4);
    way = append(&d, 4 + 2 * 6);
    p32(&d, 0x08, 1);
    point_at(&d, 0x0C, thing);
    p16(&d, thing, 0x8);
    p32(&d, thing + 0x1C, 1);
    point_at(&d, thing + 0x20, ways);
    point_at(&d, ways, way);
    p32(&d, way, 2);

    morph = append(&d, 2 * 14);
    point_at(&d, T(&d) + T_MORPHDIFF, morph);
    p16(&d, morph + 14 + 6, -1);

    tree = ptr(&d, T(&d) + T_TREES);
    node = split_group(&d, tree, 2);
    leaf = node + NODE_SIZE;
    it = ptr(&d, T(&d) + 0x0C);
    key = ptr(&d, ptr(&d, ptr(&d, it + 0x38)));
    portal = ptr(&d, T(&d) + T_PORTALS) + 4;

    for (i = 0; i < 3; i++)
    {
        at[n++] = groups + i * 6;
        at[n++] = portal + 0x2C + i * 8;
        at[n++] = portal + 0x44 + i * 8;
    }

    at[n++] = thing + 0x10;
    at[n++] = way + 4;
    at[n++] = way + 10;
    at[n++] = morph;
    at[n++] = morph + 8;
    at[n++] = tree + 0x0C;
    at[n++] = tree + 0x14;
    at[n++] = node;
    at[n++] = node + 8;
    at[n++] = node + 0x1C;
    at[n++] = leaf;
    at[n++] = leaf + 0x28;
    at[n++] = it + 0x20;
    at[n++] = it + 0x44;
    at[n++] = key + 2;
    at[n++] = key + 0x20 + 2;

    for (i = 0; i < n; i++)
    {
        p16(&d, at[i], 100 + i);
        p16(&d, at[i] + 2, 300 + i);
    }

    for (i = 0; i < 2; i++)             /* the path's two tangents, in 32 bits */
    {
        p32(&d, key + 8 + i * 12, 70000 + i);
        p32(&d, key + 12 + i * 12, 90000 + i);
    }

    for (i = 0; i < 6; i++)
    {
        p16(&d, leaf + 0x10 + i * 2, box[i]);
        p16(&d, leaf + 0x1C + i * 2, box[i]);
        p16(&d, portal + 0x18 + (i / 3) * 8 + (i % 3) * 2, box[i]);
    }

    CHECK((turn_room(&d) == NULL) && !d.bad);

    for (i = 0; i < n; i++)
    {
        CHECK((g16(&d, at[i]) == -(300 + i)) && (g16(&d, at[i] + 2) == 100 + i));
    }

    for (i = 0; i < 2; i++)
    {
        CHECK((g32(&d, key + 8 + i * 12) == -(90000 + i)) && (g32(&d, key + 12 + i * 12) == 70000 + i));
    }

    for (k = 0; k < 6; k++)
    {
        CHECK((g16(&d, leaf + 0x10 + k * 2) == turned[k]) && (g16(&d, leaf + 0x1C + k * 2) == turned[k]));
        CHECK(g16(&d, portal + 0x18 + (k / 3) * 8 + (k % 3) * 2) == turned[k]);
    }

    drm_free(&d);
}

/* Two walls, each in its own terrain group, with a common edge at x 1000. The lists of the two groups touch, as in the game's rooms. */
static void test_second_group(void)
{
    static const Piece4 piece[] = { SILL(0, 1000, 0, 0), SILL(1000, 2000, 0, 0) };
    static const SmallRoom hall = { "hall", 0, piece, COUNT(piece), NULL, 0, 0, 0 };
    static const CornerMove edge[] = { { { 1000, 0, 0 }, { 0, 60, 0 } }, { { 2000, 0, 0 }, { 30, 0, 40 } } }, none = { { 0, 0, 0 }, { 5, 0, 0 } };
    static const short corner[][3] = { { 2000, 0, -300 }, { 3000, 0, -300 }, { 3000, 0, 0 }, { 2000, 0, 0 } };
    static const Quad quad = { { 0, 1, 2, 3 }, -BLOCK_W, 0, 0, 0, 0 };     /* the entry of small_room.h names page 0 */
    long first, second, leaf, v;
    int spectral, i;
    Drm d;

    for (spectral = 0; spectral < 2; spectral++)
    {
        scenario = spectral ? "corners of one group move in the spectral realm" : "corners of one group move";
        small_room(&d, &hall);
        first = ptr(&d, T(&d) + T_TREES);
        second = first + TREE_SIZE;
        split_group(&d, first, 2);
        split_group(&d, second, 2);

        for (i = 0; i < 2; i++)     /* one wall for each group */
        {
            leaf = ptr(&d, first + i * TREE_SIZE + 4);
            p16(&d, leaf + (1 - i) * LEAF_SIZE + LEAF_COUNT, 0);
        }

        p16(&d, second + TREE_ID, 7);
        CHECK(!move_corners(&d, 7, edge, 2, 1));        /* the room has no list */
        d.bad = 0;
        add_moves(&d, NULL, 0);
        CHECK(move_corners(&d, 7, edge, 2, spectral) && !d.bad);

        for (v = 0; v < 8; v++)
        {
            const long at = ptr(&d, T(&d) + T_VERTICES) + v * VERTEX_SIZE;
            const int moved = !spectral && (v >= 4) && (piece[1].at[v - 4][2] == 0);

            /* the first wall has a corner at the same place, which stays */
            CHECK(g16(&d, at) == piece[v / 4].at[v % 4][0] + ((moved && (piece[1].at[v - 4][0] == 2000)) ? 30 : 0));
            CHECK(g16(&d, at + 2) == ((moved && (piece[1].at[v - 4][0] == 1000)) ? 60 : 0));
            CHECK(g16(&d, at + 4) == piece[v / 4].at[v % 4][2] + ((moved && (piece[1].at[v - 4][0] == 2000)) ? 40 : 0));
        }

        for (v = ptr(&d, T(&d) + T_MORPHDIFF), i = 0; g16(&d, v + 6) >= 0; v += MORPH_SIZE, i++)
        {
            CHECK((g16(&d, v + 6) >= 4) && (g16(&d, v) == ((g16(&d, v + 8) == 2000) ? 30 : 0)) && (g16(&d, v + 2) == ((g16(&d, v + 8) == 2000) ? 0 : 60)));
        }

        CHECK(i == spectral * 2);
        /* only the bounds of its own group get wider, by the longest move */
        leaf = ptr(&d, ptr(&d, T(&d) + T_TREES) + 4);
        CHECK((g16(&d, leaf + 0x2E) == 0) && (g16(&d, ptr(&d, ptr(&d, T(&d) + T_TREES) + TREE_SIZE + 4) + 0x2E) == 60));
        CHECK(!move_corners(&d, 7, &none, 1, spectral) && !d.bad);              /* the first wall's corner */
        drm_free(&d);
    }

    scenario = "the second group gets new faces";
    small_room(&d, &hall);
    split_group(&d, ptr(&d, T(&d) + T_TREES), 2);
    split_group(&d, ptr(&d, T(&d) + T_TREES) + TREE_SIZE, 2);
    add_moves(&d, NULL, 0);
    point_at(&d, T(&d) + T_MORPHCOLOR, append(&d, 8 * 2));
    CHECK(add_group_quads(&d, 1, corner, COUNT(corner), &quad, 1) && !d.bad);
    first = ptr(&d, T(&d) + T_TREES);
    second = first + TREE_SIZE;
    CHECK((ptr(&d, first + 8) == ptr(&d, first + 4) + 2 * LEAF_SIZE) && (ptr(&d, first + 8) == ptr(&d, second)));     /* the first group ends where it did */
    CHECK(ptr(&d, second + 8) == ptr(&d, second + 4) + 3 * LEAF_SIZE);
    leaf = ptr(&d, second + 8) - LEAF_SIZE;
    CHECK((g16(&d, leaf + LEAF_COUNT) == 2) && (ptr(&d, leaf + LEAF_FACES) == ptr(&d, T(&d) + T_FACES) + 4 * FACE_SIZE));
    drm_free(&d);
}

int main(void)
{
    test_unit_ids();
    test_doorways();
    test_moved_bounds();
    test_object_list();
    test_part();
    test_group();
    test_faces_to_group();
    test_take_some();
    test_wall();
    test_raised_walls();
    test_uneven_walls();
    test_base();
    test_own_room();
    test_light();
    test_joined_light();
    test_grown_light();
    test_way();
    test_rule();
    test_bends();
    test_second_group();
    test_rail();
    test_dropped_faces();
    test_turn();
    test_routes();
    test_block();
    test_table();
    test_load();
    puts("PASS link");

    return 0;
}
