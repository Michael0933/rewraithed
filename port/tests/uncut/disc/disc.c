/* All start-up builders with the player's own files. REWRAITHED_TEST_FILES is
 * the folder of an install, with `disc` (retail, which -uncut needs),
 * `proto/february`, `proto/february-16`, `proto/april`, `proto/may` and `lost`. It is
 * only read. Without one of these the test is skipped. After that, a file that a
 * builder does not find is a fault.
 *
 * It checks what must be true of any level file, and no value of the discs. Then
 * it walks through all doorways of the game. The next room must already be
 * right in the texture block of the room before it. The files that the builders
 * make stay in memory. */
#include "achievement_pictures.h"
#include "event_variable.h"
#include "uncut_boss_music.h"
#include "uncut_content.h"
#include "uncut_ending.h"
#include "uncut_pipe_views.h"
#include "uncut_forge_music.h"
#include "uncut_forges.h"
#include "uncut_glyph_music.h"
#include "uncut_guard_scene.h"
#include "uncut_ids.h"
#include "uncut_kain2.h"
#include "uncut_lost_music.h"
#include "uncut_monster_clip.h"
#include "uncut_priestess_object.h"
#include "uncut_ramp_clips.h"
#include "uncut_reaver.h"
#include "uncut_reaver_icons.h"
#include "uncut_spirit_relic.h"
#include "uncut_routes.h"
#include "uncut_script.h"
#include "uncut_solved_music.h"
#include "uncut_glyphs.h"
#include "uncut_spirit_cast.h"
#include "uncut_turel_scene.h"
#include "../../common/achievement_rows.h"
#include "../../common/check.h"
#include "../../../shared/proto_disc.h"
#include "Game/EXTRA.h"
#include "Game/LOAD3D.h"
#include "Game/OBTABLE.h"
#include "Game/STREAM.h"
#include "Overlays/aluka/aluka.h"

#include <malloc.h>
#include <math.h>
#include <string.h>

enum { SKIPPED = 77, MAX_FILES = 600, NO_SIGNAL = 0xFFFF, SIGNAL_FACE = 0xC0 };
enum { DISC = PROTO_DISC_COUNT, DISCS };      /* the prototypes' have the numbers of ProtoDisc */

static const char *root;
static ProtoBigFile *disc[DISCS];

static int faults;

/* a fault of the scenario that the rest of the test can go on with */
static void fault(const char *what, const char *which)
{
    fprintf(stderr, "%s %s: %s %s\n", VARIANT, scenario, what, which);
    faults++;
}

static void skip(const char *what)
{
    printf("skipped: no %s in REWRAITHED_TEST_FILES\n", what);
    exit(SKIPPED);
}

/* --- the player's files, as port/src/mod_files.c reads them --- */

static unsigned char *whole_file(const char *folder, const char *path, long *size)
{
    char name[600], *c;
    unsigned char *data = NULL;
    FILE *f;

    snprintf(name, sizeof(name), "%s/lost%s%s", root, folder, path);

    for (c = name + strlen(root); *c != '\0'; c++)
    {
        *c = (*c == '\\') ? '/' : *c;
    }

    if ((f = fopen(name, "rb")) != NULL)
    {
        fseek(f, 0, SEEK_END);
        *size = ftell(f);
        rewind(f);
        data = (unsigned char *)malloc((size_t)*size);
        CHECK(fread(data, 1, (size_t)*size, f) == (size_t)*size);
        fclose(f);
    }

    return data;
}

static unsigned char *read_disc(void *ctx, const char *path, long *size)
{
    (void)ctx;

    return proto_bigfile_read(disc[DISC], path, size);
}

static unsigned char *read_april(void *ctx, const char *path, long *size)
{
    (void)ctx;

    return proto_bigfile_read(disc[PROTO_DISC_APRIL], path, size);
}

static unsigned char *read_may(void *ctx, const char *path, long *size)
{
    (void)ctx;

    return proto_bigfile_read(disc[PROTO_DISC_MAY], path, size);
}

static unsigned char *read_lost(void *ctx, const char *path, long *size)
{
    (void)ctx;

    return whole_file("", path, size);
}

static unsigned char *read_both(void *ctx, const char *path, long *size)
{
    unsigned char *data = read_lost(ctx, path, size);

    return (data != NULL) ? data : read_disc(ctx, path, size);
}

static unsigned char *read_sunlight(void *ctx, const char *path, long *size)
{
    static const char forge[] = "\\kain2\\area\\forge\\bin\\";

    return (strncmp(path, forge, sizeof(forge) - 1) != 0) ? read_disc(ctx, path, size) :
        whole_file("/sunlight/", path + sizeof(forge) - 1, size);
}

static unsigned char *read_water(void *ctx, const char *path, long *size)
{
    (void)ctx;

    return whole_file("/uncut", path, size);
}

/* --- the builders, in the game's order: the first file with a path is the one that it loads --- */

static int spirit_cast(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_spirit_cast_anim(read, read_april, add, ctx, report, size);
}

static int monster_clip(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_monster_clip(read, read_april, add, ctx, report, size);
}

static int worshipper_clip(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_worshipper_clip(read, read_april, add, ctx, report, size);
}

static int reaver_icons(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_reaver_icons(read, read_april, add, ctx, report, size);
}

/* with the sign of April's menu, as a player without the Remaster gets it */
static int spirit_relic(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_spirit_relic(read, read_april, add, ctx, NULL, report, size);
}

static int spirit_sparks(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_spirit_sparks(read, read_april, add, ctx, report, size);
}

static int ramp_clips(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_ramp_clips(read, read_april, add, ctx, report, size);
}

static int boss_music(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_boss_music(read, read_may, add, ctx, report, size);
}

static int glyph_music(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    return uncut_glyph_music(read, read_may, add, ctx, report, size);
}

static int lost_music(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size)
{
    (void)ctx;
    report[0] = '\0';
    uncut_lost_music(read, add);

    return 1;
}

static unsigned char *read_served(void *ctx, const char *path, long *size);

/* and the rooms that only the Lost Levels have */
static unsigned char *read_served_or_lost(void *ctx, const char *path, long *size)
{
    unsigned char *data = read_served(ctx, path, size);

    return (data != NULL) ? data : read_lost(ctx, path, size);
}

/* a builder with its own rooms, or a way of uncut_routes.c */
static const struct
{
    const char *name;
    int (*build)(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t size);
    UncutReadFile read;
    UncutWay way;               /* without `build` */
} builder[] =
{
    { "the Sunlight Forge", uncut_sunlight_forge, read_sunlight },
    { "the Water Forge's scene", uncut_water_forge, read_water },
    { "the way into the Pillars", NULL, NULL, WAY_PILLARS },
    { "the Spirit Glyph's relic", spirit_relic, read_disc },
    { "the ways to the Smokestack and the Oracle's Cave", NULL, NULL, WAY_SMOKESTACK },
    { "the way to the Sound Glyph", NULL, NULL, WAY_SOUND_GLYPH },
    { "the way to the Sunlight Glyph", NULL, NULL, WAY_SUNLIGHT_GLYPH },
    { "the way to the Force Glyph", NULL, NULL, WAY_FORCE_GLYPH },
    { "the Sound Forge", NULL, NULL, WAY_SOUND_FORGE },
    { "the sounding pipes", NULL, NULL, WAY_CATHEDRAL },
    { "the reed", NULL, NULL, WAY_REED },
    { "the window of the Water Glyph's tower", NULL, NULL, WAY_TOWER },
    { "the second Kain fight", uncut_kain2, read_disc },
    { "the tomb guardian's scene", uncut_guard_scene, read_disc },
    { "Turel's fight", uncut_turel_scene, read_both },
    { "the themes of Turel and Dumah", boss_music, read_disc },
    { "the tomb's music at the Sound Glyph", glyph_music, read_disc },
    { "the forges' music", uncut_forge_music, read_disc },
    { "the used forges and glyph rooms", uncut_solved_music, read_disc },
    { "the Priestess' object", uncut_priestess_object, read_both },
    { "the way to the Retreat", NULL, NULL, WAY_RETREAT },
    { "the third Kain fight", NULL, NULL, WAY_KAIN3 },      /* it changes the rooms of the way before it (waits) */
    { "the door before the bridge", NULL, NULL, WAY_RETREAT_SEAL },
    { "the views of the Cathedral's rooms", uncut_pipe_views, read_served },
    { "the Undercity", NULL, NULL, WAY_UNDERCITY },
    { "the Citadel at night", NULL, NULL, WAY_CITADEL },
    { "the Spirit Forge", NULL, NULL, WAY_SPIRIT_FORGE },
    { "the Fire Forge", NULL, NULL, WAY_FIRE_FORGE },
    { "the way over the bridge", NULL, NULL, WAY_PINNACLE },
    { "the ending", uncut_ending, read_served_or_lost },
    { "the Lost Levels' music", lost_music, read_lost },
    { "the Spirit Glyph's cast", spirit_cast, read_disc },
    { "a possessed Turelim's arms", monster_clip, read_disc },
    { "a possessed worshipper's arms", worshipper_clip, read_disc },
    { "April's pictures of the Reavers", reaver_icons, read_disc },
    { "a block on a ramp", ramp_clips, read_disc },
    { "the sparks of the Spirit Glyph's relic", spirit_sparks, read_disc }
};

typedef struct
{
    char path[64];
    unsigned char *data;
    long size;
    UncutReadFile read;         /* of its builder */
    Level *level;               /* a room, loaded by the game's code */
} Made;

static Made made[MAX_FILES];
static int count, again;        /* the files, and those that the second run made */
static UncutReadFile reader;

/* The first file with this path from `from` on and before `to`, or -1 */
static int find_made(const char *path, int from, int to)
{
    for (; (from < to) && (strcmp(made[from].path, path) != 0); from++)
    {
    }

    return (from < to) ? from : -1;
}

/* The third Kain fight, the door before the bridge, the way over the bridge and the reed change these (uncut_files.c). They
 * read the files of earlier builders, and their own replace them. The Smokestack's way asks for the relic. */
static int waits(const char *path)
{
    return (strstr(path, "\\retreat\\") != NULL) || (strstr(path, "\\treat11.") != NULL) || (strstr(path, "\\treat12.crm") != NULL) ||
        (strstr(path, "\\treat14.") != NULL) || (strstr(path, "\\cathy55.drm") != NULL) || (strstr(path, "\\cathy65.") != NULL) ||
        (strstr(path, "\\cathy19.drm") != NULL) || (strstr(path, "\\cathy19.crm") != NULL) || (strstr(path, "\\cathy21.crm") != NULL) ||
        (strstr(path, "\\ispirit.") != NULL);
}

/* `ctx` has the number of files that earlier builders made. NULL: only the player's own files */
static unsigned char *read_route(void *ctx, const char *build, const char *path, long *size)
{
    static const char vision[] = "\\kain2\\area\\movie\\bin\\";
    int i = ((ctx != NULL) && (build == NULL) && waits(path)) ? find_made(path, 0, *(int *)ctx) : -1;
    int lost = (build != NULL) && (strcmp(build, LOST) == 0);
    unsigned char *data;

    if (i >= 0)
    {
        *size = made[i].size;
        return memcpy(malloc((size_t)*size), made[i].data, (size_t)*size);
    }

    if (strncmp(path, vision, sizeof(vision) - 1) == 0)
    {
        return whole_file("/movie/", path + sizeof(vision) - 1, size);
    }

    data = lost ? NULL : proto_bigfile_read(disc[(build == NULL) ? DISC : proto_disc_by_date(build)], path, size);

    return ((data != NULL) || ((build != NULL) && !lost)) ? data : whole_file("", path, size);
}

/* a room with the changes of the builders before */
static unsigned char *read_served(void *ctx, const char *path, long *size)
{
    int i, last = -1;

    for (i = 0; (i = find_made(path, i, count)) >= 0; i++)
    {
        last = i;
    }

    if (last < 0)
    {
        return read_disc(ctx, path, size);
    }

    *size = made[last].size;

    return memcpy(malloc((size_t)*size), made[last].data, (size_t)*size);
}

static int build(int i, UncutAddFile add, int *before, char *report, size_t size)
{
    return (builder[i].build != NULL) ? builder[i].build(builder[i].read, add, NULL, report, size) :
        uncut_way(builder[i].way, read_route, add, before, report, size);
}

static void add_file(void *ctx, const char *path, const unsigned char *data, long size)
{
    Made *m = &made[count];

    (void)ctx;
    CHECK((count < MAX_FILES) && (strlen(path) < sizeof(m->path)) && (size > 0));
    strcpy(m->path, path);
    m->data = (unsigned char *)malloc((size_t)size);
    memcpy(m->data, data, (size_t)size);
    m->size = size;
    m->read = ((reader == read_served) || (reader == read_served_or_lost)) ? read_disc : reader;     /* the rooms before it are loaded by then */
    count++;
}

static void add_again(void *ctx, const char *path, const unsigned char *data, long size)
{
    const Made *m = &made[again];

    (void)ctx;
    CHECK((again < count) && (strcmp(path, m->path) == 0));
    CHECK((size == m->size) && (memcmp(data, m->data, (size_t)size) == 0));
    again++;
}

/* Each builder runs two times. The memory that malloc gives has other bytes in the second run, so data that was never set differs. */
static void test_builders(void)
{
    char report[700];
    int i, k, before;

    for (i = 0; i < COUNT(builder); i++)
    {
        scenario = builder[i].name;
        reader = builder[i].read;
        before = again = count;
        mallopt(M_PERTURB, 0x35);

        if (!build(i, add_file, &before, report, sizeof(report)))
        {
            fault("the builder refuses:", report);
            continue;
        }

        if (strstr(report, "missing") != NULL)
        {
            fault("the builder leaves something out:", report);
        }

        CHECK(count > before);
        mallopt(M_PERTURB, 0xCA);
        CHECK(build(i, add_again, &before, report, sizeof(report)) && (again == count));

        for (k = (builder[i].build == NULL) ? before - 1 : -1; k >= 0; k--)
        {
            if (waits(made[k].path) && (find_made(made[k].path, before, count) >= 0))
            {
                free(made[k].data);
                made[k] = made[--count];
            }
        }
    }

    mallopt(M_PERTURB, 0);
}

/* --- the rooms that they make --- */

static int ends_with(const char *path, const char *end)
{
    return (strlen(path) >= strlen(end)) && (strcmp(path + strlen(path) - strlen(end), end) == 0);
}

/* the file in the memory as the game loads it. Each pointer is in the body. */
static void *load(unsigned char *file, long size)
{
    long pointers = *(long *)file, table = ((pointers + 512) / 512) * 512 * 4, end = size - table, i;
    long *place = (long *)malloc((size_t)(pointers + 1) * sizeof(long));

    CHECK((pointers > 0) && (table < size));
    memcpy(place, file + 4, (size_t)pointers * sizeof(long));
    CHECK(LOAD_RelocBinaryData((intptr_t *)file, size) == table);

    for (i = 0; i < pointers; i++)
    {
        CHECK((place[i] >= 0) && (place[i] <= end - 4) && ((place[i] & 3) == 0));
        CHECK((*(unsigned char **)(file + place[i]) >= file) && (*(unsigned char **)(file + place[i]) <= file + end));
    }

    free(place);

    return file;
}

static const unsigned char *body_of(const unsigned char *file) { return file + ((*(const long *)file + 512) / 512) * 512 * 4; }

/* The tomb with the shorter scene is the disc's, but for the script of the scene and the place of marker 17 */
static void test_guard_room(void)
{
    static const char path[] = "\\kain2\\area\\boss\\bin\\boss2.drm";
    const Made *m = &made[find_made(path, 0, count)];
    const unsigned char *old, *new = body_of(m->data);
    unsigned char *file, *copy;
    long size, length, script = 0, marker = 0, i;
    const Level *level;

    scenario = "the tomb";
    file = read_disc(NULL, path, &size);
    old = body_of(file);
    length = size - (old - file);
    copy = memcpy(malloc((size_t)size), file, (size_t)size);
    level = load(copy, size);

    for (i = 0; i < level->PuzzleInstances->numPuzzles; i++)
    {
        const Event *event = level->PuzzleInstances->eventInstances[i];

        script = (event->eventNumber == -1) ? (const unsigned char *)event->actionList - copy : script;
    }

    for (i = 0; i < level->numIntros; i++)
    {
        const Intro *intro = &level->introList[i];

        marker = ((strcmp(intro->name, "marker") == 0) && (intro->intronum == 17)) ? (const unsigned char *)&intro->position - copy : marker;
    }

    CHECK((script != 0) && (marker != 0) && (m->size - (new - m->data) > length));

    for (i = 0; i < length; i++)
    {
        CHECK((old[i] == new[i]) || ((i >= script) && (i < script + 4)) || ((i >= marker) && (i < marker + (long)sizeof(Position))));
    }

    free(copy);
    free(file);
}

/* the room `name` ("lair33") as the game would load it, or NULL for one that nobody made */
static Level *made_room(const char *name, int length)
{
    int i;

    for (i = 0; i < count; i++)
    {
        const char *file = strrchr(made[i].path, '\\') + 1;

        if ((made[i].level != NULL) && (_strnicmp(file, name, (size_t)length) == 0) && (file[length] == '.'))
        {
            return made[i].level;
        }
    }

    return NULL;
}

static int portals(Level *level, StreamUnitPortal **list)
{
    *list = (StreamUnitPortal *)((long *)level->terrain->StreamUnits + 1);

    return (int)*(long *)level->terrain->StreamUnits;
}

/* a face of the terrain starts the signals with this number */
static int has_trigger(Level *level, long num)
{
    Terrain *t = level->terrain;
    int i;

    for (i = 0; i < t->numFaces; i++)
    {
        TFace *face = &t->faceList[i];

        if ((face->attr & SIGNAL_FACE) && (face->textoff != NO_SIGNAL) && (((MultiSignal *)((char *)t->signals + face->textoff))->signalNum == num))
        {
            return 1;
        }
    }

    return 0;
}

/* a room that only a scene shows: its doorways have no trigger, and its fog is far or the scene sets it */
static int is_view(const char *room)
{
    static const char *const view[] = { PIPE_VIEW, ENDING_VIEW, ENDING_BRIDGE, ENDING_TOWER, ENDING_LAKE };
    int i;

    for (i = 0; (i < COUNT(view)) && (strncmp(room, view[i], strlen(view[i])) != 0); i++)
    {
    }

    return i < COUNT(view);
}

/* Each doorway has its trigger. If the room behind it is made too, that one has the doorway back, with these numbers. */
static void check_doorways(Level *level, const char *room, int length)
{
    StreamUnitPortal *portal, *back;
    int n = portals(level, &portal), i, k;

    for (i = 0; i < n; i++)
    {
        const char *comma = strchr(portal[i].tolevelname, ',');
        Level *other = (comma != NULL) ? made_room(portal[i].tolevelname, (int)(comma - portal[i].tolevelname)) : NULL;
        int there = (comma != NULL) ? atoi(comma + 1) : 0, matches = 0;

        if ((comma == NULL) || (has_trigger(level, portal[i].MSignalID) == (is_view(room) || is_view(portal[i].tolevelname))))
        {
            fault("the wrong trigger for the doorway to", portal[i].tolevelname);
        }

        for (k = (other != NULL) ? portals(other, &back) - 1 : -1; k >= 0; k--)
        {
            const char *name = back[k].tolevelname;

            matches |= (back[k].MSignalID == there) && (_strnicmp(name, room, (size_t)length) == 0) && (name[length] == ',') &&
                (atoi(name + length + 1) == portal[i].MSignalID);
        }

        /* lair35 is another lair33 that no room leads to: its own way in, lair34, does not exist. The disc's cathy67 and
         * cathy69 name a doorway of each other that leads to cathy49. The disc's cityout4 has no doorway to cityout5, and its fire4 none to fire2 */
        if ((other != NULL) && !matches && (strncmp(room, "lair35", (size_t)length) != 0) && (strcmp(portal[i].tolevelname, "cathy69,107") != 0) &&
            (strcmp(portal[i].tolevelname, "cathy67,102") != 0) && (strcmp(portal[i].tolevelname, "cityout4,24") != 0) &&
            ((strncmp(room, "fire2", (size_t)length) != 0) || (strcmp(portal[i].tolevelname, "fire4,14") != 0)))
        {
            fault("no way back from", portal[i].tolevelname);
        }
    }
}

/* the picture and its colours are in the room's block, which is 512 x 256 words at (512, 0) */
static int in_block(const TextureFT3 *t)
{
    int depth = (t->tpage >> 7) & 3, x = (t->tpage & 15) * 64, y = (t->tpage & 16) * 16, clut = (t->clut & 63) * 16;
    int u = (t->u0 > t->u1) ? t->u0 : t->u1;

    u = (t->u2 > u) ? t->u2 : u;

    return (x >= 512) && (x + (u >> (2 - ((depth > 2) ? 2 : depth))) < 1024) && (y == 0) &&
        ((depth >= 2) || ((clut >= 512) && (clut + ((depth == 0) ? 16 : 256) <= 1024) && ((t->clut >> 6) < 256)));
}

/* Each leaf of a terrain group's list is whole, and each way through its tree ends at one of them. How many leaves the tree has */
static int walk_tree(const BSPTree *tree, const BSPNode *node, int deep)
{
    const BSPLeaf *leaf = (const BSPLeaf *)node;

    if (node->flags & 0x2)
    {
        CHECK((leaf >= tree->startLeaves) && (leaf < tree->endLeaves) && (((const char *)leaf - (const char *)tree->startLeaves) % sizeof(BSPLeaf) == 0));
        return 1;
    }

    CHECK((deep < 1000) && ((const void *)node < (const void *)tree->startLeaves));

    return walk_tree(tree, (const BSPNode *)node->front, deep + 1) + walk_tree(tree, (const BSPNode *)node->back, deep + 1);
}

static void check_trees(Level *level)
{
    int i;

    for (i = 0; i < level->terrain->numBSPTrees; i++)
    {
        const BSPTree *tree = &level->terrain->BSPTreeArray[i];
        const long bytes = (const char *)tree->endLeaves - (const char *)tree->startLeaves;

        CHECK((bytes == 0) || ((bytes % sizeof(BSPLeaf) == 0) && (walk_tree(tree, tree->bspRoot, 0) == (int)(bytes / sizeof(BSPLeaf)))));      /* 0: an empty group of the disc */
    }
}

static void check_faces(Level *level)
{
    Terrain *t = level->terrain;
    int i;

    for (i = 0; i < t->numFaces; i++)
    {
        TFace *face = &t->faceList[i];

        CHECK((face->face.v0 < t->numVertices) && (face->face.v1 < t->numVertices) && (face->face.v2 < t->numVertices));
        CHECK(abs((short)face->normal) < t->numNormals);

        if (face->textoff == NO_SIGNAL)
        {
            continue;
        }

        if (face->attr & SIGNAL_FACE)
        {
            CHECK((char *)t->signals + face->textoff < (char *)level->SignalListEnd);
        }
        else
        {
            TextureFT3 *texture = (TextureFT3 *)((char *)t->StartTextureList + face->textoff);

            CHECK((texture < (TextureFT3 *)t->EndTextureList) && in_block(texture));
        }
    }
}

/* an object that the builder added is in the room's list. The game loads no other ones (LoadLevelObjects). */
static void check_objects(Level *level, Level *before)
{
    int i, k;

    for (i = 0; i < level->numIntros; i++)
    {
        const Intro *intro = &level->introList[i];
        const char *name;
        int old = 0;

        for (k = 0; (before != NULL) && (k < before->numIntros); k++)
        {
            old |= (before->introList[k].UniqueID == intro->UniqueID) && (strcmp(before->introList[k].name, intro->name) == 0);
        }

        /* a place and a camera's path have no object. Raziel and the souls are always loaded (GAMELOOP_InitStandardObjects) */
        if (old || (strcmp(intro->name, "marker") == 0) || (strcmp(intro->name, "campath") == 0) || (strcmp(intro->name, "raziel") == 0) ||
            (strcmp(intro->name, "soul") == 0))
        {
            continue;
        }

        for (name = level->objectNameList; ((unsigned char)*name != 255) && (strcmp(name, intro->name) != 0); name += 16)
        {
        }

        if ((unsigned char)*name == 255)
        {
            fault("the object list lacks", intro->name);
        }
    }
}

/* The game draws no face that is 12288 away (MAX_DEPTH in port/src/hasm). With a fog that ends later, whole walls
 * appear at once. The rooms of `small` have none, and are not that long. Only a fog that ends past 20000 is a far
 * view (FAR_VIEW), and that is for a scene: no room has it from its start. */
static void check_fog(const Level *level, const char *room)
{
    static const char *const small[] = { "lair9.", "aluka13.", "aluka47.", "forge6." };
    int i;

    for (i = 0; i < COUNT(small); i++)
    {
        if (strncmp(room, small[i], strlen(small[i])) == 0)
        {
            return;
        }
    }

    if (!is_view(room) && ((level->holdFogFar > 12288) || (level->spectralFogFar > 12288)))
    {
        fault("no fog in", room);
    }
}

static void test_files(void)
{
    int i, k, rooms = 0;

    for (i = 0; i < count; i++)
    {
        Made *m = &made[i];

        scenario = m->path;

        if (ends_with(m->path, ".crm"))
        {
            CHECK((m->size == CRM_SIZE) || (strstr(m->path, "\\object\\") != NULL));
        }
        else if (ends_with(m->path, ".drm"))
        {
            void *body;

            if (uncut_new_ids(m->path, m->data, m->size) < 0)
            {
                fault("no new UniqueIDs in", m->path);
            }

            body = load(m->data, m->size);

            m->level = (strstr(m->path, "\\area\\") != NULL) ? (Level *)body : NULL;

            for (k = 0; k < i; k++)
            {
                m->level = (strcmp(made[k].path, m->path) == 0) ? NULL : m->level;      /* the game loads the first one */
            }
        }
    }

    for (i = 0; i < count; i++)
    {
        const char *room = strrchr(made[i].path, '\\') + 1;
        long size = 0;
        unsigned char *file;

        if (made[i].level == NULL)
        {
            continue;
        }

        scenario = made[i].path;
        rooms++;
        check_faces(made[i].level);
        check_trees(made[i].level);
        check_fog(made[i].level, room);
        check_doorways(made[i].level, room, (int)strcspn(room, "."));
        file = (made[i].read != NULL) ? made[i].read(NULL, made[i].path, &size) : read_route(NULL, NULL, made[i].path, &size);
        check_objects(made[i].level, (file != NULL) ? (Level *)load(file, size) : NULL);
        free(file);
    }

    printf("disc: %d files, %d rooms, %d faults\n", count, rooms, faults);
}

/* --- each room of the game, with the files that it loads --- */

enum { MAX_ROOMS = 500, WORDS = 512, LINES = 256, DISC_ONLY = 0, UNCUT = 1 };

typedef struct
{
    char name[16];
    Level *level;               /* NULL: no such room */
    const unsigned short *block;
    unsigned char *file[2];     /* what this list has read */
    unsigned char *old;         /* the .crm before any builder, for test_objects */
} Room;

typedef struct
{
    Room room[MAX_ROOMS];
    int rooms, uncut;
} World;

static World worlds[2];

/* the file that the game loads: with -uncut a builder's comes first, and the Lost Levels come last */
static unsigned char *game_file(World *w, Room *room, int block)
{
    char path[64];
    unsigned char *data;
    long size;
    int i;

    area_path(room->name, block ? "crm" : "drm", path, sizeof(path));

    for (i = 0; w->uncut && (i < count); i++)
    {
        if (strcmp(made[i].path, path) == 0)
        {
            return block ? made[i].data : (unsigned char *)made[i].level;
        }
    }

    /* the Water Forge in aluka47's place (add_uncut_lost_files) comes before the disc */
    data = w->uncut ? whole_file("/uncut", path, &size) : NULL;
    data = (data != NULL) ? data : proto_bigfile_read(disc[DISC], path, &size);

    if ((data == NULL) && w->uncut)
    {
        data = whole_file("", path, &size);
    }

    CHECK((data == NULL) || !w->uncut || (uncut_new_ids(path, data, size) >= 0));

    room->file[block] = data;

    if ((data == NULL) || (block && (size != CRM_SIZE)))
    {
        return NULL;
    }

    return block ? data : (unsigned char *)load(data, size);
}

static Room *find_room(World *w, const char *name, int length)
{
    Room *room = w->room;
    unsigned char *block;

    for (; room < &w->room[w->rooms]; room++)
    {
        if ((_strnicmp(room->name, name, (size_t)length) == 0) && (room->name[length] == '\0'))
        {
            return room;
        }
    }

    CHECK((w->rooms < MAX_ROOMS) && (length < (int)sizeof(room->name)));
    w->rooms++;
    memcpy(room->name, name, (size_t)length);
    _strlwr(room->name);
    room->level = (Level *)game_file(w, room, 0);
    block = game_file(w, room, 1);
    room->block = (block != NULL) ? (const unsigned short *)(block + CRM_HEADER) : NULL;
    room->level = (block != NULL) ? room->level : NULL;

    return room;
}

/* the room behind doorway `i`, or NULL for a gate and for a room that does not exist */
static Room *next_room(World *w, const Room *room, int i)
{
    StreamUnitPortal *portal;
    const char *name = (portals(room->level, &portal) > i) ? portal[i].tolevelname : "";
    Room *next = (strchr(name, ',') != NULL) ? find_room(w, name, (int)strcspn(name, ",")) : NULL;

    return ((next != NULL) && (next->level != NULL) && (next != room)) ? next : NULL;
}

/* --- the texture blocks --- */

/* a texture entry's picture, in words of the block */
typedef struct
{
    int depth;                  /* 0: 16 colours, 1: 256, 2: the words are colours */
    int x, u0, u1, v0, v1;      /* the page, and the texels in it */
    int clutX, clutY;
} Picture;

static Picture picture_of(const TextureFT3 *t)
{
    Picture p = { (t->tpage >> 7) & 3, (t->tpage & 15) * 64 - 512, t->u0, t->u0, t->v0, t->v0, (t->clut & 63) * 16 - 512, t->clut >> 6 };
    const int u[2] = { t->u1, t->u2 }, v[2] = { t->v1, t->v2 };
    int i;

    p.depth = (p.depth > 2) ? 2 : p.depth;

    for (i = 0; i < 2; i++)
    {
        p.u0 = (u[i] < p.u0) ? u[i] : p.u0;
        p.u1 = (u[i] > p.u1) ? u[i] : p.u1;
        p.v0 = (v[i] < p.v0) ? v[i] : p.v0;
        p.v1 = (v[i] > p.v1) ? v[i] : p.v1;
    }

    return p;
}

static int texel(const unsigned short *block, const Picture *p, int u, int v)
{
    int word = block[v * WORDS + p->x + (u >> (2 - p->depth))], bits = 4 << p->depth;

    return (p->depth == 2) ? word : block[p->clutY * WORDS + p->clutX + ((word >> ((u & ((16 / bits) - 1)) * bits)) & ((1 << bits) - 1))];
}

/* 1 if the two blocks show another picture: more than 1.5 of 31 for a colour, on
 * average. The conversion of a picture to 16 colours changes less. */
static int shows_other(const TextureFT3 *t, const unsigned short *a, const unsigned short *b)
{
    Picture p = picture_of(t);
    long sum = 0, n = 0;
    int u, v, k;

    CHECK(in_block(t));

    for (v = p.v0; v <= p.v1; v += 2)
    {
        for (u = p.u0; u <= p.u1; u += 2)
        {
            int c = texel(a, &p, u, v), d = texel(b, &p, u, v);

            for (k = 0; k < 15; k += 5, n++)
            {
                sum += abs(((c >> k) & 31) - ((d >> k) & 31));
            }
        }
    }

    return 2 * sum > 3 * n;
}

static double area(const Terrain *t, const TFace *face)
{
    const Position *p[3] = { (const Position *)&t->vertexList[face->face.v0].vertex, (const Position *)&t->vertexList[face->face.v1].vertex,
        (const Position *)&t->vertexList[face->face.v2].vertex };
    double a[3] = { p[1]->x - p[0]->x, p[1]->y - p[0]->y, p[1]->z - p[0]->z }, b[3] = { p[2]->x - p[0]->x, p[2]->y - p[0]->y, p[2]->z - p[0]->z };
    double x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];

    return sqrt(x * x + y * y + z * z);
}

/* the face's picture, or NULL. pillars10 has faces and no pictures. */
static const TextureFT3 *texture_of(const Terrain *t, const TFace *face)
{
    const TextureFT3 *texture = (const TextureFT3 *)((char *)t->StartTextureList + face->textoff);

    return ((face->attr & SIGNAL_FACE) || (texture >= (TextureFT3 *)t->EndTextureList)) ? NULL : texture;
}

/* The percent of the faces of `next` that show another picture in the block of
 * `room`, rounded up. The game draws them so when it cannot wait for the block of
 * `next` (port_block_wait). */
static int wrong_share(const Room *room, const Room *next)
{
    const Terrain *t = next->level->terrain;
    int entries = (int)((TextureFT3 *)t->EndTextureList - (TextureFT3 *)t->StartTextureList), i;
    signed char *seen = (signed char *)calloc((size_t)entries + 1, 1);
    double all = 0, wrong = 0;

    for (i = 0; i < t->numFaces; i++)
    {
        const TextureFT3 *texture = texture_of(t, &t->faceList[i]);
        double size = area(t, &t->faceList[i]);
        int k = (texture != NULL) ? (int)(texture - (TextureFT3 *)t->StartTextureList) : 0;

        if (texture != NULL)
        {
            seen[k] = seen[k] ? seen[k] : (signed char)(shows_other(texture, next->block, room->block) ? 1 : -1);
            all += size;
            wrong += (seen[k] == 1) ? size : 0;
        }
    }

    free(seen);

    return (wrong > 0) ? (int)ceil(100 * wrong / all) : 0;
}

/* The doorways whose next room does not fit into the block, with the percent that
 * is wrong. A limit can only go down, unless faces with a right picture go (the ramps
 * of undrct12). Or nobody sees the new faces: the strip that Raziel climbs in mrlock2 is
 * behind the fog, 13,000 from the doorway of mrlock1. The finished walls of cathy56 and cathy63 need more
 * pictures than the one that covered them: what a doorway shows of them has its place, and most of the rest has one colour.
 * So has the door of treat11 from retreat1, which shows a few points of it at the top of the stairs. The closed column
 * of cathy65 is only in a scene in its own room. cathy33's block has no place for the pictures of the ring under it.
 * undrct24 shows neither the ceiling of undrct25 nor its door, and the Priestess' pictures have the places.
 * Round lair4 and lair9 the blocks have the pictures that a doorway shows the most of. This counts by area, so some limits went up. */
static const struct
{
    const char *next, *room;
    int limit;
} known[] =
{
    { "mrlock5", "mrlock6", 80 }, { "mrlock2", "mrlock3", 39 }, { "cathy63", "cathy56", 33 }, { "adda1", "oracle2", 28 },
    { "lair31", "lair9", 22 }, { "treat14", "cathy56", 22 }, { "cathy63", "cathy55", 19 }, { "cathy55", "cathy63", 18 },
    { "mrlock3", "lair9", 17 }, { "mrlock12", "lair11", 14 }, { "lair11", "lair4", 11 }, { "nightb5", "adda1", 10 },
    { "mrlock9", "lair4", 10 }, { "lair12", "lair4", 8 }, { "lair9", "lair31", 8 }, { "lair4", "lair11", 8 },
    { "lair9", "mrlock3", 8 }, { "undrct12", "undrct11", 7 }, { "mrlock7", "mrlock1", 6 }, { "cathy56", "treat14", 5 },
    { "cathy56", "cathy63", 7 }, { "lair9", "lair20", 5 }, { "lair9", "lair7", 5 }, { "lair9", "lair16", 5 },
    { "lair9", "lair17", 5 }, { "lair9", "lair21", 5 }, { "mrlock2", "mrlock1", 5 }, { "mrlock4", "mrlock10", 5 },
    { "lair7", "lair9", 4 }, { "lair17", "lair9", 4 }, { "lair21", "lair9", 4 }, { "lair9", "lair6", 4 },
    { "lair2", "lair24", 4 }, { "oracle1", "oracle23", 4 }, { "lair2", "lair30", 4 }, { "lair24", "lair11", 4 },
    { "oracle2", "adda1", 3 }, { "adda1", "nightb5", 2 }, { "lair2", "lair23", 2 }, { "lair2", "lair25", 2 },
    { "treat11", "retreat1", 5 }, { "lair4", "lair12", 2 }, { "lair7", "lair6", 2 }, { "lair19", "lair20", 2 },
    { "lair4", "mrlock9", 2 }, { "mrlock6", "mrlock5", 1 }, { "mrlock7", "mrlock8", 1 }, { "oracle5", "oracle3", 1 },
    { "retreat1", "treat11", 1 }, { "undrct3", "undrct26", 1 }, { "undrct15", "undrct16", 1 }, { "lair30", "lair31", 1 },
    { "lair12", "lair25", 1 }, { "cathy19", "cathy33", 2 }, { "cathy65", "cathy19", 1 }, { "cathy65", "cathy27", 1 },
    { "cathy65", "cathy30", 1 }, { "cathy65", "cathy31", 1 }, { "undrct25", "undrct24", 7 }
};

static int limit_of(const Room *next, const Room *room)
{
    int i;

    for (i = 0; i < COUNT(known); i++)
    {
        if ((strcmp(known[i].next, next->name) == 0) && (strcmp(known[i].room, room->name) == 0))
        {
            return known[i].limit;
        }
    }

    return 0;
}

/* The first rooms are the ones that the list has. The walk adds the rooms behind their doorways. */
static void test_blocks(World *w)
{
    char what[80];
    int i, k, n, doorways = 0, limits = 0;

    find_room(w, "under1", 6);

    for (i = 0; i < w->rooms; i++)
    {
        const Room *room = &w->room[i];
        StreamUnitPortal *portal;

        n = (room->level != NULL) ? portals(room->level, &portal) : 0;

        for (k = 0; k < n; k++)
        {
            Room *next = next_room(w, room, k);
            int wrong, limit, before;

            for (before = 0; (next != NULL) && (before < k); before++)
            {
                next = (next_room(w, room, before) == next) ? NULL : next;      /* a second doorway to the same room */
            }

            if ((next == NULL) || is_view(room->name) || is_view(next->name))      /* uncut_scene_block.c changes the block for a view */
            {
                continue;
            }

            wrong = wrong_share(room, next);
            limit = w->uncut ? limit_of(next, room) : 0;
            doorways++;
            limits += limit > 0;

            if (wrong != limit)
            {
                snprintf(what, sizeof(what), "%d %% (limit %d) of %s is wrong in the block of", wrong, limit, next->name);
                fault(what, room->name);
            }
        }
    }

    CHECK((doorways > 700) && (limits == (w->uncut ? COUNT(known) : 0)));
    printf("blocks: %d rooms, %d doorways, %d with a limit\n", w->rooms, doorways, limits);
}

/* --- objects that draw from the block of their room --- */

typedef struct
{
    char name[17];
    Object *object;             /* NULL: it has a place of its own in the video memory */
    unsigned char *file;
    const Room *checked;        /* a room has many of one object */
} Prop;

enum { MAX_PROPS = 800 };

static Prop props[MAX_PROPS];
static int prop_count;

static Prop *find_prop(const char *name)
{
    Prop *prop = props;
    char path[64];
    long size;
    int i;

    for (; prop < &props[prop_count]; prop++)
    {
        if (_stricmp(prop->name, name) == 0)
        {
            return prop;
        }
    }

    CHECK(prop_count < MAX_PROPS);
    prop_count++;
    snprintf(prop->name, sizeof(prop->name), "%s", name);
    snprintf(path, sizeof(path), "\\kain2\\object\\%s\\%s.drm", name, name);
    prop->file = whole_file("/uncut", path, &size);
    prop->file = (prop->file != NULL) ? prop->file : read_disc(NULL, path, &size);
    prop->file = (prop->file != NULL) ? prop->file : read_lost(NULL, path, &size);

    if (prop->file != NULL)
    {
        prop->file = (unsigned char *)realloc(prop->file, (size_t)(size + 3) & ~3);     /* the game copies whole words */
        prop->object = (Object *)load(prop->file, size);

        for (i = 0; i < prop->object->numModels; i++)
        {
            CHECK(prop->object->modelList[i] != NULL);
        }

        /* its pictures are in the room's block, and the game draws it (INSTANCE_IntroduceInstance) */
        prop->object = ((prop->object->vramSize.x == -1) && !(prop->object->oflags2 & 0x80)) ? prop->object : NULL;
    }

    return prop;
}

/* Each pickup brings the energy of one cast, and Sunlight, the first one, of four. A loaded save gets the same. */
static void test_glyphs(void)
{
    static const char *const pickups[] = { "gforce", "gstone", "gsound", "gwater", "gfire", "gsnlght" };
    Object *menu = (Object *)find_prop("glphicon")->file;
    const GlyphTuneData *tune = (GlyphTuneData *)menu->data;
    int i, all = 0;

    scenario = "the glyphs' costs and pickups";
    objectAccess[GLPHICON].object = menu;

    for (i = 0; i < COUNT(pickups); i++)
    {
        const PhysObCollectibleProperties *pickup = (const PhysObCollectibleProperties *)((Object *)find_prop(pickups[i])->file)->data;
        unsigned long ability = (pickup->collectValue & 0xFF) << 17;
        int energy = port_uncut_glyph_energy(ability, pickup->collectValue >> 8);

        CHECK((pickup->collectClass == 3) && (ability == 1UL << (18 + i)));
        CHECK(energy == port_uncut_glyph_energy_max(ability, 0));
        CHECK((tune->glyph_costs[i] > 0) && (energy == port_uncut_glyph_cost(tune->glyph_costs, i + 1) * ((i == 5) ? 4 : 1)));
        CHECK((tune->glyph_range[i] > 0) && (port_uncut_glyph_range(tune->glyph_range, i + 1) > 0));
        all += energy;
    }

    all += port_uncut_glyph_energy(1UL << 25, 0);       /* the Spirit Glyph */
    CHECK((all <= 52) && (all == port_uncut_glyph_energy_max(~0UL, 0)));       /* the game's limit */
}

/* The clip of a vampire that the Sunlight Glyph blinds comes from its own object, for each age. An empty role makes the
 * game read the row before its table (MON_PlayAnimFromList). */
static void test_blind_clips(void)
{
    static const char *const vampires[] = { "skinner", "ronin", "wallcr", "morlock", "aluka" };
    int i, age, section;

    scenario = "the clip of a blind vampire";

    for (i = 0; i < COUNT(vampires); i++)
    {
        const Object *object = (const Object *)find_prop(vampires[i])->file;
        const MonsterAttributes *vampire = (const MonsterAttributes *)object->data;
        int in_water = _stricmp(vampires[i], "aluka") == 0;

        CHECK(vampire->numSubAttributes >= 2);

        for (age = 0; age < vampire->numSubAttributes + in_water; age++)
        {
            int swims = age == vampire->numSubAttributes;
            const MonsterSubAttributes *sub = vampire->subAttributesList[swims ? 0 : age];
            int row = swims ? vampire->auxAnimList[ALUKA_ANIM_SWIMAGONY] : sub->animList[MONSTER_ANIM_BLIND];

            CHECK((row >= 0) && (row < vampire->numAnims));

            for (section = 0; section < sub->numSections; section++)
            {
                int clip = vampire->animList[row].index[section];

                CHECK((clip < object->numAnims) && (clip >= ((section == 0) ? 0 : -1)));       /* -1: that of the first section */
                CHECK((clip == -1) || (object->animList[clip]->timePerKey * object->animList[clip]->keyCount > 0));
            }
        }
    }
}

/* the served file with that end of its path, or NULL */
static const Made *served(const char *end)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (ends_with(made[i].path, end))
        {
            return &made[i];
        }
    }

    return NULL;
}

/* There are `all` sounds at `data`. The room's bank has each of the `first` ones, which a script starts. A script waits for one that is
 * not loaded (EVENT.c). */
static void check_sounds(const unsigned char *data, int all, int first, const char *room, const char *what)
{
    char path[64];
    Bank bank = { 0 };
    const Made *own;
    int i;

    snprintf(path, sizeof(path), "\\%s.snf", room);
    own = served(path);
    area_path(room, "snf", path, sizeof(path));
    bank.snf = (own != NULL) ? (unsigned char *)own->data : read_disc(NULL, path, &bank.snfSize);
    bank.snfSize = (own != NULL) ? own->size : bank.snfSize;
    CHECK((bank.snf != NULL) && (data != NULL) && (data[0] == 190) && (data[1] == 239) && (data[2] == all));

    for (i = 0, data += 4; i < first; i++, data += sizeof(ObjectEventSound) + 2)
    {
        if ((data[0] != 1) || (data[1] != 1) || !bank_has(&bank, *(const unsigned short *)(data + sizeof(ObjectEventSound))))
        {
            fault("a sound is not in the bank:", what);
        }
    }

    if (own == NULL)
    {
        free(bank.snf);
    }
}

/* The Cathedral's pipes: the bank of each room with a web has what its markers and the burning web play. The web had a sound that the
 * disc uses for a vampire's cry */
static void test_pipe_sounds(World *w)
{
    enum { PIPES = 7491, CHORDS = 7765, SCENES = 7560, RUMBLES = 8182, APRILS = 164 };
    static const char *const rooms[] = { "cathy8", "cathy38", "cathy40", "cathy67", "cathy68", "cathy69", "cathy19", "cathy56" };
    const Made *file = served("\\web.drm");
    const Object *web = (file != NULL) ? (const Object *)file->data : NULL;
    const unsigned char *fx;
    int i, k, found = 0;

    scenario = "the sounds of the Cathedral's pipes";
    CHECK(web != NULL);

    for (i = 0; i < COUNT(rooms); i++)
    {
        const Level *level = find_room(w, rooms[i], (int)strlen(rooms[i]))->level;

        for (k = 0; k < level->NumberOfSFXMarkers; k++)
        {
            const SFXMkr *marker = &level->SFXMarkerList[k];

            if (((marker->uniqueID >= PIPES) && (marker->uniqueID < PIPES + 9)) || ((marker->uniqueID >= CHORDS) && (marker->uniqueID < CHORDS + 9)) ||
                ((marker->uniqueID >= SCENES) && (marker->uniqueID < SCENES + 36)) || ((marker->uniqueID >= RUMBLES) && (marker->uniqueID < RUMBLES + 9)))
            {
                check_sounds(marker->soundData, marker->soundData[2], marker->soundData[2], rooms[i], "a pipe");
                found++;
            }
        }

        for (fx = (const unsigned char *)web->animList[0]->fxList; (signed char)fx[1] != -1; fx += (fx[0] & 0xF0) >> 2)
        {
            /* the header of a marker with this one sound */
            unsigned char data[4 + sizeof(ObjectEventSound) + 2] = { 190, 239, 1, 0, 1, 1 };

            if (fx[1] == 0)
            {
                CHECK(*(const short *)(fx + 4) != APRILS);
                memcpy(data + 4 + sizeof(ObjectEventSound), fx + 4, 2);
                check_sounds(data, 1, 1, rooms[i], "a burning web");
            }
        }
    }

    CHECK(found == 9 + 7 + 9 + 7);
}

static void test_door_sounds(World *w)
{
    /* `sounds`: so many of the first ones are started. The dial starts one, and the device has the other */
    static const struct { const char *object, *room; int sounds; } door[] =
    {
        { "mrdoorc", "mrlock2", 2 }, { "ldoora", "lair2", 2 }, { "ldoore", "lair2", 1 }, { "lairdr", "lair4", 1 }, { "dndoor", "lair7", 2 },
        { "dndoor", "lair17", 2 }, { "dndoor", "lair21", 2 }, { "lrdial", "lair7", 1 }, { "lrdial", "lair17", 1 }, { "lrdial", "lair21", 1 }, { "trifrca", "lair9", 2 }
    };
    static const char *const marked[] = { "lair9", "mrlock12" };
    char path[40];
    int i, k;

    scenario = "the sounds of the doors";

    for (i = 0; i < COUNT(door); i++)
    {
        const Made *m;

        snprintf(path, sizeof(path), "\\%s.drm", door[i].object);
        m = served(path);
        CHECK((m != NULL) && (((const Object *)m->data)->oflags2 & 4));       /* test_files loaded it */
        check_sounds(((const Object *)m->data)->soundData, 2, door[i].sounds, door[i].room, door[i].object);
    }

    for (i = 0; i < COUNT(marked); i++)
    {
        const Level *level = find_room(w, marked[i], (int)strlen(marked[i]))->level;

        CHECK(level->NumberOfSFXMarkers == ((i == 0) ? 3 : 1));

        for (k = 0; k < level->NumberOfSFXMarkers; k++)
        {
            check_sounds(level->SFXMarkerList[k].soundData, 2, 2, marked[i], marked[i]);
        }
    }
}

/* --- doors and walls --- */

static double cross_normal(const double at[3][3], double n[3])
{
    double length;
    int k;

    for (k = 0; k < 3; k++)
    {
        const int a = (k + 1) % 3, b = (k + 2) % 3;

        n[k] = (at[1][a] - at[0][a]) * (at[2][b] - at[0][b]) - (at[1][b] - at[0][b]) * (at[2][a] - at[0][a]);
    }

    length = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);

    for (k = 0; (k < 3) && (length > 0); k++)
    {
        n[k] /= length;
    }

    return length;
}

/* 1 if a wall that looks to `n` is less than 12 from the point, which is over it. `least`: the cosine of the largest angle between the two */
static int in_wall(const Terrain *t, const double p[3], const double n[3], double least)
{
    const BSPTree *tree = &t->BSPTreeArray[0];
    const BSPLeaf *leaf;
    int i, c, k;

    for (leaf = tree->startLeaves; leaf < tree->endLeaves; leaf++)
    {
        for (i = 0; i < leaf->numFaces; i++)
        {
            const TFace *face = &leaf->faceList[i];
            const unsigned short v[3] = { face->face.v0, face->face.v1, face->face.v2 };
            double at[3][3], wall[3], far = 0, same = 0;
            int inside = !(face->attr & 0xC0);

            for (c = 0; c < 9; c++)
            {
                const TVertex *corner = &t->vertexList[v[c / 3]];

                at[c / 3][c % 3] = (c % 3 == 0) ? corner->vertex.x : (c % 3 == 1) ? corner->vertex.y : corner->vertex.z;
            }

            cross_normal(at, wall);

            for (k = 0; k < 3; k++)
            {
                far += (p[k] - at[0][k]) * wall[k];
                same += n[k] * wall[k];
            }

            for (c = 0; (c < 3) && inside; c++)     /* on the inner side of each edge */
            {
                const double side[3][3] =
                {
                    { at[c][0], at[c][1], at[c][2] }, { at[(c + 1) % 3][0], at[(c + 1) % 3][1], at[(c + 1) % 3][2] }, { p[0], p[1], p[2] }
                };
                double m[3];

                cross_normal(side, m);
                inside = m[0] * wall[0] + m[1] * wall[1] + m[2] * wall[2] > 0;
            }

            if (inside && (fabs(far) < 12) && (same > least))
            {
                return 1;
            }
        }
    }

    return 0;
}

/* In the scene of a blast Raziel stands on the floor of the pipe, or up to 20 over it */
static void test_pipe_places(World *w)
{
    static const char *const rooms[CATHEDRAL_WEBS] = { "cathy8", "cathy8", "cathy38", "cathy40", "cathy67", "cathy68", "cathy69", "cathy19", "cathy19" };
    static const double up[3] = { 0, 0, 1 };
    int i;

    scenario = "Raziel's places in the Cathedral's pipes";

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        const Level *level = find_room(w, rooms[i], (int)strlen(rooms[i]))->level;
        const Intro *place = level->introList;
        double at[3];

        for (; place->UniqueID != BLAST_ID(i, SCENE_PLACE); place++)
        {
            CHECK(place + 1 < level->introList + level->numIntros);
        }

        at[0] = place->position.x;
        at[1] = place->position.y;
        at[2] = place->position.z - 10;         /* in_wall takes 12 to each side. The pipes slope */

        if (!in_wall(level->terrain, at, up, 0.8))
        {
            fault("Raziel does not stand on the floor of a pipe in", rooms[i]);
        }
    }
}

/* The door's upright faces, where it is shut and at each key of its path, are in no plane of a wall. A door that turns
 * is only looked at where it is shut. `back`: a face that goes over the opening is so far behind the wall, because the game sorts
 * whole faces. */
static void check_door(const Room *room, const Intro *intro, double back)
{
    char name[17] = "", path[64];
    unsigned char *file = NULL;
    const Model *model;
    const Spline *way = intro->multiSpline->positional;
    const double turn = intro->rotation.z * 3.14159265358979 / 2048, c = cos(turn), s = sin(turn);
    const Made *m;
    long size;
    int keys = (intro->multiSpline->rotational != NULL) ? 1 : way->numkeys, k, i, v;

    memcpy(name, intro->name, 16);
    snprintf(path, sizeof(path), "\\kain2\\object\\%s\\%s.drm", name, name);

    if ((m = served(path)) == NULL)
    {
        file = read_lost(NULL, path, &size);        /* no builder changes it */
        CHECK(file != NULL);
        file = (unsigned char *)realloc(file, (size_t)(size + 3) & ~3);
    }

    model = ((const Object *)((m != NULL) ? m->data : load(file, size)))->modelList[0];

    for (k = 0; k < keys; k++)
    {
        const vecS *at = &way->key[k].point;

        if ((at->z > way->key[0].point.z) && (hypot(at->x, at->y) - hypot(way->key[0].point.x, way->key[0].point.y) < back))
        {
            fault("a door goes up too near to the wall in", room->name);
        }

        for (i = 0; i < model->numFaces; i++)
        {
            const unsigned short corner[3] = { model->faceList[i].face.v0, model->faceList[i].face.v1, model->faceList[i].face.v2 };
            double p[3][3], middle[3], n[3];

            for (v = 0; v < 3; v++)
            {
                const SVector *q = (const SVector *)&model->vertexList[corner[v]].vertex;

                p[v][0] = q->x * c - q->y * s + at->x;
                p[v][1] = q->x * s + q->y * c + at->y;
                p[v][2] = q->z + at->z;
            }

            for (v = 0; v < 3; v++)
            {
                middle[v] = (p[0][v] + p[1][v] + p[2][v]) / 3;
            }

            if ((cross_normal(p, n) > 0) && (fabs(n[2]) < 0.5) && in_wall(room->level->terrain, middle, n, 0.97))
            {
                fault("a door is in one plane with a wall in", room->name);
                k = keys;
                break;
            }
        }
    }

    free(file);
}

static void test_doors(World *w)
{
    static const struct { const char *room, *door; int doors; double back; } row[] =
    {
        { "lair2", "ldoora", 2, 0 }, { "lair2", "ldoorb", 2, 0 }, { "lair2", "ldoore", 3, 390 }, { "lair4", "lairdr", 2, 0 },
        { "lair7", "dndoor", 1, 0 }, { "lair17", "dndoor", 1, 0 }, { "lair21", "dndoor", 1, 0 }
    };
    int i, k;

    scenario = "the Smokestack's doors";

    for (i = 0; i < COUNT(row); i++)
    {
        const Room *room = find_room(w, row[i].room, (int)strlen(row[i].room));
        int doors = 0;

        for (k = 0; k < room->level->numIntros; k++)
        {
            if (strncmp(room->level->introList[k].name, row[i].door, 16) == 0)
            {
                check_door(room, &room->level->introList[k], row[i].back);
                doors++;
            }
        }

        CHECK(doors == row[i].doors);
    }
}

/* A doorway shows the next room with the shorter fog of the two. So a corridor beside a grey hall has a fog that ends no nearer. */
static void test_haze(World *w)
{
    static const char *const hall[] = { "lair1", "lair2", "lair4", "lair11", "mrlock11", "mrlock12" };
    int i, k;

    scenario = "the haze in the Smokestack's halls";

    for (i = 0; i < COUNT(hall); i++)
    {
        const Level *level = find_room(w, hall[i], (int)strlen(hall[i]))->level;
        StreamUnitPortal *portal;

        CHECK((level->backColorR == 40) && (level->backColorG == 40) && (level->backColorB == 35));

        for (k = portals((Level *)level, &portal) - 1; k >= 0; k--)
        {
            const char *name = portal[k].tolevelname;

            if (find_room(w, name, (int)strcspn(name, ","))->level->holdFogFar < level->holdFogFar)
            {
                fault("the fog hides the hall beside", name);
            }
        }
    }
}

/* the block of a room before any builder */
static const unsigned short *old_block(Room *room)
{
    char path[64];
    long size = 0;

    if (room->old == NULL)
    {
        area_path(room->name, "crm", path, sizeof(path));
        room->old = whole_file("/uncut", path, &size);
        room->old = (room->old != NULL) ? room->old : read_both(NULL, path, &size);
    }

    return (room->old != NULL) ? (const unsigned short *)(room->old + CRM_HEADER) : NULL;
}

/* The pictures of an object, as the block `own` has them, that the block `before` had too and `now` has no more */
static int lost_pictures(const Object *object, const unsigned short *own, const unsigned short *before, const unsigned short *now)
{
    int i, lost = 0;

    for (i = 0; (own != NULL) && (before != NULL) && (i < object->numModels); i++)
    {
        const TextureMT3 *t = object->modelList[i]->startTextures;

        for (; t < object->modelList[i]->endTextures; t++)
        {
            const TextureFT3 entry = { .u0 = t->u0, .v0 = t->v0, .clut = t->clut, .u1 = t->u1, .v1 = t->v1, .tpage = t->tpage, .u2 = t->u2, .v2 = t->v2 };

            lost += in_block(&entry) && !shows_other(&entry, own, before) && shows_other(&entry, own, now);
        }
    }

    return lost;
}

static void check_object(World *w, Room *home, const char *name)
{
    Prop *prop = find_prop(name);
    char what[80];
    int i, lost, doors;
    StreamUnitPortal *portal;

    doors = ((prop->object != NULL) && (prop->checked != home)) ? portals(home->level, &portal) : -1;

    for (i = -1; (doors >= 0) && (i < doors); i++)
    {
        Room *room = (i < 0) ? home : next_room(w, home, i);

        /* undrct26's block has no place for the bubbles of undrct3 */
        if ((room != NULL) && ((lost = lost_pictures(prop->object, old_block(home), old_block(room), room->block)) > 0) &&
            ((strcmp(prop->name, "dumbub") != 0) || (strcmp(room->name, "undrct26") != 0)))
        {
            snprintf(what, sizeof(what), "%d pictures of %s from %s are gone in the block of", lost, prop->name, home->name);
            fault(what, room->name);
        }
    }

    prop->checked = home;
}

/* Turel comes into his arena from mrlock13. The Lost Levels' arena lacks two of his pictures, and that room has them all */
static void check_turel(World *w)
{
    const unsigned short *own = old_block(find_room(w, "mrlock13", 8));
    const Object *turel = find_prop("morboss")->object;

    CHECK((own != NULL) && (turel != NULL));

    if (lost_pictures(turel, own, own, find_room(w, "mrlock6", 7)->block) > 0)
    {
        fault("Turel's pictures are not complete in the block of", "mrlock6");
    }
}

/* The faces of the group have one look in all of their corners, clear or solid. A near face is drawn in
 * parts, which take theirs from other corners. Returns how many are solid. */
static int solid_faces(const Room *room, int id)
{
    const Terrain *t = room->level->terrain;
    const BSPLeaf *leaf;
    int solid = 0, i, k;

    for (k = 0; (k < t->numBSPTrees - 1) && (t->BSPTreeArray[k].ID != id); k++)
    {
    }

    for (leaf = t->BSPTreeArray[k].startLeaves; leaf < t->BSPTreeArray[k].endLeaves; leaf++)
    {
        for (i = 0; i < leaf->numFaces; i++)
        {
            const Face *face = &leaf->faceList[i].face;
            const int clear = (texture_of(t, &leaf->faceList[i])->tpage & 0x20) ? 2 : 0;

            if (((t->vertexList[face->v0].code & 2) != clear) || ((t->vertexList[face->v1].code & 2) != clear) || ((t->vertexList[face->v2].code & 2) != clear))
            {
                fault("a face of the water is clear and solid in", room->name);
            }

            solid += (clear == 0);
        }
    }

    return solid;
}

/* The water of mrlock4 and mrlock6 moves with one list, because mrlock5 shows both. At its start each part shows what is
 * at its copy, in the block of the room and of each room that shows it. */
static void test_water(World *w)
{
    static const char *const name[] = { "mrlock4", "mrlock6" };
    const DrMoveAniTex *list[2];
    int i, k, p, y;

    scenario = "the Smokestack's water";

    CHECK((solid_faces(find_room(w, name[0], 7), 3) == 0) && (solid_faces(find_room(w, name[1], 7), 9) == 0));

    for (i = 0; i < 2; i++)
    {
        const Room *room = find_room(w, name[i], 7);
        StreamUnitPortal *portal;

        list[i] = room->level->terrain->aniList;
        CHECK((list[i] != NULL) && (list[i]->numAniTextues == list[0]->numAniTextues));

        for (k = -1; k < portals(room->level, &portal); k++)
        {
            const Room *host = (k < 0) ? room : next_room(w, room, k);

            for (p = 0; (host != NULL) && (p < list[i]->numAniTextues); p++)
            {
                const DrMoveAniTexDestInfo *part = (&list[i]->aniTexInfo)[p], *other = (&list[0]->aniTexInfo)[p];

                CHECK(memcmp(part, other, offsetof(DrMoveAniTexDestInfo, frame) + (size_t)part->numFrames * sizeof(part->frame)) == 0);

                for (y = 0; y < part->pixH; y++)
                {
                    if (memcmp(&host->block[(part->pixDstY + y) * WORDS + part->pixDstX - WORDS],
                            &host->block[(part->frame.pixSrcY + y) * WORDS + part->frame.pixSrcX - WORDS], (size_t)part->pixW * 2) != 0)
                    {
                        fault("the water has no copy in the block of", host->name);
                        break;
                    }
                }
            }
        }
    }
}

static void test_objects(World *w)
{
    char name[17] = "";
    int i, k;

    for (i = 0; i < w->rooms; i++)
    {
        Room *room = &w->room[i];
        const char *list = (room->level != NULL) ? room->level->objectNameList : NULL;

        for (; (list != NULL) && ((unsigned char)*list != 255); list += 16)
        {
            memcpy(name, list, 16);
            check_object(w, room, name);
        }

        for (k = 0; (room->level != NULL) && (k < room->level->numIntros); k++)
        {
            memcpy(name, room->level->introList[k].name, 16);
            check_object(w, room, name);
        }
    }

    check_turel(w);

    for (i = 0; i < prop_count; i++)
    {
        free(props[i].file);
    }
}

/* --- the UniqueIDs --- */

static const PhysObProperties *physical(const Object *object)
{
    const PhysObProperties *p = (const PhysObProperties *)object->data;

    return ((p != NULL) && (p->ID == 0xB00B)) ? p : NULL;
}

/* A save can have a record of the object that changes one with the same ID: it
 * died, or it was somewhere (SAVE_SaveableInstance, InitPhysicalObject). The bytes
 * of a switch go to another physical object only. */
static int changes(const Object *object, const Object *other)
{
    const PhysObProperties *p = physical(object);

    if ((p == NULL) || (object->oflags2 & 0x80000))
    {
        return (object->oflags2 & 0x80000) != 0;
    }

    return (object->oflags2 & 0x40000) && (p->family != 6) && !((p->family == 3) && (((const PhysObInteractProperties *)p)->newType & 0x80)) &&
        (!(p->Type & 0x40) || (physical(other) != NULL));
}

/* No object of a room goes missing in a late save, also not Raziel's start
 * (GAMELOOP_LevelLoadAndInit). The same object can be in two
 * rooms, as one of them took the place of the other. */
static void test_ids(World *w)
{
    char what[80];
    int a, b, i, k;

    for (a = 0; a < w->rooms; a++)
    {
        for (b = 0; (w->room[a].level != NULL) && (b < a); b++)
        {
            const Level *one = w->room[a].level, *two = w->room[b].level;

            for (i = 0; (two != NULL) && (i < one->numIntros * two->numIntros); i++)
            {
                const Intro *x = &one->introList[i / two->numIntros], *y = &two->introList[i % two->numIntros];
                const Object *object[2] = { NULL, NULL };

                if ((x->UniqueID != y->UniqueID) || (x->UniqueID == 0) || ((x->intronum == y->intronum) && (_stricmp(x->name, y->name) == 0)))
                {
                    continue;
                }

                for (k = 0; k < 2; k++)
                {
                    object[k] = (const Object *)find_prop(k ? y->name : x->name)->file;
                }

                if ((object[0] != NULL) && (object[1] != NULL) && (changes(object[0], object[1]) || changes(object[1], object[0])))
                {
                    snprintf(what, sizeof(what), "%s of %s has the UniqueID %d of %s in", x->name, w->room[a].name, (int)x->UniqueID, y->name);
                    fault(what, w->room[b].name);
                }
            }
        }
    }
}

/* nightb5's gates open when the two monsters of the room beside it are dead. Its script names their room, and
 * they are there. */
static void test_guards(World *w)
{
    static const struct { const char *room; long id; } guard[] = { { "nightb7", 5681 }, { "nightb7", 5682 }, { "adda1", 5683 }, { "adda1", 5684 } };
    const Level *gate = find_room(w, "nightb5", 7)->level;
    const EventPointers *events = (gate != NULL) ? gate->PuzzleInstances : NULL;
    int i, e, k;

    for (i = 0; i < COUNT(guard); i++)
    {
        const Level *level = find_room(w, guard[i].room, (int)strlen(guard[i].room))->level;
        int named = 0, there = 0;

        for (e = 0; (level != NULL) && (events != NULL) && (e < events->numPuzzles); e++)
        {
            for (k = 0; k < events->eventInstances[e]->numInstances; k++)
            {
                const EventInstanceObject *object = (const EventInstanceObject *)events->eventInstances[e]->instanceList[k];

                named += (object->id == EVENT_ID_INSTANCE) && (object->introUniqueID == guard[i].id) && (object->unitID == level->streamUnitID);
            }
        }

        for (k = 0; (level != NULL) && (k < level->numIntros); k++)
        {
            there += (level->introList[k].UniqueID == guard[i].id);
        }

        if ((named != 1) || (there != 1))
        {
            fault("nightb5's gate waits for a monster that is not in", guard[i].room);
        }
    }
}

/* Each forge of the list (uncut_content.c) has the marker and the event that its hint reads. The button asks for
 * what the hint says: the same place, full health, the Soul Reaver and the material realm. */
static void test_forges(const World *w)
{
    static const short near[] = { OBJ(ANY), ATTR(ATTR_POSITION), ATTR(ATTR_CYLINDER), 320, 640, PLAYER, ATTR(ATTR_POSITION), AND };
    static const short healthy[] = { PLAYER, ATTR(ATTR_FULL_HEALTH), NUM(1), AND }, reaver[] = { PLAYER, ATTR(ATTR_ABILITY), NUM(3), AND };
    static const short material[] = { PLAYER, ATTR(ATTR_MATERIAL), NUM(1), AND }, button[] = { GAME, ATTR(ATTR_KEYPAD), NUM(32), AND };
    static const short unused[] = { VARIABLE(ANY, 0), NUM(0), AND }, soul[] = { VARIABLE(ANY, 2), NUM(1), AND };
    static const struct { const short *words; int count; } asked[] =
    {
        { near, COUNT(near) }, { healthy, COUNT(healthy) }, { reaver, COUNT(reaver) }, { material, COUNT(material) }, { button, COUNT(button) },
        { unused, COUNT(unused) }, { soul, COUNT(soul) }        /* the last one: only the Spirit Forge */
    };
    int i, k, forges = 0;

    for (i = 0; i < w->rooms; i++)
    {
        const Level *level = w->room[i].level;
        const int element = (level != NULL) ? port_uncut_forge_reaver(level->streamUnitID) : 0;
        const Event *start = (element != 0) ? port_find_event(level, 1) : NULL;
        int marker = 0, flame = 0;
        long place = 0;

        if (element == 0)
        {
            continue;
        }

        forges++;

        for (k = 0; k < level->numIntros; k++)
        {
            if ((level->introList[k].intronum == 1) && (strcmp(level->introList[k].name, "marker") == 0))
            {
                marker++;
                place = level->introList[k].UniqueID;
            }

            flame += strcmp(level->introList[k].name, "flamej") == 0;
        }

        if ((start == NULL) || (marker != 1) || (flame != (element == REAVER_FIRE)))
        {
            fault("no event, marker or flame for the hint in", w->room[i].name);
            continue;
        }

        for (k = 0; (element != REAVER_FIRE) && (k < COUNT(asked) - (element != REAVER_SPIRIT)); k++)
        {
            const ScriptPCode *condition = start->conditionalList[0];

            const int at = find_statement(condition->data, condition->sizeOfPcodeStream, 0, asked[k].words, asked[k].count);

            if ((at < 0) || ((k == 0) && (((const EventInstanceObject *)start->instanceList[condition->data[at + 1]])->introUniqueID != place)))
            {
                fault("the button does not ask for all in", w->room[i].name);
            }
        }
    }

    CHECK(forges == 6);
}

/* --- the emblems of the two added warp gates, through the game's reader (warpgate_hooks.c) --- */

enum { GATES = 16, ADDED = 14, EMBLEMS = 12 };

extern WarpRoom port_warp_rooms[GATES];
void port_warpgate_push_covers(void);

GameTracker gameTrackerX;
Camera theCamera;
ObjectAccess objectAccess[28];

static RECT16 emblem[EMBLEMS];
static int emblems;

void __wrap_lost_levels_folder(char *out, size_t size)
{
    snprintf(out, size, "%s/lost", root);
}

int port_has_flag(const char *name)
{
    return strcmp(name, "-uncut") == 0;
}

int port_mod_has_file(const char *path)
{
    (void)path;

    return 1;
}

int port_StoreImage(RECT16 *rect, u_long *p)
{
    memset(p, 0, (size_t)rect->w * rect->h * 2);

    return 0;
}

int port_LoadImage(RECT16 *rect, u_long *p)
{
    const unsigned short *word = (const unsigned short *)p;
    int i, blank = 1;

    for (i = 0; i < rect->w * rect->h; i++)
    {
        blank &= (word[i] == word[0]);
    }

    CHECK((emblems < EMBLEMS) && !blank);
    emblem[emblems++] = *rect;

    return 0;
}

static int meets(const RECT16 *r, int x, int y, int w, int h)
{
    return (r->x - 512 < x + w) && (x < r->x - 512 + r->w) && (r->y < y + h) && (y < r->y + r->h);
}

/* a room that is drawn from the block of gate `gate` needs none of the places of
 * another gate's emblem */
static void check_emblem_places(const Room *room, const char *gate)
{
    const Terrain *t = room->level->terrain;
    int i, k, bad = 0;

    for (i = 0; i < t->numFaces; i++)
    {
        const TextureFT3 *texture = texture_of(t, &t->faceList[i]);

        for (k = 0; (texture != NULL) && (k < emblems); k++)
        {
            Picture p = picture_of(texture);
            int x = p.x + (p.u0 >> (2 - p.depth)), w = p.x + (p.u1 >> (2 - p.depth)) - x + 1;

            bad |= (strcmp(room->name, port_warp_rooms[ADDED + k / (EMBLEMS / 2)].name) != 0) &&
                (meets(&emblem[k], x, p.v0, w, p.v1 - p.v0 + 1) || ((p.depth < 2) && meets(&emblem[k], p.clutX, p.clutY, 16 << (4 * p.depth), 1)));
        }
    }

    if (bad)
    {
        scenario = room->name;
        fault("draws from the places of an emblem, beside the gate", gate);
    }
}

static void test_gates(World *w)
{
    char number[20];
    int i, k, n;

    scenario = "the gates";
    strcpy(gameTrackerX.baseAreaName, port_warp_rooms[0].name);

    for (i = ADDED; i < GATES; i++)
    {
        strcpy(StreamTracker.StreamList[i].baseAreaName, port_warp_rooms[i].name);
        StreamTracker.StreamList[i].used = 2;
    }

    port_warpgate_push_covers();

    if (emblems != EMBLEMS)
    {
        snprintf(number, sizeof(number), "%d of %d", emblems, EMBLEMS);
        fault("the places of the emblems:", number);
    }

    for (i = 0; i < GATES; i++)
    {
        const char *name = port_warp_rooms[i].name;
        const Room *room = find_room(w, name, (int)strlen(name));
        StreamUnitPortal *portal;

        CHECK(room->level != NULL);
        check_emblem_places(room, name);
        n = portals(room->level, &portal);

        for (k = 0; k < n; k++)
        {
            const Room *next = next_room(w, room, k);

            if (next != NULL)
            {
                check_emblem_places(next, name);
            }
        }
    }
}

/* --- the port's achievements --- */

/* Does a script give the event's variable at least this value? A sum counts. */
static int writes(const Event *event, const ScriptPCode *code, const Goal *goal)
{
    int i;

    for (i = 0; (code != NULL) && (i + 7 < code->sizeOfPcodeStream); i++)
    {
        const short *w = &code->data[i];
        const EventEventObject *object;

        if ((w[0] != 1) || (w[1] < 0) || (w[1] >= event->numInstances) || (w[2] != 2) || (w[3] != ATTR_VARIABLE) || (w[4] != goal->variable))
        {
            continue;
        }

        object = (const EventEventObject *)event->instanceList[w[1]];

        if ((object->id == EVENT_ID_EVENT) && (object->eventNumber == goal->event) && (object->unitID == goal->unit) &&
            ((w[5] == 1) || (w[5] == 17) || ((w[5] == 12) && (w[7] == 3) && (w[6] >= goal->least))))
        {
            return 1;
        }
    }

    return 0;
}

/* "PLAYER ENABLEABILITY n =" */
static int gives(const ScriptPCode *code, int ability)
{
    int i;

    for (i = 0; (code != NULL) && (i + 5 < code->sizeOfPcodeStream); i++)
    {
        const short *w = &code->data[i];

        if ((w[0] == 29) && (w[1] == 2) && (w[2] == ATTR_ENABLEABILITY) && (w[3] == 12) && (w[4] == ability) && (w[5] == 3))
        {
            return 1;
        }
    }

    return 0;
}

/* how many scripts do what the goal, or without one the ability, asks for */
static int scripts(const World *w, const Goal *goal, int ability)
{
    int i, k, n, found = 0;

    for (i = 0; i < w->rooms; i++)
    {
        const EventPointers *events = (w->room[i].level != NULL) ? w->room[i].level->PuzzleInstances : NULL;

        for (k = 0; (events != NULL) && (k < events->numPuzzles); k++)
        {
            const Event *event = events->eventInstances[k];

            for (n = 0; n < event->numActions; n++)
            {
                found += (goal != NULL) ? writes(event, event->actionList[n], goal) : gives(event->actionList[n], ability);
            }

            if ((goal != NULL) && (event->eventNumber == goal->event) && (w->room[i].level->streamUnitID == goal->unit) &&
                (event->eventVariables[goal->variable] >= goal->least))
            {
                fault("a new game already has the goal in", w->room[i].name);
            }
        }
    }

    return found;
}

/* The pieces of the disc are those of the list, no more and no less */
static void check_pieces(const World *w, const char *object, const int *piece, int count)
{
    int i, k, n;

    for (n = 0; n <= count; n++)
    {
        int here = 0;

        for (i = 0; i < w->rooms; i++)
        {
            const Level *level = w->room[i].level;

            for (k = 0; (level != NULL) && (k < level->numIntros); k++)
            {
                const Intro *intro = &level->introList[k];

                if (_stricmp(intro->name, object) == 0)
                {
                    int listed = (intro->UniqueID == 6453) ? 4194 : (int)intro->UniqueID;       /* cathy65 has huba18's (uncut_cathedral_reed.c) */

                    here += (n == count) || (listed == piece[n]);
                }
            }
        }

        if ((n < count) ? (here == 0) : (here != count))
        {
            fault((n < count) ? "a piece is in no room:" : "another number of pieces:", object);
        }
    }
}

static void test_achievements(const World *w)
{
    int i, k;

    for (i = 0; i < COUNT(row); i++)
    {
        int found = 0, n = goals(&row[i]);

        if (row[i].mode == (w->uncut ? ONLY_RETAIL : ONLY_UNCUT))
        {
            continue;
        }

        for (k = 0; k < n; k++)
        {
            Goal goal = goal_of(&row[i], k);

            found += scripts(w, &goal, 0) > 0;
        }

        if (found < ((row[i].need == ONE_GOAL) ? 1 : n))
        {
            fault("no script gets there:", row[i].title);
        }

        for (k = 7; k <= 17; k++)               /* Possession and the Reavers. The glyphs are objects */
        {
            if ((row[i].abilities & (1UL << k)) && (scripts(w, NULL, k) == 0))
            {
                fault("no script gives it:", row[i].title);
            }
        }
    }

    check_pieces(w, "healthu", health, COUNT(health));
    check_pieces(w, "eaggotu", energy, COUNT(energy));
}

static unsigned char *read_nothing(void *ctx, const char *path, long *size)
{
    (void)ctx, (void)path, (void)size;

    return NULL;
}

static unsigned char *read_half(void *ctx, const char *path, long *size)
{
    unsigned char *data = read_disc(ctx, path, size);

    *size /= 2;

    return data;
}

/* blocks that say they are 65535 x 65535 */
static unsigned char *read_wide(void *ctx, const char *path, long *size)
{
    unsigned char *data = read_disc(ctx, path, size);

    if ((data != NULL) && (strstr(path, ".crm") != NULL))
    {
        memset(&data[28], 0xFF, 2);
        memset(&data[32], 0xFF, 2);
    }

    return data;
}

static int texels(const unsigned char *rgba, int picture, int *colours)
{
    int x, y, solid = 0, low = 255, high = 0;

    for (y = 0; y < PICTURE_SIZE; y++)
    {
        for (x = 0; x < PICTURE_SIZE; x++)
        {
            const unsigned char *at = &rgba[((picture / PICTURE_COLUMNS * PICTURE_PITCH + y) * PICTURE_TEXTURE + picture % PICTURE_COLUMNS * PICTURE_PITCH + x) * 4];

            solid += at[3] > 127;
            low = ((at[3] > 127) && (at[1] < low)) ? at[1] : low;
            high = ((at[3] > 127) && (at[1] > high)) ? at[1] : high;
        }
    }

    *colours = high - low;

    return solid;
}

static void test_pictures(void)
{
    static unsigned char rgba[PICTURE_TEXTURE * PICTURE_TEXTURE * 4], uncut[PICTURE_TEXTURE * PICTURE_TEXTURE * 4];
    char number[20];
    int i, colours;

    scenario = "the pictures of the achievements";
    CHECK(port_achievement_pictures(read_disc, NULL, rgba) == PICTURE_REAVER_SUNLIGHT);
    CHECK(port_achievement_pictures(read_disc, read_served, uncut) == PICTURE_COUNT);

    for (i = 0; i < PICTURE_COUNT; i++)
    {
        snprintf(number, sizeof(number), "%d", i);

        if ((texels(uncut, i, &colours) < PICTURE_SIZE * PICTURE_SIZE / 8) || (colours < 40))
        {
            fault("nothing to see in picture", number);
        }

        if ((texels(rgba, i, &colours) == 0) != (i >= PICTURE_REAVER_SUNLIGHT))
        {
            fault("without the April disc, picture", number);
        }
    }

    scenario = "the Spirit Glyph's icon is in place of the swirl";
    i = ((PICTURE_V(PICTURE_GLYPH_SPIRIT) + PICTURE_SIZE / 2) * PICTURE_TEXTURE + PICTURE_U(PICTURE_GLYPH_SPIRIT)) * 4;
    CHECK(memcmp(&rgba[i], &uncut[i], PICTURE_SIZE * 4) != 0);

    scenario = "the pictures without their files";
    CHECK(port_achievement_pictures(read_nothing, read_nothing, rgba) == 0);
    CHECK(port_achievement_pictures(read_half, read_nothing, rgba) == 0);
    CHECK(port_achievement_pictures(read_wide, read_nothing, rgba) == 0);

    for (i = 0; i < (int)sizeof(rgba); i++)
    {
        CHECK(rgba[i] == 0);
    }
}

extern void PsyX_CDFS_Init(const char *imageFileName, int track, int sectorSize);
void port_cd_set_image(const char *path);

/* spu.c's: it plays the voices */
void port_xa_set_image(const char *path)
{
    (void)path;
}

int main(void)
{
    static const char *const folder[DISCS] =
    {
        [PROTO_DISC_FEBRUARY] = "proto/february", [PROTO_DISC_FEBRUARY_16] = "proto/february-16", [PROTO_DISC_APRIL] = "proto/april",
        [PROTO_DISC_MAY] = "proto/may", [DISC] = "disc"
    };
    char path[600], image[600];
    unsigned char *file;
    long size;
    int i;

    scenario = "the player's discs";
    root = getenv("REWRAITHED_TEST_FILES");

    for (i = 0; i < DISCS; i++)
    {
        snprintf(path, sizeof(path), "%s/%s", (root != NULL) ? root : "", folder[i]);

        if ((root == NULL) || !proto_disc_image_in(path, image, sizeof(image)) || ((disc[i] = proto_bigfile_open(image)) == NULL))
        {
            skip(folder[i]);
        }
    }

    /* the voices, as pc_main.c opens them. `image` is the last one, the player's disc */
    PsyX_CDFS_Init(image, 0, 0);
    CdInit();
    port_cd_set_image(image);

    if ((file = whole_file("", "/index.txt", &size)) == NULL)
    {
        skip("lost");
    }

    free(file);

    test_glyphs();
    test_blind_clips();
    test_builders();
    test_pictures();            /* before the loader changes the files that the builders made */
    test_guard_room();
    test_files();
    scenario = "retail";
    test_blocks(&worlds[DISC_ONLY]);
    test_achievements(&worlds[DISC_ONLY]);
    scenario = "-uncut";
    worlds[UNCUT].uncut = 1;
    test_blocks(&worlds[UNCUT]);
    test_achievements(&worlds[UNCUT]);
    test_ids(&worlds[UNCUT]);
    test_guards(&worlds[UNCUT]);
    test_forges(&worlds[UNCUT]);
    test_door_sounds(&worlds[UNCUT]);
    test_pipe_sounds(&worlds[UNCUT]);
    test_pipe_places(&worlds[UNCUT]);
    test_doors(&worlds[UNCUT]);
    test_haze(&worlds[UNCUT]);
    test_objects(&worlds[UNCUT]);
    test_water(&worlds[UNCUT]);
    test_gates(&worlds[UNCUT]);

    for (i = 0; i < 2 * MAX_ROOMS; i++)
    {
        Room *room = &worlds[i / MAX_ROOMS].room[i % MAX_ROOMS];

        free(room->file[0]);
        free(room->file[1]);
        free(room->old);
    }

    for (i = 0; i < count; i++)
    {
        free(made[i].data);
    }

    for (i = 0; i < DISCS; i++)
    {
        proto_bigfile_close(disc[i]);
    }

    return faults != 0;
}
