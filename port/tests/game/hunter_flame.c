/* A Hunter's flame while Raziel changes the realm (hunter.c, with its fixup). */
#include "common.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/MONSTER/MONSTER.h"
#include "Overlays/hunter/hunter.h"
#include "../common/check.h"

GameTracker gameTrackerX;
FXTracker *gFXT;

enum { MUZZLE = 3 };

static Instance hunter, thrower;
static MATRIX bones[MUZZLE + 1];
static int flames;

Instance *INSTANCE_GetChildLinkedToSegment(Instance *instance, int segment)
{
    CHECK(instance == &hunter);
    (void)segment;

    return &thrower;
}

/* one for each part of the flame */
FX_PRIM *FX_GetPrim(FXTracker *fxTracker)
{
    (void)fxTracker;
    flames++;

    return NULL;
}

int main(void)
{
    static MonsterVars mv;
    static MonsterAttributes attributes;
    static HunterVars vars;

    hunter.extraData = &mv;
    hunter.data = &attributes;
    mv.extraVars = &vars;
    gameTrackerX.timeMult = 4096;

    scenario = "he throws a flame";
    thrower.matrix = bones;
    CHECK((HUNTER_Flamethrow(&hunter, 10, 1, MUZZLE) == 0) && (flames > 0));

    scenario = "the first frame after the spectral realm: no matrices yet";
    thrower.matrix = NULL;
    flames = 0;
    CHECK((HUNTER_Flamethrow(&hunter, 10, 1, MUZZLE) == 0) && (flames == 0) && (vars.endIdx == 1));

    scenario = "then the flame goes on";
    thrower.matrix = bones;
    CHECK((HUNTER_Flamethrow(&hunter, 10, 1, MUZZLE) == 0) && (flames > 0) && (vars.endIdx == 2));

    puts("PASS hunter flame");

    return 0;
}
