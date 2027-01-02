/*
 * The pages "sound" and "game" of the options menu, and how a page of that menu saves a choice.
 *
 *  - port_sound_menu is the page of the game's own three volumes, which are part of the
 *    save, not of the settings file. It also changes the language of the voices (voices.c).
 *  - port_game_menu turns the day and night cycle (daylight.c), the subtitles
 *    (subtitles.c) and the port's own hints (hints.c) on and off, and changes the
 *    language (language.c).
 *  - options_menu opens the two pages (fixups).
 *  - port_option_set and port_option_is_change are also for the page of the controls (modern_controls.c).
 */
#include "common.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUFACE.h"

#include "daylight.h"
#include "game_options.h"
#include "language.h"
#include "modern_controls.h"
#include "settings.h"
#include "subtitles.h"
#include "voices.h"

#include <stddef.h>
#include <stdio.h>

#define PAUSE   6       /* gameMode */

/* MENUDEFS.c */
int do_pop_menu(void *gt, long param, menu_ctrl_t ctrl);
void sound_item(void *gt, char *text, sfx_t sfx);

/* Only this setting of the file changes, because the launcher can change the others
 * while the game runs. */
void port_option_set(int *setting, int value)
{
    static PortSettings file;
    ptrdiff_t place = setting - (int *)&port_settings;

    *setting = value;

    port_settings_defaults(&file);
    port_settings_load(&file, port_ini_path());
    ((int *)&file)[place] = value;

    if (!port_settings_save(&file, port_ini_path()))
    {
        printf("[rewraithed] the option is not saved: cannot write %s\n", port_ini_path());
    }
}

int port_option_is_change(menu_ctrl_t ctrl)
{
    return (ctrl == menu_ctrl_left) || (ctrl == menu_ctrl_right) || (ctrl == menu_ctrl_engage);
}

static int do_day_night(void *gt, long param, menu_ctrl_t ctrl)
{
    int *cycle = port_daylight_option();

    (void)param;

    if (!port_option_is_change(ctrl))
    {
        return 0;
    }

    port_option_set(cycle, !*cycle);

    if (((GameTracker *)gt)->gameMode == PAUSE)
    {
        port_daylight_update();     /* the pause does not call it */
    }
    else
    {
        port_daylight_restore();    /* the main menu cleared the save before: a new game starts at noon */
    }

    return 1;
}

static int do_subtitles(void *gt, long param, menu_ctrl_t ctrl)
{
    (void)gt;
    (void)param;

    if (!port_option_is_change(ctrl))
    {
        return 0;
    }

    port_option_set(&port_settings.subtitles, !port_settings.subtitles);
    port_subtitles_start();

    return 1;
}

static int do_hints(void *gt, long param, menu_ctrl_t ctrl)
{
    (void)gt;
    (void)param;

    if (!port_option_is_change(ctrl))
    {
        return 0;
    }

    port_option_set(&port_settings.hints, !port_settings.hints);

    return 1;
}

/* the next language with files, in the direction of the button */
static int next_language(int language, int (*use)(int language), menu_ctrl_t ctrl)
{
    do
    {
        language = (language + ((ctrl == menu_ctrl_left) ? LANGUAGE_COUNT - 1 : 1)) % LANGUAGE_COUNT;
    }
    while (!use(language));     /* English always works */

    return language;
}

static int do_language(void *gt, long param, menu_ctrl_t ctrl)
{
    (void)gt;
    (void)param;

    if (!port_option_is_change(ctrl))
    {
        return 0;
    }

    port_option_set(&port_settings.language, next_language(port_language(), port_language_use, ctrl));
    port_subtitles_start();

    return 1;
}

static int do_voices(void *gt, long param, menu_ctrl_t ctrl)
{
    (void)gt;
    (void)param;

    if (!port_option_is_change(ctrl))
    {
        return 0;
    }

    port_option_set(&port_settings.voices, next_language(port_voices(), port_voices_use, ctrl));

    return 1;
}

int port_sound_menu(void *gt, int index)
{
    menu_t *menu = ((GameTracker *)gt)->menu;
    int voices = port_voices_found();

    MENUFACE_ChangeStateRandomly(index);

    menu_item_flags(menu, NULL, 0, 4, port_text(TEXT_SOUND));
    sound_item(gt, localstr_get(LOCALSTR_sound), sfx_sound);
    sound_item(gt, localstr_get(LOCALSTR_music), sfx_music);
    sound_item(gt, localstr_get(LOCALSTR_voice), sfx_voice);
    menu_item(menu, voices ? do_voices : NULL, 0, "%s: %s", port_text(TEXT_VOICES), voices ? port_language_name(port_voices()) : port_text(TEXT_NO_FILES));
    menu_item(menu, do_pop_menu, 0, localstr_get(LOCALSTR_done));

    return (index < 0) ? 1 : index;
}

int port_game_menu(void *gt, int index)
{
    enum { CYCLE = 1, LANGUAGE, SUBTITLES, HINTS };

    menu_t *menu = ((GameTracker *)gt)->menu;
    int languages = port_language_found(), files = port_subtitles_found();
    char *on = port_text(TEXT_ON), *off = port_text(TEXT_OFF), *none = port_text(TEXT_NO_FILES);

    MENUFACE_ChangeStateRandomly(index);

    menu_item_flags(menu, NULL, 0, 4, port_text(TEXT_GAME));
    menu_item(menu, do_day_night, 0, "%s: %s", port_text(TEXT_DAY_NIGHT), *port_daylight_option() ? on : off);
    menu_item(menu, languages ? do_language : NULL, 0, "%s: %s", port_text(TEXT_LANGUAGE), languages ? port_language_name(port_language()) : none);
    menu_item(menu, files ? do_subtitles : NULL, 0, "%s: %s", port_text(TEXT_SUBTITLES), !files ? none : port_settings.subtitles ? on : off);
    menu_item(menu, do_hints, 0, "%s: %s", port_text(TEXT_HINTS), port_settings.hints ? on : off);
    menu_item(menu, do_pop_menu, 0, localstr_get(LOCALSTR_done));

    if (index < 0)
    {
        return CYCLE;
    }

    /* The cursor goes past a row that does nothing. It can be there when the copy fails. */
    return ((index == SUBTITLES) && !files) ? HINTS : index;
}
