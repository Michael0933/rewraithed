/*
 * -uncut: the Priestess' fight in the Undercity's last hall (undrct17). The gate shuts behind Raziel, and two
 * worshippers shut the upper doors. She lets three waves of enemies out of the cells, and one hit hurts her after
 * each wave. She goes to a gallery beside the hall for the next one, and flees to its door after the last.
 *
 * It writes the script, the enemies and the markers into a copy of the Lost Levels' room. EVENT.c runs the script.
 * The script gives her orders and waits for her answers (uncut_priestess.h), as in February 16's room. What she does
 * is in uncut_priestess.c. The talk, her end and the cameras are in uncut_priestess_story.c.
 *
 * Called from uncut_undercity.c.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_priestess_rooms.h"
#include "uncut_routes.h"

#define GATE_NUMBER     10      /* spldum: the gate, and 1 to 6 are the doors of the cells */
#define CELLS           6
#define PRISONERS       (PRIESTESS_WORSHIPPER - PRIESTESS_PRISONERS + PRIESTESS_WORSHIPPERS)
#define WAVES           3
#define DOOR_OPEN       60      /* frames of a cell's door, and of an upper one */
#define GATE_SHUT       50
#define GATE_SHOT       70
#define GATE_GROUP      9       /* the terrain that stops him at the shut gate */
#define ENTRANCE_TICKS  200     /* she needs 145 to the edge. The Lost Levels have 120 */
#define SIGNAL_TICKS    38      /* the shot in which she points */

/* the room's events */
#define DOORS_OPEN      3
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
/* its others. 2 told older saves that cells are open */
#define WAVE            VARIABLE(FIGHT, PRIESTESS_WAVE)      /* the waves so far */
#define TOLD            3
#define WAS_TOLD        VARIABLE(FIGHT, TOLD)   /* 1: the talk was. A fight that starts again keeps it, and the next one. */
#define SEEN            VARIABLE(FIGHT, 4)      /* 1: he saw her spell */

#define NOT_YET             0x8     /* Intro.flags: it waits for a script */
#define PLAN_MARKER         0x1000  /* the kind that PLANAPI_FindNodePositionInUnit finds as 5 */
#define PRIESTESS_PLACES    5       /* most plan markers of a gallery */

typedef struct
{
    const char *name;
    short num, wave;
    short side;                                     /* as in add_wave */
    short cell;
    short old;                                      /* it stands where this one does in the Lost Levels, or 0 */
    short at[3], to[2];                             /* its way out */
} Prisoner;

#define SOUTH           PRIESTESS_SOUTH
#define NORTH           PRIESTESS_NORTH

/* The Lost Levels' prisoners, from 1 */
enum { OLD_RONIN = 1, OLD_VILLAGER, OLD_HUNTER };

/* The waves, and the two worshippers at the levers. Those stand where only the bars are between them and the balcony,
 * and between them and the north gallery. A villager has no attacks and a hunter can be a friend, so no wave has
 * one. */
static const Prisoner prisoner[PRISONERS] =
{
    { "ronin", 1, 0, PRIESTESS_SIGNALLED, 6, OLD_RONIN, .to = { -751, 2180 } },
    { "ronin", 2, 1, SOUTH, 1, 0, { 600, -450, -2 }, { 498, -125 } },
    { "wrshp", 1, 1, SOUTH, 1, 0, { 400, -950, -2 }, { 498, -125 } },
    { "ronin", 3, 1, NORTH, 4, 0, { 600, 7177, -2 }, { 498, 6852 } },
    { "wrshp", 2, 1, NORTH, 4, 0, { 400, 7677, -2 }, { 498, 6852 } },
    { "ronin", 4, 2, SOUTH, 6, OLD_RONIN, .to = { -1342, 1589 } },
    { "wrshp", 3, 2, SOUTH, 1, 0, { 498, -725, -2 }, { 498, 500 } },
    { "ronin", 5, 2, SOUTH, 2, OLD_VILLAGER, .to = { 2385, 1544 } },
    { "ronin", 6, 2, NORTH, 3, 0, { 3385, 6183, -2 }, { 2385, 5183 } },
    { "wrshp", 4, 2, NORTH, 4, OLD_HUNTER, .to = { 498, 6227 } },
    { "ronin", 7, 2, NORTH, 5, 0, { -2342, 6138, -2 }, { -1342, 5138 } },
    { "wrshp", 5, WAVES, 0, 0, 0, { 2750, 625, 3200 }, { 482, 3396 } },
    { "wrshp", 6, WAVES, 0, 0, 0, { 3294, 1169, 3200 }, { 482, 3396 } }
};

/* INICommand, for a monster: an adult that hunts Raziel. With 9 no save keeps it, and its death is not for ever. */
static const short prisoner_data[] = { INI_AGE, 1, 1, 0, INI_TRIGGERED, 1, 11, 0, INI_COMES_BACK, 0, 0, 0 };

/* the rows of a monster's clips: how it waits in the cell, runs out and stands before the fight. `ticks` of the run */
typedef struct { short waits, runs, stands, ticks; } Rows;
static const Rows vampire = { 25, 1, 26, 48 }, worshipper = { 39, 9, 39, 40 };

#define ROARS               33      /* the vampire's */
#define WORSHIPPER_NODS     1       /* deep. Row 3 is a small one */
#define NOD_TICKS           48      /* of its 53. In the last ones he stands */
#define WORSHIPPER_WALKS    7       /* 12 a tick */
#define WORSHIPPER_WAITS    39
#define PULLS_LEVER         10      /* a clip that uncut_monster_clip.c gives him */

static const Rows *rows_of(const Prisoner *p)
{
    return (strcmp(p->name, "ronin") == 0) ? &vampire : &worshipper;
}

/* Where she appears, then her way. She stops 640 before the last place, in front of the gallery's door. A column
 * stands in the middle of each opening to the hall, so she is beside it. */
static const struct { short side, at[PRIESTESS_PLACES][3]; } ledge[] =
{
    { SOUTH, { { 850, 0, 3200 }, { 900, -800, 3200 }, { 2240, -940, 3200 } } },
    { NORTH, { { 850, 6800, 3200 }, { 900, 7700, 3200 }, { 3400, 6900, 3200 }, { 4850, 4900, 3200 }, { 4850, 1690, 3200 } } }
};

static const short middle[3] = { 500, 3400, 1600 };     /* of the hall, for the sound of all doors */

/* --- words --- */

#define STEP_IS(n)      IS(VARIABLE(FIGHT, 0), n)
#define STEP(n)         BECOMES(VARIABLE(FIGHT, 0), n)
#define ANSWERED(n)     SPECIAL(PRIESTESS_ID, n)
#define DOOR_MOVES(o)   SOUND(o, 3, ATTR_START), END
#define DOOR_STOPS(o)   SOUND(o, 1, ATTR_START), END
#define SWITCH(o, a)    OBJ(o), ATTR(a), NUM(1), SET
#define ALL_WAIT        GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END

/* The end of a short scene: he goes on from where he stands (HOLDS_RAZIEL) */
#define GO_ON \
    CAMERA(ATTR_RESTOREMODE), END, GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, PLAYER, ATTR(ATTR_STARTCONTROL), END

/* --- the waves --- */

/* one of a wave that comes to `side` (add_wave) */
static int is_in(const Prisoner *p, int wave, int side)
{
    return (p->wave == wave) && (p->side == side);
}

/* The doors of the wave's cells open, and shut when all are out */
static void move_cells(Stage *s, int wave, int side, int frame)
{
    int i;

    WORDS(s, DOOR_MOVES(DOOR_SOUND_ID));

    for (i = 0; i < PRISONERS; i++)
    {
        /* two in one cell: one time */
        if (is_in(&prisoner[i], wave, side) && ((i == 0) || (prisoner[i - 1].cell != prisoner[i].cell)))
        {
            WORDS(s, ON_PATH((int)object_id(s->d, "spldum", prisoner[i].cell), ATTR_PLAYTO, frame));
        }
    }
}

/* The wave runs out of its cells, and the doors shut behind it. `side` is as in add_wave. */
static void run_out(Stage *s, int wave, int side, Setup camera)
{
    const int first = wave == 0, starts = first ? 38 : 36, shuts = first ? 66 : 64, ends = first ? 128 : 124;
    int now = 0, tick, i;

    stage_cut(s, camera);
    move_cells(s, wave, side, DOOR_OPEN);

    for (tick = 1; tick <= ends; tick++)
    {
        for (i = 0; i < PRISONERS; i++)
        {
            const Prisoner *p = &prisoner[i];
            const Rows *row = rows_of(p);
            const int second = (i > 0) && (prisoner[i - 1].cell == p->cell);        /* it stands behind the other one */
            const int runs = starts + (second ? 8 : 0), stands = runs + row->ticks + (second ? 10 : 0);

            if (is_in(p, wave, side) && ((tick == runs) || (tick == stands)))
            {
                stage_until(s, &now, tick);
                WORDS(s, REPEATS(PRIESTESS_PRISONERS + i, (tick == runs) ? row->runs : row->stands));
            }
        }

        if ((tick == DOOR_OPEN) || (tick == shuts + DOOR_OPEN))
        {
            stage_until(s, &now, tick);
            WORDS(s, DOOR_STOPS(DOOR_SOUND_ID));
        }

        if (tick == shuts)
        {
            stage_until(s, &now, tick);
            move_cells(s, wave, side, 0);
        }
    }

    stage_until(s, &now, ends);
}

/* Her first spell. She casts by herself, and waits with the trance until the scene gives her back. */
static void show_spell(Stage *s, const PriestessShots *shots)
{
    stage_cut(s, shots->gathers);
    WORDS(s, TIMER(14), ORDER(PRIESTESS_CAST), TIMER(38));
    stage_cut(s, shots->casts);
    WORDS(s, TIMER(53));
    stage_cut(s, shots->servant);
    WORDS(s, TIMER(4), PLAYS(PRIESTESS_PRISONERS, ROARS), TIMER(40), REPEATS(PRIESTESS_PRISONERS, vampire.stands),
        TIMER(16), FREES(PRIESTESS_ID));
    stage_cut(s, shots->barrier);
    WORDS(s, TIMER(60), GO_ON, BECOMES(SEEN, 1));
}

/* At her signal the wave comes into its cells, and the short scene starts. Then she casts, and the wave is free.
 * `side` is one of her answers: a gallery, or the signal itself for a wave that is the same on both. `seen`: the
 * variable, which only the first wave finds 0. */
static void add_wave(Stage *s, const PriestessShots *shots, int wave, int side, int seen)
{
    int i;

    WORDS(s, HOLDS_RAZIEL);

    for (i = 0; i < PRISONERS; i++)
    {
        if (is_in(&prisoner[i], wave, side))
        {
            WORDS(s, COMES(PRIESTESS_PRISONERS + i));
        }
    }

    WORDS(s, TIMER(2), ALL_WAIT);       /* they are there, and hear the script */

    for (i = 0; i < PRISONERS; i++)
    {
        if (is_in(&prisoner[i], wave, side))
        {
            WORDS(s, REPEATS(PRIESTESS_PRISONERS + i, rows_of(&prisoner[i])->waits));
        }
    }

    run_out(s, wave, side, (wave == 0) ? shots->gate : shots->wide[wave - 1][side == NORTH]);

    if (seen)
    {
        WORDS(s, GO_ON, ORDER(PRIESTESS_CAST));
    }
    else
    {
        show_spell(s, shots);
    }

    WORDS(s, BECOMES(WAVE, wave + 1), STEP(COMES_OUT));
    ACTION_IF(s, STEP_IS(WAITS_SIGNAL), IN_MATERIAL, ANSWERED(PRIESTESS_SIGNALLED), IS(WAVE, wave), IS(SEEN, seen), ANSWERED(side));
}

/* The wave is dead: her barrier falls in the picture. The order clears her answers, and only then the next step looks at them. */
static void wake_her(Stage *s, Setup camera)
{
    WORDS(s, HOLDS_RAZIEL);
    stage_cut(s, camera);
    WORDS(s, TIMER(15), ORDER(PRIESTESS_WAKE), TIMER(45), GO_ON, STEP(WAITS_HIT));
}

/* --- the fight --- */

static void add_fight(Stage *s, const PriestessShots *shots)
{
    static const struct { int side, event; } end[] = { { SOUTH, PRIESTESS_SOUTH_EVENT }, { NORTH, PRIESTESS_NORTH_EVENT } };
    const int gate = (int)object_id(s->d, "spldum", GATE_NUMBER);
    const int lever[2] = { (int)object_id(s->d, "plswtch", 1), (int)object_id(s->d, "plswtch", 2) };
    int i;

    stage_event(s, PRIESTESS_FIGHT_EVENT);

    /* A save from before the fight can have the switches unlocked. He gets Possession only from the fight, so it
     * starts there too. In the same frame the next ones see it. */
    WORDS(s, BECOMES(VARIABLE(GATE, 0), 0));
    ACTION_IF(s, ROOM_LOADED, VARIABLE(GATE, 0), NUM(1), AT_LEAST, END, IS_LESS(VARIABLE(FIGHT, 0), DEFEATED));

    WORDS(s, STEP(BEFORE), BECOMES(WAVE, 0), BECOMES(VARIABLE(EVENT_NO(PRIESTESS_ENTRANCE_EVENT), 0), 0), ON_PATH(gate, ATTR_KEYFRAME, 0));

    for (i = 1; i <= CELLS; i++)
    {
        WORDS(s, ON_PATH((int)object_id(s->d, "spldum", i), ATTR_KEYFRAME, 0));
    }

    ACTION_IF(s, ROOM_LOADED, IS(VARIABLE(GATE, 0), 0));

    /* the upper doors: open until the worshippers have shut them, and the levers with them */
    WORDS(s, GONE(GROUP_NO(PRIESTESS_SOUTH_GROUP)), GONE(GROUP_NO(PRIESTESS_NORTH_GROUP)));
    WORDS(s, SWITCH(lever[0], ATTR_SWITCHON), SWITCH(lever[1], ATTR_SWITCHON));
    ACTION_IF(s, ROOM_LOADED, IS(VARIABLE(GATE, 0), 0), IS(WAS_TOLD, 0));
    WORDS(s, SHOW(GROUP_NO(PRIESTESS_SOUTH_GROUP)), SHOW(GROUP_NO(PRIESTESS_NORTH_GROUP)));
    WORDS(s, SWITCH(lever[0], ATTR_SWITCHOFF), SWITCH(lever[1], ATTR_SWITCHOFF));
    ACTION_IF(s, ROOM_LOADED, IS(VARIABLE(GATE, 0), 0), IS(WAS_TOLD, 1));

    WORDS(s, ON_PATH(gate, ATTR_KEYFRAME, 0), DESTROYS(PRIESTESS_ID, 1));
    ACTION_IF(s, ROOM_LOADED, VARIABLE(GATE, 0), NUM(1), AT_LEAST, END);
    WORDS(s, WORSHIPPERS_COME);
    ACTION_IF(s, ROOM_LOADED, VARIABLE(GATE, 0), NUM(1), AT_LEAST, END, IS_LESS(VARIABLE(GATE, 0), DOORS_OPEN));

    /* the entrance is over: the talk, or only its end, in which she signals */
    WORDS(s, STEP(TALKS), BECOMES(WAS_TOLD, 1), CALL(EVENT_NO(PRIESTESS_TALK_EVENT)));
    ACTION_IF(s, STEP_IS(ENTERED), IS(WAS_TOLD, 0));
    WORDS(s, STEP(TALKS), ORDER(PRIESTESS_SIGNAL), TIMER(SIGNAL_TICKS), STEP(CALLED));
    ACTION_IF(s, STEP_IS(ENTERED), IS(WAS_TOLD, 1));

    /* The first wave's scene follows at once, and gives him back. But his health can end in the talk. */
    WORDS(s, STEP(WAITS_SIGNAL));
    ACTION_IF(s, STEP_IS(CALLED), IN_MATERIAL);
    WORDS(s, STEP(WAITS_SIGNAL), GO_ON);
    ACTION_IF(s, STEP_IS(CALLED), GAME, ATTR(ATTR_SPECTRAL), END);

    add_wave(s, shots, 0, PRIESTESS_SIGNALLED, 0);
    add_wave(s, shots, 0, PRIESTESS_SIGNALLED, 1);

    for (i = 1; i < WAVES; i++)
    {
        add_wave(s, shots, i, SOUTH, 1);
        add_wave(s, shots, i, NORTH, 1);
    }

    /* A monster hears nothing in the other realm, and his health can end in the scene before this */
    WORDS(s, GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, STEP(WAITS_WAVE));
    ACTION_IF(s, STEP_IS(COMES_OUT), IN_MATERIAL);

    wake_her(s, shots->balconyStun);
    ACTION_IF(s, STEP_IS(WAITS_WAVE), IN_MATERIAL, ANSWERED(PRIESTESS_ALONE), IS(WAVE, 1));

    for (i = 0; i < COUNT(end); i++)
    {
        wake_her(s, shots->stun[i]);
        ACTION_IF(s, STEP_IS(WAITS_WAVE), IN_MATERIAL, ANSWERED(PRIESTESS_ALONE), ANSWERED(end[i].side));
    }

    /* she goes to the next gallery and signals there without an order */
    WORDS(s, STEP(WAITS_SIGNAL));
    ACTION_IF(s, STEP_IS(WAITS_HIT), ANSWERED(PRIESTESS_HURT), IS_LESS(WAVE, WAVES));
    WORDS(s, ORDER(PRIESTESS_FLEE), STEP(FLEES));
    ACTION_IF(s, STEP_IS(WAITS_HIT), ANSWERED(PRIESTESS_HURT), IS(WAVE, WAVES));

    /* she is at the door */
    for (i = 0; i < COUNT(end); i++)
    {
        WORDS(s, STEP(ENDS), CALL(EVENT_NO(end[i].event)));
        ACTION_IF(s, STEP_IS(FLEES), IN_MATERIAL, ANSWERED(PRIESTESS_AT_DOOR), ANSWERED(end[i].side));
    }
}

static short door_sound(Drm *d, long ev)
{
    return (short)event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), DOOR_SOUND_ID);
}

/* An upper door sounds, and opens by its own switch alone. In the Lost Levels the north one waits for the south one.
 * The gate's event counts the open doors. Each door's event has a variable that tells if its door is one of them. An
 * older save has only the count, and then the first one is the south door. An open door is hidden, or its edge would
 * show under the stone. The save keeps that (SAVE_UpdateLevelWithSave). */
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

/* --- the entrance --- */

/* The corner behind the bars. Its two halves are mirrors, and so are the places in it. */
static void mirror(short to[3], const short at[3])
{
    to[0] = (short)(3919 - at[1]);
    to[1] = (short)(3919 - at[0]);
    to[2] = at[2];
}

/* The markers of the two worshippers. The first three are south, and the next ones are their mirrors */
enum { STARTS, STANDS_AT, LEVER, PLACES, GATE_IN = 2 * PLACES, ENTRANCE_MARKERS };
static const short worshipper_place[PLACES][3] = { { 3119, 518, 3200 }, { 2502, -262, 3200 }, { 2353, -49, 3200 } };
static const short gate_in[3] = { 3300, 3410, -1 }, hall_middle[3] = { 482, 3396, 0 };

/* The camera goes to the side. In the north half the game draws nothing for a camera east of about 4,750. */
static const PathKey two_worshippers[2][2] =
{
    { { 66, { 4750, -1150, 3850 } }, { 0, { 5050, -750, 3850 } } }, { { 66, { 3000, 900, 3440 } }, { 0, { 3000, 900, 3440 } } }
};
/* Of the south one, from the other one's side: a nod does not show from behind */
static const PathKey nods[2][2] =
{
    { { 50, { 2980, -40, 3650 } }, { 0, { 2920, -60, 3655 } } }, { { 50, { 2465, -245, 3640 } }, { 0, { 2465, -245, 3640 } } }
};
/* over the shoulder of the south one */
static const PathKey both_levers[2][2] =
{
    { { 45, { 2250, -900, 3680 } }, { 0, { 2290, -860, 3670 } } }, { { 45, { 2720, -17, 3470 } }, { 0, { 2740, -10, 3470 } } }
};
/* the south door */
static const PathKey falls[2][2] =
{
    { { 40, { 3850, -770, 3760 } }, { 0, { 3658, -762, 3706 } } }, { { 40, { 2050, -676, 3620 } }, { 0, { 2035, -687, 3597 } } }
};

static void half_cut(Stage *s, const PathKey shot[2][2], int north)
{
    PathKey key[2][2];
    int i;

    memcpy(key, shot, sizeof(key));

    for (i = 0; north && (i < 4); i++)
    {
        mirror(key[i / 2][i % 2].at, shot[i / 2][i % 2].at);
    }

    stage_shot(s, key[0], key[1]);
}

/* An open door is hidden, and its mover is at the start. The mover moves the group by its own way, so it goes up first. */
static void drop_door(Stage *s, int number, int group)
{
    const int mover = (int)object_id(s->d, "spldum", number);

    WORDS(s, ON_PATH(mover, ATTR_KEYFRAME, DOOR_OPEN), SHOW(GROUP_NO(group)), ON_PATH(mover, ATTR_PLAYTO, 0));
}

/* The two worshippers shut the upper doors. Each one nods to the other, and they pull their levers at one time. */
static void add_worshippers(Stage *s)
{
    static const struct { int number, group; } door[2] = { { 9, PRIESTESS_SOUTH_GROUP }, { 8, PRIESTESS_NORTH_GROUP } };
    int i;

    for (i = 0; i < 2; i++)
    {
        WORDS(s, HOLDS(WORSHIPPER_1 + i));
        stage_stand(s, WORSHIPPER_1 + i, WORSHIPPER_PLACE_ID + i * PLACES + STARTS);
        WORDS(s, REPEATS(WORSHIPPER_1 + i, WORSHIPPER_WALKS));
    }

    half_cut(s, two_worshippers, 0);
    WORDS(s, TIMER(66));

    for (i = 0; i < 2; i++)
    {
        stage_stand(s, WORSHIPPER_1 + i, WORSHIPPER_PLACE_ID + i * PLACES + STANDS_AT);
        WORDS(s, REPEATS(WORSHIPPER_1 + i, WORSHIPPER_WAITS));
    }

    for (i = 0; i < 2; i++)
    {
        const int other = WORSHIPPER_PLACE_ID + !i * PLACES + STANDS_AT, looks = (i == 0) ? 4 : 2;     /* the answer comes sooner */

        half_cut(s, nods, i);
        WORDS(s, TIMER(looks), OBJ(WORSHIPPER_1 + i), ATTR(ATTR_LOOKAT), OBJ(other), ATTR(ATTR_POSITION), SET,
            TIMER(looks + 4), PLAYS(WORSHIPPER_1 + i, WORSHIPPER_NODS), TIMER(NOD_TICKS), REPEATS(WORSHIPPER_1 + i, WORSHIPPER_WAITS));
    }

    half_cut(s, both_levers, 0);
    WORDS(s, OBJ(WORSHIPPER_1), ATTR(ATTR_STOPLOOKAT), END, OBJ(WORSHIPPER_2), ATTR(ATTR_STOPLOOKAT), END, TIMER(10),
        SWITCH((int)object_id(s->d, "plswtch", 1), ATTR_SWITCHOFF), PLAYS(WORSHIPPER_1, PULLS_LEVER),
        SWITCH((int)object_id(s->d, "plswtch", 2), ATTR_SWITCHOFF), PLAYS(WORSHIPPER_2, PULLS_LEVER), TIMER(22),
        REPEATS(WORSHIPPER_1, WORSHIPPER_WAITS), REPEATS(WORSHIPPER_2, WORSHIPPER_WAITS), TIMER(3));

    for (i = 0; i < 2; i++)
    {
        drop_door(s, door[i].number, door[i].group);
    }

    /* the doors start before their shots, or the first second would show no door */
    WORDS(s, DOOR_MOVES(DOOR_SOUND_ID), TIMER(10));
    half_cut(s, falls, 0);
    WORDS(s, TIMER(30));
    half_cut(s, falls, 1);
    WORDS(s, TIMER(DOOR_OPEN - 10 - 30), DOOR_STOPS(DOOR_SOUND_ID), TIMER(20), DESTROYS(WORSHIPPER_1, 1), DESTROYS(WORSHIPPER_2, 1));
}

/* the event's own action stays, and does not start any more */
static void never(Stage *s, int event)
{
    static const short condition[] = { IF, IS(VARIABLE(GATE, 0), -1), ENDIF };

    stage_event(s, event);
    stage_when(s, 0, condition, COUNT(condition));
}

/* the words `from` to `to` of a script of the event that the stage has */
static void old_words(Stage *s, const short *w, int from, int to)
{
    if ((from < 0) || (to < from) || (s->n + to - from > STAGE_WORDS))
    {
        s->d->bad = 1;
        return;
    }

    memcpy(s->w + s->n, w + from, (size_t)(to - from) * sizeof(*w));
    s->n += to - from;
}

/* The gate shuts as the first part of her entrance, and no more when he comes in (event 1). The entrance stays
 * longer, and the fight's event goes on from its end. She is not in the spectral realm, so it waits for him to leave
 * it. It starts everywhere in the hall, or he could go round the middle, climb to her balcony and glide to an open
 * door. The first time he walks in while the gate shuts, and the two worshippers follow. 1, or 0. */
static int fit_entrance(Stage *s)
{
    enum { HALF_HALL = 2813, HALL_HEIGHT = 640 };       /* from its middle to 400 before the gate, and under her balcony */
    static const short last[] = { TIMER(120) };
    static const short seen[] = { 1, ANY, ATTR(ATTR_VARIABLE), 0, NUM(1), SET }, restore[] = { CAMERA(ATTR_RESTOREMODE) };
    const int gate = (int)object_id(s->d, "spldum", GATE_NUMBER), first = (int)object_id(s->d, "marker", 1);
    const int entrance = EVENT_NO(PRIESTESS_ENTRANCE_EVENT);
    const Setup camera = { (int)object_id(s->d, "campath", 1), (int)object_id(s->d, "campath", 2) };
    short place[ENTRANCE_MARKERS][3];
    int told, i, n = 0, from, to, end;
    long ev = find_event(s->d, PRIESTESS_ENTRANCE_EVENT);
    short *w;

    if ((ev == 0) || (find_event(s->d, PRIESTESS_GATE_EVENT) == 0) ||
        ((w = script_words(s->d, ptr(s->d, ptr(s->d, ev + E_ACTIONS)), &n)) == NULL))
    {
        return 0;
    }

    for (i = 0; i < PLACES; i++)
    {
        memcpy(place[i], worshipper_place[i], sizeof(place[i]));
        mirror(place[PLACES + i], worshipper_place[i]);
    }

    for (i = 0; i < 2 * PLACES; i++)
    {
        /* each looks at the lever, and the one who starts there at his place beside it */
        const int looks_at = i - i % PLACES + ((i % PLACES == STARTS) ? STANDS_AT : LEVER);

        stage_put(s, WORSHIPPER_PLACE_ID + i, "marker", ENTRANCE_NUMBER + i, place[i], stage_turn(place[i], place[looks_at]));
    }

    stage_put(s, WORSHIPPER_PLACE_ID + GATE_IN, "marker", ENTRANCE_NUMBER + GATE_IN, gate_in, stage_turn(gate_in, hall_middle));

    never(s, PRIESTESS_GATE_EVENT);
    never(s, PRIESTESS_ENTRANCE_EVENT);       /* its words are in the two actions below */
    from = find_statement(w, n, 0, seen, COUNT(seen));
    to = find_statement(w, n, 0, last, COUNT(last));
    end = find_statement(w, n, 0, restore, COUNT(restore));

    if ((from < 0) || (to < from) || (end < to))
    {
        free(w);
        return 0;
    }

    for (told = 1; told >= 0; told--)
    {
        old_words(s, w, 2, from);       /* he stands still */
        WORDS(s, BECOMES(VARIABLE(entrance, 0), 1), SHOW(GROUP_NO(GATE_GROUP)), GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END);

        if (!told)
        {
            WORDS(s, WORSHIPPERS_COME, WALKS_ON(WORSHIPPER_PLACE_ID + GATE_IN, first));
        }

        stage_cut(s, camera);
        WORDS(s, ON_PATH(gate, ATTR_PLAYTO, GATE_SHUT), DOOR_MOVES(DOOR_SOUND_ID), TIMER(GATE_SHUT),
            DOOR_STOPS(DOOR_SOUND_ID), TIMER(GATE_SHOT - GATE_SHUT));

        if (!told)
        {
            add_worshippers(s);
        }

        old_words(s, w, statement_end(w, n, from), to);
        WORDS(s, TIMER(ENTRANCE_TICKS));
        old_words(s, w, statement_end(w, n, to), end);
        WORDS(s, STEP(ENTERED));

        ACTION_IF(s, IN_MATERIAL, IS(VARIABLE(entrance, 0), 0), IS(WAS_TOLD, told), RAZIEL_IN(first, HALF_HALL, HALF_HALL, HALL_HEIGHT));
    }

    free(w);

    return !s->d->bad;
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

/* The Lost Levels' three prisoners become those of the fight, and the others come. They are in their cells only after
 * the script calls them. */
static int add_prisoners(Drm *d)
{
    /* in the order of OLD_RONIN and the next ones */
    static const struct { const char *name, *object, *becomes; } old[] =
    {
        { "ronin", "fthrow", "stick" }, { "vlgra", "vlgra", "wrshp" }, { "hunter", "hunter", "knife" }
    };
    short place[COUNT(old)][3];
    long it;
    int i;

    for (i = 0; i < COUNT(old); i++)
    {
        if (((it = find_intro(d, old[i].name, 1)) == 0) || !change_name(d, old[i].object, old[i].becomes))
        {
            return 0;
        }

        intro_place(d, it, place[i]);
        set_name16(d, it, "");
    }

    grow_intros(d, PRISONERS - COUNT(old));

    for (i = 0; (i < PRISONERS) && !d->bad; i++)
    {
        const Prisoner *p = &prisoner[i];
        const short *at = (p->old != 0) ? place[p->old - 1] : p->at, to[3] = { p->to[0], p->to[1], 0 };

        /* the free ones: those without a name */
        it = find_intro(d, "", (i < COUNT(old)) ? 1 : 0);

        if (it == 0)
        {
            return 0;
        }

        put_intro(d, it, p->name, p->num, PRIESTESS_PRISONERS + i, at);
        p16(d, it + I_TURN, stage_turn(at, to));
        p32(d, it + I_FLAGS, NOT_YET);
        put_data(d, it, prisoner_data, COUNT(prisoner_data));
    }

    return !d->bad;
}

int priestess_fight(Drm *level, Bank *sounds)
{
    enum { ENTRANCE_OBJECTS = ENTRANCE_MARKERS + 2 * 6 };       /* the markers, and the cameras of the two worshippers */
    Drm *d = &level[UNDRCT17];
    long priestess = find_intro(d, "priests", 1);
    PriestessShots shots;
    Stage s;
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
    if (!bank_seed(&sounds[UNDRCT17], &sounds[HUBA4]) ||
        !add_sounds(d, DOOR_SOUND_ID, middle, &level[HUBA4], reward_marker(&level[HUBA4]), &sounds[UNDRCT17], &sounds[HUBA4]))
    {
        return 0;
    }

    stage_open(&s, d, STORY_OBJECTS + ENTRANCE_OBJECTS, CAMERA_ID, FIRST_NUMBER);

    if (!priestess_story(&s, &shots, &level[NIGHTA4], &sounds[UNDRCT17], &sounds[NIGHTA4]))
    {
        return 0;
    }

    add_fight(&s, &shots);

    return fit_entrance(&s) && fit_upper_door(d, SOUTH_DOOR) && fit_upper_door(d, NORTH_DOOR) && stage_close(&s);
}
