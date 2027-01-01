/* A hit turns Raziel to the one who hit him (steering mode 10). A fall sets no steering mode, so the second hit of one
 * fall finds that mode still on. The game's real message queue, hit reaction and steering. */
#include "../common/check.h"
#include "../common/raziel_attack.h"
#include "Game/MATH3D.h"
#include "Game/MONSTER/MONLIB.h"

/* more names of RAZIEL.c, for STEERING.c */
static int LastRC;
static G2SVector3 ExtraRotData, *ExtraRot;
#include "Game/RAZIEL/STEERING.c"

Camera theCamera;

enum { TO_ATTACKER = 10, START = 0x100001 };

static Instance raziel, first = { .position = { 0, 1000, 0 } }, second = { .position = { 1000, 0, 0 } };
static long pad[3], command[5];

Instance *razGetHeldWeapon(void)
{
    return NULL;
}

void ResetPhysics(Instance *instance, short gravity)
{
    CHECK((instance == &raziel) && (gravity == -16));
}

int razZeroAxis(long *x, long *y, int radius)
{
    (void)radius;

    CHECK((*x == 0) && (*y == 0));              /* the player holds no direction */

    return 0;
}

void __wrap_G2EmulationSwitchAnimation(CharacterState *In, int CurrentSection, int NewAnim, int NewFrame, int Frames, int Mode)
{
    (void)NewAnim, (void)NewFrame, (void)Frames, (void)Mode;

    CHECK((In == &Raziel.State) && (CurrentSection == 0));
}

G2Bool G2Anim_IsControllerActive(G2Anim *anim, int segNumber, int type)
{
    (void)segNumber, (void)type;

    CHECK(anim == &raziel.anim);

    return G2FALSE;
}

static void hit_by(Instance *enemy)
{
    EnMessageQueueData(&Raziel.State.SectionList[0].Event, START, SetMonsterHitData(enemy, NULL, 4096, 0, 0));
    StateHandlerHitReaction(&Raziel.State, 0, 0);
}

/* where he looks when he had the time to turn */
static int turned(void)
{
    int i;

    for (i = 0; i < 16; i++)
    {
        ProcessMovement(&raziel, command, &gameTrackerX);
    }

    return raziel.rotation.z;
}

int main(void)
{
    gameTrackerX.playerInstance = &raziel;
    gameTrackerX.timeMult = 4096;
    PadData = pad;
    Raziel.State.CharacterInstance = &raziel;

    scenario = "one hit";
    hit_by(&first);
    CHECK((Raziel.steeringMode == TO_ATTACKER) && (turned() == 2048));

    scenario = "a second hit in the same fall";
    hit_by(&second);
    CHECK((Raziel.attackedBy == &second) && (turned() == 1024));

    scenario = "on his feet again";
    SteerSwitchMode(&raziel, 0);
    CHECK((Raziel.attackedBy == NULL) && (turned() == 1024));

    puts("PASS second hit");

    return 0;
}
