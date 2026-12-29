/*
 * -uncut: the door of retreat7, at the top of its steps, lifts behind its arch. Behind it
 * are ten rooms, up to Kain's throne room. The Lost Levels have it as a part of the walls,
 * so nothing can open it, and no build says what should.
 *
 *  - The door's faces become a terrain group, which a script can lift.
 *  - They get a back. Else he walks through the shut door from treat10, where it does not show.
 *
 * The sounds and the time are those of the wall in the disc's skinnr14 (event 2).
 * Called from uncut_lair_retreat.c.
 */
#include <string.h>

#include "uncut_lair_retreat.h"
#include "uncut_link.h"

#define DOOR_FACES      17
#define LIFT            2106    /* the door's own height */
#define LIFT_TIME       100     /* frames */
#define NEAR            2000    /* from the foot of the steps on. At a run the door is up before him, and before the camera behind him */

#define DOOR_ID         6694    /* UniqueIDs: the marker, then the sound marker. Nobody can kill them */
#define SOUND_ID        6695
#define WALL_SOUNDS     2312    /* skinnr14's sound marker: one stone sound at two pitches, which ends by itself */

#define L_LOADED_SIGNAL 0xBC    /* Level.startUnitLoadedSignal */

#define DOOR_LOW        7235, -513, 640
#define DOOR_HIGH       8140, 391, 2746

static const short door_middle[3] = { 7687, -61, 640 };

/* The door's faces and their backs become group `id`, which is also its place in the list
 * (COLLIDE_GetBSPTreeFlag). 1, or 0 for another door. */
static int take_door(Drm *d, int id)
{
    static const short low[3] = { DOOR_LOW }, high[3] = { DOOR_HIGH };
    static const int box[6] = { DOOR_LOW, DOOR_HIGH };
    long first = g32(d, T(d) + T_NUMFACES), entry = ptr(d, T(d) + T_TEXEND) - ptr(d, T(d) + T_TEXSTART), faces, morph, pictures, i;
    int found = 0, k;

    grow_terrain(d, 0, 2 * DOOR_FACES, 1);
    insert(d, ptr(d, T(d) + T_TEXEND), DOOR_FACES * ENTRY_SIZE);
    faces = ptr(d, T(d) + T_FACES);
    morph = ptr(d, T(d) + T_MORPHNORMALS);
    pictures = ptr(d, T(d) + T_TEXSTART);

    for (i = 0; (i < first) && (found < DOOR_FACES) && !d->bad; i++)
    {
        long face = faces + i * FACE_SIZE, back = faces + (first + DOOR_FACES + found) * FACE_SIZE;
        long picture = pictures + (g16(d, face + F_ENTRY) & 0xFFFF);

        if (!face_in_box(d, face, low, high))
        {
            continue;
        }

        for (k = 0; k < 2; k++)
        {
            long number = first + k * DOOR_FACES + found;

            memcpy(d->body + faces + number * FACE_SIZE, d->body + face, FACE_SIZE);

            if (morph != 0)
            {
                p16(d, morph + number * 2, g16(d, morph + i * 2));
            }
        }

        turn_face(d, back);

        for (k = 0; k < ENTRY_SIZE; k += 2)     /* the picture turns too: its second and third corner */
        {
            p16(d, pictures + entry + k, g16(d, picture + ((k == 4) ? 8 : (k == 8) ? 4 : k)));
        }

        p16(d, back + 10, (int)entry);
        entry += ENTRY_SIZE;
        found++;
    }

    put_tree(d, id, first, 2 * DOOR_FACES, box, 0, id);

    return drop_faces(d, low, high) == DOOR_FACES;
}

/* the first event of the room: variable 0 is 1 when the door is open */
static void add_lift(Drm *d, int group)
{
    enum { EVENT, LOADED, DOOR, PLACE, SOUNDS };
    const long unit = g32(d, L_UNIT_ID), ev = add_event(d, 1);
    const int index[] =
    {
        event_object(d, ev, EVENT_ID_EVENT, 1, unit, 0), event_object(d, ev, EVENT_ID_SIGNAL, -4, unit, 0), event_object(d, ev, EVENT_ID_TGROUP, group, unit, 0),
        event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, DOOR_ID), event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, SOUND_ID)
    };
    static const short loaded_open[] = { LOADED_WITH(LOADED, EVENT, 1, AND) }, is_up[] = { DO, OBJ(DOOR), ATTR(ATTR_MOVEZ), LIFT, 1, END, DONE };
    /* PLACEHOLDER: it opens when he comes near. The final trigger is another condition here. */
    static const short near_door[] =
    {
        IF, VARIABLE(EVENT, 0), NUM(0), AND, OBJ(PLACE), ATTR(ATTR_POSITION), ATTR(ATTR_BOX), NEAR, NEAR, NEAR, PLAYER, ATTR(ATTR_POSITION), AND, ENDIF
    };
    static const short lifts[] =
    {
        DO, VARIABLE(EVENT, 0), NUM(1), SET, OBJ(DOOR), ATTR(ATTR_MOVEZ), LIFT, LIFT_TIME, END,
        SOUND(SOUNDS, 0, ATTR_START), END, SOUND(SOUNDS, 1, ATTR_START), END, DONE
    };

    add_action(d, ev, loaded_open, COUNT(loaded_open), is_up, COUNT(is_up), index);
    add_action(d, ev, near_door, COUNT(near_door), lifts, COUNT(lifts), index);
}

int retreat_door(Drm *d, Drm *wall, const Bank *wallSounds, Bank *sounds)
{
    int group = (int)g32(d, T(d) + T_NUMTREES), intros = (int)g32(d, T(d) + T_NUMINTROS);

    /* without the signal the door would be shut again when he comes back */
    if ((ptr(d, L_EVENTS) != 0) || (ptr(d, L_LOADED_SIGNAL) == 0) || !take_door(d, group))
    {
        return 0;
    }

    put_intro(d, grow_intros(d, 1) + intros * INTRO_SIZE, "marker", 1, DOOR_ID, door_middle);
    add_lift(d, group);

    return bank_seed(sounds, wallSounds) && add_sounds(d, SOUND_ID, door_middle, wall, WALL_SOUNDS, sounds, wallSounds);
}
