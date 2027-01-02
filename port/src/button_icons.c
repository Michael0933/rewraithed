/*
 * The hints of the game show the buttons that the player must press. They are those of the
 * pad or the keyboard that the player used last, with the player's own bindings.
 *
 * In the game's texts, 14 letters of the font are the buttons of a PlayStation pad (FONT.c).
 * For each hint, this file puts the pictures that it needs in their place in the font's
 * picture, and writes the hint with them. The bindings are those that PsyCross reads.
 *
 *  - port_button_text gives the hint. Called from EVENT_ProcessHints (fixup) and skip_prompt.c.
 *    Only one of them can be on the screen, because each call changes the pictures.
 *  - port_button_font keeps the disc's pictures. Called from FONT_MakeSpecialFogClut
 *    (fixup), because the game loads the font again after a movie.
 *  - port_button_clut gives the palette. Called from drawChar2DPoly (fixup).
 */
#include <SDL.h>

#include "common.h"
#include "Game/FONT.h"

#include "PsyX/PsyX_public.h"
#include "button_icons.h"
#include "settings.h"

#include <stdlib.h>
#include <string.h>

/* FONT.c */
extern FontPos fontPos[];

/* port/psycross/psyx_port.cpp */
extern int g_port_mouse[MOUSE_COUNT];
extern int g_port_pad_type;

#define L2          '\x12'
#define R2          '\x14'
#define SELECT_WORDS "select button"        /* the only button that the texts name. True on a PlayStation pad */

enum
{
    FIRST_PLACE = 0x3A,     /* of the 14 in fontPos */
    SHEET_WIDTH = 16,       /* of the font's picture, in units of 4 dots */
    PALETTE_ROW = 126,      /* the disc's */
    OWN_PALETTE_ROW = 124,
    FIRST_ROW = 76,         /* the rows that change */
    ROWS = 126 - FIRST_ROW,
    YELLOW = 0x2AD9         /* no picture of a button uses colour 0 */
};

/* the 14 letters in the order of fontPos, their buttons, and the button of a pad that has the same picture */
static const struct { char letter; unsigned char bind; int code; } buttons[] =
{
    { '[', BIND_SQUARE, SDL_CONTROLLER_BUTTON_X }, { ']', BIND_TRIANGLE, SDL_CONTROLLER_BUTTON_Y },
    { '{', BIND_CIRCLE, SDL_CONTROLLER_BUTTON_B }, { '}', BIND_CROSS, SDL_CONTROLLER_BUTTON_A },
    { '^', BIND_UP, SDL_CONTROLLER_BUTTON_DPAD_UP }, { '|', BIND_DOWN, SDL_CONTROLLER_BUTTON_DPAD_DOWN },
    { '>', BIND_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT }, { '<', BIND_LEFT, SDL_CONTROLLER_BUTTON_DPAD_LEFT },
    { '\x11', BIND_L1, SDL_CONTROLLER_BUTTON_LEFTSHOULDER }, { L2, BIND_L2, SDL_CONTROLLER_AXIS_TRIGGERLEFT | CONTROLLER_MAP_FLAG_AXIS },
    { '\x13', BIND_R1, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER }, { R2, BIND_R2, SDL_CONTROLLER_AXIS_TRIGGERRIGHT | CONTROLLER_MAP_FLAG_AXIS },
    { '\x15', BIND_START, SDL_CONTROLLER_BUTTON_START }, { '\x16', BIND_SELECT, SDL_CONTROLLER_BUTTON_BACK }
};

enum { LETTER_COUNT = sizeof(buttons) / sizeof(buttons[0]) };

/* parts of the font's picture that only the 14 pictures use, or nothing */
static const struct { unsigned char x, y, width; } shelves[] = { { 0, 76, 64 }, { 0, 88, 64 }, { 8, 111, 56 } };

enum { SHELF_COUNT = sizeof(shelves) / sizeof(shelves[0]) };

static unsigned short disc_sheet[PALETTE_ROW + 1][SHEET_WIDTH];
static FontPos disc_places[LETTER_COUNT];

/* the pictures in the font now */
static Button shown[LETTER_COUNT];
static int shown_count;

void port_button_font(void)
{
    RECT sheet = { fontTracker.font_vramX, fontTracker.font_vramY, SHEET_WIDTH, PALETTE_ROW + 1 };

    if (disc_places[0].w == 0)
    {
        memcpy(disc_places, &fontPos[FIRST_PLACE], sizeof(disc_places));
    }

    StoreImage(&sheet, (u_long *)disc_sheet);
    shown_count = 0;
}

unsigned short port_button_clut(long place)
{
    if ((shown_count != 0) && (place >= FIRST_PLACE) && (place < FIRST_PLACE + LETTER_COUNT))
    {
        return getClut(fontTracker.font_vramX, fontTracker.font_vramY + OWN_PALETTE_ROW);
    }

    return fontTracker.font_clut;
}

/* --- the pictures ----------------------------------------------------------- */

/* the disc's picture of a PlayStation pad's button. A negative size is a mirrored one */
static void disc_picture(ButtonPicture *p, int letter)
{
    const FontPos *place = &disc_places[letter];
    int w = (signed char)place->w, h = (signed char)place->h;
    int x, y;

    p->width = abs(w);
    p->height = abs(h);

    for (y = 0; y < p->height; y++)
    {
        for (x = 0; x < p->width; x++)
        {
            int u = place->x + ((w < 0) ? p->width - 1 - x : x);
            int v = place->y + ((h < 0) ? p->height - 1 - y : y);

            p->dots[y][x] = (disc_sheet[v][u / 4] >> (u % 4 * 4)) & 15;
        }
    }
}

/* the disc's picture for a button of a pad, or -1 */
static int disc_letter(Button button)
{
    int i = (button.device == ICONS_KEYBOARD) ? -1 : LETTER_COUNT - 1;

    while ((i >= 0) && ((buttons[i].code != button.code) || ((button.device != ICONS_PLAYSTATION) && (buttons[i].bind > BIND_RIGHT))))
    {
        i--;
    }

    return i;
}

static void set_dot(unsigned short sheet[][SHEET_WIDTH], int x, int y, int colour)
{
    unsigned short *four = &sheet[y - FIRST_ROW][x / 4];
    int shift = x % 4 * 4;

    *four = (*four & ~(15 << shift)) | (colour << shift);
}

/* Puts the pictures into the font. One hint has 5 at most, and 5 of the widest have room. */
static void show(const Button *wanted, int count)
{
    static unsigned short sheet[ROWS][SHEET_WIDTH];
    RECT rows = { fontTracker.font_vramX, fontTracker.font_vramY + FIRST_ROW, SHEET_WIDTH, ROWS };
    int shelf = 0, used = 0, i, x, y;

    if ((count == shown_count) && (memcmp(wanted, shown, count * sizeof(*wanted)) == 0))
    {
        return;
    }

    memcpy(sheet, disc_sheet[FIRST_ROW], sizeof(sheet));
    memcpy(sheet[OWN_PALETTE_ROW - FIRST_ROW], disc_sheet[PALETTE_ROW], sizeof(sheet[0]));
    sheet[OWN_PALETTE_ROW - FIRST_ROW][0] = YELLOW;

    for (i = 0; i < SHELF_COUNT; i++)
    {
        for (y = 0; y < PICTURE_HEIGHT; y++)
        {
            for (x = 0; x < shelves[i].width; x++)
            {
                set_dot(sheet, shelves[i].x + x, shelves[i].y + y, DOT_NONE);
            }
        }
    }

    for (i = 0; i < count; i++)
    {
        FontPos *place = &fontPos[FIRST_PLACE + i];
        int letter = disc_letter(wanted[i]);
        ButtonPicture picture;

        if (letter >= 0)
        {
            disc_picture(&picture, letter);
        }
        else
        {
            port_button_draw(&picture, wanted[i]);
        }

        if ((shelf < SHELF_COUNT) && (used + picture.width > shelves[shelf].width))
        {
            shelf++;
            used = 0;
        }

        if (shelf == SHELF_COUNT)
        {
            place->w = place->h = 0;
            continue;
        }

        place->x = shelves[shelf].x + used;
        place->y = shelves[shelf].y;
        place->w = picture.width;
        place->h = picture.height;
        used += picture.width + 1;

        for (y = 0; y < picture.height; y++)
        {
            for (x = 0; x < picture.width; x++)
            {
                set_dot(sheet, place->x + x, place->y + y, picture.dots[y][x]);
            }
        }
    }

    LoadImage(&rows, (u_long *)sheet);
    memcpy(shown, wanted, count * sizeof(*wanted));
    shown_count = count;
}

/* --- the hint --------------------------------------------------------------- */

/* what the player presses for a button of the PlayStation's pad. With a mouse and a
 * keyboard, the mouse comes first */
static Button bound(int device, int bind)
{
    int button;

    if (device != ICONS_KEYBOARD)
    {
        return (Button){ device, port_bound_pads[bind] };
    }

    button = (bind == BIND_SQUARE) ? g_port_mouse[MOUSE_ATTACK] : (bind == BIND_TRIANGLE) ? g_port_mouse[MOUSE_TELEKINESIS] : MOUSE_NONE;

    return (Button){ device, (button != MOUSE_NONE) ? CODE_MOUSE + button : port_bound_keys[bind] };
}

/* L2 and R2 together: 1 when one button presses both */
static int bound_look(int device, Button *look)
{
    if ((device == ICONS_KEYBOARD) && (g_port_mouse[MOUSE_AIM] != MOUSE_NONE))
    {
        *look = (Button){ device, CODE_MOUSE + g_port_mouse[MOUSE_AIM] };
        return 1;
    }

    *look = bound(device, BIND_L2);

    return look->code == bound(device, BIND_R2).code;
}

/* the ICONS_* of now. A pad that SDL does not know has the Xbox names: most of them have those */
static int device_in_use(void)
{
    if (port_settings.buttonIcons != ICONS_AUTO)
    {
        return port_settings.buttonIcons;
    }

    switch (g_port_pad_type)
    {
    case -1:
        return ICONS_KEYBOARD;

    case SDL_CONTROLLER_TYPE_PS3:
    case SDL_CONTROLLER_TYPE_PS4:
    case SDL_CONTROLLER_TYPE_PS5:
        return ICONS_PLAYSTATION;

    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return ICONS_SWITCH;

    default:
        return ICONS_XBOX;
    }
}

int port_button_is_round(int bind)
{
    Button button = bound(device_in_use(), bind);

    return (button.device != ICONS_KEYBOARD) && (button.code < SDL_CONTROLLER_BUTTON_LEFTSTICK);
}

const char *port_button_text(const char *text)
{
    static char out[128];
    Button wanted[LETTER_COUNT];
    int device = device_in_use();
    int count = 0, length = 0;

    while ((*text != '\0') && (length < (int)sizeof(out) - 1))
    {
        const char *end;
        int skip = 1, letter = LETTER_COUNT - 1, i;
        Button button;

        while ((letter >= 0) && (buttons[letter].letter != *text))
        {
            letter--;
        }

        if ((*text == L2) && (text[1] == '+') && (text[2] == R2) && bound_look(device, &button))
        {
            skip = 3;
        }
        else if ((*text == L2) && (text[1] != '+') && (port_settings.controls == CONTROLS_MODERN) && ((end = strchr(text, R2)) != NULL))
        {
            /* "L2 or R2" turn the camera, for which the Modern controls need no button */
            button = (Button){ device, CODE_TURN };
            skip = end + 1 - text;
        }
        else if ((strncmp(text, SELECT_WORDS, strlen(SELECT_WORDS)) == 0) &&
            ((device != ICONS_PLAYSTATION) || (port_bound_pads[BIND_SELECT] != SDL_CONTROLLER_BUTTON_BACK)))
        {
            button = bound(device, BIND_SELECT);
            skip = strlen(SELECT_WORDS);
        }
        else if (letter >= 0)
        {
            button = bound(device, buttons[letter].bind);
        }
        else
        {
            out[length++] = *text++;
            continue;
        }

        for (i = 0; (i < count) && (wanted[i].code != button.code); i++)
        {
        }

        if (i == LETTER_COUNT)
        {
            break;
        }

        wanted[i] = button;
        count = MAX(count, i + 1);
        out[length++] = buttons[i].letter;
        text += skip;
    }

    out[length] = '\0';

    if (count != 0)
    {
        show(wanted, count);
    }

    return out;
}
