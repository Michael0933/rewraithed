/*
 * -uncut: the Smokestack's doors, dials and device have sounds, and its scenes show what moves.
 * In the Lost Levels all of them are silent. This file writes into copies of the rooms:
 *
 *  - The sounds are the retail game's: those of a gate (skgate), of the canyon's door (mrdoora), of a
 *    great door (ndoor) and of the canyon's dial (mrdial). The scripts start them where a door
 *    starts to move, so a return and a load are silent.
 *  - lair2: the cameras of the three levers go to the doors at once. They came there when the
 *    doors were open. A small door is hidden when it is up, because it would be in the upper passage and
 *    in the room behind it (uncut_lair_doors.c).
 *  - A dial (lair7, lair17 and lair21) turns a part of lair9's device, and opens a door there. The
 *    scene shows the device, and now also the door. The device's camera stands behind door 3, so
 *    that door does not show in the first shot.
 *
 * Both shots of a dial are one path, because a scene has one camera to give back
 * (one_scene in uncut_smokestack.c).
 *
 * Called from uncut_lair_retreat.c (lair2), uncut_lair_light.c (lair4 and mrlock12) and
 * uncut_smokestack.c (the others).
 */
#include <string.h>

#include "uncut_routes.h"
#include "uncut_script.h"

#define SCENE_TICKS     115     /* the length of the Lost Levels' scenes */
#define SECOND_SOUND    24      /* one sound is shorter than a door's way */
#define DOOR_TICKS      75      /* a door that sinks */
#define RISE_TICKS      42      /* a small door of lair2 is over its opening. At 50 it is in the upper passage */

#define PLAY(o, n)      SOUND(o, n, ATTR_START), END
#define HIDE            ATTR(ATTR_HIDE), NUM(1), SET

enum { SFX_DOOR = 222, SFX_DIAL, SFX_DEVICE, SFX_GATE = 274 };      /* in the banks of the retail game's rooms */

/* the start of a statement, in the scripts of the Lost Levels */
static const short timer[] = { GAME, ATTR(ATTR_TIMER) }, start[] = { DO }, end[] = { DONE }, mode[] = { CAMERA(ATTR_MODE) };

/* --- lair2 --- */

/* The camera's path or its target's goes to another place, in `ticks`. It starts at full speed. */
static int lead(Drm *d, int num, int ticks, const short to[3])
{
    const long path = intro_path(d, "campath", num), key = (path != 0) ? ptr(d, path) : 0;
    int a;

    if ((key == 0) || (g16(d, path + SPLINE_COUNT) != 2))
    {
        return 0;
    }

    p16(d, key, ticks);

    for (a = 0; a < 3; a++)
    {
        p32(d, key + KEY_OUT + a * 4, to[a] - g16(d, key + KEY_AT + a * 2));
        p16(d, key + KEY_SIZE + KEY_AT + a * 2, to[a]);
    }

    return !d->bad;
}

int lair2_scenes(Drm *d, Bank *sounds, const Bank *disc)
{
    static const struct { short num, ticks, to[3]; } way[] =     /* the cameras have odd numbers */
    {
        { 1, 50, { -3500, -2900, 6900 } }, { 2, 35, { -3470, 4685, 5250 } }, { 3, 50, { 300, 4800, 8700 } },
        { 4, 35, { 5845, -20, 6100 } }, { 5, 50, { 766, -3196, 8900 } }, { 6, 35, { -2930, -5040, 3500 } }
    };
    static const short small[] = { 2, 0, 1 };       /* the small door of each lever */
    int i;

    for (i = 0; i < COUNT(way); i++)
    {
        if (!lead(d, way[i].num, way[i].ticks, way[i].to))
        {
            return 0;
        }
    }

    /* The first two levers open a double door and a small one. Only the double one sounds. */
    for (i = 0; i < COUNT(small); i++)
    {
        enum { SCENE, LOADED, SMALL, DOUBLE, OBJECTS };
        static const short loaded[] = { LOADED_WITH(LOADED, SCENE, 1, AND) }, hidden[] = { DO, OBJ(SMALL), HIDE, DONE };
        const long ev = find_event(d, i + 1), unit = g32(d, L_UNIT_ID);
        const int index[OBJECTS] =
        {
            event_object(d, ev, EVENT_ID_EVENT, i + 1, unit, 0), event_object(d, ev, EVENT_ID_SIGNAL, -4, unit, 0),
            room_object(d, ev, "ldoore", small[i]), (i < 2) ? room_object(d, ev, "ldoora", i) : 0
        };
        const short both[] =
        {
            PLAY(index[DOUBLE], 0), TIMER(SECOND_SOUND), PLAY(index[DOUBLE], 1), TIMER(RISE_TICKS - SECOND_SOUND), OBJ(index[SMALL]), HIDE,
            TIMER(SCENE_TICKS - RISE_TICKS)
        };
        const short one[] = { PLAY(index[SMALL], 0), CAMERA_START };
        const short up[] = { TIMER(RISE_TICKS), OBJ(index[SMALL]), HIDE, TIMER(SCENE_TICKS - RISE_TICKS) };
        const Edit with_double[] = { SWAP(timer, both) }, alone[] = { SWAP(mode, one), SWAP(timer, up) };

        if ((ev == 0) || !edit_script(d, ev, E_ACTIONS, 0, (i < 2) ? with_double : alone, (i < 2) ? COUNT(with_double) : COUNT(alone)))
        {
            return 0;
        }

        add_action(d, ev, loaded, COUNT(loaded), hidden, COUNT(hidden), index);
    }

    return bank_seed(sounds, disc) && bank_add(sounds, disc, SFX_GATE) && !d->bad;
}

/* --- lair4 and mrlock12 --- */

int lair4_sound(Drm *d, Bank *sounds, const Bank *disc)
{
    const long ev = find_event(d, 1);
    const short sound[] = { DO, PLAY(room_object(d, ev, "lairdr", 1), 0) };
    const Edit edit = SWAP(start, sound);

    return (ev != 0) && edit_script(d, ev, E_ACTIONS, 2, &edit, 1) && bank_seed(sounds, disc) &&
        bank_add(sounds, disc, SFX_GATE) && !d->bad;
}

#define GREAT_DOOR_ID   7471    /* UniqueIDs: 7462 to 7471 */

int mrlock12_sound(Drm *d, Drm *ndoor, Bank *sounds, const Bank *ndoorSounds)
{
    enum { ROLLS, THUD };
    static const short middle[3] = { -15038, 7890, 6400 };
    const long ev = find_event(d, 2);
    const int door = event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), GREAT_DOOR_ID);
    const short moves[] =       /* as long as before: 100 */
    {
        PLAY(door, ROLLS), TIMER(98), PLAY(door, THUD), TIMER(2), SOUND(door, ROLLS, ATTR_STOP), END
    };
    const Edit edit = SWAP(timer, moves);

    return (ev != 0) && edit_script(d, ev, E_ACTIONS, 2, &edit, 1) && bank_seed(sounds, ndoorSounds) &&
        add_object_sounds(d, GREAT_DOOR_ID, middle, ndoor, sounds, ndoorSounds);
}

/* --- lair9 and its three dials --- */

#define CAMERA_ID       7462    /* a camera and a target for each dial */
#define DOOR_SOUND_ID   7468    /* one for each door of lair9 */
#define FIRST_CAMERA    3       /* the number of the first new campath */
#define LAIR9_DOORS     3
#define HIDDEN_DOOR     3

/* The first shot is that of the Lost Levels, and the camera is at the door a little before door 3 comes back.
 * The second one is as long as the door's way. */
#define CUT             (SCENE_TICKS - 3)
#define SECOND_SHOT     (DOOR_TICKS + 5)

/* The dial of a room turns a part of the device, and opens the door `door` of lair9 */
static const struct { short dialEvent, dndoor, open, close, closeAction, door; } dial_rooms[LAIR9_DOORS] =
{
    { 1, 3, 2, 3, 0, 3 }, { 3, 0, 1, 2, 1, 2 }, { 1, 2, 2, 3, 0, 1 }      /* lair7, lair17, lair21 */
};

/* the door's middle, and the camera of its shot, which is behind the device */
static const struct { short middle[3], camera[3]; } shot[LAIR9_DOORS] =
{
    { { 1450, 2020, -850 }, { -760, 1507, -450 } }, { { -2440, 830, -850 }, { -284, 1680, -450 } }, { { 850, -2440, -850 }, { 1678, -280, -450 } }
};

/* A path that stands at the place of `num`, the camera or the target of the first shot, and then at `to` */
static int two_shots(Drm *d, long it, int num, int newNum, long id, const short to[3])
{
    static const short origin[3] = { 0, 0, 0 };
    const long from = intro_path(d, "campath", num);
    PathKey key[4] = { { CUT }, { 1 }, { SECOND_SHOT }, { 0 } };
    long keys;
    int i, a;

    if (from == 0)
    {
        return 0;
    }

    for (i = 0; i < COUNT(key); i++)
    {
        for (a = 0; a < 3; a++)
        {
            key[i].at[a] = (short)((i < 2) ? g16(d, ptr(d, from) + KEY_AT + a * 2) : to[a]);
        }
    }

    put_camera(d, it, newNum, id, origin, key, COUNT(key));

    if (d->bad)
    {
        return 0;
    }

    /* no tangents, so it stands still */
    for (i = 0, keys = ptr(d, intro_path(d, "campath", newNum)); i < COUNT(key); i++)
    {
        memset(d->body + keys + i * KEY_SIZE + KEY_OUT, 0, KEY_SIZE - KEY_OUT);
    }

    return 1;
}

int device_sounds(Drm *d, Drm *mrdial)
{
    long at;

    if (!take_sounds(d, mrdial))
    {
        return 0;
    }

    /* The second sound is that of the canyon's dial when its door moves. It is longer than the time to the next
     * one, and the game does not start a sound that plays. So the device has it two times. */
    at = ptr(d, OBJECT_SOUNDS) + 4;
    memcpy(d->body + at, d->body + at + EVENT_SOUND_SIZE, EVENT_SOUND_SIZE);

    return 1;
}

int lair9_scenes(Drm *d, Drm *mrdoora, Bank *sounds, const Bank *disc)
{
    enum { ONE_DIAL = 1, ALL_DIALS = 5 };       /* the scenes of the device */
    const long first = g32(d, T(d) + T_NUMINTROS), one = find_event(d, ONE_DIAL), all = find_event(d, ALL_DIALS);
    const int device = room_object(d, one, "trifrca", 0), device2 = room_object(d, all, "trifrca", 0);
    const short turns[] = { PLAY(device, 0), TIMER(SCENE_TICKS) };
    const short runs[] =
    {
        TIMER(2), PLAY(device2, 0), TIMER(35), PLAY(device2, 1), TIMER(35), PLAY(device2, 0), TIMER(SCENE_TICKS - 72)
    };
    const Edit once = SWAP(timer, turns), again = SWAP(timer, runs);
    long it;
    int i;

    if ((one == 0) || (all == 0) || !edit_script(d, one, E_ACTIONS, 0, &once, 1) || !edit_script(d, all, E_ACTIONS, 1, &again, 1) ||
        !bank_seed(sounds, disc) || !bank_add(sounds, disc, SFX_DEVICE))
    {
        return 0;
    }

    it = grow_intros(d, LAIR9_DOORS * 2) + first * INTRO_SIZE;

    for (i = 0; i < LAIR9_DOORS; i++, it += 2 * INTRO_SIZE)
    {
        if (!two_shots(d, it, 2, FIRST_CAMERA + i * 2, CAMERA_ID + i * 2, shot[i].camera) ||
            !two_shots(d, it + INTRO_SIZE, 1, FIRST_CAMERA + i * 2 + 1, CAMERA_ID + i * 2 + 1, shot[i].middle) ||
            !add_object_sounds(d, DOOR_SOUND_ID + i, shot[i].middle, mrdoora, sounds, disc))
        {
            return 0;
        }
    }

    return !d->bad;
}

/* the sounds of the canyon's door at the end of the script, which starts the door */
static int grind(Drm *d, int number, int action, int num)
{
    const long ev = find_event(d, number);
    const int door = room_object(d, ev, "dndoor", num);
    const short sound[] = { PLAY(door, 0), TIMER(SECOND_SOUND), PLAY(door, 1), DONE };
    const Edit edit = SWAP(end, sound);

    return (ev != 0) && edit_script(d, ev, E_ACTIONS, action, &edit, 1);
}

int dial_scene(Drm *d, int room, Drm *lair9, Bank *sounds, const Bank *disc)
{
    static const short path[] = { CAMERA(ATTR_SPLINE0) }, target[] = { CAMERA(ATTR_SPLINE1) };
    const long ev = find_event(d, dial_rooms[room].dialEvent), unit = g32(lair9, L_UNIT_ID);
    const int door = dial_rooms[room].door, shots = CAMERA_ID + (door - 1) * 2;
    const long mover = find_intro(lair9, "spldum", door), device = find_intro(lair9, "trifrca", 0);
    const int hidden = event_object(d, ev, EVENT_ID_TGROUP, HIDDEN_DOOR, unit, 0), dial = room_object(d, ev, "lrdial", 0);
    const int turns = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, g32(lair9, device + I_ID));
    const int opens = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, g32(lair9, mover + I_ID));
    const int noise = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, DOOR_SOUND_ID + door - 1);
    const short turn[] = { PLAY(dial, 0), OBJ(hidden), HIDE, TIMER(55) };      /* lair21 has the HIDE already */
    const short from[] = { CAMERA(ATTR_SPLINE0), OBJ(event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, shots)), SET };
    const short to[] = { CAMERA_TARGET(event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, shots + 1)) };
    const short device_turns[] = { PLAY(turns, 0), CAMERA_START };
    const short sinks[] =
    {
        TIMER(SCENE_TICKS), OBJ(hidden), ATTR(ATTR_UNHIDE), NUM(1), SET, OBJ(opens), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(DOOR_TICKS), SET,
        PLAY(noise, 0), TIMER(SECOND_SOUND), PLAY(noise, 1), TIMER(SECOND_SHOT - SECOND_SOUND)
    };
    const Edit edit[] = { SWAP(timer, turn), SWAP(path, from), SWAP(target, to), SWAP(mode, device_turns), SWAP(timer, sinks) };

    return (ev != 0) && (mover != 0) && (device != 0) && edit_script(d, ev, E_ACTIONS, 0, edit, COUNT(edit)) &&
        grind(d, dial_rooms[room].open, 0, dial_rooms[room].dndoor) &&
        grind(d, dial_rooms[room].close, dial_rooms[room].closeAction, dial_rooms[room].dndoor) &&
        bank_seed(sounds, disc) && bank_add(sounds, disc, SFX_DOOR) && bank_add(sounds, disc, SFX_DIAL) && !d->bad;
}
