/* uncut_pipe_sound.c: one hears the pipes of the Cathedral through the doorways. The rooms are the test's own: three in a
 * row, and one that no doorway leads to. The way from the first room to the web in the last one goes round a corner. */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "uncut_cathedral.h"
#include "uncut_pipes.h"
#include "../../common/check.h"

#include <math.h>
#include <string.h>

enum { HALL = 1, BEND, NEST, LONELY, ROOMS = LONELY };      /* units */
enum { CHOKED_WEB, FREE_WEB, LONELY_WEB, FAR_WEB, USED_WEBS };

static int uncut = 1, ticks = 1, talks, filmed = -1;
static int opened[CATHEDRAL_WEBS];
static Level room[ROOMS + 1];
static Terrain ground[ROOMS + 1];
static struct { long count; StreamUnitPortal portal[4]; } doors[ROOMS + 1];
static Intro web[CATHEDRAL_WEBS];
static SFXMkr marker[ROOMS + 1][4];
static Event event[ROOMS + 1];
static struct { long count; Event *event[1]; } events[ROOMS + 1];
static Instance raziel, other;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
int VOICEXA_IsPlaying() { return talks; }
int port_pipe_filmed(void) { return filmed; }
int port_pipe_opened(int i) { return opened[i]; }

/* the rooms of the webs: the two of the nest, one alone, and the rest in rooms that are not in memory */
long port_pipe_unit(int i, int *variable)
{
    *variable = (i == FREE_WEB);

    return (i <= FREE_WEB) ? NEST : (i == LONELY_WEB) ? LONELY : (i == FAR_WEB) ? HALL : 100 + i;
}

Level *STREAM_GetLevelWithID(long id)
{
    return ((id >= HALL) && (id <= ROOMS) && (StreamTracker.StreamList[id].used == 2)) ? &room[id] : NULL;
}

StreamUnit *STREAM_GetStreamUnitWithID(long id) { return (STREAM_GetLevelWithID(id) != NULL) ? &StreamTracker.StreamList[id] : NULL; }

Intro *INSTANCE_FindIntro(long unit, long id)
{
    int variable;
    const int i = id - PIPE_WEB_ID;

    CHECK((i >= 0) && (i < CATHEDRAL_WEBS) && (port_pipe_unit(i, &variable) == unit));

    return (STREAM_GetLevelWithID(unit) != NULL) ? &web[i] : NULL;
}

int port_event_variable(long unit, int number, int variable)
{
    CHECK((number == CATHEDRAL_EVENT) && (unit >= HALL) && (unit <= ROOMS));

    return event[unit].eventVariables[variable];
}

/* a doorway from a room to another one and back, across x = `x` from y = -500 to 500 around `y` */
static void door(int from, int to, int x, int y)
{
    int way;

    for (way = 0; way < 2; way++)
    {
        StreamUnitPortal *p = &doors[way ? to : from].portal[doors[way ? to : from].count++];

        p->streamID = way ? from : to;
        p->minx = p->maxx = (short)x;
        p->miny = (short)(y - 500);
        p->maxy = (short)(y + 500);
        p->maxz = 1000;
    }
}

static void stand(int unit, int x, int y)
{
    raziel.currentStreamUnitID = unit;
    raziel.position.x = (short)x;
    raziel.position.y = (short)y;
}

static void start(const char *name)
{
    int i;

    scenario = name;
    memset(doors, 0, sizeof(doors));
    memset(marker, 0, sizeof(marker));
    memset(event, 0, sizeof(event));
    memset(opened, 0, sizeof(opened));
    memset(&theCamera, 0, sizeof(theCamera));
    memset(&StreamTracker, 0, sizeof(StreamTracker));
    gameTrackerX.gameFlags = 0;
    uncut = ticks = 1;
    talks = 0;
    filmed = -1;
    theCamera.mode = 13;
    theCamera.focusInstance = &raziel;
    port_pipe_sound_frame(ticks);            /* with no room in memory: it forgets the old places */

    for (i = HALL; i <= ROOMS; i++)
    {
        StreamTracker.StreamList[i] = (StreamUnit){ .used = 2, .StreamUnitID = i, .level = &room[i] };
        ground[i].StreamUnits = &doors[i];
        room[i].terrain = &ground[i];
        room[i].SFXMarkerList = marker[i];
        room[i].NumberOfSFXMarkers = 4;
    }

    marker[NEST][0].uniqueID = PIPE_SOUND_ID + CHOKED_WEB;
    marker[NEST][1].uniqueID = PIPE_SOUND_ID + FREE_WEB;
    marker[NEST][2].uniqueID = BLAST_ID(CHOKED_WEB, SCENE_SOUND);
    marker[LONELY][0].uniqueID = PIPE_SOUND_ID + LONELY_WEB;
    door(HALL, BEND, 4000, 0);
    door(BEND, NEST, 4000, 6000);
    web[CHOKED_WEB].position = (Position){ 0, 6000, 0 };
    web[FREE_WEB].position = (Position){ 0, 6000, 0 };
    web[LONELY_WEB].position = (Position){ 500, 0, 0 };
    opened[FREE_WEB] = 1;
}

/* the marker's way from him, and its direction in degrees */
static double far_of(const SFXMkr *m, const Position *from, double *direction)
{
    *direction = atan2(m->pos.y - from->y, m->pos.x - from->x) * 180 / M_PI;

    return hypot(m->pos.x - from->x, m->pos.y - from->y) * 22000 / PIPE_REACH;
}

static double settle(const SFXMkr *m, double *direction)
{
    int i;

    for (i = 0; i < 100; i++)
    {
        port_pipe_sound_frame(ticks);
    }

    return far_of(m, &theCamera.focusInstance->position, direction);
}

#define NEAR(a, b, by)  (fabs((a) - (b)) <= (by))
#define CURVE(way)      (22000 * pow((way) / 22000.0, 1.8))     /* a pipe with a web is louder from far away */

static void test_ways(void)
{
    double way, direction;

    start("in its room one hears a pipe where it is");
    opened[CHOKED_WEB] = 1;
    stand(NEST, 3000, 2000);
    way = settle(&marker[NEST][0], &direction);
    CHECK(NEAR(way, 5000, 20) && NEAR(direction, 127, 1));

    start("from another room it is behind the doorway, as far away as the way is long");
    stand(HALL, 0, 0);
    way = settle(&marker[NEST][0], &direction);
    CHECK(NEAR(way, CURVE(4000 + 5600 + 4020), 50) && NEAR(direction, 0, 2));
    opened[CHOKED_WEB] = 1;

    scenario = "a free one is softer there";
    CHECK(settle(&marker[NEST][0], &direction) > way * 1.5);

    start("before a doorway one hears it from the next one");
    stand(BEND, 4300, 5000);
    settle(&marker[NEST][0], &direction);
    CHECK((direction > 100) && (direction < 180));              /* the doorway is at 106 to 120 degrees, the web behind it at 167 */
    stand(HALL, 3990, 0);
    settle(&marker[NEST][0], &direction);
    CHECK(NEAR(direction, 90, 7));

    start("he looks at it from another side: its direction turns, and does not jump");
    opened[CHOKED_WEB] = 1;
    stand(NEST, 3000, 6000);
    settle(&marker[NEST][0], &direction);
    CHECK(NEAR(fabs(direction), 180, 1));
    stand(NEST, 0, 3000);
    port_pipe_sound_frame(ticks);
    far_of(&marker[NEST][0], &raziel.position, &direction);
    CHECK((direction > 140) && (direction < 178));
    settle(&marker[NEST][0], &direction);
    CHECK(NEAR(direction, 90, 1));

    start("the shorter one of two ways");
    door(HALL, NEST, -1000, 3000);
    stand(HALL, 0, 0);
    way = settle(&marker[NEST][0], &direction);
    CHECK(NEAR(direction, 112, 5) && (way < CURVE(7500)));

    start("a room with no way to it is silent");
    stand(HALL, 0, 0);
    way = settle(&marker[LONELY][0], &direction);
    CHECK(way >= 21900);

    start("a pipe whose room goes away and comes back starts silent, and gets louder");
    stand(NEST, 1000, 6000);
    port_pipe_sound_frame(ticks);
    CHECK(far_of(&marker[NEST][0], &raziel.position, &direction) > 21000);
    CHECK(settle(&marker[NEST][0], &direction) < 1000);
    StreamTracker.StreamList[NEST].used = 1;
    port_pipe_sound_frame(ticks);
    StreamTracker.StreamList[NEST].used = 2;
    port_pipe_sound_frame(ticks);
    CHECK(far_of(&marker[NEST][0], &raziel.position, &direction) > 21000);
}

/* He goes from the hall to the web and back. Nothing jumps, also not at a doorway */
static void test_walk(void)
{
    static const int place[][3] = { { HALL, 0, 0 }, { HALL, 4000, 0 }, { BEND, 4000, 0 }, { BEND, 5000, 3000 }, { BEND, 4000, 6000 }, { NEST, 4000, 6000 }, { NEST, 800, 6000 } };
    double before = -1, old_direction = 0, way, direction, loudest = 1e9;
    int leg, k, back;

    start("a walk through two doorways, and back");
    stand(HALL, 0, 0);
    settle(&marker[NEST][0], &direction);

    for (back = 0; back < 2; back++)
    {
        for (leg = 0; leg + 1 < COUNT(place); leg++)
        {
            const int *a = place[back ? COUNT(place) - 1 - leg : leg], *b = place[back ? COUNT(place) - 2 - leg : leg + 1];
            const int steps = MAX((int)(hypot(b[1] - a[1], b[2] - a[2]) / 60), 1);

            for (k = 0; k <= steps; k++)
            {
                stand((k < steps) ? a[0] : b[0], a[1] + (b[1] - a[1]) * k / steps, a[2] + (b[2] - a[2]) * k / steps);
                port_pipe_sound_frame(ticks);
                way = far_of(&marker[NEST][0], &raziel.position, &direction);
                CHECK((before < 0) || (fabs(way - before) <= 510));
                CHECK((before < 0) || (way < 1500) || (fabs(remainder(direction - old_direction, 360)) < 30));
                before = way;
                old_direction = direction;
                loudest = MIN(loudest, way);
            }
        }
    }

    CHECK(loudest < 200);
}

static void test_others(void)
{
    double way, both, direction;

    start("the nearest pipe with a web stands out");
    marker[HALL][0].uniqueID = PIPE_SOUND_ID + FAR_WEB;
    web[FAR_WEB].position = (Position){ 0, -3000, 0 };
    opened[FAR_WEB] = 1;
    stand(HALL, 0, 0);
    way = settle(&marker[NEST][0], &direction);
    opened[FAR_WEB] = 0;
    both = settle(&marker[NEST][0], &direction);
    CHECK(both > way + 3000);
    CHECK(settle(&marker[HALL][0], &direction) < 1000);
    marker[HALL][0].uniqueID = 0;

    start("a spoken line makes it softer, and not silent");
    stand(NEST, 2000, 6000);
    way = settle(&marker[NEST][0], &direction);
    talks = 2;
    both = settle(&marker[NEST][0], &direction);
    CHECK((both > way + 5000) && (both < 15000));

    start("in a scene the camera hears");
    stand(NEST, 500, 6000);
    theCamera.mode = 5;
    theCamera.core.position = (Position){ 3000, 2000, 0 };
    opened[CHOKED_WEB] = 1;
    CHECK(NEAR(settle(&marker[NEST][0], &direction), 500, 20));         /* a path of the camera alone is no scene */
    gameTrackerX.gameFlags = 0x10;
    settle(&marker[NEST][0], &direction);
    CHECK(NEAR(far_of(&marker[NEST][0], &theCamera.core.position, &direction), 5000, 20));

    start("the note of a blast is near the one whom the camera follows, and its second voice is at the same place");
    opened[CHOKED_WEB] = 1;
    stand(NEST, 500, 6000);
    other.currentStreamUnitID = HALL;
    other.position = (Position){ -3000, -3000, 0 };
    theCamera.focusInstance = &other;
    filmed = CHOKED_WEB;
    CHECK(NEAR(settle(&marker[NEST][0], &direction), 1500, 20));
    CHECK(memcmp(&marker[NEST][0].pos, &marker[NEST][2].pos, sizeof(Position)) == 0);

    scenario = "the camera goes back to Raziel, who is far away: in the same frame the pipe is beside him, so its loop does not stop";
    way = far_of(&marker[NEST][0], &other.position, &direction);
    theCamera.focusInstance = &raziel;
    raziel.position = (Position){ 15000, 15000, 0 };
    port_pipe_sound_frame(ticks);
    CHECK(fabs(far_of(&marker[NEST][0], &raziel.position, &direction) - way) <= 510);
}

static void test_sounds(void)
{
    static const struct { const char *scenario; int heard, state, want[3]; } row[] =
    {
        { "a choking pipe that lost its two sounds", CHOKES, 1, { 1, 2, 2 } }, { "a clear pipe that lost its note", CLEAR, 1, { 2, 1, 1 } },
        { "a pipe whose web burns", PIPE_OPENS, 1, { 1, 1, 1 } }, { "a silent pipe", SILENT, 1, { 1, 1, 1 } },
        { "a choking pipe before its first frame", CHOKES, 0, { 0, 0, 0 } }, { "a clear pipe that plays", CLEAR, 0x12, { 0x12, 0x12, 0x12 } }
    };
    int i, k;

    for (i = 0; i < COUNT(row); i++)
    {
        start(row[i].scenario);
        stand(HALL, 0, 0);
        event[NEST].eventVariables[HEARD_AT] = (short)row[i].heard;
        event[NEST].eventVariables[HEARD_AT + 1] = CLEAR;

        for (k = 0; k < 4; k++)
        {
            marker[NEST][0].sfxTbl[k].state = (unsigned char)row[i].state;
            marker[NEST][1].sfxTbl[k].state = 1;
        }

        port_pipe_sound_frame(ticks);

        for (k = 0; k < 3; k++)
        {
            CHECK(marker[NEST][0].sfxTbl[k].state == row[i].want[k]);
            CHECK(marker[NEST][1].sfxTbl[k].state == ((k == PIPE_CLEAR) ? 2 : 1));      /* the room's second pipe has its own variable */
        }

        CHECK(marker[NEST][0].sfxTbl[PIPE_BREATH].state == row[i].state);               /* only the script starts a breath */
    }

    for (i = 0; i < 2; i++)
    {
        start(i ? "a frame that is no tick of the game" : "the game without -uncut");
        stand(NEST, 500, 6000);
        event[NEST].eventVariables[HEARD_AT] = CLEAR;
        marker[NEST][0].sfxTbl[0].state = 1;
        uncut = i;
        ticks = !i;
        port_pipe_sound_frame(ticks);
        CHECK((marker[NEST][0].sfxTbl[0].state == 1) && (marker[NEST][0].pos.x == 0) && (marker[NEST][0].pos.y == 0));
    }
}

int main(void)
{
    test_ways();
    test_walk();
    test_others();
    test_sounds();
    puts("PASS pipe sound");

    return 0;
}
