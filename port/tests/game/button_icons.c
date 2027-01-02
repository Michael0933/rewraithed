/*
 * The buttons in the hints (button_icons.c, button_art.c), with the game's own letters
 * (FONT.c). The test prints a hint as the game does. It reads each picture back from the
 * polygon that comes out, by its place in the video memory and its palette.
 */
#include <SDL.h>

#include "common.h"
#include "Game/FONT.h"
#include "Game/LOAD3D.h"
#include "Game/MEMPACK.h"
#include "Game/VRAM.h"
#include "../common/check.h"

#include "PsyX/PsyX_public.h"
#include "button_icons.h"
#include "settings.h"

#include <string.h>

enum { X = 528, Y = 256, WIDTH = 16, HEIGHT = 128, PALETTE = 126, YELLOW = 0x2AD9 };    /* the font in the video memory */
enum { KEYBOARD = -1, XBOX = SDL_CONTROLLER_TYPE_XBOX360, SWITCH = SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO, PLAYSTATION = SDL_CONTROLLER_TYPE_PS5 };

#define LT  (SDL_CONTROLLER_AXIS_TRIGGERLEFT | CONTROLLER_MAP_FLAG_AXIS)
#define RT  (SDL_CONTROLLER_AXIS_TRIGGERRIGHT | CONTROLLER_MAP_FLAG_AXIS)
#define LB  SDL_CONTROLLER_BUTTON_LEFTSHOULDER
#define RB  SDL_CONTROLLER_BUTTON_RIGHTSHOULDER

extern FontPos fontPos[];

GameTracker gameTrackerX;
PortSettings port_settings;
int g_port_pad_type;
int g_port_mouse[MOUSE_COUNT];

static unsigned short memory[HEIGHT][WIDTH], disc[HEIGHT][WIDTH];
static FontPos places[72];
static int loads;
int port_bound_keys[BIND_COUNT], port_bound_pads[BIND_COUNT];
static PrimPool pool;
static unsigned long *table[4];


/* --- the game around it --- */

void port_osd_draw(void) { }
void MEMPACK_Free(char *address) { (void)address; }
long *LOAD_ReadFile(char *name, unsigned char type) { (void)name, (void)type; return (long *)disc; }
int __wrap_DrawSync(int mode) { (void)mode; return 0; }

BlockVramEntry *VRAM_CheckVramSlot(short *x, short *y, short w, short h, short type, short startY)
{
    static BlockVramEntry block;

    (void)w, (void)h, (void)type, (void)startY;
    *x = X;
    *y = Y;

    return &block;
}

void LOAD_LoadTIM(long *addr, long x, long y, long clutX, long clutY)
{
    CHECK((x == X) && (y == Y) && (clutX == X) && (clutY == Y + PALETTE));
    memcpy(memory, addr, sizeof(memory));
}

static unsigned short *at(const RECT *rect)
{
    CHECK((rect->x == X) && (rect->w == WIDTH) && (rect->y >= Y) && (rect->y + rect->h <= Y + HEIGHT));
    return memory[rect->y - Y];
}

int port_LoadImage(RECT *rect, u_long *from) { memcpy(at(rect), from, rect->w * rect->h * 2); return loads++; }
int port_StoreImage(RECT *rect, u_long *to) { memcpy(to, at(rect), rect->w * rect->h * 2); return 0; }

/* A German keyboard: Z and Y change places, and one key has a letter that no drawing has. The 1 is a French one. */
SDL_Keycode __wrap_SDL_GetKeyFromScancode(SDL_Scancode code)
{
    switch (code)
    {
    case SDL_SCANCODE_Y: return SDLK_z;
    case SDL_SCANCODE_Z: return SDLK_y;
    case SDL_SCANCODE_LEFTBRACKET: return 0xFC;
    case SDL_SCANCODE_1: return SDLK_AMPERSAND;
    default: return (code <= SDL_SCANCODE_Z) ? SDLK_a + code - SDL_SCANCODE_A : (code == SDL_SCANCODE_MINUS) ? SDLK_MINUS : SDL_SCANCODE_TO_KEYCODE(code);
    }
}

/* --- a hint, and what it draws --- */

typedef struct { ButtonPicture picture; int own; } Shown;

static Shown shown[256];
static int shown_count;
static char written[256];

/* Prints text. written: its letters, * for a button. shown: the buttons */
static void print(const char *text)
{
    static const char icons[] = "[]{}^|><\x11\x12\x13\x14\x15\x16";
    const char *out = port_button_text(text);
    POLY_FT4 *p = (POLY_FT4 *)pool.prim;
    int i, x, y;

    snprintf(written, sizeof(written), "%s", out);
    shown_count = 0;
    pool.nextPrim = pool.prim;
    gameTrackerX.primPool = &pool;
    gameTrackerX.drawOT = table;
    pool.lastPrim = pool.prim + sizeof(pool.prim) / sizeof(pool.prim[0]);

    for (i = 0; out[i] != '\0'; i++)
    {
        Shown *s = &shown[shown_count];

        if (strchr(icons, out[i]) == NULL)
        {
            continue;
        }

        written[i] = '*';
        p = (POLY_FT4 *)pool.nextPrim;
        FONT_DrawChar2D(out[i], 0, 0);
        CHECK((POLY_FT4 *)pool.nextPrim == p + 1);
        s->picture = (ButtonPicture){ .width = p->u1 - p->u0, .height = p->v2 - p->v0 };
        CHECK((s->picture.width == p->x1 - p->x0) && (s->picture.height == p->y2 - p->y0) && (p->y2 == 12));
        CHECK(FONT_CharSpacing(out[i], 8) == s->picture.width + 1);
        CHECK((s->picture.width <= PICTURE_WIDTH) && (s->picture.height <= PICTURE_HEIGHT));
        s->own = p->clut != fontTracker.font_clut;

        for (y = 0; y < s->picture.height; y++)
        {
            for (x = 0; x < s->picture.width; x++)
            {
                int u = p->u0 + x - (X & 63) * 4, v = p->v0 + y - (Y & 255);

                CHECK((u >= 0) && (u < WIDTH * 4) && (v >= 0) && (v < PALETTE));
                s->picture.dots[y][x] = (memory[v][u / 4] >> (u % 4 * 4)) & 15;
            }
        }

        shown_count++;
    }
}

static int same(const ButtonPicture *a, const ButtonPicture *b)
{
    int y;

    if ((a->width != b->width) || (a->height != b->height))
    {
        return 0;
    }

    for (y = 0; (y < a->height) && (memcmp(a->dots[y], b->dots[y], a->width) == 0); y++)
    {
    }

    return y == a->height;
}

/* the disc's picture at a place of the font: the invented sheet has its number in each dot */
static int is_disc(const ButtonPicture *p, int place)
{
    int x, y;

    for (y = 0; y < p->height; y++)
    {
        for (x = 0; x < p->width; x++)
        {
            if (p->dots[y][x] != place - 0x3A + 1)
            {
                return 0;
            }
        }
    }

    return (p->width == abs((signed char)places[place].w)) && (p->height == abs((signed char)places[place].h));
}

static void check_shown(int i, int device, int code)
{
    ButtonPicture expected;

    CHECK(i < shown_count);
    port_button_draw(&expected, (Button){ device, code });
    CHECK(same(&shown[i].picture, &expected) && shown[i].own);
}

/* --- the player --- */

static void play(int type, int controls)
{
    static const int classicKeys[] = { SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_SPACE, SDL_SCANCODE_F, SDL_SCANCODE_V,
        SDL_SCANCODE_R, SDL_SCANCODE_C, SDL_SCANCODE_Q, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_E, SDL_SCANCODE_TAB, SDL_SCANCODE_ESCAPE };
    static const int modernKeys[] = { SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_SPACE, SDL_SCANCODE_E, SDL_SCANCODE_V,
        SDL_SCANCODE_Q, SDL_SCANCODE_LCTRL, 0, SDL_SCANCODE_LSHIFT, 0, SDL_SCANCODE_TAB, SDL_SCANCODE_ESCAPE };
    static const int classicPad[] = { SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, LB, LT, RB, RT, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START };

    g_port_pad_type = type;
    port_settings.controls = controls;
    port_settings.buttonIcons = ICONS_AUTO;
    memcpy(port_bound_keys, (controls == CONTROLS_MODERN) ? modernKeys : classicKeys, sizeof(port_bound_keys));
    memcpy(port_bound_pads, classicPad, sizeof(port_bound_pads));
    g_port_mouse[MOUSE_ATTACK] = MOUSE_LEFT;
    g_port_mouse[MOUSE_TELEKINESIS] = MOUSE_MIDDLE;
    g_port_mouse[MOUSE_AIM] = MOUSE_RIGHT;

    if (controls == CONTROLS_MODERN)
    {
        port_bound_pads[BIND_L1] = LT;
        port_bound_pads[BIND_L2] = RT;
    }
}

static void start_font(void)
{
    static const int icons = 0x3A;
    int i, x, y;

    memset(disc, 0xFF, sizeof(disc));
    memcpy(places, fontPos, sizeof(places));

    for (i = 0; i < COUNT(places); i++)
    {
        int w = abs((signed char)places[i].w), h = abs((signed char)places[i].h);

        for (y = places[i].y; ((signed char)places[i].w > 0) && ((signed char)places[i].h > 0) && (y < places[i].y + h) && (y < HEIGHT); y++)
        {
            for (x = places[i].x; x < places[i].x + w; x++)
            {
                /* two places have the picture of another one, mirrored */
                disc[y][x / 4] = (disc[y][x / 4] & ~(15 << (x % 4 * 4))) | (((i < icons) ? 14 : i - icons + 1) << (x % 4 * 4));
            }
        }
    }

    for (i = 0; i < WIDTH; i++)
    {
        disc[PALETTE][i] = 0x1000 + i;
    }

    FONT_Init();
}

static void test_choice(void)
{
    /* what a hint looks like, and the buttons in it in their order. TURN: what turns the camera */
    enum { TURN = CODE_TURN, L_MOUSE = CODE_MOUSE + MOUSE_LEFT, M_MOUSE = CODE_MOUSE + MOUSE_MIDDLE, R_MOUSE = CODE_MOUSE + MOUSE_RIGHT };
    static const char jump[] = "hold \x11 + } to leap", aim[] = "\x12+\x14 + ] to aim", turn[] = "\x12 or \x14 to turn", select[] = "press select button", slash[] = "\x12/\x14 turns";
    static const struct { const char *name; int type, controls; const char *text, *written; int icons, count, code[6]; } rows[] =
    {
        { "a pad, modern: crouch is the left trigger", XBOX, CONTROLS_MODERN, jump, "hold * + * to leap", ICONS_XBOX, 2, { LT, SDL_CONTROLLER_BUTTON_A } },
        { "a pad, classic: crouch is the left bumper", XBOX, CONTROLS_CLASSIC, jump, "hold * + * to leap", ICONS_XBOX, 2, { LB, SDL_CONTROLLER_BUTTON_A } },
        { "one button for L2 and R2 has one icon", XBOX, CONTROLS_MODERN, aim, "* + * to aim", ICONS_XBOX, 2, { RT, SDL_CONTROLLER_BUTTON_Y } },
        { "two buttons have two", XBOX, CONTROLS_CLASSIC, aim, "*+* + * to aim", ICONS_XBOX, 3, { LT, RT, SDL_CONTROLLER_BUTTON_Y } },
        { "modern: the stick turns the camera", SWITCH, CONTROLS_MODERN, turn, "* to turn", ICONS_SWITCH, 1, { TURN } },
        { "classic: two buttons turn it", SWITCH, CONTROLS_CLASSIC, turn, "* or * to turn", ICONS_SWITCH, 2, { LT, RT } },
        { "the same with the sign of the other languages", SWITCH, CONTROLS_MODERN, slash, "* turns", ICONS_SWITCH, 1, { TURN } },
        { "and in classic", SWITCH, CONTROLS_CLASSIC, slash, "*/* turns", ICONS_SWITCH, 2, { LT, RT } },
        { "the letter for Select of the other languages", SWITCH, CONTROLS_MODERN, "pulsa: \x16", "pulsa: *", ICONS_SWITCH, 1, { SDL_CONTROLLER_BUTTON_BACK } },
        { "the word for Select is an icon", SWITCH, CONTROLS_CLASSIC, select, "press *", ICONS_SWITCH, 1, { SDL_CONTROLLER_BUTTON_BACK } },
        { "a key", KEYBOARD, CONTROLS_MODERN, jump, "hold * + * to leap", ICONS_KEYBOARD, 2, { SDL_SCANCODE_LCTRL, SDL_SCANCODE_SPACE } },
        { "a key, classic", KEYBOARD, CONTROLS_CLASSIC, jump, "hold * + * to leap", ICONS_KEYBOARD, 2, { SDL_SCANCODE_C, SDL_SCANCODE_SPACE } },
        { "the mouse comes before the keys", KEYBOARD, CONTROLS_CLASSIC, aim, "* + * to aim", ICONS_KEYBOARD, 2, { R_MOUSE, M_MOUSE } },
        { "attack with the mouse, feed with a key", KEYBOARD, CONTROLS_MODERN, "[, {", "*, *", ICONS_KEYBOARD, 2, { L_MOUSE, SDL_SCANCODE_E } },
        { "the mouse turns the camera", KEYBOARD, CONTROLS_MODERN, turn, "* to turn", ICONS_KEYBOARD, 1, { TURN } },
        { "two keys turn it", KEYBOARD, CONTROLS_CLASSIC, turn, "* or * to turn", ICONS_KEYBOARD, 2, { SDL_SCANCODE_Q, SDL_SCANCODE_E } },
        { "the key for Select", KEYBOARD, CONTROLS_MODERN, select, "press *", ICONS_KEYBOARD, 1, { SDL_SCANCODE_TAB } },
        { "five buttons, one of them two times", KEYBOARD, CONTROLS_MODERN, "^ | < > then } + }", "* * * * then * + *", ICONS_KEYBOARD, 6, { SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_SPACE, SDL_SCANCODE_SPACE } },
        { "a pad that SDL does not know", SDL_CONTROLLER_TYPE_UNKNOWN, CONTROLS_CLASSIC, "}", "*", ICONS_XBOX, 1, { SDL_CONTROLLER_BUTTON_A } },
        { "half of a Switch pad", SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT, CONTROLS_CLASSIC, "\x13", "*", ICONS_SWITCH, 1, { RB } },
    };
    int i, j;

    for (i = 0; i < COUNT(rows); i++)
    {
        scenario = rows[i].name;
        play(rows[i].type, rows[i].controls);
        print(rows[i].text);
        CHECK(strcmp(written, rows[i].written) == 0);
        CHECK(shown_count == rows[i].count);

        for (j = 0; j < shown_count; j++)
        {
            check_shown(j, rows[i].icons, rows[i].code[j]);
        }
    }
}

static void test_bindings(void)
{
    int i, j;

    scenario = "the player's own key, by the name on the keyboard";
    play(KEYBOARD, CONTROLS_MODERN);
    port_bound_keys[BIND_CROSS] = SDL_SCANCODE_Y;
    print("}");
    check_shown(0, ICONS_KEYBOARD, SDL_SCANCODE_Y);
    CHECK(shown[0].picture.dots[2][3] == 4 && shown[0].picture.dots[2][7] == 4 && shown[0].picture.dots[8][3] == 4);    /* a Z: two corners, not a Y */

    scenario = "a button that comes many times has one picture";
    print("}}}}}}}}}}}}}}}}");
    CHECK(strcmp(written, "****************") == 0);

    scenario = "a new binding while the hint is there";
    port_bound_keys[BIND_CROSS] = SDL_SCANCODE_J;
    print("}");
    check_shown(0, ICONS_KEYBOARD, SDL_SCANCODE_J);

    scenario = "no mouse button: the key";
    g_port_mouse[MOUSE_ATTACK] = g_port_mouse[MOUSE_AIM] = MOUSE_NONE;
    port_bound_keys[BIND_L2] = SDL_SCANCODE_1;
    port_bound_keys[BIND_R2] = SDL_SCANCODE_2;
    print("[ \x12+\x14");
    CHECK(strcmp(written, "* *+*") == 0);
    check_shown(0, ICONS_KEYBOARD, SDL_SCANCODE_V);
    check_shown(1, ICONS_KEYBOARD, SDL_SCANCODE_1);
    check_shown(2, ICONS_KEYBOARD, SDL_SCANCODE_2);

    scenario = "the player's own button";
    play(XBOX, CONTROLS_MODERN);
    port_bound_pads[BIND_CROSS] = SDL_CONTROLLER_BUTTON_RIGHTSTICK;
    print("}");
    check_shown(0, ICONS_XBOX, SDL_CONTROLLER_BUTTON_RIGHTSTICK);

    scenario = "L2 and R2 apart again in the modern layout";
    port_bound_pads[BIND_L2] = LB;
    print("\x12+\x14");
    CHECK(strcmp(written, "*+*") == 0);
    check_shown(0, ICONS_XBOX, LB);
    check_shown(1, ICONS_XBOX, RT);

    scenario = "the option";
    play(PLAYSTATION, CONTROLS_CLASSIC);
    port_settings.buttonIcons = ICONS_SWITCH;
    print("}");
    check_shown(0, ICONS_SWITCH, SDL_CONTROLLER_BUTTON_A);
    port_settings.buttonIcons = ICONS_KEYBOARD;
    print("}");
    check_shown(0, ICONS_KEYBOARD, SDL_SCANCODE_SPACE);

    scenario = "five of the widest keys have room";
    play(KEYBOARD, CONTROLS_CLASSIC);
    port_bound_keys[BIND_UP] = SDL_SCANCODE_SPACE;
    port_bound_keys[BIND_DOWN] = SDL_SCANCODE_RSHIFT;
    port_bound_keys[BIND_LEFT] = SDL_SCANCODE_RETURN;
    port_bound_keys[BIND_RIGHT] = SDL_SCANCODE_PAUSE;
    port_bound_keys[BIND_CROSS] = SDL_SCANCODE_APPLICATION;
    print("^|<>}");
    check_shown(0, ICONS_KEYBOARD, SDL_SCANCODE_SPACE);
    check_shown(1, ICONS_KEYBOARD, SDL_SCANCODE_RSHIFT);
    check_shown(2, ICONS_KEYBOARD, SDL_SCANCODE_RETURN);
    check_shown(3, ICONS_KEYBOARD, SDL_SCANCODE_PAUSE);
    check_shown(4, ICONS_KEYBOARD, SDL_SCANCODE_APPLICATION);

    for (i = 0; i < 5; i++)
    {
        for (j = 0; j < 5; j++)
        {
            const FontPos *a = &fontPos[0x3A + i], *b = &fontPos[0x3A + j];

            CHECK((a->y != b->y) || (a->x >= b->x) || (a->x + a->w < b->x));     /* an empty column between them */
        }
    }
}

/* the sign of the prompt "skip" is a ring or a frame (skip_prompt.c) */
static void test_round(void)
{
    static const struct { const char *name; int type, code, round; } rows[] =
    {
        { "a key", KEYBOARD, SDL_CONTROLLER_BUTTON_A, 0 },
        { "A", XBOX, SDL_CONTROLLER_BUTTON_A, 1 }, { "Y", SWITCH, SDL_CONTROLLER_BUTTON_Y, 1 },
        { "the cross", PLAYSTATION, SDL_CONTROLLER_BUTTON_A, 1 }, { "Start", XBOX, SDL_CONTROLLER_BUTTON_START, 1 },
        { "no button", XBOX, SDL_CONTROLLER_BUTTON_INVALID, 1 }, { "a stick", XBOX, SDL_CONTROLLER_BUTTON_RIGHTSTICK, 0 },
        { "a bumper", PLAYSTATION, LB, 0 }, { "a trigger", XBOX, RT, 0 }
    };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        scenario = rows[i].name;
        play(rows[i].type, CONTROLS_CLASSIC);
        port_bound_keys[BIND_CROSS] = SDL_SCANCODE_A;
        port_bound_pads[BIND_CROSS] = rows[i].code;
        CHECK(port_button_is_round(BIND_CROSS) == rows[i].round);
    }
}

static void test_disc(void)
{
    static const char letters[] = "[]{}^|><\x11\x12\x13\x14\x15\x16";
    int i, x, y;

    for (i = 0; letters[i] != '\0'; i++)
    {
        int place = 0x3A + i, mirrored = (i == 5) || (i == 7);     /* the sheet has the other arrow's number there */

        scenario = "a PlayStation pad has the disc's pictures";
        play(PLAYSTATION, CONTROLS_CLASSIC);
        print((char[]){ letters[i], '\0' });
        CHECK(shown_count == 1);
        CHECK(mirrored || is_disc(&shown[0].picture, place));

        scenario = "the arrows of all pads are the disc's";
        play(XBOX, CONTROLS_CLASSIC);
        print((char[]){ letters[i], '\0' });
        CHECK(mirrored || (is_disc(&shown[0].picture, place) == ((i >= 4) && (i <= 7))));
    }

    scenario = "a PlayStation pad, modern: crouch is L2";
    play(PLAYSTATION, CONTROLS_MODERN);
    print("\x11");
    CHECK(is_disc(&shown[0].picture, 0x43));

    scenario = "a PlayStation pad keeps the word for Select";
    CHECK(strcmp(port_button_text("press select button"), "press select button") == 0);

    scenario = "but not when the player has another button for it";
    port_bound_pads[BIND_SELECT] = SDL_CONTROLLER_BUTTON_LEFTSTICK;
    print("press select button");
    CHECK(strcmp(written, "press *") == 0);
    check_shown(0, ICONS_PLAYSTATION, SDL_CONTROLLER_BUTTON_LEFTSTICK);

    scenario = "the arrows down and left are mirrored";
    disc[0x4D][0x30 / 4] = 0xF1F2;      /* the upper left corner of the arrow up */
    disc[0x59][0] = 0xF3F4;             /* the same of the arrow right */
    FONT_ReloadFont();
    print("|<");
    CHECK((shown[0].picture.width == 10) && (shown[0].picture.height == 12) && (shown[1].picture.width == 12) && (shown[1].picture.height == 11));
    CHECK((shown[1].picture.dots[0][11] == 4) && (shown[1].picture.dots[0][9] == 3));
    CHECK((shown[0].picture.dots[9][0] == 2) && (shown[0].picture.dots[9][2] == 1));

    scenario = "no other letter changes, and the palette of the disc stays";
    play(KEYBOARD, CONTROLS_CLASSIC);
    print("^|<>}");

    for (i = 0; i < 0x3A; i++)
    {
        CHECK(memcmp(&places[i], &fontPos[i], sizeof(places[i])) == 0);

        for (y = places[i].y; y < places[i].y + abs((signed char)places[i].h); y++)
        {
            for (x = places[i].x; x < places[i].x + abs((signed char)places[i].w); x++)
            {
                CHECK(((memory[y][x / 4] ^ disc[y][x / 4]) >> (x % 4 * 4) & 15) == 0);
            }
        }
    }

    CHECK(memcmp(memory[PALETTE], disc[PALETTE], sizeof(disc[PALETTE])) == 0);
    CHECK((memory[124][0] == YELLOW) && (memcmp(&memory[124][1], &disc[PALETTE][1], 15 * 2) == 0));
}

static void test_loads(void)
{
    int before;

    scenario = "a hint that stays loads its pictures one time";
    play(XBOX, CONTROLS_MODERN);
    print("} [");
    before = loads;
    print("} [");
    CHECK(loads == before);

    scenario = "a text with no button loads nothing";
    print("no button");
    CHECK((loads == before) && (strcmp(written, "no button") == 0));

    scenario = "the font comes back from the disc after a movie";
    FONT_ReloadFont();
    print("} [");
    check_shown(0, ICONS_XBOX, SDL_CONTROLLER_BUTTON_A);
    check_shown(1, ICONS_XBOX, SDL_CONTROLLER_BUTTON_X);

    scenario = "a text that is too long ends";
    print("}aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    CHECK(strlen(written) == 127);
}

/* one of each kind, dot by dot */
static void test_art(void)
{
    static const struct { const char *name; Button button; const char *rows; } drawings[] =
    {
        { "Y on an Xbox pad is yellow", { ICONS_XBOX, SDL_CONTROLLER_BUTTON_Y },
            "....1000001....|.10001...10001.|101..0...0..101|01...01.10...10|0....10101....0|" },
        { "on a Switch pad it is pale", { ICONS_SWITCH, SDL_CONTROLLER_BUTTON_Y },
            "....d44444d....|.d444d...d444d.|d4d..4...4..d4d|" },
        { "the left trigger", { ICONS_XBOX, LT },
            "..d444444444444|.d4d.........d4|d44.....44444.4|4d4......d4d..4|" },
        { "the key Q", { ICONS_KEYBOARD, SDL_SCANCODE_Q },
            "d444444444d|4d.......d4|4..d444d..4|4..4d.d4..4|4..4...4..4|4..4...4..4|4..4.4d4..4|4..4dd4d..4|4..d44d4..4|4d.......d4|a444444444a|.aaaaaaaaa.|" },
        { "a key with a letter that has no drawing: the name of its place", { ICONS_KEYBOARD, SDL_SCANCODE_LEFTBRACKET },
            "d444444444d|4d.......d4|4...44....4|4...4d....4|4...4.....4|" },
        { "a key with a sign that has no drawing: also its place", { ICONS_KEYBOARD, SDL_SCANCODE_1 },
            "d444444444d|4d.......d4|4....d4...4|4...d44...4|4...4d4...4|4.....4...4|" },
        { "the arrow up", { ICONS_KEYBOARD, SDL_SCANCODE_UP },
            "d44444444444d|4d.........d4|4....d4d....4|4...d444d...4|4..d4d4d4d..4|4..4d.4.d4..4|4.....4.....4|" },
        { "the left mouse button", { ICONS_KEYBOARD, CODE_MOUSE + MOUSE_LEFT },
            ".d4444444d.|d4eee4d.d4d|4eeee4...d4|4eeee4....4|" },
    };
    static const char digits[] = "0123456789abcde.";
    char text[PICTURE_HEIGHT * (PICTURE_WIDTH + 1) + 1];
    ButtonPicture p, other;
    int i, x, y, n;

    for (i = 0; i < COUNT(drawings); i++)
    {
        scenario = drawings[i].name;
        port_button_draw(&p, drawings[i].button);

        for (n = y = 0; y < p.height; y++)
        {
            for (x = 0; x < p.width; x++)
            {
                text[n++] = digits[p.dots[y][x]];
            }

            text[n++] = '|';
        }

        text[n] = '\0';

        if (strncmp(text, drawings[i].rows, strlen(drawings[i].rows)) != 0)
        {
            fprintf(stderr, "%s\n%s\n", scenario, text);
            abort();
        }
    }

    scenario = "both keys for enter have the same name";
    port_button_draw(&p, (Button){ ICONS_KEYBOARD, SDL_SCANCODE_RETURN });
    port_button_draw(&other, (Button){ ICONS_KEYBOARD, SDL_SCANCODE_KP_ENTER });
    CHECK(same(&p, &other));

    scenario = "each button of a pad and each key has a picture of its own size";

    for (i = 1; i < SDL_NUM_SCANCODES; i++)
    {
        port_button_draw(&p, (Button){ ICONS_KEYBOARD, i });
        CHECK((p.width >= 11) && (p.width <= 30) && (p.height == 12));
    }

    for (i = -1; i < SDL_CONTROLLER_BUTTON_MAX; i++)
    {
        for (x = ICONS_PLAYSTATION; x < ICONS_KEYBOARD; x++)
        {
            port_button_draw(&p, (Button){ x, i });
            CHECK((p.width >= 9) && (p.width <= 15) && (p.height == 11));
        }
    }
}

int main(void)
{
    start_font();
    test_art();
    test_choice();
    test_bindings();
    test_loads();
    test_round();
    test_disc();
    puts("PASS button_icons " VARIANT);

    return 0;
}
