/*
 * The button that skips, and "skip", at the top of a scene that the player can skip. It slides in
 * when the player presses any key, and is in its place at once when that is the button itself.
 * A sign around the button fills while it is held: a ring, or a frame if the button has corners.
 * The black bars of a scene hide the box behind it.
 *
 *  - port_skip_prompt_draw draws it. Called from GAMELOOP_DisplayFrame (cutscene_hooks.c),
 *    which knows the scene and the button.
 *
 * port/psycross/psyx_port.cpp counts the new presses. The ring is a texture of the port's own.
 */
#include <SDL.h>

#include "common.h"
#include "Game/EVENT.h"
#include "Game/FONT.h"
#include "Game/SAVEINFO.h"
#include "Game/MENU/MENU.h"
#include "port/textures.h"

#include "button_icons.h"
#include "language.h"
#include "skip_prompt.h"
#include "small_text.h"

#include <math.h>

/* port/psycross/psyx_port.cpp */
extern int g_port_presses;
void PsyX_PortSetExtTexture(int slot, const unsigned char *rgba, int width, int height);

enum
{
    STAY_MS = 3000,         /* after the last press */
    SLIDE_MS = 333,
    BACK_MS = 200,          /* until the sign is empty, when the player lets go */
    TOP = 9,                /* in the middle of the upper bar, which ends at 30 */
    WAY = 27,               /* from above the screen, with the box */
    SPACE = 9               /* between the sign and the word, as between two words */
};

#define WIDE            1.6f    /* a square is so much wider than high in the screen's units */

/* The ring's picture has whole dots for each unit, so that a cut at a whole unit is exact */
enum
{
    RING_X = 16,            /* from its middle to its edge */
    RING_Y = 10,
    DOTS_X = 3,             /* in a unit */
    DOTS_Y = 5,
    RING_WIDTH = 2 * RING_X * DOTS_X,
    RING_HEIGHT = 2 * RING_Y * DOTS_Y
};

#define RING_RADIUS     8.4f    /* of the middle of the line */
#define RING_HALF       1.1f    /* of the line's width */

static const SmallColour bright = { 208, 216, 248 }, dull = { 60, 63, 82 };

/* A hint and the prompt put their buttons in the same places of the font (button_icons.c).
 * Behind the bars, the retail game keeps a hint but does not draw it. The July game draws it. */
static int hint_is_drawn(void)
{
#ifdef VERSION_RETAIL
    if (GlobalSave->flags & 0x1)
    {
        return 0;
    }
#endif

    return HINT_GetCurrentHint() != -1;
}

static void make_ring(void)
{
    static unsigned char rgba[RING_HEIGHT][RING_WIDTH][4];
    int x, y;

    for (y = 0; y < RING_HEIGHT; y++)
    {
        for (x = 0; x < RING_WIDTH; x++)
        {
            float across = ((x + 0.5f) / DOTS_X - RING_X) / WIDE, down = (y + 0.5f) / DOTS_Y - RING_Y;
            float inside = RING_HALF - fabsf(hypotf(across, down) - RING_RADIUS);

            rgba[y][x][0] = rgba[y][x][1] = rgba[y][x][2] = 255;
            rgba[y][x][3] = (unsigned char)(255 * MAX(0.0f, MIN(0.5f + inside * DOTS_Y, 1.0f)));
        }
    }

    PsyX_PortSetExtTexture(PORT_PICTURE_SLOT + PORT_PICTURES_SKIP, &rgba[0][0][0], RING_WIDTH, RING_HEIGHT);
}

/* where the ring's picture ends at this part of a turn, clockwise from the top */
static void edge(float turn, int *x, int *y)
{
    float angle = turn * 6.2831853f, across = sinf(angle), up = cosf(angle), longest = MAX(fabsf(across), fabsf(up));

    *x = nearest(across / longest * RING_X);
    *y = nearest(-up / longest * RING_Y);
}

/* in four quarters. The last one is cut: two triangles, from the middle to the picture's corner and to the cut */
static void draw_ring(int x, int y, float part, SmallColour c)
{
    SmallColour half = { c.r / 2, c.g / 2, c.b / 2 };       /* 128 leaves the white picture as it is */
    int i, k;

    for (i = 0; (i < 4) && (part > i / 4.0f); i++)
    {
        float end = MIN(part, (i + 1) / 4.0f);
        POLY_FT4 *poly = port_small_texture(0, 0, 0, 0, half);
        int px[4] = { 0 }, py[4] = { 0 };

        if (poly == NULL)
        {
            return;
        }

        edge(i / 4.0f, &px[0], &py[0]);
        edge(MIN(end, (i + 0.5f) / 4), &px[2], &py[2]);
        edge(end, &px[3], &py[3]);
        setXY4(poly, x + px[0], y + py[0], x, y, x + px[2], y + py[2], x + px[3], y + py[3]);

        for (k = 0; k < 4; k++)
        {
            px[k] = (px[k] + RING_X) * DOTS_X;
            py[k] = (py[k] + RING_Y) * DOTS_Y;
        }

        setUV4(poly, px[0], py[0], px[1], py[1], px[2], py[2], px[3], py[3]);
        setSemiTrans(poly, 1);
        poly->clut = 1;                                     /* its alpha counts (mist.c) */
        poly->tpage = (unsigned short)(PORT_PAGE_OUTSIDE | PORT_PAGE_PICTURES | PORT_PICTURES_SKIP | 0x4000 | (2 << 7));
    }
}

/* five bars, clockwise from the middle of the upper side */
static void draw_frame(int x0, int y0, int x1, int y1, float part, SmallColour c)
{
    const int middle = (x0 + x1) / 2;
    const struct { int x0, y0, x1, y1; } bars[] =       /* each from its start to its end */
    {
        { middle, y0, x1, y0 + 1 }, { x1, y0, x1 - 2, y1 }, { x1, y1, x0, y1 - 1 }, { x0, y1, x0 + 2, y0 }, { x0, y0, middle, y0 + 1 }
    };
    float way = part * 2 * ((x1 - x0) / WIDE + y1 - y0);
    int i;

    for (i = 0; (i < 5) && (way > 0); i++)
    {
        int across = bars[i].x1 - bars[i].x0, down = bars[i].y1 - bars[i].y0, upright = i & 1;
        float length = upright ? abs(down) : abs(across) / WIDE, share = MIN(way / length, 1.0f);

        port_small_block(SMALL_FRONT, bars[i].x0, bars[i].y0, bars[i].x0 + (upright ? across : across * share), bars[i].y0 + (upright ? down * share : down), c);
        way -= length;
    }
}

/* y: the top of the letters. part: of the hold */
static void draw_prompt(int y, float part)
{
    const char *button = port_button_text("}");
    char *word = port_text(TEXT_SKIP);
    int ring = port_button_is_round(BIND_CROSS), wide = FONT_CharSpacing(button[0], 8) - 1;
    int sign = ring ? 2 * RING_X : wide + 8;
    int width = sign + SPACE + FONT_GetStringWidth(word), x = 256 - width / 2;

    FONT_SetCursor(x + (sign - wide + 1) / 2, y);
    FONT_Print2(button);
    FONT_SetCursor(x + sign + SPACE, y);
    FONT_Print2(word);

    /* what comes first is in front */
    if (ring)
    {
        draw_ring(x + RING_X, y + 6, part, bright);
        draw_ring(x + RING_X, y + 6, 1, dull);
    }
    else
    {
        draw_frame(x, y - 2, x + sign, y + 14, part, bright);
        draw_frame(x, y - 2, x + sign, y + 14, 1, dull);
    }

    port_small_box(width, y - 5, y + 17);
}

void port_skip_prompt_draw(int scene, int held)
{
    static int presses;     /* that were seen */
    static int stay;        /* ms until it leaves */
    static int slide;       /* 0: not there, SLIDE_MS: in its place */
    static int hold, back;  /* the last hold, and what is left of BACK_MS after it */
    static int made;
    static Uint32 before;
    Uint32 now = SDL_GetTicks();
    int passed = now - before;
    int pressed = (g_port_presses != presses);

    before = now;
    presses = g_port_presses;

    if (!scene)
    {
        stay = slide = back = 0;
        return;
    }

    if (held)
    {
        stay = STAY_MS;
        slide = SLIDE_MS;
        hold = held;
        back = BACK_MS;
    }
    else
    {
        stay = pressed ? STAY_MS : MAX(stay - passed, 0);
        slide = (stay > 0) ? MIN(slide + passed, SLIDE_MS) : MAX(slide - passed, 0);
        back = MAX(back - passed, 0);
    }

    if ((slide == 0) || hint_is_drawn())
    {
        return;
    }

    if (!made)
    {
        make_ring();
        made = 1;
    }

    draw_prompt(TOP - WAY + slide * WAY / SLIDE_MS, (float)hold * back / (SKIP_HOLD_MS * BACK_MS));
}
