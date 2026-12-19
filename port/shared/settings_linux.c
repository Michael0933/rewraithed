/* Linux display defaults and settings path. */
#include "settings.h"

#include <stdio.h>

#include <SDL.h>

extern void port_exe_folder(char *out, size_t size);

void port_settings_display_defaults(PortSettings *settings)
{
    SDL_DisplayMode displayMode;

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
    {
        return;
    }

    if (SDL_GetDesktopDisplayMode(0, &displayMode) == 0 && displayMode.w >= 640 && displayMode.h >= 480)
    {
        settings->width = displayMode.w;
        settings->height = displayMode.h;
        settings->refresh = displayMode.refresh_rate;
    }

    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void port_settings_path(char *out, size_t size)
{
    char executableDirectory[1024];

    port_exe_folder(executableDirectory, sizeof(executableDirectory));
    snprintf(out, size, "%s/rewraithed.ini", executableDirectory);
}
