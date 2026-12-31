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
void PsyX_Pad_InternalPadUpdates(void);

enum { KEY, MOUSE, BUTTON, AXIS, AXIS_BACK };       /* an axis has two directions */
static struct { int kind, code; } pressed;
static unsigned char keyboard[SDL_NUM_SCANCODES];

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
    return (pressed.code != (int)axis) ? 0 : (pressed.kind == AXIS) ? 32767 : (pressed.kind == AXIS_BACK) ? -32767 : 0;
}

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
