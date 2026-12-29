/*
 * The list of the port's achievements (achievement_list.c), an entry of the main menu and
 * of the pause menu.
 *
 *  - Up and down go one row, and go on while they are held. Left and right go one page.
 *    Triangle goes back, as in the other menus. So does Cross on "Done", which is below the
 *    last row and above the first one.
 *  - In the main menu the list fits into the stone frame of the background. The text of the
 *    chosen row is below it.
 *  - In the pause menu it has a wider box of the pause's own kind (DisplayMenuBox). The text
 *    and a larger picture are beside it.
 *  - A locked row is dark. A hidden one shows question marks and tells nothing.
 *
 * The menu engine (MENU.c) gets two empty items, the list and "Done". It goes from one to
 * the other when a key does nothing in the list. The letters are the game's (FONT.c), drawn
 * smaller. The pictures are in a texture of the port's own (achievement_pictures.c).
 *
 * Called from main_menu and menudefs_pause_menu (MENUDEFS.c), HUD_Draw (GLYPH.c) and
 * GAMELOOP_DisplayFrame (GAMELOOP.c) (fixups), and from cutscene_hooks.c.
 */
#include "common.h"
#include "achievement_list.h"
#include "achievement_menu.h"
#include "achievement_pictures.h"
#include "port/textures.h"
#include "Game/FONT.h"
#include "Game/GAMELOOP.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUDEFS.h"
#include "Game/MENU/MENUFACE.h"
#include "Game/MENU/MENUUTIL.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

extern GameTracker gameTrackerX;

/* FONT.c */
extern FontPos fontPos[];
extern char charMap[][3];
extern unsigned char fontTransTable[128];

void do_check_controller(void *gt);         /* MENUDEFS.c */
int do_pop_menu(void *gt, long param, menu_ctrl_t ctrl);

#define PAUSE           6       /* gameMode */
#define ROWS            8       /* on the screen */
#define HOLD_FIRST      20      /* vertical blanks until a held key goes on, and between its steps */
#define HOLD_NEXT       5

/* --- drawing. The screen is 512 x 240 --- */

#define FRONT           0       /* of the ordering table, as the letters of FONT.c */
#define BACK            1       /* as DisplayMenuBox. The first one that comes is in front */
#define WIDE            1.6f    /* a square is so much wider than high in these units */
#define TEXT_HEIGHT     12

typedef struct { unsigned char r, g, b; } Colour;

/* 128 leaves a texel as it is. The chosen row is bright and the others are dull, as in the game's menus */
static const Colour bright = { 128, 128, 128 }, heading = { 102, 102, 102 }, dull = { 79, 79, 79 }, dark = { 46, 46, 46 };
static const Colour gold = { 160, 154, 70 };
static const Colour chosen_back = { 28, 31, 45 }, line = { 60, 63, 82 }, bar = { 170, 176, 215 };

static int nearest(float a)
{
    return (int)floorf(a + 0.5f);
}

/* room for a polygon in the frame's pool, or NULL when it is full */
static void *new_polygon(int table, int words)
{
    unsigned long *polygon = gameTrackerX.primPool->nextPrim;
    unsigned long **at = &gameTrackerX.drawOT[table];

    if (polygon >= gameTrackerX.primPool->lastPrim - 12)
    {
        return NULL;
    }

    *(unsigned int *)polygon = getaddr(at) | (words << 24);
    *(unsigned int *)at = (uintptr_t)polygon & 0xFFFFFF;
    gameTrackerX.primPool->nextPrim = polygon + words + 1;

    return polygon;
}

static void draw_block(float x0, float y0, float x1, float y1, Colour c)
{
    POLY_F4 *poly = (POLY_F4 *)new_polygon(BACK, 5);

    if (poly != NULL)
    {
        poly->code = 0x28;
        setRGB0(poly, c.r, c.g, c.b);
        setXY4(poly, nearest(x0), nearest(y0), nearest(x1), nearest(y0), nearest(x0), nearest(y1), nearest(x1), nearest(y1));
    }
}

static POLY_FT4 *draw_texture(float x0, float y0, float x1, float y1, Colour c)
{
    POLY_FT4 *poly = (POLY_FT4 *)new_polygon(FRONT, 9);

    if (poly != NULL)
    {
        poly->code = 0x2C;
        setRGB0(poly, c.r, c.g, c.b);
        setXY4(poly, nearest(x0), nearest(y0), nearest(x1), nearest(y0), nearest(x0), nearest(y1), nearest(x1), nearest(y1));
    }

    return poly;
}

/* a part of a letter. A negative size in the game's table is a mirrored part */
static void draw_part(const FontPos *part, float x, float y, float scale, Colour c)
{
    int w = (signed char)part->w, h = (signed char)part->h;
    int u0 = part->x + fontTracker.font_vramU, v0 = part->y + fontTracker.font_vramV, u1 = u0 + abs(w), v1 = v0 + abs(h);
    POLY_FT4 *poly = draw_texture(x, y, x + abs(w) * scale, y + abs(h) * scale, c);

    if (poly != NULL)
    {
        setUV4(poly, (w < 0) ? u1 : u0, (h < 0) ? v1 : v0, (w < 0) ? u0 : u1, (h < 0) ? v1 : v0,
            (w < 0) ? u1 : u0, (h < 0) ? v0 : v1, (w < 0) ? u0 : u1, (h < 0) ? v0 : v1);
        poly->tpage = fontTracker.font_tpage | 0x4000;      /* no texture filter, as drawChar2DPoly */
        poly->clut = fontTracker.font_clut;
    }
}

/* as FONT_DrawChar2D: a letter, what goes through it, and its accent */
static void draw_letter(unsigned char letter, float x, float y, float scale, Colour c)
{
    const char *part = charMap[fontTransTable[letter]];
    int width = FONT_CharSpacing(letter, 0) - 1, i;
    int height = ((signed char)part[0] >= 0) ? abs((signed char)fontPos[(int)part[0]].h) : TEXT_HEIGHT;

    for (i = 0; i < 3; i++)
    {
        if ((signed char)part[i] >= 0)
        {
            const FontPos *p = &fontPos[(int)part[i]];
            int up = (i == 2) ? height - 1 : 0, down = (letter == '\'') ? 3 : 0;

            draw_part(p, x + (width - abs((signed char)p->w)) / 2 * scale, y + (TEXT_HEIGHT - abs((signed char)p->h) - up + down) * scale, scale, c);
        }
    }
}

/* The font has no capitals. Their codes are the accents, which only come after a small letter. */
static char letter_of(const char *text, int i)
{
    return (((i == 0) || !islower(text[i - 1])) && isupper(text[i])) ? tolower(text[i]) : text[i];
}

static float width_of(const char *text, int length, float scale)
{
    int i, width = 0;

    for (i = 0; i < length; i++)
    {
        width += FONT_CharSpacing(letter_of(text, i), 8);
    }

    return width * scale;
}

static void draw_text(const char *text, int length, float x, float y, float scale, Colour c)
{
    int i;

    for (i = 0; i < length; i++)
    {
        char letter = letter_of(text, i);

        if (letter != ' ')
        {
            draw_letter(letter, x, y, scale, c);
        }

        x += FONT_CharSpacing(letter, 8) * scale;
    }
}

static void draw_text_left_of(const char *text, float x, float y, float scale, Colour c)
{
    draw_text(text, strlen(text), x - width_of(text, strlen(text), scale), y, scale, c);
}

/* the text in lines of this width: the place below the last one */
static float draw_lines(const char *text, float x, float y, float width, float scale, float skip, Colour c)
{
    while (*text != '\0')
    {
        int length = strcspn(text, " "), more;

        for (; text[length] == ' '; length = more)
        {
            more = length + 1 + strcspn(&text[length + 1], " ");

            if (width_of(text, more, scale) > width)
            {
                break;
            }
        }

        draw_text(text, length, x, y, scale, c);
        y += skip;
        text += length + (text[length] == ' ');
    }

    return y;
}

/* the picture of a row, or a question mark in its place */
static void draw_picture(const AchievementRow *r, float x, float y, float height, float scale)
{
    int u = PICTURE_U(r->picture), v = PICTURE_V(r->picture);
    POLY_FT4 *poly;

    if (r->hidden)
    {
        draw_text("?", 1, x + height * WIDE / 2 - 3 * scale, y + (height - 13 * scale) / 2, scale, dark);
        return;
    }

    poly = draw_texture(x, y, x + height * WIDE, y + height, r->unlocked ? bright : dark);

    if (poly != NULL)
    {
        setSemiTrans(poly, 1);
        setUV4(poly, u, v, u + PICTURE_SIZE, v, u, v + PICTURE_SIZE, u + PICTURE_SIZE, v + PICTURE_SIZE);
        poly->clut = 1;                                     /* its alpha counts (mist.c) */
        poly->tpage = (unsigned short)(PORT_PAGE_OUTSIDE | PORT_PAGE_PICTURES | 0x4000 | (2 << 7));
    }
}

/* --- the list --- */

typedef struct
{
    float left, top, right, bottom;
    float done;                 /* the top of "Done" */
    float scale;                /* of the letters */
    float step;                 /* from row to row */
    float side;                 /* the width of the text beside the list. 0: the text is below it */
} Layout;

static const Layout in_frame = { 52, 28, 214, 182.5f, 188, 0.58f, 12.5f, 0 };
static const Layout in_pause = { 93, 33, 422, 207, 197.5f, 0.8f, 17.5f, 116 };

#define PAUSE_BOX       90, 422, 27, 213
#define UNKNOWN         "?????"

static int chosen;
static menu_ctrl_t held_key;
static unsigned long held_until;

static int first_row(void)
{
    int most = port_achievement_list_rows() - ROWS;
    int first = chosen - ROWS / 2;

    return (first < 0) ? 0 : (first > most) ? most : first;
}

/* the row as the player knows it: `hidden` only until it is unlocked */
static AchievementRow known_row(int row)
{
    AchievementRow r = port_achievement_list_row(row);

    r.hidden = r.hidden && !r.unlocked;

    if (r.hidden)
    {
        r.title = r.text = UNKNOWN;
    }

    return r;
}

static void draw_row(const Layout *l, int row, float y, int lit)
{
    AchievementRow r = known_row(row);
    float height = l->step - 1.5f, right = l->right - l->side;

    if (lit)
    {
        draw_block(l->left - 3, y - 0.5f, right - 6, y + l->step - 1, chosen_back);
    }

    draw_picture(&r, l->left, y, height, l->scale);
    draw_text(r.title, strlen(r.title), l->left + height * WIDE + 5, y + (height - 13 * l->scale) / 2, l->scale, lit ? bright : r.unlocked ? dull : dark);
}

/* the chosen row: what it asks for, its points, and why nothing unlocks now */
static void draw_chosen(const Layout *l, float y)
{
    AchievementRow r = known_row(chosen);
    float x = (l->side > 0) ? l->right - l->side + 6 : l->left, width = l->right - x;
    const char *state = r.unlocked ? "unlocked" : "locked";
    const char *off = port_achievement_list_off();
    float scale = l->scale * 0.94f, skip = 13 * scale;
    float last = l->bottom - TEXT_HEIGHT * l->scale, points = (l->side > 0) ? last - skip : last;    /* the side is too narrow for one line */
    char words[60];

    if (l->side > 0)
    {
        draw_picture(&r, x + (width - PICTURE_SIZE * WIDE) / 2, y, PICTURE_SIZE, 1);
        y = draw_lines(r.title, x, y + 40, width, l->scale, 14 * l->scale, bright) + 3;
    }

    draw_lines(r.text, x, y, width, scale, skip, heading);

    if (off != NULL)
    {
        snprintf(words, sizeof(words), "off: %s", off);
        draw_lines(words, x, points, width, scale, skip, gold);
        return;
    }

    snprintf(words, sizeof(words), "%d points", r.points);
    draw_text(words, strlen(words), x, points, scale, gold);

    if (l->side > 0)
    {
        draw_text(state, strlen(state), x, last, scale, r.unlocked ? dull : dark);
    }
    else
    {
        draw_text_left_of(state, x + width, last, scale, r.unlocked ? dull : dark);
    }
}

static void draw_done(const Layout *l, int lit)
{
    const char *text = localstr_get(LOCALSTR_done);
    int length = strlen(text);
    float scale = l->scale * 1.1f, width = width_of(text, length, scale), x = (l->left + l->right - width) / 2;

    if (lit)
    {
        draw_block(x - 10, l->done - 2, x + width + 9, l->done + 13 * scale, chosen_back);
    }

    draw_text(text, length, x, l->done, scale, lit ? bright : dull);
}

static void draw_list(const Layout *l, int on_done)
{
    int rows = port_achievement_list_rows(), first = first_row(), unlocked = 0, i;
    float right = l->right - l->side, head = l->scale * 1.2f, y = l->top + 17 * head;
    float height = ROWS * l->step - 1, part = height * ROWS / rows, at = y + (height - part) * first / (rows - ROWS);
    const char *name = port_achievement_menu_name();
    char count[16];

    for (i = 0; i < rows; i++)
    {
        unlocked += port_achievement_list_row(i).unlocked;
    }

    draw_text(name, strlen(name), l->left, l->top, head, heading);
    snprintf(count, sizeof(count), "%d/%d", unlocked, rows);
    draw_text_left_of(count, right - 6, l->top, head, gold);

    for (i = 0; i < ROWS; i++)
    {
        draw_row(l, first + i, y + i * l->step, !on_done && (first + i == chosen));
    }

    draw_block(right - 3, at, right - 2, at + part, bar);
    draw_block(right - 3, y, right - 2, y + height, line);

    if (l->side == 0)
    {
        draw_block(l->left, y + height + 2, l->right, y + height + 3, line);
    }

    draw_done(l, on_done);

    if (!on_done)
    {
        draw_chosen(l, (l->side > 0) ? y : y + height + 5);
    }
}

/* --- the menu --- */

static int move(menu_ctrl_t key)
{
    int last = port_achievement_list_rows() - 1;
    int to = chosen + ((key == menu_ctrl_up) ? -1 : (key == menu_ctrl_down) ? 1 : (key == menu_ctrl_left) ? -ROWS : (key == menu_ctrl_right) ? ROWS : 0);

    to = (to < 0) ? 0 : (to > last) ? last : to;

    if (to == chosen)
    {
        return menu_sound_none;
    }

    chosen = to;

    return menu_sound_select;
}

/* the list's function: the player presses a key */
static int press(void *gt, long parameter, menu_ctrl_t key)
{
    (void)gt;
    (void)parameter;

    held_key = key;
    held_until = gameTrackerX.vblCount + HOLD_FIRST;

    return move(key);
}

/* the function of "Done". Up and down go back to the list, to the end that is next */
static int press_done(void *gt, long parameter, menu_ctrl_t key)
{
    if ((key == menu_ctrl_up) || (key == menu_ctrl_down))
    {
        chosen = (key == menu_ctrl_up) ? port_achievement_list_rows() - 1 : 0;
    }

    return do_pop_menu(gt, parameter, key);
}

static void hold(void)
{
    static const struct { long command; menu_ctrl_t key; } way[] =
    {
        { 0x1, menu_ctrl_up }, { 0x2, menu_ctrl_down }, { 0x4, menu_ctrl_left }, { 0x8, menu_ctrl_right }
    };
    menu_ctrl_t key = menu_ctrl_none;
    int i;

    for (i = 3; i >= 0; i--)
    {
        key = (gameTrackerX.controlCommand[0][0] & way[i].command) ? way[i].key : key;
    }

    if (key != held_key)
    {
        held_key = menu_ctrl_none;      /* until the next press */
    }
    else if ((key != menu_ctrl_none) && (gameTrackerX.vblCount >= held_until))
    {
        held_until = gameTrackerX.vblCount + HOLD_NEXT;

        if (move(key) != menu_sound_none)
        {
            menu_sound(menu_sound_select);
        }
    }
}

char *port_achievement_menu_name(void)
{
    /* the font's code for an e with a grave accent is J */
    static char *const name[language_num_states] =
    {
        [language_english] = "achievements", [language_french] = "succJs", [language_german] = "erfolge",
        [language_italian] = "obiettivi", [language_spanish] = "logros"
    };

    return name[localstr_get_language()];
}

int port_achievement_menu(void *gt, int index)
{
    menu_t *menu = ((GameTracker *)gt)->menu;
    int on_done = (index > 0);

    MENUFACE_ChangeStateRandomly(index);
    do_check_controller(gt);

    if (index < 0)
    {
        chosen = 0;
    }

    if (index == 0)
    {
        hold();
    }
    else
    {
        held_key = menu_ctrl_none;
    }

    menu_format(menu, 1, 0, 0, 0, 0, 0, 0);     /* no box around the empty items */
    menu_item(menu, press, 0, NULL);
    menu_item(menu, press_done, 0, NULL);

    if (gameTrackerX.gameMode == PAUSE)
    {
        draw_list(&in_pause, on_done);
        DisplayMenuBox(PAUSE_BOX);
    }
    else
    {
        draw_list(&in_frame, on_done);
    }

    return on_done;
}

int port_achievement_menu_hides_hud(void)
{
    const menu_t *menu = gameTrackerX.menu;

    return (gameTrackerX.gameMode == PAUSE) && (menu->nmenus > 0) && (menu->stack[menu->nmenus - 1].fn == port_achievement_menu);
}

/* The spiral of the health is a part of the paused picture, which the game makes one time.
 * The frame that follows makes it again, so the request cannot stay until the pause ends. */
void port_achievement_menu_before_draw(void)
{
    static int was_hidden;
    int hidden = port_achievement_menu_hides_hud();

    if ((hidden != was_hidden) && (gameTrackerX.gameMode == PAUSE))
    {
        GAMELOOP_Set_Pause_Redraw();
    }

    was_hidden = hidden;
}

/* SaveOT leaves out the last polygon before the table's end, which is always one of the
 * spiral. An empty one is there without it, else a piece of the floor is gone. */
int port_achievement_menu_no_health(void)
{
    if (!port_achievement_menu_hides_hud())
    {
        return 0;
    }

    draw_block(0, 0, 0, 0, dark);

    return 1;
}
