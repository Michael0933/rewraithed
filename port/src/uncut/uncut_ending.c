/*
 * -uncut: the original ending of the game. The pipes of the Pinnacle kill all vampires. Raziel leaves the tower over its bridge,
 * and lands at the Lake of the Dead. There the souls come home, and the Elder God speaks to him. The line (voice 459) is on the disc, and no
 * build plays it. The shots are the port's own, in the form of the disc's scenes.
 *
 *  - The ninth web starts it, in any room (uncut_cathedral_pipes.c). When the webs burned before the valve, the valve does
 *    (uncut_pinnacle_pipes.c).
 *  - The three rooms are copies of rooms, without their events and enemies.
 *  - Nobody comes back from here, so a save has nothing of them. The player's last one is from before the organ sounds.
 *  - The game loads them without a stop (STREAM_MoveIntoNewStreamUnit).
 *
 * Called from uncut_files.c, after all ways.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_ending.h"
#include "uncut_link.h"
#include "uncut_routes.h"
#include "uncut_view_room.h"

void ending_room_name(int i, char *name, size_t size)
{
    static const char *const room[ENDING_ROOMS] = { ENDING_BRIDGE, ENDING_TOWER, ENDING_LAKE };

    if (i < ENDING_ROOMS)
    {
        snprintf(name, size, "%s", room[i]);
    }
    else
    {
        snprintf(name, size, ENDING_VIEW "%d", i - ENDING_ROOMS + 1);
    }
}

static int made;

int ending_made(void)
{
    return made;
}

/* --- a copy of a room --- */

/* The doorway to `unit` leads to doorway `there` of `target`, and is the only one. NULL: none stays. No trigger of the room answers. */
static void keep_doorway(Drm *d, const char *unit, const char *target, int there)
{
    long portal = (unit != NULL) ? portal_to(d, unit) : 0, units, i;

    if ((ptr(d, T(d) + T_PORTALS) == 0) || ((unit != NULL) && ((portal == 0) || !link_doorway(d, (int)g32(d, portal + P_NUMBER), target, there))))
    {
        d->bad = 1;
        return;
    }

    units = ptr(d, T(d) + T_PORTALS);

    if (unit != NULL)
    {
        memmove(d->body + units + 4, d->body + portal_to(d, target), PORTAL_SIZE);
    }

    p32(d, units, unit != NULL);

    for (i = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        const long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;

        if (!is_drawn(d, face))
        {
            p16(d, face + F_ENTRY, -1);
        }
    }
}

/* 1 for an object that stays: Raziel's start, and what hangs and burns on the walls of the Lake */
static int stays(const char *name)
{
    static const char *const names[] = { "raziel", "flamec", "flagkai", "flagron" };
    int i;

    for (i = 0; (i < COUNT(names)) && (strcmp(names[i], name) != 0); i++)
    {
    }

    return i < COUNT(names);
}

/* The room becomes the ending's room `i`: without its events, its music and the hour of the day, and with few of its objects */
static void copy_room(Drm *d, int i)
{
    enum { NO_NAMES = 255 };
    char name[16];
    long k;

    ending_room_name(i, name, sizeof(name));
    set_name16(d, ptr(d, L_NAME), name);
    p32(d, L_UNIT_ID, hash_unit(name));
    p32(d, L_UNIT_FLAGS, 0);
    p32(d, L_MUSIC, 0);
    p32(d, L_PLAN_MARKERS, 0);
    p32(d, ptr(d, L_EVENTS), 0);
    p32(d, ptr(d, L_OBJECTS), NO_NAMES);

    for (k = 0; (k < g32(d, L_NUMINTROS)) && !d->bad; k++)
    {
        const long it = ptr(d, L_INTROS) + k * INTRO_SIZE;

        snprintf(name, sizeof(name), "%.15s", (const char *)d->body + it);

        if (!stays(name))
        {
            set_name16(d, it, "marker");        /* nothing shows it */
        }
        else if (strcmp(name, "raziel") != 0)
        {
            add_object_name(d, name);
        }
    }
}

/* more light for the tower, which one sees only through its gate */
static void light_room(Drm *d, int percent)
{
    long v;

    for (v = 0; (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        int light[6];

        get_light(d, v, light);
        view_light(light, percent);
        put_light(d, v, light);
    }
}

/* --- all of it --- */

/* The files of the three rooms, those with sounds, and then the rooms of the views with the ones that lend them vampires */
enum { BRIDGE, TOWER, LAKE, STEAM, RUMBLE, SOURCES };
static const char *const source[SOURCES] = { "treat14", "cathy56", "cliff1", "cathy38", "pillars9" };

static int read_bank(UncutReadFile read, void *ctx, const char *unit, Bank *bank)
{
    bank->snf = read_unit_file(read, ctx, unit, "snf", &bank->snfSize);
    bank->smf = read_unit_file(read, ctx, unit, "smf", &bank->smfSize);

    return (bank->snf != NULL) && (bank->smf != NULL);
}

static int read_room(UncutReadFile read, void *ctx, const char *unit, Drm *d)
{
    long size;
    unsigned char *data = read_unit_file(read, ctx, unit, "drm", &size);
    const int ok = (data != NULL) && level_load(d, data, size);

    free(data);

    return ok;
}

typedef struct
{
    Drm room[SOURCES], view[ENDING_VIEWS];
    Bank sounds[SOURCES];
    struct { unsigned char *level, *pictures; long size, pictureSize; } out[ENDING_ROOMS + ENDING_VIEWS];
} Work;

/* NULL, or the room that is missing or not as expected */
static const char *make_rooms(Work *w, UncutReadFile read, void *ctx)
{
    enum { DOORWAY = 29, ARCH = 30, LIGHTER = 200 };        /* the two sides of the gate */
    int i;

    for (i = 0; i < SOURCES; i++)
    {
        if (((i < STEAM) && !read_room(read, ctx, source[i], &w->room[i])) || ((i != TOWER) && !read_bank(read, ctx, source[i], &w->sounds[i])))
        {
            return source[i];
        }
    }

    for (i = 0; i < ENDING_ROOMS; i++)
    {
        copy_room(&w->room[i], i);
    }

    p32(&w->room[TOWER], L_SOUNDS, 0);
    keep_doorway(&w->room[BRIDGE], "cathy56", ENDING_TOWER, ARCH);
    keep_doorway(&w->room[TOWER], "treat14", ENDING_BRIDGE, DOORWAY);
    keep_doorway(&w->room[LAKE], NULL, NULL, 0);
    light_room(&w->room[TOWER], LIGHTER);
    set_fog(&w->room[LAKE], 14000, 30000);

    if (!ending_bridge(&w->room[BRIDGE], &w->sounds[BRIDGE], &w->sounds[STEAM], &w->sounds[RUMBLE]))
    {
        return source[BRIDGE];
    }

    if (!ending_lake(&w->room[LAKE]))
    {
        return source[LAKE];
    }

    for (i = 0; i < ENDING_VIEWS; i++)
    {
        const char *guests, *name = ending_view_room(i, &guests);
        Drm room = { NULL }, lends = { NULL };
        const int ok = read_room(read, ctx, name, &room) && ((guests == NULL) || read_room(read, ctx, guests, &lends)) && ending_view(&w->view[i], &room, &lends, i);

        drm_free(&room);
        drm_free(&lends);

        if (!ok)
        {
            return name;
        }
    }

    for (i = 0; i < ENDING_ROOMS + ENDING_VIEWS; i++)
    {
        const char *guests, *name = (i < ENDING_ROOMS) ? source[i] : ending_view_room(i - ENDING_ROOMS, &guests);
        Drm *d = (i < ENDING_ROOMS) ? &w->room[i] : &w->view[i - ENDING_ROOMS];

        w->out[i].pictures = read_unit_file(read, ctx, name, "crm", &w->out[i].pictureSize);
        w->out[i].level = drm_save(d, &w->out[i].size);

        if (d->bad || (w->out[i].level == NULL) || (w->out[i].pictures == NULL) || (w->out[i].pictureSize != CRM_SIZE))
        {
            return name;
        }
    }

    return NULL;
}

int uncut_ending(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    Work *w = (Work *)calloc(1, sizeof(*w));
    const char *wrong = (w == NULL) ? "the memory" : !uncut_way_made(WAY_PINNACLE) || !uncut_way_made(WAY_CATHEDRAL) ? "the way to the Pinnacle" : make_rooms(w, read, ctx);
    char name[16];
    int i;

    made = (wrong == NULL);
    snprintf(report, reportSize, "%s%s", made ? "the pipes end the story at the Lake of the Dead" : wrong, made ? "" : " is missing or not as expected");

    for (i = 0; made && (i < ENDING_ROOMS + ENDING_VIEWS); i++)
    {
        ending_room_name(i, name, sizeof(name));
        add_unit_file(add, ctx, name, "drm", w->out[i].level, w->out[i].size);
        add_unit_file(add, ctx, name, "crm", w->out[i].pictures, w->out[i].pictureSize);
    }

    if (made)
    {
        add_unit_file(add, ctx, ENDING_BRIDGE, "snf", w->sounds[BRIDGE].snf, w->sounds[BRIDGE].snfSize);
        add_unit_file(add, ctx, ENDING_BRIDGE, "smf", w->sounds[BRIDGE].smf, w->sounds[BRIDGE].smfSize);
        add_unit_file(add, ctx, ENDING_LAKE, "snf", w->sounds[LAKE].snf, w->sounds[LAKE].snfSize);
        add_unit_file(add, ctx, ENDING_LAKE, "smf", w->sounds[LAKE].smf, w->sounds[LAKE].smfSize);
    }

    for (i = 0; (w != NULL) && (i < ENDING_ROOMS + ENDING_VIEWS); i++)
    {
        free(w->out[i].level);
        free(w->out[i].pictures);
    }

    for (i = 0; (w != NULL) && (i < SOURCES); i++)
    {
        drm_free(&w->room[i]);
        free(w->sounds[i].snf);
        free(w->sounds[i].smf);
    }

    for (i = 0; (w != NULL) && (i < ENDING_VIEWS); i++)
    {
        drm_free(&w->view[i]);
    }

    free(w);

    return made;
}
