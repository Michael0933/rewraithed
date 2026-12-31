/* uncut_lair_light.c: light in the Smokestack's spectral realm. The rooms are small ones
 * of the test's own. A room has four pieces of wall in a row, 1,000 apart, and February's
 * lacks the last one. A room whose pictures move has one more piece for each of them. The file is
 * included, for its tables. */
#include "../../../src/uncut/uncut_lair_light.c"
#include "../../common/check.h"
#include "../common/fog.h"
#include "../common/small_room.h"
#include "../common/image_moves.h"

enum { STONE_ROOMS = MRLOCK10, LEVELS = MRLOCK12 + 1 };      /* the rooms that this test looks into: then February's, then mrlock10 and mrlock12 */

#define WALL(x)         { { { x, 0, 0 }, { (x) + 100, 0, 0 }, { (x) + 100, 0, 100 }, { x, 0, 100 } }, 0, NULL }
#define UNLIT           (4 | (4 << 5) | (4 << 10))
#define LIT(g, b)       (((g) << 5) | ((b) << 10))

#define LOW_ORDER       (-40)   /* TFace.sortPush: a face that sorts nearer than it is */

enum { WALLS = 4, TILES = 3 };      /* lair4 has three more: tiles of its climbing wall. The last one has a picture */

static Piece4 piece[WALLS + COUNT(moves) + TILES] = { WALL(0), WALL(1000), WALL(2000), WALL(3000) };
static long shown[LAIRDR][COUNT(moves)];        /* the piece of the room that shows the picture of each row */

static Drm level[FILES];
static LinkRoom room[FILES];
static Bank sounds[FILES];

/* uncut_tiles.c has a test of its own. Here each room says how many tiles were repaired. */
static int tiles[LEVELS];

int straighten_tiles(Drm *d, Drm *like)
{
    const int repaired = tiles[d - level];

    CHECK((like == NULL) && !d->bad);
    tiles[d - level] = 0;

    return repaired;
}

/* uncut_lair_lava.c, uncut_lair_doors.c and uncut_lair_scenes.c have tests of their own too */
static int lair4_door = 1, lair4_sounds = 1, great_door = 1, turel_line = 1;

static int creatures;

void lava_creatures(Drm *d)
{
    CHECK(d == &level[LAIR1]);
    creatures++;
}

int lair4_doors(Drm *d)
{
    CHECK(d == &level[1]);

    return lair4_door;
}

int lair4_sound(Drm *d, Bank *to, const Bank *disc)
{
    CHECK((d == &level[1]) && (to == &sounds[1]) && (disc == &sounds[SKINNR9]));

    return lair4_sounds;
}

int mrlock12_sound(Drm *d, Drm *ndoor, Bank *to, const Bank *disc)
{
    CHECK((d == &level[STONE_ROOMS + 1]) && (ndoor == &level[NDOOR]) && (to == &sounds[STONE_ROOMS + 1]) && (disc == &sounds[ORACLE5]));

    return great_door;
}

int story_line(Drm *d, StoryBoss boss)
{
    CHECK((d == &level[LAIR11]) && (boss == AFTER_TUREL));

    return turel_line;
}

/* a script that changes terrain groups, as lair_state looks for it */
static void add_script(Drm *d, int number, int groups)
{
    static const short hit[] = { IF, OBJ(0), ATTR(ATTR_FORCED), NUM(1), AND, ENDIF }, key[] = { IF, GAME, ATTR(ATTR_KEYPAD), NUM(144), AND, ENDIF };
    short hide[2 + 5 * 8 + 1] = { DO };
    long ev = add_event(d, number);
    int n = 2, i;

    for (i = 0; i < groups; i++, n += 8)
    {
        const short one[] = { OBJ(event_object(d, ev, EVENT_ID_TGROUP, i + 1, g32(d, L_UNIT_ID), 0)), ATTR(ATTR_HIDE), NUM(1), SET };

        memcpy(hide + n, one, sizeof(one));
    }

    hide[n] = DONE;
    add_action(d, ev, hit, COUNT(hit), hide, n + 1, NULL);
    add_action(d, ev, key, COUNT(key), hide, n + 1, NULL);
}

/* the spectral light of the piece's four corners */
static void set_piece(Drm *d, int number, int light)
{
    int k;

    for (k = 0; k < 4; k++)
    {
        p16(d, ptr(d, T(d) + T_MORPHCOLOR) + (number * 4 + k) * 2, light);
        d->body[ptr(d, T(d) + T_VERTICES) + (number * 4 + k) * VERTEX_SIZE + 8] = (unsigned char)(70 + number);
    }
}

static int piece_has(Drm *d, int number, int light)
{
    int k, ok = 1;

    for (k = 0; k < 4; k++)
    {
        ok = ok && ((g16(d, ptr(d, T(d) + T_MORPHCOLOR) + (number * 4 + k) * 2) & 0x7FFF) == light) &&
            (d->body[ptr(d, T(d) + T_VERTICES) + (number * 4 + k) * VERTEX_SIZE + 8] == 70 + number);       /* the material realm's stays */
    }

    return ok;
}

/* The tiles are the last pieces. All corners of the first ones have one texel */
static int plain_tiles = 2;

static const Piece4 *with_tiles(int pieces)
{
    static const Piece4 tile[TILES] =
    {
        { { { -4585, 12192, 6394 }, { -4309, 11664, 6394 }, { -4309, 11664, 7034 }, { -4585, 12192, 7034 } }, 0, NULL },
        { { { -4585, 12192, 8314 }, { -4309, 11664, 8314 }, { -4309, 11664, 8954 }, { -4585, 12192, 8954 } }, 0, NULL },
        { { { -4585, 12192, 7034 }, { -4309, 11664, 7034 }, { -4309, 11664, 7674 }, { -4585, 12192, 7674 } }, 0, NULL }
    };
    static Piece4 all[COUNT(piece)];

    memcpy(all, piece, pieces * sizeof(*all));
    memcpy(all + pieces, tile, sizeof(tile));

    return all;
}

static long entry_of_face(Drm *d, long i)
{
    return ptr(d, T(d) + T_TEXSTART) + (g16(d, ptr(d, T(d) + T_FACES) + i * FACE_SIZE + F_ENTRY) & 0xFFFF);
}

static void make_plain(Drm *d)
{
    const long first = g32(d, T(d) + T_NUMFACES) - TILES * 2;
    int i;

    for (i = 0; i < TILES * 2; i++)
    {
        const long entry = entry_of_face(d, first + i);

        p16(d, entry + TEX_FLAGS, CLIMB);

        if (i < plain_tiles * 2)
        {
            p16(d, entry + 4, g16(d, entry));
            p16(d, entry + 8, g16(d, entry));
        }
    }
}

/* the place of the row's colour in its table, which other rows can have too */
static int slot_of(int row)
{
    int i, slot = 0;

    for (i = 0; i < row; i++)
    {
        slot += (moves[i].of & moves[row].of) && (moves[i].clutX == moves[row].clutX) && (moves[i].clutY == moves[row].clutY);
    }

    CHECK(slot < 16);

    return slot;
}

/* Each picture that room `r` moves has one colour, the number of its row, and is on a piece */
static void paint(int r, int walls)
{
    unsigned short *block = (unsigned short *)(room[r].image + CRM_HEADER);
    int i, k, next = walls;

    for (i = 0; i < COUNT(moves); i++)
    {
        const ImageMove *m = &moves[i];
        const Picture p = { m->x, m->y, m->w, m->h, 0, m->clutX, m->clutY, 0 };

        if (!(m->of & (1 << r)))
        {
            continue;
        }

        put_picture(level[r].body + ptr(&level[r], T(&level[r]) + T_TEXSTART) + next * ENTRY_SIZE, &p, m->h);

        for (k = 0; k < (m->w + 3) / 4 * m->h; k++)
        {
            block[(m->y + k / ((m->w + 3) / 4)) * BLOCK_W + m->x + k % ((m->w + 3) / 4)] = (unsigned short)(slot_of(i) * 0x1111);
        }

        block[m->clutY * BLOCK_W + m->clutX + slot_of(i)] = (unsigned short)(i + 1);
        shown[r][i] = next++;
    }
}

static int rows_of(int r)
{
    int i, rows = 0;

    for (i = 0; i < COUNT(moves); i++)
    {
        rows += (moves[i].of >> r) & 1;
    }

    return rows;
}

/* The first piece has light in both rooms, twice as much here. The second one has none here. */
static void make_rooms(void)
{
    static const int turned[LEVELS] = { 0, 37, 63, 0, 0, 0, 6, 76 };
    int i;

    memcpy(tiles, turned, sizeof(tiles));

    for (i = 0; i < LEVELS; i++)
    {
        const int walls = (i < ROOMS) ? WALLS : WALLS - 1;
        const int pieces = walls + rows_of(i);
        const SmallRoom plan = { "lair", 0, (i == LAIR4) ? with_tiles(pieces) : piece, pieces + ((i == LAIR4) ? TILES : 0), NULL, 0, 0, 0 };

        drm_free(&level[i]);
        small_room(&level[i], &plan);
        point_at(&level[i], T(&level[i]) + T_MORPHCOLOR, append(&level[i], plan.pieces * 4 * 2));
        set_piece(&level[i], 0, (i < ROOMS) ? LIT(20, 10) : LIT(10, 5));
        set_piece(&level[i], 1, (i < ROOMS) ? UNLIT : (i == ROOMS + 2) ? 0 : LIT(6, 9));        /* the shafts of the third room are black */
        set_piece(&level[i], 2, UNLIT);
        memset(level[i].body + offsetof(Level, backColorR), 9, 3);

        if (i < ROOMS)
        {
            set_piece(&level[i], 3, UNLIT);
        }
    }

    for (i = LEVELS; i < FILES; i++)
    {
        const SmallRoom plan = { "lair", 0, piece, (rows_of(i) > 0) ? rows_of(i) : 1, NULL, 0, 0, 0 };

        if ((i < MRLOCK11) || (i > ORACLE5))
        {
            drm_free(&level[i]);
            small_room(&level[i], &plan);
            memset(level[i].body + offsetof(Level, backColorR), 9, 3);
        }
    }

    for (i = 0; i < LAIRDR; i++)
    {
        free(room[i].image);
        room[i].image = (lair_light_route.file[i].parts & (NEW_BLOCK | EARLIER_BLOCK)) ? (unsigned char *)calloc(1, CRM_SIZE) : NULL;
        room[i].level = (lair_light_route.file[i].parts & NEW_LEVEL) ? &level[i] : NULL;
        room[i].some = 1;

        if ((room[i].level != NULL) && (rows_of(i) > 0))
        {
            paint(i, (i == LAIR4) ? WALLS : (i == MRLOCK12) ? WALLS - 1 : 0);
        }
    }

    for (i = 0; i <= LAIR4; i++)        /* the lava hall's faces, and one of the next room */
    {
        Drm *d = &level[i];
        int k;

        for (k = 0; k < ((i == LAIR1) ? g32(d, T(d) + T_NUMFACES) : 1); k++)
        {
            d->body[ptr(d, T(d) + T_FACES) + k * FACE_SIZE + FIELD(TFace, sortPush)] = (unsigned char)((k % 3 == 1) ? 0 : LOW_ORDER);
        }
    }

    make_plain(&level[LAIR4]);
    add_script(&level[1], 1, 1);        /* lair4's door */
    add_script(&level[2], 3, 5);        /* lair10's wall */

    for (i = LAIRDR; i <= SKGATE; i++)
    {
        drm_free(&level[i]);
        sound_object(&level[i], 5 + i, 6 + i);
    }
}

/* what is not as expected, or "" */
static const char *room_report(void)
{
    const char *why = lair_light_route.change(level, room, sounds);

    return (why != NULL) ? why : "";
}

int main(void)
{
    int i, k;

    for (i = WALLS; i < COUNT(piece); i++)
    {
        const short y = (short)(i * 150);

        piece[i] = (Piece4){ { { 20000, y, 0 }, { 20100, y, 0 }, { 20100, y, 100 }, { 20000, y, 100 } }, 0, NULL };
    }

    make_rooms();
    scenario = "mrlock11's block gets the copies of the water that it shows";
    ((unsigned short *)(room[MRLOCK11].image + CRM_HEADER))[5 * BLOCK_W] = 77;
    CHECK(lair_light_route.change(level, room, sounds) == NULL);
    CHECK(creatures == 1);
    CHECK(((unsigned short *)(room[MRLOCK11].image + CRM_HEADER))[(189 + 5) * BLOCK_W + 256] == 77);
    scenario = "the grey faces have light";
    CHECK(g16(&level[LAIRDR], ptr(&level[LAIRDR], offsetof(Object, soundData)) + 18) == 5 + SKGATE);

    for (i = 0; i < LEVELS; i++)
    {
        CHECK(tiles[i] == 0);           /* each room with turned tiles went through the repair */
    }

    for (i = 0; i < 2; i++)
    {
        CHECK(piece_has(&level[i], 0, LIT(20, 10)) && piece_has(&level[i], 1, LIT(12, 18)));
        CHECK(piece_has(&level[i], 2, LIT(12, 18)) && piece_has(&level[i], 3, LIT(12, 18)));    /* that of the nearest one */
    }

    scenario = "the lava hall's walls and lava are drawn where they are, and the next room keeps its order";

    for (i = 0; i < g32(&level[LAIR1], T(&level[LAIR1]) + T_NUMFACES); i++)
    {
        CHECK(level[LAIR1].body[ptr(&level[LAIR1], T(&level[LAIR1]) + T_FACES) + i * FACE_SIZE + FIELD(TFace, sortPush)] == 0);
    }

    CHECK((signed char)level[LAIR4].body[ptr(&level[LAIR4], T(&level[LAIR4]) + T_FACES) + FIELD(TFace, sortPush)] == LOW_ORDER);

    scenario = "each picture is in the block of each room that shows it";

    for (i = 0; i < COUNT(moves); i++)
    {
        for (k = 0; k < LAIRDR; k++)
        {
            Picture p = { moves[i].toX, moves[i].toY, moves[i].w, moves[i].h, 0, moves[i].toClutX, moves[i].toClutY, 0 };
            unsigned char entry[ENTRY_SIZE] = { 0 };

            put_picture(entry, &p, p.h);
            CHECK(!(moves[i].rooms & (1 << k)) || (colour_at(entry, (const unsigned short *)(room[k].image + CRM_HEADER), 1, p.h - 1) == i + 1));

            if (moves[i].of & (1 << k))
            {
                const unsigned char *own = level[k].body + ptr(&level[k], T(&level[k]) + T_TEXSTART) + shown[k][i] * ENTRY_SIZE;

                CHECK(colour_at(own, (const unsigned short *)(room[k].image + CRM_HEADER), 1, p.h - 1) == i + 1);
            }
        }
    }

    scenario = "the plain tiles of the climbing wall show the tile beside them, mirrored";

    for (i = 0; (moves[i].x != 384) || (moves[i].y != 189); i++)
    {
    }

    for (k = 0; k < TILES * 2; k++)
    {
        /* a corner is 0 or 62 texels from the picture's place. Each half has the bottom left and the top right one */
        static const int left[2][3] = { { 62, 0, 0 }, { 62, 0, 62 } }, down[2][3] = { { 62, 62, 0 }, { 62, 0, 0 } };
        const unsigned char *own = level[LAIR4].body + entry_of_face(&level[LAIR4], g32(&level[LAIR4], T(&level[LAIR4]) + T_NUMFACES) - TILES * 2 + k);
        const int x = (moves[i].toX & 63) * 4, y = moves[i].toY;
        int c, same = 1;

        for (c = 0; c < 3; c++)
        {
            same = same && (own[c * 4] == x + left[k & 1][c]) && (own[c * 4 + 1] == y + down[k & 1][c]);
        }

        CHECK(same == (k < 4));
        CHECK(((own[TEX_CLUT] | (own[TEX_CLUT + 1] << 8)) == (((moves[i].toClutX + BLOCK_W) >> 4) | (moves[i].toClutY << 6))) == (k < 4));
        CHECK((own[TEX_FLAGS] | (own[TEX_FLAGS + 1] << 8)) == CLIMB);
    }

    scenario = "a picture without a place has the colours of the one that stands there";

    for (i = 0; i < COUNT(stand); i++)
    {
        for (k = 0; k < LAIRDR; k++)
        {
            const unsigned short *block = (const unsigned short *)(room[k].image + CRM_HEADER);

            CHECK(!(stand[i].rooms & (1 << k)) || (memcmp(&block[stand[i].clutY * BLOCK_W + stand[i].clutX], &block[stand[i].fromY * BLOCK_W + stand[i].fromX], 32) == 0));
        }
    }

    scenario = "no two pictures are at one place";

    for (k = 0; k < LAIRDR; k++)
    {
        CHECK(first_clash(moves, COUNT(moves), NULL, 0, k) == -1);
    }

    scenario = "the colour behind each room is that of its file, and all but five rooms get a longer fog";

    for (i = 0; i < FILES; i++)
    {
        const int keeps = (i == LAIR4) || (i == LAIR10) || (i == MRLOCK9) || (i == MRLOCK10) || (i == MRLOCK12);

        if ((lair_light_route.file[i].parts & NEW_LEVEL) && (i != LAIRDR))
        {
            CHECK((level[i].body[offsetof(Level, backColorR)] == 9) && (level[i].body[offsetof(Level, backColorG)] == 9) && (level[i].body[offsetof(Level, backColorB)] == 9));
            check_fog((Level *)level[i].body, keeps ? 0 : 7000, keeps ? 0 : 10000);
        }
    }

    scenario = "the shafts of daylight are dark, and nothing else changes";
    CHECK(piece_has(&level[2], 0, LIT(20, 10)) && piece_has(&level[2], 1, 0) && piece_has(&level[2], 2, UNLIT) && piece_has(&level[2], 3, UNLIT));

    for (i = 0; i < ROOMS * 2; i++)
    {
        scenario = "a room without spectral light";
        make_rooms();
        cut_pointer(&level[i], T(&level[i]) + T_MORPHCOLOR);
        CHECK(lair_light_route.change(level, room, sounds) != NULL);
    }

    for (i = 0; i < LEVELS; i++)
    {
        scenario = "a room with another count of turned tiles";
        make_rooms();
        tiles[i]--;
        CHECK((strcmp(room_report(), "the tiles of lair4, lair10, mrlock10 or mrlock12 are not as expected") == 0) == ((i == 1) || (i == 2) || (i >= STONE_ROOMS)));
    }

    for (plain_tiles = 0; plain_tiles <= TILES; plain_tiles++)
    {
        scenario = "another count of plain tiles";
        make_rooms();
        CHECK((strcmp(room_report(), "the climbing wall of lair4 is not as expected") == 0) == (plain_tiles != 2));
    }

    plain_tiles = 2;

    scenario = "February has no light either";
    make_rooms();
    set_piece(&level[ROOMS], 1, UNLIT);
    CHECK(lair_light_route.change(level, room, sounds) != NULL);

    scenario = "lair4 without its door";
    make_rooms();
    p16(&level[1], find_event(&level[1], 1), 2);
    CHECK(strcmp(lair_light_route.change(level, room, sounds), "the door of lair4 or the wall of lair10 is not as expected") == 0);

    scenario = "lair4's door is another one";
    make_rooms();
    lair4_door = 0;
    CHECK(strcmp(lair_light_route.change(level, room, sounds), "the door of lair4 or the wall of lair10 is not as expected") == 0);

    lair4_door = 1;

    scenario = "lair11 has no place for the scene";
    make_rooms();
    turel_line = 0;
    CHECK(strcmp(lair_light_route.change(level, room, sounds), "lair11 has no place for the scene after Turel") == 0);

    turel_line = 1;

    scenario = "a picture that is not at its place";
    make_rooms();

    for (i = 0; moves[i].of != L12; i++)        /* no other room has it */
    {
    }

    p16(&level[LAIR12], ptr(&level[LAIR12], T(&level[LAIR12]) + T_TEXSTART) + shown[LAIR12][i] * ENTRY_SIZE + TEX_CLUT, 0);
    CHECK(strcmp(room_report(), "the textures round lair4 and lair11 are not as expected") == 0);

    scenario = "mrlock11 has a picture where the copies go";
    make_rooms();
    ((unsigned short *)(room[MRLOCK11].image + CRM_HEADER))[189 * BLOCK_W + 256] = 1;
    CHECK(strcmp(room_report(), "the block of mrlock11 has no place for the water") == 0);

    for (i = 0; i < 3; i++)
    {
        scenario = "a door has another script, or a donor has other sounds";
        make_rooms();
        lair4_sounds = (i != 0);
        great_door = (i != 1);
        p32(&level[SKGATE], ptr(&level[SKGATE], offsetof(Object, soundData)), (i == 2) ? 0 : 0x02EFBE);
        CHECK(strcmp(room_report(), "the doors of lair4 and mrlock12 have other scripts, or the disc has other sounds") == 0);
    }

    for (i = 0; i < FILES; i++)
    {
        drm_free(&level[i]);
        free(room[i].image);
    }

    puts("PASS lair light");

    return 0;
}
