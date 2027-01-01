/*
 * The pictures of the buttons that the disc does not have: keys, the mouse, and the pads
 * of Xbox and Switch. They have the style of the disc's: thin lines with soft corners.
 *
 *  - port_button_draw draws one. Called from button_icons.c.
 *
 * In a drawing | ends a row, # @ and o are lines, and a dot is empty.
 */
#include <SDL.h>

#include "PsyX/PsyX_public.h"
#include "button_icons.h"
#include "settings.h"

#include <ctype.h>
#include <string.h>

/* A line and its soft corners. The numbers are of the font's palette, where button_icons.c has yellow at 0. */
typedef struct { unsigned char line, corner; } Colour;

static const Colour pale = { 4, 13 }, green = { 2, 3 }, pink = { 14, 1 }, blue = { 6, 11 }, yellow = { 0, 1 };

enum { BRIGHT = 5, SHADE = 10 };

enum { RING_HEIGHT = 11 };

/* codes of our own in single_letters */
#define ARROW_UP    "\x01"
#define ARROW_DOWN  "\x02"
#define ARROW_LEFT  "\x03"
#define ARROW_RIGHT "\x04"

/* one or two on a button */
static const char *const single_letters[128] =
{
    [1] = "...#...|..###..|.#.#.#.|#..#..#|...#...|...#...|...#...",
    [2] = "...#...|...#...|...#...|#..#..#|.#.#.#.|..###..|...#...",
    [3] = "...#...|..#....|.#.....|#######|.#.....|..#....|...#...",
    [4] = "...#...|....#..|.....#.|#######|.....#.|....#..|...#...",
    ['\''] = "#|#|#|.|.|.|.",
    [','] = "..|..|..|..|.#|.#|#.",
    ['-'] = "...|...|...|###|...|...|...",
    ['.'] = ".|.|.|.|.|.|#",
    ['/'] = "..#|..#|.#.|.#.|.#.|#..|#..",
    ['0'] = ".###.|#...#|#..##|#.#.#|##..#|#...#|.###.",
    ['1'] = "..#|.##|#.#|..#|..#|..#|..#",
    ['2'] = ".###.|#...#|....#|...#.|..#..|.#...|#####",
    ['3'] = "####.|....#|....#|.###.|....#|....#|####.",
    ['4'] = "#..#.|#..#.|#..#.|#####|...#.|...#.|...#.",
    ['5'] = "#####|#....|####.|....#|....#|....#|####.",
    ['6'] = ".###.|#....|#....|####.|#...#|#...#|.###.",
    ['7'] = "#####|....#|...#.|...#.|..#..|..#..|..#..",
    ['8'] = ".###.|#...#|#...#|.###.|#...#|#...#|.###.",
    ['9'] = ".###.|#...#|#...#|.####|....#|....#|.###.",
    [';'] = "..|.#|..|..|.#|.#|#.",
    ['='] = "....|....|####|....|####|....|....",
    ['?'] = ".###.|#...#|....#|..##.|..#..|.....|..#..",
    ['A'] = ".###.|#...#|#...#|#####|#...#|#...#|#...#",
    ['B'] = "####.|#...#|#...#|####.|#...#|#...#|####.",
    ['C'] = ".####|#....|#....|#....|#....|#....|.####",
    ['D'] = "####.|#...#|#...#|#...#|#...#|#...#|####.",
    ['E'] = "#####|#....|#....|####.|#....|#....|#####",
    ['F'] = "#####|#....|#....|####.|#....|#....|#....",
    ['G'] = ".####|#....|#....|#..##|#...#|#...#|.####",
    ['H'] = "#...#|#...#|#...#|#####|#...#|#...#|#...#",
    ['I'] = "###|.#.|.#.|.#.|.#.|.#.|###",
    ['J'] = "..###|....#|....#|....#|....#|#...#|.###.",
    ['K'] = "#...#|#..#.|#.#..|##...|#.#..|#..#.|#...#",
    ['L'] = "#....|#....|#....|#....|#....|#....|#####",
    ['M'] = "#...#|##.##|#.#.#|#.#.#|#...#|#...#|#...#",
    ['N'] = "#...#|##..#|#.#.#|#..##|#...#|#...#|#...#",
    ['O'] = ".###.|#...#|#...#|#...#|#...#|#...#|.###.",
    ['P'] = "####.|#...#|#...#|####.|#....|#....|#....",
    ['Q'] = ".###.|#...#|#...#|#...#|#.#.#|#..#.|.##.#",
    ['R'] = "####.|#...#|#...#|####.|#.#..|#..#.|#...#",
    ['S'] = ".####|#....|#....|.###.|....#|....#|####.",
    ['T'] = "#####|..#..|..#..|..#..|..#..|..#..|..#..",
    ['U'] = "#...#|#...#|#...#|#...#|#...#|#...#|.###.",
    ['V'] = "#...#|#...#|#...#|#...#|#...#|.#.#.|..#..",
    ['W'] = "#...#|#...#|#.#.#|#.#.#|#.#.#|#.#.#|.#.#.",
    ['X'] = "#...#|#...#|.#.#.|..#..|.#.#.|#...#|#...#",
    ['Y'] = "#...#|#...#|.#.#.|..#..|..#..|..#..|..#..",
    ['Z'] = "#####|....#|...#.|..#..|.#...|#....|#####",
    ['['] = "##|#.|#.|#.|#.|#.|##",
    ['\\'] = "#..|#..|.#.|.#.|.#.|..#|..#",
    [']'] = "##|.#|.#|.#|.#|.#|##",
    ['`'] = "#.|.#|..|..|..|..|..",
};

/* a word on a key */
static const char *const word_letters[128] =
{
    ['0'] = ".##.|#..#|#..#|#..#|#..#|#..#|.##.",
    ['1'] = ".#|##|.#|.#|.#|.#|.#",
    ['2'] = "###.|...#|...#|.##.|#...|#...|####",
    ['3'] = "###.|...#|...#|.##.|...#|...#|###.",
    ['4'] = "#.#.|#.#.|#.#.|####|..#.|..#.|..#.",
    ['5'] = "####|#...|###.|...#|...#|...#|###.",
    ['6'] = ".##.|#...|#...|###.|#..#|#..#|.##.",
    ['7'] = "####|...#|...#|..#.|..#.|.#..|.#..",
    ['8'] = ".##.|#..#|#..#|.##.|#..#|#..#|.##.",
    ['9'] = ".##.|#..#|#..#|.###|...#|...#|.##.",
    ['A'] = ".##.|#..#|#..#|####|#..#|#..#|#..#",
    ['B'] = "###.|#..#|#..#|###.|#..#|#..#|###.",
    ['C'] = ".###|#...|#...|#...|#...|#...|.###",
    ['D'] = "###.|#..#|#..#|#..#|#..#|#..#|###.",
    ['E'] = "####|#...|#...|###.|#...|#...|####",
    ['F'] = "####|#...|#...|###.|#...|#...|#...",
    ['G'] = ".###|#...|#...|#.##|#..#|#..#|.###",
    ['H'] = "#..#|#..#|#..#|####|#..#|#..#|#..#",
    ['I'] = "#|#|#|#|#|#|#",
    ['J'] = "..##|...#|...#|...#|...#|#..#|.##.",
    ['K'] = "#..#|#..#|#.#.|##..|#.#.|#..#|#..#",
    ['L'] = "#..|#..|#..|#..|#..|#..|###",
    ['M'] = "#...#|##.##|#.#.#|#...#|#...#|#...#|#...#",
    ['N'] = "#..#|##.#|##.#|#.##|#.##|#..#|#..#",
    ['O'] = ".##.|#..#|#..#|#..#|#..#|#..#|.##.",
    ['P'] = "###.|#..#|#..#|###.|#...|#...|#...",
    ['Q'] = ".##.|#..#|#..#|#..#|#..#|#.##|.###",
    ['R'] = "###.|#..#|#..#|###.|#.#.|#..#|#..#",
    ['S'] = ".###|#...|#...|.##.|...#|...#|###.",
    ['T'] = "###|.#.|.#.|.#.|.#.|.#.|.#.",
    ['U'] = "#..#|#..#|#..#|#..#|#..#|#..#|.##.",
    ['V'] = "#...#|#...#|#...#|#...#|#...#|.#.#.|..#..",
    ['W'] = "#...#|#...#|#.#.#|#.#.#|#.#.#|#.#.#|.#.#.",
    ['X'] = "#..#|#..#|#..#|.##.|#..#|#..#|#..#",
    ['Y'] = "#.#|#.#|#.#|.#.|.#.|.#.|.#.",
    ['Z'] = "####|...#|..#.|..#.|.#..|#...|####",
};

static const char ring[] =
    ".....ooooo.....|"
    "..ooo.....ooo..|"
    ".o...........o.|"
    "o.............o|"
    "o.............o|"
    "o.............o|"
    "o.............o|"
    "o.............o|"
    ".o...........o.|"
    "..ooo.....ooo..|"
    ".....ooooo.....";

static const char *const mouse[] =
{
    [MOUSE_NONE] =              /* it moves */
        ".....ooooo.....|"
        "....o..o..o....|"
        "...o...o...o...|"
        ".@.o...o...o.@.|"
        "@..o...o...o..@|"
        "@@@ooooooooo@@@|"
        "@..o.......o..@|"
        ".@.o.......o.@.|"
        "...o.......o...|"
        "....o.....o....|"
        ".....ooooo.....",
    [MOUSE_LEFT] =
        "..ooooooo..|"
        ".o@@@o...o.|"
        "o@@@@o....o|"
        "o@@@@o....o|"
        "o@@@@o....o|"
        "ooooooooooo|"
        "o.........o|"
        "o.........o|"
        "o.........o|"
        ".o.......o.|"
        "..ooooooo..",
    [MOUSE_MIDDLE] =
        "..ooooooo..|"
        ".o..@@@..o.|"
        "o...@@@...o|"
        "o...@@@...o|"
        "o...@@@...o|"
        "ooooooooooo|"
        "o.........o|"
        "o.........o|"
        "o.........o|"
        ".o.......o.|"
        "..ooooooo..",
    [MOUSE_RIGHT] =
        "..ooooooo..|"
        ".o...o@@@o.|"
        "o....o@@@@o|"
        "o....o@@@@o|"
        "o....o@@@@o|"
        "ooooooooooo|"
        "o.........o|"
        "o.........o|"
        "o.........o|"
        ".o.......o.|"
        "..ooooooo..",
};

static const char right_stick[] =
    ".....ooooo.....|"
    "...oo.....oo...|"
    "...o.@@@@..o...|"
    ".@o..@...@..o@.|"
    "@.o..@...@..o.@|"
    "@@o..@@@@...o@@|"
    "@.o..@.@....o.@|"
    ".@o..@..@...o@.|"
    "...o.@...@.o...|"
    "...oo.....oo...|"
    ".....ooooo.....";

static const char view[] = "@@@@@@...|@....@...|@..@@@@@@|@..@.@..@|@@@@@@..@|...@....@|...@@@@@@";
static const char lines[] = "@@@@@@@|.......|@@@@@@@|.......|@@@@@@@";
static const char plus[] = "...@...|...@...|...@...|@@@@@@@|...@...|...@...|...@...";
static const char minus[] = "@@@@@@@";

/* the keys that have another name here than in SDL */
static const struct { int scancode; const char *name; } key_names[] =
{
    { SDL_SCANCODE_LCTRL, "CTRL" }, { SDL_SCANCODE_RCTRL, "CTRL" }, { SDL_SCANCODE_LSHIFT, "SHIFT" }, { SDL_SCANCODE_RSHIFT, "SHIFT" },
    { SDL_SCANCODE_LALT, "ALT" }, { SDL_SCANCODE_RALT, "ALT" }, { SDL_SCANCODE_LGUI, "WIN" }, { SDL_SCANCODE_RGUI, "WIN" },
    { SDL_SCANCODE_RETURN, "ENTER" }, { SDL_SCANCODE_KP_ENTER, "ENTER" }, { SDL_SCANCODE_ESCAPE, "ESC" }, { SDL_SCANCODE_BACKSPACE, "BACK" }, { SDL_SCANCODE_CAPSLOCK, "CAPS" },
    { SDL_SCANCODE_PAGEUP, "PGUP" }, { SDL_SCANCODE_PAGEDOWN, "PGDN" }, { SDL_SCANCODE_INSERT, "INS" }, { SDL_SCANCODE_DELETE, "DEL" },
    { SDL_SCANCODE_PRINTSCREEN, "PRINT" }, { SDL_SCANCODE_NUMLOCKCLEAR, "NUM" },
    { SDL_SCANCODE_UP, ARROW_UP }, { SDL_SCANCODE_DOWN, ARROW_DOWN }, { SDL_SCANCODE_LEFT, ARROW_LEFT }, { SDL_SCANCODE_RIGHT, ARROW_RIGHT },
};

static int drawing_width(const char *rows) { return strcspn(rows, "|"); }

static int drawing_height(const char *rows)
{
    int height = 1;

    while ((rows = strchr(rows, '|')) != NULL)
    {
        rows++;
        height++;
    }

    return height;
}

/* pressed: the colour of @ */
static void put(ButtonPicture *p, const char *rows, int x, int y, int line, int pressed)
{
    int at = x;

    for (; *rows != '\0'; rows++, at++)
    {
        if (*rows == '|')
        {
            y++;
            at = x - 1;
        }
        else if (*rows != '.')
        {
            p->dots[y][at] = (*rows == '@') ? pressed : line;
        }
    }
}

/* A soft dot in each inner corner of the lines in this part of the picture. */
static void soften(ButtonPicture *p, int x0, int y0, int width, int height, Colour colour)
{
    int x, y;

    for (y = y0; y < y0 + height; y++)
    {
        for (x = x0; x < x0 + width; x++)
        {
            int beside = ((x > x0) && (p->dots[y][x - 1] == colour.line)) || ((x < x0 + width - 1) && (p->dots[y][x + 1] == colour.line));
            int over = ((y > y0) && (p->dots[y - 1][x] == colour.line)) || ((y < y0 + height - 1) && (p->dots[y + 1][x] == colour.line));

            if (beside && over && (p->dots[y][x] == DOT_NONE))
            {
                p->dots[y][x] = colour.corner;
            }
        }
    }
}

static void start(ButtonPicture *p, int width, int height)
{
    p->width = width;
    p->height = height;
    memset(p->dots, DOT_NONE, sizeof(p->dots));
}

static void whole(ButtonPicture *p, const char *rows, int pressed)
{
    start(p, drawing_width(rows), drawing_height(rows));
    put(p, rows, 0, 0, pale.line, pressed);
    soften(p, 0, 0, p->width, p->height, pale);
}

static void in_ring(ButtonPicture *p, const char *rows, Colour colour)
{
    int width = drawing_width(rows), height = drawing_height(rows);
    int x, y;

    start(p, drawing_width(ring), RING_HEIGHT);
    x = (p->width - width) / 2;
    y = (p->height - height) / 2;
    put(p, ring, 0, 0, colour.line, 0);
    soften(p, 0, 0, p->width, p->height, colour);
    put(p, rows, x, y, colour.line, colour.line);
    soften(p, x, y, width, height, colour);
}

static const char *letter_of(const char *const *letters, char c)
{
    return (letters[(unsigned char)c & 127] != NULL) ? letters[(unsigned char)c & 127] : single_letters['?'];
}

static int word_width(const char *const *letters, const char *word)
{
    int width = -1;

    for (; *word != '\0'; word++)
    {
        width += drawing_width(letter_of(letters, *word)) + 1;
    }

    return width;
}

static void put_word(ButtonPicture *p, const char *const *letters, const char *word, int x)
{
    for (; *word != '\0'; word++)
    {
        put(p, letter_of(letters, *word), x, 2, pale.line, 0);
        x += drawing_width(letter_of(letters, *word)) + 1;
    }
}

/* a frame of one dot */
static void box(ButtonPicture *p, int height)
{
    int i;

    for (i = 0; i < p->width; i++)
    {
        p->dots[0][i] = p->dots[height - 1][i] = pale.line;
    }

    for (i = 0; i < height; i++)
    {
        p->dots[i][0] = p->dots[i][p->width - 1] = pale.line;
    }
}

/* Cuts size dots from a corner of a box. dx, dy: into the box */
static void cut(ButtonPicture *p, int x, int y, int dx, int dy, int size)
{
    int i, j;

    for (j = 0; j <= size; j++)
    {
        for (i = 0; i < size - j; i++)
        {
            p->dots[y + dy * j][x + dx * i] = DOT_NONE;
        }

        p->dots[y + dy * j][x + dx * (size - j)] = pale.line;
    }
}

enum { BUMPER, TRIGGER, STICK };

/* A bumper has the frame of the disc's L1. A trigger has no outer upper corner, and a stick has no corners. */
static void shoulder(ButtonPicture *p, const char *name, int kind)
{
    int right, mirrored = (strchr(name, 'R') != NULL);

    start(p, word_width(single_letters, name) + 4, RING_HEIGHT);
    right = p->width - 1;
    box(p, RING_HEIGHT);

    if (kind == TRIGGER)
    {
        cut(p, mirrored ? right : 0, 0, mirrored ? -1 : 1, 1, 3);
    }
    else if (kind == STICK)
    {
        cut(p, 0, 0, 1, 1, 2);
        cut(p, right, 0, -1, 1, 2);
        cut(p, 0, RING_HEIGHT - 1, 1, -1, 2);
        cut(p, right, RING_HEIGHT - 1, -1, -1, 2);
    }

    put_word(p, single_letters, name, 2);
    soften(p, 0, 0, p->width, p->height, pale);
}

/* The name that the player's keyboard has for the key, at most 5 letters. */
static void name_key(int scancode, char *out)
{
    const char *name = SDL_GetKeyName(SDL_GetKeyFromScancode(scancode));
    int i, count = 0;

    for (i = 0; i < (int)(sizeof(key_names) / sizeof(key_names[0])); i++)
    {
        if (key_names[i].scancode == scancode)
        {
            strcpy(out, key_names[i].name);
            return;
        }
    }

    /* no name, or one sign that has no drawing, such as & or an accented letter: the name of the key's place */
    if ((name[0] & 0x80) || ((strlen(name) < 2) && (single_letters[toupper(name[0])] == NULL)))
    {
        name = SDL_GetScancodeName(scancode);
    }

    if (strncmp(name, "Keypad ", 7) == 0)
    {
        strcpy(out, "NUM");
        count = 3;
        name += 7;
    }

    if ((name[0] != '\0') && (name[1] == '\0') && (count == 0))
    {
        out[count++] = toupper((unsigned char)*name++);
    }

    for (; (*name != '\0') && (count < 5); name++)
    {
        if (isalnum((unsigned char)*name))
        {
            out[count++] = toupper((unsigned char)*name);
        }
    }

    strcpy(&out[count], (count == 0) ? "?" : "");
}

static void key(ButtonPicture *p, int scancode)
{
    const char *const *letters;
    char name[8];
    int width, single, bottom = PICTURE_HEIGHT - 2, i;

    name_key(scancode, name);
    single = (name[1] == '\0');
    letters = single ? single_letters : word_letters;
    width = word_width(letters, name);
    start(p, MAX(width + (single ? 6 : 4), 11), PICTURE_HEIGHT);
    box(p, bottom + 1);
    p->dots[0][0] = p->dots[0][p->width - 1] = DOT_NONE;

    for (i = 0; i < p->width; i++)
    {
        p->dots[((i == 0) || (i == p->width - 1)) ? bottom : bottom + 1][i] = SHADE;
    }

    put_word(p, letters, name, (p->width - width) / 2);
    soften(p, 0, 0, p->width, p->height, pale);
}

/* The buttons have the names that SDL gives them: on a Switch pad, A is the one with an A on it. */
static void pad(ButtonPicture *p, int device, int code)
{
    static const Colour *const faces[] = { &green, &pink, &blue, &yellow };     /* SDL_CONTROLLER_BUTTON_A, B, X, Y */
    static const char face_names[] = "ABXY";
    static const struct { int code, kind; const char *names[ICONS_COUNT]; } shoulders[] =
    {
        { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, BUMPER, { [ICONS_XBOX] = "LB", [ICONS_SWITCH] = "L" } },
        { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, BUMPER, { [ICONS_XBOX] = "RB", [ICONS_SWITCH] = "R" } },
        { SDL_CONTROLLER_AXIS_TRIGGERLEFT | CONTROLLER_MAP_FLAG_AXIS, TRIGGER, { [ICONS_XBOX] = "LT", [ICONS_SWITCH] = "ZL" } },
        { SDL_CONTROLLER_AXIS_TRIGGERRIGHT | CONTROLLER_MAP_FLAG_AXIS, TRIGGER, { [ICONS_XBOX] = "RT", [ICONS_SWITCH] = "ZR" } },
        { SDL_CONTROLLER_BUTTON_LEFTSTICK, STICK, { [ICONS_XBOX] = "LS", [ICONS_SWITCH] = "LS", [ICONS_PLAYSTATION] = "L3" } },
        { SDL_CONTROLLER_BUTTON_RIGHTSTICK, STICK, { [ICONS_XBOX] = "RS", [ICONS_SWITCH] = "RS", [ICONS_PLAYSTATION] = "R3" } },
    };
    int i;

    for (i = 0; i < (int)(sizeof(shoulders) / sizeof(shoulders[0])); i++)
    {
        if ((shoulders[i].code == code) && (shoulders[i].names[device] != NULL))
        {
            shoulder(p, shoulders[i].names[device], shoulders[i].kind);
            return;
        }
    }

    if ((code >= SDL_CONTROLLER_BUTTON_A) && (code <= SDL_CONTROLLER_BUTTON_Y))
    {
        in_ring(p, single_letters[(int)face_names[code]], (device == ICONS_XBOX) ? *faces[code] : pale);
    }
    else if (code == SDL_CONTROLLER_BUTTON_BACK)
    {
        in_ring(p, (device == ICONS_SWITCH) ? minus : view, pale);
    }
    else if (code == SDL_CONTROLLER_BUTTON_START)
    {
        in_ring(p, (device == ICONS_SWITCH) ? plus : lines, pale);
    }
    else
    {
        in_ring(p, single_letters['?'], pale);
    }
}

void port_button_draw(ButtonPicture *picture, Button button)
{
    if (button.code == CODE_TURN)
    {
        whole(picture, (button.device == ICONS_KEYBOARD) ? mouse[MOUSE_NONE] : right_stick, BRIGHT);
    }
    else if (button.device != ICONS_KEYBOARD)
    {
        pad(picture, button.device, button.code);
    }
    else if (button.code < CODE_MOUSE)
    {
        key(picture, button.code);
    }
    else if (button.code <= CODE_MOUSE + MOUSE_RIGHT)
    {
        whole(picture, mouse[button.code - CODE_MOUSE], pink.line);
    }
    else
    {
        shoulder(picture, (button.code == CODE_MOUSE + MOUSE_X1) ? "M4" : "M5", STICK);
    }
}
