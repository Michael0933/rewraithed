/*
 * -uncut: the great reed in the ring round the Cathedral's fans, as in April's cathy65. The retail game has
 * no reed there, and a wall in place of the passage from the fans.
 *
 *  - Raziel glides up into the passage in the draft of the fans, or jumps to its edge. A block at its end falls into a
 *    pit, and the way into the ring is open.
 *  - The Constrict ability turns the reed in quarters. The end needs three things: the reed stands across the passage,
 *    the block is in the pit, and both fans have their full speed.
 *  - Then a column that shakes is in the place of the reed, and its two doors open. This is April's scene, from the
 *    player's disc. It waits for a key of the developers there.
 *  - April has the passage in both rooms. Here it is all in cathy65, up to the wall of the fans' room. So the
 *    block, the pit and the script are in one room.
 *  - The column has two states, each a terrain group after the retail game's one. A save's record of a room cannot grow
 *    (SAVE_CreatedSavedLevel). But no retail script changes that group, so no older save has a record of the room.
 *
 * The column has a health upgrade: that of huba18, which no way leads to with -uncut. It is on the disc, and Raziel
 * climbs into the column for it. It shows and he can take it only while the column is open. Its scene does not come along:
 * it tells about the first upgrade of the game, and he has the ability of Dumah here.
 *
 * Called from uncut_routes.c, after the pipes (uncut_cathedral_pipes.c), whose rooms it changes.
 */
#include "Libs/SDK.h"

#include "uncut_cathedral.h"
#include "uncut_routes.h"
#include "uncut_stage.h"

/* the files of the way, in the order of its list */
enum
{
    CATHY65, CATHY19, CATHY21, CATHY27, CATHY30, CATHY31,
    APRIL_CATHY65, APRIL_CATHY19,
    HUBA18,                             /* it lends the health upgrade */
    SCREED, SCDOORA, SCDOORB, SHVSCA,   /* April's objects */
    REED_FILES
};

/* --- pictures --- */

#define AROUND          (1 << CATHY65 | 1 << CATHY19 | 1 << CATHY21 | 1 << CATHY27 | 1 << CATHY30 | 1 << CATHY31)
#define GOLD(x, y, clutY, toX, toY, toClutX, toClutY, rooms)    { x, y, 64, 64, 0, 384, clutY, toX, toY, toClutX, toClutY, rooms, 1 << APRIL_CATHY65 }

static const ImageMove moves[] =
{
    /* the open column, which the rooms beside this one show too */
    GOLD(336, 64, 201, 0, 64, 80, 255, AROUND),
    GOLD(336, 0, 202, 320, 64, 80, 254, AROUND),
    GOLD(320, 192, 203, 384, 64, 80, 253, AROUND),
    GOLD(320, 128, 204, 0, 128, 80, 252, AROUND),
    GOLD(320, 64, 205, 320, 128, 80, 251, AROUND),
    /* the closed one, which only the scene shows */
    GOLD(320, 0, 206, 208, 0, 48, 255, 1 << CATHY65),
    GOLD(160, 192, 207, 224, 0, 480, 255, 1 << CATHY65),
    GOLD(160, 128, 208, 288, 0, 208, 255, 1 << CATHY65),
    GOLD(160, 64, 209, 416, 0, 224, 255, 1 << CATHY65),
    GOLD(160, 0, 210, 64, 64, 48, 254, 1 << CATHY65),
    GOLD(144, 192, 211, 80, 64, 208, 254, 1 << CATHY65),
    { 384, 0, 64, 64, 0, 224, 64, 208, 64, 224, 254, 1 << CATHY65, 1 << APRIL_CATHY65 }
};

/* --- the passage and the column --- */

#define MOUTH           -5120   /* in x: the passage's first ring behind the wall of the fans' room */
#define DOORWAY         205     /* April's numbers: cathy65's, and cathy19's */
#define DOORWAY_THERE   202
#define FIRST_GROUP     2       /* the shaking column, then the open one: April's groups 2 and 1 */
#define SHAKING         FIRST_GROUP
#define OPEN_COLUMN     (FIRST_GROUP + 1)
#define HIDDEN          3       /* BSPTree.flags: neither drawn nor solid */
#define PASSAGE_LOW     { -8340, 11500, 4700 }
#define PASSAGE_HIGH    { MOUTH, 14000, 9990 }

static const int same_place[3];

/* cathy19: April's funnel from the wall of the fans' room to the first ring */
static int in_funnel(Drm *d, long face)
{
    static const short low[3] = { MOUTH, 12160, 6140 }, high[3] = { -4600, 13440, 9980 };
    int at[3], k, ring = 0;

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);
        ring = ring || (at[0] == MOUTH);
    }

    return ring && face_in_box(d, face, low, high);
}

/* 1, or 0 */
static int open_passage(Drm *level)
{
    static const short mouth_there[4][3] = { { MOUTH, 13440, 6261 }, { MOUTH, 13440, 9262 }, { MOUTH, 12160, 9262 }, { MOUTH, 12160, 6261 } };
    static const short mouth[4][3] = { { MOUTH, 13440, 6261 }, { MOUTH, 12160, 6261 }, { MOUTH, 12160, 9262 }, { MOUTH, 13440, 9262 } };
    static const short low[3] = PASSAGE_LOW, high[3] = PASSAGE_HIGH;
    static const int held_low[3] = PASSAGE_LOW, held_high[3] = PASSAGE_HIGH;
    static const short wall_low[3] = { -4690, 12330, 6139 }, wall_high[3] = { -4616, 13251, 9979 };
    enum { FANS_GROUP = 2 };    /* April's. The retail game has the fans' room in the first one */
    Drm *d = &level[CATHY65], *fans = &level[CATHY19];
    long corners, faces;

    end_signals(d);
    end_signals(fans);

    if (!add_trigger(d, mouth, DOORWAY) || !add_trigger(fans, mouth_there, DOORWAY_THERE) ||
        !link_doorway(d, DOORWAY, "cathy19", DOORWAY_THERE) || !link_doorway(fans, DOORWAY_THERE, "cathy65", DOORWAY) ||
        !take_faces(d, &level[APRIL_CATHY65], low, high, same_place))
    {
        return 0;
    }

    /* the retail wall moves after a shift. The floor behind it must stay under the block */
    hold_corners(d, held_low, held_high);
    corners = g32(fans, T(fans) + T_NUMVERTICES);
    faces = g32(fans, T(fans) + T_NUMFACES);

    if (!take_some(fans, 0, &level[APRIL_CATHY19], FANS_GROUP, same_place, in_funnel) || (drop_faces(fans, wall_low, wall_high) == 0))
    {
        return 0;
    }

    light_new(fans, corners, faces);

    return !fans->bad;
}

/* 1, or 0 */
static int build_column(Drm *d, Drm *april)
{
    int k;

    /* nobody lit April's column in the spectral realm */
    if ((g32(d, T(d) + T_NUMTREES) != FIRST_GROUP + 1) || (find_tree(d, FIRST_GROUP - 1) == 0) || !light_like(april, &d, 1))
    {
        return 0;
    }

    add_empty_groups(d, FIRST_GROUP - 1, 2);

    for (k = 0; k < 2; k++)
    {
        if (!take_some(d, FIRST_GROUP + k, april, 2 - k, same_place, NULL))
        {
            return 0;
        }

        p16(d, find_tree(d, FIRST_GROUP + k) + TREE_FLAGS, HIDDEN);
    }

    return !d->bad;
}

/* --- the script --- */

#define UPGRADE         6453    /* lost_levels.c, NEW_UNIQUE_ID. A save remembers it as taken (achievement_list.c) */
enum { REED = 7500, DOOR_A, DOOR_B, SHAKER, BLOCK, PIT, STAND, CAMERAS };   /* UniqueIDs */
#define APRIL_TURNS     8       /* the first actions of April's event 1: Constrict turns the reed to the next quarter */
#define APRIL_ENDING    14      /* and the one that opens the column */
#define OPEN            VARIABLE(EVENT_NO(CATHEDRAL_EVENT), 0)  /* 1: for good */
#define SEEN            VARIABLE(EVENT_NO(CATHEDRAL_EVENT), 1)  /* 1: he looked at the reed */
#define SHOWS           VARIABLE(EVENT_NO(CATHEDRAL_EVENT), 2)  /* 1: the open column is there, with the upgrade */
#define FANS            VARIABLE(EVENT_THERE(1), 4)     /* 1: both have their full speed */
#define ACROSS          60      /* the frame of the reed's path where it stands across the passage */
#define DOOR_TIME       120     /* where the doors' path ends */
#define NEAR_REED       2400
#define FRAME(o)        OBJ(o), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME)
#define NO_GROUP(g)     OBJ(GROUP_NO(g)), ATTR(ATTR_HIDE), NUM(1), SET
#define HAS_GROUP(g)    OBJ(GROUP_NO(g)), ATTR(ATTR_UNHIDE), NUM(1), SET

static const Part ending[] =
{
    { EVENT_ID_INSTANCE, "screed", 1, REED }, { EVENT_ID_INSTANCE, "ScdoorA", 1, DOOR_A }, { EVENT_ID_INSTANCE, "scdoorb", 1, DOOR_B },
    { EVENT_ID_INSTANCE, "spldum", 1, SHAKER }, { EVENT_ID_TGROUP, NULL, 2, GROUP_NO(SHAKING) }, { EVENT_ID_TGROUP, NULL, 1, GROUP_NO(OPEN_COLUMN) }
};
static const Piece shaking = { NO_OWN, 8, ATTR_HIDE, 12, ATTR_TIMER }, changes = { NO_OWN, 18, ATTR_HIDE, 19, ATTR_UNHIDE };
static const Piece opening = { NO_OWN, 21, ATTR_TIMER, 24, ATTR_TIMER };

/* 1, or 0 */
static int add_objects(Drm *level)
{
    static const ObjectCopy reed[] = { { "screed", 1, 0, REED }, { "ScdoorA", 1, 0, DOOR_A }, { "scdoorb", 1, 0, DOOR_B }, { "spldum", 1, 0, SHAKER } };
    static const ObjectCopy block = { "shvsca", 1, 0, BLOCK };
    static const ObjectCopy upgrade = { "healthu", 1, 0, UPGRADE, { -10950, 12764, 7438 } };       /* 242 over the column's floor, as in huba18 */
    static const char *const name[] = { "screed", "ScdoorA", "scdoorb", "shvsca", "spldum", "healthu" };
    enum { HIDDEN_OBJECT = 0x80 };      /* Intro.flags */
    Drm *d = &level[CATHY65];
    int i;

    if (!copy_objects(d, &level[APRIL_CATHY65], reed, COUNT(reed), NULL) || !copy_objects(d, &level[APRIL_CATHY19], &block, 1, NULL) ||
        !copy_objects(d, &level[HUBA18], &upgrade, 1, NULL))
    {
        return 0;
    }

    p32(d, intro_of(d, UPGRADE) + I_FLAGS, HIDDEN_OBJECT);
    p32(d, find_tree(d, SHAKING) + TREE_MOVER, SHAKER);

    for (i = 0; i < COUNT(name); i++)
    {
        add_object_name(d, name[i]);
    }

    return !d->bad;
}

/* 1, or 0 */
static int add_script(Drm *d, Drm *april)
{
    static const short stand[3] = { -12900, 12786, 6142 }, old_place[3] = { 0 };
    static const Turn here;
    static const Part reed = { EVENT_ID_INSTANCE, "screed", 1, 0 };
    enum { OBJECTS = 2 + 3 * 2 };
    Setup look, shakes, opens;
    Stage s;
    int i, index;

    stage_open(&s, d, OBJECTS, CAMERAS, 1);
    s.there = hash_unit("cathy19");
    stage_take(&s, april, "marker", 2, PIT, 2, old_place, 0);
    stage_put(&s, STAND, "marker", 1, stand, 1024);
    look = stage_setup_of(&s, april, 3, 4, &here);
    shakes = stage_setup_of(&s, april, 7, 8, &here);
    opens = stage_setup_of(&s, april, 9, 10, &here);

    stage_event(&s, CATHEDRAL_EVENT);
    index = object_by_id(d, s.ev, REED);

    for (i = 0; i < APRIL_TURNS; i++)
    {
        if (!add_disc_scene(d, s.ev, april, 1, i, &reed, 1, &index, NULL, 0))
        {
            return 0;
        }
    }

    /* at each load. A save in the middle of the ending can have the closed column */
    WORDS(&s, GONE(DOOR_A), GONE(DOOR_B));
    ACTION_IF(&s, ROOM_LOADED, IS(OPEN, 0));
    WORDS(&s, BECOMES(SHOWS, 1), NO_GROUP(SHAKING), HAS_GROUP(OPEN_COLUMN), GONE(REED), SHOW(DOOR_A), SHOW(DOOR_B), FRAME(DOOR_A), NUM(DOOR_TIME), SET,
        FRAME(DOOR_B), NUM(DOOR_TIME), SET);
    ACTION_IF(&s, ROOM_LOADED, IS(OPEN, 1));

    /* he comes near for the first time */
    WORDS(&s, BECOMES(SEEN, 1), HOLDS_RAZIEL);
    stage_cut(&s, look);
    WORDS(&s, TIMER(150), FREES_RAZIEL);
    ACTION_IF(&s, IS(SEEN, 0), IS(OPEN, 0), RAZIEL_IN(REED, NEAR_REED, NEAR_REED, NEAR_REED));

    /* The fans can be the last condition, so it waits until he is in the ring. The column is where he stands when
     * he turns the reed, so he goes away from it. */
    WORDS(&s, BECOMES(OPEN, 1), BECOMES(SEEN, 1), HOLDS_RAZIEL);
    stage_cut(&s, shakes);
    stage_stand(&s, STAGE_RAZIEL, STAND);
    stage_pieces(&s, april, 1, APRIL_ENDING, ending, COUNT(ending), &shaking, 1);
    stage_cut(&s, opens);
    stage_pieces(&s, april, 1, APRIL_ENDING, ending, COUNT(ending), &changes, 1);
    WORDS(&s, SHOW(DOOR_A), SHOW(DOOR_B), BECOMES(SHOWS, 1));
    stage_pieces(&s, april, 1, APRIL_ENDING, ending, COUNT(ending), &opening, 1);
    WORDS(&s, FREES_RAZIEL);
    ACTION_IF(&s, HE_IS_HERE, IS(OPEN, 0), IS(FANS, 1), FRAME(REED), NUM(ACROSS), AND, OBJ(BLOCK), ATTR(ATTR_POSITION), OBJ(PIT), ATTR(ATTR_POSITION), AND);

    /* An action of its own, with no statement about an upgrade that he has: a script waits for a missing object forever */
    WORDS(&s, SHOW(UPGRADE));
    ACTION_IF(&s, IS(SHOWS, 1), OBJ(UPGRADE), ATTR(ATTR_DEAD), NUM(0), AND);

    return stage_close(&s);
}

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    enum { RING = 203 };        /* the doorway of the ring's south half */
    Drm *d = &level[CATHY65], *april = &level[APRIL_CATHY65];

    (void)sounds;

    if ((signal_face(d, RING) == 0) || (find_event(d, CATHEDRAL_EVENT) != 0) || (ptr(d, L_LOADED_SIGNAL) == 0))
    {
        return "the ring round the fans is not open, or cathy65 has the script already";
    }

    share_pictures(&room[APRIL_CATHY65], &room[CATHY65]);
    share_pictures(&room[APRIL_CATHY19], &room[CATHY19]);

    if (!move_images(room, REED_FILES, moves, COUNT(moves)))
    {
        return "the pictures of April's column are not as expected";
    }

    if (!open_passage(level))
    {
        return "the wall between the fans and the ring is not as expected";
    }

    if (!build_column(d, april))
    {
        return "April's column is not as expected";
    }

    return (add_objects(level) && add_script(d, april)) ? NULL : "April's reed, its block or its scene, or the health upgrade of huba18, is not as expected";
}

#define APRIL_ROOM      READ_LEVEL | READ_BLOCK | MOVE_PICTURES

const Route cathedral_reed_route =
{
    {
        { "cathy65", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "cathy19", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "cathy21", NULL, NULL, NEW_BLOCK },
        { "cathy27", NULL, NULL, NEW_BLOCK },
        { "cathy30", NULL, NULL, NEW_BLOCK },
        { "cathy31", NULL, NULL, NEW_BLOCK },
        { "cathy65", NULL, APRIL, APRIL_ROOM },
        { "cathy19", NULL, APRIL, APRIL_ROOM },
        { "huba18", NULL, NULL, READ_LEVEL },
        { "screed", "screed", APRIL, NEW_LEVEL | NEW_BLOCK },
        { "scdoora", "scdoora", APRIL, NEW_LEVEL | NEW_BLOCK },
        { "scdoorb", "scdoorb", APRIL, NEW_LEVEL | NEW_BLOCK },
        { "shvsca", "shvsca", APRIL, NEW_LEVEL | NEW_BLOCK }
    },
    REED_FILES, change_rooms
};
