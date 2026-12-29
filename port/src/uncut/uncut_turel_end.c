/*
 * -uncut: the end of Turel's fight, in the scripts of his arena (mrlock6).
 *
 * The Lost Levels' flood waits for a debug key, so nothing ends the fight there.
 * Here the fourth broken pillar starts the end (event 8). The ceiling breaks
 * (event -4) and Turel drowns (event -5). Four souls bring Raziel the
 * amplified projectile (event -6). That scene is Dumah's (nighta4, event -1)
 * from the player's disc. Then the gates open. EVENT.c runs the scripts.
 *
 * Called from uncut_turel_scene.c.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_turel_end.h"

#define LEDGE_ID        971     /* marker#3: where the fight's first scene leaves Raziel */
#define WATER_TREE      1
#define PILLAR_TREE     10      /* 10 to 13 */
#define PILLARS         4
#define CHUNK_TREE      20      /* the ceiling's last chunk, which event 6 leaves in the air */
#define CHUTE_TREE      9
#define WIDE_TICKS      150     /* the last two shots, under the Elder God's line. Dumah's are 400 and 120. */
#define HIGH_TICKS      120

/* the disc's cameras of the flood (event 6), and its marker at the height of the pit's floor */
enum { FLOOD_CAMERA_ID = 983, FLOOD_TARGET_ID, CEILING_CAMERA_ID, CEILING_TARGET_ID, WATER_MARKER_ID };

/* The first sound marker of a donor has the scene's sounds. skinnr1's is a
 * stone block: 0 and 1 are a loop, 2 is a crack, and 3 is the block that
 * lands. nighta5's is water: 0 and 1 are a loop. cathy36's is a stone door that
 * slides (uncut_turel_intro.c). Its UniqueID is not the same on each disc. */
#define ROCK_SFX        293     /* the block that lands */
#define RUSH_SFX        285
#define GATE_SFX        222

#define VOICE_WATER     304     /* RAZMOR21: "I smell water..." */
#define VOICE_REWARD    430     /* ELDMSC01: the Elder God */

/* The disc's water ends at 1280, 7 over the ledge that Raziel stands on
 * (1273). A Raziel in water with no swim ability loses health (HEALTH.c), so
 * the water stops under the ledge. */
#define WATER_TOP       1200    /* the water's rise from the pit's floor */

#define NEAR_TICKS      45      /* the camera goes to the ceiling that breaks later */

/* the flood's three shots: Turel beside the falling water, Turel in it, and his swim */
#define FALL_TICKS      75
#define RISE_TICKS      100
#define SWIM_TICKS      100
#define FLOOD_TICKS     200     /* the water is at its top early in his swim */

/* Then, in the same shot, he falls and sinks to the floor (uncut_turel_death.c:
 * 2.9 s), and nothing happens to the corpse for 1.5 s. */
#define SINK_TICKS      90
#define CORPSE_TICKS    45

/* Places are from marker#3 (the ledge). Turel cowers on the pit's floor south
 * of the water chute, which hides the place where the fight's first scene
 * puts him. He looks at the ledge. For the shot of the falling water he is
 * beside it. He dies near the middle of the floor, where no step is under his
 * corpse, which lies 500 in front of the marker. In the clip of his death his
 * hips turn by 614 (54 degrees), so the marker has that much less. */
#define TURN_PLACE      5200, -800, -1268
#define OPEN_PLACE      3599, -442, -1268
#define OPEN_ROTATION   -1104
#define DROWN_PLACE     4300, -150, -1268
#define DROWN_ROTATION  (OPEN_ROTATION - 614)
#define HOLE_PLACE      4849, 1758, 1227
#define GATE_PLACE      5466, 1911, -700        /* the middle of Turel's gate (spldum#1) */
#define BLAST_PLACE     3840, 45, -1100
#define FLASH_HEIGHT    54      /* nighta4 has its flash prop 54 over Raziel's marker */
#define SOUL_HEIGHT     339     /* and the last key of its souls 339 over it */

/* The path of Dumah's souls (nighta4, walsoul#1 to #4: the same 15 keys):
 * they circle to frame 200, wait there, and dash to Raziel. Here the circle
 * is at 6/10 of its size, turned to the other side, over the pit. */
#define SOUL_KEYS       15
#define SOUL_WAITS      200
#define SOUL_END        250
#define SOUL_START      3840, 45, -1150

static const short nightaCircle[2] = { -4327, 117 }, circle[2] = { 3900, 0 };

static const PathKey line_camera[] = STILL(749, -292, 427);
static const PathKey line_target[] = STILL(0, 0, 337);
static const PathKey near_camera[] = { { NEAR_TICKS, { 0, 420, 480 } }, { 0, { 1300, 760, 730 } } };
static const PathKey hole_camera[] = STILL(-301, 208, 427);
static const PathKey hole_target[] = { { 1, { HOLE_PLACE } }, { 0, { HOLE_PLACE } } };
static const PathKey fall_camera[] = STILL(900, 1700, 900);
static const PathKey fall_target[] = STILL(4400, 1100, 300);
static const PathKey death_camera[] = STILL(6600, -900, 200);
/* it goes down with his body. The short key holds it still before that. */
static const PathKey death_target[] =
{
    { SWIM_TICKS + 15, { 2800, -120, -580 } }, { 5, { 2800, -120, -580 } }, { SINK_TICKS - 20, { 2800, -120, -580 } }, { 0, { 3600, 20, -1000 } }
};
static const PathKey orbit_camera[] = { { 250, { 6000, -1200, 250 } }, { 0, { 5900, -1100, 200 } } };
static const PathKey orbit_target[] = STILL(3300, 0, 600);
static const PathKey dash_camera[] =
{
    { 35, { 3300, 500, 1100 } }, { 35, { 2100, 700, 850 } }, { 80, { 1300, 650, 700 } }, { 150, { 850, 500, 600 } },
    { 0, { 1050, 600, 600 } }
};
/* on Raziel: he bows, rises in the lightning with open arms, and kneels */
static const PathKey dash_target[] =
{
    { 30, { 0, 0, 450 } }, { 40, { 0, 0, 280 } }, { 60, { 0, 0, 330 } }, { 90, { 0, 0, 470 } }, { 30, { 0, 0, 470 } }, { 0, { 0, 0, 240 } }
};
static const PathKey wide_camera[] = { { WIDE_TICKS, { 2600, -1000, 500 } }, { 0, { 2600, 900, 500 } } };
static const PathKey high_camera[] = { { HIGH_TICKS, { 1700, 500, 1400 } }, { 0, { 1500, 250, 1000 } } };

#define TUREL_TO(turel, place) \
    OBJ(turel), ATTR(ATTR_SETPOSITION), OBJ(place), ATTR(ATTR_POSITION), SET, \
    OBJ(turel), ATTR(ATTR_SETROTATION), OBJ(place), ATTR(ATTR_ROTATION), SET

/* Event 8: the fourth broken pillar, one time. A broken pillar is a hidden
 * terrain group (uncut_turel_throw.c). Event 1's variable 0 is 1 in the fight. The
 * shards get 25 ticks in the game's camera. */
enum { TRIGGER_PILLAR, TRIGGER_SELF = TRIGGER_PILLAR + PILLARS, TRIGGER_FIGHT, TRIGGER_CEILING };

static const short trigger_if[] =
{
    IF,
    OBJ(TRIGGER_PILLAR), ATTR(ATTR_HIDE), NUM(1), AND, OBJ(TRIGGER_PILLAR + 1), ATTR(ATTR_HIDE), NUM(1), AND,
    OBJ(TRIGGER_PILLAR + 2), ATTR(ATTR_HIDE), NUM(1), AND, OBJ(TRIGGER_PILLAR + 3), ATTR(ATTR_HIDE), NUM(1), AND,
    VARIABLE(TRIGGER_SELF, 4), NUM(0), AND, VARIABLE(TRIGGER_FIGHT, 0), NUM(1), AND,
    ENDIF
};

static const short trigger_do[] =
{
    DO, VARIABLE(TRIGGER_SELF, 4), NUM(1), SET, TIMER(25), CALL(TRIGGER_CEILING), DONE
};

/* Event -4: the camera goes to the ceiling, which cracks. Then Raziel says his
 * line, and the ceiling breaks. Raziel goes to the ledge and Turel to the open
 * place. A run or a throw of Raziel goes on after STOPCONTROL and moves him.
 * SETACTION 3 (his idle pose) ends it, one tick before he is placed.
 *
 * Event 6's statements of the ceiling follow (ceiling_scene). They get another
 * camera, a rumble, a crash and two camera shakes. The disc's rock moves by a
 * few units before it flies, which nobody sees from its camera. */
enum
{
    CEILING_LEDGE, CEILING_TUREL, CEILING_OPEN, CEILING_NEAR_CAMERA, CEILING_LINE_CAMERA, CEILING_LINE_TARGET, CEILING_CAMERA, CEILING_TARGET,
    CEILING_CHUNK, CEILING_ROCK, CEILING_RUSH, CEILING_FLOOD
};

#define NEXT_CRACK  SOUND(CEILING_ROCK, 2, ATTR_STOP), END, SOUND(CEILING_ROCK, 2, ATTR_START), END

static const short ceiling_start[] =
{
    DO,
    GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END,
    PLAYER, ATTR(ATTR_STOPCONTROL), END,
    PLAYER, ATTR(ATTR_SETACTION), NUM(3), SET,
    TIMER(1),
    GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END,
    PLAYER, ATTR(ATTR_SETPOSITION), OBJ(CEILING_LEDGE), ATTR(ATTR_POSITION), SET,
    PLAYER, ATTR(ATTR_SETROTATION), OBJ(CEILING_LEDGE), ATTR(ATTR_ROTATION), SET,
    TUREL_TO(CEILING_TUREL, CEILING_OPEN),
    CAMERA_PATH(CEILING_NEAR_CAMERA), CAMERA_TARGET(CEILING_TARGET), CAMERA_START,
    CAMERA(ATTR_SHAKE), NEAR_TICKS, 10, END,
    SOUND(CEILING_ROCK, 2, ATTR_START), END,
    TIMER(20),
    NEXT_CRACK,
    TIMER(10),
    NEXT_CRACK,
    TIMER(NEAR_TICKS - 30),
    CAMERA_PATH(CEILING_LINE_CAMERA), CAMERA_TARGET(CEILING_LINE_TARGET), CAMERA_START,
    VOICE(VOICE_WATER),
    TIMER(150),
    GAME, ATTR(ATTR_WAITFORVOICEDONE), END
};

static const short ceiling_shake[] =
{
    SOUND(CEILING_ROCK, 0, ATTR_START), END,
    SOUND(CEILING_ROCK, 1, ATTR_START), END,
    CAMERA(ATTR_SHAKE), 20, 10, END
};

static const short ceiling_flight[] =
{
    SOUND(CEILING_ROCK, 0, ATTR_STOP), END,
    SOUND(CEILING_ROCK, 1, ATTR_STOP), END,
    SOUND(CEILING_ROCK, 3, ATTR_START), END,
    CAMERA(ATTR_SHAKE), 20, 100, END
};

static const short ceiling_chute[] = { OBJ(CEILING_CHUNK), ATTR(ATTR_HIDE), END, SOUND(CEILING_RUSH, 0, ATTR_START), END };
static const short ceiling_end[] = { TIMER(15), CALL(CEILING_FLOOD), DONE };

/* Event -5: the flood. Event 6 never shows the water's terrain group, which
 * event 2 hides. Turel turns beside the falling water (SETPIECE 1), staggers
 * (his row 2) and cowers (row 0). For the last shot he goes to the marker of
 * his death clip and swims (SETPIECE 2).
 *
 * The water's height is a world height, and the game moves a unit in the
 * world at a load. The flood starts at the height of event 6's marker, which
 * moves with the unit. */
enum
{
    FLOOD_TUREL, FLOOD_TURN, FLOOD_OPEN, FLOOD_DROWN, FLOOD_FALL_CAMERA, FLOOD_FALL_TARGET, FLOOD_CAMERA, FLOOD_TARGET, FLOOD_WATER_TREE,
    FLOOD_AREA, FLOOD_MARKER, FLOOD_DEATH_CAMERA, FLOOD_DEATH_TARGET, FLOOD_RUSH, FLOOD_REWARD
};

static const short flood[] =
{
    DO,
    TUREL_TO(FLOOD_TUREL, FLOOD_TURN),
    OBJ(FLOOD_TUREL), ATTR(ATTR_SETPIECE), NUM(1), SET,
    CAMERA_PATH(FLOOD_FALL_CAMERA), CAMERA_TARGET(FLOOD_FALL_TARGET), CAMERA_START,
    OBJ(FLOOD_WATER_TREE), ATTR(ATTR_UNHIDE), END,
    OBJ(FLOOD_AREA), ATTR(ATTR_WATERLEVEL), OBJ(FLOOD_MARKER), ATTR(ATTR_POSITION), ATTR(ATTR_Z), SET,
    OBJ(FLOOD_WATER_TREE), ATTR(ATTR_WATERMOVEZ), WATER_TOP, FLOOD_TICKS, END,
    SOUND(FLOOD_RUSH, 1, ATTR_START), END,
    TIMER(FALL_TICKS),
    TUREL_TO(FLOOD_TUREL, FLOOD_OPEN),
    CAMERA_PATH(FLOOD_CAMERA), CAMERA_TARGET(FLOOD_TARGET), CAMERA_START,
    ANIMATION(FLOOD_TUREL, 2, ATTR_PLAY),
    TIMER(15),
    ANIMATION(FLOOD_TUREL, 0, ATTR_PLAYLOOP),
    TIMER(RISE_TICKS - 15),
    TUREL_TO(FLOOD_TUREL, FLOOD_DROWN),
    OBJ(FLOOD_TUREL), ATTR(ATTR_SETPIECE), NUM(2), SET,
    CAMERA_PATH(FLOOD_DEATH_CAMERA), CAMERA_TARGET(FLOOD_DEATH_TARGET), CAMERA_START,
    SOUND(FLOOD_RUSH, 0, ATTR_SET_VOLUME), -60, SWIM_TICKS, END,
    SOUND(FLOOD_RUSH, 1, ATTR_SET_VOLUME), -60, SWIM_TICKS, END,
    TIMER(SWIM_TICKS),
    CALL(FLOOD_REWARD),
    DONE
};

/* Event -6: the reward. The water from the ceiling stops, and Turel falls and
 * sinks (SETPIECE 0). When he is a corpse on the floor, his souls leave him,
 * as Dumah's leave his burnt body. From there the scene is Dumah's (nighta4
 * event -1 from statement 145), with the souls, the cameras and the sounds
 * here. His body goes at the cut to the circling souls, as Rahab's does
 * (aluka6 event -1). The Elder God speaks (VOICE_REWARD) under the last
 * shots, and the last one holds until he ends. Then the fight is over: event
 * 1's variable 0 is 2, which opens the gates (open_gate). */
enum
{
    REWARD_ORBIT_CAMERA, REWARD_ORBIT_TARGET, REWARD_DASH_CAMERA, REWARD_DASH_TARGET, REWARD_WIDE_CAMERA, REWARD_HIGH_CAMERA, REWARD_SOUL,
    REWARD_BLAST = REWARD_SOUL + SOULS, REWARD_FLASH, REWARD_HOST, REWARD_SOUNDS, REWARD_RUSH, REWARD_TUREL,
    REWARD_CHUTE, REWARD_FIGHT,
    SCENE_OBJECTS       /* the most of one event (this one) */
};

static const Part dumah_parts[] =
{
    { EVENT_ID_INSTANCE, "walsoul", 1, REWARD_SOUL, 0 }, { EVENT_ID_INSTANCE, "walsoul", 2, REWARD_SOUL + 1, 0 },
    { EVENT_ID_INSTANCE, "walsoul", 3, REWARD_SOUL + 2, 0 }, { EVENT_ID_INSTANCE, "walsoul", 4, REWARD_SOUL + 3, 0 },
    { EVENT_ID_INSTANCE, "comblst", 1, REWARD_BLAST, 0 }, { EVENT_ID_INSTANCE, "comblst", 2, REWARD_FLASH, 0 },
    { EVENT_ID_INSTANCE, "boshost", 0, REWARD_HOST, 0 }, { EVENT_ID_INSTANCE, NULL, 0, REWARD_SOUNDS, 0 },
    { EVENT_ID_INSTANCE, "campath", 36, REWARD_ORBIT_CAMERA, 0 }, { EVENT_ID_INSTANCE, "campath", 37, REWARD_ORBIT_TARGET, 0 },
    { EVENT_ID_INSTANCE, "campath", 38, REWARD_DASH_CAMERA, 0 }, { EVENT_ID_INSTANCE, "campath", 39, REWARD_DASH_TARGET, 0 }
};

static const short reward_sink[] =
{
    DO,
    SOUND(REWARD_RUSH, 0, ATTR_STOP), END,
    SOUND(REWARD_RUSH, 1, ATTR_STOP), END,
    OBJ(REWARD_CHUTE), ATTR(ATTR_HIDE), END,
    OBJ(REWARD_TUREL), ATTR(ATTR_SETPIECE), NUM(0), SET,
    TIMER(SINK_TICKS + CORPSE_TICKS)
};

static const short reward_body[] = { OBJ(REWARD_TUREL), ATTR(ATTR_DESTROY), NUM(1), SET };
static const short reward_voice[] = { VOICE(VOICE_REWARD) };

/* two last shots, the amplified projectile, and the end as Rahab's scene has it (aluka6).
 * The second "solved" flag ends his theme. */
static const short reward_end[] =
{
    CAMERA_ON_RAZIEL(REWARD_WIDE_CAMERA),
    TIMER(WIDE_TICKS),
    CAMERA_ON_RAZIEL(REWARD_HIGH_CAMERA),
    TIMER(HIGH_TICKS),
    GAME, ATTR(ATTR_WAITFORVOICEDONE), END,
    PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(8), SET,
    GAME, ATTR(ATTR_SETMUSICMODIFIER), NUM(13), SET,
    CAMERA(ATTR_SMOOTH), NUM(0), SET,
    CAMERA(ATTR_RESTOREMODE), END,
    TIMER(10),
    GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END,
    GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END,
    PLAYER, ATTR(ATTR_STARTCONTROL), END,
    VARIABLE(REWARD_FIGHT, 0), NUM(2), SET,
    DONE
};

/* the reward scene, with the blocks of nighta4's event -1 */
static const Piece reward[] =
{
    /* the souls leave */
    { OWN(reward_sink), 145, ATTR_PAD_SHOCK, 180, ATTR_TIMER },
    /* they circle over the pit and dash to Raziel, who takes the power */
    { OWN(reward_body), 182, ATTR_SMOOTH, 238, ATTR_PLAYLOOP },
    { OWN(reward_voice), 239, ATTR_TIMER, 239, ATTR_TIMER },
    { NO_OWN, 243, ATTR_ANIMATION, 253, ATTR_TIMER },
    { OWN(reward_end), 0, 0, 0, 0 }
};

/* Event -4: event 6's statements from the first after its camera to the timer
 * after the chute, with the ceiling's camera of this scene */
static const Piece ceiling_pieces[] =
{
    { OWN(ceiling_start), 7, ATTR_HIDE, 16, ATTR_TIMER },
    /* the ceiling's camera */
    { NO_OWN, 17, ATTR_CAMERA, 21, ATTR_TIMER },
    /* the chunks' shake and flight */
    { OWN(ceiling_shake), 22, ATTR_PLAYTO, 37, ATTR_TIMER },
    { OWN(ceiling_flight), 38, ATTR_PLAYTO, 51, ATTR_HIDE },
    /* the water chute */
    { OWN(ceiling_chute), 52, ATTR_UNHIDE, 53, ATTR_TIMER },
    { OWN(ceiling_end), 0, 0, 0, 0 }
};

/* Event -4's action: 1, or 0 for an event 6 that is not as expected */
static int ceiling_scene(Drm *d, long ev, long disc, const int *index)
{
    static const short water[] = { 1, ANY, ATTR(ATTR_WATERMOVEZ) };     /* event 6 is the flood */
    int n = 0, objects = g16(d, disc + E_NUMOBJECTS), cameras = 0, i, ok;
    short *w = (d->body[disc + E_NUMACTIONS] == 1) ? script_words(d, ptr(d, ptr(d, disc + E_ACTIONS)), &n) : NULL;
    int *discIndex = (int *)malloc((size_t)objects * sizeof(int));

    ok = (w != NULL) && (discIndex != NULL) && objects_fit(w, n, objects) && (find_statement(w, n, 0, water, COUNT(water)) >= 0);

    for (i = 0; (i < objects) && ok; i++)
    {
        long object = ptr(d, ptr(d, disc + E_OBJECTS) + i * 4), id = g32(d, object + O_ID);

        discIndex[i] = event_object(d, ev, g16(d, object), g16(d, object + O_NUMBER), g32(d, object + O_UNIT), id);

        if ((g16(d, object) == EVENT_ID_INSTANCE) && ((id == CEILING_CAMERA_ID) || (id == CEILING_TARGET_ID)))
        {
            discIndex[i] = index[(id == CEILING_CAMERA_ID) ? CEILING_CAMERA : CEILING_TARGET];
            cameras++;
        }
    }

    if (ok)
    {
        copy_words(w, w, n, discIndex);
        ok = (cameras == 2) && add_pieces(d, ev, w, n, ceiling_pieces, COUNT(ceiling_pieces), index);
    }

    free(discIndex);
    free(w);

    return ok && !d->bad;
}

/* One more action for a gate's event (4, then 3): its debug-key action with
 * no key. The condition that stays is event 1's variable 0 (2, then 3), and
 * the action opens the gate and adds 1 to it. GAME .KEYPAD 144 is never
 * true, because the game clears those two bits when both are set
 * (EVENT.c). 1, or 0 for an event with no such action. */
static int open_gate(Drm *d, long ev)
{
    static const short key[] = { GAME, ATTR(ATTR_KEYPAD) };
    int actions = d->body[ev + E_NUMACTIONS], i, n = 0, m = 0, at, ok = 0;

    for (i = 0; (i < actions) && !ok; i++)
    {
        long condition = ptr(d, ptr(d, ev + E_CONDITIONS) + i * 4), action = ptr(d, ptr(d, ev + E_ACTIONS) + i * 4);
        short *w = (condition != 0) ? script_words(d, condition, &n) : NULL;
        short *body = ((w != NULL) && (action != 0)) ? script_words(d, action, &m) : NULL;

        if ((body != NULL) && ((at = find_statement(w, n, 0, key, COUNT(key))) >= 0))
        {
            int end = statement_end(w, n, at);

            memmove(w + at, w + end, (size_t)(n - end) * sizeof(short));
            add_action(d, ev, w, n - (end - at), body, m, NULL);
            ok = 1;
        }

        free(body);
        free(w);
    }

    return ok && !d->bad;
}

/* The words of the script `code` with `more` before the last word, which ends the
 * script. Returns malloc'd words and their count in `n`, or NULL. */
static short *with_words(Drm *d, long code, const short *more, int count, int *n)
{
    short *w = script_words(d, code, n), *out;

    if ((w == NULL) || (*n < 1) || ((out = (short *)realloc(w, (size_t)(*n + count) * sizeof(short))) == NULL))
    {
        free(w);
        return NULL;
    }

    *n = replace_words(out, *n, *n - 1, *n - 1, more, count);

    return out;
}

/* Events 2 and 1 run at each load of the unit. Event 2 hides the water and
 * the broken ceiling, and event 1 puts the water level down and sets the
 * fight's variable to 1. After the flood (event 8's variable 4) they must
 * not: a save has the trees and the water as the flood left them. Event 1
 * gets a second action for that case, which sets the camera as the first
 * one does. 1, or 0 for an event that is not as expected. */
static int keep_flood(Drm *d, long ev, long unit, int camera)
{
    enum { VALUE = 6 };     /* the word of `test` that has the variable's value */
    static const short first[] = { GAME, ATTR(ATTR_CAMERA) };
    static const short area[] = { 1, ANY, ATTR(ATTR_WATERLEVEL) };
    static const short start[] = { DO }, done[] = { DONE };
    long condition = ptr(d, ptr(d, ev + E_CONDITIONS)), action = ptr(d, ptr(d, ev + E_ACTIONS));
    short test[] = { VARIABLE(0, 4), NUM(0), AND };
    short *before, *after = NULL, *body = NULL, *scene = NULL;
    int n = 0, m = 0, from, to, ok;

    if ((d->body[ev + E_NUMACTIONS] != 1) || (condition == 0) || (action == 0))
    {
        return 0;
    }

    test[1] = (short)event_object(d, ev, EVENT_ID_EVENT, 8, unit, 0);
    before = with_words(d, condition, test, COUNT(test), &n);
    ok = (before != NULL);

    if (ok && camera)
    {
        test[VALUE] = 1;

        /* the statements from the first camera one to the water level's */
        ok = ((after = with_words(d, condition, test, COUNT(test), &n)) != NULL) &&
            ((body = script_words(d, action, &m)) != NULL) &&
            ((from = find_statement(body, m, 0, first, COUNT(first))) >= 0) &&
            ((to = find_statement(body, m, from, area, COUNT(area))) >= 0) &&
            ((scene = (short *)malloc((size_t)(to - from + COUNT(start) + COUNT(done)) * sizeof(short))) != NULL);

        if (ok)
        {
            memcpy(scene, start, sizeof(start));
            memcpy(scene + COUNT(start), body + from, (size_t)(to - from) * sizeof(short));
            memcpy(scene + COUNT(start) + to - from, done, sizeof(done));
            add_action(d, ev, after, n, scene, to - from + COUNT(start) + COUNT(done), NULL);
        }
    }

    if (ok)
    {
        set_script(d, ev, E_CONDITIONS, 0, before, n);
    }

    free(scene);
    free(body);
    free(after);
    free(before);

    return ok && !d->bad;
}

/* the path of Dumah's souls (`dumah`) over this pit: 1, or 0 for a path that
 * is not as expected */
static int soul_path(Drm *dumah, PathKey *key)
{
    static const short start[3] = { SOUL_START };
    long ledge = find_intro(dumah, "marker", 3), path = intro_path(dumah, "walsoul", 1), keys = (path != 0) ? ptr(dumah, path) : 0;
    int frames = 0, i, a;

    if ((ledge == 0) || (keys == 0) || (g16(dumah, path + 4) != SOUL_KEYS))
    {
        return 0;
    }

    for (i = 0; i < SOUL_KEYS; i++, keys += KEY_SIZE)
    {
        key[i].frames = (short)g16(dumah, keys);

        for (a = 0; a < 3; a++)
        {
            int at = g16(dumah, keys + KEY_AT + a * 2) - g16(dumah, ledge + I_PLACE + a * 2);

            key[i].at[a] = (short)((a < 2) ? circle[a] - (at - nightaCircle[a]) * 6 / 10 : at);
        }

        if (((i == SOUL_KEYS - 2) && (frames != SOUL_WAITS)) || ((i == SOUL_KEYS - 1) && (frames != SOUL_END)) ||
            ((i < SOUL_KEYS - 1) && (key[i].frames < 1)))
        {
            return 0;
        }

        frames += key[i].frames;
    }

    memcpy(key[0].at, start, sizeof(start));
    key[SOUL_KEYS - 1].at[0] = key[SOUL_KEYS - 1].at[1] = 0;
    key[SOUL_KEYS - 1].at[2] = SOUL_HEIGHT;

    return !dumah->bad;
}

/* the donor's first sound marker joins `d` at `at`, with `sfx`: 1, or 0 */
static int add_first_sounds(Drm *d, long id, const short at[3], Donor *donor, Bank *bank, int sfx)
{
    long marker = g32(donor->level, ptr(donor->level, L_SOUNDS + 4) + 4);

    return add_sounds(d, id, at, donor->level, marker, bank, &donor->bank) && bank_has(bank, sfx);
}

int uncut_turel_end(Drm *d, Drm *below, Donor *donor, Bank *bank)
{
    static const struct
    {
        const PathKey *key;
        int count;
    } camera[] =
    {
        /* LINE_CAMERA_ID to HIGH_CAMERA_ID */
        { line_camera, COUNT(line_camera) }, { line_target, COUNT(line_target) }, { hole_camera, COUNT(hole_camera) },
        { hole_target, COUNT(hole_target) }, { fall_camera, COUNT(fall_camera) }, { fall_target, COUNT(fall_target) },
        { death_camera, COUNT(death_camera) }, { death_target, COUNT(death_target) }, { orbit_camera, COUNT(orbit_camera) },
        { orbit_target, COUNT(orbit_target) }, { dash_camera, COUNT(dash_camera) }, { dash_target, COUNT(dash_target) }, { wide_camera, COUNT(wide_camera) },
        { high_camera, COUNT(high_camera) }
    };
    enum { OPEN, BLAST, FLASH, HOLE, TURN, DROWN, GATE, PLACES };
    static const short place[PLACES][3] =
    {
        { OPEN_PLACE }, { BLAST_PLACE }, { 0, 0, FLASH_HEIGHT }, { HOLE_PLACE }, { TURN_PLACE }, { DROWN_PLACE }, { GATE_PLACE }
    };
    long unit = hash_unit(ARENA_UNIT), ledge = intro_of(d, LEDGE_ID);
    long disc = find_event(d, 6), trigger, ceiling, floodEvent, rewardEvent, it, id;
    int index[SCENE_OBJECTS], i, k, n = 0, added;
    short base[3], at[PLACES][3], *w;
    PathKey soul[SOUL_KEYS];

    if ((g32(d, L_UNIT_ID) != unit) || (g32(below, L_UNIT_ID) != hash_unit(TUREL_UNIT)) || !soul_path(donor[DONOR_DUMAH].level, soul))
    {
        return 0;
    }

    for (i = 0; i < 3; i++)
    {
        base[i] = (short)g16(d, ledge + I_PLACE + i * 2);

        for (k = 0; k < PLACES; k++)
        {
            at[k][i] = (short)(base[i] + place[k][i]);
        }
    }

    /* the unit has no sound bank */
    if (!bank_seed(bank, &donor[DONOR_DUMAH].bank) ||
        !add_sounds(d, SOUND_ID, base, donor[DONOR_DUMAH].level, reward_marker(donor[DONOR_DUMAH].level), bank, &donor[DONOR_DUMAH].bank) ||
        !add_first_sounds(d, ROCK_SOUND_ID, at[HOLE], &donor[DONOR_ROCK], bank, ROCK_SFX) ||
        !add_first_sounds(d, RUSH_SOUND_ID, at[HOLE], &donor[DONOR_RUSH], bank, RUSH_SFX) ||
        !add_first_sounds(d, GATE_SOUND_ID, at[GATE], &donor[DONOR_GATE], bank, GATE_SFX) ||
        !open_gate(d, find_event(d, 4)) || !open_gate(d, find_event(d, 3)) ||
        !keep_flood(d, find_event(d, 2), unit, 0) || !keep_flood(d, find_event(d, 1), unit, 1))
    {
        return 0;
    }

    it = g32(d, T(d) + T_NUMINTROS) * INTRO_SIZE;
    it += grow_intros(d, NEW_INTROS);
    add_object_name(d, "walsoul");
    add_object_name(d, "comblst");
    add_object_name(d, "boshost");
    trigger = add_event(d, 8);
    ceiling = add_event(d, -4);
    floodEvent = add_event(d, -5);
    rewardEvent = add_event(d, -6);

    if (d->bad)
    {
        return 0;
    }

    put_intro(d, it, "marker", 10, OPEN_ID, at[OPEN]);
    p16(d, it + I_TURN, OPEN_ROTATION);
    put_intro(d, it += INTRO_SIZE, "marker", 11, DROWN_ID, at[DROWN]);
    p16(d, it + I_TURN, DROWN_ROTATION);
    put_intro(d, it += INTRO_SIZE, "marker", 12, TURN_ID, at[TURN]);
    p16(d, it + I_TURN, OPEN_ROTATION);

    for (k = 0; k < COUNT(camera); k++)
    {
        put_camera(d, it += INTRO_SIZE, 41 + k, LINE_CAMERA_ID + k, base, camera[k].key, camera[k].count);
    }

    put_camera(d, it += INTRO_SIZE, 41 + k, NEAR_CAMERA_ID, base, near_camera, COUNT(near_camera));

    /* Each soul is hidden (0x80), as each walsoul of the disc. A blast ring
     * plays at its prop's place: over the body. */
    for (k = 0; k < SOULS; k++)
    {
        put_path(d, it += INTRO_SIZE, "walsoul", 1 + k, SOUL_ID + k, base, soul, SOUL_KEYS);
        p32(d, it + I_FLAGS, 0x80);
    }

    put_intro(d, it += INTRO_SIZE, "comblst", 1, BLAST_ID, at[BLAST]);
    put_intro(d, it += INTRO_SIZE, "comblst", 2, FLASH_ID, at[FLASH]);
    put_intro(d, it += INTRO_SIZE, "boshost", 0, HOST_ID, base);

    for (k = 0; k < PILLARS; k++)
    {
        index[TRIGGER_PILLAR + k] = event_object(d, trigger, EVENT_ID_TGROUP, PILLAR_TREE + k, unit, 0);
    }

    index[TRIGGER_SELF] = event_object(d, trigger, EVENT_ID_EVENT, 8, unit, 0);
    index[TRIGGER_FIGHT] = event_object(d, trigger, EVENT_ID_EVENT, 1, unit, 0);
    index[TRIGGER_CEILING] = event_object(d, trigger, EVENT_ID_EVENT, -4, unit, 0);
    add_action(d, trigger, trigger_if, COUNT(trigger_if), trigger_do, COUNT(trigger_do), index);

    index[CEILING_LEDGE] = object_by_id(d, ceiling, LEDGE_ID);
    index[CEILING_TUREL] = event_object(d, ceiling, EVENT_ID_INSTANCE, 0, hash_unit(TUREL_UNIT), TUREL_ID);
    index[CEILING_OPEN] = object_by_id(d, ceiling, OPEN_ID);
    index[CEILING_NEAR_CAMERA] = object_by_id(d, ceiling, NEAR_CAMERA_ID);

    for (k = 0; k < 4; k++)     /* LINE_CAMERA_ID to HOLE_TARGET_ID */
    {
        index[CEILING_LINE_CAMERA + k] = object_by_id(d, ceiling, LINE_CAMERA_ID + k);
    }

    index[CEILING_ROCK] = object_by_id(d, ceiling, ROCK_SOUND_ID);
    index[CEILING_RUSH] = object_by_id(d, ceiling, RUSH_SOUND_ID);
    index[CEILING_CHUNK] = event_object(d, ceiling, EVENT_ID_TGROUP, CHUNK_TREE, unit, 0);
    index[CEILING_FLOOD] = event_object(d, ceiling, EVENT_ID_EVENT, -5, unit, 0);

    if (!ceiling_scene(d, ceiling, disc, index))
    {
        return 0;
    }

    index[FLOOD_TUREL] = event_object(d, floodEvent, EVENT_ID_INSTANCE, 0, hash_unit(TUREL_UNIT), TUREL_ID);
    index[FLOOD_TURN] = object_by_id(d, floodEvent, TURN_ID);
    index[FLOOD_OPEN] = object_by_id(d, floodEvent, OPEN_ID);
    index[FLOOD_DROWN] = object_by_id(d, floodEvent, DROWN_ID);
    index[FLOOD_FALL_CAMERA] = object_by_id(d, floodEvent, FALL_CAMERA_ID);
    index[FLOOD_FALL_TARGET] = object_by_id(d, floodEvent, FALL_TARGET_ID);
    index[FLOOD_RUSH] = object_by_id(d, floodEvent, RUSH_SOUND_ID);
    index[FLOOD_CAMERA] = object_by_id(d, floodEvent, FLOOD_CAMERA_ID);
    index[FLOOD_TARGET] = object_by_id(d, floodEvent, FLOOD_TARGET_ID);
    index[FLOOD_WATER_TREE] = event_object(d, floodEvent, EVENT_ID_TGROUP, WATER_TREE, unit, 0);
    index[FLOOD_AREA] = event_object(d, floodEvent, EVENT_ID_AREA, 0, unit, 0);
    index[FLOOD_MARKER] = object_by_id(d, floodEvent, WATER_MARKER_ID);
    index[FLOOD_DEATH_CAMERA] = object_by_id(d, floodEvent, DEATH_CAMERA_ID);
    index[FLOOD_DEATH_TARGET] = object_by_id(d, floodEvent, DEATH_TARGET_ID);
    index[FLOOD_REWARD] = event_object(d, floodEvent, EVENT_ID_EVENT, -6, unit, 0);
    add_action(d, floodEvent, NULL, 0, flood, COUNT(flood), index);

    index[REWARD_TUREL] = event_object(d, rewardEvent, EVENT_ID_INSTANCE, 0, hash_unit(TUREL_UNIT), TUREL_ID);
    index[REWARD_CHUTE] = event_object(d, rewardEvent, EVENT_ID_TGROUP, CHUTE_TREE, unit, 0);

    for (id = ORBIT_CAMERA_ID; id <= RUSH_SOUND_ID; id++)   /* REWARD_ORBIT_CAMERA to REWARD_RUSH */
    {
        index[REWARD_ORBIT_CAMERA + id - ORBIT_CAMERA_ID] = object_by_id(d, rewardEvent, id);
    }

    index[REWARD_FIGHT] = event_object(d, rewardEvent, EVENT_ID_EVENT, 1, unit, 0);
    w = disc_words(donor[DONOR_DUMAH].level, -1, E_ACTIONS, 0, dumah_parts, COUNT(dumah_parts), index, &n);
    added = add_pieces(d, rewardEvent, w, n, reward, COUNT(reward), index);
    free(w);

    return added && !d->bad;
}
