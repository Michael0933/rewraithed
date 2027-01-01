/*
 * -uncut: Raziel looks up at the Pinnacle when he comes to its bridge (treat14).
 *
 * The room has no scene in any build, so the shots are the port's. They have the form of the disc's arrivals at
 * a tower (tower1, stone1): he walks in, looks up, and the camera rises and tilts. It has no words. The last
 * picture is over his shoulder, up to the top of the tower.
 *
 *  - It plays one time, in both realms, on the landing. Who comes over the bridge from the Pinnacle does not get it.
 *  - The game draws nothing that is as far away as the tower. The fog of the last shot ends past FAR_VIEW, and
 *    hasm_terrain.c then draws the room to its end. The room has its own fog again when the shot ends.
 *  - The room's pictures of 256 colours lose their mark for holes. With it, the fog draws them as noise.
 *  - The wind is the level's, from the disc's cathy1, and not a part of the scene.
 *
 * The game's script code (EVENT.c) runs all of it. Called from uncut_pinnacle.c.
 */
#include "uncut_pinnacle.h"
#include "uncut_stage.h"

#define VIEW            1       /* the event */
#define SEEN            VARIABLE(EVENT_NO(VIEW), 0)
#define FROM_TOWER      VARIABLE(EVENT_NO(VIEW), 1)

/* UniqueIDs. Nobody can kill these */
enum
{
    SHOT_1 = 7350, SHOT_2, SHOT_3,      /* where he starts in each shot */
    AHEAD, GOAL,                        /* where he walks to, and where he stops */
    UP, TOP,                            /* what he looks at */
    HALFWAY,                            /* the middle of the bridge */
    WIND, CAMERAS
};

#define FIRST_NUMBER    40
#define SHOTS           3
#define LANDING_Z         7678
#define MIDDLE_Y        -8950

/* He walks 16 in a tick. In the last shot the camera waits for him, rises, and holds the picture */
enum { WALK_TICKS = 90, FACE_TICKS = 85, WAIT_TICKS = 45, RISE_TICKS = 125, HOLD_TICKS = 30, LOOK_TICKS = 45 };

#define FAR_FOG         14000, 30000    /* near and far */
#define BEHIND_HIM      270             /* degrees: the camera after the scene */

/* The markers, from SHOT_1 to HALFWAY. His head turns only to a place under 3,200 away, and up to 57 degrees up */
static const short marker[][3] =
{
    { 17100, MIDDLE_Y, LANDING_Z }, { 16950, MIDDLE_Y, LANDING_Z }, { 16000, MIDDLE_Y, LANDING_Z },
    { 15400, MIDDLE_Y, LANDING_Z }, { 15600, MIDDLE_Y, LANDING_Z },
    { 14300, MIDDLE_Y, 9500 }, { 14300, MIDDLE_Y, 9800 },
    { 6200, MIDDLE_Y, 11000 }
};

/* a camera and its target for each shot */
static const PathKey shot[SHOTS * 2][3] =
{
    { { WALK_TICKS, { 14850, -8560, 7790 } }, { 0, { 14050, -8600, 7800 } } },
    { { WALK_TICKS, { 17050, MIDDLE_Y, 8020 } }, { 0, { 15700, MIDDLE_Y, 8060 } } },
    { { FACE_TICKS, { 16130, -9170, 7950 } }, { 0, { 15140, -9170, 7940 } } },
    { { FACE_TICKS, { 16900, MIDDLE_Y, 8100 } }, { 0, { 15600, MIDDLE_Y, 8130 } } },
    { { WAIT_TICKS, { 16200, -8750, 7718 } }, { RISE_TICKS, { 16194, -8752, 7723 } }, { 0, { 16100, -8780, 7795 } } },
    { { WAIT_TICKS, { 11228, -8837, 8241 } }, { RISE_TICKS, { 11232, -8838, 8332 } }, { 0, { 11907, -8853, 10518 } } }
};

/* As on the disc, the path starts and ends at rest */
static void soften(Drm *d, int num)
{
    long spline = intro_path(d, "campath", num), first = ptr(d, spline), last = first + (g16(d, spline + SPLINE_COUNT) - 1) * KEY_SIZE;
    int a;

    for (a = 0; a < 3; a++)
    {
        p32(d, first + KEY_OUT + a * 4, 0);
        p32(d, last + KEY_IN + a * 4, 0);
    }
}

static void soft_shot(Stage *s, int i)
{
    stage_shot(s, shot[i * 2], shot[i * 2 + 1]);
    soften(s->d, s->num - 2);
    soften(s->d, s->num - 1);
}

/* The cut hides that he goes back and still walks, as in pillars9 */
#define WALKS_ON(from, to)      PLAYER, ATTR(ATTR_SETPOSITION), OBJ(from), ATTR(ATTR_POSITION), SET, WALKS_TO(to)

static void script_fog(Stage *s, int near_z, int far_z)
{
    WORDS(s, OBJ(THIS_ROOM), ATTR(ATTR_FOGNEAR), NUM(near_z), SET, OBJ(THIS_ROOM), ATTR(ATTR_FOGFAR), NUM(far_z), SET);
}

static void add_scene_words(Stage *s)
{
    WORDS(s, BECOMES(SEEN, 1), HOLDS_RAZIEL, TIMER(1));
    stage_stand(s, STAGE_RAZIEL, SHOT_1);
    soft_shot(s, 0);
    WORDS(s, WALKS_TO(AHEAD), TIMER(LOOK_TICKS), LOOKS_AT(UP), TIMER(WALK_TICKS - LOOK_TICKS));

    WORDS(s, WALKS_ON(SHOT_2, AHEAD));
    soft_shot(s, 1);
    WORDS(s, LOOKS_AT(UP), TIMER(FACE_TICKS));

    WORDS(s, WALKS_ON(SHOT_3, GOAL));
    script_fog(s, FAR_FOG);
    soft_shot(s, 2);
    WORDS(s, LOOKS_AT(TOP), TIMER(WAIT_TICKS + RISE_TICKS + HOLD_TICKS));

    script_fog(s, g16(s->d, FIELD(Level, holdFogNear)), g16(s->d, FIELD(Level, holdFogFar)));
    WORDS(s, CAMERA_GOES_BACK, CAMERA(ATTR_ROTATION), NUM(BEHIND_HIM), SET, RAZIEL_GOES_ON);
}

/* In the fog, the game draws a picture with holes a second time with 16 colours (SpecialFogClut). No level of the disc
 * has such a picture with 256 colours. Here the trim over the gate is one, and the few real holes are out of sight. */
static void mend_pictures(Drm *d)
{
    enum { COLOURS = 0x180, COLOURS_256 = 0x80, HOLES = 0xFF };     /* of a texture page, and of the attributes */
    const long end = ptr(d, T(d) + T_TEXEND);
    long entry;

    for (entry = ptr(d, T(d) + T_TEXSTART); (entry < end) && !d->bad; entry += ENTRY_SIZE)
    {
        if ((g16(d, entry + TEX_PAGE) & COLOURS) == COLOURS_256)
        {
            p16(d, entry + TEX_FLAGS, g16(d, entry + TEX_FLAGS) & ~HOLES);
        }
    }
}

/* A periodic sound, as in the disc's outdoor rooms: it needs no script, and a spirit hears it too. The range ends before the
 * middle of the Pinnacle, which has a wind of its own. */
static int add_wind(Drm *d, Drm *courtyard, Bank *sounds, const Bank *courtyardSounds)
{
    enum { MARKER = 1513, SOUNDS = 2, RECORD = SIZE(ObjectPeriodicSound) + 2, RANGE = 17000, VOLUME = 88 };
    static const short middle[3] = { 11000, MIDDLE_Y, 12500 };
    long sound;
    int i;

    if (!bank_seed(sounds, courtyardSounds) || !add_sounds(d, WIND, middle, courtyard, MARKER, sounds, courtyardSounds))
    {
        return 0;
    }

    sound = last_sounds(d);

    for (i = 0; i < SOUNDS; i++, sound += RECORD)
    {
        if (g32(d, sound) != 0x0100)        /* type 0 with one sfx ID, and no flags */
        {
            return 0;
        }

        p16(d, sound + FIELD(ObjectPeriodicSound, minVolDistance), RANGE);
        d->body[sound + FIELD(ObjectPeriodicSound, maxVolume)] = VOLUME;
    }

    return !d->bad;
}

int pinnacle_view(Drm *bridge, Drm *courtyard, Bank *sounds, const Bank *courtyardSounds)
{
    const int turn = stage_turn(marker[0], marker[HALFWAY - SHOT_1]);       /* to the tower */
    Stage s;
    int i;

    if ((find_event(bridge, VIEW) != 0) || (g32(bridge, L_SOUNDS) != 0))
    {
        return 0;
    }

    stage_open(&s, bridge, COUNT(marker) + SHOTS * 2, CAMERAS, FIRST_NUMBER);

    for (i = 0; i < COUNT(marker); i++)
    {
        stage_put(&s, SHOT_1 + i, "marker", FIRST_NUMBER + i, marker[i], turn);
    }

    stage_event(&s, VIEW);
    WORDS(&s, BECOMES(FROM_TOWER, 0));
    ACTION_IF(&s, IS(FROM_TOWER, 1), PLAYER, ATTR(ATTR_INUNIT), OBJ(THIS_ROOM), NOT_EQUAL);
    WORDS(&s, BECOMES(FROM_TOWER, 1));
    ACTION_IF(&s, IS(FROM_TOWER, 0), RAZIEL_IN(HALFWAY, 5950, 1500, 4500));
    add_scene_words(&s);
    ACTION_IF(&s, IS(SEEN, 0), IS(FROM_TOWER, 0), RAZIEL_IN(GOAL, 3300, 3300, 1500));

    mend_pictures(bridge);

    return add_wind(bridge, courtyard, sounds, courtyardSounds) && stage_close(&s);
}
