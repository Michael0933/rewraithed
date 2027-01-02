/*
 * -uncut: from 19:00 to 06:00, worshippers of the vampires are in the streets of the Human
 * Citadel. Each stands where a villager or a hunter stands by day. Without the day and night
 * cycle (daylight.c) they do not come.
 *
 * No build of the game has this swap. It is this port's own, after Raziel's two lines in city9
 * on the robed figures who move in the dark while the city sleeps.
 *
 * It changes the names in Level.introList before LoadLevelObjects (STREAM.c) reads them, so
 * nobody changes before the player's eyes. A worshipper keeps the person's UniqueID.
 *
 * Called from uncut_routes.c, uncut_undercity.c and uncut_tower_window.c at start-up, and from STREAM_FinishLoad in
 * STREAM.c and INSTANCE_IntroduceSavedInstanceWithIntro in INSTANCE.c (fixups).
 */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/SAVEINFO.h"
#include "daylight.h"
#include "uncut_daylight.h"
#include "port_options.h"

#include "uncut_routes.h"
#include "uncut_script.h"

#include <string.h>

INICommand *INSTANCE_GetIntroCommand(INICommand *command, int cmd);     /* INSTANCE.c */

#define WORSHIPPER      "wrshp"
#define HUNTER          "hunter"

/* --- the rooms load what a worshipper needs --- */

void citadel_objects(Drm *d)
{
    static const char *const names[] = { "human", "knife", "stick", WORSHIPPER };    /* his clips, and his two weapons */
    int i;

    for (i = 0; i < COUNT(names); i++)
    {
        add_object_name(d, names[i]);
    }
}

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    int i;

    (void)room;
    (void)sounds;

    for (i = 0; i < citadel_route.files; i++)
    {
        citadel_objects(&level[i]);
    }

    return NULL;        /* uncut_way refuses a room without a list */
}

/* uncut_undercity.c makes city9. city4 is not here, because the Spirit Forge needs one of its hunters. */
const Route citadel_route =
{
    {
        { "city2", NULL, NULL, NEW_LEVEL }, { "city8", NULL, NULL, NEW_LEVEL }, { "city14", NULL, NULL, NEW_LEVEL },
        { "city15", NULL, NULL, NEW_LEVEL }, { "city21", NULL, NULL, NEW_LEVEL }, { "cityout3", NULL, NULL, NEW_LEVEL },
        { "cityout4", NULL, NULL, NEW_LEVEL }, { "cityout5", NULL, NULL, NEW_LEVEL }, { "tower1", NULL, NULL, NEW_LEVEL },
        { "tower9", NULL, NULL, NEW_LEVEL }
    },
    10, change_rooms
};

/* --- who is there --- */

#define NIGHT           1900    /* GAMELOOP_GetTimeOfDay */
#define NOT_SAVED       0x10000 /* Intro.flags. On the disc only paths of cameras have it */

/* MON_ChangeBehavior */
enum { GUARDS = 7, PURSUES = 11 };

/* 1 for a room that loads the worshipper */
static int has_worshippers(const Level *level)
{
    const char *name = (const char *)level->objectNameList;

    while (((unsigned char)*name != 255) && (_stricmp(name, WORSHIPPER) != 0))
    {
        name += 16;
    }

    return (unsigned char)*name != 255;
}

void port_citadel_load(StreamUnit *unit)
{
    static const char *const people[] = { "vlgra", "vlgrb", "vlgrc", HUNTER };
    Level *level = unit->level;
    Intro *intro;
    int i;

    /* a prototype's city2 has worshippers beside its villagers, and stays as it is */
    if (!port_has_flag("-uncut") || !*port_daylight_option() || !uncut_way_made(WAY_CITADEL) || (GAMELOOP_GetTimeOfDay() != NIGHT) ||
        !has_worshippers(level))
    {
        return;
    }

    for (intro = level->introList; intro < &level->introList[level->numIntros]; intro++)
    {
        INICommand *triggered;

        for (i = 0; (i < COUNT(people)) && (_stricmp(intro->name, people[i]) != 0); i++)
        {
        }

        if (i == COUNT(people))
        {
            continue;
        }

        strcpy(intro->name, WORSHIPPER);
        intro->flags |= NOT_SAVED;

        triggered = INSTANCE_GetIntroCommand((INICommand *)intro->data, INI_TRIGGERED);

        if ((triggered != NULL) && (triggered->parameter[0] != GUARDS))
        {
            triggered->parameter[0] = PURSUES;
        }
    }
}

/* The save forgets a monster who lives, so another one can take his place. A body stays. */
int port_forget_living(SavedIntroWithIntro *saved, int *deleted)
{
    switch (((MonsterSaveInfo *)(saved + 1))->state)
    {
    case MONSTER_STATE_IMPALEDEATH:
    case MONSTER_STATE_GENERALDEATH:
    case MONSTER_STATE_DEAD:
    case MONSTER_STATE_TERRAINIMPALEDEATH:
        return 0;
    }

    SAVE_DeleteBlock((SavedBasic *)saved);
    *deleted = 1;

    return 1;
}

/* A hunter's record has his place and his state, but not his wounds. So a hunter who lives
 * loses nothing without it. */
int port_citadel_forgets(SavedIntroWithIntro *saved, Intro *intro, int *deleted)
{
    if (!port_has_flag("-uncut") || !(intro->flags & NOT_SAVED) || (strcmp(intro->name, WORSHIPPER) != 0))
    {
        return 0;
    }

    if (port_forget_living(saved, deleted))
    {
        return 1;
    }

    strcpy(intro->name, HUNTER);        /* a villager has no record: he comes back each time (INI_COMES_BACK) */

    return 0;
}
