/*
 * -uncut: one hears the sounding pipes of the Silenced Cathedral from the rooms beside theirs, so that they lead the way.
 *
 *  - The game knows only the straight line to a sound, and the Cathedral's rooms wind round each other. So this finds the
 *    shortest way through the doorways of the rooms in memory. It puts the pipe's marker (SFXMkr) beside Raziel, in the
 *    direction of the first doorway, and as far away as the way is long.
 *  - A pipe with a web is loud from far away, and the nearest one stands out. A free one is soft outside of its room.
 *  - It is softer under a spoken line, and it never jumps.
 *  - A pipe that lost its sound gets it back. A marker whose room just loaded takes no start, and the game does not
 *    start a loop again that found no voice (SOUND.c).
 *
 * The distance is to the one whom the camera follows, or to the camera in a scene, as in SOUND_Play3dSound.
 * Called from GAMELOOP_Process in GAMELOOP.c (fixup). What a pipe does is in its room's script (uncut_cathedral_pipes.c).
 */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "Game/VOICEXA.h"
#include "event_variable.h"
#include "port_options.h"

#include "uncut_cathedral.h"
#include "uncut_pipes.h"

#include <math.h>
#include <string.h>

SFXMkr *EVENT_ResolveSFXMarker(StreamUnit *stream, EventInstanceObject *instanceObject);      /* EVENT.c */

#define WAY_REACH       22000   /* a pipe is silent from here on. PIPE_REACH is the same at its marker */
#define DOORWAYS        128
#define NO_WAY          1e9

typedef struct
{
    const StreamUnitPortal *portal;
    long from, to;              /* rooms */
    double at[3];               /* where one goes through it */
    double way;                 /* from the listener to there */
    int first, second;          /* the first two doorways of this way. -1: there is no second one */
    int done;
} Doorway;

static Doorway doorway[DOORWAYS];
static int doorways;

static double length(double x, double y, double z)
{
    return sqrt(x * x + y * y + z * z);
}

static double distance(const double a[3], const double b[3])
{
    return length(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}

/* the place of the doorway that is nearest to `from`, not at its edge */
static void nearest_place(const StreamUnitPortal *portal, const double from[3], double at[3])
{
    const short *low = &portal->minx, *high = &portal->maxx;
    int k;

    for (k = 0; k < 3; k++)
    {
        const double middle = (low[k] + high[k]) / 2.0, half = (high[k] - low[k]) * 0.4;

        at[k] = MAX(middle - half, MIN(from[k], middle + half));
    }
}

static void list_doorways(void)
{
    int u, k;

    doorways = 0;

    for (u = 0; u < 16; u++)
    {
        const StreamUnit *unit = &StreamTracker.StreamList[u];
        const long *count = (unit->used == 2) ? (const long *)unit->level->terrain->StreamUnits : NULL;
        const StreamUnitPortal *portal = (const StreamUnitPortal *)(count + 1);

        for (k = 0; (count != NULL) && (k < *count) && (doorways < DOORWAYS); k++)
        {
            if ((portal[k].streamID != unit->StreamUnitID) && (STREAM_GetLevelWithID(portal[k].streamID) != NULL))
            {
                doorway[doorways++] = (Doorway){ &portal[k], unit->StreamUnitID, portal[k].streamID, { 0 }, NO_WAY, -1, -1, 0 };
            }
        }
    }
}

/* the ways from `me` in the room `here` to all doorways */
static void find_ways(const double me[3], long here)
{
    int best, i;

    list_doorways();

    for (i = 0; i < doorways; i++)
    {
        if (doorway[i].from == here)
        {
            nearest_place(doorway[i].portal, me, doorway[i].at);
            doorway[i].way = distance(me, doorway[i].at);
            doorway[i].first = i;
        }
    }

    do
    {
        best = -1;

        for (i = 0; i < doorways; i++)
        {
            if (!doorway[i].done && (doorway[i].way < NO_WAY) && ((best < 0) || (doorway[i].way < doorway[best].way)))
            {
                best = i;
            }
        }

        for (i = 0; (best >= 0) && (i < doorways); i++)
        {
            const Doorway *last = &doorway[best];
            double at[3], way;

            if (doorway[i].done || (doorway[i].from != last->to) || (doorway[i].to == last->from))
            {
                continue;
            }

            nearest_place(doorway[i].portal, last->at, at);
            way = last->way + distance(last->at, at);

            if (way < doorway[i].way)
            {
                doorway[i].way = way;
                memcpy(doorway[i].at, at, sizeof(at));
                doorway[i].first = last->first;
                doorway[i].second = (last->first == best) ? i : last->second;
            }
        }

        if (best >= 0)
        {
            doorway[best].done = 1;
        }
    } while (best >= 0);
}

/* `share` of the direction from `me` to `at`, in the plane */
static void add_direction(double to[2], const double me[3], const double at[3], double share)
{
    const double far = length(at[0] - me[0], at[1] - me[1], 0);

    if (far > 1)
    {
        to[0] += share * (at[0] - me[0]) / far;
        to[1] += share * (at[1] - me[1]) / far;
    }
}

/* How long the way to the web is that is at `at` in another room, and where it starts. Near a doorway one hears it from the next one */
static double way_to(const double me[3], long unit, const double at[3], int opened, double to[2])
{
    enum { NEAR_DOORWAY = 1200 };
    const double outside = opened ? 2.5 : 1;    /* the way to its room counts so many times */
    const Doorway *last = NULL, *first, *second;
    double least = NO_WAY, share;
    int i;

    for (i = 0; i < doorways; i++)
    {
        const double way = doorway[i].way * outside + distance(doorway[i].at, at);

        if ((doorway[i].to == unit) && (way < least))
        {
            last = &doorway[i];
            least = way;
        }
    }

    if (last != NULL)
    {
        first = &doorway[last->first];
        second = (last->second >= 0) ? &doorway[last->second] : NULL;
        share = MIN(first->way / NEAR_DOORWAY, 1);
        add_direction(to, me, first->at, share);
        add_direction(to, me, (second != NULL) ? second->at : at, 1 - share);
    }

    return least;
}

static SFXMkr *marker_of(long unit, long id)
{
    EventInstanceObject marker = { .introUniqueID = id };

    return EVENT_ResolveSFXMarker(STREAM_GetStreamUnitWithID(unit), &marker);
}

typedef struct
{
    SFXMkr *marker, *scene;     /* its own, and that of its blast. No marker: its room is not in memory */
    const Intro *web;
    long unit;
    int variable, opened;
    double far;                 /* the way to it now */
    double to[2];               /* and its direction */
    double shown;               /* the way that its marker has. 0 before the first one */
    double shown_to[2];
} Pipe;

static Pipe pipes[CATHEDRAL_WEBS];

/* 1 if one of the rooms is in memory */
static int find_markers(void)
{
    int i, found = 0;

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        Pipe *pipe = &pipes[i];

        pipe->unit = port_pipe_unit(i, &pipe->variable);
        pipe->web = INSTANCE_FindIntro(pipe->unit, PIPE_WEB_ID + i);
        pipe->marker = (pipe->web != NULL) ? marker_of(pipe->unit, PIPE_SOUND_ID + i) : NULL;

        if (pipe->marker == NULL)
        {
            pipe->shown = 0;
            continue;
        }

        pipe->scene = marker_of(pipe->unit, BLAST_ID(i, SCENE_SOUND));
        pipe->opened = port_pipe_opened(i);
        found = 1;
    }

    return found;
}

/* the way and the direction of the pipe with web `i`, from `me` in the room `here` */
static void measure(Pipe *pipe, int i, const double me[3], long here)
{
    enum { IN_SCENE = 1500 };   /* the note of a blast leads the scene, wherever its camera is */
    const double at[3] = { pipe->web->position.x, pipe->web->position.y, pipe->web->position.z };

    pipe->to[0] = pipe->to[1] = 0;

    if (pipe->unit == here)
    {
        pipe->far = distance(me, at);
        add_direction(pipe->to, me, at, 1);
    }
    else
    {
        pipe->far = way_to(me, pipe->unit, at, pipe->opened, pipe->to);
    }

    if (port_pipe_filmed() == i)
    {
        pipe->far = IN_SCENE;
    }

    if (pipe->shown == 0)
    {
        pipe->shown = WAY_REACH;
        pipe->shown_to[0] = pipe->to[0];
        pipe->shown_to[1] = pipe->to[1];
    }
}

/* Each tick the marker goes a part of the way to where it must be */
static void move_marker(Pipe *pipe, const double me[3], int ticks)
{
    enum { MOST = 500 };        /* the volume has 127 steps, and this is 3 of them */
    const double far = MIN(pipe->far, WAY_REACH);
    double size, x = 1, y = 0;      /* a pipe with no way to it has no direction */

    for (; ticks > 0; ticks--)
    {
        pipe->shown += MAX(-MOST, MIN(far - pipe->shown, MOST));
        pipe->shown_to[0] += (pipe->to[0] - pipe->shown_to[0]) * 0.15;
        pipe->shown_to[1] += (pipe->to[1] - pipe->shown_to[1]) * 0.15;
    }

    size = length(pipe->shown_to[0], pipe->shown_to[1], 0);

    if (size > 0.01)
    {
        x = pipe->shown_to[0] / size;
        y = pipe->shown_to[1] / size;
    }

    pipe->marker->pos.x = (short)(me[0] + x * pipe->shown * PIPE_REACH / WAY_REACH);
    pipe->marker->pos.y = (short)(me[1] + y * pipe->shown * PIPE_REACH / WAY_REACH);
    pipe->marker->pos.z = (short)me[2];

    if (pipe->scene != NULL)
    {
        pipe->scene->pos = pipe->marker->pos;
    }
}

/* The sounds that the script started go on. The function starts only those that stopped */
static void keep_sounds(const Pipe *pipe)
{
    const int heard = port_event_variable(pipe->unit, CATHEDRAL_EVENT, HEARD_AT + pipe->variable);

    if (heard == CHOKES)
    {
        SOUND_StartInstanceSound(&pipe->marker->sfxTbl[PIPE_CHOKED]);
        SOUND_StartInstanceSound(&pipe->marker->sfxTbl[PIPE_CHOKED_TOO]);
    }
    else if (heard == CLEAR)
    {
        SOUND_StartInstanceSound(&pipe->marker->sfxTbl[PIPE_CLEAR]);
    }
}

void port_pipe_sound_frame(int ticks)
{
    const Instance *focus = theCamera.focusInstance;
    double me[3], nearest = NO_WAY;
    int i;

    if (!port_has_flag("-uncut") || (ticks == 0) || (focus == NULL) || !find_markers())
    {
        return;
    }

    {
        const Position *ear = ((theCamera.mode == 5) && (gameTrackerX.gameFlags & 0x10)) ? &theCamera.core.position : &focus->position;

        me[0] = ear->x;
        me[1] = ear->y;
        me[2] = ear->z;
    }

    find_ways(me, focus->currentStreamUnitID);

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        if (pipes[i].marker != NULL)
        {
            measure(&pipes[i], i, me, focus->currentStreamUnitID);
            nearest = pipes[i].opened ? nearest : MIN(nearest, pipes[i].far);
        }
    }

    for (i = 0; i < CATHEDRAL_WEBS; i++)
    {
        Pipe *pipe = &pipes[i];

        if (pipe->marker == NULL)
        {
            continue;
        }

        if (!pipe->opened)      /* loud from far away, but the others are further behind the nearest one */
        {
            pipe->far = WAY_REACH * pow(MIN(2 * pipe->far - nearest, WAY_REACH) / WAY_REACH, 1.8);
        }

        if (VOICEXA_IsPlaying())
        {
            pipe->far += WAY_REACH * 0.3;
        }

        move_marker(pipe, me, ticks);
        keep_sounds(pipe);
    }
}
