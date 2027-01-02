/* uncut_ending_play.c: what the scripts of the ending ask for, in the frames of the game. The ride, the jump between two rooms and the
 * sprites of the souls are state that the game reads later, so the test reads it too. */
#include <string.h>

#include "common.h"
#include "../../common/check.h"
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/LIST.h"
#include "Game/LOAD3D.h"
#include "Game/MATH3D.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/STREAM.h"
#include "uncut_ending.h"
#include "uncut_ending_play.h"

enum { NOT_DRAWN = 0x800, DROP = 0x800008, SHATTERS = 0x80003, CARRIER_ID = 77, PIPE_ROOM = 1234, CORNERS = 3, GAME_SPRITES = 256 };

GameTracker gameTrackerX;
Camera theCamera;
FXTracker *gFXT;
short gEndGameNow;
int ControlFlag, PhysicsMode;

static int uncut, rooms_made, skipped;
static Instance raziel, reaver, glyphs, torch, carrier, vampire, *held;
static MonsterVars vampire_vars;
static InstanceList instances;
static Level level;
static Terrain terrain;
static TVertex corner[CORNERS];
static Intro intro[4];
static MultiSpline path[4];
static FXTracker effects;
static FX_PRIM game_sprite[GAME_SPRITES];
static char loaded[16];
static const StreamUnitPortal *loaded_by;
static int full_health, blades_gone, posts;
static struct { Instance *to; int message; intptr_t data; } posted;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
int ending_made(void) { return rooms_made; }
int port_scene_is_skipped(void) { return skipped; }
Instance *INSTANCE_Find(long id) { return (id == carrier.introUniqueID) ? &carrier : NULL; }
Instance *razGetHeldItem(void) { return held; }

Intro *INSTANCE_FindIntro(long unit, long id)
{
    int i;

    CHECK(unit == gameTrackerX.StreamUnitID);

    for (i = 0; (i < COUNT(intro)) && (intro[i].UniqueID != id); i++)
    {
    }

    return (i < COUNT(intro)) ? &intro[i] : NULL;
}

void RAZIEL_DebugHealthFillUp(void) { full_health++; }
void FX_SetReaverInstance(Instance *instance) { CHECK(instance == NULL); blades_gone++; }

void INSTANCE_Post(Instance *to, int message, intptr_t data)
{
    posted.to = to;
    posted.message = message;
    posted.data = data;
    posts++;
}

StreamUnit *STREAM_LoadLevel(char *room, StreamUnitPortal *portal, int next)
{
    (void)next;
    snprintf(loaded, sizeof(loaded), "%s", room);
    loaded_by = portal;

    return NULL;
}

/* he is in the room `unit`. One frame has passed there */
static void begin(const char *name, long unit)
{
    int i;

    scenario = name;
    gameTrackerX = (GameTracker){ 0 };
    theCamera = (Camera){ 0 };
    raziel = (Instance){ .rotation.z = 4000, .LinkChild = &reaver, .currentStreamUnitID = PIPE_ROOM };
    reaver = (Instance){ .parent = &raziel, .next = &glyphs, .currentStreamUnitID = PIPE_ROOM };
    glyphs = (Instance){ .parent = &raziel, .next = &vampire, .currentStreamUnitID = PIPE_ROOM };
    vampire = (Instance){ .extraData = &vampire_vars, .currentStreamUnitID = PIPE_ROOM };
    carrier = (Instance){ .introUniqueID = CARRIER_ID };
    vampire_vars.soulJuice = 100;
    held = NULL;
    full_health = blades_gone = posts = skipped = 0;
    gEndGameNow = 0;
    uncut = rooms_made = 1;
    loaded[0] = '\0';
    instances.first = &reaver;
    gameTrackerX.instanceList = &instances;
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.timeMult = 4096;
    gameTrackerX.level = &level;
    level.terrain = &terrain;
    terrain.vertexList = corner;
    terrain.numVertices = CORNERS;

    for (i = 0; i < CORNERS; i++)
    {
        corner[i] = (TVertex){ .vertex.x = (short)(i * 1500), .r0 = 20, .g0 = 10, .b0 = 5 };
    }

    for (i = 0; i < COUNT(intro); i++)
    {
        intro[i].UniqueID = ((i < 2) ? ENDING_BRIDGE_CAMERA : ENDING_LAKE_CAMERA) + (i & 1);
        intro[i].multiSpline = &path[i];
    }

    gameTrackerX.StreamUnitID = PIPE_ROOM;
    port_ending_frame();                    /* ends what the scenario before left */
    gameTrackerX.StreamUnitID = unit;
    port_ending_frame();
}

static void frames(int count)
{
    while (count-- > 0)
    {
        port_ending_frame();
    }
}

static int sprites(void)
{
    const NodeType *node;
    int count = 0;

    for (node = effects.freePrimList.next; node != NULL; node = node->next)
    {
        count++;
    }

    return count;
}

int main(void)
{
    const long bridge = LOAD_HashUnit(ENDING_BRIDGE), lake = LOAD_HashUnit(ENDING_LAKE);
    int i, number;

    begin("he is where the object is that carries him, and turns as it does, the short way round", bridge);
    carrier.position = (Position){ 100, 200, 300 };
    carrier.rotation.z = 200;
    raziel.zVel = -50;
    CHECK(port_ending_script(&carrier, ENDING_CARRIES) == 1);
    frames(1);
    CHECK((raziel.position.x == 100) && (raziel.oldPos.y == 200) && (raziel.position.z == 300) && (raziel.zVel == 0) && (raziel.rotation.z == 4000));
    frames(6);
    CHECK((raziel.rotation.z > 4040) || (raziel.rotation.z < 60));
    carrier.position.x = 900;
    frames(20);
    CHECK((raziel.position.x == 900) && (raziel.rotation.z == 200));

    scenario = "with 60 frames a second he turns in the same time";
    raziel.rotation.z = 4000;
    port_ending_script(&carrier, ENDING_CARRIES);
    gameTrackerX.timeMult = 2048;
    frames(13);
    CHECK((raziel.rotation.z > 4040) || (raziel.rotation.z < 60));
    frames(14);
    CHECK(raziel.rotation.z == 200);

    scenario = "and back the same way";
    carrier.rotation.z = 4000;
    port_ending_script(&carrier, ENDING_CARRIES);
    frames(13);
    CHECK((raziel.rotation.z > 4010) || (raziel.rotation.z < 190));

    scenario = "nothing carries him any more";
    port_ending_script(&carrier, ENDING_LETS_GO);
    raziel.position.x = 5;
    frames(1);
    CHECK(raziel.position.x == 5);

    scenario = "an object that is not there carries nobody, also when it comes later";
    port_ending_script(&carrier, ENDING_CARRIES);
    carrier.introUniqueID = 0;
    frames(1);
    carrier.introUniqueID = CARRIER_ID;
    frames(1);
    CHECK(raziel.position.x == 5);

    scenario = "he climbs: no floor moves him. Then the scene holds him again";
    port_ending_script(&raziel, ENDING_HANGS);
    CHECK((PhysicsMode == 3) && !(ControlFlag & 0x1000000));
    port_ending_script(&raziel, ENDING_STANDS);
    CHECK((PhysicsMode == 0) && (ControlFlag == 0x1020008));

    scenario = "he and what he holds are not drawn, in each frame, and no blade is drawn from him";
    port_ending_script(&raziel, ENDING_LEAVES);
    frames(1);
    reaver.flags = 0;                       /* the Reaver shows its blade again */
    frames(1);
    CHECK((raziel.flags & NOT_DRAWN) && (reaver.flags & NOT_DRAWN) && (blades_gone == 2));
    port_ending_script(&raziel, ENDING_COMES);
    frames(1);
    CHECK(!(raziel.flags & NOT_DRAWN) && !(reaver.flags & NOT_DRAWN));
    raziel.flags |= NOT_DRAWN;
    frames(1);
    CHECK(raziel.flags & NOT_DRAWN);        /* the game can hide him too */

    scenario = "the Reaver lights no wall";
    port_ending_script(&raziel, ENDING_DARK);
    CHECK(port_ending_is_dark());
    port_ending_script(&raziel, ENDING_LIT);
    CHECK(!port_ending_is_dark());

    scenario = "all of it ends with the ending";
    port_ending_script(&raziel, ENDING_DARK);
    port_ending_script(&carrier, ENDING_CARRIES);
    gameTrackerX.StreamUnitID = PIPE_ROOM;
    raziel.position.x = 6;
    frames(1);
    CHECK(!port_ending_is_dark() && (raziel.position.x == 6));

    scenario = "a vampire goes to pieces as from the Sound Glyph, and the game makes no soul of its own";
    CHECK(port_ending_script(&vampire, ENDING_SHATTERS) == 1);
    CHECK((posted.to == &vampire) && (posted.message == SHATTERS) && (vampire_vars.soulJuice == 0));

    begin("the last web burns: the bridge comes into memory, he has the Reaver, and the pipe gets lighter", PIPE_ROOM);
    held = &torch;
    port_ending_script(&raziel, ENDING_NEARS);
    CHECK(corner[0].r0 == 20);              /* the valve's room stays as it is */
    port_ending_script(&raziel, ENDING_LIGHTS);
    CHECK((strcmp(loaded, ENDING_BRIDGE) == 0) && (loaded_by->streamID == bridge) && (full_health == 1) && (posted.to == &torch) && (posted.message == DROP));
    CHECK((corner[0].r0 > 40) && (corner[0].r0 <= 60) && (corner[0].r0 > corner[0].g0) && (corner[0].g0 > corner[0].b0));

    begin("a room with enough light stays as it is, and empty hands drop nothing", PIPE_ROOM);
    for (i = 0; i < CORNERS; i++)
    {
        corner[i].r0 = 90;
    }
    port_ending_script(&raziel, ENDING_NEARS);
    port_ending_script(&raziel, ENDING_LIGHTS);
    CHECK((corner[0].r0 == 90) && (corner[0].g0 == 10) && (posts == 0));

    scenario = "he goes to the bridge as from a doorway, but for the warp gates, and takes his own things along";
    port_ending_script(&raziel, ENDING_TO_BRIDGE);
    CHECK((gameTrackerX.SwitchToNewStreamUnit == 1) && (gameTrackerX.moveRazielToStreamID == bridge) && (gameTrackerX.SwitchToNewWarpIndex == -1));
    CHECK((strcmp(gameTrackerX.S_baseAreaName, ENDING_BRIDGE) == 0) && port_ending_comes());
    frames(1);
    CHECK((reaver.currentStreamUnitID == bridge) && (glyphs.currentStreamUnitID == bridge) && (vampire.currentStreamUnitID == PIPE_ROOM));

    scenario = "in the first frame there the camera has the paths of the new room, and not those that are gone";
    gameTrackerX.SwitchToNewStreamUnit = 0;
    gameTrackerX.StreamUnitID = bridge;
    frames(1);
    CHECK((theCamera.data.Cinematic.posSpline == &path[0]) && (theCamera.data.Cinematic.targetSpline == &path[1]) && !port_ending_comes());
    theCamera.data.Cinematic.posSpline = NULL;
    frames(1);
    CHECK(theCamera.data.Cinematic.posSpline == NULL);      /* the script has the camera now */

    scenario = "the Lake comes into memory, and there the souls have more sprites";
    gFXT = &effects;
    for (i = 0; i < GAME_SPRITES; i++)
    {
        LIST_InsertFunc(&effects.freePrimList, &game_sprite[i].node);
    }
    port_ending_script(&raziel, ENDING_LAKE_NEARS);
    CHECK((strcmp(loaded, ENDING_LAKE) == 0) && (loaded_by->streamID == lake) && (sprites() == GAME_SPRITES));
    port_ending_script(&raziel, ENDING_TO_LAKE);
    CHECK((gameTrackerX.moveRazielToStreamID == lake) && (sprites() == 2 * GAME_SPRITES));
    gameTrackerX.StreamUnitID = lake;
    frames(1);
    CHECK((theCamera.data.Cinematic.posSpline == &path[2]) && (theCamera.data.Cinematic.targetSpline == &path[3]));

    begin("a skipped scene ends the game when he is in the ending, and not before", PIPE_ROOM);
    skipped = 1;
    frames(1);
    CHECK(gEndGameNow == 0);
    gameTrackerX.StreamUnitID = bridge;
    frames(1);
    CHECK(gEndGameNow == 1);

    begin("without the ending's rooms its numbers do nothing, and the script goes on", PIPE_ROOM);
    rooms_made = 0;
    for (number = ENDING_SHATTERS; number <= ENDING_TO_LAKE; number++)
    {
        CHECK(port_ending_script(&raziel, number) == 1);
    }
    CHECK((gameTrackerX.SwitchToNewStreamUnit == 0) && (loaded[0] == '\0') && (posts == 0));

    begin("other numbers are the game's, and without -uncut all are", PIPE_ROOM);
    CHECK((port_ending_script(&vampire, ENDING_SHATTERS - 1) == 0) && (port_ending_script(&vampire, ENDING_TO_LAKE + 1) == 0));
    rooms_made = 0;
    CHECK((port_ending_script(&vampire, ENDING_SHATTERS - 1) == 0) && (port_ending_script(&vampire, ENDING_TO_LAKE + 1) == 0));
    uncut = 0;
    for (number = ENDING_SHATTERS; number <= ENDING_TO_LAKE; number++)
    {
        CHECK(port_ending_script(&vampire, number) == 0);
    }
    CHECK(posts == 0);
    printf("PASS ending play\n");

    return 0;
}
