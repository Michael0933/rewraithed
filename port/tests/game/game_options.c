/*
 * The page "game" of the options menu (game_options.c), in the game's own menu, and the
 * settings file that it changes.
 */
#include "common.h"
#include "Game/GAMEPAD.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUDEFS.h"
#include "../common/check.h"

#include "game_options.h"
#include "settings.h"

#define PAUSE   6       /* gameMode */

#include <string.h>
#include <unistd.h>

GameTracker gameTrackerX;
PortSettings port_settings;

static menu_t menu;
static int uncut, updates, shown, noon;     /* the calls for the light, the cycle at the last one, and the calls for the clock */
static char ini[] = "/tmp/game_options.XXXXXX";
static const char *path = ini;

const char *port_ini_path(void) { return path; }
int *port_daylight_option(void) { return uncut ? &port_settings.uncutDayNight : &port_settings.dayNight; }
void port_daylight_update(void) { updates++, shown = *port_daylight_option(); }
char *localstr_get(localstr_t id) { return (id == LOCALSTR_done) ? "done" : "."; }
void port_daylight_restore(void) { noon++; }
int port_subtitles_found(void) { return 1; }
void MENUFACE_ChangeStateRandomly(int index) { (void)index; }
int GAMEPAD_ControllerIsDualShock(void) { return 0; }
void GAMEPAD_DisplayControllerStatus(int msgY) { (void)msgY; }

static menu_item_t *line(const char *text)
{
    int i;

    menu_build(&menu);

    for (i = 0; i < menu.nitems; i++)
    {
        if (strcmp(menu.items[i].text, text) == 0)
        {
            return &menu.items[i];
        }
    }

    return NULL;
}

static int press(const char *text, menu_ctrl_t ctrl)
{
    menu_item_t *item = line(text);

    CHECK(item != NULL);
    return item->fn(&gameTrackerX, item->parameter, ctrl);
}

/* The launcher changed the file while the game ran. Its other settings stay, also the other game's cycle. */
static void test_switch(int withUncut)
{
    static const menu_ctrl_t controls[] = { menu_ctrl_left, menu_ctrl_right, menu_ctrl_engage };
    static PortSettings file, before;
    int *cycle, *other, i;

    uncut = withUncut;
    port_settings_defaults(&port_settings);
    port_settings_defaults(&file);
    CHECK(!file.dayNight && file.uncutDayNight);
    cycle = port_daylight_option();
    other = uncut ? &port_settings.dayNight : &port_settings.uncutDayNight;
    file.vsync = 0;
    file.controls = CONTROLS_CLASSIC;
    *(uncut ? &file.dayNight : &file.uncutDayNight) ^= 1;
    CHECK(port_settings_save(&file, ini));
    updates = 0;

    for (i = 0; i < COUNT(controls); i++)
    {
        int was = *cycle;
        int others = *other;

        CHECK(line(was ? "day/night cycle: on" : "day/night cycle: off") != NULL);
        port_settings_defaults(&before);
        CHECK(port_settings_load(&before, ini));
        CHECK(press(was ? "day/night cycle: on" : "day/night cycle: off", controls[i]) == 1);
        CHECK((*cycle == !was) && (*other == others) && port_settings.vsync);
        CHECK((updates == i + 1) && (shown == !was));
        CHECK(line(was ? "day/night cycle: off" : "day/night cycle: on") != NULL);

        port_settings_defaults(&file);
        CHECK(port_settings_load(&file, ini));
        *(uncut ? &before.uncutDayNight : &before.dayNight) = !was;
        CHECK(memcmp(&file, &before, sizeof(file)) == 0);
    }

    CHECK((press(*cycle ? "day/night cycle: on" : "day/night cycle: off", menu_ctrl_up) == 0) && (updates == i));
}

int main(void)
{
    int f = mkstemp(ini);

    scenario = "the page in the options";
    gameTrackerX.gameMode = PAUSE;
    CHECK(f >= 0);
    close(f);
    menu = (menu_t){ .opaque = &gameTrackerX, .nmenus = 1 };
    gameTrackerX.menu = &menu;
    menu_push(&menu, options_menu);
    CHECK(press("game", menu_ctrl_engage) != 0);
    CHECK((menu.nmenus == 3) && (line("game")->fn == NULL));

    scenario = "the game without -uncut";
    test_switch(0);
    scenario = "with -uncut";
    test_switch(1);

    scenario = "a file that cannot be written: the choice counts for this game";
    path = "/no such folder/rewraithed.ini";
    uncut = 0;
    port_settings_defaults(&port_settings);
    CHECK(press("day/night cycle: off", menu_ctrl_engage) == 1);
    CHECK(port_settings.dayNight && shown);

    scenario = "the main menu: no room to change, and a new game starts at noon";
    CHECK(noon == 0);
    updates = 0;
    gameTrackerX.gameMode = 0;
    press("day/night cycle: on", menu_ctrl_engage);
    CHECK((noon == 1) && (updates == 0));

    scenario = "back to the options";
    press("done", menu_ctrl_engage);
    CHECK((menu.nmenus == 2) && (line("controls") != NULL));

    unlink(ini);
    puts("PASS game_options " VARIANT);

    return 0;
}
