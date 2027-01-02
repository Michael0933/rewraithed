/*
 * -uncut: the two scenes at the Spirit Glyph's altar in mrlock8, which is that of the
 * February 16, 1999 prototype (uncut_morlock_caves.c).
 *
 *  - The sacrifice (uncut_sacrifice.c). The possessed Skinner crouches in the light and dies as
 *    by the Spirit Glyph (uncut_spirit.c). His soul rises to the glyph's place. Two rings close
 *    on it, the room goes dark for a moment, and the glyph is there. In February the Skinner
 *    only had to come to the altar, and was gone after a pose of five seconds.
 *  - Taking the glyph. No build has a scene for this glyph. So it is the one of the disc's six
 *    glyph rooms, read from the Sunlight Glyph's room (sunrm1). As there, a second glyph circles
 *    Raziel and comes in to him, and a refill is in the hall afterwards.
 *
 * The glyph at the altar turns, and goes up and down, as that of the same room.
 *
 * The altar hurts Raziel until the glyph is there. A glyph that he left at the altar is still
 * there after a return. The room has the music of the glyph rooms, with the sounds of the
 * Smokestack (uncut_smokestack.c).
 *
 * Called from uncut_smokestack.c.
 */
#include "uncut_routes.h"
#include "uncut_sacrifice.h"
#include "uncut_spirit.h"
#include "uncut_stage.h"

/* UniqueIDs. A save does not know that one over 6655 is gone. So the glyphs, which Raziel takes, are hidden at each load.
 * The one at the altar has a new ID, or an old save keeps it at rest, as the pickup that had no path. */
enum { CAMERAS = 7520, CIRCLING = CAMERAS + 8, STAND, HOST, REFILL, BURST, SOUNDS, GLYPH };
#define OBJECTS         (SOUNDS - CAMERAS)      /* the sounds are no object */
#define FIRST_CAMERA    3       /* February's scene has campath 1 and 2 */

#define SCENES          1       /* the events, as February has them */
#define ALTAR_HURTS     2
#define ROOM_STARTS     3
#define GLYPH_THERE     VARIABLE(EVENT_NO(SCENES), PLACE_DONE)
#define GLYPH_TAKEN     VARIABLE(EVENT_NO(SCENES), PLACE_TAKEN)
#define SPIRIT_ABILITY  25      /* the bit of ABILITY_SPIRIT_GLYPH */

#define TAKES_GLYPH     18      /* the action of sunrm1's event 1. Its longer scene has the Elder God's words */
#define TAKING_SOUNDS   4512    /* and its sound marker */
#define TURN            1536    /* from sunrm1 to this room, of 4096: away from the pillars */

#define RELIC           2       /* the sunrm1 glyph that turns over its altar */
#define GLYPH_HEIGHT    341     /* of ours over the altar */
#define HIGHEST         352     /* the soul comes so far, and the burst is there */

/* on its path from the start, without an end */
#define TURNS(id)       ON_PATH(id, ATTR_FRAME, 0), ON_PATH(id, ATTR_MODE, 2), ON_PATH(id, ATTR_START, 1)

typedef struct
{
    Stage s;
    Drm *sunlight;                          /* sunrm1 */
    long stand;                             /* its marker 11: Raziel stands there in its scene */
    long skinner, spot, light, soul;        /* the room's own objects: their UniqueIDs. `spot` is marker 2, on the altar */
    short at[3];                            /* the place of `spot` */
} Altar;

/* `seen` is as seen from the altar: to the room's entrance, to the side, and up */
static void from_altar(const Altar *a, const PathKey *seen, PathKey key[PATH_KEYS])
{
    const double x = 0.6845, y = -0.729;        /* the way to the entrance */

    do
    {
        key->frames = seen->frames;
        key->at[0] = (short)(a->at[0] + stage_round(seen->at[0] * x - seen->at[1] * y));
        key->at[1] = (short)(a->at[1] + stage_round(seen->at[0] * y + seen->at[1] * x));
        key->at[2] = (short)(a->at[2] + seen->at[2]);
    } while ((key++, seen++)->frames != 0);
}

static void altar_shot(Altar *a, const PathKey *eye, const PathKey *target)
{
    PathKey at[2][PATH_KEYS];

    from_altar(a, eye, at[0]);
    from_altar(a, target, at[1]);
    stage_shot(&a->s, at[0], at[1]);
}

/* The glyph gets the path of the disc's, which goes down and up in one turn */
static void hang_glyph(Altar *a)
{
    const short at[3] = { a->at[0], a->at[1], (short)(a->at[2] + GLYPH_HEIGHT) };
    Drm *d = a->s.d;
    const long it = find_intro(d, "ISPIRIT", 0);

    if (!copy_object(d, it, a->sunlight, "gsnlght", RELIC, at))
    {
        d->bad = 1;
        return;
    }

    set_name16(d, it, "ISPIRIT");
    p32(d, it + I_NUMBER, 0);
    p32(d, it + I_ID, GLYPH);
    p32(d, it + I_FLAGS, 0x80);         /* hidden, until the room's scripts show it */
}

static void add_objects(Altar *a)
{
    /* Raziel floats 860 over the altar. If he touched the glyph on his way up, it would be gone, and the
     * scene would wait for its path without an end. So it circles him, and comes in at the end. */
    static const PathKey circle[] =
    {
        { 30, { -430, 0, 1282 } }, { 17, { -330, 330, 1252 } }, { 15, { 0, 450, 1152 } }, { 15, { 440, 0, 1052 } },
        { 15, { 0, -430, 1012 } }, { 12, { -300, -200, 1002 } }, { 0, { 0, 0, 973 } }
    };
    static const PathKey rises[] =
    {
        { 45, { 0, 0, 110 } }, { 25, { 0, 0, 300 } }, { 20, { 0, 0, HIGHEST } }, { 25, { 0, 0, 335 } },
        { 25, { 0, 0, HIGHEST } }, { 0, { 0, 0, GLYPH_HEIGHT } }
    };
    static const short refill[3] = { -6010, 6008, 2560 };
    const short burst[3] = { a->at[0], a->at[1], (short)(a->at[2] + HIGHEST) };
    PathKey key[PATH_KEYS];
    Stage *s = &a->s;
    Drm *d = s->d, *sunlight = a->sunlight;

    hang_glyph(a);
    from_altar(a, circle, key);
    stage_way(s, CIRCLING, "ISPIRIT", 3, key, g32(sunlight, find_intro(sunlight, "gsnlght", 3) + I_FLAGS));
    stage_take(s, sunlight, "marker", 11, STAND, 11, a->at, g16(sunlight, a->stand + I_TURN) + TURN);
    stage_take(s, sunlight, "glfhost", 0, HOST, 0, a->at, TURN);
    stage_take(s, sunlight, "eaggotr", 1, REFILL, 1, refill, TURN);
    stage_put(s, BURST, "comblst", 1, burst, 0);
    add_object_name(d, "glfhost");
    add_object_name(d, "eaggotr");
    add_object_name(d, "comblst");
    put_path(d, intro_of(d, a->soul), "soul", 0, a->soul, a->at, rises, COUNT(rises));
}

/* A save can have the glyph from before it had a scene. This event is before the scenes in the room's list. */
static void start_room(Altar *a)
{
    Stage *s = &a->s;

    stage_event(s, ROOM_STARTS);
    WORDS(s, GONE(a->light), GONE(a->soul), GONE(CIRCLING), GONE(GLYPH));
    ACTION_IF(s, ROOM_LOADED);
    WORDS(s, BECOMES(GLYPH_TAKEN, 1));
    ACTION_IF(s, ROOM_LOADED, HAS_ABILITY(SPIRIT_ABILITY));
    WORDS(s, SHOW(REFILL));
    ACTION_IF(s, ROOM_LOADED, IS(GLYPH_TAKEN, 1));
    WORDS(s, SHOW(GLYPH), TURNS(GLYPH));
    ACTION_IF(s, ROOM_LOADED, IS(GLYPH_THERE, 1), IS(GLYPH_TAKEN, 0));
}

static void add_sacrifice(Altar *a)
{
    static const PathKey wide_eye[] = { { 75, { 2500, -500, 330 } }, { 0, { 2150, -420, 300 } } }, wide_target[] = STILL(0, 0, 260);
    static const PathKey near_eye[] = { { 70, { 1200, 560, 150 } }, { 80, { 1060, 300, 180 } }, { 0, { 1200, 60, 520 } } };
    static const PathKey near_target[] = { { 100, { 0, 0, 280 } }, { 50, { 0, 0, 250 } }, { 0, { 0, 60, 90 } } };
    static const PathKey soul_eye[] = { { 70, { 1350, -480, 300 } }, { 70, { 1300, -330, 420 } }, { 0, { 1800, -150, 470 } } };
    static const PathKey soul_target[] = { { 60, { 0, 60, 130 } }, { 80, { 0, 0, 320 } }, { 0, { 0, 0, 320 } } };
    Stage *s = &a->s;

    WORDS(s, PLAYER, ATTR(ATTR_STOPCONTROL), END, GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END);
    stage_stand(s, a->skinner, a->spot);
    altar_shot(a, wide_eye, wide_target);
    WORDS(s, GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END, SHOW(a->light), DESTROYS(a->skinner, SPIRIT_PRAYS), TIMER(75));
    altar_shot(a, near_eye, near_target);
    WORDS(s, TIMER(35), DESTROYS(a->skinner, SPIRIT_DEATH), TIMER(115));
    altar_shot(a, soul_eye, soul_target);
    WORDS(s, SHOW(a->soul), DESTROYS(a->soul, SPIRIT_WAITS), ON_PATH(a->soul, ATTR_FRAME, 0), ON_PATH(a->soul, ATTR_START, 1), TIMER(100));
    WORDS(s, DESTROYS(a->soul, SPIRIT_RINGS), TIMER(12), EFFECT(BURST, 27), TIMER(14), SHOW(GLYPH), TURNS(GLYPH), TIMER(4), GONE(a->soul), TIMER(10),
          GONE(a->light), TIMER(60));
    WORDS(s, CAMERA(ATTR_RESTOREMODE), END, PLAYER, ATTR(ATTR_STARTCONTROL), END, GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END,
          GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END, BECOMES(GLYPH_THERE, 1));
    ACTION_IF(s, IS(VARIABLE(EVENT_NO(SCENES), PLACE_VICTIM), VICTIM(0)), IS(GLYPH_THERE, 0));
}

/* The camera of sunrm1's scene, whose last place is behind a pillar here. So it stays nearer. */
static Setup taking_setup(Altar *a)
{
    Drm *sunlight = a->sunlight;
    const long from = a->stand + I_PLACE;
    const Turn turn = { { g16(sunlight, from), g16(sunlight, from + 2), g16(sunlight, from + 4) }, { a->at[0], a->at[1], a->at[2] }, TURN };
    PathKey eye[PATH_KEYS], target[PATH_KEYS], *last = eye;
    int k;

    if (!stage_keys(sunlight, 3, &turn, eye) || !stage_keys(sunlight, 4, &turn, target))
    {
        a->s.d->bad = 1;
        return (Setup){ 0 };
    }

    while (last->frames != 0)
    {
        last++;
    }

    for (k = 0; k < 2; k++)
    {
        last->at[k] = (short)(a->at[k] + (last->at[k] - a->at[k]) * 7 / 10);
    }

    return stage_setup(&a->s, eye, target);
}

static void add_taking(Altar *a)
{
    static const short taken[] = { BECOMES(GLYPH_TAKEN, 1) };
    static const Piece scene[] =
    {
        { OWN(taken), 1, ATTR_SETMUSICMODIFIER, 1, ATTR_SETMUSICMODIFIER },
        { NO_OWN, 3, ATTR_SPLINE, 45, ATTR_UNHIDE }     /* 2 is its own variable */
    };
    const Setup camera = taking_setup(a);
    const Part part[] =
    {
        { EVENT_ID_INSTANCE, "gsnlght", 3, CIRCLING }, { EVENT_ID_INSTANCE, "marker", 11, STAND },
        { EVENT_ID_INSTANCE, "campath", 3, (short)camera.eye }, { EVENT_ID_INSTANCE, "campath", 4, (short)camera.target },
        { EVENT_ID_INSTANCE, "glfhost", 0, HOST }, { EVENT_ID_INSTANCE, NULL, TAKING_SOUNDS, SOUNDS },
        { EVENT_ID_INSTANCE, "eaggotr", 1, REFILL }
    };
    Stage *s = &a->s;

    stage_pieces(s, a->sunlight, 1, TAKES_GLYPH, part, COUNT(part), scene, COUNT(scene));
    ACTION_IF(s, IS(GLYPH_THERE, 1), IS(GLYPH_TAKEN, 0), HAS_ABILITY(SPIRIT_ABILITY));
}

/* 1, or 0. February's script hurts who stands at the altar, with the light or without it. It would drain Raziel in the
 * taking scene. */
static int end_harm(Drm *d)
{
    static const short start[] = { IF };
    long ev = find_event(d, ALTAR_HURTS);
    const short own = (short)event_object(d, ev, EVENT_ID_EVENT, SCENES, g32(d, L_UNIT_ID), 0);
    const short before[] = { IF, IS(VARIABLE(own, PLACE_DONE), 0) };
    const Edit edit[] = { SWAP(start, before) };

    return edit_script(d, ev, E_CONDITIONS, 0, edit, COUNT(edit));
}

int spirit_altar(Drm *d, Drm *sunlight, Bank *bank, const Bank *sunlightBank)
{
    const long scenes = find_event(d, SCENES), start = find_event(d, ROOM_STARTS);
    Altar a = { .sunlight = sunlight };

    a.stand = find_intro(sunlight, "marker", 11);
    a.skinner = object_id(d, "skinner", 0);
    a.spot = object_id(d, "marker", 2);
    a.light = object_id(d, "hitme", 0);
    a.soul = object_id(d, "soul", 0);

    if (d->bad || (find_intro(d, "ISPIRIT", 0) == 0) || (scenes == 0) || (start == 0) || (find_event(d, ALTAR_HURTS) == 0) ||
        (d->body[scenes + E_NUMACTIONS] != 1) || (d->body[start + E_NUMACTIONS] != 1) || !end_harm(d))
    {
        return 0;
    }

    intro_place(d, intro_of(d, a.spot), a.at);

    if (!bank_seed(bank, sunlightBank) || !add_sounds(d, SOUNDS, a.at, sunlight, TAKING_SOUNDS, bank, sunlightBank))
    {
        return 0;
    }

    /* February's scripts for both go */
    d->body[scenes + E_NUMACTIONS] = d->body[start + E_NUMACTIONS] = 0;
    p32(d, L_UNIT_FLAGS, g32(d, L_UNIT_FLAGS) | FLAG_GLYPH);

    stage_open(&a.s, d, OBJECTS, CAMERAS, FIRST_CAMERA);
    add_objects(&a);
    start_room(&a);
    stage_event(&a.s, SCENES);
    add_sacrifice(&a);
    add_taking(&a);

    return stage_close(&a.s);
}
