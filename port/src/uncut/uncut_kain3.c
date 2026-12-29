/*
 * -uncut: the third fight with Kain, in the Retreat. He meets Raziel in the hall (uncut_kain3_hall.c). The arena
 * behind it has a source of each element (uncut_kain3_arena.c), as he feels each one only one time
 * (uncut_kain3_fight.c). Ariel gives her life for the last blow (uncut_kain3_scene.c).
 *
 * This file names the rooms that change, as uncut_lair_retreat.c has made them, and those that give something.
 * When one is missing or not as expected, the Retreat stays as it is without the fight.
 *
 * Called from uncut_routes.c at start-up.
 */
#include "uncut_kain3.h"
#include "uncut_routes.h"

enum
{
    RETREAT3, RETREAT5, RETREAT6, RETREAT7,
    CHRONO1, MOVIE4, MOVIE6, CATHY55, TOMPIL3, CATHY44, ALUKA6, DISC_NIGHTA4, MRLOCK8, SKINNR13, TOWER2, FILES
};

static const char *change(Drm *level, LinkRoom *room, Bank *sounds)
{
    const Kain3Sources from =
    {
        .chrono = &level[CHRONO1], .vision = &level[MOVIE4], .fire = &level[CATHY55], .stone = &level[TOMPIL3], .sound = &level[CATHY44],
        .windows = &level[ALUKA6], .fountain = &level[MRLOCK8], .souls = &level[DISC_NIGHTA4],
        .windowSounds = &sounds[ALUKA6], .soulSounds = &sounds[DISC_NIGHTA4], .bank = &sounds[RETREAT3]
    };
    unsigned char *const block[2] = { room[RETREAT3].image, room[RETREAT5].image };
    Drm *arena = &level[RETREAT3];
    Stage s;

    if (!kain3_hall(&level[RETREAT7], &level[RETREAT6], &level[CHRONO1], &level[MOVIE6]))
    {
        return "retreat7, retreat6, or the meeting of the Chronoplast is not as expected";
    }

    if (!kain3_pictures(block, &level[MRLOCK8], room[MRLOCK8].image, room[TOWER2].image, room[SKINNR13].image))
    {
        return "the pictures of mrlock8 are not as expected";
    }

    /* without the signal a fight that he leaves would not start again */
    if ((ptr(arena, L_EVENTS) != 0) || (ptr(arena, L_LOADED_SIGNAL) == 0))
    {
        return "retreat3 has scripts already, or no signal for its load";
    }

    stage_open(&s, arena, KAIN3_ARENA_OBJECTS + KAIN3_FIGHT_OBJECTS + KAIN3_SCENE_OBJECTS, KAIN3_PATHS, 100);
    s.there = hash_unit("retreat7");

    if (!kain3_arena(&s, &from) || !kain3_fight(&s, &from) || !kain3_scene(&s, &from) || !stage_close(&s))
    {
        return "retreat3 or a room that gives a part of it is not as expected";
    }

    return NULL;
}

const Route kain3_route =
{
    {
        { KAIN3_ARENA, NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS }, { "retreat5", NULL, NULL, NEW_BLOCK },      /* retreat5 shows the arena */
        { "retreat6", NULL, NULL, NEW_LEVEL }, { "retreat7", NULL, NULL, NEW_LEVEL },
        { "chrono1", NULL, NULL, READ_LEVEL }, { "movie4", NULL, LOST, READ_LEVEL }, { "movie6", NULL, LOST, READ_LEVEL },
        { "cathy55", NULL, NULL, READ_LEVEL }, { "tompil3", NULL, NULL, READ_LEVEL }, { "cathy44", NULL, NULL, READ_LEVEL },
        { "aluka6", NULL, NULL, READ_LEVEL | READ_SOUNDS }, { "nighta4", NULL, NULL, READ_LEVEL | READ_SOUNDS },
        { "mrlock8", NULL, NULL, READ_LEVEL | READ_BLOCK }, { "skinnr13", NULL, NULL, READ_BLOCK }, { "tower2", NULL, NULL, READ_BLOCK }
    },
    FILES, change
};
