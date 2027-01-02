/*
 * -uncut: what the scripts of the original ending (uncut_ending.h) cannot do themselves. They ask for it with <object> .DESTROY
 * and a number.
 *
 *  - Raziel leaps, flies and glides. An object of the room goes along the way, and he is where it is. This is done
 *    in each frame after all objects have moved, so he is drawn exactly there.
 *  - He climbs over an edge with his own clips. The game would push him up to the floor at once.
 *  - He goes from a room to one that no doorway leads to. Nothing stops for it, and no sound ends.
 *  - A vampire goes to pieces as from the Sound Glyph.
 *
 * All of it ends when he is in no room of the ending.
 * Fixups call in from EVENT.c and MONAPI_ProcessGenerator (MONAPI.c). Also called from qol.c and load_hooks.c.
 */
#include <string.h>

#include "common.h"
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/LIST.h"
#include "Game/LOAD3D.h"
#include "Game/MATH3D.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/RAZIEL/RAZLIB.h"
#include "Game/STREAM.h"

#include "port_options.h"
#include "uncut_ending.h"
#include "uncut_ending_play.h"
#include "uncut_view_room.h"

extern int ControlFlag, PhysicsMode;        /* RAZIEL.c */
extern short gEndGameNow;                   /* MAIN.c */

int port_scene_is_skipped(void);            /* cutscene_hooks.c */

static struct
{
    int carrier;                /* the UniqueID of the object that carries him, or 0 */
    int from, by;               /* his turn when it took him, and how far he turns, of 4096 */
    long turned;                /* the time since then, 4096 a tick */
    int hidden, dark;
} state;

/* --- the rooms --- */

static int is_ours(long unit)
{
    static char *const room[] = { ENDING_BRIDGE, ENDING_LAKE };
    int i;

    for (i = 0; (i < COUNT(room)) && (LOAD_HashUnit(room[i]) != unit); i++)
    {
    }

    return i < COUNT(room);
}

/* The next room comes into memory while this one is seen, as from a doorway. So the game leaves out the Raziel of its start.
 * Its portal is at no place (STREAM_ConnectStream) */
static void load_next(char *room)
{
    static StreamUnitPortal portal;

    portal.streamID = LOAD_HashUnit(room);
    STREAM_LoadLevel(room, &portal, 0);
}

/* the path of the scene's first camera, or what it looks at */
static MultiSpline *first_path(int target)
{
    const long unit = gameTrackerX.StreamUnitID;
    const Intro *camera = INSTANCE_FindIntro(unit, ((unit == LOAD_HashUnit(ENDING_LAKE)) ? ENDING_LAKE_CAMERA : ENDING_BRIDGE_CAMERA) + target);

    return (camera != NULL) ? camera->multiSpline : NULL;
}

/* His first frame in a room of the ending. The script cuts to its camera one frame later, and the path before is gone with its room */
static void comes_in(void)
{
    theCamera.data.Cinematic.posSpline = first_path(0);
    theCamera.data.Cinematic.targetSpline = first_path(1);
}

/* So much light has the room round him, of 255 */
static int light_here(const Terrain *terrain)
{
    enum { REACH = 2000 };
    const Position *him = &gameTrackerX.playerInstance->position;
    long sum = 0;
    int corners = 1, i;

    for (i = 0; i < terrain->numVertices; i++)
    {
        const TVertex *corner = &terrain->vertexList[i];

        if (MATH3D_LengthXYZ(corner->vertex.x - him->x, corner->vertex.y - him->y, corner->vertex.z - him->z) < REACH)
        {
            sum += MAX(corner->r0, MAX(corner->g0, corner->b0));
            corners++;
        }
    }

    return (int)MAX(sum / corners, 1);
}

/* More light in his room, for the camera: most pipes are black. The room goes with the jump */
static void light_room(void)
{
    enum { ENOUGH = 58, MOST = 300 };
    const Terrain *terrain = gameTrackerX.level->terrain;
    const int percent = MIN(MAX(100 * ENOUGH / light_here(terrain), 100), MOST);
    int i;

    for (i = 0; i < terrain->numVertices; i++)
    {
        TVertex *corner = &terrain->vertexList[i];
        int light[6] = { corner->r0, corner->g0, corner->b0 };

        view_light(light, percent);
        corner->r0 = (unsigned char)light[0];
        corner->g0 = (unsigned char)light[1];
        corner->b0 = (unsigned char)light[2];
    }
}

/* as from a doorway (SIGNAL_HandleStreamLevel). The game does it at the start of the next frame (STREAM_MoveIntoNewStreamUnit) */
static void go_to(char *room)
{
    strcpy(gameTrackerX.S_baseAreaName, room);
    gameTrackerX.moveRazielToStreamID = LOAD_HashUnit(room);
    gameTrackerX.toSignal = 0;
    gameTrackerX.fromSignal = 0;
    gameTrackerX.SwitchToNewWarpIndex = -1;
    gameTrackerX.SwitchToNewStreamUnit = 1;
}

/* The old room goes at the start of the next frame, and with it all that is there. At a doorway his glyphs have a frame to follow him */
static void take_his_things(void)
{
    Instance *his;

    for (his = gameTrackerX.instanceList->first; his != NULL; his = his->next)
    {
        if (his->parent == gameTrackerX.playerInstance)
        {
            his->currentStreamUnitID = gameTrackerX.moveRazielToStreamID;
        }
    }
}

int port_ending_comes(void)
{
    return port_has_flag("-uncut") && gameTrackerX.SwitchToNewStreamUnit && is_ours(gameTrackerX.moveRazielToStreamID);
}

/* He has the Reaver in the ending, so his health is full, and he drops what he burned the web with. It stays in the old room */
static void take_the_reaver(void)
{
    enum { DROP = 0x800008, AS_IT_IS = 4 };         /* as in razSpectralShift */
    Instance *held = razGetHeldItem();

    if (held != NULL)
    {
        INSTANCE_Post(held, DROP, AS_IT_IS);
    }

    RAZIEL_DebugHealthFillUp();
}

/* The souls of the Lake need more sprites than the game has. FX_Init makes the list new, without these */
static void more_sprites(void)
{
    static FX_PRIM sprite[256];
    int i;

    for (i = 0; i < COUNT(sprite); i++)
    {
        LIST_InsertFunc(&gFXT->freePrimList, &sprite[i].node);
    }
}

/* --- the words of the scripts --- */

static void hang(int hangs)
{
    ControlFlag = hangs ? 0x1101 : 0x1020008;       /* as in StateHandlerHang, without its search for an edge (0x400), and in StateHandlerPuppetShow */
    PhysicsMode = hangs ? 3 : 0;
}

static void carry(const Instance *carrier)
{
    state.carrier = carrier->introUniqueID;
    state.from = gameTrackerX.playerInstance->rotation.z;
    state.by = ((carrier->rotation.z - state.from + 2048) & 4095) - 2048;
    state.turned = 0;
}

static void shatter(Instance *vampire)
{
    enum { SOUND_GLYPH = 0x80003 };

    ((MonsterVars *)vampire->extraData)->soulJuice = 0;
    INSTANCE_Post(vampire, SOUND_GLYPH, 0);
}

int port_ending_script(Instance *instance, long number)
{
    if (!port_has_flag("-uncut") || (number < ENDING_SHATTERS) || (number > ENDING_TO_LAKE))
    {
        return 0;
    }

    if (!ending_made())
    {
        return 1;           /* he goes on where he is */
    }

    switch (number)
    {
    case ENDING_SHATTERS:
        shatter(instance);
        break;
    case ENDING_CARRIES:
        carry(instance);
        break;
    case ENDING_LETS_GO:
        state.carrier = 0;
        break;
    case ENDING_HANGS:
    case ENDING_STANDS:
        hang(number == ENDING_HANGS);
        break;
    case ENDING_LEAVES:
    case ENDING_COMES:
        state.hidden = (number == ENDING_LEAVES);
        break;
    case ENDING_DARK:
    case ENDING_LIT:
        state.dark = (number == ENDING_DARK);
        break;
    case ENDING_NEARS:
        take_the_reaver();
        load_next(ENDING_BRIDGE);
        break;
    case ENDING_LIGHTS:
        light_room();
        break;
    case ENDING_LAKE_NEARS:
        load_next(ENDING_LAKE);
        break;
    case ENDING_TO_BRIDGE:
        go_to(ENDING_BRIDGE);
        break;
    case ENDING_TO_LAKE:
        more_sprites();
        go_to(ENDING_LAKE);
        break;
    }

    return 1;
}

int port_ending_is_dark(void)
{
    return port_has_flag("-uncut") && state.dark;
}

/* --- each frame --- */

static void ride(Instance *him)
{
    enum { TURN_TICKS = 12 };
    const Instance *carrier = INSTANCE_Find(state.carrier);
    const long part = MIN(state.turned / TURN_TICKS, 4096);

    if (carrier == NULL)
    {
        state.carrier = 0;
        return;
    }

    him->position = carrier->position;
    him->oldPos = carrier->position;
    him->zVel = 0;
    him->rotation.z = (short)((state.from + state.by * (part * part / 4096 * (3 * 4096 - 2 * part) / 4096) / 4096) & 4095);
    state.turned += gameTrackerX.timeMult;
}

/* He and what he holds. The Reaver shows its blade again in each frame */
static void hide(Instance *him)
{
    enum { NOT_DRAWN = 0x800 };
    Instance *child;

    for (child = him; child != NULL; child = (child == him) ? him->LinkChild : child->LinkSibling)
    {
        child->flags = state.hidden ? (child->flags | NOT_DRAWN) : (child->flags & ~NOT_DRAWN);
    }
}

void port_ending_frame(void)
{
    static int hidden;
    static long unit;
    Instance *him = gameTrackerX.playerInstance;

    if (!port_has_flag("-uncut"))
    {
        return;
    }

    if (!is_ours(gameTrackerX.StreamUnitID))
    {
        memset(&state, 0, sizeof(state));
    }
    else if (gameTrackerX.StreamUnitID != unit)
    {
        comes_in();
    }

    unit = gameTrackerX.StreamUnitID;

    /* A skipped scene is played out with no picture, and without one no object comes into a room. Nothing comes after this scene */
    if (port_scene_is_skipped() && is_ours(unit))
    {
        gEndGameNow = 1;
    }

    if (port_ending_comes())
    {
        take_his_things();
    }

    if (state.carrier != 0)
    {
        ride(him);
    }

    if (state.hidden || hidden)
    {
        hide(him);
        hidden = state.hidden;
        FX_SetReaverInstance(NULL);     /* its blade is drawn from his matrix, which who is hidden does not have */
    }
}
