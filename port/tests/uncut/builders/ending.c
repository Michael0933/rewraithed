/* uncut_ending*.c: the rooms and the scripts of the original ending. The rooms are the test's own: a wall where each camera looks, the
 * vampires that the pictures name, and the doorways of the gate. The game's loader reads the built rooms, and its event code (EVENT.c)
 * runs their scripts. The builder of the pictures is included, for its table. */
#include "../../../src/uncut/uncut_ending_views.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "uncut_cathedral.h"
#include "uncut_routes.h"
#include "Game/LOAD3D.h"

enum { BRIDGE, TOWER, LAKE, STEAM, RUMBLE, SOURCES, FILES = SOURCES };
static Drm level[FILES];
static Bank sounds[FILES];
#include "../common/room_sounds.h"
#define level       image_level     /* a function there, and the rooms here */
#include "../common/level_image.h"
#undef level

static const char *const source[SOURCES] = { "treat14", "cathy56", "cliff1", "cathy38", "pillars9" };
enum { ROOMS = ENDING_ROOMS + ENDING_VIEWS, SFX_OF_THE_ROOM = 5, LAKE_SOULS = 38, BANNER = 1347, BANNERS = 4 };

static unsigned char *files[ROOMS];         /* the built levels */
static long sizes[ROOMS];
static int added, pictures_added, sounds_added;
static UncutWay not_made = UNCUT_WAYS;      /* the way that is missing. Both of the Cathedral must be there */
static const char *missing;                 /* the end of a path that no disc has */
static const char *bad_room;                /* a room, */
static void (*damage)(Drm *d);              /* and what is wrong there */

const short organ_note[ORGAN_PIPES] = { 1, 2, 3, 4 };        /* uncut_pinnacle_pipes.c */

int uncut_way_made(UncutWay way)
{
    CHECK((way == WAY_PINNACLE) || (way == WAY_CATHEDRAL));

    return way != not_made;
}

/* --- the rooms --- */

#define WALL(x, y, z)       { UPRIGHT(x, y, (x) + 400, y, z, (z) + 400), 0, NULL }
#define DOOR(num, to)       { UPRIGHT(30000, 0, 30600, 0, 0, 600), num, to }
#define UPRIGHT(x0, y0, x1, y1, z0, z1) { { x0, y0, z0 }, { x1, y1, z0 }, { x1, y1, z1 }, { x0, y0, z1 } }

static const Piece4 gate[] = { WALL(0, 0, 0), DOOR(29, "cathy56,30") }, tower[] = { WALL(0, 0, 0), DOOR(30, "treat14,29"), DOOR(7, "cathy63,8") };
static const Piece4 lake[] = { { UPRIGHT(9071, 9887, 10343, 8722, 2603, 3000), 0, NULL }, DOOR(20, "clfsubb1,21") };
static const SmallObject start[] = { { "raziel", 0, 1, { 0 }, 0 }, { "wallcr", 1, 2, { 0 }, 0 } };
static const SmallObject banners[] =
{
    { "raziel", 0, 1, { 0 }, 0 }, { "flagkai", 1, BANNER, { 0 }, 0 }, { "flagkai", 2, BANNER + 1, { 0 }, 0 }, { "flagron", 1, BANNER + 2, { 0 }, 0 }, { "flagron", 2, BANNER + 3, { 0 }, 0 }
};
static const SmallRoom plan[LAKE + 1] =
{
    { "treat14", 0, gate, COUNT(gate), start, COUNT(start), 0, 1 }, { "cathy56", 0, tower, COUNT(tower), start, COUNT(start), 0, 1 },
    { "cliff1", 0, lake, COUNT(lake), banners, COUNT(banners), 0, 1 }
};

/* what each room of the disc has, and small_room does not */
static void finish_room(Drm *d)
{
    const long list = append(d, sizeof(LightList)), group = append(d, sizeof(LightGroup)), events = ptr(d, L_EVENTS);

    point_at(d, T(d) + T_MORPHCOLOR, append(d, g32(d, T(d) + T_NUMVERTICES) * 2));
    point_at(d, offsetof(Level, lightList), list);
    p32(d, list + offsetof(LightList, numLightGroups), 1);
    point_at(d, list + offsetof(LightList, lightGroupList), group);
    point_at(d, L_NAME, append(d, 16));

    if (events == 0)
    {
        point_at(d, L_EVENTS, append(d, 4));
    }
}

/* the rock beside the doorway behind him (darken_doorway), in the light */
static void give_rock(Drm *d)
{
    static const unsigned char rock[ENTRY_SIZE] = { 64, 191, 0, 0, 127, 191, 13, 0, 127, 128 };

    memcpy(d->body + ptr(d, T(d) + T_TEXSTART), rock, ENTRY_SIZE);
    memset(d->body + ptr(d, T(d) + T_VERTICES) + offsetof(TVertex, r0), 200, 3);
}

static void make_sources(void)
{
    static const long id[] = { 900 };
    static const int sfx[SOURCES] = { SFX_OF_THE_ROOM, 0, SFX_OF_THE_ROOM, ENDING_WHISTLE, ENDING_DEEP };
    int i;

    for (i = 0; i < SOURCES; i++)
    {
        drm_free(&level[i]);
        free(sounds[i].snf);
        free(sounds[i].smf);
        sounds[i] = (Bank){ 0 };
        small_room(&level[i], (i <= LAKE) ? &plan[i] : &plan[BRIDGE]);
        finish_room(&level[i]);

        if (sfx[i] != 0)
        {
            give_sounds(i, id, 1, sfx[i], 1);
        }
    }

    give_rock(&level[LAKE]);
}

/* a room of the pictures: a wall where its camera looks, a fire there, and all vampires that a picture takes from it */
static void make_view_room(Drm *d, const char *name)
{
    Piece4 wall[3] = { { { { 0 } } } };
    SmallObject object[8];
    SmallRoom room = { name, 0, wall, 0, object, 0, 0, 0 };
    int i, n, k;

    for (i = 0; i < ENDING_VIEWS; i++)
    {
        const Picture *p = &pictures[i];

        if (strcmp(p->room, name) == 0)
        {
            const short *at = p->aim;
            const Piece4 seen = { { { at[0] - 200, at[1], at[2] - 50 }, { at[0] + 200, at[1], at[2] - 50 }, { at[0] + 200, at[1] + 50, at[2] + 50 }, { at[0] - 200, at[1] + 50, at[2] + 50 } }, 0, NULL };

            wall[room.pieces++] = seen;
            object[room.objects++] = (SmallObject){ "Flamec", 1, 300, { at[0], at[1], at[2] }, 0 };
        }

        for (n = 0; n < 2; n++)
        {
            if (strcmp((p->who[n].from != NULL) ? p->who[n].from : p->room, name) == 0)
            {
                for (k = 0; (k < room.objects) && ((object[k].num != p->who[n].num) || (object[k].id < 400)); k++)
                {
                }

                object[k] = (SmallObject){ (strcmp(clan[p->clan].object, "skinner") == 0) ? "Skinner" : clan[p->clan].object, p->who[n].num, 400 + p->who[n].num, { 1, 2, 3 }, 0 };
                room.objects += (k == room.objects);
            }
        }
    }

    if (room.pieces == 0)
    {
        wall[room.pieces++] = (Piece4)WALL(0, 0, 0);
    }

    small_room(d, &room);
    finish_room(d);
}

static unsigned char *read_file(void *ctx, const char *path, long *size)
{
    const char *name = strrchr(path, '\\') + 1, *dot = strchr(name, '.');
    unsigned char *data = NULL;
    char unit[16];
    Drm d;
    int i;

    (void)ctx;
    snprintf(unit, sizeof(unit), "%.*s", (int)(dot - name), name);

    if ((missing != NULL) && (strcmp(name, missing) == 0))
    {
        return NULL;
    }

    if (strcmp(dot, ".crm") == 0)
    {
        *size = CRM_SIZE;

        return (unsigned char *)calloc(1, CRM_SIZE);
    }

    for (i = 0; (i < SOURCES) && (strcmp(unit, source[i]) != 0); i++)
    {
    }

    if (strcmp(dot, ".drm") != 0)
    {
        const Bank *bank = &sounds[i];
        const int head = (strcmp(dot, ".snf") == 0);

        CHECK(i < SOURCES);
        *size = head ? bank->snfSize : bank->smfSize;
        data = (unsigned char *)malloc((size_t)*size);
        memcpy(data, head ? bank->snf : bank->smf, (size_t)*size);

        return data;
    }

    if (i <= LAKE)
    {
        d = level[i];
        level[i] = (Drm){ 0 };          /* it is read one time */
    }
    else
    {
        make_view_room(&d, unit);
    }

    if ((damage != NULL) && (strcmp(unit, bad_room) == 0))
    {
        damage(&d);
    }

    CHECK(!d.bad);
    data = drm_save(&d, size);
    drm_free(&d);

    return data;
}

static void add_file(void *ctx, const char *path, const unsigned char *data, long size)
{
    const char *name = strrchr(path, '\\') + 1, *dot = strchr(name, '.');
    char unit[16];
    int i;

    (void)ctx;
    added++;

    for (i = 0; i < ROOMS; i++)
    {
        ending_room_name(i, unit, sizeof(unit));

        if (strncmp(name, unit, strlen(unit)) == 0 && (name + strlen(unit) == dot))
        {
            break;
        }
    }

    CHECK(i < ROOMS);

    if (strcmp(dot, ".drm") == 0)
    {
        CHECK(files[i] == NULL);
        files[i] = (unsigned char *)malloc((size_t)size);
        memcpy(files[i], data, (size_t)size);
        sizes[i] = size;
    }
    else
    {
        pictures_added += (strcmp(dot, ".crm") == 0);
        sounds_added += (strcmp(dot, ".crm") != 0);
    }
}

static int make(char *report, size_t size)
{
    int i;

    for (i = 0; i < ROOMS; i++)
    {
        free(files[i]);
        files[i] = NULL;
    }

    added = pictures_added = sounds_added = 0;
    make_sources();

    return uncut_ending(read_file, add_file, NULL, report, size);
}

/* --- the scripts, in the game's event code --- */

enum { UNIT_COUNT = ROOMS };
enum { CARRIERS, HOST_PROP = 3, SOUL_PROP, GLIDE_PROP = SOUL_PROP + LAKE_SOULS, BANNER_PROP, VAMPIRE_PROP = BANNER_PROP + BANNERS,
    VIEW_SOUL_PROP = VAMPIRE_PROP + 2 * ENDING_VIEWS, INSTANCES = VIEW_SOUL_PROP + 2 * (ENDING_VIEWS - PAIN_VIEWS) };

static int build(char *report, size_t size) { (void)report; (void)size; return 0; }
static void make_images(void) { }

#define find_intro  find_game_intro
#define find_event  find_game_event
#define TRACE_SIZE  65536
#include "Game/CAMERA.h"
#define CAMERA_Adjust_roll  no_roll     /* the harness says that nobody calls it */
#include "../common/event_game.h"
#undef CAMERA_Adjust_roll
#undef find_intro
#undef find_event

static int voice_length(int number) { (void)number; return 780; }      /* 26 s */

void CAMERA_Adjust_roll(long roll, int frames) { note("camera roll %ld %d", roll, frames); }

/* the built rooms in the game. He is in `unit` */
static void begin(const char *name, int unit)
{
    Prop prop[INSTANCES];
    char report[200];
    int i, n;

    scenario = name;
    CHECK(make(report, sizeof(report)));

    for (i = 0; i < 3; i++)
    {
        prop[CARRIERS + i] = (Prop){ BRIDGE, ENDING_BRIDGE_ID + 5 + i };
    }

    prop[HOST_PROP] = (Prop){ BRIDGE, ENDING_BRIDGE_ID + 4 };

    for (i = 0; i < LAKE_SOULS; i++)
    {
        prop[SOUL_PROP + i] = (Prop){ LAKE, ENDING_LAKE_ID + i };
    }

    prop[GLIDE_PROP] = (Prop){ LAKE, ENDING_LAKE_ID + LAKE_SOULS + 5 };

    for (i = 0; i < BANNERS; i++)
    {
        prop[BANNER_PROP + i] = (Prop){ LAKE, BANNER + i };
    }

    for (i = 0; i < ENDING_VIEWS; i++)
    {
        for (n = 0; n < 2; n++)
        {
            prop[VAMPIRE_PROP + 2 * i + n] = (Prop){ ENDING_ROOMS + i, VAMPIRE(i, n) };

            if (is_death(i))
            {
                prop[VIEW_SOUL_PROP + 2 * (i - PAIN_VIEWS) + n] = (Prop){ ENDING_ROOMS + i, SOUL(i, n) };
            }
        }
    }

    for (i = 0; i < ROOMS; i++)
    {
        load_unit(i, files[i], sizes[i]);
    }

    start_units(prop);
    raziel_plane = 1;
    raziel.currentStreamUnitID = levels[unit]->streamUnitID;
}

/* --- the trace, line by line --- */

static const char *next_line;
static int clock_now;                       /* the ticks since the first line */
static char line[120];

static void rewind_trace(void) { next_line = trace; clock_now = 0; }

static int read_line(void)
{
    int ticks;

    while (*next_line != '\0')
    {
        const size_t length = strcspn(next_line, "\n");

        CHECK(length < sizeof(line));
        memcpy(line, next_line, length);
        line[length] = '\0';
        next_line += length + 1;

        if (sscanf(line, "wait %d", &ticks) != 1)
        {
            return 1;
        }

        clock_now += ticks;
    }

    return 0;
}

static int starts_with(const char *words) { return strncmp(line, words, strlen(words)) == 0; }

/* the ticks of the lines that start so: how many */
static int ticks_of(const char *words, int *at, int most)
{
    int count = 0;

    for (rewind_trace(); read_line();)
    {
        if (starts_with(words))
        {
            CHECK(count < most);
            at[count++] = clock_now;
        }
    }

    return count;
}

static int count_between(const char *words, int from, int to)
{
    int count = 0;

    for (rewind_trace(); read_line();)
    {
        count += starts_with(words) && (clock_now >= from) && (clock_now < to);
    }

    return count;
}

static int tick_of(const char *words)
{
    int at;

    CHECK(ticks_of(words, &at, 1) == 1);

    return at;
}

/* Each camera moves as long as its picture shows. In the views it starts before the cut. `unit` has the other cameras */
static void check_cameras(int unit, const int *cut, int cuts, int end)
{
    int i = 0, k, n, camera[2];

    for (rewind_trace(); read_line();)
    {
        if (sscanf(line, "camera campath#%d campath#%d", &camera[0], &camera[1]) != 2)
        {
            continue;
        }

        const int view = (unit == BRIDGE) && (i >= 1) && (i <= ENDING_VIEWS), u = view ? ENDING_ROOMS + i - 1 : unit;
        const int lasts = ((i + 1 < cuts) ? cut[i + 1] : end) - cut[i] + (view ? RUN_IN : 0);

        for (n = k = 0; k < levels[u]->numIntros; k++)
        {
            Intro *in = &levels[u]->introList[k];

            if ((strcmp(in->name, "campath") == 0) && ((in->intronum == camera[0]) || (in->intronum == camera[1])))
            {
                CHECK(abs(SCRIPTCountFramesInSpline(&(Instance){ .intro = in }) - lasts) <= 1);
                n++;
            }
        }

        CHECK(n == 2);
        i++;
    }

    CHECK(i == cuts);
}

/* --- the scenes --- */

static void test_rooms(void)
{
    Level *bridge, *tower_room, *lake_room;
    char report[200];
    int i, faces;

    scenario = "the ending has three rooms and ten pictures, each with its block, and the sounds of two rooms";
    CHECK(make(report, sizeof(report)) && ending_made());
    CHECK(strcmp(report, "the pipes end the story at the Lake of the Dead") == 0);
    CHECK((added == 2 * ROOMS + 4) && (pictures_added == ROOMS) && (sounds_added == 4));

    begin("a copy has the name and the number of its own, and nothing that lives or happens in its room", BRIDGE);

    for (i = 0; i < ROOMS; i++)
    {
        char name[16];
        int k;

        ending_room_name(i, name, sizeof(name));
        CHECK((files[i] != NULL) && (strcmp(levels[i]->worldName, name) == 0) && (levels[i]->streamUnitID == hash_unit(name)));
        CHECK(((levels[i]->PuzzleInstances != NULL) ? levels[i]->PuzzleInstances->numPuzzles : 0) == ((i == BRIDGE) || (i == LAKE)));

        for (k = 0; k < levels[i]->numIntros; k++)
        {
            CHECK((i >= ENDING_ROOMS) || (strcmp(levels[i]->introList[k].name, "wallcr") != 0));
        }
    }

    scenario = "the gate leads to the tower and back, and the pictures are beside the bridge. The Lake has no way out";
    bridge = levels[BRIDGE];
    tower_room = levels[TOWER];
    lake_room = levels[LAKE];
    CHECK((*(long *)bridge->terrain->StreamUnits == 1 + ENDING_VIEWS) && (*(long *)tower_room->terrain->StreamUnits == 1) && (*(long *)lake_room->terrain->StreamUnits == 0));
    CHECK(strcmp(((StreamUnitPortal *)((long *)bridge->terrain->StreamUnits + 1))->tolevelname, "ending2,30") == 0);
    CHECK(strcmp(((StreamUnitPortal *)((long *)tower_room->terrain->StreamUnits + 1))->tolevelname, "ending1,29") == 0);

    scenario = "the doorway behind him is dark";
    faces = lake_room->terrain->numFaces;
    CHECK(faces == 2 * COUNT(lake) + 2);

    for (i = 0; i < 3; i++)
    {
        const TVertex *corner_of = &lake_room->terrain->vertexList[(&lake_room->terrain->faceList[faces - 1].face.v0)[i]];

        CHECK((corner_of->r0 < 60) && (corner_of->vertex.x > 9000) && (corner_of->vertex.y > 8700));
    }
}

static void test_bridge(void)
{
    enum { SHOTS = 1 + ENDING_VIEWS + 5 };
    int cut[SHOTS], end, i, n, at[4];

    begin("one picture follows the other, and no camera stands still in it", BRIDGE);
    run(1600);
    CHECK(ticks_of("camera campath", cut, SHOTS) == SHOTS);
    end = tick_of("ending raziel 284");
    CHECK((cut[0] == 0) && (end - cut[SHOTS - 1] > 90));
    check_cameras(BRIDGE, cut, SHOTS, end);

    scenario = "the vampires hold their heads before one sees them, also the last ones. In five pictures they go to pieces, and a soul leaves each";

    for (i = 0; i < ENDING_VIEWS; i++)
    {
        const int from = cut[1 + i], to = cut[2 + i];

        for (n = 0; n < 2; n++)
        {
            char words[40];

            snprintf(words, sizeof(words), "animation %s#%d", clan[pictures[i].clan].object, 41 + n);
            CHECK(count_between(words, from - PICTURE_LEAD, from) == 1);
            snprintf(words, sizeof(words), "ending %s#%d 271", clan[pictures[i].clan].object, 41 + n);
            CHECK(count_between(words, from - PICTURE_LEAD, to) == is_death(i));
            snprintf(words, sizeof(words), "effect walsoul#%d 8 shown", 51 + n);
            CHECK(count_between(words, from, to - 20) == is_death(i));
        }
    }

    scenario = "nobody is left in a picture that is over";

    for (i = VAMPIRE_PROP; i < INSTANCES; i++)
    {
        CHECK(hidden(i) || ((i >= VAMPIRE_PROP + 2 * PAIN_VIEWS) && (i < VIEW_SOUL_PROP)));       /* or in pieces */
    }

    scenario = "he is not there until the gate, and then he comes. The chord ends when he walks out";
    CHECK((ticks_of("ending raziel 276", at, 2) == 2) && (at[0] == 0) && (at[1] > cut[SHOTS - 1]));
    CHECK(tick_of("ending raziel 277") == cut[1 + ENDING_VIEWS]);
    CHECK(tick_of("sound 8138 0 stop") > cut[2 + ENDING_VIEWS]);

    scenario = "the Lake is loaded while he climbs, long before he goes there, and he never gets his control back";
    CHECK((tick_of("ending raziel 282") == cut[1 + ENDING_VIEWS]) && !heard("post raziel 4000e 0"));
}

static void test_lake(void)
{
    enum { SHOTS = 7, MOST_SOULS = 25, STEPS = 1200 };     /* a soul takes about 20 of the 512 sprites */
    int cut[SHOTS], i, tick, most = 0, ended = 0, effects_of[LAKE_SOULS] = { 0 }, was_hidden[LAKE_SOULS], first_soul = 0, moved = 0, at[2];
    static const short side[2][2] = { { 1570, 1637 }, { 2380, 893 } };      /* where the ledge of the disc's cliff1 ends, left and right of him */

    begin("the game has sprites for all souls that are there at one time, and no soul jumps while one sees it", LAKE);

    for (i = 0; i < LAKE_SOULS; i++)
    {
        was_hidden[i] = hidden(SOUL_PROP + i);
        CHECK(was_hidden[i]);
    }

    levels[LAKE]->fogFar = 8000;            /* as beside the bridge */

    for (tick = 0; (tick < STEPS) && !ended; tick++)
    {
        const size_t old = strlen(trace);
        int there = 0;

        run(1);
        ended = (gEndGameNow != 0) ? tick : 0;

        for (i = 0; i < LAKE_SOULS; i++)
        {
            char words[40];

            snprintf(words, sizeof(words), "spline walsoul#%d frame", 1 + i);
            CHECK((strstr(trace + old, words) == NULL) || was_hidden[i]);
            snprintf(words, sizeof(words), "effect walsoul#%d 8 hidden\n", 1 + i);
            effects_of[i] += (strstr(trace + old, words) != NULL);
            was_hidden[i] = hidden(SOUL_PROP + i);
            there += !was_hidden[i];
        }

        first_soul = ((first_soul == 0) && (there > 0)) ? tick : first_soul;
        moved = ((strstr(trace + old, "walk raziel") != NULL) || (strstr(trace + old, "position raziel") != NULL)) ? tick : moved;
        most = MAX(most, there);
    }

    CHECK((most > 10) && (most <= MOST_SOULS));

    CHECK((levels[LAKE]->fogFar == levels[LAKE]->holdFogFar) && (levels[LAKE]->fogFar > 20000));

    scenario = "each soul has one effect for the whole scene: a second one would add its sprites";

    for (i = 0; i < LAKE_SOULS; i++)
    {
        CHECK(effects_of[i] == 1);
    }

    CHECK(!heard("8 shown\n"));

    scenario = "he stands still from the first soul on";
    CHECK((moved > 0) && (moved < first_soul));

    scenario = "he walks to the middle of the ledge";
    CHECK(sscanf(strstr(trace, "walk raziel"), "walk raziel %d %d", &at[0], &at[1]) == 2);

    for (i = 0; i < 2; i++)
    {
        CHECK(abs(2 * at[i] - side[0][i] - side[1][i]) < 20);
    }

    scenario = "the game ends after the last word, and one camera follows the other until then";
    CHECK((ended > 0) && (ended >= tick_of("voice 459") + voice_length(459)) && !heard("post raziel 4000e 0"));
    CHECK(ticks_of("camera campath", cut, SHOTS) == SHOTS);
    check_cameras(LAKE, cut, SHOTS, cut[SHOTS - 1] + 110);
    CHECK((cut[0] == 0) && (ended - cut[SHOTS - 1] < 150));
}

static void no_gate(Drm *d) { p32(d, ptr(d, T(d) + T_PORTALS), 0); }
static void no_rock(Drm *d) { d->body[ptr(d, T(d) + T_TEXSTART) + 6] = 0; }
static void nobody(Drm *d) { p32(d, L_NUMINTROS, 1); }
static void no_walls(Drm *d) { p32(d, T(d) + T_NUMFACES, 0); }

static void test_refusals(void)
{
    static const struct { const char *name, *file, *room; void (*damage)(Drm *d); const char *report; } row[] =
    {
        { "no bridge", "treat14.drm", NULL, NULL, "treat14" }, { "no sounds of the bridge", "treat14.smf", NULL, NULL, "treat14" }, { "no tower", "cathy56.drm", NULL, NULL, "cathy56" },
        { "no Lake", "cliff1.drm", NULL, NULL, "cliff1" }, { "no steam", "cathy38.snf", NULL, NULL, "cathy38" }, { "no rumble", "pillars9.smf", NULL, NULL, "pillars9" },
        { "no room of a picture", "aluka28.drm", NULL, NULL, "aluka28" }, { "no room that lends a vampire", "lair1.drm", NULL, NULL, "lair1" }, { "no pictures", "nighta4.crm", NULL, NULL, "nighta4" },
        { "no gate", NULL, "treat14", no_gate, "treat14" }, { "another gate in the tower", NULL, "cathy56", no_gate, "cathy56" }, { "no rock at the Lake", NULL, "cliff1", no_rock, "cliff1" },
        { "no vampire", NULL, "out5", nobody, "out5" }, { "a room with no walls", NULL, "cathy13", no_walls, "cathy13" }
    };
    char report[200], expected[200];
    int i;

    for (i = 0; i < COUNT(row) + 2; i++)
    {
        const int room = (i < COUNT(row));

        scenario = room ? row[i].name : "no way to the Pinnacle";
        missing = room ? row[i].file : NULL;
        bad_room = room ? row[i].room : NULL;
        damage = room ? row[i].damage : NULL;
        not_made = room ? UNCUT_WAYS : (i == COUNT(row)) ? WAY_PINNACLE : WAY_CATHEDRAL;
        snprintf(expected, sizeof(expected), "%s is missing or not as expected", room ? row[i].report : "the way to the Pinnacle");

        if (make(report, sizeof(report)) || (strcmp(report, expected) != 0))
        {
            fprintf(stderr, "%s: %s\n", scenario, report);
            CHECK(!"refused, with this report");
        }

        CHECK((added == 0) && !ending_made());
    }
}

int main(void)
{
    test_rooms();
    test_bridge();
    test_lake();
    test_refusals();
    printf("PASS ending\n");

    return 0;
}
