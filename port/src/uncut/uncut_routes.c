/*
 * -uncut: ways between rooms as in the prototypes, in eighteen groups:
 *
 *  - The snow canyon leads to the Smokestack (uncut_smokestack.c), with two
 *    caves beside it (uncut_morlock_caves.c). The Smokestack has light in the
 *    spectral realm (uncut_lair_light.c). The Oracle's Cave opens from
 *    Dumah's area (uncut_oracle_route.c), which also has the Stone Forge
 *    (uncut_stone_forge.c). In the retail game the canyon leads to the
 *    Oracle's Cave, and nothing leads to the Smokestack. The first way takes
 *    the canyon's doorway from the Oracle's Cave, so the two come together or
 *    not at all.
 *  - The Human Citadel leads to the Undercity (uncut_undercity.c). In the
 *    retail game nothing does.
 *  - The Spirit Forge is in the Human Citadel (uncut_spirit_forge.c).
 *  - The Fire Forge is behind huba11, in place of the dead end huba18 (uncut_fire_forge.c).
 *  - The tomb at the Pillars leads to the Sound Glyph (uncut_sound_way.c).
 *  - The bars in the road from the Underworld lead to the Sunlight Glyph
 *    (uncut_sunlight_way.c).
 *  - A pipe in the Drowned Abbey leads to the Force Glyph (uncut_force_altar.c).
 *  - The web tower in the Cathedral leads to the Sound Forge (uncut_sound_forge.c).
 *  - A window leads into the Water Glyph's tower (uncut_tower_window.c).
 *  - A canyon leads into the Pillars, and Zephon comes before Kain (uncut_pillars_way.c).
 *  - The Smokestack leads up to Kain's Retreat (uncut_lair_retreat.c).
 *  - The Human Citadel can have worshippers at night (uncut_citadel_night.c).
 *  - Kain waits in the Retreat for the third fight (uncut_kain3.c).
 *  - A door on the way from there to the bridge is shut until he is beaten (uncut_retreat_seal.c).
 *  - The big pipes of the Cathedral are open again, with webs in them (uncut_cathedral_pipes.c).
 *  - The great reed is in the ring round its fans (uncut_cathedral_reed.c).
 *  - The bridge behind Kain's Retreat leads to the Cathedral's Pinnacle. Its pipes open the way
 *    down behind Zephon (uncut_pinnacle.c).
 *  - Vampires hunt Raziel on that way, from the valve to the organ (uncut_last_rush.c).
 *
 * This file reads the rooms of a group and lets its ways change them in memory.
 * It serves them when nothing is wrong. A fault in one group leaves the others.
 *
 * Called from uncut_files.c at start-up.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "proto_convert.h"
#include "uncut_routes.h"

typedef struct
{
    unsigned char *data;
    long size;
} File;

typedef struct
{
    Drm level[ROUTE_FILES];
    LinkRoom room[ROUTE_FILES];
    File block[ROUTE_FILES], out[ROUTE_FILES];
    Bank sounds[ROUTE_FILES];
} RouteLoad;

static void file_path(const RouteFile *file, const char *ext, int served, char *path, size_t size)
{
    const char *name = (served && (file->newName != NULL)) ? file->newName : file->name;

    if (file->newName != NULL)
    {
        snprintf(path, size, "\\kain2\\object\\%s\\%s.%s", name, name, ext);
    }
    else
    {
        area_path(name, ext, path, size);
    }
}

static long header_word(const File *block, int at)
{
    const unsigned char *p = block->data + at;

    return p[0] | (p[1] << 8) | (p[2] << 16) | ((long)p[3] << 24);
}

/* A February block can have fewer columns than the game's, and an object's has fewer
 * lines too. It gets the rest of them, empty. 1, or 0 for a file that is not as expected. */
static int widen_block(File *block)
{
    long w = (block->size >= CRM_HEADER) ? header_word(block, 28) : 0, h = (w != 0) ? header_word(block, 32) : 0;
    unsigned char *wide;
    int y;

    if ((w <= 0) || (w > BLOCK_W) || (h <= 0) || (h > BLOCK_H) || (header_word(block, 20) != 0) || (header_word(block, 24) != 0) ||
        (block->size != CRM_HEADER + w * h * 2) ||
        ((wide = (unsigned char *)calloc(CRM_SIZE, 1)) == NULL))
    {
        return 0;
    }

    memcpy(wide, block->data, CRM_HEADER);
    wide[28] = (unsigned char)BLOCK_W;
    wide[29] = BLOCK_W >> 8;
    wide[32] = (unsigned char)BLOCK_H;
    wide[33] = BLOCK_H >> 8;

    for (y = 0; y < h; y++)
    {
        memcpy(wide + CRM_HEADER + y * BLOCK_W * 2, block->data + CRM_HEADER + y * w * 2, (size_t)w * 2);
    }

    free(block->data);
    block->data = wide;
    block->size = CRM_SIZE;

    return 1;
}

/* the file's level, textures and sounds: 1, or 0 */
static int load_file(const RouteFile *file, RouteRead read, void *ctx, Drm *level, LinkRoom *room, File *block, Bank *sounds)
{
    File drm = { NULL, 0 };
    char path[64];
    /* a prototype's room. The game loads April's objects as they are. */
    int old = (file->build != NULL) && (strcmp(file->build, LOST) != 0) && (file->newName == NULL), ok = 1;
    int pictures = (file->newName != NULL) && (file->parts & READ_BLOCK);      /* an object that gives some to a room */

    if ((file->parts & (READ_BLOCK | NEW_BLOCK)) || old)
    {
        file_path(file, "crm", 0, path, sizeof(path));
        block->data = read(ctx, file->build, path, &block->size);
        ok = (block->data != NULL) && ((old || pictures) ? widen_block(block) : (file->newName != NULL) || (block->size == CRM_SIZE));
        room->image = ((file->newName == NULL) || pictures) ? block->data : NULL;      /* an object's own is no block of a room */
    }

    if (ok && (file->parts & (READ_LEVEL | NEW_LEVEL)))
    {
        file_path(file, "drm", 0, path, sizeof(path));
        drm.data = read(ctx, file->build, path, &drm.size);

        if ((drm.data != NULL) && old)
        {
            unsigned char *before = drm.data;

            drm.data = proto_convert_level(file->build, before, drm.size, block->data, block->size, NULL, NULL, &drm.size);
            free(before);
        }

        ok = (drm.data != NULL) && ((file->newName != NULL) ? drm_load : level_load)(level, drm.data, drm.size);
        free(drm.data);

        if ((file->parts & (NEW_LEVEL | MOVE_PICTURES)) || pictures)
        {
            room->level = level;
            room->object = (file->newName != NULL);
            room->some = 1;
        }
    }

    if (ok && (file->parts & READ_SOUNDS))
    {
        file_path(file, "snf", 0, path, sizeof(path));
        sounds->snf = read(ctx, file->build, path, &sounds->snfSize);
        file_path(file, "smf", 0, path, sizeof(path));
        sounds->smf = read(ctx, file->build, path, &sounds->smfSize);
        ok = (sounds->snf != NULL) && (sounds->smf != NULL);
    }

    return ok;
}

/* A group's ways come together or not at all */
#define GROUP_ROUTES    3
static const struct
{
    const Route *route[GROUP_ROUTES];
    const char *made;           /* the report for all of them */
} group[UNCUT_WAYS] =
{
    [WAY_SMOKESTACK] = { { &oracle_route, &smokestack_route, &lair_light_route }, "the canyon leads to the Smokestack, and Dumah's area to the Oracle's Cave" },
    [WAY_UNDERCITY] = { { &undercity_route }, "through the cistern and the pipe, and out by April's city9" },
    [WAY_SPIRIT_FORGE] = { { &spirit_forge_route }, "city4 is the Spirit Forge" },
    [WAY_FIRE_FORGE] = { { &fire_forge_route }, "huba12 is the Fire Forge" },
    [WAY_SOUND_GLYPH] = { { &sound_way_route }, "the tomb at the Pillars leads to the Sound Glyph" },
    [WAY_SUNLIGHT_GLYPH] = { { &sunlight_way_route }, "the bars in train9 lead to the Sunlight Glyph" },
    [WAY_FORCE_GLYPH] = { { &force_altar_route }, "the pipe behind aluka7 leads to the Force Glyph" },
    [WAY_SOUND_FORGE] = { { &sound_forge_route }, "the tower cathy42 leads to the Sound Forge" },
    [WAY_TOWER] = { { &tower_window_route }, "the window of the Water Glyph's tower is open, and tower2 has no gate" },
    [WAY_PILLARS] = { { &pillars_way_route }, "the hole over pillars9 leads into the Pillars, and Zephon comes before Kain" },
    [WAY_CITADEL] = { { &citadel_route }, "worshippers in the Human Citadel at night" },
    [WAY_RETREAT] = { { &lair_retreat_route }, "two doorways, the ride up and the way down, lair2's fan, and retreat7's door" },
    [WAY_KAIN3] = { { &kain3_route }, "the third Kain fight, in the Retreat" },
    [WAY_RETREAT_SEAL] = { { &retreat_seal_route }, "a door before the bridge opens for the Reaver after the third Kain fight" },
    [WAY_CATHEDRAL] = { { &cathedral_route }, "the sounding pipes of the Cathedral are open, with webs" },
    [WAY_REED] = { { &cathedral_reed_route }, "the reed in cathy65 opens a column" },
    [WAY_PINNACLE] = { { &pinnacle_route }, "the bridge behind Kain's Retreat leads to the Cathedral's Pinnacle, and down behind Zephon" },
    [WAY_LAST_RUSH] = { { &last_rush_route }, "vampires of all clans hunt Raziel until the organ of the Pinnacle sounds" }
};

/* the blocks that the ways before way `r` have changed */
static void take_blocks(const Route *const *route, RouteLoad *load, int r)
{
    int i, q, k;

    for (i = 0; i < route[r]->files; i++)
    {
        for (q = 0; (q < r) && (route[r]->file[i].parts & EARLIER_BLOCK); q++)
        {
            for (k = 0; k < route[q]->files; k++)
            {
                if ((route[q]->file[k].parts & NEW_BLOCK) && (strcmp(route[q]->file[k].name, route[r]->file[i].name) == 0))
                {
                    load[r].room[i].image = load[q].room[k].image;
                }
            }
        }
    }
}

static int made[UNCUT_WAYS];

int uncut_way_made(UncutWay way)
{
    return made[way];
}

int uncut_way(UncutWay way, RouteRead read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    const Route *const *route = group[way].route;
    RouteLoad *load = (RouteLoad *)calloc(GROUP_ROUTES, sizeof(*load));
    const char *why = (load == NULL) ? "no memory" : NULL, *name = "";
    char path[64];
    int routes, r, i;

    for (routes = 1; (routes < GROUP_ROUTES) && (route[routes] != NULL); routes++)
    {
    }

    for (r = 0; (why == NULL) && (r < routes); r++)
    {
        for (i = 0; (why == NULL) && (i < route[r]->files); i++)
        {
            name = route[r]->file[i].name;
            why = load_file(&route[r]->file[i], read, ctx, &load[r].level[i], &load[r].room[i], &load[r].block[i], &load[r].sounds[i]) ?
                NULL : " is missing or not as expected";
        }
    }

    for (r = 0; (why == NULL) && (r < routes); r++)
    {
        name = "";
        take_blocks(route, load, r);
        why = route[r]->change(load[r].level, load[r].room, load[r].sounds);

        for (i = 0; (why == NULL) && (i < route[r]->files); i++)
        {
            name = route[r]->file[i].name;

            if (route[r]->file[i].music != NULL)
            {
                name_music(&load[r].level[i], route[r]->file[i].music);
            }

            if (load[r].level[i].bad || ((route[r]->file[i].parts & NEW_LEVEL) &&
                ((load[r].out[i].data = drm_save(&load[r].level[i], &load[r].out[i].size)) == NULL)))
            {
                why = " is not as expected";
            }
        }
    }

    for (r = 0; (load != NULL) && (r < routes); r++)
    {
        for (i = 0; i < route[r]->files; i++)
        {
            if ((why == NULL) && (load[r].out[i].data != NULL))
            {
                file_path(&route[r]->file[i], "drm", 1, path, sizeof(path));
                add(ctx, path, load[r].out[i].data, load[r].out[i].size);
            }

            if ((why == NULL) && (route[r]->file[i].parts & NEW_BLOCK))
            {
                file_path(&route[r]->file[i], "crm", 1, path, sizeof(path));
                add(ctx, path, load[r].block[i].data, load[r].block[i].size);
            }

            if ((why == NULL) && (route[r]->file[i].parts & NEW_SOUNDS))
            {
                file_path(&route[r]->file[i], "snf", 1, path, sizeof(path));
                add(ctx, path, load[r].sounds[i].snf, load[r].sounds[i].snfSize);
                file_path(&route[r]->file[i], "smf", 1, path, sizeof(path));
                add(ctx, path, load[r].sounds[i].smf, load[r].sounds[i].smfSize);
            }

            free(load[r].sounds[i].snf);
            free(load[r].sounds[i].smf);
            free(load[r].out[i].data);
            free(load[r].block[i].data);
            drm_free(&load[r].level[i]);
        }
    }

    free(load);
    made[way] = (why == NULL);
    snprintf(report, reportSize, "%s%s", (why == NULL) ? "" : name,
        (why == NULL) ? group[way].made : why);

    return why == NULL;
}
