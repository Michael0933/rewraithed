/* uncut_tiles.c: tiles whose two faces do not show the two halves of one picture get
 * their picture again. The rooms are small ones of the test's own. Each piece is one tile. */
#include "../common/small_room.h"

#define L       640             /* a tile's edge */
#define WALL(x, z)              { { { x, 0, z }, { (x) + L, 0, z }, { (x) + L, 0, (z) + L }, { x, 0, (z) + L } } }
#define GROUND(x, y)            { { { x, y, 0 }, { (x) + L, y, 0 }, { (x) + L, (y) + L, 0 }, { x, (y) + L, 0 } } }

/* What a face shows at its three corners: 0 to 3 for the picture's lower left, lower right, upper right and upper left.
 * A piece's faces have its corners 0, 1, 2 and 0, 2, 3, so "012" and "023" are the picture with its top up. */
static const unsigned char texel[4][2] = { { 0, 63 }, { 63, 63 }, { 63, 0 }, { 0, 0 } };

static long entry_of(Drm *d, int face)
{
    return ptr(d, T(d) + T_TEXSTART) + (g16(d, ptr(d, T(d) + T_FACES) + face * FACE_SIZE + F_ENTRY) & 0xFFFF);
}

/* Each piece gets two entries, one for each face, with `shown`: "012023" for the first piece, and so on */
static void show(Drm *d, const char *shown)
{
    int pieces = (int)strlen(shown) / 6, i, k;

    insert(d, ptr(d, T(d) + T_TEXEND), pieces * ENTRY_SIZE);

    for (i = 0; i < pieces * 2; i++)
    {
        p16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + F_ENTRY, i * ENTRY_SIZE);

        for (k = 0; k < 3; k++)
        {
            memcpy(d->body + entry_of(d, i) + k * 4, texel[shown[i * 3 + k] - '0'], 2);
        }
    }
}

static int shows(Drm *d, int piece, const char *shown)
{
    int i, same = 1;

    for (i = 0; i < 6; i++)
    {
        same = same && (memcmp(d->body + entry_of(d, piece * 2 + i / 3) + i % 3 * 4, texel[shown[i] - '0'], 2) == 0);
    }

    return same;
}

static void make(Drm *d, const Piece4 *piece, int pieces, const char *shown)
{
    const SmallRoom room = { "tiles1", 0, piece, pieces, NULL, 0, 0, 0 };

    small_room(d, &room);
    p32(d, T(d) + T_NUMTREES, 1);       /* small_room.h gives the same faces to its two groups */

    if (shown != NULL)
    {
        show(d, shown);
    }
}

#define RIGHT   "012023"
#define SIDE    "123130"        /* the picture's top is to the left */

static const Piece4 wall[] = { WALL(0, 0), WALL(L, 0), WALL(2 * L, 0), WALL(3 * L, 0) };

/* A wall: the picture is as on most right tiles. Each row has what the four tiles show, and what the last one shows after it. */
static void test_walls(void)
{
    static const struct { const char *name, *shown, *after; } row[] =
    {
        { "the corners of one half are shifted", RIGHT RIGHT RIGHT "012230", RIGHT },
        { "both halves are sheared", RIGHT RIGHT RIGHT "120302", RIGHT },
        { "the picture lies on its side in most tiles", SIDE SIDE RIGHT "123023", SIDE },
        { "the picture is mirrored, and only here", RIGHT RIGHT RIGHT "103321", RIGHT },
        { "no other tile, and a mirrored half is right", "103" "230", "103132" },
        { "no other tile, and the first half is right", "012012", RIGHT },
        { "no other tile, and the second half is right", "120" "023", RIGHT },
        { "no other tile, and no half is right", "120" "230", RIGHT }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        const int tiles = (int)strlen(row[i].shown) / 6;
        Drm d;

        make(&d, wall, tiles, row[i].shown);

        if ((straighten_tiles(&d, NULL) != 1) || d.bad || !shows(&d, tiles - 1, row[i].after) || ((tiles > 1) && !shows(&d, 0, (i == 2) ? SIDE : RIGHT)))
        {
            fprintf(stderr, "a wall where %s\n", row[i].name);
            CHECK(!"a wall");
        }

        drm_free(&d);
    }
}

/* The two faces of small_room.h's tiles have one entry. It stays for the other faces that show it. */
static void test_shared_entry(void)
{
    Drm d;

    make(&d, wall, 1, NULL);
    CHECK(entry_of(&d, 0) == entry_of(&d, 1));
    CHECK((straighten_tiles(&d, NULL) == 1) && !d.bad && shows(&d, 0, RIGHT));
    CHECK((entry_of(&d, 0) != entry_of(&d, 1)) && (ptr(&d, T(&d) + T_TEXEND) - ptr(&d, T(&d) + T_TEXSTART) == 3 * ENTRY_SIZE));
    CHECK((memcmp(d.body + ptr(&d, T(&d) + T_TEXSTART), texel[0], 2) == 0) && (memcmp(d.body + ptr(&d, T(&d) + T_TEXSTART) + 8, texel[2], 2) == 0));
    drm_free(&d);
}

/* A floor has no top. The half that goes on from the tiles beside it decides, or an earlier build of the room. */
static void test_floors(void)
{
    static const Piece4 floor[] = { GROUND(0, 0), GROUND(L, 0), GROUND(0, L), GROUND(L, L) };
    Drm d, like;

    make(&d, floor, 4, RIGHT "123" "023" RIGHT RIGHT);
    CHECK((straighten_tiles(&d, NULL) == 1) && !d.bad && shows(&d, 1, RIGHT) && shows(&d, 0, RIGHT));
    drm_free(&d);

    make(&d, floor, 4, SIDE "012" "130" SIDE SIDE);
    CHECK((straighten_tiles(&d, NULL) == 1) && !d.bad && shows(&d, 1, SIDE));
    drm_free(&d);

    make(&d, floor, 4, RIGHT "123" "023" RIGHT RIGHT);
    make(&like, floor, 4, RIGHT SIDE RIGHT RIGHT);
    CHECK((straighten_tiles(&d, &like) == 1) && !d.bad && shows(&d, 1, SIDE));
    drm_free(&d);

    /* two turned tiles beside each other: they say nothing about each other */
    make(&d, floor, 4, RIGHT "123" "023" RIGHT "123" "023");
    CHECK((straighten_tiles(&d, NULL) == 2) && !d.bad && shows(&d, 1, RIGHT) && shows(&d, 3, RIGHT));
    drm_free(&d);

    /* the earlier room's tile is turned too, or is not at that place */
    make(&d, floor, 4, RIGHT "123" "023" RIGHT RIGHT);
    show(&like, RIGHT "123" "012" RIGHT RIGHT);
    CHECK((straighten_tiles(&d, &like) == 1) && !d.bad && shows(&d, 1, RIGHT));
    drm_free(&d);
    drm_free(&like);
}

/* On a slanted wall, the edge between two right tiles is the diagonal of a tile that is none. */
static void test_slanted_neighbours(void)
{
    static const Piece4 slanted[] =
    {
        { { { -500, 0, L / 2 }, { 0, 0, 0 }, { 0, 0, L }, { -500, 0, L + L / 2 } } }, { { { 0, 0, 0 }, { 500, 0, -L / 2 }, { 500, 0, L / 2 }, { 0, 0, L } } }
    };
    Drm d;

    make(&d, slanted, 2, RIGHT RIGHT);
    CHECK((straighten_tiles(&d, NULL) == 0) && !d.bad && shows(&d, 0, RIGHT) && shows(&d, 1, RIGHT));
    drm_free(&d);
}

/* A side that is as long as the diagonal is no tile's, also where the processor rounds one of the two (-O2 with x87). */
static void test_equal_sides(void)
{
    int a, b;

    for (a = 201; a < 260; a += 3)
    {
        for (b = 101; b < 160; b += 7)
        {
            const Piece4 even[] = { { { { 0, 0, 0 }, { a, 0, -b }, { a, 0, b }, { 0, 0, 2 * b } } } };
            Drm d;

            make(&d, even, 1, "012230");
            CHECK((straighten_tiles(&d, NULL) == 0) && !d.bad);
            drm_free(&d);
        }
    }
}

/* Nothing to do: the file is the same. So it is for a group that is not drawn, and for two faces with two pictures. */
static void test_nothing(void)
{
    int i;

    for (i = 0; i < 3; i++)
    {
        unsigned char *before, *after;
        long size, now, tree;
        Drm d;

        make(&d, wall, 2, (i == 0) ? RIGHT RIGHT : RIGHT "012230");
        tree = ptr(&d, T(&d) + T_TREES);

        if (i == 1)
        {
            p16(&d, tree + TREE_FLAGS, 1);
        }
        else if (i == 2)
        {
            p16(&d, entry_of(&d, 3) + offsetof(TextureFT3, clut), 5);
        }

        before = drm_save(&d, &size);
        CHECK((straighten_tiles(&d, NULL) == 0) && !d.bad);
        after = drm_save(&d, &now);
        CHECK((before != NULL) && (after != NULL) && (size == now) && (memcmp(before, after, (size_t)size) == 0));
        free(before);
        free(after);
        drm_free(&d);
    }
}

/* A face has 16 bits for the place of its entry. */
static void test_full_list(void)
{
    Drm d;

    make(&d, wall, 1, NULL);
    insert(&d, ptr(&d, T(&d) + T_TEXEND), (0x10000 / ENTRY_SIZE) * ENTRY_SIZE);
    CHECK((straighten_tiles(&d, NULL) == 0) && d.bad);
    drm_free(&d);
}

int main(void)
{
    test_walls();
    test_shared_entry();
    test_floors();
    test_slanted_neighbours();
    test_equal_sides();
    test_nothing();
    test_full_list();

    return 0;
}
