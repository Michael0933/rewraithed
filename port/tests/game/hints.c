/* hints.c: the hint at a forge that was not used, with and without -uncut, and the option that turns it off. The
 * game's own code shows it (EVENT.c). uncut/game/possession.c has the other two hints and the hook of a scene,
 * and modern_controls.c the hook of each frame. */
#include "common.h"
#include "hints.h"
#include "language.h"
#include "settings.h"
#include "subtitle_files.h"
#include "uncut_reaver.h"
#include "uncut_sacrifice.h"
#include "Game/EVENT.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/STREAM.h"
#include "../common/check.h"

#include <string.h>

enum { HURT = 1, SPIRIT = 2, NO_REAVER = 4, USED = 8, NO_SOUL = 16, TURNED_AWAY = 32, AMPLIFIED = 64 };      /* what is not right */
enum { NO_HINT = -1, OTHER = 12, HEALTH = 11, MATERIAL = 45, IMBUE = 1000 };   /* the hints: the disc's numbers, and the port's own by its words */
enum { PAUSE = 6, NO_CONTROL = 0x10 };                                         /* gameMode, gameFlags */

/* The first one is the game's own. With -uncut, its room has the Water Forge. */
static const struct { const char *name; long unit; int uncut, fire, sacrifice; } forges[] =
{
    { "the disc's Fire Forge", 21429, 0, 1, 0 }, { "the Fire Forge", 7008, 1, 1, 0 }, { "the Water Forge", 21429, 1, 0, 0 }, { "the Sunlight Forge", 18356, 1, 0, 0 },
    { "the Spirit Forge", 3408, 1, 0, 1 }, { "the Stone Forge", -27785, 1, 0, 0 }, { "the Sound Forge", -4755, 1, 0, 0 }
};
enum { SPIRIT_FORGE = 4 };

GameTracker gameTrackerX;
MainTracker mainTrackerX;
PortSettings port_settings;
extern HintSystemStruct gHintSystem;       /* EVENT.c */
GlobalSaveTracker *GlobalSave;

static GlobalSaveTracker save;
static Instance raziel;
static Intro intros[] = { { .name = "marker", .intronum = 2, .position = { 9000, 9000, 0 } }, { .name = "campath", .intronum = 1 }, { .name = "marker", .intronum = 1 } };
static Terrain terrain = { .introList = intros, .numIntros = COUNT(intros) };
static Event forge_event, wrong_event = { .eventNumber = 2 };
static struct { long count; Event *event[2]; } events = { 2, { &wrong_event, &forge_event } };
static Level place;
static int uncut, hurt, spirit, amplified, flame, away, abilities;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
int port_uncut_raziel_away(void) { return away; }
int port_uncut_in_material(void) { return !spirit; }
int port_uncut_reaver_amplifies(void) { return amplified; }
Level *STREAM_GetLevelWithID(long id) { return (id == place.streamUnitID) ? &place : NULL; }

/* the game's own rule for the flame of the Fire Forge (SENSES.c) is in `flame` */
Instance *RAZIEL_QueryEngagedInstance(int index)
{
    CHECK(index == 4);

    return flame ? &raziel : NULL;
}

unsigned long INSTANCE_Query(Instance *instance, int query)
{
    CHECK(instance == &raziel);

    switch (query)
    {
    case queryRazielAbilities: return abilities;
    case queryPlayerAtMaxHealth: return !hurt;
    }

    CHECK(!"called");
    return 0;
}

/* the hint's box (EVENT.c) */
char *localstr_get(localstr_t id) { (void)id; return "the disc's"; }
language_t localstr_get_language(void) { return (language_t)port_language(); }
const char *port_button_text(const char *text) { return text; }
void FONT_FontPrintCentered(char *text, long y) { (void)text; (void)y; }
int FONT_GetStringWidth(char *text) { return (int)strlen(text); }
void DisplayHintBox(int width, int y) { (void)width; (void)y; }

/* the files of the other languages are there, and the Remaster's list is empty */
int subtitle_files_get(int wanted) { return wanted != LANGUAGE_ENGLISH; }
FILE *subtitle_file_strings(int wanted) { (void)wanted; return NULL; }
void port_font_text(char *text) { (void)text; }

static int hint_now(void)
{
    const char *text = port_hint_text("the disc's");
    const int ours = strstr(text, "imbue") != NULL;

    CHECK(ours == (HINT_GetCurrentHint() >= 54));       /* a number of the disc has the disc's words */
    CHECK((gHintSystem.flags != 0) == (HINT_GetCurrentHint() != NO_HINT));      /* no box without a hint */

    return ours ? IMBUE : (int)HINT_GetCurrentHint();
}

static void set_state(int forge, int state)
{
    hurt = (state & HURT) != 0;
    spirit = (state & SPIRIT) != 0;
    amplified = (state & AMPLIFIED) != 0;
    abilities = (state & NO_REAVER) ? 0 : ABILITY_REAVER;
    forge_event.eventVariables[PLACE_DONE] = (state & USED) != 0;
    forge_event.eventVariables[PLACE_SOUL] = forges[forge].sacrifice && !(state & NO_SOUL);
    flame = forges[forge].fire && !(state & (SPIRIT | NO_REAVER | TURNED_AWAY)) && (!hurt || amplified);
}

/* Raziel at marker 1 of the forge */
static void start(const char *name, int forge, int state)
{
    static char both[100];

    snprintf(both, sizeof(both), "%s: %s", forges[forge].name, name);
    scenario = both;
    uncut = forges[forge].uncut;
    away = 0;
    save.flags = 0;
    port_settings.hints = 1;
    mainTrackerX.mainState = 1;
    raziel = (Instance){ .currentStreamUnitID = forges[forge].unit, .position = { 100, 500, 20 } };
    gameTrackerX = (GameTracker){ .playerInstance = &raziel, .timeMult = 4096 };
    HINT_ResetHint();
    port_hint_scene();          /* no hint is left from the scenario before */
    forge_event = (Event){ .eventNumber = 1 };
    place = (Level){ .streamUnitID = forges[forge].unit, .terrain = &terrain, .PuzzleInstances = (EventPointers *)&events };
    intros[2].position = raziel.position;
    set_state(forge, state);
}

static int step(void)
{
    port_hint_frame();

    return hint_now();
}

/* the hint that comes in the frames after a change, also when another one has to go first */
static int hint_after(int frames)
{
    while (frames-- > 0)
    {
        step();
        EVENT_ProcessHints();
    }

    return hint_now();
}

static void leave(void)
{
    raziel.position.x += 1000;
    flame = 0;
}

/* Raziel in each state, at each forge */
static void test_states(void)
{
    static const struct { const char *name; int state, x, z, shows, at_fire; } row[] =
    {
        { "all is right", 0, 0, 0, IMBUE, IMBUE }, { "at the edge", 0, 319, -639, IMBUE, IMBUE },
        { "a little too far for the script", 0, 320, 0, NO_HINT, IMBUE }, { "too far", TURNED_AWAY, 330, 0, NO_HINT, NO_HINT },
        { "too high", TURNED_AWAY, 0, 640, NO_HINT, NO_HINT }, { "too low", TURNED_AWAY, 0, -640, NO_HINT, NO_HINT },
        { "he looks away", TURNED_AWAY, 0, 0, IMBUE, NO_HINT }, { "it was used", USED, 0, 0, NO_HINT, NO_HINT }, { "no Soul Reaver", NO_REAVER, 0, 0, NO_HINT, NO_HINT },
        { "hurt", HURT, 0, 0, HEALTH, HEALTH }, { "a spirit", SPIRIT, 0, 0, MATERIAL, MATERIAL }, { "a hurt spirit", SPIRIT | HURT, 0, 0, MATERIAL, MATERIAL },
        { "hurt and too far", HURT, 330, 0, NO_HINT, NO_HINT }, { "a spirit without the Soul Reaver", SPIRIT | NO_REAVER, 0, 0, NO_HINT, NO_HINT },
        { "hurt at a used one", HURT | USED, 0, 0, NO_HINT, NO_HINT },
        /* its blade is lit at any health: the flame works, and the other forges ask for full health */
        { "hurt, with the amplified Reaver", HURT | AMPLIFIED, 0, 0, HEALTH, IMBUE }, { "the same, and he looks away", HURT | AMPLIFIED | TURNED_AWAY, 0, 0, HEALTH, NO_HINT }
    };
    int i, f;

    for (i = 0; i < COUNT(row); i++)
    {
        for (f = 0; f < COUNT(forges); f++)
        {
            const int want = forges[f].fire ? row[i].at_fire : row[i].shows;

            if ((row[i].state & AMPLIFIED) && !forges[f].uncut)
            {
                continue;       /* an ability of -uncut */
            }

            start(row[i].name, f, row[i].state);
            raziel.position.x += row[i].x;
            raziel.position.z += row[i].z;
            CHECK(step() == want);
            CHECK(hint_after(40) == want);      /* and it stays */

            start(row[i].name, f, row[i].state);
            raziel.position.x += row[i].x;
            raziel.position.z += row[i].z;
            port_settings.hints = 0;
            CHECK(hint_after(3) == NO_HINT);
        }
    }

    start("before the sacrifice", SPIRIT_FORGE, NO_SOUL);
    CHECK(hint_after(3) == NO_HINT);
    set_state(SPIRIT_FORGE, NO_SOUL | HURT);
    CHECK(hint_after(3) == NO_HINT);
}

/* A change while he is at the forge */
static void test_changes(int f)
{
    start("hurt, then healed", f, HURT);
    CHECK(step() == HEALTH);
    set_state(f, 0);
    CHECK(hint_after(90) == IMBUE);

    start("he leaves, and comes back", f, 0);
    CHECK(hint_after(40) == IMBUE);
    leave();
    CHECK(step() == IMBUE);             /* it slides out */
    CHECK(hint_after(90) == NO_HINT);
    raziel.position.x -= 1000;
    set_state(f, 0);
    CHECK(step() == IMBUE);

    start("the scene finds no hint to bring back", f, 0);       /* the hint is still on its way in */
    step();
    port_hint_scene();
    CHECK(hint_now() == NO_HINT);
    gameTrackerX.gameFlags = NO_CONTROL;
    CHECK(hint_after(3) == NO_HINT);
    forge_event.eventVariables[PLACE_DONE] = 1;
    gameTrackerX.gameFlags = 0;
    CHECK(hint_after(40) == NO_HINT);

    start("after another scene the hint is there again", f, 0);
    gameTrackerX.gameFlags = NO_CONTROL;
    CHECK(hint_after(3) == NO_HINT);
    gameTrackerX.gameFlags = 0;
    CHECK(step() == IMBUE);

    start("used while the hint is there", f, 0);
    CHECK(hint_after(40) == IMBUE);
    forge_event.eventVariables[PLACE_DONE] = 1;
    CHECK(hint_after(90) == NO_HINT);

    start("he leaves his body, and is back", f, 0);
    step();
    away = 1;
    CHECK(step() == NO_HINT);
    away = 0;
    CHECK(step() == IMBUE);

    start("another hint is there first, and stays", f, 0);
    HINT_StartHint(OTHER);
    CHECK(hint_after(90) == OTHER);
    set_state(f, USED);
    CHECK(hint_after(90) == OTHER);

    start("another hint takes the place of ours", f, 0);
    step();
    HINT_StartHint(OTHER);
    leave();
    CHECK(hint_after(90) == OTHER);

#ifdef VERSION_RETAIL       /* the July game shows its hints there */
    start("a letterbox has no hints, and then the hint comes", f, 0);
    save.flags = 1;
    CHECK(hint_after(3) == NO_HINT);
    save.flags = 0;
    CHECK(hint_after(1) == IMBUE);
#endif
}

/* The option, changed in the pause: the hint is gone in the first frame of the game, and comes back */
static void test_option(int f)
{
    static const struct { const char *name; int state, shows, frames; } row[] =
    {
        { "off while it comes in", 0, IMBUE, 1 }, { "off while it is there", 0, IMBUE, 40 }, { "off while he is hurt", HURT, HEALTH, 40 },
        { "off while he is a spirit", SPIRIT, MATERIAL, 1 }
    };
    static const int disc[] = { 0, HEALTH, OTHER, MATERIAL, 53 };
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        start(row[i].name, f, row[i].state);
        CHECK(hint_after(row[i].frames) == row[i].shows);
        gameTrackerX.gameMode = PAUSE;
        port_settings.hints = 0;
        CHECK(step() == row[i].shows);
        gameTrackerX.gameMode = 0;
        CHECK(step() == NO_HINT);
        CHECK(hint_after(3) == NO_HINT);
        port_settings.hints = 1;
        CHECK(step() == row[i].shows);
    }

    for (i = 0; i < COUNT(disc); i++)
    {
        start("a hint of the disc stays", f, 0);
        port_settings.hints = 0;
        HINT_StartHint((short)disc[i]);
        CHECK(hint_after(40) == disc[i]);
    }
}

static void test_other_rooms(void)
{
    int f;

    for (f = 1; f < COUNT(forges); f++)
    {
        start("without -uncut", f, 0);
        uncut = 0;
        flame = 0;
        CHECK(hint_after(3) == NO_HINT);
        set_state(f, HURT);
        CHECK(hint_after(3) == ((forges[f].unit == forges[0].unit) ? HEALTH : NO_HINT));      /* the disc's own */
    }

    for (f = 0; f < 2; f++)
    {
        start("a room that is no forge", f, 0);
        raziel.currentStreamUnitID = place.streamUnitID = 77;
        CHECK(hint_after(3) == NO_HINT);

        start("a forge that is not loaded", f, 0);
        place.streamUnitID = 77;
        CHECK(hint_after(3) == NO_HINT);

        start("a forge without its marker", f, TURNED_AWAY | HURT);
        intros[2].intronum = 3;
        CHECK(hint_after(3) == NO_HINT);
        intros[2].intronum = 1;

        start("the health hint of another room stays", f, HURT);      /* train7 has one */
        CHECK(step() == HEALTH);
        HINT_ResetHint();               /* a load */
        raziel.currentStreamUnitID = place.streamUnitID = 77;
        step();
        HINT_StartHint(HEALTH);
        CHECK(hint_after(90) == HEALTH);

        start("the main menu", f, 0);
        mainTrackerX.mainState = 8;
        CHECK(hint_after(3) == NO_HINT);

        start("no Raziel yet", f, 0);
        gameTrackerX.playerInstance = NULL;
        CHECK(step() == NO_HINT);
    }
}

static void test_words(void)
{
    static const struct { int language; const char *text; } words[] =
    {
        { LANGUAGE_ENGLISH, "[ to imbue" }, { LANGUAGE_FRENCH, "[ pour impr\xC3\xA9gner" }, { LANGUAGE_GERMAN, "[ zum durchtr\xC3\xA4nken" },
        { LANGUAGE_ITALIAN, "[ per impregnare" }, { LANGUAGE_SPANISH, "[ para impregnar" }
    };
    int i;

    start("the words, with the button", 0, 0);
    step();

    for (i = 0; i < COUNT(words); i++)
    {
        CHECK(port_language_use(words[i].language));
        CHECK(strcmp(port_hint_text("the disc's"), words[i].text) == 0);
    }

    port_language_use(LANGUAGE_ENGLISH);
}

int main(void)
{
    int f;

    GlobalSave = &save;
    test_states();

    for (f = 0; f < COUNT(forges); f++)
    {
        test_changes(f);
        test_option(f);
    }

    test_other_rooms();
    test_words();
    puts("PASS hints " VARIANT);

    return 0;
}
