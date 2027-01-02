/*
 * -uncut: the blast of a sounding pipe that gets free, while vampires hunt Raziel through the Cathedral. It kills all of them
 * in its room, as the pipes of cathy38 do in the disc's own scene.
 *
 * The room's script has the scene: its cuts, bars, waits and sounds (add_blast in uncut_cathedral_pipes.c). It says in a variable
 * of BLAST_EVENT where it is, and this file does in the same frame what no script can:
 *
 *  - It answers if there is a scene. There is none before the hunt, and none for the last of the nine webs, which starts the
 *    organ. When Raziel is in another room, his hunters die without a scene.
 *  - In the frame of its answer BLAST_GOES, the game's own loop brings back those who wait for their return
 *    (port_last_rush_returns). Then dust blows out of the pipe.
 *  - The camera of the game follows the hunter who is nearest to the pipe. It looks for a free view first. It does not
 *    follow him, but a stand-in at his place: his body goes away after a second. Then the stand-in goes up with his soul. It has no
 *    end of its own: the camera just follows Raziel again, also after a skip.
 *  - He cries and dies, and a moment later all others. In one frame their pieces are more than the effects have places for.
 *
 * Called from uncut_last_rush.c.
 */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/COLLIDE.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/MATH3D.h"
#include "Game/OBTABLE.h"
#include "Game/SAVEINFO.h"
#include "Game/SIGNAL.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "event_variable.h"
#include "uncut_last_rush.h"
#include "uncut_reaver.h"
#include "uncut_spirit.h"

#include "../hasm/hasm_bsp.h"
#include "uncut_cathedral.h"
#include "uncut_pipes.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

int port_game_ticks(long *accumulator);     /* gpu_hooks.c */

long port_pipe_unit(int i, int *variable)
{
    return hash_unit(cathedral_web(i, variable));
}

int port_pipe_opened(int i)
{
    int variable;
    const long unit = port_pipe_unit(i, &variable);

    return port_event_variable(unit, CATHEDRAL_EVENT, variable) != 0;
}

/* --- what the hunt asks --- */

int port_pipe_blast_state(long unit)
{
    const int first = port_event_variable(unit, BLAST_EVENT, 0), second = port_event_variable(unit, BLAST_EVENT, 1);

    return MAX(first, second);
}

int port_pipes_clear(long unit)
{
    int i, variable, webs = 0, opened = 0;

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        if (port_pipe_unit(i, &variable) == unit)
        {
            webs++;
            opened += port_pipe_opened(i);
        }
    }

    return (webs > 0) && (opened == webs);
}

static unsigned long killed_at;     /* the time of the last blast, or 0 */

int port_pipe_blast_rises(void)
{
    enum { SOULS_LEAVE = 3000 };    /* milliseconds. A death by sound takes 1,000 of them */

    return (killed_at != 0) && (gameTrackerX.currentMaterialTime - killed_at < SOULS_LEAVE);
}

/* --- the hunters --- */

static int is_in(const Instance *him, long unit)
{
    return port_last_rush_is_hunter(him->introUniqueID) && (him->currentStreamUnitID == unit) && port_last_rush_lives(him);
}

static void kill_all(long unit)
{
    Instance *him;

    for (him = gameTrackerX.instanceList->first; him != NULL; him = him->next)
    {
        if (is_in(him, unit))
        {
            port_last_rush_kill(him);
        }
    }

    killed_at = gameTrackerX.currentMaterialTime;
}

/* --- the dust --- */

static Intro *web_of(int i)
{
    int variable;

    return INSTANCE_FindIntro(port_pipe_unit(i, &variable), PIPE_WEB_ID + i);
}

/* a number from -`most` to `most` */
static int about(int most)
{
    return rand() % (2 * most + 1) - most;
}

/* Out of the pipe and down with it, past Raziel. It gets slower, wider and darker */
static void blow_dust(int i)
{
    enum { PUFFS = 3, WIDE = 420, BEFORE_WEB = 200, SPEED = 150, SLOPE = 1150 };
    enum { SIZE_OF_ONE = 95, LIVES = 40, GROWS = 130, COLOUR = 0x282522 };
    const Intro *web = web_of(i);
    const int out_x = rsin(web->rotation.z), out_y = -rcos(web->rotation.z);       /* of 4096 */
    int k;

    for (k = 0; k < PUFFS; k++)
    {
        const int side = about(WIDE), speed = SPEED * (60 + rand() % 60) / 100;
        SVector at, way, slows;

        at.x = (short)(web->position.x + (out_x * BEFORE_WEB - out_y * side) / 4096);
        at.y = (short)(web->position.y + (out_y * BEFORE_WEB + out_x * side) / 4096);
        at.z = (short)(web->position.z + about(WIDE));
        way.x = (short)(out_x * speed / 4096 - out_y * side / WIDE * 14 / 4096);
        way.y = (short)(out_y * speed / 4096 + out_x * side / WIDE * 14 / 4096);
        way.z = (short)(about(12) - speed * SLOPE / 4096);
        slows.x = (short)(-way.x / 70);
        slows.y = (short)(-way.y / 70);
        slows.z = 0;
        FX_Dot(&at, &way, &slows, -GROWS, COLOUR, SIZE_OF_ONE + rand() % SIZE_OF_ONE, LIVES, 0);
    }
}

/* --- the camera --- */

#define CHEST           512     /* over his feet */
#define LEAST_VIEW      1200    /* from nearer one sees no whole vampire */

static Instance stand_in;
static int filmed;              /* the web */
static long star;               /* the UniqueID of the one whom the camera shows */
static int cut_z;               /* his height at the cut, */
static unsigned long cut_at;    /* and its time */
static int most_up;             /* how far the camera can go up with his soul */

int port_pipe_filmed(void)
{
    return (theCamera.focusInstance == &stand_in) ? filmed : -1;
}

static Position beside(const Position *place, int x, int y, int z)
{
    const Position there = { (short)(place->x + x), (short)(place->y + y), (short)(place->z + z) };

    return there;
}

/* A bell or a gate between the two. Raziel and the hunters do not count. The game's own line test leaves most of them out */
static int object_hides(const Position *from, const Position *to)
{
    enum { HIDDEN = 0x800, SMALL = 250, LARGE = 1600 };
    const double x = to->x - from->x, y = to->y - from->y, z = to->z - from->z, size = MAX(x * x + y * y + z * z, 1);
    const Instance *it;

    for (it = gameTrackerX.instanceList->first; it != NULL; it = it->next)
    {
        const Object *object = it->object;
        const Model *model;
        double radius, ax, ay, az, part;

        if ((object == NULL) || (object->modelList == NULL) || (object->numModels <= 0) || (it->matrix == NULL) ||
            (it->flags & HIDDEN) || (it->LinkParent != NULL) || (it == gameTrackerX.playerInstance) ||
            port_last_rush_is_hunter(it->introUniqueID))
        {
            continue;
        }

        model = object->modelList[it->currentModel];

        if (model == NULL)
        {
            continue;
        }

        radius = MIN(sqrt(model->maxRadSq) * it->scale.z / 4096, LARGE);      /* the chain of a lamp is no lamp */

        if (radius < SMALL)
        {
            continue;
        }

        ax = it->position.x - from->x;
        ay = it->position.y - from->y;
        az = it->position.z + radius / 2 - from->z;
        part = (ax * x + ay * y + az * z) / size;

        if ((part > 0.05) && (part < 1.1) &&
            (pow(ax - part * x, 2) + pow(ay - part * y, 2) + pow(az - part * z, 2) < radius * radius * 0.3))
        {
            return 1;
        }
    }

    return 0;
}

static int is_open(const Position *from, const Position *to)
{
    return !port_last_rush_hides(from, to) && !object_hides(from, to);
}

/* Beyond a doorway the game draws the next room from the camera (COLLIDE_CameraWithStreamSignals) */
static int is_through_doorway(const Position *from, const Position *to, long unit)
{
    SVector start = { from->x, from->y, from->z }, end = { to->x, to->y, to->z };
    MultiSignal *signal[8];
    long gate, found = COLLIDE_LineWithSignals(&start, &end, signal, 8, STREAM_GetLevelWithID(unit));

    while ((found > 0) && !SIGNAL_IsStreamSignal(signal[found - 1]->signalList, &gate))
    {
        found--;
    }

    return found > 0;
}

/* where the camera is with these three. `tilt` is in degrees */
static Position eye_of(const Position *chest, int distance, int yaw, int tilt)
{
    Rotation look = { 0 };
    Position eye, base = *chest;

    look.x = (short)(-tilt * 4096 / 360 & 0xFFF);
    look.z = (short)yaw;
    CAMERA_CalcPosition(&eye, &base, &look, (short)distance);

    return eye;
}

/* The camera sees him from his legs to over his head, and there is room round it */
static int is_free_view(const Position *chest, int distance, int yaw, int tilt, long unit)
{
    enum { ROOM = 250, LEGS = -380 };
    const Position eye = eye_of(chest, distance + ROOM, yaw, tilt), legs = beside(chest, 0, 0, LEGS);
    const double far = MAX(hypot(eye.x - chest->x, eye.y - chest->y), 1);
    const int x = (int)((chest->y - eye.y) * ROOM / far), y = (int)((eye.x - chest->x) * ROOM / far);      /* to the side */
    const Position round[] = { eye, beside(&eye, x, y, 0), beside(&eye, -x, -y, 0), beside(&eye, 0, 0, -ROOM), beside(&eye, 0, 0, 200) };
    int i;

    for (i = 0; i < COUNT(round); i++)
    {
        if (!is_open(chest, &round[i]) || ((i < 3) && (!is_open(&legs, &round[i]) || is_through_doorway(chest, &round[i], unit))))
        {
            return 0;
        }
    }

    return 1;
}

#define MOST_UP         1200

/* how far he and the camera can go up */
static int room_over(const Position *chest, const Position *eye, long unit)
{
    enum { HEAD = 500, STEP = 100 };
    int up;

    for (up = 0; up < MOST_UP; up += STEP)
    {
        const Position he = beside(chest, 0, 0, up + HEAD), camera = beside(eye, 0, 0, up + HEAD);

        if (!is_open(chest, &he) || port_last_rush_stops(eye, &camera) || port_last_rush_stops(&he, &camera) ||
            is_through_doorway(&he, &camera, unit))
        {
            break;
        }
    }

    return up;
}

typedef struct
{
    int distance, yaw, tilt;    /* tilt: degrees */
    int up;                     /* how far it can go up */
} View;

/* The first free one from which the camera can follow his soul up, or the one that can best. The whole distance comes before a shorter
 * one, then the disc's tilt, and then the pipe behind him. */
static View find_view(Position *chest, Intro *web, long unit)
{
    enum { DISTANCE = 2000, NO_ROOM = 600, YAWS = 32, ENOUGH = 900 };   /* DISTANCE: April's. Nobody is large enough from retail's 5,000 */
    static const int tilts[] = { 35, 25, 45, 12, 0 };
    const int pipe = MATH3D_AngleFromPosToPos(&web->position, chest);
    View best = { NO_ROOM, pipe, 45, -1 };
    int part, t, k;

    for (part = 10; (part >= 4) && (best.up < 0); part -= 2)
    {
        for (t = 0; t < COUNT(tilts); t++)
        {
            for (k = 0; k < YAWS; k++)          /* to both sides in turn */
            {
                View next = { DISTANCE * part / 10, (pipe + ((k & 1) ? 1 : -1) * (k + 1) / 2 * (4096 / YAWS)) & 0xFFF, tilts[t] };

                if (is_free_view(chest, next.distance, next.yaw, next.tilt, unit))
                {
                    const Position eye = eye_of(chest, next.distance, next.yaw, next.tilt);

                    next.up = room_over(chest, &eye, unit);
                    best = (next.up > best.up) ? next : best;
                }

                if (best.up >= ENOUGH)
                {
                    return best;
                }
            }
        }
    }

    best.up = MAX(best.up, 0);

    return best;
}

/* What the camera and the doorways read of the one whom it follows: a model with segments, and where the second one is */
static void dress_stand_in(void)
{
    static MATRIX segment[2];

    MATH3D_SetUnityMatrix(&segment[0]);
    segment[0].t[0] = stand_in.position.x;
    segment[0].t[1] = stand_in.position.y;
    segment[0].t[2] = stand_in.position.z + CHEST;
    segment[1] = segment[0];
    stand_in.matrix = segment;
    stand_in.object = gameTrackerX.playerInstance->object;
    stand_in.currentModel = gameTrackerX.playerInstance->currentModel;
}

/* The cut to the nearest one whom the camera can see: FILMS, or NOBODY */
static int look_at_one(int i, long unit)
{
    enum { MIDDLE = 250 };      /* of his body, for the middle of the picture */
    Intro *web = web_of(i);
    Instance *him;
    const Instance *best = NULL;
    long least = LONG_MAX;
    View view = { 0 };
    Position chest;

    for (him = gameTrackerX.instanceList->first; him != NULL; him = him->next)
    {
        long far;
        View his;

        if (!is_in(him, unit))
        {
            continue;
        }

        far = MATH3D_DistanceBetweenPositions(&him->position, &web->position);

        if (far >= least)       /* the search for a view takes long, and a bad view only adds to this */
        {
            continue;
        }

        chest = beside(&him->position, 0, 0, CHEST);
        his = find_view(&chest, web, unit);
        far += (his.distance < LEAST_VIEW) ? 100000 : 0;

        if (far < least)
        {
            best = him;
            least = far;
            view = his;
        }
    }

    if (best == NULL)
    {
        return NOBODY;
    }

    most_up = view.up;
    filmed = i;
    star = best->introUniqueID;
    cut_z = best->position.z;
    cut_at = gameTrackerX.currentMaterialTime;
    memset(&stand_in, 0, sizeof(stand_in));
    stand_in.position = stand_in.oldPos = best->position;
    stand_in.currentStreamUnitID = best->currentStreamUnitID;
    dress_stand_in();
    CAMERA_SetSmoothValue(&theCamera, 0);
    CAMERA_SetInstanceFocus(&theCamera, &stand_in);
    theCamera.focusOffset.z = MIDDLE;
    CAMERA_Adjust_distance(&theCamera, view.distance);
    CAMERA_Adjust_tilt(&theCamera, -view.tilt * 4096 / 360 & 0xFFF);
    CAMERA_Adjust_rotation(&theCamera, view.yaw);

    return FILMS;
}

static const Instance *soul_of(long id)
{
    const Instance *soul = gameTrackerX.instanceList->first;

    while ((soul != NULL) && ((soul->object != objectAccess[SOUL_OBJECT].object) || (soul->extraData == NULL) ||
        (((const MonsterVars *)soul->extraData)->soulID != id)))
    {
        soul = soul->next;
    }

    return soul;
}

/* The stand-in is where he is, and then goes up with his soul, half as fast */
static void move_stand_in(void)
{
    const Instance *soul = soul_of(star), *him = INSTANCE_Find(star);

    stand_in.oldPos = stand_in.position;

    if (soul != NULL)
    {
        const int up = MIN((soul->position.z - cut_z) / 2, most_up);

        stand_in.position = beside(&soul->position, 0, 0, MAX(cut_z + up, stand_in.position.z) - soul->position.z);
    }
    else if (him != NULL)
    {
        stand_in.position = him->position;
    }

    dress_stand_in();
}

/* The scene ends soon after his soul leaves the picture. It can be there longer under a high ceiling */
static int soul_has_left(void)
{
    enum { LONGEST = 3030, TAIL = 270 };        /* milliseconds */
    static unsigned long seen_at;
    const unsigned long now = gameTrackerX.currentMaterialTime;
    const Instance *soul = soul_of(star);

    if ((soul == NULL) || hasm_sphere_in_view(&soul->position, 100, &theCamera.core))
    {
        seen_at = now;
    }

    return (now - seen_at > TAIL) || (now - cut_at > LONGEST);
}

/* --- the scene --- */

static int last_step;           /* of the scene that plays */

/* A web is gone, and its script waits */
static int answer(long unit)
{
    const Instance *raziel = gameTrackerX.playerInstance;
    int i, opened = 0;

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        opened += port_pipe_opened(i);
    }

    if (!port_last_rush_is_on() || (opened == CATHEDRAL_WEBS))
    {
        return NO_BLAST;
    }

    if (!port_uncut_in_material() || (GlobalSave->flags & 1))      /* not now: a spirit sees no hunters, and the other is a scene's bars */
    {
        return BLAST_ASKS;
    }

    if (raziel->currentStreamUnitID != unit)
    {
        kill_all(unit);
        return NO_BLAST;
    }

    return BLAST_GOES;
}

static void play_step(int i, long unit, short *step)
{
    static long clock;
    int ticks;

    if (*step == BLOWS)
    {
        for (ticks = port_game_ticks(&clock); ticks > 0; ticks--)
        {
            blow_dust(i);
        }
    }

    if ((*step == ALL_DIE) && (last_step == ALL_DIE) && soul_has_left())
    {
        *step = ENDS;
    }

    if (*step == last_step)
    {
        return;
    }

    if (*step == LOOKS)
    {
        *step = (short)look_at_one(i, unit);
    }
    else if (*step == HE_DIES)
    {
        Instance *him = INSTANCE_Find(star);

        if ((him != NULL) && port_last_rush_lives(him))
        {
            SOUND_StartInstanceSound(&him->soundInstanceTbl[0]);        /* his cry, as in the disc's scene */
            port_last_rush_kill(him);
            killed_at = gameTrackerX.currentMaterialTime;
        }
    }
    else if (*step == ALL_DIE)
    {
        kill_all(unit);
    }

    last_step = *step;
}

void port_pipe_blast_frame(void)
{
    int i, variable;

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        const long unit = port_pipe_unit(i, &variable);
        Event *blast = port_find_event(STREAM_GetLevelWithID(unit), BLAST_EVENT);

        if (blast == NULL)
        {
            continue;
        }

        /* one scene at a time */
        if ((blast->eventVariables[variable] == BLAST_ASKS) && (blast->eventVariables[1 - variable] < BLAST_GOES))
        {
            blast->eventVariables[variable] = (short)answer(unit);
        }

        if (blast->eventVariables[variable] == BLAST_PLAYS)
        {
            play_step(i, unit, &blast->eventVariables[STEP_AT]);
        }
    }

    if (port_pipe_filmed() >= 0)
    {
        move_stand_in();
    }
}
