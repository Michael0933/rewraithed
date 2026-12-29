/* What each row of the port's achievements needs, by the scripts and the objects of the
 * disc. It does not come from the list (achievement_list.c). The challenges are not here. */
#ifndef REWRAITHED_TEST_ACHIEVEMENT_ROWS_H
#define REWRAITHED_TEST_ACHIEVEMENT_ROWS_H

#include "check.h"

enum { BOTH, ONLY_RETAIL, ONLY_UNCUT };
enum { ALL_GOALS = 1, ONE_GOAL };

typedef struct { int unit, event, variable, least; } Goal;

typedef struct
{
    const char *title;
    int mode, need;
    Goal at[6];
    int gates;                  /* the first ones of `gate`, instead of `at` */
    unsigned long abilities;
    int health, energy, opinion;
} Row;

static const Row row[] =
{
    { "Become Manifest", BOTH, .need = ALL_GOALS, .at = { { 1534, 1, 0, 1 } } },
    { "End of an Age", BOTH, .need = ALL_GOALS, .at = { { 31450, 1, 0, 1 } } },
    { "Charnel House", BOTH, .need = ONE_GOAL, .at = { { 992, 2, 0, 1 }, { 992, 4, 0, 1 } } },
    { "Released", BOTH, .need = ALL_GOALS, .at = { { 21001, 1, 0, 2 } } },
    { "Wayward Son", BOTH, .need = ALL_GOALS, .at = { { 31442, 1, 4, 2 } } },
    { "Holy Weapon", BOTH, .need = ALL_GOALS, .at = { { -4791, 2, 0, 1 } } },
    { "Step Forward, Morsel", BOTH, .need = ALL_GOALS, .at = { { -4744, 4, 4, 2 } } },
    { "Murderers Enshrined", BOTH, .need = ALL_GOALS, .at = { { -1703, 1, 0, 1 } } },
    { "You Shall Not Pass", BOTH, .need = ALL_GOALS, .at = { { 6738, 1, 4, 1 } } },
    { "Undone", BOTH, .need = ALL_GOALS, .at = { { 21388, 1, 4, 4 } } },
    { "Silent City", BOTH, .need = ALL_GOALS, .at = { { -27823, 1, 2, 1 } } },
    { "Burned with Shame", BOTH, .need = ALL_GOALS, .at = { { -27820, 2, 1, 1 } } },
    { "Pot of Visions", BOTH, .need = ALL_GOALS, .at = { { -26866, 3, 0, 1 } } },
    { "Echo of Future Events", BOTH, .need = ALL_GOALS,
        .at = { { -23393, 1, 0, 1 }, { -23391, 1, 0, 1 }, { -23389, 1, 0, 1 }, { -23387, 1, 0, 1 }, { -23385, 1, 0, 1 }, { -23383, 1, 0, 1 } } },
    { "Time-Spanned Soul", BOTH, .need = ALL_GOALS, .at = { { -23395, 4, 3, 2 } } },
    { "Beyond the Maelstrom", BOTH, .need = ALL_GOALS, .at = { { 18513, 1, 0, 1 } } },
    { "Utter Desolation", BOTH, .need = ALL_GOALS, .at = { { 7002, 1, 0, 1 } } },
    { "Guardian of the Mind", BOTH, .need = ALL_GOALS, .at = { { 6440, 1, 1, 1 } } },
    { "Beacon for No One", BOTH, .need = ALL_GOALS, .at = { { 1869, 1, 4, 1 } } },
    { "Vampire Plague", BOTH, .need = ONE_GOAL, .at = { { 21858, 1, 1, 1 }, { 21860, 1, 0, 1 } } },
    { "Thin as Air", ONLY_RETAIL, .need = ALL_GOALS, .at = { { 3413, 1, 1, 2 } } },
    { "Deadly Hymn", BOTH, .need = ALL_GOALS, .at = { { -4763, 1, 0, 3 } } },
    { "Currents of Time", BOTH, .need = ALL_GOALS, .at = { { -26863, 4, 3, 3 } } },
    { "Laying a Path", BOTH, .need = ONE_GOAL, .gates = 13 },
    { "Across Great Spans", BOTH, .need = ALL_GOALS, .gates = 14 },
    { "Lore of Force", BOTH, .abilities = 0x40000 },
    { "Lore of Stone", BOTH, .abilities = 0x80000 },
    { "Lore of Sound", BOTH, .abilities = 0x100000 },
    { "Lore of Water", BOTH, .abilities = 0x200000 },
    { "Lore of Fire", BOTH, .abilities = 0x400000 },
    { "Lore of Sunlight", BOTH, .abilities = 0x800000 },
    { "Elemental Lore", ONLY_RETAIL, .abilities = 0xfc0000 },
    { "Baptized in Fire", BOTH, .need = ONE_GOAL, .at = { { 21429, 1, 0, 2 }, { 7008, 1, 0, 2 } }, .abilities = 0x8000 },
    { "Complete the Emblem", BOTH, .health = 5 },
    { "Augment Your Strength", BOTH, .health = 15 },
    { "Sparingly and Wisely", BOTH, .energy = 5 },
    { "Become Like Gods", BOTH, .opinion = 25 },
    { "Frozen Wastes", ONLY_UNCUT, .need = ALL_GOALS, .at = { { -10926, 2, 0, 1 } } },
    { "Into the Abyss", ONLY_UNCUT, .need = ALL_GOALS, .at = { { -10922, 1, 0, 2 } } },
    { "Human Architects", ONLY_UNCUT, .need = ALL_GOALS, .at = { { -29849, 1, 0, 3 }, { -29847, 1, 0, 3 }, { -29840, 1, 0, 3 } } },
    { "Long Service", ONLY_UNCUT, .need = ALL_GOALS, .at = { { -29835, 1, 0, 1 } }, .abilities = 0x80 },
    { "Well-Fortified", ONLY_UNCUT, .need = ALL_GOALS, .at = { { -29835, 1, 0, 3 } } },
    { "Lore of Spirit", ONLY_UNCUT, .abilities = 0x2000000 },
    { "Forbidden Truths", ONLY_UNCUT, .abilities = 0x2fc0000 },
    { "Baptized in Sunlight", ONLY_UNCUT, .abilities = 0x1000 },
    { "Baptized in Water", ONLY_UNCUT, .abilities = 0x2000 },
    { "Baptized in Stone", ONLY_UNCUT, .abilities = 0x4000 },
    { "Baptized in Spirit", ONLY_UNCUT, .abilities = 0x10000 },
    { "Baptized in Sound", ONLY_UNCUT, .abilities = 0x20000 },
    { "Elemental Fonts", ONLY_UNCUT, .abilities = 0x3f000 }
};

static const int gate[] = { 15047, 7004, 1001, 3410, -4741, -4737, 6454, 390, 21425, 1871, 7032, -26875, -23379, -9232 };
static const int health[] = { 4817, 1492, 6022, 4552, 789, 4194, 1605, 6263, 5868, 859, 994, 2973, 917, 3170, 3923 };
static const int energy[] = { 2598, 5211, 2218, 4202, 2334 };

static Goal goal_of(const Row *r, int n)
{
    return (r->gates != 0) ? (Goal){ gate[n], 1, 0, 1 } : r->at[n];
}

static int goals(const Row *r)
{
    int n = r->gates;

    while ((r->gates == 0) && (n < COUNT(r->at)) && (r->at[n].event != 0))
    {
        n++;
    }

    return n;
}

#endif
