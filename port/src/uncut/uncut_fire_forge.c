/*
 * -uncut: the Fire Forge as huba12, behind huba11's doorway to huba18, which is
 * a dead end. With -uncut, aluka47 is the Water Forge (lost_levels.c).
 *
 *  - The hall is the Lost Levels' huba12, with its light. The forge, the stand
 *    under it, the scene and all objects are those of the disc's aluka47. The
 *    room is aluka47, turned a quarter turn, so its scripts stay as they are.
 *  - The hall has an earlier stand at the same place. Its front step is lower, as
 *    the floor is sunken there. The disc's step goes down to that floor. The edge
 *    between the two parts does not move in the spectral realm.
 *  - The hall's opening has the shape of huba11's. The corners there have
 *    huba11's light, which is much darker.
 *  - A room beside Raziel's is drawn from his room's textures. So huba11 and huba12
 *    have the same ones: huba11's, with the hall's and the stand's.
 *  - Both rooms have Kain's music, and huba12 the forge's with it (uncut_forge_music.c).
 *  - Kain's music goes on through the nine rooms of the Fire Glyph, as in April and May.
 *  - Kain's music has no mix for a puzzle: after a load in a room that asks for one, all its lines
 *    play at once. So no room of his asks, also not huba5 and huba10, where the disc has this fault.
 *
 * huba12 borrows aluka47's directory of the bigfile (uncut_files.c).
 *
 * Called from uncut_routes.c.
 */
#include <string.h>

#include "uncut_routes.h"

enum { HALL, FORGE, HUBA11, ONLY_MUSIC, FILES = ONLY_MUSIC + 11 };

/* --- its name --- */

/* aluka47 is huba12 now, also in its scripts. 1, or 0 for another room. */
static int rename_room(Drm *d)
{
    static const char old[] = "aluka47", name[sizeof(old)] = "huba12";
    long at = ptr(d, L_NAME), unit = hash_unit(name);
    int others;

    if ((at == 0) || (at + (long)sizeof(old) > d->size) || (memcmp(d->body + at, old, sizeof(old)) != 0))
    {
        return 0;
    }

    memcpy(d->body + at, name, sizeof(name));
    move_event_objects(d, ANY, g32(d, L_UNIT_ID), unit, &others);
    p32(d, L_UNIT_ID, unit);

    return 1;
}

/* --- the hall --- */

#define HALL_PLACE      1600, -9280, -5600      /* from the hall to its place in the turned aluka47 */

static const short stand_low[3] = { -868, 5519, -150 }, stand_high[3] = { 868, 7259, 263 };

#define STEP_REACH      68      /* the disc's step is so much higher than the hall's floor */

static int is_no_stand(Drm *d, long face)
{
    return !face_in_box(d, face, stand_low, stand_high);
}

/* The hall takes the place of all but the stand. 1, or 0. */
static int swap_halls(Drm *d, Drm *hall, const Held *doorway)
{
    static const short lowest[3] = { -0x8000, -0x8000, -0x8000 }, highest[3] = { 0x7FFF, 0x7FFF, 0x7FFF };
    static const short place[3] = { HALL_PLACE };
    static const int shift[3] = { HALL_PLACE };
    /* the lower edge of the stand, and the row of the floor in front of its step */
    static const int edge_low[3] = { -868, 5280, -160 }, edge_high[3] = { 868, 7259, 29 };
    short low[3], high[3];
    int held_low[3], held_high[3], k;

    for (k = 0; k < 3; k++)
    {
        low[k] = stand_low[k] - place[k];
        high[k] = stand_high[k] - place[k];
        held_low[k] = edge_low[k] - place[k];
        held_high[k] = high[k];
    }

    drop_some(d, lowest, highest, is_no_stand);

    if ((drop_faces(hall, low, high) == 0) || !fit_corners(d, stand_low, stand_high, hall, place, STEP_REACH))
    {
        return 0;
    }

    hold_corners(hall, held_low, held_high);        /* also the moves of its own stand, else the disc's gets them */
    hold_corners(d, edge_low, edge_high);

    return take_some(d, 0, hall, 0, shift, NULL) && take_bends(d, hall, shift, 0, 1, doorway, 1);
}

/* --- textures --- */

/* the hall's, then the stand's. They go into huba11's block, where huba10 has pictures too. */
static const ImageMove moves[] =
{
    { 0, 63, 63, 63, 2, 0, 0, 64, 126, 288, 255, 1 << HUBA11, 1 << HALL },
    { 16, 0, 63, 63, 2, 0, 0, 64, 189, 304, 255, 1 << HUBA11, 1 << HALL },
    { 64, 63, 64, 63, 1, 0, 251, 16, 192, 96, 255, 1 << HUBA11, 1 << HALL },
    { 80, 0, 63, 63, 2, 0, 0, 96, 192, 336, 255, 1 << HUBA11, 1 << HALL },
    { 96, 63, 64, 63, 1, 0, 253, 32, 0, 112, 255, 1 << HUBA11, 1 << HALL },
    { 128, 63, 64, 63, 1, 256, 254, 32, 128, 128, 255, 1 << HUBA11, 1 << HALL },
    { 144, 0, 63, 63, 2, 0, 0, 112, 192, 352, 255, 1 << HUBA11, 1 << HALL },
    { 160, 63, 64, 63, 1, 0, 250, 32, 191, 160, 255, 1 << HUBA11, 1 << HALL },
    { 192, 63, 64, 63, 1, 0, 252, 48, 0, 192, 255, 1 << HUBA11, 1 << HALL },
    { 208, 0, 63, 63, 2, 0, 0, 128, 192, 400, 255, 1 << HUBA11, 1 << HALL },
    { 224, 63, 64, 63, 1, 256, 251, 48, 63, 208, 255, 1 << HUBA11, 1 << HALL },
    { 256, 63, 64, 63, 1, 256, 252, 48, 126, 224, 255, 1 << HUBA11, 1 << HALL },
    { 272, 0, 63, 63, 2, 0, 0, 144, 0, 416, 255, 1 << HUBA11, 1 << HALL },
    { 336, 0, 63, 63, 2, 0, 0, 144, 63, 464, 255, 1 << HUBA11, 1 << HALL },
    { 352, 63, 64, 63, 1, 0, 251, 48, 189, 240, 255, 1 << HUBA11, 1 << HALL },
    { 400, 0, 63, 63, 2, 0, 0, 144, 126, 32, 254, 1 << HUBA11, 1 << HALL },
    { 416, 63, 64, 63, 1, 0, 253, 64, 0, 256, 255, 1 << HUBA11, 1 << HALL },
    { 464, 0, 64, 63, 1, 0, 254, 64, 63, 272, 255, 1 << HUBA11, 1 << HALL },
    { 112, 64, 64, 64, 0, 416, 192, 0, 0, 16, 255, 1 << HUBA11, 1 << FORGE },
    { 160, 128, 64, 64, 0, 416, 193, 0, 192, 32, 255, 1 << HUBA11, 1 << FORGE },
    { 384, 0, 64, 64, 0, 416, 254, 16, 0, 48, 255, 1 << HUBA11, 1 << FORGE },
    { 384, 128, 64, 64, 0, 416, 249, 16, 64, 64, 255, 1 << HUBA11, 1 << FORGE },
    { 464, 0, 64, 64, 0, 80, 193, 16, 128, 80, 255, 1 << HUBA11, 1 << FORGE }
};

/* --- all of it --- */

#define DOORWAY         41
#define HOST_DOORWAY    26

/* The portal and the health recharger stand on the hall's floor, which is lower than the disc's */
static int lower_objects(Drm *d)
{
    static const struct { const char *name; short z; } object[] = { { "portal", -130 }, { "healthr", -137 } };
    int i;

    for (i = 0; i < COUNT(object); i++)
    {
        long it = find_intro(d, object[i].name, 1);

        if (it == 0)
        {
            return 0;
        }

        p16(d, it + I_PLACE + 4, object[i].z);
    }

    return 1;
}

/* NULL, or what is not as expected */
static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    static const short from_host[3] = { 3600, -11840, -5600 };      /* from huba11 to its place in the forge */
    Drm *d = &level[FORGE], *host = &level[HUBA11], forge;
    const Held doorway = { DOORWAY, host, HOST_DOORWAY };
    int i;

    if (!move_images(room, FILES, moves, COUNT(moves)))
    {
        return "the textures of huba12 or aluka47 are not as expected";
    }

    memcpy(room[HALL].image + CRM_HEADER, room[HUBA11].image + CRM_HEADER, CRM_SIZE - CRM_HEADER);

    if (!rename_room(d) || (turn_room(d) != NULL) || !lower_objects(d))
    {
        return "the contents of aluka47 are not as expected";
    }

    if (!fit_doorway(d, DOORWAY, DOORWAY, host, HOST_DOORWAY, from_host) || !link_doorway(d, DOORWAY, "huba11", HOST_DOORWAY) ||
        !link_doorway(host, HOST_DOORWAY, "huba12", DOORWAY))
    {
        return "the doorway of aluka47 or huba11 is not as expected";
    }

    if (!swap_halls(d, &level[HALL], &doorway) || !join_light(d, DOORWAY, host, HOST_DOORWAY, RIM_SLACK))
    {
        return "the hall of huba12 or the stand of aluka47 is not as expected";
    }

    add_empty_groups(d, 1, 1);      /* a save from before the hall has a record for a third group */

    for (i = ONLY_MUSIC; i < FILES; i++)
    {
        p32(&level[i], L_UNIT_FLAGS, g32(&level[i], L_UNIT_FLAGS) & ~FLAG_PUZZLE);
    }

    /* it goes out as huba12 */
    forge = level[FORGE];
    level[FORGE] = level[HALL];
    level[HALL] = forge;
    sounds[HALL] = sounds[FORGE];
    memset(&sounds[FORGE], 0, sizeof(sounds[FORGE]));

    return NULL;
}

const Route fire_forge_route =
{
    {
        { "huba12", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "kn" },
        { "aluka47", NULL, NULL, READ_LEVEL | READ_BLOCK | READ_SOUNDS | MOVE_PICTURES },
        { "huba11", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "kn" },
        { "fire1", NULL, NULL, NEW_LEVEL, "kn" },
        { "fire2", NULL, NULL, NEW_LEVEL, "kn" },
        { "fire3", NULL, NULL, NEW_LEVEL, "kn" },
        { "fire4", NULL, NULL, NEW_LEVEL, "kn" },
        { "fire5", NULL, NULL, NEW_LEVEL, "kn" },
        { "fire6", NULL, NULL, NEW_LEVEL, "kn" },
        { "fire7", NULL, NULL, NEW_LEVEL, "kn" },
        { "fire8", NULL, NULL, NEW_LEVEL, "kn" },
        { "fire9", NULL, NULL, NEW_LEVEL, "kn" },
        { "huba5", NULL, NULL, NEW_LEVEL, "kn" },
        { "huba10", NULL, NULL, NEW_LEVEL, "kn" }
    },
    FILES, change_rooms
};
