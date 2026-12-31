/* The game's own options in the options menu (port/src/game_options.c). */
#ifndef REWRAITHED_GAME_OPTIONS_H
#define REWRAITHED_GAME_OPTIONS_H

/* Changes one setting, which is an int of port_settings, and saves it. */
void port_option_set(int *setting, int value);

int port_game_menu(void *gt, int index);

#endif
