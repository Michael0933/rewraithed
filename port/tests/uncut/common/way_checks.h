/* The rooms of a way after its builder, also as units of the game, and the rooms that it refuses. Include it after
 * way_rooms.h and room_sounds.h. The test makes the rooms in make_rooms, and event_game.h has load_unit. */
#ifndef REWRAITHED_TEST_WAY_CHECKS_H
#define REWRAITHED_TEST_WAY_CHECKS_H

static void make_rooms(void);
static void load_unit(int unit, const unsigned char *file, long size);

/* NULL, or why the builder refuses the rooms */
static const char *make_way(void)
{
    make_rooms();

    return change_rooms(level, room, sounds);
}

/* the game's loader reads the built room as this unit */
static void load_built(int unit, int file)
{
    long size;
    unsigned char *built = drm_save(&level[file], &size);

    CHECK(built != NULL);
    load_unit(unit, built, size);
    free(built);
}

/* `change` spoils the fresh rooms, and the report has `why` in it */
typedef struct
{
    const char *name;
    void (*change)(void);
    const char *why;
} Spoiled;

static void check_spoiled(const Spoiled *row, int rows)
{
    int i;

    for (i = 0; i < rows; i++)
    {
        const char *why;

        scenario = row[i].name;
        make_rooms();
        row[i].change();
        why = change_rooms(level, room, sounds);
        CHECK((why != NULL) && (strstr(why, row[i].why) != NULL));
    }
}

#endif
