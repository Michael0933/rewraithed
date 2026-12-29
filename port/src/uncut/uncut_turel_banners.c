/*
 * -uncut: Turel's banners in his arena (mrlock6), and the scene where Raziel sees them.
 *
 * Raziel has a line about them that nothing plays. No build has the banners in the room, so
 * their places are the port's own.
 *
 *  - The banners are the disc's: pillars9 has one of each clan, and its third is Turel's. They
 *    hang as in the rooms of Melchiah and Dumah, one at each side: here of the ledge's door.
 *  - The scene starts and ends as a briefing of pillars9 does, with its statements. The
 *    shots between are the port's. They have the form of the disc's scenes where he walks into
 *    a room and speaks (out1, oracle10): the camera always moves. The scene plays one time, in
 *    either realm, when Raziel gets to the floor and has not met Turel.
 *
 * Called from uncut_turel_scene.c.
 */
#include <stdlib.h>

#include "uncut_script.h"
#include "uncut_turel_banners.h"

#define BANNER          "flagall"
#define TUREL_BANNER    3       /* its number in pillars9 */
#define LIGHT_GROUP     1       /* the room's group 0 has no light. Turel's scene uses this one too */

/* the room's events */
#define TUREL_EVENT     7       /* variable 0 is 1 from the start of Turel's scene */
#define BANNER_EVENT    9
#define BANNER_SCENE    -7
#define BRIEFING        -3      /* of pillars9 */

#define VOICE_BANNERS   293     /* RAZMOR20: "Though the room seemed vacant, these banners..." */

/* The shots: he walks in, and he walks on in the empty hall. The camera goes up from him to the
 * banners and comes nearer. Then he looks at them. He walks 16 in a tick, up to tick 156 */
enum { IN_TICKS = 65, HALL_TICKS = 75, RISE_TICKS = 55, NEAR_TICKS = 45, FACE_TICKS = 70, SHOTS = 4, BANNER_SHOT = 2 };

#define LINE_TICKS      5       /* of the second shot. "These banners" is 70 later, with the third one */
#define LOOK_TICKS      35      /* of the third one, when he stands */

/* the new markers: where he starts to walk and where he stops, what he looks at, and the room */
enum { STAND, GOAL, BANNERS, ROOM, MARKERS };

/* UniqueIDs. Nobody can kill these */
enum { BANNER_ID = 6830, MARKER_ID = BANNER_ID + 2, SHOT_ID = 6841 };

#define NEW_MARKER      13      /* numbers that the room does not have */
#define NEW_CAMPATH     56

/* the pit and the shelves. The ledge (1273) is over them: Turel's scene starts there */
#define ROOM_PLACE      -6800, 20250, 500
#define ROOM_HALF       3400, 3750, 700

/* He is on the shelf below the doorway he comes from, and walks along it to the ledge's door */
static const short place[MARKERS][3] = { { -9075, 22200, 957 }, { -8900, 20750, 885 }, { -9150, 19900, 3500 }, { ROOM_PLACE } };
#define STAND_ROTATION  78      /* to the place where he stops */
#define VIEW_ROTATION   173     /* degrees: the camera behind him, after the scene */

/* a camera and its target. The third shot has three keys */
static const PathKey shot[SHOTS * 2][3] =
{
    { { IN_TICKS, { -9420, 22720, 1560 } }, { 0, { -9320, 22330, 1500 } } }, { { IN_TICKS, { -8650, 21000, 1130 } }, { 0, { -8800, 20100, 1100 } } },
    { { HALL_TICKS, { -5900, 23050, 1450 } }, { 0, { -6300, 22400, 1250 } } }, { { HALL_TICKS, { -9200, 21650, 1300 } }, { 0, { -9250, 20750, 1500 } } },
    { { RISE_TICKS, { -9050, 22850, 1450 } }, { NEAR_TICKS, { -9000, 22600, 2950 } }, { 0, { -9020, 22330, 3080 } } },
    { { RISE_TICKS, { -8950, 20800, 1250 } }, { NEAR_TICKS, { -9130, 19600, 3600 } }, { 0, { -9130, 19550, 3720 } } },
    { { FACE_TICKS, { -8680, 19850, 1230 } }, { 0, { -8770, 20120, 1200 } } }, { { FACE_TICKS, { -8900, 20750, 1290 } }, { 0, { -8900, 20750, 1310 } } }
};

static void hang_banners(Drm *d)
{
    static const short rotation[] = { -1923, -1741 };
    int i;

    for (i = 0; i < COUNT(rotation); i++)
    {
        long it = intro_of(d, BANNER_ID + i);

        p16(d, it + I_TURN, rotation[i]);
        p16(d, it + I_LIGHT, LIGHT_GROUP);
    }
}

/* 1, or 0 for a briefing of pillars9 that is not as expected */
static int add_banner_scene(Drm *d, Drm *pillars)
{
    enum { SELF, TUREL, HALL, SCENE };
    enum { SHOT = ROOM };       /* after the markers that the scene uses */
    static const short sees_them[] =
    {
        IF, VARIABLE(SELF, 0), NUM(0), AND, VARIABLE(TUREL, 0), NUM(0), AND,
        OBJ(HALL), ATTR(ATTR_POSITION), ATTR(ATTR_BOX), ROOM_HALF, PLAYER, ATTR(ATTR_POSITION), AND, ENDIF
    };
    static const short starts[] = { DO, VARIABLE(SELF, 0), NUM(1), SET, CALL(SCENE), DONE };
    static const Part part[] =
    {
        { EVENT_ID_INSTANCE, "marker", 15, STAND, 0 }, { EVENT_ID_INSTANCE, "campath", 22, SHOT, 0 }, { EVENT_ID_INSTANCE, "campath", 23, SHOT + 1, 0 }
    };
    static const short start[] = { DO };
    static const short shots[] =
    {
        PLAYER, ATTR(ATTR_MOVETOPOS), OBJ(GOAL), ATTR(ATTR_POSITION), SET,
        TIMER(IN_TICKS),
        /* the cut hides that he goes back and still walks, as in pillars9 */
        PLAYER, ATTR(ATTR_SETPOSITION), OBJ(STAND), ATTR(ATTR_POSITION), SET, PLAYER, ATTR(ATTR_MOVETOPOS), OBJ(GOAL), ATTR(ATTR_POSITION), SET,
        CAMERA_PATH(SHOT + 2), CAMERA_TARGET(SHOT + 3), CAMERA_START,
        TIMER(LINE_TICKS),
        VOICE(VOICE_BANNERS),
        TIMER(HALL_TICKS - LINE_TICKS),
        CAMERA_PATH(SHOT + 4), CAMERA_TARGET(SHOT + 5), CAMERA_START,
        TIMER(LOOK_TICKS),
        PLAYER, ATTR(ATTR_LOOKAT), OBJ(BANNERS), ATTR(ATTR_POSITION), SET,
        TIMER(RISE_TICKS + NEAR_TICKS - LOOK_TICKS),
        CAMERA_PATH(SHOT + 6), CAMERA_TARGET(SHOT + 7), CAMERA_START,
        TIMER(FACE_TICKS)       /* the line ends 40 ticks before that */
    };
    static const short view[] = { CAMERA(ATTR_ROTATION), NUM(VIEW_ROTATION), SET };
    static const short end[] = { DONE };
    static const Piece piece[] =
    {
        /* Raziel stops and stands on his marker, and the first shot starts */
        { OWN(start), 1, ATTR_STOPCONTROL, 11, ATTR_MODE },
        { OWN(shots), 21, ATTR_SMOOTH, 22, ATTR_RESTOREMODE },
        /* he looks ahead again and gets control */
        { OWN(view), 23, ATTR_TIMER, 27, ATTR_STARTCONTROL },
        { OWN(end), 0, 0, 0, 0 }
    };
    const long unit = g32(d, L_UNIT_ID), trigger = add_event(d, BANNER_EVENT), show = add_event(d, BANNER_SCENE);
    const int trigger_index[] =
    {
        event_object(d, trigger, EVENT_ID_EVENT, BANNER_EVENT, unit, 0), event_object(d, trigger, EVENT_ID_EVENT, TUREL_EVENT, unit, 0),
        object_by_id(d, trigger, MARKER_ID + ROOM), event_object(d, trigger, EVENT_ID_EVENT, BANNER_SCENE, unit, 0)
    };
    int index[SHOT + SHOTS * 2], n = 0, i, added;
    short *w;

    for (i = 0; i < SHOT; i++)
    {
        index[i] = object_by_id(d, show, MARKER_ID + i);
    }

    for (i = 0; i < SHOTS * 2; i++)
    {
        index[SHOT + i] = object_by_id(d, show, SHOT_ID + i);
    }

    add_action(d, trigger, sees_them, COUNT(sees_them), starts, COUNT(starts), trigger_index);
    w = disc_words(pillars, BRIEFING, E_ACTIONS, 0, part, COUNT(part), index, &n);
    added = add_pieces(d, show, w, n, piece, COUNT(piece), index);
    free(w);

    return added;
}

int uncut_turel_banners(Drm *d, Drm *pillars)
{
    static const short origin[3];
    /* At the two sides of the ledge's door, over the lamps and between them. First the north one.
     * The pole ends in the wall. A banner is from 100 under its place to 1300 over it */
    static const ObjectCopy banner[] =
    {
        { BANNER, TUREL_BANNER, 1, BANNER_ID, { -9389, 20297, 3050 } }, { BANNER, TUREL_BANNER, 2, BANNER_ID + 1, { -8841, 18689, 3050 } }
    };
    long it;
    int i;

    add_object_name(d, BANNER);

    if ((find_event(d, TUREL_EVENT) == 0) || !copy_objects(d, pillars, banner, COUNT(banner), NULL))
    {
        return 0;
    }

    hang_banners(d);
    it = g32(d, T(d) + T_NUMINTROS) * INTRO_SIZE;
    it += grow_intros(d, MARKERS + SHOTS * 2);

    for (i = 0; i < MARKERS; i++, it += INTRO_SIZE)
    {
        put_intro(d, it, "marker", NEW_MARKER + i, MARKER_ID + i, place[i]);
    }

    p16(d, intro_of(d, MARKER_ID + STAND) + I_TURN, STAND_ROTATION);

    for (i = 0; i < SHOTS * 2; i++, it += INTRO_SIZE)
    {
        put_camera(d, it, NEW_CAMPATH + i, SHOT_ID + i, origin, shot[i], (i / 2 == BANNER_SHOT) ? 3 : 2);
    }

    return add_banner_scene(d, pillars) && !d->bad;
}
