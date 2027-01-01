/* uncut_pinnacle_view.c: Raziel comes to the bridge of the Pinnacle and looks up at the tower, one time. The rooms are
 * small ones of the test: the bridge, the disc's room with the wind, and the room that he comes from. The game's
 * event code (EVENT.c) runs the script, and its spline code (SPLINE.c) reads the paths. */
#include "uncut_pinnacle.h"
#include "../common/level_image.h"

#include <math.h>

enum { BRIDGE_UNIT, COURTYARD, YARD, UNIT_COUNT, INSTANCES = 1 };

static const char *const unit_name[UNIT_COUNT] = { "treat14", "cathy1", "treat13" };
static Image images[UNIT_COUNT];
static Drm rooms[UNIT_COUNT];
static SoundFile court_snf, court_smf;
static Bank sounds[2];          /* the bridge's, and the courtyard's */

enum { START_ID = 1, WIND_ID = 1513, WIND_SFX = 71, OTHER_SFX = 300, NEAR_FOG = 5000, FAR_FOG = 9000 };

/* A marker with two sounds that the room itself plays: type 0, one sfx ID, no flags. The range is in the bytes 4 and 5 of a
 * header of 18, the volume in byte 10. The rest is filler */
#define WIND_HEADER     18
#define WIND(volume)    0, 1, 0, 0, 5, 200, 3, 3, 3, 3, volume, 3, 3, 3, 3, 3, 3, 3, WIND_SFX, 0
static const unsigned char wind[] = { 0xBE, 0xEF, 2, 0, WIND(120), WIND(110) };

/* pictures of the bridge: 16 colours with holes, 256 colours with holes, and 256 colours without */
static const struct { int page, before, after; } picture[] = { { 0x000A, 0x8001, 0x8001 }, { 0x008A, 0x8001, 0x8000 }, { 0x008B, 0x2000, 0x2000 } };

static void give_pictures(Image *im)
{
    const long terrain = (long)get32(im->body + offsetof(Level, terrain)), list = reserve(im, COUNT(picture) * (long)sizeof(TextureFT3));
    int i;

    for (i = 0; i < COUNT(picture); i++)
    {
        put16(im->body + list + i * sizeof(TextureFT3) + offsetof(TextureFT3, tpage), picture[i].page);
        put16(im->body + list + i * sizeof(TextureFT3) + offsetof(TextureFT3, attr), picture[i].before);
    }

    pointer(im, terrain + offsetof(Terrain, StartTextureList), list);
    pointer(im, terrain + offsetof(Terrain, EndTextureList), list + COUNT(picture) * (long)sizeof(TextureFT3));
}

static void make_images(void)
{
    int u;

    for (u = 0; u < UNIT_COUNT; u++)
    {
        level(&images[u], unit_name[u], 1);
        intro(&images[u], "raziel", 0, START_ID, 0, 0, 0);

        if (u == COURTYARD)
        {
            sound_marker(&images[u], sound_markers(&images[u], 1), 0, WIND_ID, wind, sizeof(wind));
        }

        if (u == BRIDGE_UNIT)
        {
            give_pictures(&images[u]);
        }

        put16(images[u].body + offsetof(Level, holdFogNear), NEAR_FOG);
        put16(images[u].body + offsetof(Level, holdFogFar), FAR_FOG);
        put16(images[u].body + offsetof(Level, fogNear), NEAR_FOG);
        put16(images[u].body + offsetof(Level, fogFar), FAR_FOG);
        finish(&images[u]);
    }

    memset(&court_snf, 0, sizeof(court_snf));
    memset(&court_smf, 0, sizeof(court_smf));
    snf(&court_snf, OTHER_SFX, WIND_SFX, 0);
    smf(&court_smf, OTHER_SFX, 8, 0x11);
    smf(&court_smf, WIND_SFX, 12, 0x22);
}

static void free_rooms(void)
{
    int u;

    for (u = 0; u < UNIT_COUNT; u++)
    {
        drm_free(&rooms[u]);
    }

    free(sounds[0].snf);
    free(sounds[0].smf);
    memset(rooms, 0, sizeof(rooms));
    memset(sounds, 0, sizeof(sounds));
}

static int added;

static int build(char *report, size_t size)
{
    int u;

    (void)report;
    (void)size;
    added = 0;
    free_rooms();

    for (u = 0; u < UNIT_COUNT; u++)
    {
        long bytes;
        unsigned char *file = file_of(&images[u], &bytes);

        CHECK(level_load(&rooms[u], file, bytes));
        free(file);
    }

    sounds[1] = (Bank){ court_snf.data, court_smf.data, court_snf.size, court_smf.size };

    return pinnacle_view(&rooms[BRIDGE_UNIT], &rooms[COURTYARD], &sounds[0], &sounds[1]);
}

/* the builder's header has these names too, for files */
#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

static int voice_length(int number)
{
    (void)number;
    CHECK(!"a line");

    return 0;
}

static void start(const char *name)
{
    static const Prop prop[INSTANCES] = { { YARD, START_ID } };
    int u;

    scenario = name;
    make_images();
    CHECK(build(NULL, 0));

    for (u = 0; u < UNIT_COUNT; u++)
    {
        long size;
        unsigned char *file = drm_save(&rooms[u], &size);

        CHECK(file != NULL);
        load_unit(u, file, size);
        free(file);
    }

    start_units(prop);
    raziel_plane = 1;
}

/* he is there for some frames. Returns 1 if a scene starts */
static int goes(int unit, int x, int y, int z)
{
    raziel.currentStreamUnitID = images[unit].unit;
    raziel.position.x = x;
    raziel.position.y = y;
    raziel.position.z = z;
    trace[0] = 0;
    waited = 0;
    run(3);

    return strstr(trace, "camera ") != NULL;
}

#define COMES()         goes(BRIDGE_UNIT, 17200, -8957, 7678)
#define JUMPS_IN()      goes(BRIDGE_UNIT, 16900, -9300, 8300)
#define ON_BRIDGE()     goes(BRIDGE_UNIT, 6000, -8957, 11600)
#define AT_ITS_FOOT()   goes(BRIDGE_UNIT, 11700, -8957, 7990)
#define AT_TOWER()      goes(BRIDGE_UNIT, 700, -8957, 14100)
#define LANDS()         goes(BRIDGE_UNIT, 13000, -8957, 7678)
#define GOES_BACK()     goes(YARD, 0, 0, 0)

static void test_when(void)
{
    start("the scene starts when he comes from the Retreat");
    CHECK(!GOES_BACK() && COMES());

    start("it starts in a jump too");
    CHECK(JUMPS_IN());

    start("it plays one time");
    CHECK(COMES());
    run(500);
    CHECK(!COMES() && !GOES_BACK() && !COMES());

    start("a spirit gets it too, and not again when he is material");
    raziel_plane = 0;
    CHECK(COMES());
    run(500);
    raziel_plane = 1;
    CHECK(!GOES_BACK() && !COMES());

    start("who comes from the Pinnacle does not get it, but later from the Retreat");
    CHECK(!AT_TOWER() && !ON_BRIDGE() && !LANDS() && !COMES() && !GOES_BACK() && COMES());

    start("nor who is at the foot of the bridge first");
    CHECK(!AT_ITS_FOOT() && !LANDS());

    start("another room has the same places");
    CHECK(!goes(YARD, 16900, -8957, 7678));
}

static const Intro *numbered(const char *name, int num)
{
    const Level *l = levels[BRIDGE_UNIT];
    int i;

    for (i = 0; (i < l->numIntros) && ((strcmp(l->introList[i].name, name) != 0) || (l->introList[i].intronum != num)); i++)
    {
    }

    CHECK(i < l->numIntros);

    return &l->introList[i];
}

/* the markers that the script uses, in their order, and the paths of each shot */
enum { SHOT_1 = 40, SHOT_2, SHOT_3, AHEAD, GOAL, UP, TOP, PATHS = 40, SHOTS = 3 };
static const int length[SHOTS] = { 90, 85, 170 };       /* the last picture stays for 30 more */

static const char *where(const char *does, int marker)
{
    static char line[4][60];
    static int turn;
    const Position *at = &numbered("marker", marker)->position;

    turn = (turn + 1) & 3;
    snprintf(line[turn], sizeof(line[0]), "%s raziel %d %d %d\n", does, at->x, at->y, at->z);

    return line[turn];
}

static int own_fog(void) { return (levels[BRIDGE_UNIT]->fogNear == NEAR_FOG) && (levels[BRIDGE_UNIT]->fogFar == FAR_FOG); }

static void test_order(void)
{
    char expected[1500];

    start("each step of the scene comes in its order");
    raziel.currentStreamUnitID = images[BRIDGE_UNIT].unit;
    raziel.position = (Position){ 17200, -8957, 7678 };
    run(1 + length[0] + length[1]);
    CHECK(own_fog());       /* not before the picture of the tower */
    snprintf(expected, sizeof(expected),
        "post raziel 4000e 1\npost raziel 40014 0\nwait 1\n%srotation raziel 0 0 %d\ncamera campath#40 campath#41\n"
        "%swait 45\npost raziel 4000f\nwait 45\n%s%scamera campath#42 campath#43\npost raziel 4000f\n",
        where("position", SHOT_1), numbered("marker", SHOT_1)->rotation.z, where("walk", AHEAD),
        where("position", SHOT_2), where("walk", AHEAD));
    expect(expected);

    waited = length[1];
    run(1);
    /* the far view of hasm_terrain.c */
    CHECK((levels[BRIDGE_UNIT]->fogFar > 20000) && (levels[BRIDGE_UNIT]->fogNear < levels[BRIDGE_UNIT]->fogFar));
    run(400);
    snprintf(expected, sizeof(expected),
        "wait 85\n%s%scamera campath#44 campath#45\npost raziel 4000f\nwait 200\n"
        "focus raziel\ncamera restore\ncamera rotation 270\nwait 5\npost raziel 40010 0\npost raziel 4000e 0\n",
        where("position", SHOT_3), where("walk", GOAL));
    expect(expected);

    scenario = "the room has its own fog again";
    CHECK(own_fog());
}

/* --- the pictures --- */

#define DEGREES         (180 / M_PI)
#define HALF_HIGH       15.7    /* degrees of the picture between the bars, from its middle */
#define HALF_WIDE       26.5
#define WALK            16      /* units a tick */

static double apart(const Position *a, const Position *b) { return sqrt(pow(a->x - b->x, 2) + pow(a->y - b->y, 2) + pow(a->z - b->z, 2)); }

static Position on_path(int path, int frame)
{
    Spline *spline = numbered("campath", path)->multiSpline->positional;
    SVector point;

    CHECK((SplineSetDef2FrameNumber(spline, &spline_def, (short)frame) == 0) && (SplineGetData(spline, &spline_def, &point) != 0));

    return (Position){ point.x, point.y, point.z };
}

static double up_from(const Position *a, const Position *b) { return atan2(b->z - a->z, hypot(b->x - a->x, b->y - a->y)) * DEGREES; }
static double turn_from(const Position *a, const Position *b) { return atan2(b->y - a->y, b->x - a->x) * DEGREES; }

/* 1 if the place is in the picture of the shot at that frame */
static int seen(int shot, int frame, int x, int y, int z)
{
    const Position eye = on_path(PATHS + shot * 2, frame), target = on_path(PATHS + 1 + shot * 2, frame), at = { x, y, z };

    return (fabs(remainder(turn_from(&eye, &at) - turn_from(&eye, &target), 360)) < HALF_WIDE) &&
        (fabs(up_from(&eye, &at) - up_from(&eye, &target)) < HALF_HIGH);
}

#define TOWER_TOP       0, -8950, 24000
#define HEAD            470     /* over the floor */

static void test_pictures(void)
{
    static const int from[SHOTS] = { SHOT_1, SHOT_2, SHOT_3 };
    const Position *goal, *up, *top;
    int i, k;

    start("each path is as long as its shot, and rests at both ends as those of the disc");

    for (i = 0; i < SHOTS * 2; i++)
    {
        const Spline *spline = numbered("campath", PATHS + i)->multiSpline->positional;
        const SplineKey *first = &spline->key[0], *last = &spline->key[spline->numkeys - 1];
        int ticks = 0;

        for (k = 0; k < spline->numkeys; k++)
        {
            ticks += spline->key[k].count;
        }

        CHECK((ticks == length[i / 2]) && (numbered("campath", PATHS + i)->flags & 0x10000));
        CHECK((first->dd.x == 0) && (first->dd.y == 0) && (first->dd.z == 0) && (last->ds.x == 0) && (last->ds.y == 0) && (last->ds.z == 0));
    }

    scenario = "he walks to the end of the first two shots, and stands before the camera rises";
    goal = &numbered("marker", GOAL)->position;
    CHECK(apart(&numbered("marker", SHOT_1)->position, &numbered("marker", AHEAD)->position) >= WALK * length[0]);
    CHECK(apart(&numbered("marker", SHOT_2)->position, &numbered("marker", AHEAD)->position) >= WALK * length[1]);
    CHECK(apart(&numbered("marker", SHOT_3)->position, goal) < WALK * 45);

    scenario = "his head can turn to what he looks at";
    up = &numbered("marker", UP)->position;
    top = &numbered("marker", TOP)->position;

    for (i = SHOT_2; i <= SHOT_3; i++)
    {
        Position head = numbered("marker", i)->position;

        head.z += HEAD;
        CHECK(apart(&head, (i == SHOT_2) ? up : top) < 3200);
    }

    CHECK((top->x < goal->x) && (atan2(top->z - goal->z - HEAD, goal->x - top->x) * DEGREES < 57));

    scenario = "he is in each picture of the first two shots. The camera goes back more slowly, and the tower is behind it";

    for (i = 0; i < 2; i++)
    {
        const Position *at = &numbered("marker", from[i])->position;
        const int eye_first = on_path(PATHS + i * 2, 0).x, eye_last = on_path(PATHS + i * 2, length[i]).x;

        for (k = 0; k <= length[i]; k += 5)
        {
            CHECK(seen(i, k, at->x - WALK * k, at->y, at->z + HEAD) && !seen(i, k, TOWER_TOP));
        }

        CHECK((eye_first - eye_last > 500) && (eye_last < at->x - WALK * length[i] - 300));
    }

    scenario = "the last shot starts at his boots without the top of the tower, and ends with it over his shoulder";
    CHECK(seen(2, 0, goal->x, goal->y, goal->z + 40) && !seen(2, 0, TOWER_TOP) && !seen(2, 45, TOWER_TOP));
    CHECK(on_path(PATHS + 4, length[2]).z > on_path(PATHS + 4, 0).z + 50);
    CHECK(seen(2, length[2], TOWER_TOP) && seen(2, length[2], goal->x, goal->y, goal->z + HEAD));
    CHECK(!seen(2, length[2], goal->x, goal->y, goal->z + 40));
}

/* how loud the game plays a sound of the marker for one who is there (SOUND_Play3dSound) */
static int volume_at(const SFXMkr *marker, const ObjectPeriodicSound *sound, int x, int y, int z)
{
    const int away = (int)apart(&marker->pos, &(Position){ x, y, z });

    return (away > sound->minVolDistance) ? 0 : (sound->minVolDistance - away) / (sound->minVolDistance / sound->maxVolume);
}

static void test_wind(void)
{
    const SFXMkr *marker;
    int i, k;

    start("the bridge has the disc's wind, and plays it by itself in both realms");
    CHECK(bank_has(&sounds[0], WIND_SFX) && !bank_has(&sounds[0], OTHER_SFX) && (levels[BRIDGE_UNIT]->NumberOfSFXMarkers == 1));
    marker = levels[BRIDGE_UNIT]->SFXMarkerList;
    CHECK((marker->uniqueID == 7358) && (marker->livesInOnePlace == 0) && (memcmp(marker->soundData, wind, 4) == 0));

    for (i = 4; i < (int)sizeof(wind); i++)
    {
        k = (i - 4) % (WIND_HEADER + 2);
        CHECK((k == 4) || (k == 5) || (k == 10) || (marker->soundData[i] == wind[i]));
    }

    for (i = 0; i < 2; i++)
    {
        const ObjectPeriodicSound *sound = (const ObjectPeriodicSound *)(marker->soundData + 4 + i * (WIND_HEADER + 2));
        const int landing = volume_at(marker, sound, 17200, -8957, 7678), bridge = volume_at(marker, sound, 6000, -8957, 11600), gate = volume_at(marker, sound, 300, -8957, 14100);

        scenario = "it is softer at both doors of the bridge, and does not reach the middle of the Pinnacle";
        CHECK((landing > 0) && (gate > 0) && (bridge > landing) && (bridge > gate) && (volume_at(marker, sound, -8600, -8957, 11000) == 0));

        scenario = "it has no step where the scene cuts from him to a camera";

        for (k = 0; k < SHOTS; k++)
        {
            const Position eye = on_path(PATHS + k * 2, 0);

            CHECK(abs(volume_at(marker, sound, eye.x, eye.y, eye.z) - landing) * 4 <= landing);        /* 2 dB */
        }
    }
}

static void test_fog_pictures(void)
{
    const TextureFT3 *made;
    int i;

    start("only a picture of 256 colours loses its holes in the fog, and keeps the rest");
    made = (const TextureFT3 *)levels[BRIDGE_UNIT]->terrain->StartTextureList;

    for (i = 0; i < COUNT(picture); i++)
    {
        CHECK((made[i].tpage == picture[i].page) && (made[i].attr == picture[i].after));
    }
}

/* --- rooms that are not as expected --- */

static unsigned char *wind_marker(void) { return images[COURTYARD].body + get32(images[COURTYARD].body + offsetof(Level, SFXMarkerList)); }
static unsigned char *wind_data(void) { return images[COURTYARD].body + get32(wind_marker()); }
static void no_wind(void) { put32(wind_marker() + offsetof(SFXMkr, uniqueID), 1); }
static void one_sound(void) { wind_data()[2] = 1; }
static void of_a_script(void) { wind_data()[4] = 1; }
static void of_one_realm(void) { wind_data()[4 + WIND_HEADER + 2 + 3] = 0x20; }
static void two_sfx(void) { wind_data()[4 + WIND_HEADER + 2 + 1] = 2; }
static void other_wind(void) { sound_marker(&images[BRIDGE_UNIT], sound_markers(&images[BRIDGE_UNIT], 1), 0, 1, wind, sizeof(wind)); }
static void no_bank(void) { court_snf.size = court_smf.size = 0; }

static void other_scene(void)
{
    static const short words[] = { TIMER(1) };

    level(&images[BRIDGE_UNIT], unit_name[BRIDGE_UNIT], 1);
    scene(&images[BRIDGE_UNIT], 1, NULL, 0, words, COUNT(words));
    finish(&images[BRIDGE_UNIT]);
}

static void test_refusals(void)
{
    static const struct { const char *name; void (*spoil)(void); } row[] =
    {
        { "a cathy1 without the wind", no_wind }, { "a cathy1 without sounds", no_bank }, { "a wind of one sound", one_sound },
        { "a wind that a script starts", of_a_script }, { "a wind of the material realm", of_one_realm },
        { "a wind with two sfx in its second sound", two_sfx }, { "a bridge with a scene", other_scene }, { "a bridge with a sound", other_wind }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        make_images();
        row[i].spoil();
        CHECK(!build(NULL, 0));
    }
}

int main(void)
{
    test_when();
    test_order();
    test_pictures();
    test_wind();
    test_fog_pictures();
    test_refusals();
    free_rooms();
    free_units();
    puts("PASS view of the Pinnacle");

    return 0;
}
