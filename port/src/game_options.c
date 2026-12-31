/*
 * The page "game" of the options menu, and how a page of that menu saves a choice.
 *
 *  - port_game_menu is the page. It turns the day and night cycle (daylight.c) on
 *    and off. Called from options_menu (fixup).
 *  - port_option_set is also for the page of the controls (modern_controls.c).
 */
#include "common.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUFACE.h"

#include "daylight.h"
#include "game_options.h"
#include "modern_controls.h"
#include "settings.h"

#include <stddef.h>
#include <stdio.h>

#define PAUSE   6       /* gameMode */

int do_pop_menu(void *gt, long param, menu_ctrl_t ctrl);    /* MENUDEFS.c */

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

static int do_day_night(void *gt, long param, menu_ctrl_t ctrl)
{
    int *cycle = port_daylight_option();

    (void)param;

    if ((ctrl != menu_ctrl_left) && (ctrl != menu_ctrl_right) && (ctrl != menu_ctrl_engage))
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

int port_game_menu(void *gt, int index)
{
    menu_t *menu = ((GameTracker *)gt)->menu;

    MENUFACE_ChangeStateRandomly(index);

    menu_item_flags(menu, NULL, 0, 4, "game");
    menu_item(menu, do_day_night, 0, "day/night cycle: %s", *port_daylight_option() ? "on" : "off");
    menu_item(menu, do_pop_menu, 0, "done");

    return (index < 0) ? 1 : index;
}
