/* The icons of the buttons in the game's hints (port/src/button_icons.c, port/src/button_art.c). */
#ifndef REWRAITHED_BUTTON_ICONS_H
#define REWRAITHED_BUTTON_ICONS_H

#include "settings.h"

/* What the player presses. device: ICONS_* (settings.h). code: a scancode of SDL with
 * ICONS_KEYBOARD, otherwise PsyCross's code of a pad's button. Or one of these: */
enum
{
    CODE_MOUSE = 0x1000,        /* + MOUSE_LEFT and so on. ICONS_KEYBOARD */
    CODE_TURN = 0x2000          /* what turns the camera of the Modern controls: the mouse, the right stick */
};

typedef struct
{
    int device;
    int code;
} Button;

enum { PICTURE_WIDTH = 36, PICTURE_HEIGHT = 12, DOT_NONE = 15 };

typedef struct
{
    int width;
    int height;
    unsigned char dots[PICTURE_HEIGHT][PICTURE_WIDTH];  /* colours of the font's palette */
} ButtonPicture;

/* button_art.c. It does not have what the disc has: the arrows and most of a PlayStation pad */
void port_button_draw(ButtonPicture *picture, Button button);

/* button_icons.c, for FONT.c and EVENT.c (fixups), and skip_prompt.c */
void port_button_font(void);
unsigned short port_button_clut(long place);
const char *port_button_text(const char *text);
int port_button_is_round(int bind);     /* BIND_*. Keys, the shoulder buttons and the sticks are not */

/* pc_main.c: what PsyCross reads for each button of the PlayStation's pad (BIND_*). 0 and -1: nothing */
extern int port_bound_keys[BIND_COUNT];
extern int port_bound_pads[BIND_COUNT];

#endif
