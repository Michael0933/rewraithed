/* -uncut: the glyph menu does not wait for a crate that moves, and the crate stands still while the menu is open
 * (port/src/uncut/uncut_crate_menu.c). The frame, the crate, Raziel's idle state and his messages are the game's code
 * (INSTANCE.c, PHYSOBS.c, RAZIEL.c, STATE.c). */
#include "../../common/check.h"
#include "Game/PHYSOBS.h"
#include "Game/RAZIEL/RAZIEL.c"

enum { RESTS = 1, FALLS = 0x4, SLIDES = 0x2, FLIPS = 0x8, ON_RAMP = 0x100, STEP = 0x800 };     /* PhysObData.Mode */
enum { PUSH_BLOCK = 0xE, WEAPON = 0x1 };                /* PhysObProperties.Type */
enum { SELECT = 0x80000010, MENU_OPEN = 0x100000, NO_SAVE = 0x4, OTHER_REALM = 0x10000000, FREE = 0x4, CARRIES = 0x80 };

GameTracker gameTrackerX;

static int uncut, crate_steps, enemy_held, opened;
static InstanceList list;
static Object raziel_object, crate_object, thing_object, enemy_object;
static Instance raziel, crate, thing, enemy;
static PhysObInteractProperties crate_data, thing_data;
static PhysObData crate_moves, thing_moves;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
int port_game_ticks(long *accumulator) { (void)accumulator; return 0; }
char *MEMPACK_Malloc(unsigned long size, unsigned char type) { CHECK((size == sizeof(crate_moves)) && (type == MEMORY_TYPE_PHYSOBDATA)); return (char *)&crate_moves; }
int VOICEXA_IsPlayingOrPaused(void) { return 0; }
MultiSpline *SCRIPT_GetMultiSpline(Instance *instance, unsigned long *isParent, unsigned long *isClass) { (void)instance; (void)isParent; (void)isClass; return NULL; }

/* the pose of a crate at its birth: it does not matter here */
void __wrap_G2EmulationInstanceInitSection(Instance *instance, int section, void *callback, void *data) { (void)instance; (void)section; (void)callback; (void)data; }
void G2Anim_AttachControllerToSeg(G2Anim *anim, int segment, int type) { (void)anim; (void)segment; (void)type; }
void G2Anim_EnableController(G2Anim *anim, int segment, int type) { (void)anim; (void)segment; (void)type; }
void G2Anim_DisableController(G2Anim *anim, int segment, int type) { (void)anim; (void)segment; (void)type; }
void G2Anim_SetController_Vector(G2Anim *anim, int segment, int type, G2SVector3 *vector) { (void)anim; (void)segment; (void)type; (void)vector; }
void G2EulerAngles_FromMatrix(G2EulerAngles *angles, G2Matrix *matrix, long order) { (void)matrix; (void)order; *angles = (G2EulerAngles){ 0 }; }

/* Raziel stands: his clip has no meaning for the press */
int __wrap_G2EmulationQueryAnimation(CharacterState *In, int CurrentSection) { (void)In; (void)CurrentSection; return 0; }
int __wrap_G2EmulationQueryFrame(CharacterState *In, int CurrentSection) { (void)In; (void)CurrentSection; return 0; }

/* He opens the menu, which stops the other objects (_GlyphOpen in GLYPH.c). */
void __wrap_StateSwitchStateCharacterData(CharacterState *In, void (*NewProcess)(), intptr_t Data)
{
    CHECK((In == &Raziel.State) && (NewProcess == StateHandlerGlyphs) && (Data == 0));
    In->SectionList[0].Process = NewProcess;
    gameTrackerX.streamFlags |= MENU_OPEN;
    opened++;
}

static void raziel_frame(Instance *instance, GameTracker *gameTracker)
{
    CharacterState *state = &Raziel.State;

    (void)instance, (void)gameTracker;

    if (state->SectionList[0].Process == StateHandlerIdle)
    {
        Message *kept;

        StateHandlerIdle(state, 0, 0);

        while ((kept = PeekMessageQueue(&state->SectionList[0].Defer)) != NULL)     /* mdRazielProcess does this for the next frame */
        {
            EnMessageQueue(&state->SectionList[0].Event, kept);
            DeMessageQueue(&state->SectionList[0].Defer);
        }
    }
}

static void crate_frame(Instance *instance, GameTracker *gameTracker) { (void)instance; (void)gameTracker; crate_steps++; }
static uintptr_t enemy_query(Instance *instance, unsigned long query) { (void)instance; return (query == queryBlockSave) && enemy_held; }

static void add(Instance *instance, Object *object, void *properties)
{
    *instance = (Instance){ .object = object, .data = properties, .flags = 0x100000, .next = list.first };       /* on no path */
    list.first = instance;
}

/* A room with Raziel, a crate, a weapon and an enemy. He is the last one in the list, so he sees what they answered in this frame. */
static void start(const char *name, int with_uncut)
{
    scenario = name;
    uncut = with_uncut;
    crate_steps = opened = enemy_held = 0;
    memset(&gameTrackerX, 0, sizeof(gameTrackerX));
    memset(&Raziel, 0, sizeof(Raziel));
    memset(&list, 0, sizeof(list));
    memset(&crate_object, 0, sizeof(crate_object));
    gameTrackerX.instanceList = &list;
    gameTrackerX.gameData.asmData.MorphTime = 1000;
    crate_data = (PhysObInteractProperties){ .Properties = { .ID = 0xB00B, .family = 1, .Type = PUSH_BLOCK } };
    thing_data = (PhysObInteractProperties){ .Properties = { .ID = 0xB00B, .Type = WEAPON } };

    add(&raziel, &raziel_object, NULL);
    raziel.processFunc = raziel_frame;
    add(&enemy, &enemy_object, NULL);
    enemy.queryFunc = enemy_query;
    add(&thing, &thing_object, &thing_data);
    thing_moves = (PhysObData){ 0 };
    thing.extraData = &thing_moves;
    thing.queryFunc = (void *)PhysicalObjectQuery;
    add(&crate, &crate_object, &crate_data);
    InitPhysicalObject(&crate, &gameTrackerX);
    crate.processFunc = crate_frame;
    crate.queryFunc = (void *)PhysicalObjectQuery;

    Raziel.Senses.Flags = FREE;
    Raziel.State.CharacterInstance = &raziel;
    Raziel.State.TotalSections = 1;
    Raziel.State.SectionList[0].Process = StateHandlerIdle;
}

static void frame(void) { INSTANCE_ProcessFunctions(&list); }
static void press(void) { EnMessageQueueData(&Raziel.State.SectionList[0].Event, SELECT, 0); }

static void check_crate(void)
{
    static const struct { const char *name; int mode; } row[] =
    {
        { "a crate slides", SLIDES }, { "a crate falls", FALLS }, { "a crate flips", FLIPS }, { "a crate is on a ramp", ON_RAMP }, { "a crate steps", STEP }
    };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        start(row[i].name, 1);
        crate_moves.Mode = row[i].mode;
        frame();
        CHECK((opened == 0) && (crate_steps == 1));
        press();
        frame();
        CHECK(opened == 1);
        CHECK(gameTrackerX.streamFlags & NO_SAVE);      /* "Save game" waits as before */
        crate_steps = 0;
        frame();
        frame();
        CHECK(crate_steps == 0);
        gameTrackerX.streamFlags &= ~MENU_OPEN;         /* he closes the menu */
        frame();
        CHECK(crate_steps == 1);

        /* the retail game waits, and opens the menu when the crate lies still */
        start(row[i].name, 0);
        crate_moves.Mode = row[i].mode;
        press();
        frame();
        frame();
        CHECK(opened == 0);
        crate_moves.Mode = RESTS;
        frame();
        CHECK(opened == 1);
        crate_steps = 0;
        frame();
        CHECK(crate_steps == 1);
    }
}

/* What else blocked the menu still does, also beside a crate that moves. */
static void check_others(void)
{
    static const struct { const char *name; int enemy, weapon, carries; } row[] =
    {
        { "an enemy is thrown", 1, 0, 0 }, { "a spear flies", 0, 1, 0 }, { "Raziel carries something", 0, 0, 1 }
    };
    int i, crate_too;

    for (i = 0; i < COUNT(row) * 2; i++)
    {
        crate_too = i % 2;
        start(row[i / 2].name, 1);
        enemy_held = row[i / 2].enemy;
        thing_moves.Mode = row[i / 2].weapon ? FALLS : 0;
        Raziel.Senses.Flags = FREE | (row[i / 2].carries ? CARRIES : 0);
        crate_moves.Mode = crate_too ? FALLS : RESTS;
        press();
        frame();
        frame();
        CHECK(opened == 0);
        enemy_held = 0;
        thing_moves.Mode = 0;
        Raziel.Senses.Flags = FREE;
        frame();
        CHECK(opened == 1);
    }

    start("a thrown enemy in the other realm stands still, and does not count", 1);
    enemy_held = 1;
    enemy.flags2 = OTHER_REALM;
    crate_moves.Mode = FALLS;
    press();
    frame();
    CHECK(opened == 1);
}

int main(void)
{
    check_crate();
    check_others();
    puts("PASS crate menu");

    return 0;
}
