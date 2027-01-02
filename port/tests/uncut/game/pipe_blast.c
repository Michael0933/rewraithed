/* uncut_pipe_blast.c: what the script of a burned web leaves to the game. The test is the script: it writes the states and steps into the
 * room's event, and reads the answers. The camera is the game's (CAMERA.c). */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/COLLIDE.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/OBTABLE.h"
#include "Game/SAVEINFO.h"
#include "Game/SIGNAL.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "uncut_cathedral.h"
#include "uncut_last_rush.h"
#include "uncut_pipes.h"
#include "../../common/check.h"

#include <math.h>
#include <string.h>

enum { NAVE = 1, HALL, UNITS };                                 /* the nave has webs 0 and 1, the hall web 2 */
enum { FIRST = 7730, NEAR_ONE = FIRST, FAR_ONE, THIRD, HUNTERS = 3, CHANDELIER = 50, LAMP = HUNTERS, INSTANCES };
enum { SOUL = HUNTERS + 1 };

ObjectAccess objectAccess[32];
long cameraMode, playerCameraMode = 13;    /* DEBUG.c */
static int hunt, material, organ_webs, ticks, in_view;
static Level room[UNITS];
static Event blast[UNITS], webs[UNITS];
static struct { long count; Event *event[2]; } events[UNITS];
static Intro intros[UNITS][2];
static Instance raziel, him[INSTANCES + 1];
static InstanceList instances;
static GlobalSaveTracker save;
GlobalSaveTracker *GlobalSave = &save;
static Model model, lamp_model, *models[] = { &model }, *lamp_models[] = { &lamp_model };
static Object player_object = { .numModels = 1, .modelList = models }, vampire = { .numModels = 1, .modelList = models }, lamp_object = { .numModels = 1, .modelList = lamp_models }, soul_object;
static MonsterVars soul_vars;
static MATRIX place_of_him;
static int killed[INSTANCES], kills, cries;
static int wall_x, wall_hides;      /* a wall across x, which the game draws or not. 0: none */
static int doorway_x;               /* 0: none */
static int ceiling;                 /* the height of a ceiling. 0: none */
static int step_y, round_him;
static SVector puff[8];
static SVector puff_way[8];
static int puffs;

int port_game_ticks(long *accumulator) { (void)accumulator; return ticks; }
int port_uncut_in_material(void) { return material; }
int port_last_rush_is_on(void) { return hunt; }
int port_last_rush_is_hunter(long id) { return (id >= FIRST) && (id < FIRST + 10); }
int port_last_rush_lives(const Instance *it) { return !killed[it - him]; }
void port_last_rush_kill(Instance *it) { CHECK(!killed[it - him]); killed[it - him] = 1; kills++; }
long hash_unit(const char *name) { return (name[0] == 'n') ? NAVE : (name[0] == 'h') ? HALL : 100; }
int hasm_sphere_in_view(const Position *at, int radius, const CameraCore *camera) { CHECK((radius > 0) && (camera == &theCamera.core) && (at == &him[SOUL].position)); return in_view; }
void SOUND_StartInstanceSound(SoundInstance *sound) { int i; for (i = 0; i < INSTANCES; i++) { cries |= (sound == &him[i].soundInstanceTbl[0]) << i; } }
Level *STREAM_GetLevelWithID(long id) { return ((id > 0) && (id < UNITS)) ? &room[id] : NULL; }

const char *cathedral_web(int i, int *variable)
{
    *variable = (i == 1);

    return (i < 2) ? "nave" : (i == 2) ? "hall" : "elsewhere";
}

/* the webs of the rooms that are not in memory */
SavedBasic *SAVE_GetSavedEvent(long areaID, long eventNumber)
{
    static SavedEventSmallVars saved = { .savedID = SAVED_ID_EVENT_SMALL_VARS };

    CHECK((areaID == 100) && ((eventNumber == CATHEDRAL_EVENT) || (eventNumber == BLAST_EVENT)));
    saved.eventVariables[0] = (char)organ_webs;

    return (SavedBasic *)&saved;
}

static int crosses(int x, int from, int to)
{
    return (x != 0) && ((from < x) != (to < x));
}

/* a step beside him hides his legs on one side. The short view of the first hunter: a wall round him */
int port_last_rush_hides(const Position *from, const Position *to)
{
    return (wall_hides && crosses(wall_x, from->x, to->x)) || ((step_y != 0) && (from->z < 200) && (to->y < step_y)) ||
        ((round_him != 0) && (abs(from->x - him[0].position.x) < 10) && (hypot(to->x - from->x, to->y - from->y) > round_him));
}

int port_last_rush_stops(const Position *from, const Position *to)
{
    return crosses(wall_x, from->x, to->x) || ((ceiling != 0) && (from->x == to->x) && (MAX(from->z, to->z) >= ceiling));
}

long COLLIDE_LineWithSignals(SVector *from, SVector *to, MultiSignal **signal, long most, Level *level)
{
    static MultiSignal found;

    CHECK((most == 8) && (level == &room[NAVE]));
    signal[0] = &found;

    return crosses(doorway_x, from->x, to->x);
}

long SIGNAL_IsStreamSignal(Signal *signal, long *gate) { (void)signal; *gate = 0; return 1; }

FX_PRIM *FX_Dot(SVector *at, SVector *way, SVector *slows, int grows, long color, long size, int life, int texture)
{
    CHECK((puffs < COUNT(puff)) && (slows->x * way->x <= 0) && (slows->y * way->y <= 0) && (grows < 0) && (color != 0) && (size > 0) && (life > 0) && (texture == 0));
    puff[puffs] = *at;
    puff_way[puffs++] = *way;

    return NULL;
}

static void place(int i, int id, int unit, int x, int y, Object *object)
{
    him[i] = (Instance){ .introUniqueID = id, .currentStreamUnitID = unit, .position = { (short)x, (short)y, 0 }, .object = object, .matrix = &place_of_him,
        .scale = { 4096, 4096, 4096 }, .next = instances.first };
    instances.first = &him[i];
}

static void start(const char *name)
{
    int u, k;

    scenario = name;
    hunt = material = ticks = in_view = wall_hides = 1;
    organ_webs = wall_x = doorway_x = ceiling = step_y = round_him = kills = cries = puffs = 0;
    memset(blast, 0, sizeof(blast));
    memset(webs, 0, sizeof(webs));
    memset(killed, 0, sizeof(killed));
    memset(&save, 0, sizeof(save));
    memset(intros, 0, sizeof(intros));
    instances.first = NULL;
    model.maxRadSq = 600 * 600;
    lamp_model.maxRadSq = 2000 * 2000;
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.instanceList = &instances;
    gameTrackerX.currentMaterialTime += 100000;
    raziel.object = &player_object;
    raziel.currentStreamUnitID = NAVE;
    objectAccess[9].object = &soul_object;
    CAMERA_Initialize(&theCamera);
    theCamera.mode = 13;
    theCamera.focusInstance = &raziel;

    for (u = NAVE; u < UNITS; u++)
    {
        blast[u].eventNumber = BLAST_EVENT;
        webs[u].eventNumber = CATHEDRAL_EVENT;
        events[u].count = 2;
        events[u].event[0] = &webs[u];
        events[u].event[1] = &blast[u];
        room[u].PuzzleInstances = (EventPointers *)&events[u];
        room[u].introList = intros[u];
        room[u].numIntros = COUNT(intros[u]);

        for (k = 0; k < 2; k++)         /* each pipe looks to -y */
        {
            intros[u][k].UniqueID = (u == NAVE) ? PIPE_WEB_ID + k : PIPE_WEB_ID + 2;
            intros[u][k].position = (Position){ 0, (short)(k * 9000), 500 };
        }

    }

    place(0, NEAR_ONE, NAVE, 500, -3000, &vampire);
    place(1, FAR_ONE, NAVE, -500, -7000, &vampire);
    place(2, THIRD, NAVE, 0, -6000, &vampire);
}

static short *state = blast[NAVE].eventVariables;

static void step(int next)
{
    state[STEP_AT] = (short)next;
    port_pipe_blast_frame();
}

/* the web is gone, and its scene started */
static void begin(const char *name)
{
    start(name);
    webs[NAVE].eventVariables[0] = 1;
    state[0] = BLAST_ASKS;
    port_pipe_blast_frame();
    CHECK(state[0] == BLAST_GOES);
    state[0] = BLAST_PLAYS;
}

static void test_answers(void)
{
    static const struct { const char *scenario; int hunt, others, material, bars, here, other, answer, kills; } row[] =
    {
        { "a web burned in the hunt", 1, 0, 1, 0, 1, NO_BLAST, BLAST_GOES, 0 }, { "before the hunt", 0, 0, 1, 0, 1, NO_BLAST, NO_BLAST, 0 },
        { "the last of the nine webs", 1, 1, 1, 0, 1, NO_BLAST, NO_BLAST, 0 }, { "Raziel is a spirit", 1, 0, 0, 0, 1, NO_BLAST, BLAST_ASKS, 0 },
        { "another scene plays", 1, 0, 1, 1, 1, NO_BLAST, BLAST_ASKS, 0 }, { "he threw the torch from another room", 1, 0, 1, 0, 0, NO_BLAST, NO_BLAST, 3 },
        { "the other web of the room burns", 1, 0, 1, 0, 1, BLAST_COMES, BLAST_GOES, 0 }, { "the blast of the other web plays", 1, 0, 1, 0, 1, BLAST_PLAYS, BLAST_ASKS, 0 },
        { "the blast of the other web starts", 1, 0, 1, 0, 1, BLAST_GOES, BLAST_ASKS, 0 }, { "the last web, and he is a spirit", 1, 1, 0, 0, 1, NO_BLAST, NO_BLAST, 0 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        start(row[i].scenario);
        hunt = row[i].hunt;
        organ_webs = row[i].others;
        webs[NAVE].eventVariables[0] = 1;
        webs[NAVE].eventVariables[1] = webs[HALL].eventVariables[0] = (short)row[i].others;
        material = row[i].material;
        save.flags = (unsigned char)row[i].bars;
        raziel.currentStreamUnitID = row[i].here ? NAVE : HALL;
        state[0] = BLAST_ASKS;
        state[1] = (short)row[i].other;
        him[1].currentStreamUnitID = NAVE;
        port_pipe_blast_frame();
        CHECK((state[0] == row[i].answer) && (state[1] == row[i].other) && (state[STEP_AT] == NO_STEP) && (kills == row[i].kills));
        CHECK((blast[HALL].eventVariables[0] == NO_BLAST) && (theCamera.focusInstance == &raziel));
    }
}

static void test_questions(void)
{
    start("a room is clear when all of its webs are gone");
    CHECK(!port_pipes_clear(NAVE) && !port_pipes_clear(HALL) && !port_pipes_clear(77));
    webs[NAVE].eventVariables[0] = webs[HALL].eventVariables[0] = 1;
    CHECK(!port_pipes_clear(NAVE) && port_pipes_clear(HALL));
    webs[NAVE].eventVariables[1] = 1;
    CHECK(port_pipes_clear(NAVE));

    start("what the blast of a room does: the later state of its two webs");
    CHECK(port_pipe_blast_state(NAVE) == NO_BLAST);
    state[1] = BLAST_COMES;
    CHECK((port_pipe_blast_state(NAVE) == BLAST_COMES) && (port_pipe_blast_state(HALL) == NO_BLAST));
    state[0] = BLAST_GOES;
    CHECK(port_pipe_blast_state(NAVE) == BLAST_GOES);
    state[0] = BLAST_COMES;
    state[1] = BLAST_GOES;
    CHECK(port_pipe_blast_state(NAVE) == BLAST_GOES);
    state[1] = NO_BLAST;
    state[0] = BLAST_PLAYS;
    CHECK(port_pipe_blast_state(NAVE) == BLAST_PLAYS);
}

static void test_dust(void)
{
    int i, count;

    begin("dust comes from the pipe and goes out of it, as long as the script says so");
    step(BLOWS);
    count = puffs;
    CHECK(count > 0);

    for (i = 0; i < puffs; i++)
    {
        CHECK((abs(puff[i].x) <= 430) && (puff[i].y < 0) && (puff[i].y > -500) && (abs(puff[i].z - 500) <= 430));
        CHECK((puff_way[i].y < -60) && (abs(puff_way[i].x) <= 20) && (puff_way[i].z < 0));
    }

    puffs = 0;
    ticks = 2;
    step(BLOWS);
    CHECK(puffs == 2 * count);
    puffs = ticks = 0;
    step(BLOWS);
    ticks = 1;
    step(NO_STEP);
    CHECK(puffs == 0);
}

/* the camera's way from him, along x and y */
static int camera_from(int i, int *x, int *y)
{
    Position eye, base = theCamera.focusInstance->position;
    Rotation look = { .x = theCamera.targetFocusRotation.x, .z = theCamera.targetFocusRotation.z };

    CAMERA_CalcPosition(&eye, &base, &look, theCamera.targetFocusDistance);
    *x = eye.x - him[i].position.x;
    *y = eye.y - him[i].position.y;

    return eye.z - him[i].position.z;
}

static void test_view(void)
{
    int x, y, z;

    begin("the camera goes to the one who is nearest to the pipe, looks down at him, and has the pipe behind him");
    step(LOOKS);
    z = camera_from(0, &x, &y);
    CHECK((state[STEP_AT] == FILMS) && (theCamera.focusInstance != &raziel) && (port_pipe_filmed() == 0));
    CHECK((theCamera.focusInstance->position.x == 500) && (theCamera.focusInstance->position.y == -3000) && (theCamera.focusInstance->currentStreamUnitID == NAVE));
    CHECK((theCamera.targetFocusDistance == 2000) && (theCamera.smooth == 0) && (theCamera.mode == 13) && (theCamera.stack == -1));
    CHECK((z > 1000) && (y < -1200) && (abs(x) < 500));
    CHECK((theCamera.focusInstance->object->modelList != NULL) && (theCamera.focusInstance->matrix[1].t[1] == -3000));

    begin("nobody is there");
    killed[0] = killed[1] = 1;
    him[2].currentStreamUnitID = HALL;
    step(LOOKS);
    CHECK((state[STEP_AT] == NOBODY) && (theCamera.focusInstance == &raziel) && (port_pipe_filmed() == -1));

    begin("a wall beside him: the camera is on his side of it");
    wall_x = 700;
    step(LOOKS);
    camera_from(0, &x, &y);
    CHECK((state[STEP_AT] == FILMS) && (x < 200 - 200));

    begin("a doorway beside him: the camera does not go through it");
    doorway_x = 600;
    step(LOOKS);
    camera_from(0, &x, &y);
    CHECK((state[STEP_AT] == FILMS) && (x < 100));

    begin("the same under a low ceiling, where the camera cannot go up");
    ceiling = 1000;
    wall_x = 700;
    step(LOOKS);
    camera_from(0, &x, &y);
    CHECK((state[STEP_AT] == FILMS) && (x < 0));

    begin("a doorway under a low ceiling");
    ceiling = 1000;
    doorway_x = 600;
    step(LOOKS);
    camera_from(0, &x, &y);
    CHECK((state[STEP_AT] == FILMS) && (x < 100));

    begin("a lamp in the way: another direction");
    place(LAMP, CHANDELIER, NAVE, 500, -4300, &lamp_object);
    step(LOOKS);
    camera_from(0, &x, &y);
    CHECK((theCamera.focusInstance->position.y == -3000) && (hypot(x, y + 1300) > 700));

    begin("a step hides his legs: another direction");
    step_y = -3500;
    step(LOOKS);
    camera_from(0, &x, &y);
    CHECK((theCamera.focusInstance->position.y == -3000) && (y > -500));

    begin("the nearest one is in a corner: the next one has the better view");
    round_him = 1000;
    step(LOOKS);
    CHECK((theCamera.focusInstance->position.y == -6000) && (theCamera.targetFocusDistance == 2000));

    begin("all others are dead: the one in the corner, from nearer");
    round_him = 1000;
    killed[1] = killed[2] = 1;
    step(LOOKS);
    CHECK((state[STEP_AT] == FILMS) && (theCamera.focusInstance->position.y == -3000) && (theCamera.targetFocusDistance < 1200));

    begin("other hunters are no wall");
    him[1].position = (Position){ 500, -3500, 500 };
    step(LOOKS);
    camera_from(0, &x, &y);
    CHECK((abs(x) < 500) && (y < -1200));
}

static void soul_at(int z)
{
    him[SOUL].position = (Position){ 500, -3000, (short)z };
    gameTrackerX.currentMaterialTime += 33;
    port_pipe_blast_frame();
}

static void test_scene(void)
{
    const Instance *focus;
    int i, x, y, z, up;

    begin("he cries and dies, and then all others of the room");
    step(LOOKS);
    CHECK(!port_pipe_blast_rises());
    focus = theCamera.focusInstance;
    him[0].position.x = 700;
    step(NO_STEP);
    CHECK((focus->position.x == 700) && (focus->oldPos.x == 500));      /* it is where he is */
    him[2].currentStreamUnitID = HALL;
    step(HE_DIES);
    CHECK((kills == 1) && killed[0] && (cries == 1) && port_pipe_blast_rises());
    step(HE_DIES);
    CHECK(kills == 1);
    step(ALL_DIE);
    CHECK((kills == 2) && killed[1] && !killed[2] && (cries == 1));

    scenario = "the camera goes up with his soul, half as fast, and not for ever";
    instances.first = him[1].next;              /* his body is gone, also from the list */
    him[2].next = NULL;
    soul_at(0);
    CHECK((focus->position.x == 700) && (state[STEP_AT] == ALL_DIE));
    place(SOUL, 8192, NAVE, 500, -3000, &soul_object);
    him[SOUL].extraData = &soul_vars;
    soul_vars.soulID = NEAR_ONE;
    soul_at(400);
    CHECK((focus->position.x == 500) && (focus->position.z == 200) && (focus->oldPos.z == 0));
    soul_at(2000);
    CHECK((focus->position.z == 1000) && (focus->oldPos.z == 200));
    soul_at(3000);
    CHECK((focus->position.z == 1200) && (state[STEP_AT] == ALL_DIE));

    scenario = "the scene ends when his soul has been out of the picture for a moment";
    in_view = 0;

    for (i = 0; i < 8; i++)
    {
        soul_at(3000);
        CHECK(state[STEP_AT] == ALL_DIE);
    }

    soul_at(3000);
    CHECK(state[STEP_AT] == ENDS);

    scenario = "the camera follows Raziel again: nothing is left of the scene";
    theCamera.focusInstance = &raziel;
    state[0] = NO_BLAST;
    state[STEP_AT] = NO_STEP;
    soul_at(0);
    CHECK((focus->position.z == 1200) && (port_pipe_filmed() == -1));

    scenario = "souls rise for some seconds after a blast, and then no more";
    CHECK(port_pipe_blast_rises());
    gameTrackerX.currentMaterialTime += 3000;
    CHECK(!port_pipe_blast_rises());

    begin("a soul that stays in the picture: the scene is not longer than three seconds after the cut");
    step(LOOKS);
    step(HE_DIES);
    step(ALL_DIE);

    for (i = 0; state[STEP_AT] == ALL_DIE; i++)
    {
        CHECK(i < 100);
        soul_at(0);
    }

    CHECK(i == 92);

    begin("he dies by another hand before the scene kills him: no cry");
    step(LOOKS);
    killed[0] = 1;
    step(HE_DIES);
    CHECK((kills == 0) && (cries == 0));

    begin("a ceiling: the camera goes up to it, and no further");
    ceiling = 2000;
    step(LOOKS);
    z = camera_from(0, &x, &y);
    place(SOUL, 8192, NAVE, 500, -3000, &soul_object);
    him[SOUL].extraData = &soul_vars;
    step(ALL_DIE);
    soul_at(3000);
    up = theCamera.focusInstance->position.z;
    CHECK((up > 300) && (512 + z + up + 500 <= ceiling + 100));       /* the camera is 512 and z over his feet */
}

int main(void)
{
    extern short ecostable[3072];       /* the game's sines (VM.c) */
    int i;

    for (i = 0; i < 3072; i++)
    {
        ecostable[i] = (short)lround(sin(i * M_PI / 2048) * 4096);
    }

    scenario = "a game that has just started";
    gameTrackerX.currentMaterialTime = 1000;
    CHECK(!port_pipe_blast_rises());

    test_answers();
    test_questions();
    test_dust();
    test_view();
    test_scene();
    puts("PASS pipe blast");

    return 0;
}
