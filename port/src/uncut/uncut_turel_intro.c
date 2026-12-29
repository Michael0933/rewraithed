/*
 * -uncut: what the scene that brings Turel into his arena (mrlock6) gets.
 *
 * The scene is the Lost Levels' own, in three events that call each other. This file has the
 * changes of their scripts:
 *
 *  - Event -1 starts with the "solved" flag, which starts his theme (uncut_boss_music.c).
 *    Zephon's scene has it at the same place.
 *  - Event -3: his gate has sounds. The Lost Levels' script opens it a little, shuts it behind
 *    the camera's back and opens it again. Here it opens in one move, which goes on while the
 *    camera is on Raziel, and it shuts in one move (uncut_turel_gate.c). Turel says a line when he
 *    stands in it.
 *  - Event -2 ends with a camera that shows him. He gets down on all fours before that.
 *  - He stands and breathes between his walks (uncut_turel_stand.c), or he would be on the last
 *    key of his walk for half a minute.
 *
 * His steps are sounds of his clip (uncut_turel_scene.c).
 * Called from uncut_turel_scene.c.
 */
#include "uncut_script.h"
#include "uncut_turel_end.h"        /* the UniqueIDs */
#include "uncut_turel_gate.h"
#include "uncut_turel_intro.h"
#include "uncut_turel_stand.h"

#define VOICE_LEAVING   187     /* MCLMOR20: "Leaving so soon, brother?" */

/* The camera of the fight, from behind Raziel on the ledge to Turel in the pit.
 * It is over Raziel, or the ledge hides the pit. Zephon's scene ends in the same way. */
#define FIGHT_DISTANCE  2400
#define FIGHT_TILT      30      /* degrees down */
#define FIGHT_ROTATION  72      /* Raziel's own, as marker#3 has it */

#define STOP_RAZIEL     PLAYER, ATTR(ATTR_STOPCONTROL)
#define CAMERA_BACK     CAMERA(ATTR_RESTOREMODE), END

/* Turel in the lists of the two events, the two leaves of his gate, and the objects that event
 * -3 gets. The Lost Levels' has 33 */
enum { GATE_TUREL = 1, TALK_TUREL = 6, LEAF = 7, ROCK = 33, STONE };

#define STANCE          6       /* his row for the fight, on all fours */
#define WALK_TICKS      63      /* his upright walk, one time */
#define STANCE_TICKS    50      /* and 10 more for the camera: 2 seconds before the fight */

/* The sounds of `rock` (skinnr1's marker): 2 is a crack, and 3 is a block that lands */
#define CRACK           SOUND(ROCK, 2, ATTR_START), END
#define SLAM            SOUND(ROCK, 3, ATTR_START), END

/* Those of `stone` (cathy36's marker) are one sound at three pitches: 0 has 62 ticks, 1 has 69 and
 * 2 has 87. A sound that still plays does not start again, so it stops first. */
#define QUIET(n)        SOUND(STONE, n, ATTR_STOP), END
#define SLIDE(n)        QUIET(n), SOUND(STONE, n, ATTR_START), END

/* A leaf goes to a frame of its path (GATE_*), or is there at once */
#define LEAF_TO(n, frame)   OBJ(LEAF + (n)), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(frame), SET
#define LEAF_AT(n, frame)   OBJ(LEAF + (n)), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(frame), SET

/* The shot over his shoulder to Raziel. When he stands, his hand is in front of Raziel there, so
 * the camera and its target go to the right. No other shot uses the two */
#define SHOULDER_CAMERA 39      /* campath, and the next one is its target */
#define SHOULDER_X      -70
#define SHOULDER_Y      145

static int move_path(Drm *d, int num)
{
    const long path = intro_path(d, "campath", num);
    long key = (path != 0) ? ptr(d, path) : 0;
    int keys = (key != 0) ? g16(d, path + SPLINE_COUNT) : 0;

    for (; (keys > 0) && !d->bad; keys--, key += KEY_SIZE)
    {
        p16(d, key + KEY_AT, g16(d, key + KEY_AT) + SHOULDER_X);
        p16(d, key + KEY_AT + 2, g16(d, key + KEY_AT + 2) + SHOULDER_Y);
    }

    return (key != 0) && !d->bad;
}

static int edit_scene(Drm *d, int number, const Edit *edit, int edits)
{
    long ev = find_event(d, number);

    return (ev != 0) && edit_script(d, ev, E_ACTIONS, 0, edit, edits);
}

int uncut_turel_intro(Drm *d)
{
    static const short stop[] = { STOP_RAZIEL };
    static const short theme[] = { GAME, ATTR(ATTR_SETMUSICMODIFIER), NUM(13), SET, STOP_RAZIEL, END };
    static const Edit start[] = { SWAP(stop, theme) };

    /* A tick ends with a timer, so what a tick gets goes before its timer. The shots keep their
     * times: 90 ticks for the gate, then 60 each for Raziel, Turel and Raziel again. The gate
     * opens from the blow to 20 ticks into the last one, and shuts in 150 ticks.
     *
     * A slide always plays while the gate moves. The slides and their ticks:
     *  - it opens: 0 and 2 at 0, 1 at 75, 0 at 115, 2 at 135, 1 at 195. All end at 215
     *  - it shuts: 1 and 2 at 0, 0 and 1 at 70, 2 at 110. The slam is at 150 */
    static const short t90[] = { TIMER(90) }, t80[] = { TIMER(80) }, t70[] = { TIMER(70) }, t60[] = { TIMER(60) }, t40[] = { TIMER(40) }, t30[] = { TIMER(30) }, t20[] = { TIMER(20) };
    static const short camera[] = { CAMERA(ATTR_SMOOTH) }, raziel[] = { PLAYER, ATTR(ATTR_SETPOSITION) };
    static const short held[] = { OBJ(GATE_TUREL), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(11) };
    /* the first leaf, and the other one is beside it */
    static const short to_0[] = { LEAF_TO(0, 0) }, to_30[] = { LEAF_TO(0, 30) }, to_60[] = { LEAF_TO(0, 60) }, to_150[] = { LEAF_TO(0, GATE_WIDE) };

    static const short waits[] = { ANIMATION(GATE_TUREL, UNCUT_TUREL_STAND, ATTR_PLAYLOOP) };
    static const short quiet[] = { LEAF_AT(0, GATE_SHUT), LEAF_AT(1, GATE_SHUT), TIMER(90 - GATE_BLOW_TICKS) };
    static const short opens[] = { CRACK, LEAF_TO(0, GATE_OPEN), LEAF_TO(1, GATE_OPEN), SLIDE(0), SLIDE(2) }, a_gap[] = { TIMER(GATE_BLOW_TICKS) };
    static const short looks[] = { SLIDE(1), TIMER(40) }, turns[] = { SLIDE(0), TIMER(20) };
    static const short sees[] = { SLIDE(2), TIMER(60) }, is_open[] = { SLIDE(1), TIMER(20) }, stays[] = { QUIET(1), QUIET(2), TIMER(40) };
    static const short stands[] = { LEAF_AT(0, GATE_WIDE), LEAF_AT(1, GATE_WIDE), VOICE(VOICE_LEAVING), TIMER(80) };
    static const short shuts[] = { LEAF_TO(0, 0), LEAF_TO(1, 0) };
    static const short shuts_70[] = { SLIDE(1), SLIDE(2), TIMER(70) }, shuts_40[] = { SLIDE(0), SLIDE(1), TIMER(40) };
    static const short shuts_90[] =
    {
        SLIDE(2), TIMER(40), QUIET(1), QUIET(2), SLAM, TIMER(WALK_TICKS - 40), ANIMATION(GATE_TUREL, UNCUT_TUREL_STAND, ATTR_PLAYLOOP), TIMER(90 - WALK_TICKS)
    };
    static const Edit gate[] =
    {
        SWAP_TO(held, raziel, waits), SWAP(t30, quiet), SWAP_TO(to_60, t60, opens), SWAP(t60, a_gap),
        CUT_TO(to_0, camera), SWAP(t40, looks), SWAP(t20, turns),
        CUT_TO(to_150, camera), SWAP(t60, sees), SWAP(t20, is_open), SWAP(t40, stays), SWAP(t80, stands),
        SWAP_TO(to_30, camera, shuts), SWAP(t70, shuts_70), CUT_TO(to_60, t40), SWAP(t40, shuts_40), CUT_TO(to_0, camera), SWAP(t90, shuts_90)
    };

    static const short t135[] = { TIMER(135) }, t200[] = { TIMER(200) };
    static const short talks[] = { TIMER(WALK_TICKS), ANIMATION(TALK_TUREL, UNCUT_TUREL_STAND, ATTR_PLAYLOOP), TIMER(135 - WALK_TICKS) };
    static const short gets_down[] = { TIMER(200 - STANCE_TICKS), ANIMATION(TALK_TUREL, STANCE, ATTR_PLAYLOOP), TIMER(STANCE_TICKS) };
    static const short restore[] = { CAMERA_BACK };
    static const short view[] =
    {
        CAMERA_BACK, CAMERA(ATTR_DISTANCE), NUM(FIGHT_DISTANCE), SET, CAMERA(ATTR_TILT), NUM(FIGHT_TILT), SET,
        CAMERA(ATTR_ROTATION), NUM(FIGHT_ROTATION), SET
    };
    static const Edit talk[] = { SWAP(t135, talks), SWAP(t200, gets_down), SWAP(restore, view) };

    const long below = hash_unit(TUREL_UNIT), ev = find_event(d, -3);

    if ((event_object(d, ev, EVENT_ID_INSTANCE, 0, below, TUREL_ID) != GATE_TUREL) || (event_object(d, find_event(d, -2), EVENT_ID_INSTANCE, 0, below, TUREL_ID) != TALK_TUREL) ||
        (object_by_id(d, ev, ROCK_SOUND_ID) != ROCK) || (object_by_id(d, ev, GATE_SOUND_ID) != STONE))
    {
        return 0;
    }

    return uncut_turel_gate(d) && move_path(d, SHOULDER_CAMERA) && move_path(d, SHOULDER_CAMERA + 1) &&
        edit_scene(d, -1, start, COUNT(start)) && edit_scene(d, -3, gate, COUNT(gate)) && edit_scene(d, -2, talk, COUNT(talk));
}
