/* uncut_spirit_altar.c: the sacrifice at the Spirit Glyph's altar, and how Raziel takes the glyph. The rooms are the
 * test's own. Only the altar's place, the names and the numbers of the objects, and the places of the statements that
 * the builder takes are the game's. The game's loader reads the built room, its event code (EVENT.c) runs the scripts,
 * and its splines (SPLINE.c) give the places on the paths. */
#include "uncut_routes.h"
#include "uncut_sacrifice.h"
#include "uncut_stage.h"
#include "../../common/check.h"
#include "../common/small_room.h"
#include <math.h>
#define level           image_level     /* a function there, and the rooms here */
#include "../common/level_image.h"
#undef level

enum { SANCTUARY, SUNLIGHT, FILES };

static Drm level[FILES];
#include "../common/room_sounds.h"

/* --- the rooms --- */

#define ALTAR_X         -7810
#define ALTAR_Y         7808
#define ALTAR_Z         2891
#define GLYPH_Z         2880    /* the old pickup was drawn higher than its place */
#define BURST_HEIGHT    352
#define HALL_FLOOR      2560
#define STAND_X         7331    /* where Raziel stands in the disc's room */
#define STAND_Y         4
#define STAND_Z         11759

enum { SOUL = 6627, SKINNER, RAZIEL_START, MARKER_3, MARKER_2, MARKER_1, GLYPH, LIGHT, OLD_TARGET, OLD_CAMERA };     /* as morlock_caves gives them */

static const SmallObject sanctuary_object[] =
{
    { "soul", 0, SOUL, { -7900, 7800, 2700 }, 0 }, { "skinner", 0, SKINNER, { -6010, 6020, 2566 }, 0 }, { "raziel", 0, RAZIEL_START, { -4553, 5373, 2560 }, 0 },
    { "marker", 3, MARKER_3, { ALTAR_X, ALTAR_Y, 1300 }, 0 }, { "marker", 2, MARKER_2, { ALTAR_X, ALTAR_Y, ALTAR_Z }, 0 }, { "marker", 1, MARKER_1, { ALTAR_X, ALTAR_Y, ALTAR_Z }, 0 },
    { "ISPIRIT", 0, GLYPH, { ALTAR_X, ALTAR_Y, GLYPH_Z }, 0 }, { "hitme", 0, LIGHT, { ALTAR_X, ALTAR_Y, 2800 }, 0 },
    { "campath", 2, OLD_TARGET, { 0 }, 1 }, { "campath", 1, OLD_CAMERA, { 0 }, 1 }
};
static const SmallObject sunlight_object[] =
{
    { "marker", 11, 40, { STAND_X, STAND_Y, STAND_Z }, 0 }, { "glfhost", 0, 41, { STAND_X, STAND_Y, STAND_Z }, 0 }, { "eaggotr", 1, 42, { 4000, 0, 11520 }, 0 },
    { "gsnlght", 3, 43, { STAND_X, STAND_Y, 13000 }, 0 }, { "gsnlght", 2, 46, { 0 }, 0 }, { "campath", 3, 44, { 0 }, 0 }, { "campath", 4, 45, { 0 }, 0 }
};
static const Piece4 hall_piece[] = { { { { -9000, 3000, HALL_FLOOR }, { -3000, 3000, HALL_FLOOR }, { -3000, 9000, HALL_FLOOR }, { -9000, 9000, HALL_FLOOR } }, 0, NULL } };
static const SmallRoom plan[FILES] =
{
    { "mrlock8", 0, hall_piece, 1, sanctuary_object, COUNT(sanctuary_object), 0, 0 }, { "sunrm1", 0, hall_piece, 1, sunlight_object, COUNT(sunlight_object), 0, 0 }
};

/* the sunlight room's camera and its target, from the stand */
#define FROM_STAND(x, y, z)     { STAND_X + (x), STAND_Y + (y), STAND_Z + (z) }
static const PathKey sunlight_eye[] = { { 60, FROM_STAND(-1000, 0, 100) }, { 40, FROM_STAND(0, 1000, 300) }, { 0, FROM_STAND(-2000, 0, 500) } };
static const PathKey sunlight_target[] = { { 50, FROM_STAND(0, 0, 700) }, { 0, FROM_STAND(-100, 0, 800) } };

/* The glyph over the disc's altar: down and up, and one turn in the same time */
enum { TURN_TICKS = 80, DOWN = 30 };
static const PathKey sunlight_relic[] = { { 50, FROM_STAND(0, 0, 400) }, { 30, FROM_STAND(0, 0, 400 - DOWN) }, { 0, FROM_STAND(0, 0, 400) } };

static void hang_relic(Drm *d)
{
    static const short origin[3], turn[3][5] = { { TURN_TICKS / 2, 0, 0, 0, 4096 }, { TURN_TICKS / 2, 0, 0, 4096, 0 }, { 0, 0, 0, 0, -4096 } };
    const long it = find_intro(d, "gsnlght", 2);
    long multi, spline, keys;
    int i, k;

    put_path(d, it, "gsnlght", 2, 46, origin, sunlight_relic, COUNT(sunlight_relic));
    multi = ptr(d, it + I_PATH) + offsetof(MultiSpline, rotational);
    spline = append(d, sizeof(RSpline));
    keys = append(d, 3 * sizeof(SplineRotKey));
    p32(d, multi, spline);
    add_reloc(d, multi);
    p32(d, spline, keys);
    add_reloc(d, spline);
    p16(d, spline + offsetof(RSpline, numkeys), 3);

    for (i = 0; i < 3; i++)
    {
        for (k = 0; k < 5; k++)
        {
            p16(d, keys + i * (long)sizeof(SplineRotKey) + k * 2, turn[i][k]);
        }
    }
}

/* February's scripts: what hides the altar's objects, the harm of the light, and its scene, which goes */
static void add_february(Drm *d)
{
    static const short loaded[] = { IF, OBJ(0), ATTR(ATTR_CROSSED), NUM(1), AND, ENDIF };
    static const short hide[] = { DO, OBJ(1), ATTR(ATTR_HIDE), NUM(1), SET, DONE };
    static const short near[] = { IF, OBJ(0), ATTR(ATTR_POSITION), ATTR(ATTR_CYLINDER), 300, 600, PLAYER, ATTR(ATTR_POSITION), AND, ENDIF };
    static const short drain[] = { DO, PLAYER, ATTR(ATTR_DRAINENERGY), NUM(7), SET, DONE };
    static const short first[] = { IF, VARIABLE(0, 0), NUM(0), AND, ENDIF };
    static const short scene[] = { DO, TIMER(99), VARIABLE(0, 0), NUM(1), SET, DONE };
    long ev = add_event(d, 3), unit = g32(d, L_UNIT_ID);

    event_object(d, ev, EVENT_ID_SIGNAL, -4, unit, 0);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, GLYPH);
    add_action(d, ev, loaded, COUNT(loaded), hide, COUNT(hide), NULL);
    ev = add_event(d, 2);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, MARKER_1);
    add_action(d, ev, near, COUNT(near), drain, COUNT(drain), NULL);
    ev = add_event(d, 1);
    event_object(d, ev, EVENT_ID_EVENT, 1, unit, 0);
    add_action(d, ev, first, COUNT(first), scene, COUNT(scene), NULL);
}

enum { SCENE_ACTION = 18, SUN_SOUNDS = 4512, SUN_SFX = 77 };

/* The builder takes these statements of the disc's scene. What they do, and their order, is the test's own. The last wait
 * is long, so the circling glyph is at its end before */
static const short sunlight_blocks[][2] = { { 1, 1 }, { 3, 45 } };

static void add_sunlight_scene(Drm *d)
{
    enum { OWN, SUN, STAND, EYE, TARGET, HOST, NOISE, REFILL };
    static const short none[] = { DO, DONE };
    static const long noise[] = { SUN_SOUNDS };
    static const long id[] = { 43, 40, 44, 45, 41, SUN_SOUNDS, 42 };
    long ev = add_event(d, 1), unit = g32(d, L_UNIT_ID);
    int i;

#define BLOCKS sunlight_blocks, COUNT(sunlight_blocks)
    long_count = long_statement = 0;
    AT(0, DO);
    AT(1, MUSIC_SOLVED);
    AT(2, VARIABLE(OWN, 0), NUM(3), SET);
    AT(3, OBJ(SUN), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(0), SET);
    AT(5, OBJ(SUN), ATTR(ATTR_UNHIDE), END);
    AT(6, PLAYER, ATTR(ATTR_STOPCONTROL), END);
    AT(8, PLAYER, ATTR(ATTR_SETROTATION), OBJ(STAND), ATTR(ATTR_ROTATION), SET);
    AT(10, PLAYER, ATTR(ATTR_SETPOSITION), OBJ(STAND), ATTR(ATTR_POSITION), SET);
    AT(11, CAMERA_TARGET(TARGET));
    AT(13, CAMERA(ATTR_SPLINE0), OBJ(EYE), SET);
    AT(14, CAMERA_START);
    AT(19, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE), OBJ(HOST), SET);
    AT(21, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(2), SET);
    AT(22, PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_PLAY), END);
    AT(27, OBJ(SUN), ATTR(ATTR_SPLINE), ATTR(ATTR_START), END);
    AT(28, TIMER(110));
    AT(29, SOUND(NOISE, 0, ATTR_START), END);
    AT(34, PLAYER, ATTR(ATTR_STARTCONTROL), END);
    AT(39, CAMERA(ATTR_RESTOREMODE), END);
    AT(45, OBJ(REFILL), ATTR(ATTR_UNHIDE), END);
    AT(46, DONE);
#undef BLOCKS

    event_object(d, ev, EVENT_ID_EVENT, 1, unit, 0);

    for (i = 0; i < COUNT(id); i++)
    {
        event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, id[i]);
    }

    for (i = 0; i <= SCENE_ACTION; i++)
    {
        add_action(d, ev, NULL, 0, (i == SCENE_ACTION) ? long_words : none, (i == SCENE_ACTION) ? long_count : COUNT(none), NULL);
    }

    give_sounds(SUNLIGHT, noise, 1, SUN_SFX, 1);
}

static void make_rooms(void)
{
    static const short origin[3];
    Drm *sun = &level[SUNLIGHT];
    int i;

    for (i = 0; i < FILES; i++)
    {
        drm_free(&level[i]);
        small_room(&level[i], &plan[i]);
    }

    free_sounds();
    add_february(&level[SANCTUARY]);
    give_loaded_signal(SANCTUARY);
    put_camera(sun, find_intro(sun, "campath", 3), 3, 44, origin, sunlight_eye, COUNT(sunlight_eye));
    put_camera(sun, find_intro(sun, "campath", 4), 4, 45, origin, sunlight_target, COUNT(sunlight_target));
    hang_relic(sun);
    p32(sun, find_intro(sun, "gsnlght", 3) + I_FLAGS, 0x80);
    p32(sun, find_intro(sun, "eaggotr", 1) + I_FLAGS, 0x80);
    add_sunlight_scene(sun);
}

static int make_altar(void)
{
    make_rooms();

    return spirit_altar(&level[SANCTUARY], &level[SUNLIGHT], &sounds[SANCTUARY], &sounds[SUNLIGHT]);
}

/* --- the scripts, in the game's event code --- */

enum { ALTAR_UNIT, UNIT_COUNT };
enum { SKINNER_PROP, SOUL_PROP, GLYPH_PROP, LIGHT_PROP, CIRCLING_PROP, HOST_PROP, REFILL_PROP, BURST_PROP, INSTANCES };

static int added;

static int build(char *report, size_t size) { (void)report; (void)size; return 0; }
static void make_images(void) { }

#define find_intro  find_game_intro
#define find_event  find_game_event
#include "../common/event_game.h"

static int voice_length(int number) { (void)number; return 1; }

static unsigned long abilities;

static uintptr_t answer(Instance *instance, int number)
{
    return ((instance == &raziel) && (number == queryRazielAbilities)) ? abilities : 0;
}

#define SPIRIT_ABILITY  0x2000000

static short *variables(void) { return find_event(ALTAR_UNIT, 1)->eventVariables; }

/* the object of the built room, whose UniqueID is not known */
static long new_id(const char *name, int num)
{
    long i;

    for (i = 0; i < levels[ALTAR_UNIT]->numIntros; i++)
    {
        const Intro *in = &levels[ALTAR_UNIT]->introList[i];

        if ((strcmp(in->name, name) == 0) && (in->intronum == num))
        {
            return in->UniqueID;
        }
    }

    CHECK(!"no such object");

    return 0;
}

static Intro *path(const char *name, int num) { return find_intro(ALTAR_UNIT, new_id(name, num)); }

static void start(const char *name)
{
    static unsigned char *built;
    Prop prop[INSTANCES] = { { 0, SKINNER }, { 0, SOUL }, { 0, 0 }, { 0, LIGHT } };
    long size;

    scenario = name;
    CHECK(make_altar());
    built = drm_save(&level[SANCTUARY], &size);
    CHECK(built != NULL);
    load_unit(ALTAR_UNIT, built, size);
    free(built);
    prop[GLYPH_PROP].id = new_id("ISPIRIT", 0);
    prop[CIRCLING_PROP].id = new_id("ISPIRIT", 3);
    prop[HOST_PROP].id = new_id("glfhost", 0);
    prop[REFILL_PROP].id = new_id("eaggotr", 1);
    prop[BURST_PROP].id = new_id("comblst", 1);
    start_units(prop);
    answer_of = answer;
    abilities = 0;
    raziel.position.x = -4553;          /* at the entrance */
    raziel.position.y = 5373;
    raziel.position.z = HALL_FLOOR;
}

/* the glyph's path runs, and starts again at its end */
static int turns_without_end(void)
{
    const MultiSpline *path_of = path("ISPIRIT", 0)->multiSpline;

    return (props[GLYPH_PROP].flags & 0x2000000) && (path_of->positional->flags & 2) && (path_of->rotational->flags & 2);
}

static void test_sacrifice(void)
{
    enum { CROUCH = 75, DEATH = CROUCH + 35, RISE = DEATH + 115, RINGS = RISE + 100, APPEARS = RINGS + 26, ALONE = APPEARS + 4, DARK = ALONE + 10, FREE = DARK + 60 };
    int i;

    start("nothing is at the altar before the sacrifice, and nothing happens");
    room_loads(ALTAR_UNIT);
    run(200);
    CHECK(hidden(LIGHT_PROP) && hidden(SOUL_PROP) && hidden(GLYPH_PROP) && hidden(CIRCLING_PROP) && hidden(REFILL_PROP) && !hidden(SKINNER_PROP));
    CHECK((trace[0] == 0) && (variables()[PLACE_DONE] == 0) && (gameTrackerX.gameFlags == 0));

    scenario = "nor when he has the ability from the debug menu";
    abilities = SPIRIT_ABILITY;
    run(50);
    CHECK((trace[0] == 0) && (gameTrackerX.gameFlags == 0));
    abilities = 0;

    scenario = "each step of the sacrifice is at its time";
    waited = 0;
    variables()[PLACE_VICTIM] = VICTIM(0);

    for (i = 0; i <= FREE + 100; i++)       /* i ticks after the press */
    {
        run(1);
        CHECK(hidden(LIGHT_PROP) == (i >= DARK));
        CHECK(hidden(SOUL_PROP) == ((i < RISE) || (i >= ALONE)));
        CHECK(hidden(GLYPH_PROP) == (i < APPEARS));
        CHECK(variables()[PLACE_DONE] == (i >= FREE));          /* a save before this has the whole scene again */
        CHECK((variables()[3] == 0) && hidden(CIRCLING_PROP) && hidden(REFILL_PROP));
    }

    expect("post raziel 4000e 1\n"
           "broadcast 42 4000e 1\n"
           "position skinner#0 -7810 7808 2891\n"
           "rotation skinner#0 0 0 0\n"
           "camera campath#3 campath#4\n"
           "spirit skinner#0 268\n"
           "wait 75\n"
           "camera campath#5 campath#6\n"
           "wait 35\n"
           "spirit skinner#0 265\n"
           "wait 115\n"
           "camera campath#7 campath#8\n"
           "spirit soul#0 266\n"
           "spline soul#0 frame 0\n"
           "wait 100\n"
           "spirit soul#0 270\n"
           "wait 12\n"
           "effect comblst#1 27 shown\n"
           "wait 14\n"
           "spline ISPIRIT#0 frame 0\n"
           "wait 74\n"
           "camera restore\n"
           "post raziel 4000e 0\n"
           "broadcast 10 4000e 0\n");
    CHECK(gameTrackerX.gameFlags == 0);

    scenario = "the glyph waits for him, and has no scene before he takes it";
    run(300);
    CHECK((trace[0] == 0) && !hidden(GLYPH_PROP) && (variables()[3] == 0));
    CHECK(turns_without_end());
}

static void test_taking(void)
{
    start("he takes the glyph: the disc's scene, one time");
    room_loads(ALTAR_UNIT);
    variables()[PLACE_DONE] = 1;
    abilities = SPIRIT_ABILITY;
    waited = 0;
    run(1);
    CHECK(variables()[3] == 1);         /* first: a save in the scene has the glyph, and not the scene again */
    run(1);
    CHECK(!hidden(CIRCLING_PROP) && hidden(REFILL_PROP));
    run(400);
    CHECK((variables()[PLACE_DONE] == 1) && !hidden(REFILL_PROP) && (gameTrackerX.gameFlags == 0));
    expect("music 13\n"
           "spline ISPIRIT#3 frame 0\n"
           "post raziel 4000e 1\n"
           "wait 2\n"
           "rotation raziel 0 0 1536\n"
           "wait 1\n"
           "position raziel -7810 7808 2891\n"
           "wait 1\n"
           "camera campath#9 campath#10\n"
           "wait 5\n"
           "host animation raziel glfhost#0 2 frame 0 mode 1\n"
           "wait 114\n"
           "sound 7533 0 start\n"
           "wait 4\n"
           "post raziel 4000e 0\n"
           "wait 4\n"
           "camera restore\n");

    start("the glyph on the altar is still there after a return");
    variables()[PLACE_DONE] = 1;
    room_loads(ALTAR_UNIT);
    run(100);
    CHECK(!hidden(GLYPH_PROP) && hidden(LIGHT_PROP) && hidden(SOUL_PROP) && hidden(REFILL_PROP) && (variables()[3] == 0) && turns_without_end());
    expect("spline ISPIRIT#0 frame 0\n");

    scenario = "a save of an older version, with the glyph on the altar: the scene plays when he takes it";
    abilities = SPIRIT_ABILITY;
    run(400);
    CHECK((variables()[3] == 1) && (strstr(trace, "camera campath#9 campath#10\n") != NULL) && !hidden(REFILL_PROP));

    start("and one in which he has it already: no scene, and the refill is there");
    variables()[PLACE_DONE] = 1;
    abilities = SPIRIT_ABILITY;
    room_loads(ALTAR_UNIT);
    CHECK(!hidden(REFILL_PROP) && hidden(CIRCLING_PROP));
    run(400);
    CHECK((variables()[3] == 1) && (gameTrackerX.gameFlags == 0) && (trace[0] == 0));
    CHECK(hidden(GLYPH_PROP));          /* and he cannot take a second one */

    start("a save from the end of the sacrifice, with the glyph in sight: the scene comes again, so the glyph goes");
    props[GLYPH_PROP].flags &= ~0x800;
    room_loads(ALTAR_UNIT);
    CHECK(hidden(GLYPH_PROP));
}

static void test_light(void)
{
    int done;

    for (done = 0; done < 2; done++)
    {
        start(done ? "with the glyph there the light does not hurt him" : "the light hurts him at the altar");
        variables()[PLACE_DONE] = (short)done;
        raziel.position.x = ALTAR_X;
        raziel.position.y = ALTAR_Y;
        raziel.position.z = ALTAR_Z;
        run(1);
        CHECK((strstr(trace, "post raziel") != NULL) == !done);
    }

    start("the light does not reach the hall");
    run(5);
    CHECK(trace[0] == 0);
}

/* --- the paths --- */

static void point_of(Intro *in, int frame, double at[3])
{
    Spline *spline = in->multiSpline->positional;
    SVector point;

    CHECK((SplineSetDef2FrameNumber(spline, &spline_def, (short)frame) == 0) && (SplineGetData(spline, &spline_def, &point) != 0));
    at[0] = point.x - ALTAR_X;
    at[1] = point.y - ALTAR_Y;
    at[2] = point.z - ALTAR_Z;
}

static int frames_of(const Intro *in)
{
    const Spline *spline = in->multiSpline->positional;
    int frames = 0, i;

    for (i = 0; i < spline->numkeys; i++)
    {
        frames += spline->key[i].count;
    }

    return frames;
}

static void test_paths(void)
{
    enum { HIPS = 860, TAKES = 160 };       /* the relic's pickup distance */
    static const struct { int eye, target, ticks; } shot[] = { { 3, 4, 75 }, { 5, 6, 150 }, { 7, 8, 200 } };
    Intro *soul, *circling, *glyph;
    double at[3], look[3], high;
    int i, f, last;

    start("the glyph turns over the altar as the disc's relic does, and goes down and up");
    glyph = path("ISPIRIT", 0);
    CHECK(frames_of(glyph) == TURN_TICKS);
    point_of(glyph, 0, at);
    high = at[2];
    CHECK((at[0] == 0) && (at[1] == 0) && (high > 330) && (high < 350) && (glyph->position.z == ALTAR_Z + high));
    point_of(glyph, 50, at);
    CHECK((at[0] == 0) && (at[1] == 0) && (at[2] == high - DOWN));
    point_of(glyph, TURN_TICKS, at);
    CHECK(at[2] == high);
    CHECK((glyph->multiSpline->rotational->numkeys == 3) && (glyph->multiSpline->rotational->key[0].count == TURN_TICKS / 2));
    CHECK((glyph->multiSpline->rotational->key[1].q.z == 4096) && (glyph->multiSpline->rotational->key[2].q.w == -4096));

    scenario = "the soul rises from the body to the glyph's place, and does not jump";
    soul = path("soul", 0);
    circling = path("ISPIRIT", 3);
    last = frames_of(soul);
    point_of(soul, 0, at);
    CHECK((at[2] > 50) && (at[2] < 200) && (last >= 126) && (last <= 200));     /* it still moves when the glyph is there */

    for (f = 1; f <= last; f++)
    {
        double next[3];

        point_of(soul, f, next);
        CHECK((fabs(next[0]) < 5) && (fabs(next[1]) < 5) && (fabs(next[2] - at[2]) < 20));
        CHECK((f < 100) || (fabs(next[2] - high) < 25));
        at[2] = next[2];
    }

    scenario = "the second glyph is not near him on his way up, and comes in to him at the end";
    last = frames_of(circling);

    for (f = 0; f <= last; f++)
    {
        point_of(circling, f, at);
        CHECK((hypot(at[0], at[1]) > 2 * TAKES) || (f > last - 14));
        CHECK((at[2] > 900) && (at[2] < 1400));
    }

    CHECK((hypot(at[0], at[1]) < 5) && (fabs(at[2] - HIPS) < TAKES - 30) && (last <= 107));       /* he takes it in the 107 ticks that the disc's scene waits */
    CHECK(circling->flags & 0x80);

    for (i = 0; i < COUNT(shot); i++)
    {
        scenario = "each camera of the sacrifice moves for its shot, over the hall, and looks at the altar";

        for (f = 0; f <= shot[i].ticks; f += 5)
        {
            point_of(path("campath", shot[i].eye), MIN(f, frames_of(path("campath", shot[i].eye))), at);
            point_of(path("campath", shot[i].target), MIN(f, frames_of(path("campath", shot[i].target))), look);
            CHECK((hypot(at[0], at[1]) > 900) && (hypot(at[0], at[1]) < 2700) && (at[2] > 100) && (at[2] < 600));
            CHECK((hypot(look[0], look[1]) < 70) && (look[2] > 80) && (look[2] < 400));
            CHECK(at[0] * 0.6845 - at[1] * 0.729 > 800);        /* from the entrance's side, where the hall is */
        }
    }

    scenario = "the disc's camera is turned by 135 degrees round him, and ends nearer";
    point_of(path("campath", 9), 0, at);
    CHECK((fabs(at[0] - 707) < 2) && (fabs(at[1] + 707) < 2) && (fabs(at[2] - 100) < 2));
    point_of(path("campath", 9), 60, at);
    CHECK((fabs(at[0] + 707) < 2) && (fabs(at[1] + 707) < 2) && (fabs(at[2] - 300) < 2));
    point_of(path("campath", 9), 100, at);
    CHECK((fabs(at[0] - 990) < 2) && (fabs(at[1] + 990) < 2) && (fabs(at[2] - 500) < 2));
    point_of(path("campath", 10), 50, at);
    CHECK((fabs(at[0] - 71) < 2) && (fabs(at[1] + 71) < 2) && (fabs(at[2] - 800) < 2));
}

#undef find_intro
#undef find_event

/* --- what the room loads --- */

static void test_objects(void)
{
    Drm *d = &level[SANCTUARY];
    long refill, i, k;

    scenario = "the room has the objects, the sound and the glyph's music";
    CHECK(make_altar());
    CHECK(has_object(d, "glfhost") && has_object(d, "eaggotr") && has_object(d, "comblst"));
    CHECK(bank_has(&sounds[SANCTUARY], SUN_SFX) && (g32(d, L_SOUNDS) == 1) && (g32(d, L_UNIT_FLAGS) & 0x200));

    scenario = "the refill is on the hall's floor, and hidden until the scene's end";
    refill = find_intro(d, "eaggotr", 1);
    CHECK((g16(d, refill + I_PLACE + 4) == HALL_FLOOR) && (g32(d, refill + I_FLAGS) & 0x80));
    CHECK((g16(d, refill + I_PLACE) > -7000) && (g16(d, refill + I_PLACE + 2) < 7000));       /* not in the altar */

    scenario = "the burst is where the glyph is";
    i = find_intro(d, "comblst", 1);
    CHECK((g16(d, i + I_PLACE) == ALTAR_X) && (g16(d, i + I_PLACE + 2) == ALTAR_Y) && (abs(g16(d, i + I_PLACE + 4) - ALTAR_Z - BURST_HEIGHT) < 20));

    scenario = "the old objects keep their UniqueIDs";
    CHECK((g32(d, find_intro(d, "soul", 0) + I_ID) == SOUL));
    scenario = "a save has the pickup that had no path, at rest. So the glyph has another UniqueID, and is hidden at first";
    i = find_intro(d, "ISPIRIT", 0);
    CHECK((g32(d, i + I_ID) != GLYPH) && (g32(d, i + I_FLAGS) & 0x80));

    scenario = "no two objects have the same UniqueID";

    for (i = 0; i < g32(d, T(d) + T_NUMINTROS); i++)
    {
        long id = g32(d, ptr(d, T(d) + T_INTROS) + i * INTRO_SIZE + I_ID);

        CHECK((id == g32(d, find_intro(d, "ISPIRIT", 0) + I_ID)) || (i < COUNT(sanctuary_object)) || ((id >= 7520) && (id <= 7539)));

        for (k = 0; k < i; k++)
        {
            CHECK(id != g32(d, ptr(d, T(d) + T_INTROS) + k * INTRO_SIZE + I_ID));
        }
    }
}

/* --- rooms that are not as expected --- */

static void rename_intro(int room, const char *name, int num) { p32(&level[room], find_intro(&level[room], name, num) + I_NUMBER, 77); }
static void other_event(int room, const char *name, int num) { (void)name; p16(&level[room], find_event(&level[room], num), 9); }
static void two_actions(int room, const char *name, int num) { static const short w[] = { DO, DONE }; (void)name; add_action(&level[room], find_event(&level[room], num), NULL, 0, w, COUNT(w), NULL); }
static void no_condition(int room, const char *name, int num) { (void)name; cut_pointer(&level[room], find_event(&level[room], num) + E_CONDITIONS); }
static void no_sound(int room, const char *name, int num) { (void)name; (void)num; p32(&level[room], ptr(&level[room], L_SOUND_LIST) + SFXMKR_ID, 1); }
static void no_bank(int room, const char *name, int num) { (void)name; (void)num; sounds[room].snfSize = 4; }
static void still_camera(int room, const char *name, int num) { p16(&level[room], ptr(&level[room], intro_path(&level[room], name, num)), 0); }

static void short_scene(int room, const char *name, int num)
{
    static const short w[] = { DO, MUSIC_SOLVED, DONE };

    (void)name;
    set_script(&level[room], find_event(&level[room], num), E_ACTIONS, SCENE_ACTION, w, COUNT(w));
}

static void test_refusals(void)
{
    static const struct { const char *what; void (*change)(int room, const char *name, int num); int room; const char *name; int num; } row[] =
    {
        { "no Skinner", rename_intro, SANCTUARY, "skinner", 0 }, { "no soul", rename_intro, SANCTUARY, "soul", 0 }, { "no glyph", rename_intro, SANCTUARY, "ISPIRIT", 0 },
        { "no light", rename_intro, SANCTUARY, "hitme", 0 }, { "no place on the altar", rename_intro, SANCTUARY, "marker", 2 }, { "no scene", other_event, SANCTUARY, NULL, 1 },
        { "no harm", other_event, SANCTUARY, NULL, 2 }, { "nothing at the load", other_event, SANCTUARY, NULL, 3 }, { "a scene of two actions", two_actions, SANCTUARY, NULL, 1 },
        { "two actions at the load", two_actions, SANCTUARY, NULL, 3 }, { "harm at any place", no_condition, SANCTUARY, NULL, 2 },
        { "no second glyph", rename_intro, SUNLIGHT, "gsnlght", 3 }, { "no glyph that turns", rename_intro, SUNLIGHT, "gsnlght", 2 }, { "no place for him", rename_intro, SUNLIGHT, "marker", 11 }, { "no clips", rename_intro, SUNLIGHT, "glfhost", 0 },
        { "no refill", rename_intro, SUNLIGHT, "eaggotr", 1 }, { "no camera", rename_intro, SUNLIGHT, "campath", 3 }, { "no target", rename_intro, SUNLIGHT, "campath", 4 },
        { "a camera without a time", still_camera, SUNLIGHT, "campath", 3 }, { "no sound", no_sound, SUNLIGHT, NULL, 0 }, { "no bank", no_bank, SUNLIGHT, NULL, 0 },
        { "no scene on the disc", other_event, SUNLIGHT, NULL, 1 }, { "a shorter scene on the disc", short_scene, SUNLIGHT, NULL, 1 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].what;
        make_rooms();
        row[i].change(row[i].room, row[i].name, row[i].num);
        CHECK(!spirit_altar(&level[SANCTUARY], &level[SUNLIGHT], &sounds[SANCTUARY], &sounds[SUNLIGHT]));
    }
}

int main(void)
{
    int i;

    test_sacrifice();
    test_taking();
    test_light();
    test_paths();
    test_objects();
    test_refusals();
    free_units();

    for (i = 0; i < FILES; i++)
    {
        drm_free(&level[i]);
    }

    free_sounds();
    puts("PASS spirit altar");

    return 0;
}
