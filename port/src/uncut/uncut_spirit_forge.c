/*
 * -uncut: the Spirit Forge in the Human Citadel. The retail disc has a plain
 * hall in its place (city4). This file writes into a copy of the forge's room
 * from the Lost Levels:
 *
 *  - Its doorway has no signal and no portal there. It leads to city3 again,
 *    whose doorway is still in its place.
 *  - The scene's place and cameras are new. The room has them far outside, so the
 *    scene could not start.
 *  - The bowl is smaller. The retail game made the one of the Fire Forge smaller too.
 *    Raziel stands on the forge's step, as near as there, and the point of his blade
 *    goes just past the middle of the bowl.
 *  - The step's side is a slope that Raziel can walk up.
 *  - The hall's floor ends at the step, and the step's top at the bowl. Else the floor
 *    shows through the step, and Raziel walks through the bowl.
 *  - The scene starts as the Water Forge's and the Sunlight Forge's do. Raziel
 *    needs the Soul Reaver and the material realm. He stands at the forge and
 *    presses the action button. The scene has their voice, and gives the Spirit
 *    Reaver (uncut_content.c).
 *  - First he sacrifices one of the hall's hunters at the forge
 *    (uncut_sacrifice.c). It kneels and prays, dies as by the Spirit Glyph, and its
 *    soul waits in the bowl. In the forge's scene the soul flies into the blade,
 *    and Raziel looks at the blade as in the Fire Forge.
 *  - The hall's enemies, portal and energy upgrade with its scene come from the
 *    disc's city4. The Fire Forge's health recharger is there too.
 *  - Both rooms show each other's textures (uncut_textures.c).
 *
 * Called from uncut_routes.c.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_forges.h"
#include "uncut_routes.h"
#include "uncut_sacrifice.h"
#include "uncut_script.h"
#include "uncut_spirit.h"

enum { CITY4, CITY3, DISC, FIRE_FORGE, FILES };

#define FIRST_ID        6637    /* UniqueIDs (lost_levels.c, NEW_UNIQUE_ID): the Lost Levels' six objects, then the recharger */
#define OWN_OBJECTS     6
#define SOUL_ID         6647
#define PLACE_ID        7440    /* the places of the hunter and of Raziel, then three cameras with their targets */
#define DOORWAY         9
#define ABILITY         16      /* the Spirit Reaver's */
#define UPGRADE_EVENT   2       /* the event of the upgrade's scene. The disc has it as event 1 */
#define VOICES_UNIT     -9233   /* its event 1 remembers which lines Raziel said */
#define HUNTERS         2
#define PRAY_TIME       75
#define DEATH_TIME      55      /* the hunter falls in 20, and lies there */
#define PLUNGE_TIME     30      /* from the start of Raziel's clip until the blade is in the bowl */

/* An object that joins the room. `at` is its place on the forge's floor, or 0
 * for the disc's place. */
typedef struct
{
    short file;
    const char *name;
    short num;
    short at[3];
} Guest;

/* The disc's flames stay away: they burn on brackets that this room does not have. */
static const Guest guests[] =
{
    { FIRE_FORGE, "healthr", 1, { -11250, 15000, -1273 } },
    { DISC, "portal", 1, { 0 } }, { DISC, "sluagh", 1, { 0 } }, { DISC, "sluagh", 2, { -9300, 16529, -1193 } }, { DISC, "sluagh", 3, { 0 } },
    { DISC, "hunter", 1, { 0 } }, { DISC, "hunter", 2, { 0 } }, { DISC, "eaggotu", 0, { 0 } }, { DISC, "marker", 2, { 0 } },
    { DISC, "campath", 5, { 0 } }, { DISC, "campath", 6, { 0 } }
};

static const char *const guest_objects[] = { "eaggotu", "fthrow", "healthr", "hunter", "portal", "sluagh", "soul" };

static int add_guests(Drm *level)
{
    Drm *d = &level[CITY4];
    long it = g32(d, T(d) + T_NUMINTROS) * INTRO_SIZE;
    int i;

    it += grow_intros(d, COUNT(guests));

    for (i = 0; i < COUNT(guests); i++, it += INTRO_SIZE)
    {
        const Guest *g = &guests[i];

        if (!copy_object(d, it, &level[g->file], g->name, g->num, g->at))
        {
            return 0;
        }

        if (g->file != DISC)        /* the Fire Forge has the recharger's ID */
        {
            p32(d, it + I_ID, FIRST_ID + OWN_OBJECTS);
        }
    }

    for (i = 0; i < COUNT(guest_objects); i++)
    {
        add_object_name(d, guest_objects[i]);
    }

    return !d->bad;
}

/* campaths. The disc's 5 and 6 come with the energy upgrade */
enum { FORGE_CAMERA = 1, FORGE_TARGET, BLADE_CAMERA, BLADE_TARGET, HUNTER_CAMERA = 7, HUNTER_TARGET, SOUL_CAMERA, SOUL_TARGET };
enum { HUNTER_PLACE = 3, RAZIEL_PLACE };       /* markers */

/* The middle of the bowl's floor. The scene's places are from here. The bowl's rim is at 185. */
static const short bowl[3] = { -10218, 21842, -1110 };

#define BOWL_CORNERS    48      /* four rings of twelve */

/* 1, or 0 for a room without the bowl */
static int fit_bowl(Drm *d)
{
    static const short near[2] = { 280, -1110 }, far[2] = { 540, -925 };        /* its foot and its rim. The step and the claws stay */

    return pull_ring(d, bowl, near, far, BOWL_PERCENT) >= BOWL_CORNERS;
}

/* The floor goes from -1277 up to -1267 at the steps. The foot of the step is up to 20 over it. Now it
 * goes on into the floor. */
#define FLOOR           -1272
#define FOOT            -1282
#define STEP_TOP        -1105
#define IN_BOWL         -1111   /* the bowl's own floor, just under its side */

/* The hall's floor ends at the step, and the step's top at the bowl, which gets a floor of its own.
 * Else Raziel walks on through the stone, on the same tile. The new tiles do not bend in the spectral
 * realm. So the step and the bowl do not bend either. `scratch` is a room that nobody needs any more.
 * 1, or 0 */
static int fit_floors(Drm *d, Drm *scratch)
{
    /* Raziel slides down from 45 degrees on, and the step's side is nearly upright. So its rings of corners
     * go in or out: the edge of its top, the middle, and the foot. In front there is room up to the stairs. */
    static const struct { short near[2], far[2], percent; } ring[] =
    {
        { { 580, STEP_TOP }, { 760, STEP_TOP }, 95 }, { { 600, -1185 }, { 770, -1185 }, 106 }, { { 680, FOOT }, { 880, FOOT }, 112 }
    };
    static const int low[3] = { -11140, 21140, -1262 }, high[3] = { -9300, 22720, -920 };      /* the step and the bowl */
    long corner = ptr(d, T(d) + T_VERTICES), v;
    short in[OUTLINE_CORNERS + 1][2], round[OUTLINE_CORNERS + 1][2], step[OUTLINE_CORNERS + 1][2];
    int corners[3], i;

    hold_corners(d, low, high);

    for (v = 0; v < g32(d, T(d) + T_NUMVERTICES); v++, corner += VERTEX_SIZE)
    {
        int at[3];
        double r;

        read_place(d, corner, at);
        r = hypot(at[0] - bowl[0], at[1] - bowl[1]);

        if ((at[2] >= -1262) && (at[2] <= -1240) && (r >= 680) && (r <= 880))
        {
            p16(d, corner + 4, FOOT);
        }
    }

    for (i = 0; i < COUNT(ring); i++)
    {
        pull_ring(d, bowl, ring[i].near, ring[i].far, ring[i].percent);
    }

    corners[0] = find_outline(d, bowl, bowl[2], 250, 1.04, in);
    corners[1] = find_outline(d, bowl, bowl[2], 400, 0.99, round);
    corners[2] = find_outline(d, bowl, FOOT, 1000, 0.99, step);

    return copy_floor(d, scratch, in, corners[0], STEP_TOP, IN_BOWL) &&
        cut_floor(d, scratch, round, corners[1], STEP_TOP) && cut_floor(d, scratch, step, corners[2], FLOOR);
}

/* The soul, the markers, and the cameras with their targets. An `id` of 0 is the room's own object,
 * which moves. Only a camera has a path, and so frames. */
static const struct { const char *name; short num; long id; PathKey key[2]; } places[] =
{
    { "marker", 1, 0, { { 0, { 0, -662, -90 } } } },        /* near enough from the steps and from the bowl. The hunter comes here too */
    { "campath", FORGE_CAMERA, 0, { { 170, { -1022, -1162, 1170 } }, { 0, { -742, -1202, 1070 } } } },
    { "campath", FORGE_TARGET, 0, STILL(3, -202, 180) },
    { "soul", 1, SOUL_ID, { { 0, { 0, 0, 140 } } } },
    { "marker", HUNTER_PLACE, PLACE_ID, { { 0, { 0, -882, -247 } } } },
    { "marker", RAZIEL_PLACE, PLACE_ID + 1, { { 0, { 17, -442, 5 } } } },
    { "campath", BLADE_CAMERA, PLACE_ID + 2, { { 130, { -1002, -62, 550 } }, { 0, { -932, -592, 510 } } } },
    { "campath", BLADE_TARGET, PLACE_ID + 3, STILL(13, -362, 350) },
    { "campath", HUNTER_CAMERA, PLACE_ID + 4, { { 170, { -912, -612, 210 } }, { 0, { -862, -982, 130 } } } },
    { "campath", HUNTER_TARGET, PLACE_ID + 5, STILL(-12, -952, -80) },
    { "campath", SOUL_CAMERA, PLACE_ID + 6, { { 75, { -802, -1142, 880 } }, { 0, { -682, -1082, 820 } } } },
    { "campath", SOUL_TARGET, PLACE_ID + 7, STILL(3, -142, 110) }
};

#define OWN_PLACES      3

static int place_scene(Drm *d)
{
    long it = g32(d, T(d) + T_NUMINTROS) * INTRO_SIZE;
    int i;

    it += grow_intros(d, COUNT(places) - OWN_PLACES);

    for (i = 0; i < COUNT(places); i++)
    {
        const PathKey *key = places[i].key;
        const short at[3] = { bowl[0] + key->at[0], bowl[1] + key->at[1], bowl[2] + key->at[2] };
        const long own = (places[i].id == 0) ? find_intro(d, places[i].name, places[i].num) : it;
        long id = places[i].id;

        if (own == 0)
        {
            return 0;
        }

        if (id == 0)
        {
            id = g32(d, own + I_ID);
        }
        else
        {
            it += INTRO_SIZE;
        }

        if (key->frames != 0)
        {
            put_camera(d, own, places[i].num, id, bowl, key, 2);
        }
        else
        {
            put_intro(d, own, places[i].name, places[i].num, id, at);
            p16(d, own + I_TURN, 2048);
        }
    }

    return !d->bad;
}

/* a clip of the Fire Forge's host object, in a loop */
#define HOST_LOOP(o, n) \
    PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_INTERPFRAMES), NUM(7), SET, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE), OBJ(o), SET, \
    PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(n), SET, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAYLOOP), END

/* The forge's scene (event -1) from the strike to its last wait: the blade takes the soul in the bowl
 * and the element. Then Raziel holds it up and looks at it. */
static int show_forging(Drm *d)
{
    long plays = find_event(d, -1);
    const short soul = room_object(d, plays, "soul", 1), host = room_object(d, plays, "hostfor", 0);
    const short path = room_object(d, plays, "campath", BLADE_CAMERA), target = room_object(d, plays, "campath", BLADE_TARGET);
    const short place = room_object(d, plays, "marker", RAZIEL_PLACE);
    static const short put[] = { PLAYER, ATTR(ATTR_SETPOSITION) };
    const short on_step[] = { PLAYER, ATTR(ATTR_SETPOSITION), OBJ(place), ATTR(ATTR_POSITION), SET };
    static const short strikes[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END }, line[] = { GAME, ATTR(ATTR_WAITFORVOICEDONE), END };
    const short forging[] =
    {
        PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END, TIMER(PLUNGE_TIME),
        OBJ(soul), ATTR(ATTR_DESTROY), NUM(SPIRIT_TO_BLADE), SET, MUSIC_SOLVED, TIMER(15),
        PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(ABILITY), SET, TIMER(30),
        HOST_LOOP(host, 1), TIMER(20),
        CAMERA_PATH(path), CAMERA_TARGET(target), CAMERA_START, HOST_LOOP(host, 2), TIMER(70),
        HOST_LOOP(host, 1), TIMER(20)
    };
    const Edit edit[] = { SWAP(put, on_step), SWAP_TO(strikes, line, forging) };

    return edit_script(d, plays, E_ACTIONS, 0, edit, COUNT(edit));
}

/* The sacrifice, in the event that starts the forge's scene (1). What the soul hears, it hears
 * in each frame. The room has no signal for its load, and there is no soul yet then. */
static int add_sacrifice(Drm *d)
{
    enum { OWN, SOUL, PLACE, PATH, TARGET, SOUL_PATH, SOUL_LOOK, HUNTER, PARTS };
    static const short none[] = { IF, VARIABLE(OWN, PLACE_SOUL), NUM(0), AND, ENDIF };
    static const short waits[] = { IF, VARIABLE(OWN, PLACE_SOUL), NUM(1), AND, VARIABLE(OWN, PLACE_DONE), NUM(0), AND, ENDIF };
    static const short used[] = { IF, VARIABLE(OWN, PLACE_DONE), NUM(1), AND, ENDIF };
    static const short hide[] = { DO, OBJ(SOUL), ATTR(ATTR_HIDE), NUM(1), SET, DONE };
    static const short show[] = { DO, OBJ(SOUL), ATTR(ATTR_DESTROY), NUM(SPIRIT_WAITS), SET, DONE };
    static const short gone[] = { DO, OBJ(SOUL), ATTR(ATTR_DESTROY), NUM(SPIRIT_GONE), SET, DONE };
    static const short scene[] =
    {
        /* Raziel first: the hunter that he leaves is free again (port_uncut_cutscene) */
        DO, PLAYER, ATTR(ATTR_STOPCONTROL), END, GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END,
        CAMERA_PATH(PATH), GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END, CAMERA_TARGET(TARGET), CAMERA_START,
        OBJ(HUNTER), ATTR(ATTR_SETPOSITION), OBJ(PLACE), ATTR(ATTR_POSITION), SET, OBJ(HUNTER), ATTR(ATTR_SETROTATION), OBJ(PLACE), ATTR(ATTR_ROTATION), SET,
        OBJ(HUNTER), ATTR(ATTR_DESTROY), NUM(SPIRIT_PRAYS), SET, TIMER(PRAY_TIME),
        OBJ(HUNTER), ATTR(ATTR_DESTROY), NUM(SPIRIT_DEATH), SET, TIMER(DEATH_TIME),
        CAMERA_PATH(SOUL_PATH), CAMERA_TARGET(SOUL_LOOK), CAMERA_START, TIMER(10),
        OBJ(SOUL), ATTR(ATTR_UNHIDE), NUM(1), SET, VARIABLE(OWN, PLACE_SOUL), NUM(1), SET, TIMER(50),
        GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, CAMERA(ATTR_RESTOREMODE), END,
        PLAYER, ATTR(ATTR_STARTCONTROL), END, GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, DONE
    };
    static const short end[] = { ENDIF };
    long ev = find_event(d, 1);
    int index[PARTS], i;

    index[OWN] = event_object(d, ev, EVENT_ID_EVENT, 1, g32(d, L_UNIT_ID), 0);
    index[SOUL] = room_object(d, ev, "soul", 1);
    index[PLACE] = room_object(d, ev, "marker", HUNTER_PLACE);
    index[PATH] = room_object(d, ev, "campath", HUNTER_CAMERA);
    index[TARGET] = room_object(d, ev, "campath", HUNTER_TARGET);
    index[SOUL_PATH] = room_object(d, ev, "campath", SOUL_CAMERA);
    index[SOUL_LOOK] = room_object(d, ev, "campath", SOUL_TARGET);

    {
        const short with_soul[] = { VARIABLE((short)index[OWN], PLACE_SOUL), NUM(1), AND, ENDIF };
        const Edit condition = SWAP(end, with_soul);

        if (!edit_script(d, ev, E_CONDITIONS, 0, &condition, 1))
        {
            return 0;
        }
    }

    add_action(d, ev, none, COUNT(none), hide, COUNT(hide), index);
    add_action(d, ev, waits, COUNT(waits), show, COUNT(show), index);
    add_action(d, ev, used, COUNT(used), gone, COUNT(gone), index);        /* used when its soul could not fly: each load has the soul again */

    for (i = 1; i <= HUNTERS; i++)
    {
        const short pressed[] =
        {
            IF, VARIABLE(OWN, PLACE_VICTIM), NUM((short)VICTIM(i)), AND, VARIABLE(OWN, PLACE_SOUL), NUM(0), AND, VARIABLE(OWN, PLACE_DONE), NUM(0), AND, ENDIF
        };

        index[HUNTER] = room_object(d, ev, "hunter", i);
        add_action(d, ev, pressed, COUNT(pressed), scene, COUNT(scene), index);
    }

    return !d->bad;
}

/* the disc's scene of the first energy upgrade */
static int add_upgrade_scene(Drm *d, Drm *disc)
{
    static const Part part[] =
    {
        { EVENT_ID_EVENT, NULL, 1, 0, VOICES_UNIT }, { EVENT_ID_INSTANCE, "eaggotu", 0, 1 }, { EVENT_ID_INSTANCE, "marker", 2, 2 },
        { EVENT_ID_INSTANCE, "campath", 5, 3 }, { EVENT_ID_INSTANCE, "campath", 6, 4 }
    };
    int index[COUNT(part)];
    long ev = add_part_event(d, UPGRADE_EVENT, part, COUNT(part), index);

    return (ev != 0) && add_disc_scene(d, ev, disc, 1, 0, part, COUNT(part), index, NULL, 0) && !d->bad;
}

/* --- textures --- */

#define C4              (1 << CITY4)
#define C3              (1 << CITY3)

/* The forge's images get 16 colours. Their new places are free in both blocks. */
static const ImageMove moves[] =
{
    { 16, 0, 64, 63, 1, 256, 253, 0, 63, 224, 252, C3 | C4, C4 },
    { 48, 0, 64, 63, 1, 256, 253, 352, 63, 128, 252, C3 | C4, C4 },
    { 80, 0, 64, 63, 1, 256, 253, 304, 0, 224, 253, C3 | C4, C4 },
    { 112, 0, 64, 15, 1, 32, 255, 384, 63, 240, 254, C3 | C4, C4 },
    { 152, 0, 64, 127, 1, 32, 255, 160, 0, 240, 253, C3 | C4, C4 },
    { 184, 0, 64, 127, 1, 256, 251, 320, 126, 416, 252, C3 | C4, C4 },
    { 216, 0, 64, 127, 1, 32, 255, 272, 0, 272, 252, C3 | C4, C4 },
    { 248, 0, 64, 127, 1, 0, 254, 336, 0, 240, 252, C3 | C4, C4 },
    { 280, 0, 64, 127, 1, 256, 251, 432, 0, 480, 254, C3 | C4, C4 },
    { 312, 0, 128, 63, 1, 256, 251, 128, 189, 384, 252, C3 | C4, C4 },
    { 376, 0, 64, 63, 1, 0, 253, 368, 126, 160, 252, C3 | C4, C4 },
    { 408, 0, 64, 63, 1, 256, 253, 288, 0, 176, 252, C3 | C4, C4 },
    { 440, 0, 64, 63, 1, 256, 253, 352, 0, 416, 255, C3 | C4, C4 },
    { 472, 0, 64, 63, 1, 256, 253, 272, 189, 480, 255, C3 | C4, C4 },
    { 112, 15, 64, 63, 1, 256, 253, 16, 0, 496, 252, C3 | C4, C4 },
    { 0, 63, 64, 63, 1, 0, 254, 368, 189, 320, 253, C3 | C4, C4 },
    { 32, 63, 64, 63, 1, 256, 251, 32, 0, 128, 253, C3 | C4, C4 },
    { 64, 63, 64, 63, 1, 256, 253, 256, 63, 144, 252, C3 | C4, C4 },
    { 312, 63, 64, 63, 1, 0, 252, 224, 0, 256, 252, C3 | C4, C4 },
    { 344, 63, 64, 63, 1, 256, 253, 384, 0, 400, 252, C3 | C4, C4 },
    { 376, 63, 64, 63, 1, 256, 253, 240, 0, 496, 253, C3 | C4, C4 },
    { 408, 63, 64, 63, 1, 256, 253, 256, 0, 384, 253, C3 | C4, C4 }
};

/* city3's images stay, and are in the forge's block too */
static const SharedImage copies[] =
{
    { CITY3, C4, 48, 0, 16, 64, 432, 254, 16 },
    { CITY3, C4, 368, 0, 16, 64, 80, 218, 16 },
    { CITY3, C4, 192, 128, 16, 64, 416, 206, 16 },
    { CITY3, C4, 464, 128, 16, 64, 80, 216, 16 },
    { CITY3, C4, 352, 192, 16, 64, 80, 217, 16 },
    { CITY3, C4, 464, 192, 16, 64, 416, 207, 16 }
};

/* NULL, or what is not as expected */
static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    static const short corner[3] = { -8959, 8960, 1279 };
    Drm *d = &level[CITY4];

    (void)sounds;

    if (!number_trigger(d, corner, DOORWAY) || !link_doorway(d, DOORWAY, "city3", 10))
    {
        return "the doorway of city4 is not as expected";
    }

    if ((g32(d, T(d) + T_NUMINTROS) != OWN_OBJECTS) || !renumber_intros(d, FIRST_ID) || !fit_bowl(d) || !place_scene(d) || !add_guests(level))
    {
        return "the contents of city4 are not as expected";
    }

    if (!fit_forge_scene(d, ABILITY) || !widen_forge_place(d) || !show_forging(d) || !add_sacrifice(d) || !add_upgrade_scene(d, &level[DISC]))
    {
        return "the scenes of city4 are not as expected";
    }

    if (!move_images(room, FILES, moves, COUNT(moves)))
    {
        return "the textures of city4 are not as expected";
    }

    if (!fit_floors(d, &level[DISC]))
    {
        return "the floor of city4 is not as expected";
    }

    share_images(room, copies, COUNT(copies));

    return NULL;
}

const Route spirit_forge_route =
{
    {
        { "city4", NULL, LOST, NEW_LEVEL | NEW_BLOCK },
        { "city3", NULL, NULL, READ_LEVEL | NEW_BLOCK },
        { "city4", NULL, NULL, READ_LEVEL },
        { "aluka47", NULL, NULL, READ_LEVEL }
    },
    FILES, change_rooms
};
