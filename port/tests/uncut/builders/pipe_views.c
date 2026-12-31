/* uncut_pipe_views.c: what the Pinnacle's scene shows of the seven rooms with a sounding pipe. The rooms are the
 * test's own: a wall where each camera looks, one behind it, and the webs. The builder's file is included, for the
 * places of its cameras. The game's loader then reads the built views. */
#include "../../../src/uncut/uncut_pipe_views.c"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "Game/LOAD3D.h"

enum { FAR_WALL, BEHIND, WEB_WALL, WALLS = WEB_WALL + 2, WEB_TURN = 300, OWN_FOG = 1234, RED = 30, GREEN = 60, BLUE = 45 };

static unsigned char *files[2 * PIPE_ROOMS];        /* what the game gets: .drm, then .crm */
static long sizes[2 * PIPE_ROOMS];
static int added, cathedral;                        /* cathedral: 1 when the ways of the Cathedral are made */
static int spoiled;                                 /* a room, */
static void (*spoil)(Drm *d);                       /* and what is wrong there */
static const char *missing;                         /* the end of a path that no disc has */
static short room_turn[PIPE_ROOMS];
static long picture_size = CRM_SIZE;

int uncut_way_made(UncutWay way)
{
    CHECK(way == WAY_CATHEDRAL);

    return cathedral;
}

/* a square wall of 400 around `middle`, across the way of the camera `eye`. It is seen from there */
static void put_wall(Piece4 *piece, const short eye[3], const short middle[3], int size)
{
    const double x = middle[0] - eye[0], y = middle[1] - eye[1], flat = hypot(x, y);
    const short right[2] = { (short)(y / flat * size), (short)(-x / flat * size) };
    int k;

    for (k = 0; k < 4; k++)
    {
        const int side = ((k == 1) || (k == 2)) ? 1 : -1, up = (k >= 2) ? 1 : -1;

        piece->at[k][0] = (short)(middle[0] + side * right[0]);
        piece->at[k][1] = (short)(middle[1] + side * right[1]);
        piece->at[k][2] = (short)(middle[2] + up * size);
    }
}

static void make_room(Drm *d, int number)
{
    const Place *p = &places[number];
    Piece4 wall[WALLS] = { { { { 0 } } } };
    SmallObject web[2] = { { "WEB", 1, PIPE_WEB_ID + p->web, { 0 }, 0 }, { "WEB", 2, PIPE_WEB_ID + p->web + 1, { 0 }, 0 } };
    const SmallRoom plan = { p->room, 0, wall, WEB_WALL + p->webs, web, p->webs, 0, 0 };
    short behind[3];
    int i, k;
    long list, group, v;

    put_wall(&wall[FAR_WALL], p->wide.eye[0], p->wide.aim[0], 200);

    for (k = 0; k < 3; k++)
    {
        behind[k] = (short)(p->wide.eye[0][k] - (p->wide.aim[0][k] - p->wide.eye[0][k]) / 4);
    }

    put_wall(&wall[BEHIND], p->wide.eye[0], behind, 50);

    for (i = 0; i < p->webs; i++)
    {
        put_wall(&wall[WEB_WALL + i], p->pipe[i].eye[0], p->pipe[i].aim[0], 300);

        for (k = 0; k < 3; k++)
        {
            web[i].at[k] = (short)p->pipe[i].aim[0][k];
        }
    }

    small_room(d, &plan);
    d->body[ptr(d, T(d) + T_FACES) + BEHIND * 2 * FACE_SIZE + 6] = 0;

    for (i = 0; i < p->webs; i++)
    {
        p16(d, intro_of(d, PIPE_WEB_ID + p->web + i) + I_TURN, WEB_TURN + i);
    }

    room_turn[number] = WEB_TURN;
    v = g32(d, T(d) + T_NUMVERTICES);
    point_at(d, T(d) + T_MORPHCOLOR, append(d, v * 2));

    while (v-- > 0)
    {
        unsigned char *colour = d->body + ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE + 8;

        colour[0] = RED;
        colour[1] = GREEN;
        colour[2] = BLUE;
    }

    list = append(d, sizeof(LightList));
    group = append(d, 2 * sizeof(LightGroup));
    point_at(d, offsetof(Level, lightList), list);
    p32(d, list + offsetof(LightList, numLightGroups), 2);
    point_at(d, list + offsetof(LightList, lightGroupList), group);
    p32(d, group + sizeof(LightGroup), 77);
    p32(d, offsetof(Level, fogFar), OWN_FOG);

    if ((spoil != NULL) && (number == spoiled))
    {
        spoil(d);
    }

    CHECK(!d->bad);
}

static unsigned char *read_room(void *ctx, const char *path, long *size)
{
    int i, picture = strstr(path, ".crm") != NULL;
    char end[24];
    unsigned char *data = NULL;
    Drm d;

    (void)ctx;

    for (i = 0; i < PIPE_ROOMS; i++)
    {
        snprintf(end, sizeof(end), "\\%s.%s", places[i].room, picture ? "crm" : "drm");

        if ((strstr(path, end) == NULL) || ((missing != NULL) && (strcmp(end + 1, missing) == 0)))
        {
            continue;
        }

        if (picture)
        {
            data = (unsigned char *)calloc(1, CRM_SIZE);
            data[CRM_HEADER] = (unsigned char)(i + 1);
            *size = picture_size;
        }
        else
        {
            make_room(&d, i);
            data = drm_save(&d, size);
            drm_free(&d);
        }
    }

    return data;
}

static void add_file(void *ctx, const char *path, const unsigned char *data, long size)
{
    int i, picture = strstr(path, ".crm") != NULL;
    char end[24];

    (void)ctx;

    for (i = 0; i < PIPE_ROOMS; i++)
    {
        snprintf(end, sizeof(end), "\\pipes%d.%s", i + 1, picture ? "crm" : "drm");

        if (strstr(path, end) != NULL)
        {
            CHECK(files[i + picture * PIPE_ROOMS] == NULL);
            files[i + picture * PIPE_ROOMS] = (unsigned char *)malloc((size_t)size);
            memcpy(files[i + picture * PIPE_ROOMS], data, (size_t)size);
            sizes[i + picture * PIPE_ROOMS] = size;
        }
    }

    added++;
}

static int build(char *report, size_t size)
{
    int i;

    for (i = 0; i < COUNT(files); i++)
    {
        free(files[i]);
        files[i] = NULL;
    }

    added = 0;

    return uncut_pipe_views(read_room, add_file, NULL, report, size);
}

/* where a point of the room is in its view */
static int comes_to(int x, int y, int z, const short from[3], const short first[3])
{
    return (abs(x - (from[0] - first[0])) <= 1) && (abs(y - (from[1] - first[1])) <= 1) && (abs(z - (from[2] - first[2] - 20000)) <= 1);
}

static Intro *intro_with(Level *level, long id)
{
    int i;

    for (i = 0; i < level->numIntros; i++)
    {
        if (level->introList[i].UniqueID == id)
        {
            return &level->introList[i];
        }
    }

    CHECK(!"the object is there");

    return NULL;
}

static void check_way(Level *level, int id, const View *v, const short first[3], int ticks)
{
    int k;

    for (k = 0; k < 2; k++)
    {
        const Spline *path = intro_with(level, id + k)->multiSpline->positional;
        const short (*at)[3] = (k == 0) ? v->eye : v->aim;
        const int still = memcmp(at[0], at[1], sizeof(at[0])) == 0;

        const vecS *start = &path->key[0].point, *end = &path->key[path->numkeys - 1].point;

        CHECK(comes_to(start->x, start->y, start->z, at[0], first) && comes_to(end->x, end->y, end->z, at[1], first));
        CHECK(still || (path->key[1].count + path->key[0].count == ticks));
        CHECK((path->key[0].dd.x == 0) && (path->key[0].dd.y == 0) && (path->key[path->numkeys - 1].ds.x == 0));     /* it starts and stops softly */
    }
}

static void check_view(int number)
{
    const Place *p = &places[number];
    const short *first = p->wide.eye[0];
    void *data = malloc((size_t)sizes[number]);
    Level *level;
    Terrain *t;
    char name[16];
    int i, k;

    memcpy(data, files[number], (size_t)sizes[number]);
    LOAD_RelocBinaryData((long *)data, sizes[number]);
    level = (Level *)data;
    t = level->terrain;

    scenario = "a view has the walls that its cameras see, and not the one behind them";
    CHECK((t->numFaces == 2 * (1 + p->webs)) && (t->numBSPTrees == 1) && (t->BSPTreeArray[0].startLeaves->numFaces == t->numFaces));

    for (i = 0; i < t->numFaces; i++)
    {
        const int wall = (i < 2) ? 0 : 1, web = (i - 2) / 2;
        const short *middle = wall ? p->pipe[web].aim[0] : p->wide.aim[0];
        const TVertex *a = &t->vertexList[t->faceList[i].face.v0], *c = &t->vertexList[t->faceList[i].face.v2];

        for (k = 0; k < 3; k++)
        {
            CHECK(abs((&a->vertex.x)[k] - (middle[k] - first[k] - ((k == 2) ? 20000 : 0))) <= 300);
        }

        /* lighter than its room, and its colour stays */
        CHECK((c->r0 > RED) && (c->g0 <= 200) && (c->g0 > c->b0) && (c->b0 > c->r0) && (abs(c->r0 * 2 - c->g0) <= 2));
    }

    scenario = "a view has the webs of its room, with their turn, and the way of the camera to each";
    check_way(level, VIEW_CAMERA(number, 0), &p->wide, first, VIEW_TICKS);

    for (i = 0; i < p->webs; i++)
    {
        const Intro *web = intro_with(level, VIEW_WEB_ID + p->web + i);

        CHECK((strcmp(web->name, "WEB") == 0) && (web->rotation.z == room_turn[number] + i) && comes_to(web->position.x, web->position.y, web->position.z, p->pipe[i].aim[0], first));
        check_way(level, VIEW_CAMERA(number, 1 + i), &p->pipe[i], first, IN_PIPE_TICKS);
    }

    CHECK((level->numIntros == p->webs + 2 * (1 + p->webs)) && (strcmp((char *)level->objectNameList, "WEB") == 0) && ((unsigned char)((char *)level->objectNameList)[16] == 255));

    scenario = "a view is a room of its own beside the Pinnacle, with the pictures and lights of its room, and a far fog";
    pipe_view_name(number, name, sizeof(name));
    CHECK((level->streamUnitID == hash_unit(name)) && (strcmp(level->worldName, name) == 0) && (level->waterZLevel == NO_WATER) && (level->PuzzleInstances->numPuzzles == 0));
    CHECK((level->fogFar != OWN_FOG) && (level->lightList->numLightGroups == 2) && (*(long *)&level->lightList->lightGroupList[1] == 77));
    CHECK((sizes[number + PIPE_ROOMS] == CRM_SIZE) && (files[number + PIPE_ROOMS][CRM_HEADER] == number + 1));
    CHECK(level->NumberOfSFXMarkers == 0);
    free(data);
}

static void no_web(Drm *d) { p32(d, intro_of(d, PIPE_WEB_ID + places[spoiled].web) + I_ID, 1); }
static void no_wall(Drm *d) { p32(d, T(d) + T_NUMFACES, 0); }
static void wild_corner(Drm *d) { p16(d, ptr(d, T(d) + T_FACES) + 2, (int)g32(d, T(d) + T_NUMVERTICES)); }        /* one after the last */
static void no_light(Drm *d) { cut_pointer(d, offsetof(Level, lightList)); }

static void check_refused(const char *what, const char *why)
{
    char report[200] = "";

    scenario = what;
    CHECK(!build(report, sizeof(report)) && (added == 0) && !pipe_views_made());
    CHECK(strstr(report, why) != NULL);
}

int main(void)
{
    static const struct { const char *what; void (*spoil)(Drm *d); int room; } row[] =
    {
        { "a room without its web", no_web, 5 }, { "a room without walls", no_wall, 0 }, { "a face with a corner that is not there", wild_corner, 6 },
        { "a room without its lights", no_light, 2 }
    };
    char report[200], why[64];
    int i, web, k, total = 0;

    scenario = "each room with a pipe has a view";
    cathedral = 1;
    CHECK(build(report, sizeof(report)) && (added == 2 * PIPE_ROOMS) && pipe_views_made());

    for (i = 0; i < PIPE_ROOMS; i++)
    {
        check_view(i);
        total += pipe_room_webs(i, &web);

        for (k = web; k < web + places[i].webs; k++)
        {
            short at[3];

            pipe_view_sound(k, at);
            CHECK(at[2] < -15000);      /* not where the Pinnacle's own pipes are */
        }
    }

    CHECK(total == CATHEDRAL_WEBS);

    for (i = 0; i < COUNT(row); i++)
    {
        spoiled = row[i].room;
        spoil = row[i].spoil;
        snprintf(why, sizeof(why), "%s is", places[spoiled].room);
        check_refused(row[i].what, why);
    }

    spoil = NULL;
    missing = "cathy40.drm";
    check_refused("a disc without a room", "cathy40 is missing");
    missing = "cathy8.crm";
    check_refused("a disc without the pictures of a room", "cathy8 is missing");
    missing = NULL;
    picture_size = CRM_SIZE - 4;
    check_refused("pictures of another size", "cathy67 is missing");
    picture_size = CRM_SIZE;
    cathedral = 0;
    check_refused("without the ways of the Cathedral", "the pipes of the Cathedral are shut");

    for (i = 0; i < COUNT(files); i++)
    {
        free(files[i]);
    }

    printf("PASS pipe views\n");

    return 0;
}
