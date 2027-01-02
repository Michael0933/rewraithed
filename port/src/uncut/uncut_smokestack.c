/*
 * -uncut: the snow canyon leads to the Smokestack, as in the February
 * prototype. mrlock3 of the Lost Levels is the stair hall between them. This
 * file writes into copies of the rooms:
 *
 *  - The canyon (mrlock2) is that of the April prototype, the last one with the
 *    arch that fits the hall's doorway. It has the monsters, the objects, the
 *    fireplaces and the camera of the disc's canyon.
 *  - A door stands in the tunnel behind the arch. The switch on the balcony over the
 *    canyon (uncut_canyon_balcony.c) opens it, with the script of lair7's door. The
 *    camera goes from the switch down to the door, which is open by then. The door
 *    stays open, because nothing inside could open it. It is a copy of lair7's with the
 *    arch's shape, and has its textures in the canyon's block. It grinds as the doors of
 *    the disc's canyon do.
 *  - The Smokestack's doors of the same kind (lair7, lair17 and lair21) sink
 *    into the ground. Their scripts need a path to move them.
 *  - The room before the canyon and its two caves (uncut_morlock_caves.c) are
 *    part of this way, because they share texture blocks with the canyon.
 *  - The scenes at the Spirit Glyph's altar (uncut_spirit_altar.c).
 *  - The Smokestack's puzzle with the water (uncut_morlock_water.c).
 *  - The Spirit Glyph's pickup at the altar (ispirit) is that of uncut_spirit_relic.c. Without it,
 *    this way is off too.
 *  - lair9's three doors sink, and have an emblem (uncut_lair_doors.c).
 *  - The doors, the dials and the device have sounds, and a dial's scene shows the door that
 *    it opens (uncut_lair_scenes.c).
 *  - The puzzle of lair9's device and its three dials (lair7, lair17 and lair21).
 *    The device has one scene at a time. Both kinds are solid, and the dials turn.
 *    The device's parts stay as they were after a return.
 *  - The textures that each room shows of the others (uncut_textures.c).
 *  - mrlock3 and mrlock4 have whole stones, as in February (uncut_tiles.c).
 *
 * Called from uncut_routes.c.
 */
#include <math.h>
#include <string.h>

#include "uncut_february_water.h"
#include "uncut_routes.h"
#include "uncut_script.h"
#include "uncut_spirit_cast.h"  /* the fields of an object */

enum
{
    MRLOCK2, MRLOCK3, LAIR9, MRLOCK1, MRLOCK7, MRLOCK8, HUBB3, DOOR, LAIR7, LAIR17, LAIR21, CITY20, MRLOCK4, MRLOCK5, MRLOCK6, MRLOCK10,
    LAIR6, LAIR16, LAIR20, LAIR31, RETAIL2, RETAIL1, RETAIL7, RETAIL8, NIGHTA5, PICKUP, FEBRUARY7, FEBRUARY17, FEBRUARY21,
    CATHY52, LAIR30,            /* up to here the files have textures */
    DEVICE, DIAL, SINK_DOOR, DISC_DOOR, DISC_DIAL,
    MRLOCK13,                   /* its pictures stay at their places */
    FEBRUARY3, FEBRUARY4, SUNLIGHT,
    FILES
};

#define DOOR_ID         6527    /* UniqueIDs (lost_levels.c, NEW_UNIQUE_ID): 6527, 6530 to 6536, 6538 and 6539 */
#define SWITCH_ID       6536    /* not 6528: older saves have that one beside the arch */
#define CAMERA_ID       6538
#define TARGET_ID       6539
#define MARKER_ID       6530
#define MARKERS         6
#define NEW_DOOR        "mrdoorc"
#define FLOOR_Z         -5118   /* in front of the arch */

/* The door's model stands at an angle, and one of its corners is its origin. */
#define DOOR_TURN       -831    /* of 4096: the way it faces -y */
#define TURN            (3.14159265358979 * 2 / 4096)
#define DOOR_MIDDLE     953     /* from its origin, along it */
#define DOOR_CORNERS    40

/* --- the canyon's contents --- */

/* The disc's objects that come along, on April's floor at their old places.
 * Those with a place here stood on the porch: the sluagh wait in front of the
 * arch, and the two fires burn on its towers. */
static const Content contents[] =
{
    { "ronin", 1, 0, 0, -15 }, { "ronin", 2, 0, 0, -355 }, { "sluagh", 1, -4266, -15230, -640 }, { "sluagh", 2, -3775, -15376, -640 },
    { "EAGGOT", 1 }, { "boldasd", 1 }, { "boldasd", 2, 0, 0, 166 }, { "boldasd", 4 }, { "boldasd", 5, 0, 0, 188 },
    { "boldasd", 6, 0, 0, 121 }, { "blaze", 1 }, { "blaze", 2, -1759, -12947, -721 }, { "blaze", 3, -5599, -12947, -721 }
};

static const char *const objects[] = { "blaze", "boldasd", "ronin", "sluagh", "plswtch", NEW_DOOR, "morlock" };

/* The dial, the porch's doors and their scene do not come along. */
static const Contents canyon =
{
    contents, COUNT(contents), objects, COUNT(objects), { 0, 0, 0 }, MARKER_ID, MARKERS
};

/* Where ronin 2 walks. The first place is in the tunnel now, so it comes out.
 * April's floor is `up` higher there. */
static int add_walk(Drm *d, Drm *retail)
{
    static const short up[] = { -584, 298, -159, -308, -183, -240 };
    long place = ptr(retail, L_MARKER_LIST);
    int i;

    for (i = 0; i < COUNT(up); i++, place += 8)
    {
        const short at[3] = { g16(retail, place), g16(retail, place + 2) - ((i == 0) ? 2000 : 0), g16(retail, place + 4) + up[i] };

        add_plan_marker(d, at, g16(retail, place + 6));
    }

    return (g32(retail, L_PLAN_MARKERS) == COUNT(up)) && !retail->bad && !d->bad;
}

/* The disc's fireplaces are terrain groups. One fire has a heap of embers (2) and
 * its logs (3). The bowls of the two others are one group, on the two sides of
 * `between`. Each fireplace stays under its fire. */
static int add_fireplaces(Drm *d, Drm *retail)
{
    static const struct { short group, fire, look[3]; } part[] = { { 2, 1 }, { 3, 1 }, { 5, 2, { 1, -1, 0 } }, { 5, 3, { -1, 1, 0 } } };
    static const short between[3] = { -3316, -11308, 0 };
    int i, k, shift[3];

    for (i = 0; i < COUNT(part); i++)
    {
        long fire = find_intro(d, "blaze", part[i].fire), old = find_intro(retail, "blaze", part[i].fire);

        for (k = 0; k < 3; k++)
        {
            shift[k] = g16(d, fire + I_PLACE + k * 2) - g16(retail, old + I_PLACE + k * 2);
        }

        if ((fire == 0) || (old == 0) || !take_group(d, retail, part[i].group, between, part[i].look, shift))
        {
            return 0;
        }
    }

    return 1;
}

/* --- the doors --- */

#define DOOR_FRAMES     75      /* the scripts' number */
#define DOOR_DEPTH      2480    /* the door is 1920 high */

static const PathKey door_path[2] = { { DOOR_FRAMES, { 0, 0, 0 } }, { 0, { 0, 0, -DOOR_DEPTH } } };

/* a door that has scripts gets its path */
static int sink_door(Drm *d, int num)
{
    long it = find_intro(d, "dndoor", num);
    short at[3];

    if ((it == 0) || (ptr(d, it + I_PATH) != 0))
    {
        return 0;
    }

    intro_place(d, it, at);
    put_path(d, it, "dndoor", num, g32(d, it + I_ID), at, door_path, 2);

    return 1;
}

enum { SWITCH, SCENE, DOOR_PROP, LOADED, PAN, PAN_TARGET, SCENE_OBJECTS };

#define PAN_FRAMES      120     /* the retail game's take 60 to 200 */
#define PAN_REST        45      /* then the camera stays on the open door */
#define SECOND_SOUND    24      /* one sound is shorter than the door's way down */

/* The door, its switch and the camera's two paths, in the places from `it` on. The script is that
 * of lair7's door, with a pan as the retail game has it (mrlock7, skinnr5). The door grinds
 * and sinks from the pull on, so it is down when the camera arrives. After a return it is
 * down again. */
static int add_door(Drm *d, long it, Drm *lair7)
{
    /* The door is 460 inside the tunnel: from the canyon, the floor hides it
     * well when it sinks. The switch faces -y. */
    static const short door_at[3] = { -3688 - DOOR_MIDDLE, -13055, FLOOR_Z }, switch_at[3] = { -3357, -7870, 2561 };
    static const short from[3] = { -4300, -13500, 3300 }, target[3] = { -3357, -7900, 2900 };
    static const PathKey pan[2] = { { PAN_FRAMES, { 0, 0, 0 } }, { 0, { -400, -3400, -7200 } } };
    static const PathKey pan_target[2] = { { PAN_FRAMES, { 0, 0, 0 } }, { 0, { -331, -5155, -7200 } } };
    static const Part opens[] =
    {
        { EVENT_ID_INSTANCE, "plswtch", 0, SWITCH }, { EVENT_ID_EVENT, NULL, 2, SCENE }, { EVENT_ID_INSTANCE, "dndoor", 3, DOOR_PROP }
    };
    static const short loaded[] = { LOADED_WITH(LOADED, SCENE, 1, AND) };
    static const short down[] = { DO, OBJ(DOOR_PROP), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(DOOR_FRAMES), SET, DONE };
    static const short start[] = { DO }, end[] = { DONE };
    static const short shows[] =
    {
        /* The camera is first: STOPCONTROL ends the possession, and one frame would show Raziel */
        DO, CAMERA_PATH(PAN), CAMERA_TARGET(PAN_TARGET), CAMERA_START, GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END,
        PLAYER, ATTR(ATTR_STOPCONTROL), END, GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END,
        SOUND(DOOR_PROP, 0, ATTR_START), END
    };
    static const short back[] =
    {
        TIMER(SECOND_SOUND), SOUND(DOOR_PROP, 1, ATTR_START), END, TIMER(PAN_FRAMES - SECOND_SOUND + PAN_REST),
        CAMERA(ATTR_RESTOREMODE), END, PLAYER, ATTR(ATTR_STARTCONTROL), END,
        GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, DONE
    };
    static const Edit edit[] = { { start, COUNT(start), NULL, 0, shows, COUNT(shows) }, { end, COUNT(end), NULL, 0, back, COUNT(back) } };
    /* In the order of the enum: the event is new, so `edit` has the right numbers */
    static const Part object[SCENE_OBJECTS] =
    {
        { EVENT_ID_INSTANCE, "plswtch", 0, SWITCH }, { EVENT_ID_EVENT, NULL, 2, SCENE }, { EVENT_ID_INSTANCE, NEW_DOOR, 0, DOOR_PROP },
        { EVENT_ID_SIGNAL, NULL, -4, LOADED }, { EVENT_ID_INSTANCE, "campath", 1, PAN }, { EVENT_ID_INSTANCE, "campath", 2, PAN_TARGET }
    };
    int index[SCENE_OBJECTS];
    long ev;

    put_path(d, it, NEW_DOOR, 0, DOOR_ID, door_at, door_path, 2);
    p16(d, it + I_TURN, DOOR_TURN);
    put_intro(d, it + INTRO_SIZE, "plswtch", 0, SWITCH_ID, switch_at);
    put_path(d, it + INTRO_SIZE * 2, "campath", 1, CAMERA_ID, from, pan, 2);
    put_path(d, it + INTRO_SIZE * 3, "campath", 2, TARGET_ID, target, pan_target, 2);
    ev = add_part_event(d, 2, object, SCENE_OBJECTS, index);

    if ((ev == 0) || !add_disc_scene(d, ev, lair7, 2, 0, opens, COUNT(opens), index, NULL, 0) ||
        !edit_script(d, ev, E_ACTIONS, 0, edit, COUNT(edit)))
    {
        return 0;
    }

    add_action(d, ev, loaded, COUNT(loaded), down, COUNT(down), index);

    return !d->bad;
}

#define DOOR_INTROS     4

/* the door's copy has its own name */
static int rename_door(Drm *d)
{
    long i;
    int n = 0;

    for (i = 0; i + 8 <= d->size; i += 4)
    {
        if (memcmp(d->body + i, "dndoor__", 8) == 0)
        {
            memcpy(d->body + i, NEW_DOOR "_", 8);
            n++;
        }
    }

    return n > 0;
}

#define M_VERTICES      FIELD(Model, vertexList)
#define M_NUMNORMALS    FIELD(Model, numNormals)
#define M_NORMALS       FIELD(Model, normalList)

/* The arch and the tunnel behind it are 1920 wide at the floor and 960 at the
 * top, 1920 higher. The door's rows of corners are where the wall's are. So only
 * those at its two edges move, and its emblem keeps its shape. 1, or 0 for
 * another model. */
static int fit_arch(Drm *d)
{
    double c = cos(DOOR_TURN * TURN), s = sin(DOOR_TURN * TURN);
    long model = ptr(d, ptr(d, MODEL_LIST)), corners = ptr(d, model + M_VERTICES), count = g32(d, model), i;

    if ((model == 0) || (corners == 0) || (count != DOOR_CORNERS))
    {
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        long v = corners + i * 8;
        double along = g16(d, v) * c - g16(d, v + 2) * s - DOOR_MIDDLE, across = g16(d, v) * s + g16(d, v + 2) * c;
        double edge = 960 - g16(d, v + 4) / 4.0;

        if (fabs(along) > 640)
        {
            along = ((along < 0) ? -edge : edge) + DOOR_MIDDLE;
            p16(d, v, (int)rint(along * c + across * s));
            p16(d, v + 2, (int)rint(across * c - along * s));
        }
    }

    return !d->bad;
}

/* --- textures --- */

#define M2              (1 << MRLOCK2)
#define M3              (1 << MRLOCK3)
#define L9              (1 << LAIR9)
#define M1              (1 << MRLOCK1)
#define M4              (1 << MRLOCK4)
#define M5              (1 << MRLOCK5)
#define M6              (1 << MRLOCK6)
#define M7              (1 << MRLOCK7)
#define M8              (1 << MRLOCK8)
#define H3              (1 << HUBB3)
#define R2              (1 << RETAIL2)
#define DR              (1 << DOOR)
#define L6              (1 << LAIR6)
#define L7              (1 << LAIR7)
#define L16             (1 << LAIR16)
#define L17             (1 << LAIR17)
#define L20             (1 << LAIR20)
#define L21             (1 << LAIR21)
#define L31             (1 << LAIR31)
#define C52             (1 << CATHY52)
#define L30             (1 << LAIR30)

/* Each image that moves goes from its place in the file to its last one. The
 * canyon, mrlock1 and mrlock7 have many images that hubb3 has too. So their
 * blocks start as hubb3's, and those images point at hubb3's. Two of lair9's go
 * to the place of one that looks the same. Images of 64 lines lose one.
 *
 * Some blocks do not have room for all images of the rooms beside them (`known` in
 * port/tests/uncut/disc/disc.c). A block has the ones that show the most. The places of
 * the objects that draw from a room's block (dndoor, trifrca) stay.
 *
 * mrlock6's block has Turel's pictures too (morboss), at the places of mrlock5's.
 * It has room for two of these: the ones that show the most from the arena. The Lost Levels
 * have two more, but over the pictures of his limbs, which were not drawn. Those come back
 * (`copies`). */
static const ImageMove moves[] =
{
    { 128, 128, 64, 64, 0, 416, 251, 240, 64, 432, 64, M2, C52, 63 },
    { 0, 0, 64, 64, 0, 192, 247, 208, 192, 80, 224, 0, M1 | M7 },
    { 112, 192, 64, 64, 0, 384, 168, 208, 192, 80, 224, 0, M2 },
    { 0, 64, 64, 64, 0, 192, 246, 208, 64, 80, 226, 0, M1 | M7 },
    { 128, 0, 64, 64, 0, 384, 171, 208, 64, 80, 226, 0, M2 },
    { 0, 128, 64, 64, 0, 192, 243, 208, 0, 80, 227, 0, M1 | M7 },
    { 64, 64, 64, 64, 0, 384, 154, 208, 0, 80, 227, 0, M2 },
    { 16, 0, 64, 64, 0, 0, 226, 224, 128, 80, 221, 0, M1 | M7 },
    { 80, 64, 64, 64, 0, 384, 150, 224, 128, 80, 221, 0, M2 },
    { 16, 64, 64, 64, 0, 192, 249, 64, 63, 16, 126, M2 | M3 | M1 | M7 | M8 | H3, M1 | M7, 63 },
    { 96, 192, 64, 64, 0, 384, 144, 64, 63, 16, 126, 0, M2, 63 },
    { 16, 128, 64, 64, 0, 192, 248, 256, 64, 416, 206, 0, M1 | M7 },
    { 80, 192, 64, 64, 0, 384, 148, 256, 64, 416, 206, 0, M2 },
    { 32, 0, 64, 64, 0, 192, 242, 224, 0, 80, 223, 0, M1 | M7 },
    { 64, 192, 64, 64, 0, 384, 152, 224, 0, 80, 223, 0, M2 },
    { 32, 64, 64, 64, 0, 32, 252, 256, 192, 432, 233, 0, M1 | M7 },
    { 64, 128, 64, 64, 0, 384, 153, 256, 192, 432, 233, 0, M2 },
    { 48, 192, 64, 64, 0, 192, 226, 288, 63, 16, 127, M2 | M3 | M1 | M7 | M8 | H3, M1 | M7, 63 },
    { 96, 0, 64, 64, 0, 384, 147, 288, 63, 16, 127, 0, M2, 63 },
    { 144, 0, 64, 64, 0, 0, 240, 480, 64, 432, 245, 0, M1 | M7 },
    { 128, 132, 64, 64, 0, 384, 224, 480, 64, 432, 245, 0, M2 },
    { 144, 64, 64, 64, 0, 0, 239, 464, 64, 80, 192, 0, M1 },
    { 176, 128, 64, 64, 0, 384, 250, 464, 64, 80, 192, 0, M2 },
    { 144, 128, 64, 64, 0, 0, 238, 336, 192, 416, 216, 0, M1 | M7 },
    { 448, 0, 64, 64, 0, 384, 223, 336, 192, 416, 216, M3, M2 },
    { 144, 192, 64, 64, 0, 0, 237, 192, 128, 80, 229, 0, M1 | M7 },
    { 432, 64, 64, 64, 0, 128, 65, 192, 128, 80, 229, 0, M2 },
    { 160, 0, 64, 64, 0, 0, 236, 416, 128, 400, 254, M2 | M3 | M1 | M7 | M8 | H3, M1 | M7, 63 },
    { 272, 192, 64, 64, 0, 384, 233, 416, 128, 400, 254, 0, M2, 63 },
    { 160, 64, 64, 64, 0, 0, 235, 192, 64, 416, 214, 0, M1 },
    { 64, 0, 64, 64, 0, 384, 248, 192, 64, 416, 214, 0, M2 },
    { 160, 128, 64, 64, 0, 0, 234, 240, 128, 80, 217, 0, M1 },
    { 112, 64, 64, 64, 0, 384, 227, 240, 128, 80, 217, 0, M2 },
    { 160, 192, 64, 64, 0, 0, 233, 16, 128, 432, 232, 0, M1 },
    { 256, 128, 64, 64, 0, 384, 231, 16, 128, 432, 232, 0, M2 },
    { 176, 0, 64, 64, 0, 0, 232, 80, 64, 432, 229, 0, M1 },
    { 176, 0, 64, 64, 0, 384, 249, 80, 64, 432, 229, M3, M2 },
    { 176, 64, 64, 64, 0, 192, 239, 240, 192, 80, 216, 0, M1 | M7 },
    { 224, 64, 64, 64, 0, 128, 67, 240, 192, 80, 216, 0, M2 },
    { 176, 192, 64, 64, 0, 192, 237, 384, 126, 0, 1, M2 | M1 | M7 | H3, M1, 63 },
    { 416, 64, 64, 64, 0, 384, 176, 384, 126, 0, 1, 0, M2, 63 },
    { 192, 0, 64, 64, 0, 192, 224, 448, 0, 416, 210, 0, M1 | M7 },
    { 352, 192, 64, 64, 0, 384, 252, 448, 0, 416, 210, 0, M2 },
    { 192, 160, 64, 64, 0, 192, 225, 240, 0, 80, 219, 0, M1 | M7 },
    { 112, 0, 64, 64, 0, 384, 143, 240, 0, 80, 219, 0, M2 },
    { 208, 192, 64, 64, 0, 0, 245, 80, 128, 432, 247, 0, M1 | M7 },
    { 336, 0, 64, 64, 0, 384, 156, 80, 128, 432, 247, 0, M2 },
    { 224, 0, 64, 64, 0, 0, 244, 480, 0, 432, 246, 0, M1 | M7 },
    { 272, 0, 64, 64, 0, 384, 251, 480, 0, 432, 246, 0, M2 },
    { 224, 64, 64, 64, 0, 0, 243, 80, 0, 432, 230, 0, M1 | M7 },
    { 448, 128, 64, 64, 0, 384, 221, 80, 0, 432, 230, 0, M2 },
    { 224, 128, 64, 64, 0, 0, 242, 336, 128, 416, 217, 0, M1 },
    { 336, 64, 64, 64, 0, 384, 155, 336, 128, 416, 217, M3, M2 },
    { 224, 192, 64, 64, 0, 0, 241, 480, 192, 416, 211, 0, M1 | M7 },
    { 448, 64, 64, 64, 0, 384, 222, 480, 192, 416, 211, 0, M2 },
    { 240, 0, 64, 64, 0, 0, 229, 336, 65, 32, 128, M2 | M3 | M1 | M7 | M8 | H3, M1 | M7, 63 },
    { 432, 128, 64, 64, 0, 128, 64, 336, 65, 32, 128, 0, M2, 63 },
    { 240, 64, 64, 64, 0, 0, 228, 464, 192, 80, 230, 0, M1 | M7 },
    { 208, 128, 64, 64, 0, 128, 66, 464, 192, 80, 230, 0, M2 },
    { 240, 128, 64, 64, 0, 0, 227, 448, 64, 32, 126, M2 | M1 | M7 | M8 | H3, M1 | M7, 63 },
    { 96, 64, 64, 64, 0, 384, 146, 448, 64, 32, 126, 0, M2, 63 },
    { 240, 192, 64, 64, 0, 192, 250, 432, 166, 32, 129, M2 | M1 | M7 | H3, M1, 63 },
    { 448, 192, 64, 64, 0, 384, 165, 432, 166, 32, 129, M3, M2, 63 },
    { 256, 0, 64, 64, 0, 192, 253, 256, 128, 432, 234, 0, M1 | M7 },
    { 80, 0, 64, 64, 0, 384, 151, 256, 128, 432, 234, 0, M2 },
    { 256, 64, 64, 64, 0, 192, 252, 480, 128, 432, 244, 0, M1 },
    { 128, 68, 64, 64, 0, 384, 228, 480, 128, 432, 244, 0, M2 },
    { 256, 192, 64, 64, 0, 192, 251, 192, 0, 416, 215, 0, M1 | M7 },
    { 240, 0, 64, 64, 0, 384, 229, 192, 0, 416, 215, 0, M2 },
    { 272, 0, 64, 64, 0, 192, 227, 32, 130, 32, 127, M2 | M3 | M1 | M7 | M8 | H3, M1 | M7, 63 },
    { 96, 128, 64, 64, 0, 384, 145, 32, 130, 32, 127, 0, M2, 63 },
    { 272, 192, 64, 64, 0, 0, 230, 224, 64, 80, 222, 0, M1 | M7 },
    { 80, 128, 64, 64, 0, 384, 149, 224, 64, 80, 222, 0, M2 },
    { 288, 192, 64, 64, 0, 192, 233, 384, 63, 368, 253, M2 | M3 | M1 | M7 | H3, M1, 63 },
    { 336, 128, 64, 64, 0, 384, 167, 384, 63, 368, 253, 0, M2, 63 },
    { 304, 0, 64, 64, 0, 192, 232, 368, 126, 48, 252, M2 | M3 | M1 | M7 | H3, M1, 63 },
    { 416, 0, 64, 64, 0, 384, 166, 368, 126, 48, 252, 0, M2, 63 },
    { 304, 192, 64, 64, 0, 192, 229, 320, 95, 48, 253, M2 | M3 | M1 | M7 | H3, M1, 63 },
    { 368, 64, 64, 64, 0, 384, 164, 320, 95, 48, 253, 0, M2, 63 },
    { 352, 0, 64, 64, 0, 192, 255, 464, 0, 80, 193, 0, M1 },
    { 224, 0, 64, 64, 0, 384, 230, 464, 0, 80, 193, 0, M2 },
    { 352, 64, 64, 64, 0, 192, 254, 96, 126, 48, 254, M2 | M3 | M1 | M7 | H3, M1, 63 },
    { 112, 128, 64, 64, 0, 384, 226, 96, 126, 48, 254, 0, M2, 63 },
    { 352, 128, 64, 64, 0, 0, 231, 32, 63, 48, 255, M2 | M1 | M7 | H3, M1, 63 },
    { 368, 192, 64, 64, 0, 384, 170, 32, 63, 48, 255, M3, M2, 63 },
    { 352, 192, 64, 64, 0, 192, 228, 0, 192, 80, 194, 0, M1 },
    { 272, 128, 64, 64, 0, 384, 247, 0, 192, 80, 194, 0, M2 },
    { 368, 128, 64, 64, 0, 384, 232, 0, 63, 432, 252, M2 | M1 | M3, M2, 63 },
    { 432, 0, 64, 64, 0, 384, 255, 368, 0, 16, 192, M2, M2, 63 },
    { 272, 64, 64, 64, 0, 384, 225, 304, 63, 32, 252, M2 | M3, M2, 63 },
    { 432, 192, 64, 64, 0, 384, 254, 0, 126, 112, 253, M2 | M3, M2, 63 },
    { 368, 0, 64, 64, 0, 384, 253, 416, 63, 16, 252, M2 | M3, M2, 63 },
    { 336, 192, 64, 64, 0, 384, 169, 288, 126, 432, 254, M2 | M1, M2, 63 },
    { 0, 0, 32, 31, 0, 192, 252, 64, 221, 64, 252, M2 | M3 | L9, M3 },
    { 16, 0, 64, 63, 0, 16, 255, 48, 63, 80, 252, M2 | M3, M3 },
    { 64, 126, 64, 63, 0, 80, 253, 64, 126, 80, 253, M2, M3 },
    { 352, 0, 64, 63, 0, 352, 255, 352, 0, 352, 255, M2, M3 },
    { 384, 0, 64, 63, 0, 400, 255, 384, 0, 400, 255, M2, M3 },
    { 400, 0, 64, 63, 0, 416, 255, 400, 0, 416, 255, M2, M3 },
    { 16, 192, 64, 64, 0, 0, 200, 272, 67, 80, 195, M1 | M7 | M8, M7, 63 },
    { 192, 64, 64, 64, 0, 0, 198, 0, 129, 80, 196, M1 | M7 | M8, M7, 63 },
    { 336, 192, 32, 32, 0, 0, 254, 432, 133, 0, 2, M1 | M7 | M8, M7 },
    { 208, 128, 64, 64, 0, 192, 155, 48, 189, 16, 192, M7 | M8, M7, 63 },
    { 48, 0, 64, 64, 0, 192, 154, 352, 189, 224, 252, M7 | M8, M7, 63 },
    { 48, 64, 64, 64, 0, 192, 153, 0, 3, 208, 128, M7 | M8, M7, 63 },
    { 104, 64, 64, 64, 0, 192, 144, 96, 193, 64, 0, M1 | M7 | M8, M7, 63 },
    { 104, 128, 64, 64, 0, 192, 143, 112, 4, 64, 1, M1 | M7 | M8, M7, 63 },
    { 104, 192, 64, 64, 0, 192, 142, 16, 193, 432, 253, M7 | M8, M7, 63 },
    { 128, 0, 64, 64, 0, 192, 141, 496, 126, 64, 2, M1 | M7 | M8, M7, 63 },
    { 128, 64, 64, 64, 0, 192, 140, 192, 192, 64, 3, M7 | M8, M7, 63 },
    { 128, 128, 64, 64, 0, 192, 139, 240, 65, 240, 64, M7 | M8, M7, 63 },
    { 128, 192, 64, 64, 0, 192, 138, 288, 130, 256, 0, M7 | M8, M7, 63 },
    { 368, 0, 64, 64, 0, 192, 244, 256, 1, 80, 252, M7 | M8, M7 | M8, 63 },
    { 368, 64, 64, 64, 0, 192, 244, 288, 193, 80, 253, M1 | M7 | M8, M7 | M8, 63 },
    { 368, 128, 64, 64, 0, 192, 137, 176, 130, 80, 254, M1 | M7 | M8, M7 | M8, 63 },
    { 368, 192, 64, 64, 0, 192, 136, 0, 66, 320, 1, M7 | M8, M7 | M8, 63 },
    { 384, 0, 64, 64, 0, 192, 135, 272, 193, 80, 255, M1 | M7 | M8, M7 | M8, 63 },
    { 384, 64, 64, 64, 0, 192, 134, 400, 190, 96, 0, M1 | M7 | M8, M7 | M8, 63 },
    { 384, 128, 64, 64, 0, 192, 132, 304, 130, 96, 1, M1 | M7 | M8, M7 | M8, 63 },
    { 384, 192, 64, 64, 0, 192, 133, 432, 63, 96, 2, M1 | M7 | M8, M7 | M8, 63 },
    { 400, 0, 64, 64, 0, 192, 132, 176, 4, 96, 3, M1 | M7 | M8, M7 | M8, 63 },
    { 400, 64, 64, 64, 0, 192, 131, 368, 190, 112, 0, M1 | M7 | M8, M7 | M8, 63 },
    { 400, 128, 64, 64, 0, 192, 130, 496, 193, 112, 1, M1 | M7 | M8, M7 | M8, 63 },
    { 400, 192, 64, 64, 0, 192, 129, 352, 63, 112, 2, M1 | M7 | M8, M7, 63 },
    { 416, 0, 64, 64, 0, 192, 128, 384, 193, 112, 3, M1 | M7 | M8, M7, 63 },
    { 176, 128, 64, 64, 0, 0, 201, 176, 67, 80, 198, M1 | M7 | M8, M7, 63 },
    { 320, 192, 64, 64, 0, 0, 199, 400, 64, 80, 199, M1 | M7 | M8, M7, 63 },
    { 288, 128, 64, 64, 0, 192, 158, 416, 63, 128, 0, M7 | M8, M7, 63 },
    { 208, 0, 64, 64, 0, 192, 157, 448, 193, 0, 0, M1 | M7 | M8, M7, 63 },
    { 208, 64, 64, 64, 0, 192, 156, 336, 2, 64, 4, M1 | M7 | M8, M7, 63 },
    { 256, 128, 64, 64, 0, 0, 202, 16, 63, 80, 200, M1 | M7 | M8, M7, 63 },
    { 32, 128, 64, 64, 0, 0, 197, 272, 130, 80, 201, M1 | M7 | M8, M7, 63 },
    { 272, 64, 64, 64, 0, 0, 196, 304, 67, 80, 202, M1 | M7 | M8, M7, 63 },
    { 304, 128, 64, 64, 0, 0, 193, 64, 193, 80, 203, M1 | M7 | M8, M7, 63 },
    { 288, 0, 64, 64, 0, 0, 192, 112, 193, 80, 204, M1 | M7 | M8, M7, 63 },
    { 288, 64, 64, 64, 0, 192, 159, 48, 63, 64, 5, M1 | M7 | M8, M7, 63 },
    { 272, 128, 64, 64, 0, 0, 195, 160, 4, 80, 205, M1 | M7 | M8, M7, 63 },
    { 304, 64, 64, 64, 0, 0, 194, 352, 126, 80, 206, M1 | M7 | M8, M7, 63 },
    { 48, 128, 64, 64, 0, 192, 152, 464, 129, 320, 2, M7 | M8, M7, 63 },
    { 64, 96, 64, 64, 0, 192, 151, 496, 4, 144, 0, M1 | M7 | M8, M7 | M8, 63 },
    { 64, 160, 64, 64, 0, 192, 150, 48, 0, 64, 6, M1 | M7 | M8, M7 | M8, 63 },
    { 88, 0, 64, 64, 0, 192, 149, 368, 0, 320, 3, M7 | M8, M7, 63 },
    { 88, 64, 64, 64, 0, 192, 148, 400, 0, 336, 0, M7 | M8, M7, 63 },
    { 88, 128, 64, 64, 0, 192, 147, 208, 129, 336, 1, M7 | M8, M7, 63 },
    { 88, 192, 64, 64, 0, 192, 146, 368, 63, 80, 197, M7, M7, 63 },
    { 104, 0, 64, 64, 0, 192, 145, 160, 193, 64, 7, M1 | M7 | M8, M7, 63 },
    { 416, 64, 64, 64, 0, 0, 255, 304, 193, 64, 8, M1 | M7 | M8, M7, 63 },
    { 416, 128, 64, 64, 0, 0, 253, 16, 0, 160, 0, M1 | M7 | M8, M7, 63 },
    { 416, 192, 64, 64, 0, 0, 252, 176, 193, 160, 1, M1 | M7 | M8, M7, 63 },
    { 432, 0, 64, 64, 0, 0, 251, 112, 130, 160, 2, M1 | M7 | M8, M7, 63 },
    { 432, 64, 64, 64, 0, 0, 250, 400, 127, 160, 3, M1 | M7 | M8, M7, 63 },
    { 432, 128, 64, 64, 0, 0, 249, 112, 67, 176, 0, M1 | M7 | M8, M7, 63 },
    { 432, 192, 64, 64, 0, 0, 248, 144, 193, 176, 1, M1 | M7 | M8, M7, 63 },
    { 448, 0, 64, 64, 0, 0, 247, 352, 0, 176, 2, M1 | M7 | M8, M7, 63 },
    { 448, 64, 64, 64, 0, 0, 246, 304, 4, 176, 3, M1 | M7 | M8, M7 | M8, 63 },
    { 448, 128, 64, 64, 0, 32, 255, 432, 0, 272, 0, M1 | M7 | M8, M7, 63 },
    { 448, 192, 64, 64, 0, 32, 254, 48, 126, 400, 253, M1 | M7 | M8, M7, 63 },
    { 464, 0, 64, 64, 0, 32, 253, 320, 193, 272, 2, M1 | M7 | M8, M7, 63 },
    { 464, 64, 64, 64, 0, 192, 236, 32, 193, 272, 3, M1 | M7 | M8, M7, 63 },
    { 464, 128, 64, 64, 0, 192, 235, 448, 127, 288, 0, M1 | M7 | M8, M7, 63 },
    { 464, 192, 64, 64, 0, 192, 234, 416, 0, 288, 1, M1 | M7 | M8, M7, 63 },
    { 480, 0, 64, 64, 0, 192, 245, 128, 193, 288, 2, M1 | M7 | M8, M7 | M8, 63 },
    { 480, 64, 64, 64, 0, 192, 244, 32, 0, 288, 3, M1 | M7 | M8, M7, 63 },
    { 480, 128, 64, 64, 0, 192, 241, 272, 4, 304, 0, M1 | M7 | M8, M7, 63 },
    { 480, 192, 64, 64, 0, 192, 240, 96, 4, 304, 1, M1 | M7 | M8, M7, 63 },
    { 496, 0, 64, 64, 0, 192, 231, 64, 130, 304, 2, M1 | M7 | M8, M7, 63 },
    { 496, 64, 64, 64, 0, 192, 230, 320, 4, 304, 3, M1 | M7 | M8, M7 | M8, 63 },
    { 496, 128, 64, 64, 0, 192, 238, 384, 0, 320, 0, M1 | M7 | M8, M7 | M8, 63 },
    { 0, 158, 64, 63, 0, 128, 253, 496, 110, 64, 253, M2 | M3, DR },
    { 16, 158, 64, 63, 0, 144, 253, 352, 63, 64, 254, M2 | M3, DR },
    { 32, 158, 64, 63, 0, 160, 253, 304, 126, 80, 254, M2, DR },
    { 64, 158, 64, 63, 0, 176, 253, 400, 95, 96, 252, M2 | M3, DR },
    { 256, 158, 64, 63, 0, 192, 253, 176, 126, 96, 253, M2, DR },
    { 424, 126, 64, 63, 0, 80, 253, 368, 63, 96, 254, M2 | M3, DR },
    { 448, 126, 64, 63, 0, 96, 253, 272, 63, 112, 252, M2, DR },
    { 464, 126, 64, 63, 0, 112, 253, 144, 126, 128, 252, M2, DR },
    { 64, 0, 96, 96, 0, 0, 203, 128, 1, 64, 9, M7 | M8, M7 },
    { 320, 96, 96, 96, 0, 0, 204, 128, 97, 64, 10, M7 | M8, M7 },
    { 320, 0, 96, 96, 0, 0, 205, 152, 97, 64, 11, M7 | M8, M7 },
    { 496, 0, 64, 64, 0, 416, 198, 160, 126, 320, 67, M1 | M2, R2, 63 },
    { 384, 192, 64, 64, 0, 416, 199, 128, 126, 320, 68, M1 | M2, R2, 63 },
    { 304, 192, 64, 64, 0, 432, 239, 128, 63, 320, 69, M1 | M2, R2, 63 },
    { 448, 0, 64, 63, 0, 448, 255, 32, 189, 192, 49, M4 | M5 | M6, M5 },
    { 256, 0, 64, 63, 0, 256, 255, 496, 190, 192, 50, M4 | M5 | M6, M5 },
    { 0, 63, 64, 63, 0, 0, 254, 432, 0, 0, 254, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20, L9 },
    { 432, 0, 64, 63, 0, 432, 255, 368, 189, 304, 151, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20, L9 },
    { 32, 63, 64, 63, 0, 32, 254, 176, 126, 304, 130, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 408, 189, 64, 63, 0, 368, 253, 48, 126, 192, 252, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 296, 189, 64, 63, 0, 336, 253, 400, 189, 224, 252, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 112, 189, 64, 63, 0, 240, 253, 112, 126, 240, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 192, 189, 64, 63, 0, 256, 253, 480, 110, 256, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 208, 189, 64, 63, 0, 272, 253, 464, 0, 272, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 224, 189, 64, 63, 0, 16, 252, 464, 0, 272, 253, 0, L9 },
    { 424, 189, 64, 63, 0, 384, 253, 448, 189, 256, 252, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 240, 189, 64, 63, 0, 320, 253, 144, 126, 320, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 272, 158, 96, 95, 0, 288, 253, 256, 63, 288, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 320, 158, 96, 95, 0, 304, 253, 488, 15, 304, 253, M3 | L9 | L31, L9 },
    { 344, 158, 96, 95, 0, 432, 253, 272, 158, 432, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 352, 0, 64, 63, 0, 352, 255, 352, 0, 304, 154, M3 | L9 | L6 | L31, L9 },
    { 368, 0, 64, 63, 0, 368, 255, 128, 126, 368, 255, M3 | L9 | L31, L9 },
    { 368, 189, 64, 63, 0, 352, 253, 432, 63, 352, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 384, 0, 64, 63, 0, 400, 255, 384, 0, 304, 139, M3 | L9 | L31, L9 },
    { 384, 158, 96, 95, 0, 448, 253, 296, 158, 448, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 400, 0, 64, 63, 0, 416, 255, 400, 0, 304, 138, M3 | L9 | L6 | L31, L9 },
    { 16, 63, 64, 63, 0, 16, 254, 464, 63, 208, 252, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20, L9 },
    { 416, 0, 64, 63, 0, 384, 255, 384, 189, 144, 252, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 448, 189, 64, 63, 0, 400, 253, 112, 189, 400, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 48, 63, 64, 63, 0, 224, 254, 112, 189, 400, 253, 0, L9 },
    { 464, 189, 64, 63, 0, 416, 253, 160, 126, 416, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 464, 0, 64, 63, 0, 464, 255, 208, 126, 464, 255, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31, L9 },
    { 480, 0, 64, 63, 0, 480, 255, 416, 0, 480, 255, M3 | L9, L9 },
    { 496, 0, 64, 63, 0, 496, 255, 48, 63, 288, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L9 },
    { 0, 0, 64, 63, 0, 0, 255, 0, 0, 368, 252, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L7 | L17 | L21 | L31 },
    { 0, 63, 96, 95, 0, 16, 254, 280, 63, 16, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 16, 0, 64, 63, 0, 16, 255, 16, 0, 464, 254, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L7 | L17 | L21 | L31 },
    { 24, 63, 96, 95, 0, 448, 254, 320, 63, 448, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 32, 0, 64, 63, 0, 32, 255, 32, 0, 32, 228, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L7 | L17 | L21 | L31 },
    { 48, 63, 64, 63, 0, 32, 254, 352, 0, 32, 254, L7 | L17 | L21 | L16 | L20, L7 | L17 | L21 },
    { 48, 126, 64, 63, 0, 240, 254, 208, 189, 240, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 448, 63, 64, 63, 0, 96, 254, 368, 126, 96, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 432, 0, 64, 63, 0, 496, 255, 432, 189, 384, 253, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 104, 126, 64, 63, 0, 272, 254, 400, 0, 16, 252, L7 | L17 | L21 | L16 | L20, L7 | L17 | L21 },
    { 128, 126, 64, 63, 0, 352, 254, 240, 126, 384, 173, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 144, 126, 64, 63, 0, 288, 254, 408, 126, 384, 176, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 160, 126, 64, 63, 0, 304, 254, 416, 63, 304, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 176, 126, 64, 63, 0, 320, 254, 368, 63, 320, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 192, 63, 64, 63, 0, 176, 254, 448, 63, 176, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 192, 126, 64, 63, 0, 336, 254, 496, 110, 336, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 208, 126, 64, 63, 0, 352, 254, 80, 126, 352, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 224, 126, 64, 63, 0, 368, 254, 224, 189, 368, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 240, 63, 64, 63, 0, 48, 254, 80, 63, 64, 155, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 240, 126, 64, 63, 0, 400, 254, 64, 63, 400, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 256, 63, 96, 95, 0, 480, 254, 0, 63, 480, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 280, 63, 96, 95, 0, 496, 254, 320, 158, 496, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 64, 63, 96, 95, 0, 464, 254, 384, 63, 112, 252, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 304, 63, 64, 63, 0, 64, 254, 240, 189, 64, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 320, 63, 96, 95, 0, 0, 253, 24, 63, 64, 126, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 344, 63, 96, 95, 0, 16, 253, 344, 158, 16, 253, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 368, 0, 64, 63, 0, 384, 255, 464, 189, 384, 255, L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 368, 63, 64, 63, 0, 80, 254, 192, 63, 80, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 368, 126, 64, 63, 0, 208, 253, 368, 0, 208, 253, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 384, 63, 96, 95, 0, 32, 253, 344, 63, 32, 253, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 408, 126, 64, 63, 0, 48, 253, 192, 189, 48, 253, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 416, 63, 64, 63, 0, 416, 254, 416, 0, 416, 254, L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 416, 0, 64, 63, 0, 432, 255, 224, 126, 448, 252, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 432, 63, 64, 63, 0, 384, 254, 384, 0, 384, 254, L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 88, 126, 64, 63, 0, 256, 254, 96, 126, 176, 252, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 448, 0, 64, 63, 0, 448, 255, 448, 0, 48, 254, L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 304, 126, 64, 63, 0, 432, 254, 240, 63, 416, 252, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 464, 0, 64, 63, 0, 464, 255, 128, 126, 64, 144, L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 464, 63, 64, 63, 0, 192, 254, 192, 126, 192, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 480, 0, 20, 63, 0, 368, 255, 480, 0, 384, 188, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 480, 110, 64, 63, 0, 208, 254, 304, 63, 208, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 488, 0, 64, 15, 0, 480, 255, 488, 0, 384, 171, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 488, 15, 96, 95, 0, 0, 254, 488, 15, 64, 136, L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 496, 110, 64, 63, 0, 224, 254, 416, 189, 224, 254, L9 | L7 | L17 | L21 | L6 | L16 | L20, L7 | L17 | L21 },
    { 0, 63, 64, 63, 0, 16, 254, 464, 63, 16, 225, L31 | L30, L31 },
    { 16, 63, 64, 63, 0, 32, 254, 368, 189, 32, 248, L31 | L30, L31 },
    { 32, 63, 64, 63, 0, 48, 254, 368, 0, 0, 245, L31 | L30, L31 },
    { 48, 0, 64, 63, 0, 48, 255, 48, 0, 0, 253, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 48, 63, 64, 63, 0, 64, 254, 48, 63, 32, 238, L31 | L30, L31 },
    { 64, 0, 64, 63, 0, 64, 255, 64, 0, 16, 245, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 64, 63, 64, 63, 0, 80, 254, 64, 63, 368, 253, L31 | L30, L31 },
    { 80, 0, 64, 63, 0, 80, 255, 80, 0, 0, 232, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 80, 63, 64, 63, 0, 96, 254, 448, 0, 32, 229, L9 | L31 | L30, L31 },
    { 96, 0, 64, 63, 0, 96, 255, 96, 0, 0, 240, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 112, 0, 64, 63, 0, 112, 255, 112, 0, 480, 252, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 128, 0, 64, 63, 0, 128, 255, 128, 0, 496, 240, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 144, 0, 64, 63, 0, 144, 255, 144, 0, 0, 226, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 160, 0, 64, 63, 0, 160, 255, 160, 0, 480, 245, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 176, 0, 64, 63, 0, 208, 255, 176, 0, 496, 252, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 192, 0, 64, 63, 0, 176, 255, 192, 0, 496, 248, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 208, 0, 64, 63, 0, 224, 255, 208, 0, 32, 221, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 224, 0, 64, 63, 0, 192, 255, 224, 0, 480, 238, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 240, 0, 64, 63, 0, 240, 255, 240, 0, 480, 250, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 256, 0, 64, 63, 0, 304, 255, 256, 0, 0, 233, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 272, 0, 64, 63, 0, 256, 255, 272, 0, 32, 242, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 288, 0, 64, 63, 0, 336, 255, 288, 0, 256, 222, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 304, 0, 64, 63, 0, 272, 255, 304, 0, 16, 246, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 320, 0, 64, 63, 0, 288, 255, 320, 0, 480, 244, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 336, 0, 64, 63, 0, 320, 255, 336, 0, 0, 242, M3 | L9 | L7 | L17 | L21 | L6 | L16 | L20 | L31 | L30, L9 | L31 },
    { 384, 63, 64, 63, 0, 352, 254, 208, 189, 48, 252, L31 | L30, L31 },
    { 400, 63, 64, 63, 0, 368, 254, 240, 63, 32, 252, L31 | L30, L31 },
    { 416, 0, 64, 63, 0, 496, 255, 192, 63, 432, 252, L31 | L30, L31 },
    { 432, 0, 64, 63, 0, 432, 255, 432, 0, 448, 255, L31 | L30, L31 },
    { 488, 15, 64, 63, 0, 0, 254, 240, 189, 32, 249, L31 | L30, L31 },
    { 496, 78, 64, 63, 0, 64, 253, 464, 189, 32, 223, L9 | L31 | L30, L31 }
};

/* Images that stay at their places, which are free in the blocks of more rooms, or for Turel */
static const SharedImage copies[] =
{
    { LAIR17, L31, 448, 126, 16, 63, 96, 253, 16 },     /* the emblem of dndoor (EMBLEM). The other blocks round lair9 have it, but mrlock3's: `moves` */
    { LAIR17, L31, 424, 126, 16, 63, 80, 253, 16 },
    { LAIR17, L31, 16, 158, 16, 63, 144, 253, 16 },
    { LAIR17, L31, 0, 158, 16, 63, 128, 253, 16 },
    { LAIR17, L31, 464, 126, 16, 63, 112, 253, 16 },
    { LAIR17, L31, 256, 158, 16, 63, 192, 253, 16 },
    { LAIR17, L31, 64, 158, 16, 63, 176, 253, 16 },
    { LAIR17, L31, 32, 158, 16, 63, 160, 253, 16 },
    { HUBB3, M8, 80, 0, 16, 64, 432, 230, 16 },
    { HUBB3, M8, 192, 0, 16, 64, 416, 215, 16 },
    { HUBB3, M8, 208, 0, 16, 64, 80, 227, 16 },
    { HUBB3, M8, 240, 0, 16, 64, 80, 219, 16 },
    { HUBB3, M3 | M8, 448, 0, 16, 64, 416, 210, 16 },
    { HUBB3, M8, 480, 0, 16, 64, 432, 246, 16 },
    { HUBB3, M3, 192, 64, 16, 64, 416, 214, 16 },
    { HUBB3, M8, 208, 64, 16, 64, 80, 226, 16 },
    { HUBB3, M8, 224, 64, 16, 64, 80, 222, 16 },
    { HUBB3, M8, 256, 64, 16, 64, 416, 206, 16 },
    { HUBB3, M1, 416, 64, 16, 64, 432, 255, 16 },
    { HUBB3, M8, 480, 64, 16, 64, 432, 245, 16 },
    { HUBB3, M8, 80, 128, 16, 64, 432, 247, 16 },
    { HUBB3, M8, 192, 128, 16, 64, 80, 229, 16 },
    { HUBB3, M8, 224, 128, 16, 64, 80, 221, 16 },
    { HUBB3, M8, 256, 128, 16, 64, 432, 234, 16 },
    { HUBB3, M8, 208, 192, 16, 64, 80, 224, 16 },
    { HUBB3, M8, 240, 192, 16, 64, 80, 216, 16 },
    { HUBB3, M8, 256, 192, 16, 64, 432, 233, 16 },
    { HUBB3, M8, 336, 192, 16, 64, 416, 216, 16 },
    { HUBB3, M8, 464, 192, 16, 64, 80, 230, 16 },
    { HUBB3, M8, 480, 192, 16, 64, 416, 211, 16 },
    { MRLOCK13, M6, 0, 63, 16, 63, 80, 255, 16 },     /* Turel's limbs */
    { MRLOCK13, M6, 336, 0, 16, 63, 48, 255, 16 },
    { LAIR9, M3, 16, 158, 16, 63, 144, 253, 16 },      /* mrlock3 has room for three pictures of the emblem */
    { LAIR9, M3, 256, 158, 16, 63, 192, 253, 16 },
    { LAIR9, M3, 448, 126, 16, 63, 96, 253, 16 }
};

/* Pictures that a block has no place for. Each shows the one that stands there, with that one's colours */
static const ClutCopy stand[] =
{
    { M3, 288, 254, 80, 252 },
    { M3, 320, 67, 416, 253 },
    { M3, 320, 68, 368, 255 },
    { L9, 0, 245, 208, 253 },
    { L9, 16, 225, 208, 252 },
    { L9 | L6, 16, 252, 304, 138 },
    { L9, 32, 238, 288, 254 },
    { L9, 32, 248, 304, 151 },
    { L9, 32, 249, 64, 254 },
    { L9, 32, 252, 416, 252 },
    { L9 | L6, 32, 254, 304, 154 },
    { L9, 48, 252, 240, 254 },
    { L9, 48, 254, 32, 229 },
    { L9, 64, 136, 304, 253 },
    { L9, 64, 144, 368, 255 },
    { L9, 80, 252, 288, 254 },
    { L9, 368, 253, 400, 254 },
    { L9, 384, 254, 304, 139 },
    { L9, 384, 255, 32, 223 },
    { L9, 416, 254, 480, 255 },
    { L9, 432, 252, 80, 254 },
    { L9, 448, 255, 0, 254 },
    { L7 | L17 | L21 | L6 | L16 | L20, 304, 139, 384, 254 },
    { L7 | L17 | L21 | L6 | L16 | L20, 304, 253, 64, 136 },
    { L7 | L17 | L21 | L6 | L16 | L20, 368, 255, 64, 144 },
    { L7 | L17 | L21 | L6 | L16 | L20, 480, 255, 416, 254 },
    { L7 | L17 | L21 | L16 | L20, 304, 138, 16, 252 },
    { L7 | L17 | L21 | L16 | L20, 304, 154, 32, 254 },
    { L20, 432, 255, 0, 254 },
    { L20, 496, 255, 416, 254 },
    { L31, 0, 254, 448, 255 },
    { L31, 208, 252, 16, 225 },
    { L31, 288, 254, 32, 238 },
    { L31, 304, 151, 32, 248 },
    { L31, 480, 255, 496, 255 }
};

#define EMBLEM          copies                          /* the first EMBLEM_PICTURES */
#define RIBS            moves                           /* the first one: the wall that Raziel can climb */

/* --- the puzzle --- */

/* Events of lair9. DIALS_EVENT has a variable for each solved dial. LAST_EVENT is the
 * scene for all three. It comes first in the room's list. */
#define DIALS_EVENT     2
#define LAST_EVENT      5
#define LOAD_EVENT      6
#define RUNS_ON         2       /* a variable of LAST_EVENT: the device goes on by itself */
#define CLIP_END        38      /* the last frame of the clip that a dial starts */

/* a part of the device: the event that moves it with the device, and its dial's variable */
static const struct { short event, dial; const char *name; } parts[] = { { 2, 3, "trifrcb" }, { 3, 4, "trifrcc" }, { 4, 2, "trifrcd" } };

/* The event waits for a device that does not run on. Returns LAST_EVENT's number in the event's list, or -1. */
static int until_it_runs(Drm *d, long ev)
{
    static const short endif[] = { ENDIF };
    int last = event_object(d, ev, EVENT_ID_EVENT, LAST_EVENT, hash_unit("lair9"), 0);
    const short waits[] = { VARIABLE(last, RUNS_ON), NUM(0), AND, ENDIF };
    const Edit edit = { endif, COUNT(endif), NULL, 0, waits, COUNT(waits) };

    return ((ev != 0) && edit_script(d, ev, E_CONDITIONS, 0, &edit, 1)) ? last : -1;
}

/* In the Lost Levels, two circles round the device start up to five scenes in one frame. The first
 * one saves the camera, and each of them restores it. So the camera goes back to the path of an older
 * scene, and the game crashes when that room is gone. Here only event 1 or LAST_EVENT has the camera.
 * The events of the parts only move them. 1, or 0 for another room. */
static int one_scene(Drm *d)
{
    enum { PART, DIALS, LAST, LOADED, OBJECTS };
    static const short start[] = { DO }, end[] = { DONE }, mode[] = { CAMERA(ATTR_MODE) };
    static const short timer[] = { GAME, ATTR(ATTR_TIMER) }, whole[] = { TIMER(115) };     /* as long as the other scenes */
    static const short stay[] = { DO, POSE(PART, CLIP_END, ATTR_SET), DONE };
    static const Edit longer = { timer, COUNT(timer), NULL, 0, whole, COUNT(whole) };
    long unit = hash_unit("lair9"), first = find_event(d, 1), last = find_event(d, LAST_EVENT), load = find_event(d, LOAD_EVENT);
    int runs = until_it_runs(d, last), fan = event_object(d, last, EVENT_ID_EVENT, 7, hash_unit("lair2"), 0), i;
    /* The variables come before the scene, so the events of the parts see them in the same frame. */
    const short done[] = { DO, VARIABLE(fan, 1), NUM(1), SET, VARIABLE(runs, RUNS_ON), NUM(1), SET }, old[] = { OBJ(fan) };
    const Edit before[] = { { start, COUNT(start), NULL, 0, done, COUNT(done) }, { old, COUNT(old), end, COUNT(end), NULL, 0 } };

    if ((runs < 0) || (load == 0) || !edit_script(d, last, E_ACTIONS, 1, before, COUNT(before)) || (until_it_runs(d, first) < 0) ||
        !edit_script(d, first, E_ACTIONS, 0, &longer, 1))
    {
        return 0;
    }

    for (i = 0; i < COUNT(parts); i++)
    {
        long ev = find_event(d, parts[i].event);
        const short part[] = { OBJ(room_object(d, ev, parts[i].name, 0)) };
        const Edit clip[] = { { start, COUNT(start), part, COUNT(part), start, COUNT(start) }, { mode, COUNT(mode), end, COUNT(end), NULL, 0 } };
        const int index[OBJECTS] =
        {
            room_object(d, load, parts[i].name, 0), event_object(d, load, EVENT_ID_EVENT, DIALS_EVENT, unit, 0),
            event_object(d, load, EVENT_ID_EVENT, LAST_EVENT, unit, 0), event_object(d, load, EVENT_ID_SIGNAL, -4, unit, 0)
        };
        const short loaded[] =
        {
            IF, OBJ(LOADED), ATTR(ATTR_CROSSED), END, VARIABLE(DIALS, parts[i].dial), NUM(1), AND, VARIABLE(LAST, RUNS_ON), NUM(0), AND, ENDIF
        };

        if ((until_it_runs(d, ev) < 0) || !edit_script(d, ev, E_ACTIONS, 0, clip, COUNT(clip)))
        {
            return 0;
        }

        add_action(d, load, loaded, COUNT(loaded), stay, COUNT(stay), index);
    }

    return !d->bad;
}

/* The dial's script plays a path that the Lost Levels do not have. The one of the February
 * prototype is a whole turn, so the dial needs no pose after a return. 1, or 0. */
static int turn_dial(Drm *d, Drm *february)
{
    long path = find_intro(d, "lrdial", 0) + I_PATH;

    return (ptr(d, path) == 0) && take_object(d, february, "lrdial", 0) && (ptr(d, path) != 0);
}

#define DRUM_SIDES      12      /* the most */

/* The models of the device and the dials have no collision faces, and Raziel walks through them.
 * They get those that the game's own objects for Constrict have: a closed drum round the axis.
 * In each of the `sides` directions, the widest corner up to the height `base` is one of the drum's.
 * 1, or 0 for another model. */
static int add_drum(Drm *d, int sides, int base, int top)
{
    long model = ptr(d, ptr(d, MODEL_LIST)), corners = ptr(d, model + M_VERTICES), count = g32(d, model), normals = g32(d, model + M_NUMNORMALS);
    long segment = ptr(d, model + SEGMENT_LIST) + (g32(d, model + NUM_SEGMENTS) - 1) * SIZE(Segment), info, face, normal, i, k;
    int rim[DRUM_SIDES][2] = { { 0 } };

    if ((model == 0) || (corners == 0) || (g32(d, model + NUM_SEGMENTS) < 1) || (g32(d, segment + FIELD(Segment, hInfo)) != 0))
    {
        return 0;
    }

    for (i = 0; (i < count) && !d->bad; i++)
    {
        int x = g16(d, corners + i * 8), y = g16(d, corners + i * 8 + 2);
        double turn = atan2(y, x) / (TURN * 4096) * sides;

        k = ((long)rint(turn) + sides) % sides;

        if ((g16(d, corners + i * 8 + 4) <= base) && (fabs(turn - rint(turn)) < 0.05) && (hypot(x, y) > hypot(rim[k][0], rim[k][1])))
        {
            rim[k][0] = x;
            rim[k][1] = y;
        }
    }

    corners = move_to_end(d, model + M_VERTICES, count * 8, (count + sides * 2 + 1) * 8);
    normal = move_to_end(d, model + M_NORMALS, normals * 6, (normals + sides + 1) * 6);
    info = append(d, SIZE(HInfo));
    face = append(d, sides * 3 * SIZE(HFace));
    p32(d, model, count + sides * 2 + 1);
    p32(d, model + M_NUMNORMALS, normals + sides + 1);
    p32(d, segment + FIELD(Segment, hInfo), info);
    add_reloc(d, segment + FIELD(Segment, hInfo));
    p32(d, info, sides * 3);
    p32(d, info + FIELD(HInfo, hfaceList), face);
    add_reloc(d, info + FIELD(HInfo, hfaceList));
    p16(d, corners + (count + sides * 2) * 8 + 4, top);
    p16(d, normal + (normals + sides) * 6, 2 << 13);        /* the top's */
    p16(d, normal + (normals + sides) * 6 + 4, 4096);

    for (i = 0; (i < sides) && !d->bad; i++)
    {
        int next = (i + 1) % sides, low = count + i * 2, low2 = count + next * 2;
        const double out[3] = { rim[next][1] - rim[i][1], rim[i][0] - rim[next][0], 0 };
        int packed[3], number = pack_normal(out, packed) * (normals + i);
        const short side[3][4] =
        {
            { low, low2, low2 + 1, number }, { low, low2 + 1, low + 1, number },
            { count + sides * 2, low + 1, low2 + 1, normals + sides }
        };

        if ((rim[i][0] == 0) && (rim[i][1] == 0))
        {
            return 0;
        }

        for (k = 0; k < 2; k++)
        {
            p16(d, corners + (low + k) * 8, rim[i][0]);
            p16(d, corners + (low + k) * 8 + 2, rim[i][1]);
            p16(d, corners + (low + k) * 8 + 4, k * top);
        }

        for (k = 0; k < 12; k++)
        {
            p16(d, face + (i * 3 + k / 4) * FACE_SIZE + ((k % 4 < 3) ? (k % 4) * 2 : 8), side[k / 4][k % 4]);
        }

        for (k = 0; k < 3; k++)
        {
            p16(d, normal + (normals + i) * 6 + k * 2, packed[k]);
            p16(d, face + (i * 3 + k) * SIZE(HFace) + FIELD(HFace, n0), 0x8001);    /* as all of the game's */
        }
    }

    return !d->bad;
}

/* --- all of it --- */

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    /* the arch is one plane in both rooms */
    static const short lower[3] = { -4168, -11284, -3198 }, upper[3] = { -3326, -1934, -1735 };
    Drm *d = &level[MRLOCK2], *hall = &level[MRLOCK3], *chamber = &level[LAIR9], *retail = &level[RETAIL2];
    long free;

    if (!number_trigger(d, lower, 55) || !number_trigger(hall, lower, 56) || !number_trigger(chamber, upper, 69) ||
        !link_doorway(d, 4, "mrlock1", 3) || !link_doorway(d, 55, "mrlock3", 56) || !link_doorway(hall, 56, "mrlock2", 55) ||
        !link_doorway(hall, 68, "lair9", 69) || !link_doorway(chamber, 69, "mrlock3", 68))
    {
        return "the doorways between mrlock1, mrlock2, mrlock3 and lair9 are not as expected";
    }

    if (((free = take_place(d, retail, "mrlock2", &canyon, 0, DOOR_INTROS + 1)) == 0) || !take_script(d, retail, 1) || !add_walk(d, retail) ||
        !add_door(d, free, &level[LAIR7]))
    {
        return "the contents of mrlock2 are not as expected";
    }

    balcony_guard(d, free + DOOR_INTROS * INTRO_SIZE);

    if (!sink_door(&level[LAIR7], 3) || !sink_door(&level[LAIR17], 0) || !sink_door(&level[LAIR21], 2) ||
        !rename_door(&level[DOOR]) || !fit_arch(&level[DOOR]) || !take_sounds(&level[DOOR], &level[DISC_DOOR]))
    {
        return "the doors of lair7, lair17, lair21 and mrlock2 are not as expected";
    }

    /* The device's drum goes up to the top of its column, so that Raziel cannot climb into it. */
    if (!one_scene(chamber) || !turn_dial(&level[LAIR7], &level[FEBRUARY7]) || !turn_dial(&level[LAIR17], &level[FEBRUARY17]) ||
        !turn_dial(&level[LAIR21], &level[FEBRUARY21]) || !add_drum(&level[DEVICE], 12, 386, 1745) || !add_drum(&level[DIAL], 8, 430, 430))
    {
        return "the Smokestack's device and dials are not as expected";
    }

    if (!lair9_scenes(chamber, &level[DISC_DOOR], &sounds[LAIR9], &sounds[RETAIL2]) ||
        !dial_scene(&level[LAIR7], 0, chamber, &sounds[LAIR7], &sounds[RETAIL2]) ||
        !dial_scene(&level[LAIR17], 1, chamber, &sounds[LAIR17], &sounds[RETAIL2]) ||
        !dial_scene(&level[LAIR21], 2, chamber, &sounds[LAIR21], &sounds[RETAIL2]) ||
        !take_sounds(&level[SINK_DOOR], &level[DISC_DOOR]) || !take_sounds(&level[DIAL], &level[DISC_DIAL]) ||
        !device_sounds(&level[DEVICE], &level[DISC_DIAL]))
    {
        return "the Smokestack's scenes or the sounds of the disc's doors are not as expected";
    }

    if (!morlock_caves(&level[MRLOCK1], &level[MRLOCK7], &level[MRLOCK8], &level[CITY20], &level[RETAIL1], &level[RETAIL7], &level[RETAIL8]))
    {
        return "mrlock1, mrlock7, mrlock8 or city20 is not as expected";
    }

    if (!spirit_altar(&level[MRLOCK8], &level[SUNLIGHT], &sounds[MRLOCK8], &sounds[SUNLIGHT]))
    {
        return "the altar of mrlock8 or the scene of sunrm1 is not as expected";
    }

    if (!morlock_water(&level[MRLOCK4], &sounds[MRLOCK4], &level[NIGHTA5], &sounds[NIGHTA5]))
    {
        return "the water of mrlock4 is not as expected";
    }

    room[DOOR].image = room[LAIR17].image;      /* its textures are in the block of its room */
    room[MRLOCK1].base = room[MRLOCK2].base = room[MRLOCK7].base = room[HUBB3].image;

    if (!move_images(room, DEVICE, moves, COUNT(moves)))
    {
        return "the textures are not as expected";
    }

    share_images(room, copies, COUNT(copies));
    copy_tables(room, stand, COUNT(stand));

    if (!february_pictures(room[MRLOCK4].image) || !february_pictures(room[MRLOCK5].image) || !february_pictures(room[MRLOCK6].image) ||
        !february_pictures(room[MRLOCK10].image))
    {
        return "the blocks round mrlock4 have no place for its water";
    }

    if (!lair9_doors(chamber, EMBLEM))
    {
        return "the doors of lair9 are not as expected";
    }

    if (!canyon_balcony(d, RIBS))
    {
        return "the balcony of mrlock2 is not as expected";
    }

    if ((straighten_tiles(hall, &level[FEBRUARY3]) != 78) || (straighten_tiles(&level[MRLOCK4], &level[FEBRUARY4]) != 95))
    {
        return "the tiles of mrlock3 or mrlock4 are not as expected";
    }

    return add_fireplaces(d, retail) ? NULL : "the fireplaces of mrlock2 are not as expected";
}

const Route smokestack_route =
{
    {
        { "mrlock2", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "uw" },
        { "mrlock3", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" },
        { "lair9", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "ml" },
        { "mrlock1", NULL, FEBRUARY, NEW_LEVEL | NEW_BLOCK, "uw" },
        { "mrlock7", NULL, FEBRUARY_16, NEW_LEVEL | NEW_BLOCK, "ml" },
        { "mrlock8", NULL, FEBRUARY_16, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "ml" },
        { "hubb3", NULL, NULL, NEW_LEVEL | NEW_BLOCK },       /* its entries tell where its images are */
        { "dndoor", NEW_DOOR, NULL, NEW_LEVEL },
        { "lair7", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "ml" },
        { "lair17", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "ml" },
        { "lair21", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "ml" },
        { "city20", NULL, NULL, NEW_LEVEL },
        { "mrlock4", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "ml" },
        { "mrlock5", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" },
        { "mrlock6", NULL, NULL, NEW_BLOCK },       /* it shows mrlock5 */
        { "mrlock10", NULL, NULL, NEW_BLOCK },      /* it shows mrlock4 */
        { "lair6", NULL, NULL, NEW_BLOCK },         /* these show the rooms beside them */
        { "lair16", NULL, NULL, NEW_BLOCK },
        { "lair20", NULL, NULL, NEW_BLOCK },
        { "lair31", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" },
        { "mrlock2", NULL, NULL, READ_LEVEL | READ_BLOCK | READ_SOUNDS | MOVE_PICTURES },     /* the disc's, for its fireplaces, and for their contents */
        { "mrlock1", NULL, NULL, READ_LEVEL },
        { "mrlock7", NULL, NULL, READ_LEVEL },
        { "mrlock8", NULL, NULL, READ_LEVEL },
        { "nighta5", NULL, NULL, READ_LEVEL | READ_SOUNDS },
        { "ispirit", "ispirit", NULL, READ_LEVEL },     /* the Spirit Glyph's pickup, for which the altar waits */
        { "lair7", NULL, FEBRUARY_16, READ_LEVEL },     /* these have the paths of the dials */
        { "lair17", NULL, FEBRUARY_16, READ_LEVEL },
        { "lair21", NULL, FEBRUARY_16, READ_LEVEL },
        { "cathy52", NULL, NULL, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },     /* the disc's, for its ribbed wall */
        { "lair30", NULL, NULL, NEW_BLOCK },        /* it shows lair31 */
        { "trifrca", "trifrca", NULL, NEW_LEVEL },
        { "lrdial", "lrdial", NULL, NEW_LEVEL },
        { "dndoor", "dndoor", NULL, NEW_LEVEL },
        { "mrdoora", "mrdoora", NULL, READ_LEVEL },     /* the disc's door in the canyon and its dial, for their sounds */
        { "mrdial", "mrdial", NULL, READ_LEVEL },
        { "mrlock13", NULL, NULL, READ_BLOCK },     /* it has all of Turel's pictures */
        { "mrlock3", NULL, FEBRUARY, READ_LEVEL },  /* these have whole stones */
        { "mrlock4", NULL, FEBRUARY_16, READ_LEVEL },
        { "sunrm1", NULL, NULL, READ_LEVEL | READ_SOUNDS }      /* the disc's, for the scene with its glyph */
    },
    FILES, change_rooms
};
