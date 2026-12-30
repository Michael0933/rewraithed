/* Raziel's health while he is out of his body (uncut_possession_bolt.c) and in the
 * Smokestack's lava (uncut_lair_lava.c), with the game's HEALTH.c, which RAZIEL.c includes in the same way. */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/GAMEPAD.h"
#include "Game/INSTANCE.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/RAZIEL/RAZLIB.h"
#include "Game/STATE.h"
#include "uncut_possession.h"
#include "uncut_reaver.h"
#include "../../common/check.h"

#include <string.h>

GameTracker gameTrackerX;
GameTracker *gameTracker = &gameTrackerX;
Camera theCamera;
static int ControlFlag;
static ThrowItem force;
static ThrowItem *throws[6] = { [4] = &force };
static RazielData tune = { .throwList = throws, .healthMaterialRate = -30, .healthSpectralRate = 60, .healthInvinciblePostHit = 2, .healthInvinciblePostShunt = 3 };
static RazielData *PlayerData = &tune;
static Player Raziel;

#include "Game/RAZIEL/HEALTH.c"

enum { MATERIAL = 1, SPECTRAL = 2, FULL = 200000, LOW = 60000 };

static Instance body;
static int away;
static int uncut = 1;

int port_uncut_reaver_amplifies(void)
{
    return 0;
}

/* a second, with a blow in the middle of it */
static int second(int plane, int rate)
{
    int i;

    Raziel.CurrentPlane = plane;
    Raziel.HitPoints = (plane == MATERIAL) ? FULL - 20000 : LOW;
    gameTrackerX.timeMult = rate;

    for (i = 0; i < 30 * 4096; i += rate)
    {
        ProcessHealth(&body);

        if (i == 16 * 4096)
        {
            LoseHealth(4096);
            DrainHealth(40960);     /* as a monster's embrace, or a script */
        }
    }

    return Raziel.HitPoints - ((plane == MATERIAL) ? FULL - 20000 : LOW);
}

/* the lava */

enum { SWIM = 0x10, THIS_ROOM = 7, OTHER_ROOM, NOT_LOADED, UNCUT = 1, AWAY = 2, DRY = 4, SHIFTING = 8 };

static int shifts, shifting;

static void test_lava(void)
{
    static const struct { const char *what; int abilities, protection, plane, room, flags, rate, spirit; } touch[] =
    {
        { "the lava makes him a spirit", 0, 0, MATERIAL, THIS_ROOM, UNCUT, 4096, 1 },
        { "also when he can swim", SWIM, 0, MATERIAL, THIS_ROOM, UNCUT, 4096, 1 },
        { "also just after a blow", SWIM, 200000, MATERIAL, THIS_ROOM, UNCUT, 4096, 1 },
        { "also in the shortest frame", SWIM, 0, MATERIAL, THIS_ROOM, UNCUT, 1, 1 },
        { "not beside it", SWIM, 0, MATERIAL, THIS_ROOM, UNCUT | DRY, 4096, 0 },
        { "the water of another room", SWIM, 0, MATERIAL, OTHER_ROOM, UNCUT, 4096, 0 },
        { "a room that is not loaded", SWIM, 0, MATERIAL, NOT_LOADED, UNCUT, 4096, 0 },
        { "a spirit walks in it", SWIM, 0, SPECTRAL, THIS_ROOM, UNCUT, 4096, 0 },
        { "a shift goes on to its end", SWIM, 0, MATERIAL, THIS_ROOM, UNCUT | SHIFTING, 4096, 0 },
        { "nothing hurts the body that he left", SWIM, 0, MATERIAL, THIS_ROOM, UNCUT | AWAY, 4096, 0 },
        { "without -uncut", SWIM, 0, MATERIAL, THIS_ROOM, 0, 4096, 0 }
    };
    static TFace face;
    int i;

    for (i = 0; i < COUNT(touch); i++)
    {
        const int health = (touch[i].plane == MATERIAL) ? FULL - 20000 : LOW;

        scenario = touch[i].what;
        uncut = touch[i].flags & UNCUT;
        away = 0;
        ProcessHealth(&body);           /* the possession of the row before ends */
        away = touch[i].flags & AWAY;
        shifting = touch[i].flags & SHIFTING;
        shifts = 0;
        body.waterFace = (touch[i].flags & DRY) ? NULL : &face;
        body.currentStreamUnitID = touch[i].room;
        Raziel.Abilities = touch[i].abilities;
        Raziel.CurrentPlane = touch[i].plane;
        Raziel.invincibleTimer = touch[i].protection;
        Raziel.HitPoints = health;
        gameTrackerX.timeMult = touch[i].rate;
        ProcessHealth(&body);
        CHECK(shifts == touch[i].spirit);
        CHECK((touch[i].spirit != 0) ? (Raziel.invincibleTimer == 3 * 122880) : (abs(Raziel.HitPoints - health) < 100));     /* the realm's own change */
        body.waterFace = NULL;
    }

    uncut = 1;
    away = 0;
    Raziel.Abilities = 0;
}

int main(void)
{
    static const int rates[] = { 2048, 4096, 8192 };     /* GameTracker.timeMult, up to the longest frame */
    int i, k, own;

    Raziel.HealthScale = 1;
    Raziel.playerEventHistory = 0x1000;
    Raziel.State.SectionList[0].Process = StateHandlerIdle;

    for (i = 0; i < COUNT(rates); i++)
    {
        away = 0;
        Raziel.invincibleTimer = 0;
        scenario = "in his body a blow and the realm take health";
        CHECK(second(MATERIAL, rates[i]) < -20000);

        away = 1;
        scenario = "out of it nothing does";
        CHECK(second(MATERIAL, rates[i]) == 0);
        scenario = "the realm changes meanwhile, which has another health";
        CHECK(second(SPECTRAL, rates[i]) == 0);

        away = 0;
        scenario = "a wound between two possessions stays";
        Raziel.HitPoints = 40000;
        ProcessHealth(&body);
        away = 1;
        ProcessHealth(&body);
        CHECK(Raziel.HitPoints < 42000);

        away = 0;
        scenario = "back in his body he is hurt again";
        gameTrackerX.timeMult = rates[i];

        for (k = 0; k < 6; k++)
        {
            ProcessHealth(&body);
        }

        CHECK(Raziel.invincibleTimer == 0);
        CHECK(second(MATERIAL, rates[i]) < -20000);

        scenario = "without -uncut the game's own numbers";
        Raziel.invincibleTimer = 0;
        own = second(MATERIAL, rates[i]);
        uncut = 0;
        away = 1;
        Raziel.invincibleTimer = 0;
        CHECK((own < -20000) && (second(MATERIAL, rates[i]) == own));
        uncut = 1;
    }

    test_lava();

    puts("PASS possession health");

    return 0;
}

/* --- the rest of the game --- */

int port_uncut_raziel_away(void) { return away; }
int STREAM_IsMorphInProgress() { return shifting; }
int razPlaneShift(Instance *instance) { CHECK((instance == &body) && (Raziel.CurrentPlane == MATERIAL)); Raziel.CurrentPlane = SPECTRAL; shifts++; return 1; }

Level *STREAM_GetLevelWithID(long id)
{
    static Level level[2] = { { .worldName = "lair1" }, { .worldName = "lair10" } };

    return (id == NOT_LOADED) ? NULL : &level[id - THIS_ROOM];
}

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
Instance *port_uncut_living_monster(long id) { (void)id; return NULL; }
void port_uncut_possess(Instance *monster) { (void)monster; CHECK(!"called"); }
Instance *port_uncut_aimed_monster(void) { return NULL; }
void StateHandlerIdle(CharacterState *In, int CurrentSection, intptr_t Data) { (void)In; (void)CurrentSection; (void)Data; CHECK(!"called"); }
void StateHandlerLookAround(CharacterState *In, int CurrentSection, intptr_t Data) { (void)In; (void)CurrentSection; (void)Data; CHECK(!"called"); }
void StateInitIdle(CharacterState *In, int CurrentSection, intptr_t Ptr) { (void)In; (void)CurrentSection; (void)Ptr; }
void StateHandlerThrow2(CharacterState *In, int CurrentSection, intptr_t Data) { (void)In; (void)CurrentSection; (void)Data; CHECK(!"called"); }
int G2EmulationQueryAnimation(CharacterState *In, int CurrentSection) { (void)In; (void)CurrentSection; return 0; }
void G2EmulationSwitchAnimationCharacter(CharacterState *In, int NewAnim, int NewFrame, int Frames, int Mode) { (void)In; (void)NewAnim; (void)NewFrame; (void)Frames; (void)Mode; }
int razReaverOn(void) { return 0; }
int razReaverOff(void) { return 0; }
void GAMEPAD_Shock0(int motor0_speed, int motor0_time) { (void)motor0_speed; (void)motor0_time; }
void FX_Health_Spiral(int number, int current_health, int max_health) { (void)number; (void)current_health; (void)max_health; }
