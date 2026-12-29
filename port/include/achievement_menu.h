#ifndef PORT_ACHIEVEMENT_MENU_H
#define PORT_ACHIEVEMENT_MENU_H

/* The list of the port's achievements in the pause and main menus (port/src/achievement_menu.c) */

/* the entry's text, in the language of the disc, and its menu (a menu_fn_t) */
char *port_achievement_menu_name(void);
int port_achievement_menu(void *gt, int index);

/* before each frame is drawn (cutscene_hooks.c) */
void port_achievement_menu_before_draw(void);

/* 1 while the pause menu shows the list. HUD_Draw (GLYPH.c) asks the first one, and the paused
 * picture with the health (GAMELOOP.c) asks the second one. */
int port_achievement_menu_hides_hud(void);
int port_achievement_menu_no_health(void);

#endif
