/* The pages "sound" and "game" of the options menu (port/src/game_options.c). */
#ifndef REWRAITHED_GAME_OPTIONS_H
#define REWRAITHED_GAME_OPTIONS_H

#include "Game/MENU/MENU.h"

/* Changes one setting, which is an int of port_settings, and saves it. */
void port_option_set(int *setting, int value);

/* left, right or the button that selects */
int port_option_is_change(menu_ctrl_t ctrl);

int port_sound_menu(void *gt, int index);
int port_game_menu(void *gt, int index);

#endif
