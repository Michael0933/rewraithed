/* uncut_possession.c and uncut_possession_bolt.c: Raziel's shot, a possessed
 * monster at a switch, Raziel's body and the camera. The bolt and the lever are
 * the game's (PHYSOBS.c), and the test reads the lever as a level script does
 * (EVENT.c, EVENT_GetInstanceValue). A frame has the game's order: the pad, the
 * scripts, the objects, then their matrices. */
#include "common.h"
#include "hints.h"
#include "settings.h"
#include "uncut_possession.h"
#include "uncut_priestess.h"
#include "uncut_reaver.h"
#include "uncut_sacrifice.h"
#include "Game/CAMERA.h"
#include "Game/DEBUG.h"
#include "Game/EVENT.h"
#include "Game/EXTRA.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/FONT.h"
#include "Game/INSTANCE.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MENU/MENU.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/PHYSOBS.h"
#include "Game/RAZIEL/ATTACK.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "../../common/check.h"

#include <math.h>
#include <string.h>

void EVENT_AddNumberToStack(PCodeStack *stack, long item, long flags);     /* EVENT.c */
long EVENT_DoInstanceAction(InstanceObject *instanceObject, StackType *operand2, short *codeStream);

enum { UP = 0x1, THROW = 0x10, ATTACK = 0x20, FEED = 0x40, AIM = 0xC00 };     /* the pad's commands */
enum { ON = 0x1, ENABLED = 0x2, TURNING_ON = 0x4 };             /* a switch's status */
enum { ON_ANIM = 0, OFF_ANIM = 1, FAILED_ANIM = 2, ANIMS };
enum { PULL = 14, LEVER_ID = 912 };                             /* frames of an animation */
enum { TURNING = 0x10000000, ANIM_RUNS = 0x4000000 };           /* mv->auxFlags and mvFlags */
enum { CLIP = 19, TURN = 200, STEP = 25, ARM = 390, HUMAN_ARM = 260 };           /* frames of the monster's clip, its turn and its walk in a frame, and its reach */

enum { STAND = 0, COIL = 110, CAST = 109, STASIS = 94, CAST_FRAMES = 8, FLY_FRAMES = 30 };     /* Raziel's clips */

GameTracker gameTrackerX;
PortSettings port_settings = { .hints = 1 };
unsigned long debugRazielFlags1, debugRazielFlags2, debugRazielFlags3;
DebugMenuLine standardMenu[] = { { DEBUG_LINE_TYPE_ENDLIST }, { DEBUG_LINE_TYPE_ENDLIST } };
MainTracker mainTrackerX;
Camera theCamera;

static Instance raziel, monster, other, lever;
static MonsterAttributes attributes, otherAttributes;
static MonsterVars vars;
static PhysObSwitchProperties properties;
static PhysObData leverData;
static Object object;
static InstanceList list;
static int frame, playing, left, played[ANIMS], swings, seen, halts;
static short direction;                                         /* what the monster was sent with */
static int message, controlled, stepSize = STEP, clips, clipLeft, idles, walks, stuck;                      /* of the monster */
static char roles[MONSTER_ANIM_FLIPSWITCH + 1];
static MonsterSubAttributes subAttributes = { .animList = roles };

/* Raziel, and what he shoots */
ObjectAccess objectAccess[20];
static MATRIX hips[5][50];                                      /* of raziel, monster, other and the bolt */
static ThrowItem force = { .coilAnim = COIL, .throwAnim = CAST, .throwFrameToLaunch = CAST_FRAMES, .velocity = 344 };
static ThrowItem *throws[6] = { [4] = &force };
static RazielData razielData = { .throwList = throws };
static Player player;
static Instance bolt, spear, *held;
static PhysObData boltData;
static Segment boltSegments[3];
static Model boltModel = { .numSegments = 3, .segmentList = boltSegments }, *boltModels[1] = { &boltModel };
static PhysObProjData looks[3] = { [2] = { .startAnim = -1, .loopAnim = -1, .endAnim = -1 } };
static PhysObProjectileProperties boltProperties = { .Properties = { .ID = 0xB00B, .family = 7, .Type = 0x1 }, .data = looks };
static Object boltObject = { .modelList = boltModels, .data = &boltProperties };
static FXForceFieldEffect ring, shield;
static FXParticle glow;
static int touches;              /* the bolt can hit things */
static int births, shields, shielded, dust, holdsAgain, clip, clipMode, stands, abilities = 0x80, uncut = 1, wall = 32767, ledge = -1;     /* the height of a wall between them, over the hips */

/* two other states of his */
static void in_the_water(void) { CHECK(!"called"); }
static void is_hit(void) { CHECK(!"called"); }
static void moves(void) { CHECK(!"called"); }
static void feeds(void) { CHECK(!"called"); }
static void in_the_menu(void) { CHECK(!"called"); }

static void his_state(void *process)
{
    player.State.SectionList[0].Process = player.State.SectionList[1].Process = process;
}

/* The camera starts the aim two frames after the buttons, and only from his plain idle clip (RAZIEL_OkToLookAround). It ends
 * a frame after them (StateHandlerLookAround). From the idle state Feed alone is for a soul. */
static void raziel_frame(long held)
{
    enum { AIM_STARTS = 2 };
    static int aimed, ended;
    const int aims = (held & AIM) == AIM;
    void *state = player.State.SectionList[0].Process;

    aimed = aims ? aimed + 1 : 0;
    ended = aims ? 0 : ended + 1;

    if ((state == StateHandlerIdle) && (aimed > AIM_STARTS) && (clip == STAND))
    {
        his_state(StateHandlerLookAround);
        player.returnState = StateHandlerIdle;
    }
    else if ((state == StateHandlerLookAround) && (ended > 1))
    {
        his_state(StateHandlerIdle);
        clip = STAND;
    }

    port_uncut_raziel_body(&player, &razielData);
}

static int status(void)
{
    return (int)PhysicalObjectQuery(&lever, queryPhysicalStatus);
}

/* what a controlled monster does in its idle state (MON_Idle) */
static void monster_frame(void)
{
    if (vars.auxFlags & TURNING)
    {
        AngleMoveToward(&monster.rotation.z, vars.destination.z, TURN);
        vars.auxFlags &= (monster.rotation.z == vars.destination.z) ? ~TURNING : -1;
    }

    if ((clipLeft > 0) && (--clipLeft == 0))
    {
        vars.mvFlags &= ~ANIM_RUNS;
    }
}

static void set_matrix(Instance *instance, int index)
{
    int i;

    instance->oldMatrix = instance->matrix;
    instance->matrix = hips[index];

    for (i = 0; i < 50; i++)
    {
        hips[index][i].t[0] = instance->position.x;
        hips[index][i].t[1] = instance->position.y;
        hips[index][i].t[2] = instance->position.z + ((instance == &bolt) ? 0 : 300);
    }
}

static int bolt_lives(void)
{
    return (INSTANCE_Find(bolt.introUniqueID) == &bolt) && (bolt.extraData != NULL);
}

static void objects_frame(void)
{
    if (bolt_lives())
    {
        ProcessPhysicalObject(&bolt, &gameTrackerX);

        if (bolt.LinkParent != NULL)
        {
            bolt.position = raziel.position;
            bolt.position.z += 400;
        }

        set_matrix(&bolt, 3);

        if (bolt.flags & 0x20)          /* the game removes it at the end of the frame */
        {
            list.first = bolt.next;
            bolt.extraData = NULL;
        }
    }
}

static void step(long held)
{
    InstanceObject lookedAt = { &lever, ATTR_SWITCHON };

    gameTrackerX.controlCommand[0][0] = held;
    port_uncut_frame(&gameTrackerX);
    port_hint_frame();

    if ((gameTrackerX.gameMode != 6) && !(gameTrackerX.streamFlags & 0x100000))
    {
        seen += (EVENT_GetInstanceValue(&lookedAt) != 0);
        ProcessPhysicalObject(&lever, &gameTrackerX);
        monster_frame();
        objects_frame();
    }

    if (gameTrackerX.gameMode != 6)
    {
        raziel_frame(held);
    }

    frame++;
}

static void steps(int count, long held)
{
    while (count-- > 0)
    {
        step(held);
    }
}

static int possesses(void)
{
    return (theCamera.focusInstance == &monster) || (theCamera.focusInstance == &other);
}

/* he aims, and holds Feed for so many frames */
static void shoot(int frames)
{
    steps(4, AIM);
    steps(frames, AIM | FEED);
}

/* from the frame in which Feed is let go of. Returns how long it takes */
static int until_possessed(long held)
{
    int i;

    for (i = 0; (i < 300) && !possesses(); i++)
    {
        step(held);
    }

    return i;
}

/* Raziel and a monster in front of him, by a switch of the class, which has these states */
static void stand(const char *name, int class, int state)
{
    static MonsterVars otherVars;

    scenario = name;

    if (list.first != NULL)
    {
        step(possesses() ? FEED : 0);
        abilities = 0x7F;
        step(0);
        abilities = 0x80;
        steps(PULL * 4, 0);     /* what the scenario before leaves comes to its end */
    }

    memset(&gameTrackerX, 0, sizeof(gameTrackerX));
    memset(&raziel, 0, sizeof(raziel));
    memset(&monster, 0, sizeof(monster));
    memset(&lever, 0, sizeof(lever));
    memset(&vars, 0, sizeof(vars));
    memset(&other, 0, sizeof(other));
    memset(&theCamera, 0, sizeof(theCamera));
    memset(&leverData, 0, sizeof(leverData));
    memset(played, 0, sizeof(played));
    memset(roles, -1, sizeof(roles));
    memset(&player, 0, sizeof(player));
    memset(&bolt, 0, sizeof(bolt));
    births = dust = holdsAgain = clip = stands = 0;
    shields = shielded = 0;
    ledge = -1;
    held = NULL;
    objectAccess[19].object = &boltObject;
    his_state(StateHandlerIdle);
    clips = clipLeft = idles = walks = stuck = 0;

    attributes = otherAttributes = (MonsterAttributes){ .magicnum = 0xACE00065, .whatAmI = 0x402 };
    vars.subAttr = &subAttributes;
    monster.currentMainState = MONSTER_STATE_IDLE;
    monster.data = &attributes;
    monster.object = &boltObject;       /* for its model with segments */
    monster.extraData = &vars;
    monster.introUniqueID = 914;
    monster.position.y = 1000;
    monster.next = &lever;
    other = monster;            /* it joins the list in test_aim */
    other.data = &otherAttributes;
    other.extraData = &otherVars;
    other.introUniqueID = 915;
    lever.object = &object;
    lever.data = &properties;
    lever.extraData = &leverData;
    lever.introUniqueID = LEVER_ID;
    lever.position.y = 1200;
    raziel.position.y = 500;
    raziel.next = &monster;
    raziel.data = &razielData;
    list.first = &raziel;
    set_matrix(&raziel, 0);
    set_matrix(&monster, 1);
    set_matrix(&other, 2);
    theCamera.focusInstance = &raziel;

    properties = (PhysObSwitchProperties){ .Properties = { .family = 2, .ID = 0xB00B, .Type = 0x40 }, .Class = class, .onAnim = ON_ANIM,
        .offAnim = OFF_ANIM, .failedOnAnim = FAILED_ANIM, .enableAnim = 0xFF, .shutAnim = 0xFF, .engageXYDistance = 500, .engageZMinDelta = -8, .engageZMaxDelta = 8 };
    leverData.xForce = state;

    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.instanceList = &list;
    gameTrackerX.timeMult = 4096;
    gameTrackerX.gameData.asmData.MorphTime = 1000;     /* no change of the realm: thrown things move */
    mainTrackerX.mainState = 1;
    playing = -1;
    seen = 0;
}

/* and he possesses it */
static void start(const char *name, int class, int state)
{
    stand(name, class, state);
    shoot(1);
    until_possessed(AIM);
    CHECK((theCamera.focusInstance == &monster) && (raziel.flags & 0x100) && (shields == 1));
    step(0);
    seen = halts = idles = 0;
    message = -1;
}

/* the lever is up again: a script saw one pull, and both ways were played one time */
static void check_one_pull(void)
{
    CHECK(seen > 0);
    CHECK((status() & (ON | TURNING_ON)) == 0);
    CHECK((played[ON_ANIM] == 1) && (played[OFF_ANIM] == 1) && (swings == 0));
}

static void test_lever(void)
{
    start("a tap works the lever", 6, ENABLED);
    step(ATTACK);
    CHECK(status() & TURNING_ON);
    steps(PULL, 0);
    CHECK((played[OFF_ANIM] == 0) && (status() & ON));
    steps(PULL * 2, 0);
    check_one_pull();

    start("a held lever stays down", 6, ENABLED);
    steps(PULL * 5, ATTACK);
    CHECK((status() & ON) && (played[OFF_ANIM] == 0) && (seen > PULL));
    step(0);
    CHECK(!(status() & ON));
    steps(PULL, 0);
    check_one_pull();

    start("Attack again during the pull", 6, ENABLED);
    step(ATTACK);
    steps(3, 0);
    steps(2, ATTACK);
    steps(PULL * 3, 0);
    check_one_pull();
    step(ATTACK);
    CHECK((played[ON_ANIM] == 2) && (status() & TURNING_ON));

    start("the glyph menu opens at the end of the pull", 6, ENABLED);
    step(ATTACK);
    steps(PULL, 0);
    CHECK((seen == 0) && !(status() & TURNING_ON));
    gameTrackerX.streamFlags |= 0x100000;
    steps(5, 0);
    gameTrackerX.streamFlags &= ~0x100000;
    steps(PULL * 2, 0);
    check_one_pull();
}

static void test_leaving(void)
{
    static const char *const name[] = { "Feed during the pull", "the monster dies during the pull", "a cutscene during the pull" };
    int i;

    for (i = 0; i < 3; i++)
    {
        start(name[i], 6, ENABLED);
        steps(3, ATTACK);

        if (i == 1)
        {
            monster.currentMainState = MONSTER_STATE_DEAD;
        }
        else if (i == 2)
        {
            port_uncut_cutscene(1);
        }

        steps(PULL * 3, ATTACK | ((i == 0) ? FEED : 0));        /* Raziel's Attack does not hold it */
        CHECK(!(raziel.flags & 0x100) && (shields == 0) && (controlled == (i == 1)));     /* a dead one hears nothing */
        check_one_pull();
        port_uncut_cutscene(0);
    }

    start("the lever's room goes", 6, ENABLED);
    step(ATTACK);
    monster.next = NULL;
    leverData.xForce = ON | ENABLED;
    steps(PULL, 0);
    CHECK(leverData.xForce == (ON | ENABLED));
}

/* the monster has a clip for a switch, and looks away from it */
static void start_hands(const char *name, int state)
{
    start(name, 6, state);
    roles[MONSTER_ANIM_FLIPSWITCH] = 40;
    monster.rotation.z = 1000;
    lever.position.y = monster.position.y + ARM;
}

static int faces_lever(void)
{
    return monster.rotation.z == (MATH3D_AngleFromPosToPos(&monster.position, &lever.position) & 0xFFF);
}

/* he goes to the lever and turns, until his clip starts */
static void until_clip(long held)
{
    int i;

    for (i = 0; (i < 40) && (clips == 0); i++)
    {
        CHECK((played[ON_ANIM] == 0) && (played[OFF_ANIM] == 0));
        step(held);
    }
}

static void test_hands(void)
{
    int i;

    start_hands("he turns, then his hands move with the lever", ENABLED);
    CHECK(!faces_lever());
    step(ATTACK);
    until_clip(UP);
    CHECK((clips == 1) && faces_lever() && (played[ON_ANIM] == 1) && (status() & TURNING_ON));
    step(ATTACK);
    steps(CLIP - 2, UP);
    CHECK((walks == 0) && (idles == 0));        /* he hears nothing until the end */
    steps(3, UP);
    CHECK((idles == 1) && (walks > 0));
    steps(PULL * 2, 0);
    CHECK(clips == 1);
    check_one_pull();

    start_hands("a lever that is on goes off, and stays", ON | ENABLED);
    step(ATTACK);
    until_clip(0);
    steps(3, 0);
    step(ATTACK);                               /* the lever is let go of, and he still pulls */
    steps(60, 0);
    CHECK((clips == 1) && (idles == 1) && !(status() & ON) && (played[OFF_ANIM] == 1) && (played[ON_ANIM] == 0) && (swings == 0));

    for (i = 0; i < 2; i++)
    {
        static const short place[2][2] = { { 60, 40 }, { -300, 780 } };

        start_hands((i == 0) ? "he is on top of the lever, and walks away from it" : "he is too far, and walks to it", ENABLED);
        lever.position.x = place[i][0];
        lever.position.y = monster.position.y + place[i][1];
        step(ATTACK);
        step(0);
        CHECK((played[ON_ANIM] == 0) && (walks == 1));
        steps(120, 0);
        CHECK((clips == 1) && (idles == 1) && faces_lever());
        CHECK(abs(MATH3D_LengthXYZ(monster.position.x - lever.position.x, monster.position.y - lever.position.y, 0) - ARM) <= STEP);
        check_one_pull();
    }

    start_hands("a human's arms are shorter", ENABLED);
    ((MonsterAttributes *)monster.data)->whatAmI = 0x8;
    lever.position.y = monster.position.y + 600;
    step(ATTACK);
    steps(120, 0);
    CHECK((clips == 1) && (abs(MATH3D_LengthXYZ(monster.position.x - lever.position.x, monster.position.y - lever.position.y, 0) - HUMAN_ARM) <= STEP));
    ((MonsterAttributes *)monster.data)->whatAmI = 0x402;

    start_hands("a wall is in his way", ENABLED);
    lever.position.y = monster.position.y + 800;
    stuck = 1;
    step(ATTACK);
    steps(200, 0);
    CHECK((clips == 1) && (idles == 1));
    check_one_pull();

    start_hands("he runs, and stands first", ENABLED);
    monster.currentMainState = MONSTER_STATE_PURSUE;
    step(ATTACK);
    steps(5, 0);
    CHECK(!(vars.auxFlags & TURNING) && (clips == 0));
    monster.currentMainState = MONSTER_STATE_IDLE;
    steps(60, 0);
    CHECK((clips == 1) && (idles == 1));
    check_one_pull();

    start_hands("Feed while he turns", ENABLED);
    steps(4, ATTACK);
    CHECK(vars.auxFlags & TURNING);
    step(FEED);
    CHECK(!(raziel.flags & 0x100) && !(vars.auxFlags & TURNING));
    steps(60, 0);
    CHECK((clips == 0) && (played[ON_ANIM] == 0) && (idles == 0));

    start_hands("the lever's room goes while he turns", ENABLED);
    steps(4, ATTACK);
    monster.next = NULL;
    steps(2, UP);
    CHECK((walks > 0) && (clips == 0) && !(vars.auxFlags & TURNING));

    start_hands("a hit while he turns", ENABLED);
    steps(4, ATTACK);
    CHECK(vars.auxFlags & TURNING);
    monster.currentMainState = MONSTER_STATE_HIT;
    step(0);
    CHECK(!(vars.auxFlags & TURNING));

    start_hands("a long way at 60 frames in a second", ENABLED);
    gameTrackerX.timeMult = 2048;
    lever.position.y = monster.position.y + ARM + 500;
    stepSize = STEP / 8;
    step(ATTACK);
    steps(400, 0);
    CHECK((clips == 1) && (abs(lever.position.y - monster.position.y - ARM) <= 40));
    stepSize = STEP;

    start_hands("he is out of the game, and not dead", ENABLED);
    monster.flags |= 0x800;
    steps(2, 0);
    CHECK(!(raziel.flags & 0x100) && !(monster.flags2 & 0x80));
}

static void test_other_switches(void)
{
    start("a wall switch stays", 1, ENABLED);
    step(ATTACK);
    steps(PULL * 3, 0);
    CHECK((status() & ON) && (played[ON_ANIM] == 1) && (played[OFF_ANIM] == 0));
    step(ATTACK);
    steps(PULL * 3, 0);
    CHECK(!(status() & ON) && (played[OFF_ANIM] == 1) && (swings == 0));

    start("no switch in reach", 6, ENABLED);
    lever.position.y = 9000;
    step(ATTACK);
    steps(PULL, 0);
    CHECK((swings == 1) && (played[ON_ANIM] == 0));
    swings = 0;
}

/* The game tells Raziel that nothing is pushed only while he has his controls.
 * StateHandlerMove takes a count of 4 for an answer while a key is held. */
static void test_body(void)
{
    start("Raziel's body stands still", 6, ENABLED);
    halts = 0;
    steps(10, 0);
    CHECK(halts == 10);
    step(FEED);
    halts = 0;
    steps(10, 0);
    CHECK(halts == 0);
}

/* GAMELOOP_ModeStartRunning gives him his controls */
static void test_pause(void)
{
    start("the game goes on after a pause", 6, ENABLED);
    raziel.flags &= ~0x100;
    step(UP);
    CHECK(raziel.flags & 0x100);

    stand("a pause while the bolt flies", 6, ENABLED);
    shoot(1);
    steps(CAST_FRAMES + 10, 0);
    raziel.flags &= ~0x100;
    step(UP);
    CHECK((bolt.LinkParent == NULL) && (raziel.flags & 0x100));
}

/* A loaded game can have a monster of the same number, which nobody controls */
static void test_other_game(void)
{
    start("the monster of a loaded game", 6, ENABLED);
    vars.mvFlags = 0;
    step(UP);
    CHECK(!possesses() && !(raziel.flags & 0x100) && (walks == 0));
}

/* The distance to the camera puts an instance to sleep (INSTANCE_DeactivateFarInstances),
 * and a script's camera can be far from the monster. */
static void test_awake(void)
{
    start("he stays awake while he is possessed", 6, ENABLED);
    CHECK(monster.flags2 & 0x80);
    monster.flags2 &= ~0x80;        /* a state of his ends (MONLIB.c) */
    step(0);
    CHECK(monster.flags2 & 0x80);
    step(FEED);
    steps(2, 0);
    CHECK(!(monster.flags2 & 0x80));
}

/* CAMERA_RestoreMode gives the camera to Raziel when a script's camera (mode 5) ends */
static void test_camera(void)
{
    start("a script's camera comes back to the monster", 6, ENABLED);
    CHECK(theCamera.focusInstance == &monster);
    theCamera.mode = 5;
    theCamera.focusInstance = &raziel;
    step(0);
    CHECK(theCamera.focusInstance == &raziel);
    theCamera.mode = 13;
    step(0);
    CHECK(theCamera.focusInstance == &monster);
    step(FEED);
    steps(2, 0);
    CHECK(theCamera.focusInstance == &raziel);
}

/* The stick, or the pad's four keys, and what the monster gets: his way in the
 * world, from the camera's. Raziel gets nothing. */
static void test_directions(void)
{
    enum { DOWN = 0x2, LEFT = 0x4, RIGHT = 0x8, SLOW = 0x200, KEEP = 0xC000 };
    static const struct { const char *name; long keys; short x, y, yaw; } way[] =
    {
        { "up", UP, 0, -128, 2048 }, { "up and right", UP | RIGHT, 128, -128, 1536 }, { "right", RIGHT, 128, 0, 1024 },
        { "down and right", DOWN | RIGHT, 128, 128, 512 }, { "down", DOWN, 0, 128, 0 }, { "down and left", DOWN | LEFT, -128, 128, 3584 },
        { "left", LEFT, -128, 0, 3072 }, { "up and left", UP | LEFT, -128, -128, 2560 }
    };
    long *command = gameTrackerX.controlCommand[0];
    int i, k;

    for (i = 0; i < COUNT(way) * 2; i++)
    {
        int stick = i & 1, yaw = (way[i / 2].yaw + 300) & 0xFFF;
        long held = (stick ? 0 : way[i / 2].keys) | ((i & 2) ? SLOW : 0);

        start(way[i / 2].name, 6, ENABLED);
        monster.position.z = 70;
        theCamera.lagZ = 300;
        command[1] = command[2] = 0xFFFF;
        command[3] = stick ? way[i / 2].x : 0;
        command[4] = stick ? way[i / 2].y : 0;
        stuck = 1;
        step(held);
        CHECK((walks == 1) && (direction == yaw) && (message == (0x10000000 | ((i & 2) ? 0x1000 : 0))));
        CHECK(abs(vars.destination.x - monster.position.x - (int)lround(sin(yaw * 3.14159265 / 2048) * 1500)) <= 1);
        CHECK(abs(vars.destination.y - monster.position.y + (int)lround(cos(yaw * 3.14159265 / 2048) * 1500)) <= 1);
        CHECK(vars.destination.z == 70);
        CHECK((command[0] == held) && (command[1] == KEEP) && (command[2] == KEEP) && (command[3] == 0) && (command[4] == 0));

        for (k = 0; k < 3; k++)         /* he hears one time that nothing is pushed */
        {
            message = -1;
            step(0);
            CHECK((walks == 1) && (message == ((k == 0) ? 0 : -1)));
        }
    }
}

/* The camera stays on the monster until the scene has a camera of its own. Else the scene starts with a picture of Raziel, who can be far away. */
static void test_scene_camera(void)
{
    static const char *const name[] = { "a scene with its own camera", "a scene without a camera", "the monster dies in the scene", "the monster's room goes in the scene",
        "the scene looks at a thing of its own" };
    int i;

    for (i = 0; i < COUNT(name); i++)
    {
        start(name[i], 6, ENABLED);
        port_uncut_cutscene(1);
        steps(2, 0);
        CHECK(!(raziel.flags & 0x100) && (theCamera.focusInstance == &monster));

        theCamera.focusInstance = (i == 4) ? &lever : theCamera.focusInstance;
        theCamera.mode = ((i == 0) || (i == 4)) ? 5 : 13;
        monster.currentMainState = (i == 2) ? MONSTER_STATE_DEAD : MONSTER_STATE_IDLE;
        raziel.next = (i == 3) ? &lever : &monster;
        step(0);
        CHECK(theCamera.focusInstance == ((i == 1) ? &monster : (i == 4) ? &lever : &raziel));

        theCamera.focusInstance = (i == 0) ? &lever : theCamera.focusInstance;      /* the scene moves it again, and its way back is its own */
        step(0);
        theCamera.mode = 13;
        port_uncut_cutscene(0);
        CHECK(theCamera.focusInstance == (((i == 0) || (i == 4)) ? &lever : &raziel));
        monster.currentMainState = MONSTER_STATE_IDLE;
    }

    start("the next scene, without a monster", 6, ENABLED);
    step(FEED);
    CHECK(!(raziel.flags & 0x100) && (theCamera.focusInstance == &raziel));
    theCamera.focusInstance = &monster;
    port_uncut_cutscene(1);
    theCamera.mode = 5;
    step(0);
    port_uncut_cutscene(0);
    CHECK(theCamera.focusInstance == &monster);
    theCamera.mode = 13;
}

/* A scene that the monster sets off is written for Raziel. He is where he stood when it ends, also if its script moves him after that. */
static void test_cutscene(void)
{
    static const Position stood = { 10, 520, 30 };
    int i;

    start("a cutscene starts", 6, ENABLED);
    raziel.position = stood;
    raziel.rotation.z = 700;
    port_uncut_cutscene(1);
    CHECK(!(raziel.flags & 0x100) && (theCamera.focusInstance == &monster));
    raziel.position.x = 5000;
    raziel.rotation.z = 0;
    shoot(1);
    CHECK(!(raziel.flags & 0x100) && (raziel.position.x == 5000));      /* nobody can be possessed in it */

    scenario = "a cutscene ends";
    port_uncut_cutscene(0);

    for (i = 0; i < 4; i++)
    {
        CHECK((raziel.position.x == ((i < 3) ? stood.x : 5000)) && (raziel.rotation.z == ((i < 3) ? 700 : 0)));
        CHECK((i == 3) || ((raziel.position.y == stood.y) && (raziel.position.z == stood.z) && (raziel.oldPos.x == stood.x)));
        raziel.position.x = 5000;
        raziel.rotation.z = 0;
        step(0);
    }

    scenario = "a cutscene that Raziel sets off himself";
    port_uncut_cutscene(1);
    port_uncut_cutscene(0);
    step(0);
    CHECK(raziel.position.x == 5000);
}

static Level place;
static int asked, deathPosted;     /* the number of a script's .DESTROY, and the game's own death (message 0x40017) */
static const char *hint_text;     /* that the game draws */

static int servant;            /* the Priestess holds the monster */

/* Which monster he takes: the camera is at (0, 0), and he is 500 in front of it.
 * MATH3D_LengthXYZ gives 6% less than the distance along an axis. */
static void test_aim(void)
{
    static const struct { const char *name; short at[2][2]; long held; int state, flags, flags2, takes; long whatAmI; } aim[] =
    {
        { "a monster in range", { { 0, 8900 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 1 },
        { "a monster too far away", { { 0, 9100 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 0 },
        { "55 degrees off the middle", { { 1638, 1147 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 1 },
        { "58 degrees off the middle", { { -1696, 1060 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 0 },
        { "he does not aim", { { 0, 1000 } }, 0x400, MONSTER_STATE_IDLE, 0, 0, 0 },
        { "a dead one", { { 0, 1000 } }, AIM, MONSTER_STATE_GENERALDEATH, 0, 0, 0 },
        { "an impaled one", { { 0, 1000 } }, AIM, MONSTER_STATE_IMPALEDEATH, 0, 0, 0 },
        { "one on a spike", { { 0, 1000 } }, AIM, MONSTER_STATE_TERRAINIMPALEDEATH, 0, 0, 0 },
        { "a hidden one", { { 0, 1000 } }, AIM, MONSTER_STATE_IDLE, 0x800, 0, 0 },
        { "one of the other realm", { { 0, 1000 } }, AIM, MONSTER_STATE_IDLE, 0, 0x4000000, 0 },
        { "the one nearer to the middle", { { 700, 1500 }, { 50, 2000 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 2 },
        { "the nearer one", { { 0, 1500 }, { 0, 2000 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 1 },
        { "a villager", { { 0, 1000 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 1, 0x8008 },
        { "a sluagh", { { 0, 1000 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 1, 0x802 },
        { "Kain", { { 0, 1000 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 0, 0x10002 },
        { "the Priestess", { { 0, 1000 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 0, 0x12008 },
        { "a Turelim behind Turel", { { 0, 1000 }, { 0, 2000 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 2, 0x10402 },
        { "a free soul", { { 0, 1000 } }, AIM, MONSTER_STATE_IDLE, 0, 0, 0, 0x4 }
    };
    int i;

    for (i = 0; i < COUNT(aim); i++)
    {
        stand(aim[i].name, 6, ENABLED);
        monster.position.x = aim[i].at[0][0];
        monster.position.y = aim[i].at[0][1];
        monster.currentMainState = aim[i].state;
        monster.flags = aim[i].flags;
        monster.flags2 = aim[i].flags2;
        attributes.whatAmI = (aim[i].whatAmI != 0) ? aim[i].whatAmI : attributes.whatAmI;

        if (aim[i].at[1][1] != 0)
        {
            other.position.x = aim[i].at[1][0];
            other.position.y = aim[i].at[1][1];
            other.next = &lever;
            monster.next = &other;
        }

        steps(4, aim[i].held);
        gameTrackerX.controlCommand[0][1] = FEED;
        step(aim[i].held | FEED);
        CHECK(gameTrackerX.controlCommand[0][1] == ((aim[i].held == AIM) ? 0 : FEED));      /* the press is not Raziel's */
        steps(100, aim[i].held);
        CHECK(((raziel.flags & 0x100) != 0) == (aim[i].takes != 0));
        CHECK(theCamera.focusInstance == ((aim[i].takes == 0) ? &raziel : (aim[i].takes == 1) ? &monster : &other));
        monster.flags = monster.flags2 = 0;
        monster.currentMainState = MONSTER_STATE_IDLE;
    }

    stand("a servant of the Priestess is not his", 6, ENABLED);
    servant = 1;
    steps(4, AIM);
    gameTrackerX.controlCommand[0][1] = FEED;
    step(AIM | FEED);
    steps(100, AIM);
    CHECK(theCamera.focusInstance == &raziel);
    servant = 0;
}

/* The ability comes from the Priestess' soul. A save from before that has Turel's. */
static void test_ability(void)
{
    static const struct { const char *name; int abilities, has; } saves[] =
    {
        { "all abilities of the release", 0x7F, 0 }, { "the Priestess' soul", 0xFF, 1 }, { "Turel's soul in an old save", 0x17F, 1 }
    };
    int i;

    for (i = 0; i < COUNT(saves); i++)
    {
        stand(saves[i].name, 6, ENABLED);
        abilities = saves[i].abilities;
        shoot(1);
        steps(200, 0);
        CHECK(possesses() == saves[i].has);
    }

    abilities = 0x80;
}

static void test_without_uncut(void)
{
    long *command = gameTrackerX.controlCommand[0];
    long pad[5] = { 0, FEED | ATTACK, 0x1234, 50, -60 };
    int i;

    stand("without -uncut the pad is Raziel's", 6, ENABLED);
    uncut = 0;

    for (i = 0; i < 100; i++)
    {
        pad[0] = AIM | (((i > 5) && (i < 20)) ? FEED : 0);
        memcpy(command, pad, sizeof(pad));
        step(pad[0]);
        CHECK(memcmp(command, pad, sizeof(pad)) == 0);
    }

    CHECK((births == 0) && !possesses() && (raziel.flags == 0) && (player.invincibleTimer == 0) && (clip == STAND) && (shielded == 0));
    uncut = 1;
}

/* The bolt from his hand into the monster */
static void test_shot(void)
{
    static const int rate[] = { 4096, 2048 };
    long *command = gameTrackerX.controlCommand[0];
    int i, frames;

    for (i = 0; i < COUNT(rate); i++)
    {
        int each = 4096 / rate[i];

        stand((i == 0) ? "he holds the bolt, and throws it" : "the same at 60 frames in a second", 6, ENABLED);
        monster.position.x = 700;
        monster.position.y = 4000;
        set_matrix(&monster, 1);
        gameTrackerX.timeMult = rate[i];
        steps(4, AIM);
        steps(40, AIM | FEED);
        CHECK((births == 1) && (bolt.LinkParent == &raziel) && (bolt.ParentLinkNode == 49) && !(raziel.flags & 0x100) && !possesses());
        CHECK((clip == COIL) && (clipMode == 2) && !touches);
        CHECK((ring.instance == &bolt) && (ring.color == 0x802020) && (ring.type == 1) && (glow.instance == &bolt) && (glow.startColor == 0x2FF4040));

        command[1] = THROW | ATTACK | 0x8000;
        command[3] = 50;
        step(AIM | FEED);
        CHECK((command[1] == 0x8000) && (command[3] == 50));        /* he turns, and the game throws nothing */

        glow.startColor = 0;
        halts = 0;
        command[3] = 50;
        step(AIM);
        CHECK((raziel.flags & 0x100) && (command[3] == 0) && (halts == 1));
        CHECK((clip == CAST) && (clipMode == 1));
        steps((CAST_FRAMES * each) - 1, 0);
        CHECK(bolt.LinkParent == &raziel);
        step(0);
        CHECK((bolt.LinkParent == NULL) && (glow.startColor == 0x2FF4040) && (ring.instance == NULL));
        clip = STAND;                   /* the end of the throw (StateHandlerIdle) */
        steps((FLY_FRAMES * each) / 2, 0);
        CHECK(clip == STAND);
        CHECK((abs(bolt.position.x - 350) < 40) && (abs(bolt.position.y - 2250) < 130) && (abs(bolt.scale.x - 2048) < 150));

        frames = until_possessed(0);
        CHECK(abs(frames - ((FLY_FRAMES * each) / 2)) <= 2);
        CHECK((abs(bolt.position.x - 700) < 40) && (abs(bolt.position.y - 4000) < 240) && (bolt.scale.x < 300));
        CHECK((theCamera.focusInstance == &monster) && (clip == STASIS) && (clipMode == 2));
        CHECK((shields == 1) && (shield.instance == &raziel) && (shield.color == 0x802020));
        steps(2, 0);
        CHECK(!bolt_lives() && (births == 1) && (raziel.flags & 0x100));

        step(FEED);
        CHECK(!(raziel.flags & 0x100) && (stands == 3) && (shields == 0));
    }

    stand("a tap of Feed, and he lets go of all", 6, ENABLED);
    shoot(1);
    frames = until_possessed(0);
    CHECK((theCamera.focusInstance == &monster) && (births == 1) && (frames >= CAST_FRAMES + FLY_FRAMES - 1) && (frames <= CAST_FRAMES + FLY_FRAMES + 2));

    stand("the end of the aim does not end the throw", 6, ENABLED);
    shoot(3);
    steps(3, 0);
    CHECK((player.State.SectionList[0].Process == StateHandlerIdle) && (clip == CAST));

    stand("he throws the force already", 6, ENABLED);
    steps(4, AIM);
    player.State.SectionList[1].Process = StateHandlerThrow2;
    step(AIM);
    steps(3, AIM | FEED);
    CHECK(births == 0);
    his_state(StateHandlerIdle);
    shoot(1);
    CHECK(births == 1);

    stand("he stops the aim with the bolt in his hand", 6, ENABLED);
    shoot(10);
    steps(2, FEED);
    CHECK(!bolt_lives() && !(raziel.flags & 0x100) && (stands == 3));
    CHECK((until_possessed(0) == 300) && (births == 1));

    stand("nobody is there", 6, ENABLED);
    monster.position.y = -1000;
    shoot(5);
    steps(CAST_FRAMES + 2, AIM);
    CHECK(bolt_lives() && (bolt.LinkParent == NULL) && !(raziel.flags & 0x100));    /* he can go on */
    CHECK((abs(bolt.xVel) < 5) && (bolt.yVel > 300) && (bolt.zVel == 0));
    player.State.SectionList[0].Process = moves;            /* a step, and he stands again */
    step(0);
    player.State.SectionList[0].Process = StateHandlerIdle;
    clip = STAND;
    step(0);
    CHECK(bolt_lives() && (clip == STAND));
    steps(40, 0);
    CHECK(!bolt_lives() && !possesses());
    monster.position.y = 1000;
    shoot(1);
    until_possessed(AIM);
    CHECK((theCamera.focusInstance == &monster) && (births == 2));

    stand("nobody is there, and a wall is near", 6, ENABLED);
    monster.position.y = -1000;
    wall = 2500;
    shoot(1);
    steps(CAST_FRAMES + 2, 0);
    CHECK(bolt_lives());

    for (i = 0; bolt_lives() && (i < 100); i++)
    {
        step(0);
    }

    CHECK((bolt.position.y > wall - 344) && (bolt.position.y < wall + (344 * 3)));     /* the wall hides its last steps */
    wall = 32767;

    stand("a wall is between them", 6, ENABLED);
    ledge = 1000;
    shoot(1);
    CHECK(until_possessed(AIM) == 300);

    for (i = 0; i < PRIESTESS_WORSHIPPERS; i++)
    {
        stand("one sees the worshippers of undrct17 behind their bars", 6, ENABLED);
        ledge = 1000;
        monster.introUniqueID = PRIESTESS_WORSHIPPER + i;
        shoot(1);
        CHECK(until_possessed(AIM) < 300);
    }

    stand("he sees over a ledge", 6, ENABLED);
    ledge = 250;
    shoot(1);
    CHECK(until_possessed(AIM) < 300);

    stand("a loaded game gives the bolt's number to another thing", 6, ENABLED);
    shoot(3);
    bolt.parent = &lever;
    steps(2, AIM | FEED);
    CHECK(!(bolt.flags & 0x20) && bolt_lives() && (stands == 3));
    list.first = &raziel;
    bolt.extraData = NULL;

    stand("the game has no bolt", 6, ENABLED);
    objectAccess[19].object = NULL;
    shoot(1);
    CHECK((until_possessed(AIM) == 300) && !(raziel.flags & 0x100) && (clip == STAND));
}

typedef struct
{
    long held;
    int frames;
    void *state;        /* of his, in place of the one that raziel_frame gives */
} KeyStep;

/* Feed and the aim in each order, and what else he does. Only a Raziel who aims has the bolt, and only he throws it. */
static void test_orders(void)
{
    enum { Q = 0x400, PAUSE = 0x10000, LOADS = 4 };
    static const struct { const char *name; int bolts, takes; KeyStep keys[LOADS]; } order[] =
    {
        { "the aim, then Feed", 1, 1, { { AIM, 15 }, { AIM | FEED, 25 }, { AIM, 10 } } },
        { "Feed before the aim", 0, 0, { { FEED, 10, feeds }, { AIM | FEED, 25, feeds }, { AIM, 10 } } },
        { "Feed and the aim in one frame", 1, 1, { { AIM | FEED, 25 }, { AIM, 10 } } },
        { "Feed a frame after the aim", 1, 1, { { AIM, 1 }, { AIM | FEED, 25 }, { AIM, 10 } } },
        { "a tap, and all let go of in one frame", 1, 1, { { AIM, 15 }, { AIM | FEED, 3 } } },
        { "the aim let go of, Feed held", 1, 0, { { AIM, 15 }, { AIM | FEED, 25 }, { FEED, 20 } } },
        { "the aim let go of a frame before Feed", 1, 0, { { AIM, 15 }, { AIM | FEED, 25 }, { FEED, 1 } } },
        { "all let go of in one frame", 1, 1, { { AIM, 15 }, { AIM | FEED, 25 } } },
        { "one trigger", 0, 0, { { Q, 15 }, { Q | FEED, 25 } } },
        { "one trigger let go of, Feed held", 1, 0, { { AIM, 15 }, { AIM | FEED, 25 }, { Q | FEED, 20 } } },
        { "he runs", 0, 0, { { UP, 20, moves }, { UP | AIM, 3, moves }, { UP | AIM | FEED, 25, moves }, { UP | AIM, 15, moves } } },
        { "he runs, and lets go of the aim", 0, 0, { { UP, 20, moves }, { UP | AIM | FEED, 25, moves }, { UP | FEED, 15, moves } } },
        { "he comes down from a jump before he lets go", 1, 1, { { UP, 10, moves }, { AIM | FEED, 12, moves }, { AIM | FEED, 12 }, { AIM, 10 } } },
        { "he comes down after he lets go", 0, 0, { { UP, 10, moves }, { AIM | FEED, 12, moves }, { AIM, 10 } } },
        { "he strikes first", 1, 1, { { ATTACK, 12, moves }, { AIM | FEED, 8, moves }, { AIM | FEED, 12 }, { AIM, 10 } } },
        { "he turns with the bolt", 1, 1, { { AIM, 15 }, { AIM | FEED, 20 }, { UP | AIM | FEED, 25 }, { AIM, 10 } } },
        { "a new aim with Feed still held", 2, 1, { { AIM | FEED, 25 }, { FEED, 20 }, { AIM | FEED, 25 }, { AIM, 10 } } },
        { "all let go of in the pause", 1, 0, { { AIM | FEED, 25 }, { PAUSE | AIM | FEED, 5 }, { PAUSE, 20 } } },
        { "Feed let go of in the pause", 1, 1, { { AIM | FEED, 25 }, { PAUSE | AIM, 20 }, { AIM, 10 } } },
        { "a pause with all held", 1, 1, { { AIM | FEED, 25 }, { PAUSE | AIM | FEED, 20 }, { AIM | FEED, 5 } } },
        { "he is hit", 1, 0, { { AIM | FEED, 25 }, { AIM | FEED, 10, is_hit } } },
        { "he is hit as he lets go", 1, 0, { { AIM | FEED, 25 }, { AIM | FEED, 1, is_hit }, { AIM, 10 } } },
        { "he swims", 0, 0, { { AIM, 15, in_the_water }, { AIM | FEED, 25, in_the_water } } },
        { "he falls in the water", 1, 0, { { AIM | FEED, 25 }, { AIM | FEED, 10, in_the_water } } },
        { "the glyph menu", 1, 0, { { AIM | FEED, 25 }, { AIM | FEED, 10, in_the_menu }, { AIM, 1, in_the_menu } } }
    };
    int i, k, rate;

    for (i = 0; i < COUNT(order) * 2; i++)
    {
        rate = (i & 1) + 1;
        stand(order[i / 2].name, 6, ENABLED);
        gameTrackerX.timeMult = 4096 / rate;

        for (k = 0; (k < LOADS) && (order[i / 2].keys[k].frames != 0); k++)
        {
            const KeyStep *key = &order[i / 2].keys[k];
            int n;

            his_state((key->state != NULL) ? key->state : (player.State.SectionList[0].Process == StateHandlerLookAround) ? StateHandlerLookAround : StateHandlerIdle);
            gameTrackerX.gameMode = (key->held & PAUSE) ? 6 : 0;

            for (n = 0; n < key->frames; n++)
            {
                long *command = gameTrackerX.controlCommand[0];

                command[1] = FEED;
                step(key->held & ~PAUSE);
                CHECK((key->held & PAUSE) || ((key->held & AIM) != AIM) || !(command[1] & FEED));       /* he does not feed */
                CHECK((bolt.LinkParent == NULL) || !bolt_lives() || (key->state == NULL) || (n == 0));
            }
        }

        gameTrackerX.gameMode = 0;
        his_state(StateHandlerIdle);
        CHECK(births == order[i / 2].bolts);
        CHECK((until_possessed(0) < 300) == order[i / 2].takes);
        CHECK(births == order[i / 2].bolts);
    }
}

/* What can happen while the bolt flies, and while he throws it */
static void test_shot_ends(void)
{
    static const char *const name[] = { "the monster dies", "the monster leaves", "the monster is not drawn", "a cutscene starts", "possession is turned off", "the bolt's room goes",
        "the realm changes" };
    int i;

    for (i = 0; i < COUNT(name) * 2; i++)
    {
        int early = i & 1;

        stand(name[i / 2], 6, ENABLED);
        shoot(1);
        steps(early ? 3 : CAST_FRAMES + 10, AIM);
        CHECK((raziel.flags & 0x100) && (monster.flags2 & 0x80) && ((bolt.LinkParent != NULL) == early));

        switch (i / 2)
        {
        case 0: monster.currentMainState = MONSTER_STATE_GENERALDEATH; break;
        case 1: raziel.next = &lever; break;
        case 2: monster.matrix = NULL; break;
        case 3: port_uncut_cutscene(1); break;
        case 4: abilities = 0x7F; break;
        case 5: list.first = &raziel; bolt.extraData = NULL; break;
        case 6: monster.flags2 |= 0x4000000; break;
        }

        steps(120, 0);
        CHECK(!bolt_lives() && !possesses() && !(raziel.flags & 0x100) && (shielded == 0) && (births == 1));
        CHECK((i / 2 == 1) || !(monster.flags2 & 0x80));
        port_uncut_cutscene(0);
        abilities = 0x80;
        monster.flags2 = 0;
        monster.currentMainState = MONSTER_STATE_IDLE;
    }
}

/* INSTANCE_Deactivate: a monster far from the camera sleeps */
static void test_sleeper(void)
{
    stand("a sleeping monster", 6, ENABLED);
    monster.flags2 = 0x20000001;
    shoot(1);
    step(AIM);
    CHECK(monster.flags2 & 0x80);
    until_possessed(AIM);
    CHECK(theCamera.focusInstance == &monster);

    stand("one that sleeps and is hidden", 6, ENABLED);
    monster.flags2 = 0x20000001;
    monster.flags = 0x40000;
    shoot(1);
    CHECK(until_possessed(AIM) == 300);
    monster.flags = monster.flags2 = 0;
}

/* For the game the bolt is what he holds. Then it is the spear again. */
static void test_held(void)
{
    stand("he has a spear", 6, ENABLED);
    held = &spear;
    shoot(3);
    CHECK(holdsAgain == 0);
    until_possessed(AIM);
    CHECK(holdsAgain == 1);

    stand("he has a spear, and stops the aim", 6, ENABLED);
    held = &spear;
    shoot(3);
    step(FEED);
    CHECK(holdsAgain == 1);
}

/* His own states have clips. Nothing hurts him while he is away. */
static void test_poses(void)
{
    enum { BORED = 24, SAFE = 8192 };       /* the longest frame that the game counts */

    start("he does not get bored", 6, ENABLED);
    clip = BORED;
    step(0);
    CHECK((clip == STASIS) && (player.invincibleTimer > SAFE));
    player.invincibleTimer = 99999;
    step(0);
    CHECK(player.invincibleTimer == 99999);
    player.invincibleTimer = 0;
    step(FEED);
    step(0);
    CHECK((player.invincibleTimer == 0) && (stands == 3));
    step(0);
    CHECK(stands == 3);

    start("something else moves him", 6, ENABLED);
    player.State.SectionList[0].Process = is_hit;
    clip = BORED;
    step(0);
    CHECK((clip == BORED) && (player.invincibleTimer > SAFE));
    step(FEED);
    player.State.SectionList[0].Process = StateHandlerIdle;
    step(0);
    CHECK((stands == 0) && (clip == BORED));

    start("he still aims", 6, ENABLED);
    his_state(StateHandlerLookAround);
    clip = STAND;
    step(AIM);
    CHECK(clip == STASIS);
    scenario = "he aims in the water";
    player.returnState = in_the_water;
    clip = STAND;
    step(AIM);
    CHECK(clip == STAND);
}

/* MATH3D_LengthXYZ gives 6% less than these distances */
static void test_link(void)
{
    static const struct { const char *name; short far; int warns, breaks; } link[] =
    {
        { "near enough", 10550, 0, 0 }, { "the link gets weak", 10750, 1, 0 }, { "as far as he can go", 12650, 1, 0 }, { "the link breaks", 12900, 0, 1 }
    };
    int i;

    for (i = 0; i < COUNT(link); i++)
    {
        start(link[i].name, 6, ENABLED);
        monster.position.y = raziel.position.y + link[i].far;
        gameTrackerX.gameFramePassed = 0;
        step(0);
        CHECK(dust == 0);               /* one in 1/30 s, also at 60 frames in a second */
        gameTrackerX.gameFramePassed = 1;
        steps(3, 0);
        CHECK((dust == (link[i].warns ? 3 : 0)) && (possesses() == !link[i].breaks) && (shields == !link[i].breaks));
    }
}

/* A room with a place for a sacrifice: its marker 1 is at the monster, and `altar` is its event 1 */
static Event altar, wrong_event = { .eventNumber = 2 };
GlobalSaveTracker *GlobalSave;
static GlobalSaveTracker save;

static void make_place(long unit, Position marker)
{
    static Intro intros[] = { { .name = "marker", .intronum = 2, .position = { 9000, 9000, 0 } }, { .name = "campath", .intronum = 1 }, { .name = "marker", .intronum = 1 } };
    static Terrain terrain = { .introList = intros, .numIntros = COUNT(intros) };
    static struct { long count; Event *event[2]; } events = { 2, { &wrong_event, &altar } };

    lever.position.y = 9000;
    GlobalSave = &save;
    save.flags = 0;
    HINT_ResetHint();
    altar = (Event){ .eventNumber = 1 };
    place = (Level){ .streamUnitID = unit, .terrain = &terrain, .PuzzleInstances = (EventPointers *)&events };
    intros[2].position = marker;
}

static void start_place(const char *name, long unit, const char *enemy, int num)
{
    start(name, 6, ENABLED);
    make_place(unit, monster.position);
    strcpy(monster.introName, enemy);
    monster.introNum = num;
    monster.currentStreamUnitID = monster.birthStreamUnitID = unit;
    swings = 0;
}

/* A level script's <monster> .DESTROY, through the game's own code */
static void test_deaths(void)
{
    static const struct { const char *name; short number, asked, posted; } row[] =
    {
        { "a sacrifice", 265, 1, -1 }, { "the soul waits", 266, 1, -1 }, { "the soul flies", 267, 1, -1 },
        { "the game's sixth death", 261, 1, 5 }, { "the game's last death", 264, 1, 8 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        InstanceObject victim = { &monster, ATTR_DESTROY };
        PCodeStack stack = { 0 };

        stand(row[i].name, 6, ENABLED);
        EVENT_AddNumberToStack(&stack, row[i].number, 0);
        asked = 0;
        deathPosted = -1;
        EVENT_DoInstanceAction(&victim, &stack.stack[0], NULL);
        CHECK((asked == row[i].number) && (deathPosted == row[i].posted));
    }
}

static int prompt(void)
{
    return (HINT_GetCurrentHint() != -1) && (strstr(port_hint_text("the disc's"), "sacrifice") != NULL);
}

static void test_sacrifice(void)
{
    static const struct { const char *name; long unit; const char *enemy; int num, x, z, done, victim, born, works; } row[] =
    {
        { "the Skinner at the altar", -10920, "skinner", 0, 0, 0, 0, 0, -10920, 1 }, { "the first hunter at the forge", 3408, "hunter", 1, 0, 0, 0, 0, 3408, 1 },
        { "the second hunter at the forge", 3408, "hunter", 2, 0, 0, 0, 0, 3408, 1 }, { "at the edge", -10920, "skinner", 0, 300, -600, 0, 0, -10920, 1 },
        { "beside the altar", -10920, "skinner", 0, 330, 0, 0, 0, -10920, 0 }, { "far below the altar", -10920, "skinner", 0, 0, -700, 0, 0, -10920, 0 },
        { "far over the altar", -10920, "skinner", 0, 0, 700, 0, 0, -10920, 0 }, { "another enemy", 3408, "sluagh", 1, 0, 0, 0, 0, 3408, 0 },
        { "the other place's enemy", -10920, "hunter", 1, 0, 0, 0, 0, -10920, 0 }, { "an enemy of another room", 3408, "hunter", 1, 0, 0, 0, 0, 3407, 0 },
        { "another room", 77, "hunter", 1, 0, 0, 0, 0, 77, 0 }, { "the glyph is there already", -10920, "skinner", 0, 0, 0, 1, 0, -10920, 0 },
        { "one was sacrificed already", 3408, "hunter", 2, 0, 0, 0, 2, 3408, 0 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        start_place(row[i].name, row[i].unit, row[i].enemy, row[i].num);
        monster.position.x += row[i].x;
        monster.position.z += row[i].z;
        monster.birthStreamUnitID = row[i].born;
        altar.eventVariables[0] = row[i].done;
        altar.eventVariables[1] = row[i].victim;
        step(0);
        CHECK(prompt() == row[i].works);
        step(ATTACK);
        CHECK(altar.eventVariables[1] == (row[i].works ? row[i].num + 1 : row[i].victim));
        CHECK((swings == !row[i].works) && (wrong_event.eventVariables[1] == 0) && !prompt());
        steps(3, ATTACK);
        CHECK(swings == !row[i].works);     /* one press */
    }

    swings = 0;

    start_place("he comes with Attack held", -10920, "skinner", 0);
    monster.position.x += 1000;
    step(ATTACK);
    monster.position.x -= 1000;
    steps(3, ATTACK);
    CHECK((altar.eventVariables[1] == 0) && prompt());
    swings = 0;

    start_place("the hint goes when he leaves, and comes back", -10920, "skinner", 0);
    gameTrackerX.playerInstance->currentStreamUnitID = -10920;
    step(0);

    for (i = 0; i < 40; i++)            /* the hint is all the way in */
    {
        EVENT_ProcessHints();
        step(0);
    }

    CHECK(prompt() && (hint_text != NULL) && (strstr(hint_text, "sacrifice") != NULL));
    monster.position.x += 1000;

    for (i = 0; i < 40; i++)
    {
        step(0);
        EVENT_ProcessHints();
    }

    CHECK(HINT_GetCurrentHint() == -1);
    monster.position.x -= 1000;
    step(0);
    CHECK(prompt());

    start_place("Feed while the hint comes in", -10920, "skinner", 0);
    step(0);
    step(FEED);
    CHECK(!possesses() && (HINT_GetCurrentHint() == -1));

    start_place("a cutscene finds no hint to bring back", 3408, "hunter", 1);
    step(0);
    port_uncut_cutscene(1);
    CHECK(HINT_GetCurrentHint() == -1);
    port_uncut_cutscene(0);

    start_place("another hint stays when he goes", -10920, "skinner", 0);
    monster.position.x += 1000;
    HINT_StartHint(12);
    step(0);
    CHECK((HINT_GetCurrentHint() == 12) && (strcmp(port_hint_text("the disc's"), "the disc's") == 0));
    step(FEED);
    CHECK(HINT_GetCurrentHint() == 12);

    start_place("a letterbox has no hints", -10920, "skinner", 0);
    save.flags = 1;
    step(0);
    CHECK(HINT_GetCurrentHint() == -1);
    step(ATTACK);
    CHECK((altar.eventVariables[1] == 1) && (swings == 0));

    place = (Level){ 0 };
}

static language_t language = language_english;
static int spirit;

int port_uncut_in_material(void)
{
    return !spirit;
}

/* The Priestess' hall: `altar` is its gate's event. The hint is there from her death until his first possession in it. */
static void test_possession_hint(void)
{
    static const struct { const char *name; long unit; int gate, possessed, shows; } row[] =
    {
        { "she lives", PRIESTESS_HALL, 0, 0, 0 }, { "she is dead", PRIESTESS_HALL, 1, 0, 1 }, { "he has possessed one there", PRIESTESS_HALL, 1, 1, 0 },
        { "one door is open", PRIESTESS_HALL, 2, 0, 0 }, { "another room", 77, 1, 0, 0 }
    };
    static const struct { language_t language; const char *text; } words[] =
    {
        { language_english, "\x12+\x14 + { to possess" }, { language_french, "\x12+\x14 + { pour prendre possession" }, { language_german, "\x12+\x14 + { um besitz zu ergreifen" },
        { language_italian, "\x12+\x14 + { per possedere" }, { language_spanish, "\x12+\x14 + { para poseer" }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        start_place(row[i].name, row[i].unit, "wrshp", 5);
        raziel.currentStreamUnitID = row[i].unit;
        altar.eventVariables[0] = row[i].gate;
        altar.eventVariables[PRIESTESS_POSSESSED] = row[i].possessed;
        list.first = &raziel;           /* he possesses nobody */
        port_uncut_possession_hint(0);
        CHECK((HINT_GetCurrentHint() != -1) == row[i].shows);
    }

    start_place("she is dead", PRIESTESS_HALL, "wrshp", 5);
    raziel.currentStreamUnitID = PRIESTESS_HALL;
    altar.eventVariables[0] = 1;
    port_uncut_possession_hint(0);

    for (i = 0; i < COUNT(words); i++)
    {
        language = words[i].language;
        CHECK(strcmp(port_hint_text("the disc's"), words[i].text) == 0);
    }

    language = language_english;
    scenario = "he possesses one";
    port_uncut_possession_hint(1);
    CHECK((altar.eventVariables[PRIESTESS_POSSESSED] == 1) && (altar.eventVariables[0] == 1));

    for (i = 0; i < 40; i++)
    {
        EVENT_ProcessHints();
        port_uncut_possession_hint(0);
    }

    CHECK(HINT_GetCurrentHint() == -1);

    start_place("he is a spirit", PRIESTESS_HALL, "wrshp", 5);
    raziel.currentStreamUnitID = PRIESTESS_HALL;
    altar.eventVariables[0] = spirit = 1;
    port_uncut_possession_hint(0);
    CHECK(HINT_GetCurrentHint() == -1);
    spirit = 0;
    port_uncut_possession_hint(0);
    CHECK(HINT_GetCurrentHint() != -1);

    start_place("he goes out of the hall", PRIESTESS_HALL, "wrshp", 5);
    raziel.currentStreamUnitID = PRIESTESS_HALL;
    altar.eventVariables[0] = 1;
    port_uncut_possession_hint(0);
    raziel.currentStreamUnitID = 77;

    for (i = 0; i < 40; i++)
    {
        port_uncut_possession_hint(0);
        EVENT_ProcessHints();
    }

    CHECK((HINT_GetCurrentHint() == -1) && (altar.eventVariables[PRIESTESS_POSSESSED] == 0));

    start_place("another hint stays", PRIESTESS_HALL, "wrshp", 5);
    raziel.currentStreamUnitID = PRIESTESS_HALL;
    altar.eventVariables[0] = 1;
    HINT_StartHint(12);
    port_uncut_possession_hint(0);
    CHECK(HINT_GetCurrentHint() == 12);

    start_place("a letterbox has no hints", PRIESTESS_HALL, "wrshp", 5);
    raziel.currentStreamUnitID = PRIESTESS_HALL;
    altar.eventVariables[0] = 1;
    save.flags = 1;
    port_uncut_possession_hint(0);
    CHECK(HINT_GetCurrentHint() == -1);

    place = (Level){ 0 };
}

int port_uncut_reaver_amplifies(void) { return 0; }

Instance *RAZIEL_QueryEngagedInstance(int index)
{
    (void)index;

    return NULL;
}

/* The Water Forge, which was not used, with Raziel at its marker 1. game/hints.c has the rules of all forges */
static void test_forge(void)
{
    enum { IMBUE = HINT_IMBUE, WATER_FORGE = 21429 };

    start_place("he possesses an enemy beside a forge", WATER_FORGE, "hunter", 1);
    place.terrain->introList[2].position = raziel.position;
    raziel.currentStreamUnitID = WATER_FORGE;
    abilities = 0x80 | ABILITY_REAVER;
    steps(3, 0);
    CHECK(possesses() && (HINT_GetCurrentHint() == -1));
    step(FEED);
    step(0);
    CHECK(!possesses() && (HINT_GetCurrentHint() == IMBUE));

    scenario = "the scene of the forge finds no hint to bring back";       /* the hint is still on its way in */
    port_uncut_cutscene(1);
    CHECK(HINT_GetCurrentHint() == -1);
    port_uncut_cutscene(0);

    place = (Level){ 0 };
    abilities = 0x80;
}

/* The option "hints" is off */
static void test_hints_off(void)
{
    int i;

    start_place("no hint at the altar, and the press still sacrifices", -10920, "skinner", 0);
    port_settings.hints = 0;
    steps(3, 0);
    CHECK(HINT_GetCurrentHint() == -1);
    step(ATTACK);
    CHECK((altar.eventVariables[PLACE_VICTIM] == 1) && (swings == 0));
    port_settings.hints = 1;

    start_place("a hint of the disc stays at the altar", -10920, "skinner", 0);
    port_settings.hints = 0;
    HINT_StartHint(12);
    steps(3, 0);
    CHECK(HINT_GetCurrentHint() == 12);
    port_settings.hints = 1;

    for (i = 0; i < 2; i++)
    {
        start_place("the altar: off in the pause, and on again", -10920, "skinner", 0);
        steps(1 + 40 * i, 0);           /* the hint still comes in, or is there */
        CHECK(prompt());
        port_settings.hints = 0;
        step(0);
        CHECK(HINT_GetCurrentHint() == -1);
        port_settings.hints = 1;
        step(0);
        CHECK(prompt());
    }

    start_place("the Priestess' hall: off in the pause, and on again", PRIESTESS_HALL, "wrshp", 5);
    step(FEED);
    raziel.currentStreamUnitID = PRIESTESS_HALL;
    altar.eventVariables[0] = 1;
    step(0);
    CHECK(HINT_GetCurrentHint() == HINT_POSSESS);
    port_settings.hints = 0;
    steps(3, 0);
    CHECK(HINT_GetCurrentHint() == -1);
    port_settings.hints = 1;
    step(0);
    CHECK(HINT_GetCurrentHint() == HINT_POSSESS);

    place = (Level){ 0 };
}

int main(void)
{
    test_directions();
    test_scene_camera();
    test_cutscene();
    test_sacrifice();
    test_possession_hint();
    test_forge();
    test_hints_off();
    test_deaths();
    test_aim();
    test_ability();
    test_without_uncut();
    test_shot();
    test_orders();
    test_shot_ends();
    test_sleeper();
    test_held();
    test_poses();
    test_link();
    test_lever();
    test_leaving();
    test_hands();
    test_other_switches();
    test_awake();
    test_camera();
    test_body();
    test_pause();
    test_other_game();
    puts("PASS possession");

    return 0;
}

/* --- the rest of the game --- */

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

void port_kain3_lights(void)
{
}

int port_uncut_spirit_script(Instance *instance, long number)
{
    CHECK(instance == &monster);
    asked = number;

    return number >= 265;
}

int port_ending_script(Instance *instance, long number)
{
    (void)instance;
    (void)number;

    return 0;
}

/* the hint's box (EVENT.c) */
char *localstr_get(localstr_t id)
{
    CHECK((id == 108) || (id == LOCALSTR_Hint12));

    return "the disc's";
}

language_t localstr_get_language(void)
{
    return language;
}

const char *port_button_text(const char *text) { return text; }

char *port_text(int id) { (void)id; return ""; }

void FONT_FontPrintCentered(char *text, long y)
{
    static char copy[128];

    CHECK((y >= 200) && (y <= 252));

    if (strcmp(text, "$\n") != 0)
    {
        hint_text = strcpy(copy, text);
    }
}

int FONT_GetStringWidth(char *text)
{
    return (int)strlen(text);
}

void DisplayHintBox(int width, int y)
{
    (void)width;
    (void)y;
}

int port_uncut_priestess_servant(Instance *instance)
{
    return servant && (instance == &monster);
}

/* a wall between them, up to this height over their hips */
int port_uncut_turel_line(Level *level, Position *from, Position *to, int type)
{
    (void)level;
    CHECK(type == 1);

    return (from->z < raziel.position.z + 300 + ledge) || (to->z < monster.position.z + 300 + ledge);
}

Level *STREAM_GetLevelWithID(long id)
{
    return (id == place.streamUnitID) ? &place : NULL;
}

Instance *INSTANCE_BirthObject(Instance *parent, Object *born, int modelNum)
{
    CHECK((parent == &raziel) && (born == &boltObject) && (modelNum == 0));
    memset(&bolt, 0, sizeof(bolt));
    memset(&boltData, 0, sizeof(boltData));
    bolt.object = born;
    bolt.data = &boltProperties;
    bolt.extraData = &boltData;
    bolt.introUniqueID = 8000 + births++;
    bolt.scale.x = bolt.scale.y = bolt.scale.z = 4096;
    bolt.parent = parent;
    touches = 1;
    bolt.next = list.first;
    list.first = &bolt;

    return &bolt;
}

void INSTANCE_LinkToParent(Instance *instance, Instance *parent, int node)
{
    instance->LinkParent = parent;
    instance->ParentLinkNode = node;
}

void INSTANCE_UnlinkFromParent(Instance *instance)
{
    instance->LinkParent = NULL;
}

void INSTANCE_KillInstance(Instance *instance)
{
    CHECK(instance == &bolt);
    instance->flags |= 0x20;
}

void G2EulerAngles_FromMatrix(G2EulerAngles *euler, G2Matrix *source, long orderEnum)
{
    (void)source;
    (void)orderEnum;
    memset(euler, 0, sizeof(*euler));
}

Instance *razGetHeldItem(void)
{
    return held;
}

void PHYSICS_CheckLineInWorld(Instance *instance, PCollideInfo *line)
{
    CHECK((instance == &raziel) && (line->newPoint->vy > line->oldPoint->vy));
    line->newPoint->vy = (line->newPoint->vy > wall) ? wall : line->newPoint->vy;
}

void COLLIDE_SegmentCollisionOff(Instance *instance, int segment)
{
    CHECK((instance == &bolt) && (segment < boltModel.numSegments));
    touches &= (segment != 0);      /* its one sphere */
}

void PhysicsMove(Instance *instance, Position *position, long time)
{
    position->x += (instance->xVel * time) / 4096;
    position->y += (instance->yVel * time) / 4096;
    position->z += (instance->zVel * time) / 4096;
}

void PhysicsSetVelFromZRot(Instance *instance, short angle, long magnitude)
{
    instance->xVel = (rsin(angle) * magnitude) / 4096;
    instance->yVel = -(rcos(angle) * magnitude) / 4096;
}

FXForceFieldEffect *FX_StartFField(Instance *instance, int size, Position *offset, int size_diff, int size_change, int deg_change, long color)
{
    FXForceFieldEffect *field = (instance == &raziel) ? &shield : &ring;

    (void)offset;
    (void)size_change;
    (void)deg_change;
    CHECK(size > size_diff);
    shields += (instance == &raziel);
    shielded += (instance == &raziel);
    field->instance = instance;
    field->color = color;
    field->type = 0;

    return field;
}

void FX_EndFField(Instance *instance)
{
    shields -= (instance == &raziel);
}

void FX_EndInstanceEffects(Instance *instance)
{
    CHECK(instance == &bolt);
    ring.instance = NULL;
    glow.instance = NULL;
}

FXParticle *FX_StartGenericParticle(Instance *instance, int num, int segOverride, int lifeOverride, int InitFlag)
{
    CHECK((num == 0) && (segOverride == 0) && (lifeOverride == 0) && (InitFlag == 0));
    glow.instance = instance;
    glow.startColor = 0x2505050;

    return &glow;
}

void FX_MakeSoulDust(Instance *instance, short segment)
{
    CHECK((instance == &monster) && (segment == 1));
    dust++;
}

/* his states are names here */
void StateHandlerIdle(CharacterState *In, int CurrentSection, intptr_t Data) { (void)In; (void)CurrentSection; (void)Data; CHECK(!"called"); }
void StateHandlerLookAround(CharacterState *In, int CurrentSection, intptr_t Data) { (void)In; (void)CurrentSection; (void)Data; CHECK(!"called"); }

void StateHandlerThrow2(CharacterState *In, int CurrentSection, intptr_t Data) { (void)In; (void)CurrentSection; (void)Data; CHECK(!"called"); }

void StateInitIdle(CharacterState *In, int CurrentSection, intptr_t Ptr)
{
    CHECK((In == &player.State) && (CurrentSection == stands % 3) && (Ptr == 0));
    stands++;
    clip = STAND;
}

int G2EmulationQueryAnimation(CharacterState *In, int CurrentSection)
{
    CHECK((In == &player.State) && (CurrentSection == 0));

    return clip;
}

void G2EmulationSwitchAnimationCharacter(CharacterState *In, int NewAnim, int NewFrame, int Frames, int Mode)
{
    (void)Frames;
    CHECK((In == &player.State) && (NewFrame == 0));
    clip = NewAnim;
    clipMode = Mode;
}

intptr_t SetObjectThrowData(void *target, SVector *angularVel, unsigned short type, unsigned short spinType, unsigned short speed, short gravity, short zVel, short initialXRot)
{
    static evObjectThrowData data;

    CHECK((angularVel == NULL) && (spinType == THROW_SPIN_TYPE_NONE) && (gravity == 0));
    data.type = type;
    data.spinType = spinType;
    data.speed = speed;
    data.zVel = zVel;
    data.initialXRot = initialXRot;

    if (type == THROW_TYPE_TARGET)
    {
        data.data.target = target;
    }
    else
    {
        data.data.position = *(Position *)target;
    }

    return (intptr_t)&data;
}

intptr_t SetObjectBirthProjectileData(Instance *instance, int joint, int type)
{
    static evObjectBirthProjectileData data;

    CHECK((instance == &raziel) && (joint == 49) && (type == 2));

    return (intptr_t)&data;
}

void port_qol_reaver_projectile_light(Instance *instance)
{
    (void)instance;
}

unsigned long INSTANCE_Query(Instance *instance, int query)
{
    if ((instance == &raziel) && (query == queryRazielAbilities))
    {
        return abilities;
    }

    if ((instance == &raziel) && (query == queryPlayerAtMaxHealth))
    {
        return 1;
    }

    if (((instance == &monster) || (instance == &other)) && (query == queryWhatAmI))
    {
        return ((MonsterAttributes *)instance->data)->whatAmI;
    }

    return (instance == &lever) ? PhysicalObjectQuery(instance, query) : 0;
}

void INSTANCE_Post(Instance *instance, int id, intptr_t data)
{
    if ((instance == &lever) || (instance == &bolt))
    {
        PhysicalObjectPost(instance, id, data);
    }

    holdsAgain += (instance == &raziel) && (id == 0x100012) && (data == (intptr_t)&spear);

    halts += (instance == &raziel) && (id == 0) && (data >= 4);
    swings += (instance == &monster) && (id == (int)0x80000000);

    message = (instance == &monster) ? id : message;
    deathPosted = (id == 0x40017) ? (int)data : deathPosted;

    if (id == 0x4000E)
    {
        MonsterVars *mv = instance->extraData;

        controlled = (instance == &monster) ? data : controlled;
        mv->mvFlags = (data != 0) ? (mv->mvFlags | 0x4) : (mv->mvFlags & ~0x4);
    }

    if ((instance == &monster) && ((id & 0x10000000) != 0))
    {
        walks++;
        direction = (short)data;

        if (!stuck)
        {
            monster.position.x += (short)lround(sin(data * 3.14159265 / 2048) * stepSize);
            monster.position.y -= (short)lround(cos(data * 3.14159265 / 2048) * stepSize);
        }
    }
}

void MON_PlayAnim(Instance *instance, enum MonsterAnim animtype, int mode)
{
    CHECK((instance == &monster) && (animtype == MONSTER_ANIM_FLIPSWITCH) && (mode == 1));
    clips++;
    clipLeft = CLIP;
    vars.mvFlags |= ANIM_RUNS;
}

void MON_SwitchState(Instance *instance, enum MonsterState state)
{
    CHECK((instance == &monster) && (state == MONSTER_STATE_IDLE));
    idles++;
}

Instance *INSTANCE_Find(long introUniqueID)
{
    Instance *i;

    for (i = list.first; (i != NULL) && (i->introUniqueID != introUniqueID); i = i->next)
    {
    }

    return i;
}

void CAMERA_SetInstanceFocus(Camera *camera, Instance *instance)
{
    camera->focusInstance = instance;
}

short MON_FacingOffset(Instance *instance, Instance *target)
{
    (void)instance;
    (void)target;

    return 0;
}

void STREAM_SetInstancePosition(Instance *instance, evPositionData *data)
{
    instance->position.x = data->x;
    instance->position.y = data->y;
    instance->position.z = data->z;
}

int STREAM_IsMorphInProgress(void)
{
    return 0;
}

void G2EmulationInstanceSetAnimation(Instance *instance, int section, int id, int from, int frames)
{
    (void)instance;
    (void)section;
    (void)from;
    (void)frames;
    CHECK(id < ANIMS);
    playing = id;
    left = PULL;
    played[id]++;
}

void G2EmulationInstanceSetMode(Instance *instance, int section, int mode)
{
    (void)instance;
    (void)section;
    CHECK(mode == 1);
}

void G2EmulationInstancePlayAnimation(Instance *instance)
{
    if ((playing >= 0) && (--left == 0))
    {
        playing = -1;
        PhysobAnimCallback(&instance->anim, 0, G2ANIM_MSG_DONE, 0, 0, instance);
    }
}

void G2AnimSection_SetPaused(G2AnimSection *section)
{
    (void)section;
}
