/*
 * The two control layouts in rewraithed.ini, and the file that the game uses. Then
 * the PlayStation button that each key, mouse button and pad button gives (PsyCross).
 * The test includes pc_main.c, because the game's main() is in the same file.
 */
#define main game_main
#include "../../src/pc_main.c"
#undef main

#include "../common/check.h"

#include <psx/libpad.h>
#include <string.h>
#include <unistd.h>

static PortSettings settings, again;
static char path[] = "/tmp/control_settings.XXXXXX";

static void load(const char *text)
{
    FILE *f = fopen(path, "w");

    CHECK((f != NULL) && (fputs(text, f) >= 0) && (fclose(f) == 0));
    port_settings_defaults(&settings);
    CHECK(port_settings_load(&settings, path));
}

/* the start of the game, up to a disc image that does not exist */
static const char *beside_game;     /* the file that the game loads without -ini */
void __wrap_port_settings_path(char *out, size_t size) { snprintf(out, size, "%s", beside_game); }
void port_map_psx_memory(void) {}
static int subtitles = -1;         /* the setting, when the game looks for their files */
static int language = LANGUAGE_AUTO;    /* the same. It comes first */
void port_language_start(void) { language = port_settings.language; }
void port_voices_start(void) { }
void port_subtitles_start(void) { CHECK(language == LANGUAGE_GERMAN); subtitles = port_settings.subtitles; }
int __wrap_SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *message, SDL_Window *window)
{
    (void)flags, (void)title, (void)message, (void)window;
    return 0;
}

/* --- what the player presses, in SDL --- */

extern struct { Sint32 deviceId; SDL_GameController *gc; unsigned char *padData; } g_controllers[];     /* PsyX_pad.cpp */
extern const unsigned char *g_sdlKeyboardState;
extern SDL_Window *g_window;
extern int g_port_menu_enter;
extern int g_port_pad_type;
extern int g_port_presses;
void PsyX_Pad_InternalPadUpdates(void);

enum { NOTHING = -1, KEY, MOUSE, BUTTON, AXIS, AXIS_BACK };       /* an axis has two directions */
static struct { int kind, code; } pressed;
static unsigned char keyboard[SDL_NUM_SCANCODES];
static int drift;       /* where the sticks rest */

const Uint8 *__wrap_SDL_GetKeyboardState(int *count) { (void)count; return keyboard; }
SDL_Window *__wrap_SDL_GetMouseFocus(void) { return g_window; }

Uint32 __wrap_SDL_GetMouseState(int *x, int *y)
{
    (void)x, (void)y;
    return (pressed.kind == MOUSE) ? SDL_BUTTON(pressed.code) : 0;
}

Uint8 __wrap_SDL_GameControllerGetButton(SDL_GameController *pad, SDL_GameControllerButton button)
{
    (void)pad;
    return (pressed.kind == BUTTON) && (pressed.code == (int)button);
}

Sint16 __wrap_SDL_GameControllerGetAxis(SDL_GameController *pad, SDL_GameControllerAxis axis)
{
    (void)pad;
    return (pressed.code != (int)axis) ? drift : (pressed.kind == AXIS) ? 32767 : (pressed.kind == AXIS_BACK) ? -32767 : 0;
}

/* any type but -1. The type of a real pad comes from its maker's number */
static SDL_GameControllerType pad_type = SDL_CONTROLLER_TYPE_XBOX360;
SDL_GameControllerType __wrap_SDL_GameControllerGetType(SDL_GameController *pad) { (void)pad; return pad_type; }

/* the PlayStation's buttons */
enum
{
    SELECT = 0x1, L3 = 0x2, R3 = 0x4, START = 0x8, UP = 0x10, RIGHT = 0x20, DOWN = 0x40, LEFT = 0x80,
    L2 = 0x100, R2 = 0x200, LOOK = L2 | R2,
    CROUCH = 0x400, STEALTH = 0x800, TELEKINESIS = 0x1000, FEED = 0x2000, JUMP = 0x4000, ATTACK = 0x8000
};

/* Each input that a layout uses. The others do nothing. */
static const struct { int kind, code, classic, modern; } inputs[] =
{
    { KEY, SDL_SCANCODE_W, UP, UP },
    { KEY, SDL_SCANCODE_S, DOWN, DOWN },
    { KEY, SDL_SCANCODE_A, LEFT, LEFT },
    { KEY, SDL_SCANCODE_D, RIGHT, RIGHT },
    { KEY, SDL_SCANCODE_UP, UP, UP },
    { KEY, SDL_SCANCODE_DOWN, DOWN, DOWN },
    { KEY, SDL_SCANCODE_LEFT, LEFT, LEFT },
    { KEY, SDL_SCANCODE_RIGHT, RIGHT, RIGHT },
    { KEY, SDL_SCANCODE_SPACE, JUMP, JUMP },
    { KEY, SDL_SCANCODE_LSHIFT, STEALTH, STEALTH },
    { KEY, SDL_SCANCODE_TAB, SELECT, SELECT },
    { KEY, SDL_SCANCODE_ESCAPE, START, START },
    { KEY, SDL_SCANCODE_Q, L2, TELEKINESIS },
    { KEY, SDL_SCANCODE_E, R2, FEED },
    { KEY, SDL_SCANCODE_LCTRL, 0, CROUCH },
    { KEY, SDL_SCANCODE_F, FEED, FEED },
    { KEY, SDL_SCANCODE_V, ATTACK, ATTACK },
    { KEY, SDL_SCANCODE_R, TELEKINESIS, TELEKINESIS },
    { KEY, SDL_SCANCODE_C, CROUCH, CROUCH },
    { MOUSE, SDL_BUTTON_LEFT, ATTACK, ATTACK },
    { MOUSE, SDL_BUTTON_MIDDLE, TELEKINESIS, TELEKINESIS },
    { MOUSE, SDL_BUTTON_RIGHT, LOOK, LOOK },
    { BUTTON, SDL_CONTROLLER_BUTTON_A, JUMP, JUMP },
    { BUTTON, SDL_CONTROLLER_BUTTON_B, FEED, FEED },
    { BUTTON, SDL_CONTROLLER_BUTTON_X, ATTACK, ATTACK },
    { BUTTON, SDL_CONTROLLER_BUTTON_Y, TELEKINESIS, TELEKINESIS },
    { BUTTON, SDL_CONTROLLER_BUTTON_BACK, SELECT, SELECT },
    { BUTTON, SDL_CONTROLLER_BUTTON_START, START, START },
    { BUTTON, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, CROUCH, 0 },
    { BUTTON, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, STEALTH, STEALTH },
    { BUTTON, SDL_CONTROLLER_BUTTON_LEFTSTICK, L3, L3 },
    { BUTTON, SDL_CONTROLLER_BUTTON_RIGHTSTICK, R3, R3 },
    { BUTTON, SDL_CONTROLLER_BUTTON_DPAD_UP, UP, UP },
    { BUTTON, SDL_CONTROLLER_BUTTON_DPAD_DOWN, DOWN, DOWN },
    { BUTTON, SDL_CONTROLLER_BUTTON_DPAD_LEFT, LEFT, LEFT },
    { BUTTON, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, RIGHT, RIGHT },
    { AXIS, SDL_CONTROLLER_AXIS_TRIGGERLEFT, L2, CROUCH },
    { AXIS, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, R2, LOOK },
    /* analog in the modern layout */
    { AXIS, SDL_CONTROLLER_AXIS_LEFTX, RIGHT, 0 },
    { AXIS_BACK, SDL_CONTROLLER_AXIS_LEFTX, LEFT, 0 },
    { AXIS, SDL_CONTROLLER_AXIS_LEFTY, DOWN, 0 },
    { AXIS_BACK, SDL_CONTROLLER_AXIS_LEFTY, UP, 0 },
};

static void apply(int controls)
{
    port_settings = settings;
    port_settings.controls = controls;
    port_apply_controls();
}

/* presses each input of the keyboard, the mouse and the pad, one at a time */
static void check_inputs(int controls)
{
    static const struct { int first, end; } codes[] =
    {
        [KEY] = { 1, SDL_NUM_SCANCODES }, [MOUSE] = { 1, MOUSE_BUTTON_COUNT }, [BUTTON] = { 0, SDL_CONTROLLER_BUTTON_MAX },
        [AXIS] = { 0, SDL_CONTROLLER_AXIS_MAX }, [AXIS_BACK] = { 0, SDL_CONTROLLER_AXIS_TRIGGERLEFT },
    };
    static unsigned char pad[34];
    int kind, code, i;

    /* PsyX_Initialise: what no layout has */
    g_cfg_controllerMapping.gc_l3 = SDL_CONTROLLER_BUTTON_LEFTSTICK;
    g_cfg_controllerMapping.gc_r3 = SDL_CONTROLLER_BUTTON_RIGHTSTICK;
    g_cfg_controllerMapping.gc_axis_left_x = SDL_CONTROLLER_AXIS_LEFTX | CONTROLLER_MAP_FLAG_AXIS;
    g_cfg_controllerMapping.gc_axis_left_y = SDL_CONTROLLER_AXIS_LEFTY | CONTROLLER_MAP_FLAG_AXIS;
    g_cfg_controllerMapping.gc_axis_right_x = SDL_CONTROLLER_AXIS_RIGHTX | CONTROLLER_MAP_FLAG_AXIS;
    g_cfg_controllerMapping.gc_axis_right_y = SDL_CONTROLLER_AXIS_RIGHTY | CONTROLLER_MAP_FLAG_AXIS;

    apply(controls);
    PadInitDirect(pad, NULL);
    PadStartCom();
    g_controllers[0].gc = (SDL_GameController *)&pressed;
    g_window = (SDL_Window *)&pressed;
    g_sdlKeyboardState = keyboard;
    g_port_menu_enter = 0;

    if (g_port_pad_type == -1)
    {
        static int before;

        /* a pad that is there from the start counts as used */
        PsyX_Pad_InternalPadUpdates();
        CHECK(before || (g_port_pad_type == pad_type));
        before = 1;
    }

    for (kind = KEY; kind <= AXIS_BACK; kind++)
    {
        for (code = codes[kind].first; code < codes[kind].end; code++)
        {
            int expected = 0;
            int got;

            for (i = 0; i < COUNT(inputs); i++)
            {
                if ((inputs[i].kind == kind) && (inputs[i].code == code))
                {
                    expected = (controls == CONTROLS_MODERN) ? inputs[i].modern : inputs[i].classic;
                }
            }

            pressed.kind = kind;
            pressed.code = code;
            keyboard[code] = (kind == KEY);
            PsyX_Pad_InternalPadUpdates();
            keyboard[code] = 0;
            got = 0xFFFF & ~(pad[2] | (pad[3] << 8));

            if (got != expected)
            {
                fprintf(stderr, "%s %s: kind %d code %d gives %#x, not %#x\n", VARIANT, scenario, kind, code, got, expected);
                abort();
            }
        }
    }
}

/* the PlayStation's buttons that an input gives now */
static int press(int kind, int code)
{
    static unsigned char pad[34];

    pressed.kind = kind;
    pressed.code = code;
    keyboard[code] = (kind == KEY);
    PadInitDirect(pad, NULL);
    PsyX_Pad_InternalPadUpdates();
    keyboard[code] = 0;

    return 0xFFFF & ~(pad[2] | (pad[3] << 8));
}

/* What the hints show (button_icons.c) gives the button that they mean, also with the player's own bindings. */
static void check_bound(int controls)
{
    static const int bits[BIND_COUNT] = { UP, DOWN, LEFT, RIGHT, JUMP, FEED, ATTACK, TELEKINESIS, CROUCH, L2, STEALTH, R2, SELECT, START };
    int i;

    apply(controls);

    for (i = 0; i < BIND_COUNT; i++)
    {
        int key = port_bound_keys[i], button = port_bound_pads[i];
        int none = (settings.layouts[controls].keys[i][0] == '\0') && (settings.layouts[controls].keys2[i][0] == '\0');

        CHECK((key > 0) == !none);
        CHECK(none || (press(KEY, key) & bits[i]));
        CHECK((button >= 0) == (strcmp(settings.layouts[controls].joy[i], "none") != 0));
        CHECK((button < 0) || (press((button & CONTROLLER_MAP_FLAG_AXIS) ? AXIS : BUTTON, button & ~CONTROLLER_MAP_FLAG_AXIS) & bits[i]));
    }
}

static void check_device(void)
{
    static const struct { const char *name; int kind, code, joystick, there, keyboard; } row[] =
    {
        { "a key", KEY, SDL_SCANCODE_W, 1, 1, 1 },
        { "nothing: the device from before", NOTHING, 0, 1, 1, 1 },
        { "a button", BUTTON, SDL_CONTROLLER_BUTTON_A, 1, 1, 0 },
        { "nothing after the button", NOTHING, 0, 1, 1, 0 },
        { "the mouse", MOUSE, SDL_BUTTON_LEFT, 1, 1, 1 },
        { "a button that no layout has", BUTTON, SDL_CONTROLLER_BUTTON_GUIDE, 1, 1, 0 },
        { "a key that no layout has", KEY, SDL_SCANCODE_F9, 1, 1, 0 },
        { "a second key", KEY, SDL_SCANCODE_UP, 1, 1, 1 },
        { "a stick, analog in the modern layout", AXIS, SDL_CONTROLLER_AXIS_LEFTX, 1, 1, 0 },
        { "the pad is gone", NOTHING, 0, 1, 0, 1 },
        { "it is back, and nobody has used it", NOTHING, 0, 1, 1, 1 },
        { "the right stick", AXIS_BACK, SDL_CONTROLLER_AXIS_RIGHTY, 1, 1, 0 },
        { "a key again", KEY, SDL_SCANCODE_W, 1, 1, 1 },
        { "the joystick is off in the settings", BUTTON, SDL_CONTROLLER_BUTTON_A, 0, 1, 1 },
    };
    int i;

    apply(CONTROLS_MODERN);

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        g_port_joystick = row[i].joystick;
        g_controllers[0].gc = row[i].there ? (SDL_GameController *)&pressed : NULL;
        press(row[i].kind, row[i].code);
        CHECK(g_port_pad_type == (row[i].keyboard ? -1 : SDL_CONTROLLER_TYPE_XBOX360));
    }

    scenario = "a worn stick is not a use";
    g_port_joystick = 1;
    g_controllers[0].gc = (SDL_GameController *)&pressed;
    drift = 9000;
    press(NOTHING, 0);
    CHECK(g_port_pad_type == -1);
    drift = 0;

    scenario = "another pad";
    pad_type = SDL_CONTROLLER_TYPE_PS5;
    press(BUTTON, SDL_CONTROLLER_BUTTON_A);
    CHECK(g_port_pad_type == SDL_CONTROLLER_TYPE_PS5);
}

/* the new presses that the prompt in a scene counts */
static void check_presses(void)
{
    static const struct { const char *name; int kind, code, joystick, counts; } row[] =
    {
        { "a key", KEY, SDL_SCANCODE_W, 1, 1 },
        { "a key that no layout has", KEY, SDL_SCANCODE_KP_5, 1, 1 },
        { "a key of the video settings", KEY, SDL_SCANCODE_F6, 1, 0 },
        { "another one, which is a button in this layout", KEY, SDL_SCANCODE_F5, 1, 1 },
        { "Alt, for Alt and Enter", KEY, SDL_SCANCODE_LALT, 1, 0 },
        { "the other Alt", KEY, SDL_SCANCODE_RALT, 1, 0 },
        { "Print Screen", KEY, SDL_SCANCODE_PRINTSCREEN, 1, 0 },
        { "a mouse button", MOUSE, SDL_BUTTON_LEFT, 1, 1 },
        { "a mouse button that no layout has", MOUSE, SDL_BUTTON_X2, 1, 1 },
        { "a button", BUTTON, SDL_CONTROLLER_BUTTON_A, 1, 1 },
        { "the last button of a pad", BUTTON, SDL_CONTROLLER_BUTTON_MAX - 1, 1, 1 },
        { "the left trigger", AXIS, SDL_CONTROLLER_AXIS_TRIGGERLEFT, 1, 1 },
        { "the right trigger", AXIS, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 1, 1 },
        { "a stick", AXIS, SDL_CONTROLLER_AXIS_RIGHTX, 1, 0 },
        { "the joystick is off in the settings", BUTTON, SDL_CONTROLLER_BUTTON_A, 0, 0 },
    };
    int i, before;

    apply(CONTROLS_MODERN);

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].name;
        g_port_joystick = row[i].joystick;
        press(NOTHING, 0);
        before = g_port_presses;
        press(row[i].kind, row[i].code);
        CHECK((g_port_presses != before) == row[i].counts);
        before = g_port_presses;
        press(row[i].kind, row[i].code);
        CHECK(g_port_presses == before);            /* he still holds it */
        press(NOTHING, 0);
        CHECK(g_port_presses == before);
    }

    scenario = "from a trigger to a button";
    g_port_joystick = 1;
    press(AXIS, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    before = g_port_presses;
    press(BUTTON, SDL_CONTROLLER_BUTTON_A);
    CHECK(g_port_presses != before);
    press(NOTHING, 0);
    before = g_port_presses;

    scenario = "no pad";
    g_controllers[0].gc = NULL;
    press(BUTTON, SDL_CONTROLLER_BUTTON_A);
    CHECK(g_port_presses == before);
    g_controllers[0].gc = (SDL_GameController *)&pressed;
}

int main(void)
{
    ControlLayout *classic = &settings.layouts[CONTROLS_CLASSIC], *modern = &settings.layouts[CONTROLS_MODERN];
    int file = mkstemp(path);
    int l, i;

    CHECK(file >= 0);
    close(file);

    scenario = "a file from before keeps its keys in the classic layout";
    load("[Keys]\nCross=J\n[Alternate Keys]\nCross=K\nUp=\n[Mouse]\nAttack=X1\nInvertAim=Yes\n"
         "[Joystick]\nEnabled=No\nL1=y\nCircle=\n");
    CHECK((settings.controls == CONTROLS_MODERN) && (settings.cameraSensitivity == 5) && !settings.invertCameraX);
    CHECK(settings.invertAim && !settings.joystick);
    CHECK((strcmp(classic->keys[BIND_CROSS], "J") == 0) && (strcmp(classic->keys2[BIND_CROSS], "K") == 0));
    CHECK((classic->keys2[BIND_UP][0] == '\0') && (classic->mouse[MOUSE_ATTACK] == MOUSE_X1));
    CHECK((strcmp(classic->joy[BIND_L1], "y") == 0) && (strcmp(classic->joy[BIND_CIRCLE], "b") == 0));

    scenario = "and the modern one has its defaults";
    port_settings_defaults(&again);
    CHECK(memcmp(modern, &again.layouts[CONTROLS_MODERN], sizeof(*modern)) == 0);

    scenario = "a saved file loads the same";
    strcpy(modern->keys[BIND_CROSS], "P");
    strcpy(modern->keys2[BIND_L1], "O");
    strcpy(modern->joy[BIND_CROSS], "none");
    modern->mouse[MOUSE_AIM] = MOUSE_X2;
    classic->keys[BIND_START][0] = '\0';
    settings.controls = CONTROLS_CLASSIC;
    settings.cameraSensitivity = 7;
    settings.invertCameraX = 1;
    CHECK(port_settings_save(&settings, path));
    port_settings_defaults(&again);
    CHECK(port_settings_load(&again, path));
    CHECK((again.controls == CONTROLS_CLASSIC) && (again.cameraSensitivity == 7) && again.invertCameraX);
    CHECK(again.invertAim && !again.joystick);
    CHECK(strcmp(again.layouts[CONTROLS_MODERN].keys[BIND_CROSS], "P") == 0);
    CHECK(again.layouts[CONTROLS_CLASSIC].keys[BIND_START][0] == '\0');

    /* by name, as what is after a name's end does not matter */
    for (l = 0; l < CONTROLS_COUNT; l++)
    {
        for (i = 0; i < BIND_COUNT; i++)
        {
            CHECK(strcmp(settings.layouts[l].keys[i], again.layouts[l].keys[i]) == 0);
            CHECK(strcmp(settings.layouts[l].keys2[i], again.layouts[l].keys2[i]) == 0);
            CHECK(strcmp(settings.layouts[l].joy[i], again.layouts[l].joy[i]) == 0);
        }

        CHECK(memcmp(settings.layouts[l].mouse, again.layouts[l].mouse, sizeof(again.layouts[l].mouse)) == 0);
    }

    scenario = "the day and night cycle: off in retail, on with -uncut, and each has its own value";
    load("VSync=Yes\n");
    CHECK(!settings.dayNight && settings.uncutDayNight);

    for (i = 0; i < 4; i++)
    {
        settings.dayNight = i & 1;
        settings.uncutDayNight = i >> 1;
        CHECK(port_settings_save(&settings, path));
        port_settings_defaults(&again);
        CHECK(port_settings_load(&again, path));
        CHECK((again.dayNight == (i & 1)) && (again.uncutDayNight == (i >> 1)));
    }

    scenario = "the subtitles are on by default, and a chosen No stays";
    load("VSync=Yes\n");
    CHECK(settings.subtitles);
    settings.subtitles = 0;
    CHECK(port_settings_save(&settings, path));
    port_settings_defaults(&again);
    CHECK(port_settings_load(&again, path) && !again.subtitles);

    scenario = "the hints are on by default, and a chosen No stays";
    CHECK(settings.hints);
    settings.subtitles = 1;
    settings.hints = 0;
    CHECK(port_settings_save(&settings, path));
    port_settings_defaults(&again);
    CHECK(port_settings_load(&again, path) && !again.hints);
    load("Hints=Yes\n");
    CHECK(settings.hints);

    scenario = "each language";
    CHECK(settings.language == LANGUAGE_AUTO);

    for (i = LANGUAGE_AUTO; i < LANGUAGE_COUNT; i++)
    {
        settings.language = i;
        CHECK(port_settings_save(&settings, path));
        port_settings_defaults(&again);
        again.language = LANGUAGE_FRENCH;
        CHECK(port_settings_load(&again, path) && (again.language == i));
    }

    scenario = "a [Modern ...] section changes only the modern layout";
    load("[Modern Keys]\nCross=J\n[Modern Alternate Keys]\nCross=K\n[Modern Mouse]\nAttack=X1\n[Modern Joystick]\nCross=y\n");
    CHECK((strcmp(modern->keys[BIND_CROSS], "J") == 0) && (strcmp(modern->keys2[BIND_CROSS], "K") == 0));
    CHECK((modern->mouse[MOUSE_ATTACK] == MOUSE_X1) && (strcmp(modern->joy[BIND_CROSS], "y") == 0));
    port_settings_defaults(&again);
    CHECK(memcmp(classic, &again.layouts[CONTROLS_CLASSIC], sizeof(*classic)) == 0);

    scenario = "and a section after it is of the classic layout again";
    load("[Modern Keys]\nCross=J\n[Keys]\nCross=K\n");
    CHECK((strcmp(modern->keys[BIND_CROSS], "J") == 0) && (strcmp(classic->keys[BIND_CROSS], "K") == 0));

    scenario = "a sensitivity that does not exist";
    load("[Controls]\nCameraSensitivity=11\n");
    CHECK(settings.cameraSensitivity == 5);

    scenario = "the default inputs, modern";
    check_inputs(CONTROLS_MODERN);
    scenario = "the default inputs, classic";
    check_inputs(CONTROLS_CLASSIC);
    scenario = "the default inputs, back to modern";
    check_inputs(CONTROLS_MODERN);

    scenario = "the hints name the inputs that work, modern";
    check_bound(CONTROLS_MODERN);
    scenario = "the hints name the inputs that work, classic";
    check_bound(CONTROLS_CLASSIC);

    scenario = "also the player's own";
    load("[Modern Keys]\nCross=J\nCircle=\nL1=\nR1=F5\n[Modern Alternate Keys]\nL1=Keypad 3\nCircle=\n"
         "[Modern Joystick]\nCross=rightstick\nL1=leftshoulder\nL2=lefttrigger\nTriangle=none\nSelect=dpup\n");
    check_bound(CONTROLS_MODERN);
    CHECK((port_bound_keys[BIND_CROSS] == SDL_SCANCODE_J) && (port_bound_keys[BIND_L1] == SDL_SCANCODE_KP_3) && (port_bound_keys[BIND_CIRCLE] == 0));
    CHECK((port_bound_pads[BIND_CROSS] == SDL_CONTROLLER_BUTTON_RIGHTSTICK) && (port_bound_pads[BIND_TRIANGLE] < 0));
    check_device();
    check_presses();

    scenario = "the icons of the hints: automatic, and each choice is saved";
    load("[Controls]\nButtonIcons=Dreamcast\n");
    CHECK(settings.buttonIcons == ICONS_AUTO);

    for (i = 0; i < ICONS_COUNT; i++)
    {
        settings.buttonIcons = i;
        CHECK(port_settings_save(&settings, path));
        port_settings_defaults(&again);
        CHECK(port_settings_load(&again, path) && (again.buttonIcons == i));
    }

    scenario = "-ini gives the settings file";
    load("Logging=No\nSubtitles=No\nLanguage=german\nParameters=-ini other.ini\n");
    beside_game = "/no/rewraithed.ini";
    CHECK(game_main(5, (char *[]){ "game", "-ini", path, "-cd", "/no/disc.bin", NULL }) == 1);
    CHECK((strcmp(port_ini_path(), path) == 0) && (subtitles == 0));

    scenario = "but not in the launcher's Parameters";
    beside_game = path;
    CHECK(game_main(3, (char *[]){ "game", "-cd", "/no/disc.bin", NULL }) == 1);
    CHECK((strcmp(port_arg("-ini"), "other.ini") == 0) && (strcmp(port_ini_path(), path) == 0));

    unlink(path);
    puts("PASS control_settings " VARIANT);

    return 0;
}
