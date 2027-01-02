/*
 * rewraithed.ini: a plain "key=value" file in sections, read and written by
 * both the game and the launcher. Unknown keys are ignored, missing ones
 * keep their defaults.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"

const char *const port_bind_names[BIND_COUNT] = {
    "Up", "Down", "Left", "Right",
    "Cross", "Circle", "Square", "Triangle",
    "L1", "L2", "R1", "R2",
    "Select", "Start",
};

static const ControlLayout default_layouts[CONTROLS_COUNT] = {
    /* Keyboard defaults, as SDL scancode names: WASD (or the arrows) to move,
     * Space jumps (Cross), F feeds (Circle), V attacks (Square), R is
     * telekinesis (Triangle), C crouches (L1), Q and E look around (L2, R2),
     * Left Shift is stealth (R1), Tab the glyph menu (Select), Escape pauses
     * (Start). Aiming is L2 + R2 + Triangle; the Ctrl keys are left out, as many
     * keyboards cannot report three keys with both of them. */
    [CONTROLS_CLASSIC] = {
        .keys = {
            "W", "S", "A", "D",
            "Space", "F", "V", "R",
            "C", "Q", "Left Shift", "E",
            "Tab", "Escape",
        },
        .keys2 = { "Up", "Down", "Left", "Right" },
        .mouse = { MOUSE_LEFT, MOUSE_MIDDLE, MOUSE_RIGHT },
        /* joystick defaults: the PlayStation pad's layout on an Xbox-style pad */
        .joy = {
            "dpup", "dpdown", "dpleft", "dpright",
            "a", "b", "x", "y",
            "leftshoulder", "lefttrigger", "rightshoulder", "righttrigger",
            "back", "start",
        },
    },
    /* The right mouse button or the right trigger presses L2 and R2 together. */
    [CONTROLS_MODERN] = {
        .keys = {
            "W", "S", "A", "D",
            "Space", "E", "V", "Q",
            "Left Ctrl", "", "Left Shift", "",
            "Tab", "Escape",
        },
        .keys2 = {
            "Up", "Down", "Left", "Right",
            "", "F", "", "R",
            "C",
        },
        .mouse = { MOUSE_LEFT, MOUSE_MIDDLE, MOUSE_RIGHT },
        .joy = {
            "dpup", "dpdown", "dpleft", "dpright",
            "a", "b", "x", "y",
            "lefttrigger", "righttrigger", "rightshoulder", "righttrigger",
            "back", "start",
        },
    },
};

/* The Modern layout has sections of its own, such as [Modern Keys]. */
static const char *const map_names[MAP_ACTIONS] = { "Minimap", "ExpandMap", "ZoomIn", "ZoomOut" };
static const char *const layout_prefixes[CONTROLS_COUNT] = { "", "Modern " };

const char *const port_joy_button_names[JOY_BUTTON_COUNT] = {
    "none", "a", "b", "x", "y", "leftshoulder", "rightshoulder", "lefttrigger", "righttrigger",
    "leftstick", "rightstick", "back", "start", "dpup", "dpdown", "dpleft", "dpright",
};

/* the menu shows them too, and its font has no capitals */
const char *const port_icon_names[ICONS_COUNT] = { "auto", "playstation", "xbox", "switch", "keyboard" };
const char *const port_mouse_action_names[MOUSE_COUNT] = { "Attack", "Telekinesis", "Aim" };
const char *const port_mouse_button_names[MOUSE_BUTTON_COUNT] = { "None", "Left", "Middle", "Right", "X1", "X2" };

const char *const port_language_names[LANGUAGE_COUNT] = { "English", "French", "German", "Italian", "Spanish" };

static const char *const display_names[] = { "Windowed", "Fullscreen", "Borderless" };

void port_settings_defaults(PortSettings *s)
{
    memset(s, 0, sizeof(*s));

    /* fullscreen at the desktop's own resolution and refresh rate */
    s->display = DISPLAY_FULLSCREEN;
    s->minimapCollectibles = 1;
    s->width = 1280;
    s->height = 960;
    s->refresh = 0;

    {
        DEVMODEA mode;

        memset(&mode, 0, sizeof(mode));
        mode.dmSize = sizeof(mode);

        if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &mode) && (mode.dmPelsWidth >= 640) && (mode.dmPelsHeight >= 480))
        {
            s->width = (int)mode.dmPelsWidth;
            s->height = (int)mode.dmPelsHeight;
            s->refresh = (mode.dmDisplayFrequency > 1) ? (int)mode.dmDisplayFrequency : 0;
        }
    }

    s->scaleLinear = 0;
    s->renderer = RENDERER_OPENGL;
    s->vsync = 1;
    s->focusWindow = 1;
    s->pillarbox = 1;
    s->filtering = 0;
    s->pgxp = 1;
    s->antialiasing = 0;

    s->gameVersion = GAME_RETAIL;
    s->skipIntros = SKIP_NONE;
    s->dithering = 0;
    s->preloadChunks = 0;
    s->debugMenu = 1;
    s->logging = 1;
    s->fpsLimit = 60;
    s->discordPresence = 1;
    s->nightly = -1;
    s->checkUpdates = 1;
    s->achievements = 1;
    s->underChargers = 1;
    s->quickMusic = 1;
    s->uncutDayNight = 1;
    s->subtitles = 1;
    s->hints = 1;
    s->language = LANGUAGE_AUTO;
    s->noPuzzleRespawn = 1;
    s->fireReaverLight = 1;

    s->controls = CONTROLS_MODERN;
    memcpy(s->layouts, default_layouts, sizeof(s->layouts));
    for (int i = 0; i < CONTROLS_COUNT; i++)
    {
        strcpy(s->layouts[i].mapKeys[MAP_TOGGLE], "M");
        strcpy(s->layouts[i].mapKeys[MAP_EXPAND], "G");
        strcpy(s->layouts[i].mapKeys[MAP_ZOOM_IN], "=");
        strcpy(s->layouts[i].mapKeys[MAP_ZOOM_OUT], "-");
    }
    s->joystick = 1;
    s->cameraSensitivity = 5;
}

void port_settings_path(char *out, size_t size)
{
    char exe[MAX_PATH];
    char *slash;
    DWORD n = GetModuleFileNameA(NULL, exe, sizeof(exe));

    if ((n == 0) || (n >= sizeof(exe)))
    {
        snprintf(out, size, "rewraithed.ini");
        return;
    }

    slash = strrchr(exe, '\\');

    if (slash != NULL)
    {
        slash[1] = '\0';
    }

    snprintf(out, size, "%srewraithed.ini", exe);
}

static char *trim(char *s)
{
    char *end;

    while ((*s == ' ') || (*s == '\t'))
    {
        s++;
    }

    end = s + strlen(s);

    while ((end > s) && ((end[-1] == ' ') || (end[-1] == '\t') || (end[-1] == '\r') || (end[-1] == '\n')))
    {
        *--end = '\0';
    }

    return s;
}

static int yes(const char *v)
{
    return (_stricmp(v, "yes") == 0) || (_stricmp(v, "on") == 0) || (_stricmp(v, "true") == 0) || (atoi(v) != 0);
}

static int language_named(const char *name, int other)
{
    int i = 0;

    while ((i < LANGUAGE_COUNT) && (_stricmp(name, port_language_names[i]) != 0))
    {
        i++;
    }

    return (i < LANGUAGE_COUNT) ? i : other;
}

int port_settings_load(PortSettings *s, const char *path)
{
    char line[600];
    char section[32] = "";
    int modernToggle = 0;
    const char *modern = layout_prefixes[CONTROLS_MODERN];
    ControlLayout *layout = &s->layouts[CONTROLS_CLASSIC];
    FILE *f = fopen(path, "r");

    if (f == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), f) != NULL)
    {
        char *p = trim(line);
        char *eq;
        char *key;
        char *value;
        int i;

        if ((*p == '\0') || (*p == ';') || (*p == '#'))
        {
            continue;
        }

        if (*p == '[')
        {
            char *close = strchr(p, ']');

            if (close != NULL)
            {
                *close = '\0';
                p++;
                layout = &s->layouts[CONTROLS_CLASSIC];

                if (_strnicmp(p, modern, strlen(modern)) == 0)
                {
                    p += strlen(modern);
                    layout = &s->layouts[CONTROLS_MODERN];
                }

                snprintf(section, sizeof(section), "%s", p);
            }

            continue;
        }

        eq = strchr(p, '=');

        if (eq == NULL)
        {
            continue;
        }

        *eq = '\0';
        key = trim(p);
        value = trim(eq + 1);

        if (_stricmp(section, "Alternate Keys") == 0)
        {
            for (i = 0; i < BIND_COUNT; i++)
            {
                if (_stricmp(key, port_bind_names[i]) == 0)
                {
                    snprintf(layout->keys2[i], sizeof(layout->keys2[i]), "%s", value);
                }
            }

            continue;
        }

        if (_stricmp(section, "Mouse") == 0)
        {
            int b;

            if (_stricmp(key, "InvertAim") == 0)
            {
                s->invertAim = yes(value);
                continue;
            }

            for (i = 0; i < MOUSE_COUNT; i++)
            {
                if (_stricmp(key, port_mouse_action_names[i]) != 0)
                {
                    continue;
                }

                for (b = 0; b < MOUSE_BUTTON_COUNT; b++)
                {
                    if (_stricmp(value, port_mouse_button_names[b]) == 0)
                    {
                        layout->mouse[i] = b;
                    }
                }
            }

            continue;
        }

        if (_stricmp(section, "Joystick") == 0)
        {
            if (_stricmp(key, "Enabled") == 0)
            {
                s->joystick = yes(value);
            }

            for (i = 0; i < BIND_COUNT; i++)
            {
                if ((_stricmp(key, port_bind_names[i]) == 0) && (*value != '\0'))
                {
                    snprintf(layout->joy[i], sizeof(layout->joy[i]), "%s", value);
                }
            }

            continue;
        }

        if (_stricmp(section, "Folders") == 0)
        {
            for (i = 0; i < FOLDER_COUNT; i++)
            {
                if (_stricmp(key, game_folder_keys[i]) == 0)
                {
                    snprintf(s->folders[i], sizeof(s->folders[i]), "%s", value);
                }
            }

            continue;
        }

        if (_stricmp(section, "Mods") == 0)
        {
            int builtIn = 0;

            /* a mod until it was an option of its own ([Game]) */
            if (_stricmp(key, "SR2Intro") == 0)
            {
                s->sr2Intro = s->sr2Intro || yes(value);
                continue;
            }

            for (i = 0; i < MOD_COUNT; i++)
            {
                if (_stricmp(key, port_mods[i].key) == 0)
                {
                    s->mods[i] = yes(value);
                    builtIn = 1;
                }
            }

            /* any other key: a mod folder's name */
            if (!builtIn && yes(value) && (s->folderModCount < MAX_FOLDER_MODS) && (strlen(key) < FOLDER_MOD_NAME))
            {
                snprintf(s->folderMods[s->folderModCount++], FOLDER_MOD_NAME, "%s", key);
            }

            continue;
        }

        if (_stricmp(section, "Keys") == 0)
        {
            for (i = 0; i < MAP_ACTIONS; i++)
            {
                if (_stricmp(key, map_names[i]) != 0) continue;
                snprintf(layout->mapKeys[i], sizeof(layout->mapKeys[i]), "%s", value);
                /* Migrate the original shared toggle unless Modern has its own binding. */
                if (i == MAP_TOGGLE)
                {
                    if (layout == &s->layouts[CONTROLS_MODERN]) modernToggle = 1;
                    else if (!modernToggle) strcpy(s->layouts[CONTROLS_MODERN].mapKeys[i], layout->mapKeys[i]);
                }
            }
            for (i = 0; i < BIND_COUNT; i++)
            {
                if (_stricmp(key, port_bind_names[i]) == 0)
                {
                    snprintf(layout->keys[i], sizeof(layout->keys[i]), "%s", value);
                }
            }

            continue;
        }

        if (_stricmp(key, "Language") == 0)             s->language = language_named(value, LANGUAGE_AUTO);
        else if (_stricmp(key, "Voices") == 0)          s->voices = language_named(value, LANGUAGE_ENGLISH);
        else if (_stricmp(key, "Display") == 0)
        {
            for (i = 0; i < 3; i++)
            {
                if (_stricmp(value, display_names[i]) == 0)
                {
                    s->display = i;
                }
            }
        }
        else if (_stricmp(key, "Resolution") == 0)
        {
            int w;
            int h;
            int r = 0;

            /* "1920x1080", or with the fullscreen refresh rate "1920x1080@75" */
            if ((sscanf(value, "%dx%d@%d", &w, &h, &r) >= 2) && (w >= 320) && (h >= 240) && (w <= 7680) && (h <= 4320))
            {
                s->width = w;
                s->height = h;
                s->refresh = ((r > 0) && (r <= 1000)) ? r : 0;
            }
        }
        else if (_stricmp(key, "Scaling") == 0)         s->scaleLinear = _stricmp(value, "Nearest") != 0;
        else if (_stricmp(key, "Renderer") == 0)        s->renderer = (_stricmp(value, "Software") == 0) ? RENDERER_SOFTWARE :
                (_stricmp(value, "Direct3D11") == 0) ? RENDERER_DIRECT3D : RENDERER_OPENGL;
        else if (_stricmp(key, "VSync") == 0)           s->vsync = yes(value);
        else if (_stricmp(key, "Minimap") == 0)         s->minimap = yes(value);
        else if (_stricmp(key, "MinimapCollectibles") == 0) s->minimapCollectibles = yes(value);
        else if (_stricmp(key, "Pillarboxing") == 0)    s->pillarbox = yes(value);
        else if (_stricmp(key, "DisableLetterboxing") == 0) s->noLetterbox = yes(value);
        else if (_stricmp(key, "FireReaverLight") == 0) s->fireReaverLight = yes(value);
        else if (_stricmp(key, "NoPuzzleRespawn") == 0) s->noPuzzleRespawn = yes(value);
        else if (_stricmp(key, "UnderworldChargers") == 0) s->underChargers = yes(value);
        else if (_stricmp(key, "ForgivingAbbeyJumps") == 0) s->abbeyJumps = yes(value);
        else if (_stricmp(key, "QuickMusic") == 0)      s->quickMusic = yes(value);
        else if (_stricmp(key, "DayNightCycle") == 0)   s->dayNight = yes(value);
        else if (_stricmp(key, "UncutDayNightCycle") == 0) s->uncutDayNight = yes(value);
        else if (_stricmp(key, "Subtitles") == 0)       s->subtitles = yes(value);
        else if (_stricmp(key, "Hints") == 0)           s->hints = yes(value);
        else if (_stricmp(key, "FocusGameWindow") == 0) s->focusWindow = yes(value);
        else if (_stricmp(key, "Filtering") == 0)       s->filtering = _stricmp(value, "Off") != 0;
        else if (_stricmp(key, "PGXP") == 0)            s->pgxp = yes(value);
        else if (_stricmp(key, "Antialiasing") == 0)    s->antialiasing = atoi(value);
        else if (_stricmp(key, "Area") == 0)            snprintf(s->area, sizeof(s->area), "%s", value);
        else if (_stricmp(key, "EarlierAreas") == 0)    snprintf(s->earlierAreas, sizeof(s->earlierAreas), "%s", value);
        else if (_stricmp(key, "SkipIntros") == 0)
        {
            s->skipIntros = (_stricmp(value, "Menu") == 0) ? SKIP_TO_MENU : ((_stricmp(value, "Game") == 0) ? SKIP_TO_GAME : SKIP_NONE);
        }
        else if (_stricmp(key, "GameVersion") == 0)
        {
            s->gameVersion = (_stricmp(value, "July14") == 0) ? GAME_JULY14 : GAME_RETAIL;
        }
        else if (_stricmp(key, "Dithering") == 0)       s->dithering = yes(value);
        else if (_stricmp(key, "PreloadChunks") == 0)   s->preloadChunks = yes(value);
        else if (_stricmp(key, "DebugMenu") == 0)       s->debugMenu = yes(value);
        else if (_stricmp(key, "Logging") == 0)         s->logging = yes(value);
        else if (_stricmp(key, "FPSLimit") == 0)        s->fpsLimit = atoi(value);
        else if (_stricmp(key, "DiscordPresence") == 0) s->discordPresence = yes(value);
        else if (_stricmp(key, "Nightly") == 0)         s->nightly = yes(value);
        else if (_stricmp(key, "CheckForUpdates") == 0) s->checkUpdates = yes(value);
        else if (_stricmp(key, "SkippedUpdate") == 0)   snprintf(s->skippedUpdate, sizeof(s->skippedUpdate), "%s", value);
        else if (_stricmp(key, "Achievements") == 0)    s->achievements = yes(value);
        else if (_stricmp(key, "RAUser") == 0)          snprintf(s->raUser, sizeof(s->raUser), "%s", value);
        else if (_stricmp(key, "RAToken") == 0)         snprintf(s->raToken, sizeof(s->raToken), "%s", value);
        else if (_stricmp(key, "DreamcastModels") == 0) s->dcModels = yes(value);
        else if (_stricmp(key, "SR2Intro") == 0)        s->sr2Intro = yes(value);
        else if (_stricmp(key, "GameMovies") == 0)
        {
            s->gameMovies = (_stricmp(value, "DC") == 0) ? MOVIES_DC : ((_stricmp(value, "PC") == 0) ? MOVIES_PC : MOVIES_PSX);
        }
        /* before Game Movies: Use PC Movies, Yes or No */
        else if (_stricmp(key, "PCMovies") == 0)        s->gameMovies = yes(value) ? MOVIES_PC : MOVIES_PSX;
        else if (_stricmp(key, "ModernControls") == 0)  s->controls = yes(value) ? CONTROLS_MODERN : CONTROLS_CLASSIC;
        else if (_stricmp(key, "CameraSensitivity") == 0) s->cameraSensitivity = atoi(value);
        else if (_stricmp(key, "InvertCameraX") == 0)   s->invertCameraX = yes(value);
        else if (_stricmp(key, "ButtonIcons") == 0)
        {
            for (i = 0; i < ICONS_COUNT; i++)
            {
                if (_stricmp(value, port_icon_names[i]) == 0)
                {
                    s->buttonIcons = i;
                }
            }
        }
        else if (_stricmp(key, "Parameters") == 0)      snprintf(s->parameters, sizeof(s->parameters), "%s", value);
    }

    fclose(f);

    if ((s->antialiasing != 0) && (s->antialiasing != 2) && (s->antialiasing != 4) && (s->antialiasing != 8))
    {
        s->antialiasing = 0;
    }

    if (s->fpsLimit < 0)
    {
        s->fpsLimit = 30;
    }

    if ((s->cameraSensitivity < 1) || (s->cameraSensitivity > CAMERA_SENSITIVITY_MAX))
    {
        s->cameraSensitivity = 5;
    }

    return 1;
}

static void save_names(FILE *f, const char names[BIND_COUNT][24])
{
    int i;

    for (i = 0; i < BIND_COUNT; i++)
    {
        fprintf(f, "%s=%s\n", port_bind_names[i], names[i]);
    }
}

int port_settings_save(const PortSettings *s, const char *path)
{
    static const char *const skip_names[] = { "None", "Menu", "Game" };
    FILE *f = fopen(path, "w");
    int i;

    if (f == NULL)
    {
        return 0;
    }

    fprintf(f, "; Rewraithed settings, written by the launcher\n\n");

    fprintf(f, "[Display]\n");
    fprintf(f, "Display=%s\n", display_names[s->display]);
    if (s->refresh > 0)
    {
        fprintf(f, "Resolution=%dx%d@%d\n", s->width, s->height, s->refresh);
    }
    else
    {
        fprintf(f, "Resolution=%dx%d\n", s->width, s->height);
    }
    fprintf(f, "Scaling=%s\n", s->scaleLinear ? "Bilinear" : "Nearest");
    fprintf(f, "Renderer=%s\n", (s->renderer == RENDERER_SOFTWARE) ? "Software" :
        (s->renderer == RENDERER_DIRECT3D) ? "Direct3D11" : "OpenGL");
    fprintf(f, "VSync=%s\n", s->vsync ? "Yes" : "No");
    fprintf(f, "Minimap=%s\n", s->minimap ? "Yes" : "No");
    fprintf(f, "MinimapCollectibles=%s\n", s->minimapCollectibles ? "Yes" : "No");
    fprintf(f, "Pillarboxing=%s\n", s->pillarbox ? "Yes" : "No");
    fprintf(f, "DisableLetterboxing=%s\n", s->noLetterbox ? "Yes" : "No");
    fprintf(f, "UnderworldChargers=%s\n", s->underChargers ? "Yes" : "No");
    fprintf(f, "ForgivingAbbeyJumps=%s\n", s->abbeyJumps ? "Yes" : "No");
    fprintf(f, "QuickMusic=%s\n", s->quickMusic ? "Yes" : "No");
    fprintf(f, "DayNightCycle=%s\n", s->dayNight ? "Yes" : "No");
    fprintf(f, "UncutDayNightCycle=%s\n", s->uncutDayNight ? "Yes" : "No");
    fprintf(f, "Subtitles=%s\n", s->subtitles ? "Yes" : "No");
    fprintf(f, "Hints=%s\n", s->hints ? "Yes" : "No");
    fprintf(f, "Language=%s\n", (s->language < 0) ? "Auto" : port_language_names[s->language]);
    fprintf(f, "Voices=%s\n", port_language_names[s->voices]);
    fprintf(f, "FocusGameWindow=%s\n", s->focusWindow ? "Yes" : "No");
    fprintf(f, "FireReaverLight=%s\n", s->fireReaverLight ? "Yes" : "No");
    fprintf(f, "NoPuzzleRespawn=%s\n", s->noPuzzleRespawn ? "Yes" : "No");
    fprintf(f, "Filtering=%s\n", s->filtering ? "Bilinear" : "Off");
    fprintf(f, "PGXP=%s\n", s->pgxp ? "Yes" : "No");
    fprintf(f, "Antialiasing=%d\n", s->antialiasing);

    fprintf(f, "\n[Game]\n");
    fprintf(f, "Area=%s\n", s->area);
    fprintf(f, "EarlierAreas=%s\n", s->earlierAreas);
    fprintf(f, "GameVersion=%s\n", (s->gameVersion == GAME_RETAIL) ? "Retail" : "July14");
    fprintf(f, "SkipIntros=%s\n", skip_names[s->skipIntros]);
    fprintf(f, "Dithering=%s\n", s->dithering ? "On" : "Off");
    fprintf(f, "PreloadChunks=%s\n", s->preloadChunks ? "Yes" : "No");
    fprintf(f, "DebugMenu=%s\n", s->debugMenu ? "Yes" : "No");
    fprintf(f, "Logging=%s\n", s->logging ? "Yes" : "No");
    fprintf(f, "FPSLimit=%d\n", s->fpsLimit);
    fprintf(f, "DiscordPresence=%s\n", s->discordPresence ? "Yes" : "No");
    if (s->nightly >= 0)
    {
        fprintf(f, "Nightly=%s\n", s->nightly ? "Yes" : "No");
    }
    fprintf(f, "CheckForUpdates=%s\n", s->checkUpdates ? "Yes" : "No");
    fprintf(f, "SkippedUpdate=%s\n", s->skippedUpdate);
    fprintf(f, "Achievements=%s\n", s->achievements ? "Yes" : "No");
    fprintf(f, "RAUser=%s\n", s->raUser);
    fprintf(f, "RAToken=%s\n", s->raToken);
    fprintf(f, "DreamcastModels=%s\n", s->dcModels ? "Yes" : "No");
    fprintf(f, "SR2Intro=%s\n", s->sr2Intro ? "Yes" : "No");
    fprintf(f, "GameMovies=%s\n", (s->gameMovies == MOVIES_DC) ? "DC" : ((s->gameMovies == MOVIES_PC) ? "PC" : "PSX"));
    fprintf(f, "Parameters=%s\n", s->parameters);

    fprintf(f, "\n[Folders]\n");

    for (i = 0; i < FOLDER_COUNT; i++)
    {
        if (s->folders[i][0] != '\0')
        {
            fprintf(f, "%s=%s\n", game_folder_keys[i], s->folders[i]);
        }
    }

    fprintf(f, "\n[Mods]\n");

    for (i = 0; i < MOD_COUNT; i++)
    {
        fprintf(f, "%s=%s\n", port_mods[i].key, s->mods[i] ? "Yes" : "No");
    }

    for (i = 0; i < s->folderModCount; i++)
    {
        fprintf(f, "%s=Yes\n", s->folderMods[i]);
    }

    fprintf(f, "\n[Controls]\n");
    fprintf(f, "ModernControls=%s\n", (s->controls == CONTROLS_MODERN) ? "Yes" : "No");
    fprintf(f, "CameraSensitivity=%d\n", s->cameraSensitivity);
    fprintf(f, "InvertCameraX=%s\n", s->invertCameraX ? "Yes" : "No");
    fprintf(f, "ButtonIcons=%s\n", port_icon_names[s->buttonIcons]);

    for (i = 0; i < CONTROLS_COUNT; i++)
    {
        const ControlLayout *layout = &s->layouts[i];
        int j;

        fprintf(f, "\n[%sKeys]\n", layout_prefixes[i]);
        for (j = 0; j < MAP_ACTIONS; j++)
            fprintf(f, "%s=%s\n", map_names[j], layout->mapKeys[j]);
        save_names(f, layout->keys);

        fprintf(f, "\n[%sAlternate Keys]\n", layout_prefixes[i]);
        save_names(f, layout->keys2);

        fprintf(f, "\n[%sMouse]\n", layout_prefixes[i]);

        for (j = 0; j < MOUSE_COUNT; j++)
        {
            fprintf(f, "%s=%s\n", port_mouse_action_names[j], port_mouse_button_names[layout->mouse[j]]);
        }

        /* InvertAim and Enabled are for both layouts. */
        if (i == CONTROLS_CLASSIC)
        {
            fprintf(f, "InvertAim=%s\n", s->invertAim ? "Yes" : "No");
        }

        fprintf(f, "\n[%sJoystick]\n", layout_prefixes[i]);

        if (i == CONTROLS_CLASSIC)
        {
            fprintf(f, "Enabled=%s\n", s->joystick ? "Yes" : "No");
        }

        save_names(f, layout->joy);
    }

    fclose(f);

    return 1;
}
