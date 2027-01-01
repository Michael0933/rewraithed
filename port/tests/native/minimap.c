/* Exercise the Modern controller shortcuts without a disc or physical pad. */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include "settings.h"
#include "port/minimap.h"

PortSettings port_settings;
float port_minimap_scale = 1.0f;
static unsigned int now;
static SDL_Joystick *stick;

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "Failed at %d: %s\n", __LINE__, #test); return 1; } } while (0)

static int button(SDL_GameControllerButton button, int pressed)
{
    SDL_JoystickSetVirtualButton(stick, button, pressed);
    SDL_JoystickUpdate();
    return port_minimap_input(1, now);
}

int main(void)
{
    SDL_SetMainReady();
    CHECK(SDL_Init(SDL_INIT_GAMECONTROLLER) == 0);
    int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
        SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
    CHECK(index >= 0);
    SDL_GameController *pad = SDL_GameControllerOpen(index);
    CHECK(pad);
    SDL_GameControllerSetPlayerIndex(pad, 0);
    stick = SDL_GameControllerGetJoystick(pad);
    port_settings.controls = CONTROLS_MODERN;
    port_settings.joystick = 1;

    const SDL_GameControllerButton lb = SDL_CONTROLLER_BUTTON_LEFTSHOULDER;
    const SDL_GameControllerButton l3 = SDL_CONTROLLER_BUTTON_LEFTSTICK;
    const SDL_GameControllerButton r3 = SDL_CONTROLLER_BUTTON_RIGHTSTICK;
    CHECK(port_minimap_size(960, 720) == 180);
    CHECK(button(lb, 1) == 48);
    CHECK(button(lb, 0) == 48 && port_minimap_size(960, 720) == 180);
    now += 120;
    CHECK(port_minimap_input(1, now) == 48 && port_minimap_size(960, 720) == 225);
    now += 120;
    button(lb, 1);
    CHECK(port_minimap_size(960, 720) == 270);
    button(lb, 0);
    now += 240;
    button(lb, 1);
    CHECK(port_minimap_size(960, 720) == 360);
    button(lb, 0);
    now += 240;
    button(lb, 1);
    CHECK(port_minimap_size(960, 720) == 180);
    button(lb, 0);

    /* Redirect a transition halfway through without jumping to the next stop. */
    now += 120;
    button(lb, 1);
    button(lb, 0);
    CHECK(port_minimap_size(960, 720) == 225);
    now += 240;
    CHECK(port_minimap_input(1, now) == 48 && port_minimap_size(960, 720) == 360);
    CHECK(button(r3, 1) == 32);
    CHECK(button(r3, 1) == 32);
    button(r3, 0);
    CHECK(button(l3, 1) == 48);
    button(l3, 0);
    for (int i = 0; i < 6; ++i)
    {
        button(l3, 1);
        button(l3, 0);
    }
    CHECK(port_minimap_input(1, now) == 96);
    for (int i = 0; i < 6; ++i)
    {
        button(r3, 1);
        button(r3, 0);
    }
    CHECK(port_minimap_input(1, now) == 16);
    for (int i = 0; i < 3; ++i)
    {
        button(l3, 1);
        button(l3, 0);
    }

    button(lb, 1);
    now += 510;
    CHECK(button(lb, 1) == 0);
    CHECK(button(lb, 0) == 0 && port_minimap_scale == 2.0f);
    button(lb, 1);
    CHECK(button(lb, 0) == 48 && port_minimap_scale == 2.0f);

    SDL_strlcpy(port_settings.layouts[CONTROLS_MODERN].joy[BIND_L1], "leftshoulder", 24);
    button(lb, 1);
    button(lb, 0);
    now += 240;
    CHECK(port_minimap_input(1, now) == 48 && port_minimap_scale == 2.0f);
    port_settings.controls = CONTROLS_CLASSIC;
    CHECK(button(r3, 1) == 48);
    button(r3, 0);
    port_settings.controls = CONTROLS_MODERN;
    port_settings.joystick = 0;
    CHECK(button(l3, 1) == 48);
    SDL_GameControllerClose(pad);
    SDL_JoystickDetachVirtual(index);
    SDL_Quit();
    puts("minimap: passed");
    return 0;
}
