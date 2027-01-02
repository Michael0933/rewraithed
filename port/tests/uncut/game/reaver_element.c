/* How Raziel wins and loses the element of his Reaver. The page "Cut Content", a source in a room, a forge, water and a boulder
 * (uncut_imbue.c) give it. A wound, the spectral realm, water and a loaded game take it. His code is the game's (RAZIEL.c with
 * SENSES.c, HEALTH.c and RAZLIB.c), the page is uncut_content.c. */
#include "../../common/check.h"
#include "uncut_content.h"
#include "daylight.h"
#include "uncut_glyphs.h"
#include "uncut_reaver.h"
#ifdef VERSION_RETAIL
#include "Game/RAZIEL/RAZIEL.c"
#else
#include "Game/RAZIEL/RAZIEL-JLY14.c"
#endif

enum { SPECTRAL_BLADE = 1, MATERIAL_BLADE = 2 };

GameTracker gameTrackerX;
DebugMenuLine standardMenu[] = { { DEBUG_LINE_TYPE_ENDLIST }, { DEBUG_LINE_TYPE_ENDLIST } };
unsigned long debugRazielFlags1, debugRazielFlags2, debugRazielFlags3;
ObjectAccess objectAccess[28];

extern DebugMenuLine port_cutContentMenu[];

static Object source_object;
static Instance raziel, reaver, source = { .object = &source_object };
static RazielData tune = { .healthInvinciblePostHit = 1 };
static PhysObInteractProperties interact;
static Level level;
static MATRIX pose[42];
static InstanceList nobody;             /* no soul: spirit_glyph.c has them */
static BSPTree tree;                    /* no ray: imbue_ray.c has them */
static Terrain terrain = { .BSPTreeArray = &tree, .numBSPTrees = 1 };
static ReaverTuneData blade_colors;
static GlyphTuneData glyph_costs;       /* a loaded save reads them. He has no glyph here */
static Object glyph_menu = { .data = &glyph_costs };
static int uncut, lit, drawn, shown;    /* the Reaver's own number (REAVER.c) */

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if (instance == &source)
    {
        return (query == queryPhysicalInteractProperties) ? (uintptr_t)&interact : (query == queryWhatAmI) ? 0x20 :
            (query == queryPhysicalAbility) ? 0x80 : 0;
    }

    return ((instance == &raziel) && (query == queryRazielAbilities)) ? (uintptr_t)Raziel.Abilities :
        (instance != &reaver) ? 0 : (query == queryReaverStatus) ? lit : (query == queryWhatAmI) ? 0x20000 : 0;
}

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if ((instance == &reaver) && (message == 0x800103))
    {
        shown = data;
    }
    else if ((instance == &reaver) && ((message == 0x800100) || (message == 0x800101)))
    {
        lit = (message == 0x800100);
    }
    else if ((instance == &reaver) && ((message == 0x800108) || (message == 0x800109)))
    {
        drawn = (message == 0x800108);
    }
}

int port_daylight_sun(void)
{
    return 1;
}

int port_daylight_always(const Level *room)
{
    (void)room;

    return 0;
}

Level *STREAM_GetLevelWithID(long id)
{
    (void)id;

    return &level;
}

/* Raziel's Reaver after a load (ProcessSpecialAbilities) */
Instance *INSTANCE_BirthObject(Instance *parent, Object *object, int modelNum)
{
    CHECK((parent == &raziel) && (object == objectAccess[22].object) && (modelNum == 0));

    return &reaver;
}

void HUD_Setup_Chit_Count(int chits)
{
    (void)chits;
}

void GAMEPAD_Shock0(int speed, int time)
{
    (void)speed;
    (void)time;
}

void ENMYPLAN_InitEnemyPlanPool(void *pool)
{
    (void)pool;
}

/* ProcessHealth: his health while he possesses an enemy (possession_health.c), and its picture */
void port_uncut_raziel_body(Player *player, RazielData *data)
{
    CHECK((player == &Raziel) && (data == PlayerData));
}

/* the lava too (possession_health.c) */
void port_uncut_lava(Instance *instance, Player *player)
{
    CHECK((instance != NULL) && (player == &Raziel));
}

void FX_Health_Spiral(int number, int current, int max)
{
    (void)number;
    (void)current;
    (void)max;
}

/* the start of a scene */
void port_uncut_cutscene(int on)
{
    CHECK(on);
}

void GAMELOOP_Reset24FPS(void)
{
}

long HINT_GetCurrentHint(void)
{
    return -1;
}

/* The page and Raziel's code, as in a frame of play */
static void frames(int n)
{
    while (n-- > 0)
    {
        if (uncut)
        {
            port_cut_content_frame();
        }

        ProcessSpecialAbilities(&raziel);
        port_uncut_imbue_frame(&raziel);
    }
}

static long *page(void)
{
    int i;

    for (i = 0; strcmp(port_cutContentMenu[i].text, "Sunlight Reaver") != 0; i++)
    {
    }

    return port_cutContentMenu[i].var_address;
}

static int holds(int number)
{
    return ((int)Raziel.currentSoulReaver == number) && (shown == number) && (debugRazielFlags2 == 1UL << (number + 9));
}

/* The mark on the page: the element that he holds. It has no line for Fire. */
static int marked(int number)
{
    return (*page() & ~(1 << REAVER_FIRE)) == ((number == 0) ? 0 : 1 << number);
}

enum { HAND = 1000, TIP = HAND - 400 };

static void enter_realm(int plane)
{
    Raziel.CurrentPlane = plane;
    gameTrackerX.gameData.asmData.MorphType = plane - 1;
    Raziel.HitPoints = GetMaxHealth();
    CHECK(razReaverOn() == 1);                          /* ProcessHealth, at full health */
}

static void start(const char *name, int number)
{
    scenario = name;
    *page() = 0;
    gameTrackerX = (GameTracker){ .playerInstance = &raziel, .timeMult = 4096 };
    raziel = (Instance){ .matrix = pose, .LinkChild = &reaver };
    gameTrackerX.instanceList = &nobody;
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    reaver = (Instance){ .matrix = &pose[41], .data = &blade_colors };
    pose[41] = (MATRIX){ .m[2][2] = -4096, .t = { 0, 0, HAND } };  /* he holds the blade down */
    level = (Level){ .terrain = &terrain, .waterZLevel = -32767 };
    lit = 1;
    memset(&Raziel, 0, sizeof(Raziel));
    Raziel.State.CharacterInstance = &raziel;
    PlayerData = &tune;
    gameTracker = &gameTrackerX;
    ControlFlag = 0;
    Raziel.soulReaver = &reaver;
    Raziel.Abilities = 0xC09;
    Raziel.HealthScale = 1;
    Raziel.Senses.heldClass = 0x1000;
    Raziel.currentSoulReaver = shown = MATERIAL_BLADE;
    debugRazielFlags1 = Raziel.Abilities;
    debugRazielFlags2 = 0x800;
    enter_realm(1);
    frames(10);
    CHECK(holds(MATERIAL_BLADE));

    if (number == REAVER_FIRE)
    {
        razReaverImbue(REAVER_FIRE);
    }
    else if (number != MATERIAL_BLADE)
    {
        *page() |= 1 << number;
    }

    frames(10);
    CHECK(holds(number));
    CHECK(!uncut || marked((number >= REAVER_SUNLIGHT) ? number : 0) || (number == REAVER_FIRE));
}

static void check_wound(int number)
{
    start("a wound brings the Material blade", number);
    LoseHealth(4096);
    frames(10);
    CHECK(holds(MATERIAL_BLADE) && marked(0));
    enter_realm(1);
    frames(10);
    CHECK(holds(MATERIAL_BLADE));

    if (number != REAVER_FIRE)
    {
        *page() |= 1 << number;                         /* the page gives it again */
        frames(10);
        CHECK(holds(number) && marked(number));
    }
}

static void check_realm(int number)
{
    start("the way back from the spectral realm brings the Material blade", number);
    enter_realm(2);
    frames(10);
    CHECK(holds(SPECTRAL_BLADE) && marked(0));

    if (uncut)
    {
        *page() |= 1 << REAVER_STONE;                   /* no element there */
        frames(10);
        CHECK(holds(SPECTRAL_BLADE) && marked(0));
    }

    enter_realm(1);
    frames(10);
    CHECK(holds(MATERIAL_BLADE) && marked(0));
}

static void check_water(int number)
{
    start("only Fire goes out in water", number);
    level.waterZLevel = HAND + 1;
    frames(10);
    CHECK(holds((number == REAVER_FIRE) ? MATERIAL_BLADE : number));
}

/* Raziel holds the Reaver to a source: the alarm of his clip */
static void check_source(int number, int expected)
{
    start("a source", MATERIAL_BLADE);
    interact = (PhysObInteractProperties){ .conditions = 1 << number, .action = number };
    Raziel.Senses.EngagedMask = 0x10;
    Raziel.State.SectionList[0].Data2 = (intptr_t)&source;
    EnMessageQueueData(&Raziel.State.SectionList[0].Event, 0x8000004, 0);
    StateHandlerBreakOff(&Raziel.State, 0, 0);
    frames(10);
    CHECK(holds(expected));
    CHECK(!uncut || marked((expected >= REAVER_SUNLIGHT) ? expected : 0) || (expected == REAVER_FIRE));
}

/* The place of a source from Raziel, in front of him with y below 0 (UpdateEngagementList) */
static int in_reach(int x, int y, int z)
{
    evCollideInstanceStatsData stats = { .instance = &source, .xyDistance = MATH3D_LengthXY(x, y), .zDelta = z, .relativePosition = { x, y, z } };

    Raziel.Senses.EngagedList = EngagedList;
    Raziel.Senses.EngagedMask = 0;
    UpdateEngagementList(&stats, &Raziel);

    return Raziel.Senses.EngagedMask == 0x10;
}

/* The disc's two sources are 159 (tower1) and 609 (skinnr1) above the floor. Their numbers are small, and Fire's are larger. */
static void check_reach(int number, int wider)
{
    PhysObInteractProperties before;

    start("the reach of a source", MATERIAL_BLADE);
    Raziel.Abilities |= 1 << (number + 9);
    interact = (PhysObInteractProperties){ .conditions = 1 << number, .action = number, .engageXYDistance = 320, .engageZMinDelta = -128,
        .engageZMaxDelta = 128, .engageYCone = 60, .engageZCone = 60 };
    before = interact;
    CHECK(in_reach(0, -300, 100));
    CHECK((in_reach(0, -300, 159) == wider) && (in_reach(0, -300, 609) == wider) && (in_reach(0, -300, -609) == wider));
    CHECK((in_reach(0, -480, 100) == wider) && (in_reach(300, 0, 100) == wider));       /* farther, and at his side */
    CHECK(!in_reach(0, -300, 700) && !in_reach(0, -300, -700) && !in_reach(0, -560, 100) && !in_reach(40, 300, 100));
    Raziel.Abilities &= ~(1 << (number + 9));
    CHECK(!in_reach(0, -300, 100));                     /* without the ability */

    /* what a monster in the zone reads (MONSENSE_SenseInstance) */
    CHECK(memcmp(&interact, &before, sizeof(before)) == 0);
}

/* He goes into the water, or lifts an object */
static void check_world(void)
{
    static const struct { const char *name; int element, from; long water; int face; const char *lifts; int gets; } row[] =
    {
        { "the hand is under water", REAVER_WATER, MATERIAL_BLADE, HAND + 1, 0, NULL, 1 },
        { "the tip of the blade is under water", REAVER_WATER, MATERIAL_BLADE, TIP + 1, 0, NULL, 1 },
        { "the blade is above the water", REAVER_WATER, MATERIAL_BLADE, TIP, 0, NULL, 0 },
        { "a face of water", REAVER_WATER, MATERIAL_BLADE, TIP + 1, 1, NULL, 1 },
        { "the blade is above a face of water", REAVER_WATER, MATERIAL_BLADE, TIP, 1, NULL, 0 },
        { "water takes Fire", REAVER_WATER, REAVER_FIRE, HAND + 1, 0, NULL, 1 },
        { "water without the ability", REAVER_SOUND, MATERIAL_BLADE, HAND + 1, 0, NULL, 0 },
        { "he lifts a boulder", REAVER_STONE, MATERIAL_BLADE, 0, 0, "boldasc_", 1 },
        { "a boulder takes Fire", REAVER_STONE, REAVER_FIRE, 0, 0, "boldasf_", 1 },
        { "he lifts an urn", REAVER_STONE, MATERIAL_BLADE, 0, 0, "urnx____", 0 },
        { "a boulder without the ability", REAVER_WATER, MATERIAL_BLADE, 0, 0, "boldasc_", 0 }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        static TFace water;
        Object object = { .name = (char *)row[i].lifts };
        Instance lifted = { .object = &object };
        /* the game puts Fire out in water */
        int before = ((row[i].from == REAVER_FIRE) && (row[i].element == REAVER_WATER)) ? MATERIAL_BLADE : row[i].from;
        int expected = (uncut && row[i].gets) ? row[i].element : before;

        start(row[i].name, row[i].from);
        Raziel.Abilities |= REAVER_BIT(row[i].element);
        raziel.waterFace = row[i].face ? &water : NULL;
        raziel.splitPoint.z = row[i].water;
        level.waterZLevel = row[i].face ? -32767 : row[i].water;
        reaver.LinkSibling = (row[i].lifts != NULL) ? &lifted : NULL;
        frames(1);
        CHECK(holds(expected));
        frames(10);
        CHECK(holds(expected));
    }
}

/* Only a new contact gives an element */
static void check_contacts(void)
{
    Object object = { .name = "boldasc_" };
    Instance boulder = { .object = &object };

    start("a boulder that he lifts in water", MATERIAL_BLADE);
    Raziel.Abilities |= REAVER_BIT(REAVER_WATER) | REAVER_BIT(REAVER_STONE);
    level.waterZLevel = HAND + 1;
    frames(10);
    CHECK(holds(REAVER_WATER));
    reaver.LinkSibling = &boulder;
    frames(10);
    CHECK(holds(REAVER_STONE));
    reaver.LinkSibling = NULL;                          /* he throws it, still in the water */
    frames(10);
    CHECK(holds(REAVER_STONE));
    level.waterZLevel = 0;
    frames(1);
    level.waterZLevel = HAND + 1;
    frames(1);
    CHECK(holds(REAVER_WATER));

    scenario = "a wound in water";
    LoseHealth(4096);
    frames(10);
    CHECK(!lit && holds(MATERIAL_BLADE));
    enter_realm(1);                                     /* full health */
    frames(1);
    CHECK(lit && holds(REAVER_WATER));

    scenario = "water in the spectral realm";
    enter_realm(2);
    frames(10);
    CHECK(holds(SPECTRAL_BLADE));
    enter_realm(1);
    gameTrackerX.gameData.asmData.MorphTime = 500;      /* the shift is not over */
    frames(10);
    CHECK(holds(MATERIAL_BLADE));
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    frames(1);
    CHECK(holds(REAVER_WATER));
}

static void check_lifts(void)
{
    start("another pick, and none", REAVER_SUNLIGHT);
    *page() |= 1 << REAVER_SPIRIT;
    frames(10);
    CHECK(holds(REAVER_SPIRIT) && marked(REAVER_SPIRIT));
    *page() = 0;
    frames(10);
    CHECK(holds(MATERIAL_BLADE) && marked(0));
}

static void check_forge(int number, int expected)
{
    unsigned long ability = REAVER_BIT(number);

    start("a forge", MATERIAL_BLADE);
    RazielPost(&raziel, 0x40015, ability);              /* the forge's script (EVENT.c) */
    frames(10);
    CHECK((Raziel.Abilities & ability) && holds(expected));
    CHECK(!uncut || marked((expected == REAVER_FIRE) ? 0 : expected));
    LoseHealth(4096);
    frames(10);
    CHECK((Raziel.Abilities & ability) && holds(MATERIAL_BLADE) && marked(0));
}

static void check_load(int number)
{
    unsigned long ability = REAVER_BIT(number);
    PlayerSaveData saved = { .abilities = 0xC09 | ability, .currentPlane = 1, .healthScale = 1, .playerEventHistory = 0x1000 };
    evControlSaveDataData load = { sizeof(saved), &saved };

    start("a loaded game that has a forge's ability", MATERIAL_BLADE);
    strcpy(gameTrackerX.baseAreaName, "under1");
    RazielPost(&raziel, 0x100007, (uintptr_t)&load);
    gameTrackerX.gameData.asmData.MorphType = 1;
    frames(10);
    CHECK((Raziel.Abilities & ability) && holds(SPECTRAL_BLADE) && marked(0));
    enter_realm(1);
    frames(10);
    CHECK((Raziel.Abilities & ability) && holds(MATERIAL_BLADE) && marked(0));
}

/* The amplified Reaver, which the third Kain fight gives. `number` is the blade that he holds when he gets it. */
static unsigned long blade_color(int number)
{
    return (&blade_colors.spectralInnerColor)[number - 1];
}

static void check_amplified(int number)
{
    static const int source[] = { REAVER_SUNLIGHT, REAVER_WATER, REAVER_STONE, REAVER_FIRE, REAVER_SPIRIT, REAVER_SOUND };
    enum { PLAIN = 0x111111, RED = 0x1222222 };
    Object object = { .name = "boldasc_" };
    Instance boulder = { .object = &object };
    int i;

    for (i = 0; i < 8; i++)
    {
        (&blade_colors.spectralInnerColor)[i] = PLAIN;
    }

    (&blade_colors.spectralInnerColor)[REAVER_SPIRIT - 1] = RED;         /* as on the disc */
    reaver.data = &blade_colors;
    port_uncut_reaver_colors(&reaver);                  /* SoulReaverInit */
    start("the script of the last scene gives the amplified Reaver", number);
    port_uncut_reaver_colors(&reaver);                  /* a loaded game makes him a new blade of the same object */
    frames(1);
    CHECK((blade_color(MATERIAL_BLADE) == PLAIN) && (blade_color(REAVER_SPIRIT) != RED));
    RazielPost(&raziel, 0x40015, ABILITY_AMPLIFIED_REAVER);
    frames(2);                                          /* the page follows one frame later */
    CHECK(lit && holds(MATERIAL_BLADE) && marked(0) && (blade_color(MATERIAL_BLADE) == RED));

    scenario = "a wound does not put the amplified Reaver out";
    Raziel.playerEventHistory = 0x1000;
    LoseHealth(4096);
    Raziel.invincibleTimer = 0;
    CHECK(Raziel.HitPoints < GetMaxHealth());
    ProcessHealth(&raziel);
    DrainHealth(4096);
    frames(10);
    CHECK(lit && holds(MATERIAL_BLADE) && (Raziel.Senses.heldClass == 0x1000));

    scenario = "no source gives the amplified Reaver an element";
    Raziel.Abilities |= 0x3F000;
    level.waterZLevel = HAND + 1;
    reaver.LinkSibling = &boulder;
    frames(10);
    reaver.LinkSibling = NULL;
    level.waterZLevel = -32767;

    for (i = 0; i < COUNT(source); i++)
    {
        interact = (PhysObInteractProperties){ .conditions = 1 << source[i], .action = source[i], .engageXYDistance = 320, .engageZMinDelta = -128,
            .engageZMaxDelta = 128, .engageYCone = 60, .engageZCone = 60 };
        CHECK(!in_reach(0, -300, 100));                 /* he does not hold it there */
        razReaverImbue(source[i]);
        CHECK(holds(MATERIAL_BLADE));
        port_uncut_imbue(source[i]);
        *page() |= 1 << source[i];
        frames(10);
        *page() = 0;
        CHECK(lit && holds(MATERIAL_BLADE));
    }

    scenario = "the amplified Reaver lights a torch at any health";
    interact.conditions = 0x200;
    CHECK((Raziel.HitPoints < GetMaxHealth()) && in_reach(0, -300, 100));

    scenario = "the amplified Reaver goes into a door for the Reaver at any health";
    interact.conditions = 1 << REAVER_MATERIAL;
    interact.auxConditions = 1 << REAVER_FIRE;          /* as srdoor */
    CHECK((Raziel.HitPoints < GetMaxHealth()) && in_reach(0, -300, 100) && holds(MATERIAL_BLADE));
    interact.auxConditions = 0;

    scenario = "the spectral blade stays, and the amplified one comes back at any health";
    enter_realm(2);
    frames(10);
    CHECK(lit && holds(SPECTRAL_BLADE));
    Raziel.CurrentPlane = 1;
    gameTrackerX.gameData.asmData.MorphType = 0;
    Raziel.HitPoints = 160000;
    lit = 0;
    ProcessHealth(&raziel);
    frames(10);
    CHECK(lit && holds(MATERIAL_BLADE) && (blade_color(MATERIAL_BLADE) == RED));

    scenario = "the debug menu takes the amplified Reaver away";
    Raziel.Abilities &= ~ABILITY_AMPLIFIED_REAVER;
    frames(1);
    ProcessHealth(&raziel);
    CHECK(!lit && (blade_color(MATERIAL_BLADE) == PLAIN));
}

/* On a wall the game takes his shadow (0x40) and his blade away (SPIDER.c) */
static void check_scene(int hangs, int gets)
{
    start(hangs ? "a scene starts while he hangs on a wall" : "a scene starts while he stands", MATERIAL_BLADE);
    raziel.flags2 = 0x100 | (hangs ? 0 : 0x40);
    raziel.matrix = NULL;                               /* no wings */
    drawn = 0;
    RazielPost(&raziel, 0x4000E, 1);
    CHECK((raziel.flags2 == (0x100 | ((hangs && !gets) ? 0 : 0x40))) && (drawn == gets));
}

/* Without -uncut the ability is one that the game does not know */
static void check_unknown_ability(void)
{
    start("the ability without -uncut", MATERIAL_BLADE);
    RazielPost(&raziel, 0x40015, ABILITY_AMPLIFIED_REAVER);
    razReaverImbue(REAVER_FIRE);
    frames(10);
    CHECK(holds(REAVER_FIRE));
    LoseHealth(4096);
    frames(10);
    CHECK(!lit && holds(MATERIAL_BLADE));
    interact = (PhysObInteractProperties){ .conditions = 0x200, .engageXYDistance = 320, .engageZMinDelta = -128, .engageZMaxDelta = 128,
        .engageYCone = 60, .engageZCone = 60 };
    CHECK(!in_reach(0, -300, 100));
}

static void *next_state;

void __wrap_StateSwitchStateData(CharacterState *state, int section, void (*process)(), intptr_t data)
{
    CHECK((state == &Raziel.State) && (section == 1) && (data == 0));
    next_state = process;
}

/* Triangle while he looks around, with an enemy in reach of a grab: a bolt, but only with the force */
static void check_aim(int ability, int throws)
{
    CharacterState *state = &Raziel.State;
    static long pad[8];

    start("Triangle while he aims", MATERIAL_BLADE);
    PadData = pad;
    Raziel.Abilities |= ability;
    Raziel.Senses.EngagedMask = 0x100;
    Raziel.Senses.EngagedList = EngagedList;
    EngagedList[8].instance = &source;
    next_state = NULL;
    EnMessageQueueData(&state->SectionList[1].Event, 0x80000020, 0);
    StateHandlerLookAround(state, 1, 0);
    CHECK(next_state == (throws ? StateHandlerThrow2 : NULL));
}

int main(void)
{
    static const int elements[] = { REAVER_SUNLIGHT, REAVER_WATER, REAVER_STONE, REAVER_SPIRIT, REAVER_SOUND, REAVER_FIRE };
    int i;

    objectAccess[22].object = &source_object;
    objectAccess[GLPHICON].object = &glyph_menu;

    for (i = 0; i < COUNT(elements); i++)
    {
        int expected = (elements[i] == REAVER_FIRE) ? REAVER_FIRE : MATERIAL_BLADE;

        check_source(elements[i], expected);
        check_reach(elements[i], 0);
        check_forge(elements[i], expected);
        check_load(elements[i]);
    }

    check_wound(REAVER_FIRE);
    check_realm(REAVER_FIRE);
    check_water(REAVER_FIRE);
    check_world();
    check_unknown_ability();
    check_scene(1, 0);
    uncut = 1;

    for (i = 0; i < COUNT(elements); i++)
    {
        check_wound(elements[i]);
        check_realm(elements[i]);
        check_water(elements[i]);
        check_source(elements[i], elements[i]);
        check_reach(elements[i], elements[i] != REAVER_FIRE);
        check_forge(elements[i], elements[i]);
        check_load(elements[i]);
        check_amplified(elements[i]);
    }

    check_amplified(MATERIAL_BLADE);
    check_scene(1, 1);
    check_scene(0, 0);
    check_aim(0, 0);
    check_aim(0x4, 1);
    check_lifts();
    check_world();
    check_contacts();

    puts("PASS reaver element");

    return 0;
}
