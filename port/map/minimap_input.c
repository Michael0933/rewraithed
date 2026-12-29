/* Session-only shortcuts. Never write changes to the launcher settings. */
#include <SDL.h>
#include "settings.h"
#include "port/minimap.h"

static const int scales[] = { 96, 72, 48, 32, 24, 16 };
static int zoom = 2, visible = 1;

/* The gameplay bindings win if a custom layout already uses a shortcut. */
static int free_button(SDL_GameController *pad, SDL_GameControllerButton button)
{
    if (!pad || !SDL_GameControllerGetButton(pad, button)) return 0;
    const ControlLayout *layout = &port_settings.layouts[CONTROLS_MODERN];
    const char *name = SDL_GameControllerGetStringForButton(button);
    for (int i = 0; i < BIND_COUNT; ++i)
        if (!SDL_strcasecmp(name, layout->joy[i])) return 0;
    return 1;
}

/* Ease the viewport diameter independently of terrain zoom. A quick second
 * tap advances the target from the current on-screen diameter. */
static void update_size(Uint32 now, int cycle)
{
    static const float sizes[] = { 1.0f, 1.5f, 2.0f };
    static int index;
    static float from = 1.0f;
    static Uint32 started;
    const Uint32 duration = 240;
    Uint32 elapsed = now - started;
    if (elapsed >= duration)
        from = sizes[index];
    float t = elapsed < duration ? (float)elapsed / duration : 1.0f;
    float ease = t * t * (3.0f - 2.0f * t);
    port_minimap_scale = from + (sizes[index] - from) * ease;
    if (cycle)
    {
        from = port_minimap_scale;
        started = now;
        index = (index + 1) % SDL_arraysize(sizes);
    }
}

int port_minimap_input(int playing, unsigned int now)
{
    static int held, bumper, longPress;
    static Uint32 since;
    static const ControlLayout *lastLayout;
    static SDL_Scancode keys[MAP_ACTIONS];
    const ControlLayout *layout = &port_settings.layouts[port_settings.controls];
    if (lastLayout != layout)
    {
        lastLayout = layout;
        bumper = 0;
        for (int i = 0; i < MAP_ACTIONS; ++i)
        {
            keys[i] = SDL_GetScancodeFromName(layout->mapKeys[i]);
            for (int j = 0; j < BIND_COUNT; ++j)
                if (keys[i] == SDL_GetScancodeFromName(layout->keys[j]) ||
                    keys[i] == SDL_GetScancodeFromName(layout->keys2[j]))
                    keys[i] = SDL_SCANCODE_UNKNOWN;
        }
    }

    const Uint8 *keyboard = SDL_GetKeyboardState(NULL);
    int down = 0;
    for (int i = 0; i < MAP_ACTIONS; ++i)
        if (keys[i] != SDL_SCANCODE_UNKNOWN && keyboard[keys[i]]) down |= 1 << i;

    SDL_GameController *pad = NULL;
    if (port_settings.joystick && port_settings.controls == CONTROLS_MODERN)
        pad = SDL_GameControllerFromPlayerIndex(0);
    if (free_button(pad, SDL_CONTROLLER_BUTTON_LEFTSTICK)) down |= 1 << MAP_ZOOM_OUT;
    if (free_button(pad, SDL_CONTROLLER_BUTTON_RIGHTSTICK)) down |= 1 << MAP_ZOOM_IN;
    int pressed = down & ~held;
    held = down;
    if (!playing)
    {
        bumper = 0;
        return 0;
    }

    /* A tap cycles sizes. A hold toggles visibility once and consumes the tap. */
    int lb = free_button(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
    if (lb && !bumper)
    {
        since = now;
        longPress = 0;
    }
    if (lb && !longPress && now - since >= 500)
    {
        pressed |= 1 << MAP_TOGGLE;
        longPress = 1;
    }
    if (pad && !lb && bumper && !longPress) pressed |= 1 << MAP_EXPAND;
    bumper = lb;

    if (pressed & (1 << MAP_TOGGLE)) visible = !visible;
    int resize = pressed & (1 << MAP_EXPAND);
    update_size(now, visible && resize);
    if (resize) visible = 1;
    if (visible && (pressed & (1 << MAP_ZOOM_IN)) && zoom + 1 < (int)SDL_arraysize(scales)) ++zoom;
    if (visible && (pressed & (1 << MAP_ZOOM_OUT)) && zoom > 0) --zoom;
    return visible ? scales[zoom] : 0;
}
