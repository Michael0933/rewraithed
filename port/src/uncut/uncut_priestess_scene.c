/*
 * -uncut: the Priestess' fight in the Undercity's last hall (undrct17). It
 * writes into a copy of the Lost Levels' room:
 *
 *  - Six cells stand round the hall. In the Lost Levels three of them have a prisoner,
 *    and no script opens a cell. Here three waves come from them. They are vampires and
 *    worshippers, because a villager has no attacks and a hunter can be a friend.
 *  - The script leads her as February 16's room does. It gives an order, waits for her
 *    answer, and keeps the next step in a variable (uncut_priestess.h has both lists).
 *  - After the first two hits she appears on the gallery south or north of the hall. The
 *    next wave comes from the cells on that side. She gets the places for this, and for
 *    her way to the door of the gallery at the end.
 *  - Raziel sees each cell that opens, and how she holds her head when the wave is dead. The
 *    game holds him for these short scenes, so they wait until he is on a floor.
 *  - The first time, he also sees how she possesses the enemy of the first wave.
 *  - The gate shuts behind Raziel when he is in the middle of the hall, as the first part of
 *    her entrance. In the Lost Levels it does so at the door, and one time only. A fight that
 *    he leaves starts again.
 *  - The switches of the two upper doors work after her defeat, each for its own door. They are behind bars, and
 *    the gate is shut. So a worshipper stands there for Raziel to possess, until both
 *    doors are open.
 *  - The last shot of her entrance stays until she is at the edge of her balcony. The
 *    talk follows one time (uncut_priestess_story.c).
 *  - The doors sound as retail's huba4, which has the same ones.
 *
 * Called from uncut_undercity.c.
 */
#include <string.h>

#include "uncut_priestess.h"
#include "uncut_routes.h"
#include "uncut_script.h"

#define GATE            10      /* spldum: the gate, and 1 to 6 are the doors of the cells */
#define CELLS           6
#define PRISONERS       12              /* the last one is the guard */
#define WAVES           3
#define DOOR_OPEN       60      /* frames of a cell's door, and of an upper one */
#define GATE_SHUT       50
#define GATE_GROUP      9       /* the terrain that stops him at the shut gate */
#define ENTRANCE_TICKS  200     /* she needs 145 to the edge. The Lost Levels have 120 */
#define SIGNAL_TICKS    38      /* the shot in which she points */
#define CUT_TICKS       25      /* from one cell to the next, while all doors move */

/* the room's events */
#define DOORS_OPEN      3
#define ENTRANCE_EVENT  3
#define SOUTH_DOOR      6       /* an upper door and its switch */
#define NORTH_DOOR      7

/* the first variable of the fight's event (PRIESTESS_FIGHT_EVENT) */
enum
{
    BEFORE,
    ENTERED,
    TALKS,
    CALLED = PRIESTESS_CALLED,
    WAITS_SIGNAL,
    WAITS_WAVE,                 /* until it is dead */
    WAITS_HIT,
    FLEES,
    ENDS,
    DEFEATED = PRIESTESS_DEFEATED,
    COMES_OUT                   /* the scene is over, and the wave is not free yet. Between WAITS_SIGNAL and WAITS_WAVE. */
};
/* its others */
#define WAVE            1       /* the waves so far */
#define DOORS           2       /* 1: cells are open */
#define TOLD            3       /* 1: the talk was. A fight that starts again keeps it, and the next one. */
#define SEEN            4       /* 1: he saw her spell */

#define NOT_YET             0x8     /* Intro.flags: it waits for a script */
#define PLAN_MARKER         0x1000  /* the kind that PLANAPI_FindNodePositionInUnit finds as 5 */
#define PRIESTESS_PLACES    5       /* most plan markers of a gallery */
#define DOOR_SOUND_ID       (PRIESTESS_PRISONERS + PRISONERS)   /* UniqueID. uncut_priestess_story.c has the next ones. */

typedef struct
{
    const char *name;
    short num, wave, side, cell, old;               /* `side`: as in add_wave. `old`: it stands where this one does in the Lost Levels, or 0 */
    short at[3], turn;
} Prisoner;

#define SOUTH           PRIESTESS_SOUTH
#define NORTH           PRIESTESS_NORTH

/* The Lost Levels' prisoners, from 1 */
enum { OLD_RONIN = 1, OLD_VILLAGER, OLD_HUNTER };

/* The waves, and the guard in the closed corner. Each looks at the middle of the hall. */
static const Prisoner prisoner[PRISONERS] =
{
    { "ronin", 1, 0, PRIESTESS_SIGNALLED, 6, OLD_RONIN },
    { "ronin", 2, 1, SOUTH, 1, 0, { 300, -725, -2 }, 2048 },
    { "wrshp", 1, 1, SOUTH, 1, 0, { 700, -725, -2 }, 2048 },
    { "ronin", 3, 1, NORTH, 4, 0, { 700, 7452, -2 }, 0 },
    { "wrshp", 2, 1, NORTH, 4, 0, { 300, 7452, -2 }, 0 },
    { "ronin", 4, 2, SOUTH, 6, OLD_RONIN },
    { "wrshp", 3, 2, SOUTH, 1, 0, { 500, -725, -2 }, 2048 },
    { "ronin", 5, 2, SOUTH, 2, OLD_VILLAGER },
    { "ronin", 6, 2, NORTH, 3, 0, { 3410, 6281, -2 }, -512 },
    { "wrshp", 4, 2, NORTH, 4, OLD_HUNTER },
    { "ronin", 7, 2, NORTH, 5, 0, { -2342, 6236, -2 }, 512 },
    { "wrshp", 5, WAVES, 0, 0, 0, { 3350, 650, 3200 }, -1538 }
};

/* INICommand, for a monster: an adult that hunts Raziel. With 9 no save keeps it, and
 * its death is not for ever. */
static const short prisoner_data[] = { 6, 1, 1, 0, 2, 1, 11, 0, 9, 0, 0, 0 };

/* Where she appears, then her way. She stops 640 before the last place, in front of the
 * gallery's door. A column stands in the middle of each opening to the hall, so she is beside it. */
static const struct { short side, at[PRIESTESS_PLACES][3]; } ledge[] =
{
    { SOUTH, { { 850, 0, 3200 }, { 900, -800, 3200 }, { 2240, -940, 3200 } } },
    { NORTH, { { 850, 6800, 3200 }, { 900, 7700, 3200 }, { 3400, 6900, 3200 }, { 4850, 4900, 3200 }, { 4850, 1690, 3200 } } }
};

static const short middle[3] = { 500, 3400, 1600 };     /* of the hall, for the sound of all doors */

/* the objects of the fight's event, in this order */
enum
{
    LOADS, GATE_STATE, ENTRANCE_STATE, FIGHT, PRIESTESS, GATE_DOOR, DOOR_SOUND, TALK, SOUTH_END, NORTH_END,
    FIRST_CELL, FIRST_PRISONER = FIRST_CELL + CELLS, THE_GUARD = FIRST_PRISONER + PRISONERS - 1, FIRST_CAMERA, OBJECTS = FIRST_CAMERA + 2 * PRIESTESS_SHOTS
};

#define STEP_IS(s)      VARIABLE(FIGHT, 0), NUM(s), AND
#define STEP(s)         VARIABLE(FIGHT, 0), NUM(s), SET
#define ORDER(n)        OBJ(PRIESTESS), ATTR(ATTR_SETPIECE), NUM(n), SET
#define ANSWERS(n)      OBJ(PRIESTESS), ATTR(ATTR_SPECIALINFO), NUM(n), BITS, END
#define BITS            32
#define GUARD_COMES     OBJ(THE_GUARD), ATTR(ATTR_INTRO), NUM(1), SET
#define OPEN_GATE       OBJ(GATE_DOOR), ATTR(ATTR_SPLINE), ATTR(ATTR_KEYFRAME), NUM(0), SET
#define SHUT_NOW(k)     OBJ(FIRST_CELL + (k)), ATTR(ATTR_SPLINE), ATTR(ATTR_KEYFRAME), NUM(0), SET
#define SHUT(k)         OBJ(FIRST_CELL + (k)), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(0), SET
#define DOOR_MOVES(o)   SOUND(o, 3, ATTR_START), END
#define DOOR_STOPS(o)   SOUND(o, 1, ATTR_START), END

#define SHOT(n)         CAMERA_PATH(FIRST_CAMERA + (n)), CAMERA_TARGET(FIRST_CAMERA + PRIESTESS_SHOTS + (n)), CAMERA_START
/* The end of a short scene: he goes on from where he stands (HOLDS_RAZIEL) */
#define GO_ON \
    CAMERA(ATTR_RESTOREMODE), END, GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, PLAYER, ATTR(ATTR_STARTCONTROL), END

/* A save from before the fight can have the switches unlocked. He gets Possession only from
 * the fight, so it starts there too. */
static const short if_old_save[] =
{
    IF, OBJ(LOADS), ATTR(ATTR_CROSSED), END, VARIABLE(GATE_STATE, 0), NUM(1), AT_LEAST, END, VARIABLE(FIGHT, 0), NUM(DEFEATED), LESS, ENDIF
};
static const short old_save[] = { DO, VARIABLE(GATE_STATE, 0), NUM(0), SET, DONE };

static const short if_fight_loads[] = { LOADED_WITH(LOADS, GATE_STATE, 0, AND) };
static const short fight_loads[] =
{
    DO, STEP(BEFORE), VARIABLE(FIGHT, WAVE), NUM(0), SET, VARIABLE(FIGHT, DOORS), NUM(0), SET, VARIABLE(ENTRANCE_STATE, 0), NUM(0), SET, OPEN_GATE,
    SHUT_NOW(0), SHUT_NOW(1), SHUT_NOW(2), SHUT_NOW(3), SHUT_NOW(4), SHUT_NOW(5), DONE
};

static const short if_won_loads[] = { IF, OBJ(LOADS), ATTR(ATTR_CROSSED), END, VARIABLE(GATE_STATE, 0), NUM(1), AT_LEAST, END, ENDIF };
static const short won_loads[] = { DO, OPEN_GATE, OBJ(PRIESTESS), ATTR(ATTR_DESTROY), NUM(1), SET, DONE };

static const short if_guard_loads[] =
{
    IF, OBJ(LOADS), ATTR(ATTR_CROSSED), END, VARIABLE(GATE_STATE, 0), NUM(1), AT_LEAST, END, VARIABLE(GATE_STATE, 0), NUM(DOORS_OPEN), LESS, ENDIF
};
static const short guard_loads[] = { DO, GUARD_COMES, DONE };

/* the entrance is over: the talk, or only its end, in which she signals */
static const short if_talk[] = { IF, STEP_IS(ENTERED), VARIABLE(FIGHT, TOLD), NUM(0), AND, ENDIF };
static const short talk[] = { DO, STEP(TALKS), VARIABLE(FIGHT, TOLD), NUM(1), SET, CALL(TALK), DONE };

static const short if_no_talk[] = { IF, STEP_IS(ENTERED), VARIABLE(FIGHT, TOLD), NUM(1), AND, ENDIF };
static const short no_talk[] = { DO, STEP(TALKS), ORDER(PRIESTESS_SIGNAL), TIMER(SIGNAL_TICKS), STEP(CALLED), DONE };

/* The first wave's scene follows at once, and gives him back. But his health can end in the talk. */
static const short if_called[] = { IF, STEP_IS(CALLED), IN_MATERIAL, ENDIF };
static const short called[] = { DO, STEP(WAITS_SIGNAL), DONE };
static const short if_called_spectral[] = { IF, STEP_IS(CALLED), GAME, ATTR(ATTR_SPECTRAL), END, ENDIF };
static const short called_spectral[] = { DO, STEP(WAITS_SIGNAL), GO_ON, DONE };

/* A monster hears nothing in the other realm, and his health can end in the scene before this */
static const short if_comes_out[] = { IF, STEP_IS(COMES_OUT), IN_MATERIAL, ENDIF };
static const short comes_out[] = { DO, GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, STEP(WAITS_WAVE), DONE };

/* The wave is dead: her barrier falls in the picture, at each of her places. The order clears her
 * answers, and only then the next step looks at them. */
#define IF_ALONE(...)   { IF, STEP_IS(WAITS_WAVE), IN_MATERIAL, ANSWERS(PRIESTESS_ALONE), __VA_ARGS__, ENDIF }
#define WAKES(n)        { DO, HOLDS_RAZIEL, SHOT(n), TIMER(15), ORDER(PRIESTESS_WAKE), TIMER(45), GO_ON, STEP(WAITS_HIT), DONE }
static const short if_alone[] = IF_ALONE(VARIABLE(FIGHT, WAVE), NUM(1), AND);
static const short if_alone_south[] = IF_ALONE(ANSWERS(SOUTH));
static const short if_alone_north[] = IF_ALONE(ANSWERS(NORTH));
static const short wakes[] = WAKES(PRIESTESS_STUN_BALCONY);
static const short wakes_south[] = WAKES(PRIESTESS_STUN_SOUTH);
static const short wakes_north[] = WAKES(PRIESTESS_STUN_NORTH);

/* she goes to the next gallery and signals there without an order */
static const short if_hit[] = { IF, STEP_IS(WAITS_HIT), ANSWERS(PRIESTESS_HURT), VARIABLE(FIGHT, WAVE), NUM(WAVES), LESS, ENDIF };
static const short hit[] = { DO, STEP(WAITS_SIGNAL), DONE };

/* the cells of the dead wave shut when Raziel is up here, and so in none of them */
static const short if_shuts[] =
{
    IF, STEP_IS(WAITS_SIGNAL), VARIABLE(FIGHT, DOORS), NUM(1), AND,
    OBJ(PRIESTESS), ATTR(ATTR_POSITION), ATTR(ATTR_BOX), 9000, 9000, 1000, PLAYER, ATTR(ATTR_POSITION), AND, ENDIF
};
static const short shuts[] =
{
    DO, VARIABLE(FIGHT, DOORS), NUM(0), SET, DOOR_MOVES(DOOR_SOUND), SHUT(0), SHUT(1), SHUT(2), SHUT(3), SHUT(4), SHUT(5),
    TIMER(DOOR_OPEN), DOOR_STOPS(DOOR_SOUND), DONE
};

static const short if_last_hit[] = { IF, STEP_IS(WAITS_HIT), ANSWERS(PRIESTESS_HURT), VARIABLE(FIGHT, WAVE), NUM(WAVES), AND, ENDIF };
static const short last_hit[] = { DO, ORDER(PRIESTESS_FLEE), STEP(FLEES), DONE };

static const short if_south_end[] = { IF, STEP_IS(FLEES), IN_MATERIAL, ANSWERS(PRIESTESS_GAVE_UP), ANSWERS(SOUTH), ENDIF };
static const short south_end[] = { DO, STEP(ENDS), CALL(SOUTH_END), DONE };
static const short if_north_end[] = { IF, STEP_IS(FLEES), IN_MATERIAL, ANSWERS(PRIESTESS_GAVE_UP), ANSWERS(NORTH), ENDIF };
static const short north_end[] = { DO, STEP(ENDS), CALL(NORTH_END), DONE };

static int join(short *w, int n, const short *more, int count)
{
    memcpy(w + n, more, (size_t)count * sizeof(*w));

    return n + count;
}

/* She casts, and goes on by herself. The first time the camera shows it. The clips and the bolt take
 * 82 ticks, and she waits with the trance until the scene gives her back. */
static const short casts[] = { GO_ON, ORDER(PRIESTESS_CAST) };
static const short shows_spell[] =
{
    ORDER(PRIESTESS_CAST), SHOT(PRIESTESS_SPELL_GATHERS), TIMER(37), SHOT(PRIESTESS_SPELL_CASTS), TIMER(30),
    SHOT(PRIESTESS_SPELL_STRIKES), TIMER(27), SHOT(PRIESTESS_SPELL_SERVANT), TIMER(29),
    SHOT(PRIESTESS_STUN_BALCONY), OBJ(PRIESTESS), ATTR(ATTR_STARTCONTROL), END, TIMER(46), GO_ON, VARIABLE(FIGHT, SEEN), NUM(1), SET
};

/* At her signal the wave comes into its cells and waits, and the doors open. The camera shows each
 * cell. Then she casts, and the wave comes out. `side` is one of her answers: a gallery, or the signal
 * itself for a wave that is the same on both. `seen`: the variable, which only the first wave finds 0. */
static void add_wave(Drm *d, long ev, int wave, int side, int seen, const int *index)
{
    const short condition[] =
    {
        IF, STEP_IS(WAITS_SIGNAL), IN_MATERIAL, ANSWERS(PRIESTESS_SIGNALLED), VARIABLE(FIGHT, WAVE), NUM(wave), AND, VARIABLE(FIGHT, SEEN), NUM(seen), AND, ANSWERS(side), ENDIF
    };
    short w[(CELLS + 2) * 80];
    int cell[CELLS], cells = 0, n = 0, i;

    for (i = 0; i < PRISONERS; i++)
    {
        const int at = prisoner[i].cell - 1;
        const short first[] = { DO, HOLDS_RAZIEL, SHOT(at) }, comes[] = { OBJ(FIRST_PRISONER + i), ATTR(ATTR_INTRO), NUM(1), SET };

        if ((prisoner[i].wave == wave) && (prisoner[i].side == side))
        {
            n = (cells == 0) ? join(w, n, first, COUNT(first)) : n;
            n = join(w, n, comes, COUNT(comes));

            if ((cells == 0) || (cell[cells - 1] != at))
            {
                cell[cells++] = at;
            }
        }
    }

    {
        static const short waits[] = { GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END, TIMER(10), DOOR_MOVES(DOOR_SOUND) };
        const short rest[] =
        {
            TIMER(DOOR_OPEN - CUT_TICKS * (cells - 1)), DOOR_STOPS(DOOR_SOUND), TIMER(5 + 10 * (cells - 1))
        };
        const short ends[] = { VARIABLE(FIGHT, DOORS), NUM(1), SET, VARIABLE(FIGHT, WAVE), NUM(wave + 1), SET, STEP(COMES_OUT), DONE };

        n = join(w, n, waits, COUNT(waits));

        for (i = 0; i < cells; i++)
        {
            const short opens[] = { OBJ(FIRST_CELL + cell[i]), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(DOOR_OPEN), SET };

            n = join(w, n, opens, COUNT(opens));
        }

        for (i = 1; i < cells; i++)
        {
            const short cut[] = { TIMER(CUT_TICKS), SHOT(cell[i]) };

            n = join(w, n, cut, COUNT(cut));
        }

        n = join(w, n, rest, COUNT(rest));
        n = seen ? join(w, n, casts, COUNT(casts)) : join(w, n, shows_spell, COUNT(shows_spell));
        n = join(w, n, ends, COUNT(ends));
    }

    add_action(d, ev, condition, COUNT(condition), w, n, index);
}

/* 1, or 0 for a room without one of the objects */
static int add_fight(Drm *d)
{
    long unit = g32(d, L_UNIT_ID), ev = add_event(d, PRIESTESS_FIGHT_EVENT);
    int index[OBJECTS], i;

    index[LOADS] = event_object(d, ev, EVENT_ID_SIGNAL, -4, unit, 0);
    index[GATE_STATE] = event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_GATE_EVENT, unit, 0);
    index[ENTRANCE_STATE] = event_object(d, ev, EVENT_ID_EVENT, ENTRANCE_EVENT, unit, 0);
    index[FIGHT] = event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_FIGHT_EVENT, unit, 0);
    index[PRIESTESS] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, PRIESTESS_ID);
    index[GATE_DOOR] = room_object(d, ev, "spldum", GATE);
    index[DOOR_SOUND] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, DOOR_SOUND_ID);
    index[TALK] = event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_TALK_EVENT, unit, 0);
    index[SOUTH_END] = event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_SOUTH_EVENT, unit, 0);
    index[NORTH_END] = event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_NORTH_EVENT, unit, 0);

    for (i = 0; i < CELLS; i++)
    {
        index[FIRST_CELL + i] = room_object(d, ev, "spldum", i + 1);
    }

    for (i = 0; i < PRISONERS; i++)
    {
        index[FIRST_PRISONER + i] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, PRIESTESS_PRISONERS + i);
    }

    for (i = 0; i < 2 * PRIESTESS_SHOTS; i++)
    {
        index[FIRST_CAMERA + i] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, PRIESTESS_CAMERAS + i);
    }

#define ADD(condition, action)  add_action(d, ev, condition, COUNT(condition), action, COUNT(action), index)
    /* in the same frame, the next three see what the first one set */
    ADD(if_old_save, old_save);
    ADD(if_fight_loads, fight_loads);
    ADD(if_won_loads, won_loads);
    ADD(if_guard_loads, guard_loads);
    ADD(if_talk, talk);
    ADD(if_no_talk, no_talk);
    ADD(if_called, called);
    ADD(if_called_spectral, called_spectral);
    add_wave(d, ev, 0, PRIESTESS_SIGNALLED, 0, index);
    add_wave(d, ev, 0, PRIESTESS_SIGNALLED, 1, index);

    for (i = 1; i < WAVES; i++)
    {
        add_wave(d, ev, i, SOUTH, 1, index);
        add_wave(d, ev, i, NORTH, 1, index);
    }

    ADD(if_comes_out, comes_out);
    ADD(if_alone, wakes);
    ADD(if_alone_south, wakes_south);
    ADD(if_alone_north, wakes_north);
    ADD(if_hit, hit);
    ADD(if_shuts, shuts);
    ADD(if_last_hit, last_hit);
    ADD(if_south_end, south_end);
    ADD(if_north_end, north_end);
#undef ADD

    return !d->bad;
}

static short door_sound(Drm *d, long ev)
{
    return (short)event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), DOOR_SOUND_ID);
}

/* An upper door sounds, and opens by its own switch alone. In the Lost Levels the north one waits for the south one.
 * The gate's event counts the open doors. Each door's event has a variable that tells if its door is one of them.
 * An older save has only the count, and then the first one is the south door.
 * An open door is hidden, or its edge would show under the stone. The save keeps that (SAVE_UpdateLevelWithSave). */
static int fit_upper_door(Drm *d, int number)
{
    const int south = number == SOUTH_DOOR, count = south ? 2 : DOORS_OPEN;
    long ev = find_event(d, number), unit = g32(d, L_UNIT_ID);
    const short state = (short)event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_GATE_EVENT, unit, 0);
    const short north = (short)event_object(d, ev, EVENT_ID_EVENT, NORTH_DOOR, unit, 0);
    const short own = (short)event_object(d, ev, EVENT_ID_EVENT, number, unit, 0), sound = door_sound(d, ev);
    const int group = south ? PRIESTESS_SOUTH_GROUP : PRIESTESS_NORTH_GROUP;
    const short door = (short)event_object(d, ev, EVENT_ID_TGROUP, group, unit, 0);
    const short waits[] = { 1, ANY, ATTR(ATTR_VARIABLE), 0, NUM(count - 1), AND };
    const short counts[] = { 1, ANY, ATTR(ATTR_VARIABLE), 0, NUM(count), SET };
    const short south_shut[] = { VARIABLE(state, 0), VARIABLE(north, 0), NUM(1), PLUS, AND };
    const short north_shut[] =
    {
        VARIABLE(north, 0), NUM(0), AND, VARIABLE(state, 0), NUM(1), AT_LEAST, END, VARIABLE(state, 0), NUM(DOORS_OPEN), LESS
    };
    const short opens[] =
    {
        VARIABLE(own, 0), NUM(1), SET, VARIABLE(state, 0), VARIABLE(state, 0), NUM(1), PLUS, SET, DOOR_MOVES(sound),
        TIMER(DOOR_OPEN), DOOR_STOPS(sound), OBJ(door), ATTR(ATTR_HIDE), NUM(1), SET
    };
    const Edit shut = { waits, COUNT(waits), NULL, 0, south ? south_shut : north_shut, south ? COUNT(south_shut) : COUNT(north_shut) };
    const Edit moves = { counts, COUNT(counts), NULL, 0, opens, COUNT(opens) };

    return (ev != 0) && edit_script(d, ev, E_CONDITIONS, 0, &shut, 1) && edit_script(d, ev, E_ACTIONS, 0, &moves, 1);
}

/* The gate shuts as the first part of her entrance, and no more when he comes in (event 1). The
 * entrance stays longer, and the fight's event goes on from its end. She is not in the spectral
 * realm, so it waits for him to leave it. */
static int fit_entrance(Drm *d)
{
    static const short starts[] = { IF }, material[] = { IF, IN_MATERIAL };
    static const Edit waits = { starts, COUNT(starts), NULL, 0, material, COUNT(material) };
    static const short seen[] = { 1, ANY, ATTR(ATTR_VARIABLE), 0, NUM(1), SET }, last[] = { TIMER(120) }, longer[] = { TIMER(ENTRANCE_TICKS) };
    static const short restore[] = { CAMERA(ATTR_RESTOREMODE) }, done[] = { DONE };
    long unit = g32(d, L_UNIT_ID), ev = find_event(d, ENTRANCE_EVENT), old = find_event(d, PRIESTESS_GATE_EVENT);
    const short state = (short)event_object(d, old, EVENT_ID_EVENT, PRIESTESS_GATE_EVENT, unit, 0);
    const short never[] = { IF, VARIABLE(state, 0), NUM(-1), AND, ENDIF };
    const short self = (short)event_object(d, ev, EVENT_ID_EVENT, ENTRANCE_EVENT, unit, 0), fight = (short)event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_FIGHT_EVENT, unit, 0);
    const short group = (short)event_object(d, ev, EVENT_ID_TGROUP, GATE_GROUP, unit, 0), sound = door_sound(d, ev);
    const short camera = room_object(d, ev, "campath", 1), target = room_object(d, ev, "campath", 2), gate = room_object(d, ev, "spldum", GATE);
    const short shuts[] =
    {
        VARIABLE(self, 0), NUM(1), SET, OBJ(group), ATTR(ATTR_UNHIDE), END, GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END,
        CAMERA_PATH(camera), CAMERA_TARGET(target), CAMERA_START, OBJ(gate), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(GATE_SHUT), SET,
        DOOR_MOVES(sound), TIMER(GATE_SHUT), DOOR_STOPS(sound), TIMER(70 - GATE_SHUT)
    };
    const short entered[] = { VARIABLE(fight, 0), NUM(ENTERED), SET };
    const Edit edit[] =
    {
        { seen, COUNT(seen), NULL, 0, shuts, COUNT(shuts) }, { last, COUNT(last), NULL, 0, longer, COUNT(longer) },
        { restore, COUNT(restore), done, COUNT(done), entered, COUNT(entered) }
    };

    if ((ev == 0) || (old == 0))
    {
        return 0;
    }

    set_script(d, old, E_CONDITIONS, 0, never, COUNT(never));

    return edit_script(d, ev, E_CONDITIONS, 0, &waits, 1) && edit_script(d, ev, E_ACTIONS, 0, edit, COUNT(edit));
}

/* An object of the list leaves for one of the fight: 1, or 0 for a list without it */
static int change_name(Drm *d, const char *from, const char *to)
{
    long at = ptr(d, L_OBJECTS);

    for (; (at != 0) && (at + 16 <= d->size) && (d->body[at] != 255); at += 16)
    {
        if (strcmp((const char *)d->body + at, from) == 0)
        {
            set_name16(d, at, to);
            return 1;
        }
    }

    return 0;
}

/* The Lost Levels' three prisoners become those of the fight, and nine more come. They
 * are in their cells only after the script calls them. */
static int add_prisoners(Drm *d)
{
    /* in the order of OLD_RONIN and the next ones */
    static const struct { const char *name, *object, *becomes; } old[] =
    {
        { "ronin", "fthrow", "stick" }, { "vlgra", "vlgra", "wrshp" }, { "hunter", "hunter", "knife" }
    };
    const int more = PRISONERS - COUNT(old);
    struct { short at[3], turn; } place[COUNT(old)];
    long it;
    int i, k;

    for (i = 0; i < COUNT(old); i++)
    {
        if (((it = find_intro(d, old[i].name, 1)) == 0) || !change_name(d, old[i].object, old[i].becomes))
        {
            return 0;
        }

        intro_place(d, it, place[i].at);
        place[i].turn = (short)g16(d, it + I_TURN);
        set_name16(d, it, "");
    }

    grow_intros(d, more);

    for (i = 0; (i < PRISONERS) && !d->bad; i++)
    {
        const Prisoner *p = &prisoner[i];

        /* the free ones: those without a name */
        it = find_intro(d, "", (i < COUNT(old)) ? 1 : 0);

        if (it == 0)
        {
            return 0;
        }

        put_intro(d, it, p->name, p->num, PRIESTESS_PRISONERS + i, (p->old != 0) ? place[p->old - 1].at : p->at);
        p16(d, it + I_TURN, (p->old != 0) ? place[p->old - 1].turn : p->turn);
        p32(d, it + I_FLAGS, NOT_YET);
        put_data(d, it, prisoner_data, COUNT(prisoner_data));
    }

    return !d->bad;
}

int priestess_fight(Drm *level, Bank *sounds)
{
    Drm *d = &level[UNDRCT17];
    long priestess = find_intro(d, "priests", 1);
    int i, k;

    if ((priestess == 0) || !renumber_intro(d, g32(d, priestess + I_ID), PRIESTESS_ID) || !add_prisoners(d))
    {
        return 0;
    }

    for (i = 0; i < COUNT(ledge); i++)
    {
        for (k = 0; (k < PRIESTESS_PLACES) && (ledge[i].at[k][2] != 0); k++)
        {
            add_plan_marker(d, ledge[i].at[k], PLAN_MARKER | PRIESTESS_PLACE(ledge[i].side, k));
        }
    }

    /* the scene of huba4 in which its door moves has the statement that reward_marker looks for */
    return bank_seed(&sounds[UNDRCT17], &sounds[HUBA4]) &&
           add_sounds(d, DOOR_SOUND_ID, middle, &level[HUBA4], reward_marker(&level[HUBA4]), &sounds[UNDRCT17], &sounds[HUBA4]) &&
           add_fight(d) && fit_entrance(d) &&
           fit_upper_door(d, SOUTH_DOOR) && fit_upper_door(d, NORTH_DOOR) &&
           priestess_story(d, &level[NIGHTA4], &sounds[UNDRCT17], &sounds[NIGHTA4]) && !d->bad;
}
