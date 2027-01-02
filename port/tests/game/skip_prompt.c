/*
 * The prompt "skip" at the top of a scene (skip_prompt.c), with the game's letters (FONT.c) and
 * small_text.c: when it comes, how long it stays, when it must not be there, and the sign that
 * fills while the button is held. The test reads the polygons and the letters that come out.
 * The press counter has its test in control_settings.c, the pictures of the buttons in
 * button_icons.c, and the time of the hold in cutscene_skip.c.
 */
#include <SDL.h>

#include "common.h"
#include "Game/EVENT.h"
#include "Game/FONT.h"
#include "Game/GAMELOOP.h"
#include "Game/SAVEINFO.h"
#include "../common/check.h"

#include "button_icons.h"
#include "language.h"
#include "port/textures.h"
#include "skip_prompt.h"

#include <stdlib.h>
#include <string.h>

enum { PLACE = 9, BAR = 30, LETTERS = 12 };     /* the upper bar of a scene ends at 30 */
enum { CROSS_PICTURE = 0x3A, KEY = 28, DISC = 12, XBOX = 15 };      /* in the font, and the widths of a key, and of two pads' buttons */

extern FontPos fontPos[];

GlobalSaveTracker *GlobalSave;
GameTracker gameTrackerX;
extern int g_port_presses;

static PrimPool pool;
static unsigned long *table[2];
static Uint32 now = 5000;
static int step = 33;           /* ms in a picture */
static long hint = -1;
static int ring = 1, textures;
static char *word = "skip";
static int height, box;         /* of the last picture */
static struct { int x0, y0, x1, y1; } back;

typedef struct { int area, x0, y0, x1, y1; } Sign;       /* the area is in units */
static Sign bright, dull;

Uint32 __wrap_SDL_GetTicks(void) { return now; }
long HINT_GetCurrentHint() { return hint; }
char *port_text(int id) { CHECK(id == TEXT_SKIP); return word; }
const char *port_button_text(const char *text) { CHECK(strcmp(text, "}") == 0); return "["; }
int port_button_is_round(int bind) { CHECK(bind == BIND_CROSS); return ring; }
unsigned short port_button_clut(long place) { (void)place; return 0; }
void port_button_font(void) { }
void port_osd_draw(void) { }

/* white, with a round line that touches no edge */
void __wrap_PsyX_PortSetExtTexture(int slot, const unsigned char *rgba, int width, int lines)
{
    int i;

    CHECK((slot == 34) && (width == 96) && (lines == 100));

    for (i = 0; i < width * lines; i++)
    {
        CHECK((rgba[i * 4] & rgba[i * 4 + 1] & rgba[i * 4 + 2]) == 255);
        CHECK((rgba[i * 4 + 3] == 0) || ((i % width > 0) && (i % width < width - 1) && (i / width > 1) && (i / width < lines - 2)));
    }

#define ALPHA(x, y) rgba[((y) * width + (x)) * 4 + 3]
    CHECK((ALPHA(48, 50) == 0) && (ALPHA(48, 8) == 255) && (ALPHA(48, 91) == 255) && (ALPHA(7, 50) == 255) && (ALPHA(88, 50) == 255));
    CHECK((ALPHA(48, 20) == 0) && (ALPHA(67, 50) == 0) && (ALPHA(76, 20) == 255));     /* inside it, and on the slope */
    textures++;
}

/* the box behind the sign and the letters */
void DRAW_TranslucentQuad(short x0, short y0, short x1, short y1, short x2, short y2, short x3, short y3, short r, short g, short b, short abr, PrimPool *primPool, unsigned long **ot)
{
    CHECK((primPool == &pool) && (ot == &table[1]) && (r + g + b + abr == 0));
    CHECK((MIN(x0, x2) >= 0) && (MAX(x1, x3) <= 512) && (MAX(y1, y3) < BAR));
    back.x0 = box ? MIN(back.x0, MIN(x0, x2)) : MIN(x0, x2);
    back.x1 = box ? MAX(back.x1, MAX(x1, x3)) : MAX(x1, x3);
    back.y0 = MIN(MIN(y0, y1), MIN(y2, y3));
    back.y1 = MAX(MAX(y0, y1), MAX(y2, y3));
    box++;
}

static void add(Sign *s, const short *at, int stride, int corners)
{
    int i, k;

    for (i = 0; i < corners; i++)
    {
        int x = at[i * stride], y = at[i * stride + 1];

        s->x0 = MIN(s->x0, x), s->x1 = MAX(s->x1, x), s->y0 = MIN(s->y0, y), s->y1 = MAX(s->y1, y);
    }

    for (k = 0; k < corners - 2; k++)
    {
        const short *a = &at[k * stride], *b = a + stride, *c = b + stride;

        s->area += abs((b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]));       /* twice */
    }
}

/* the sign: the bright polygons come before the dull ones, which puts them in front */
static void read_sign(void)
{
    const unsigned long *at = pool.prim;
    int i;

    bright = dull = (Sign){ 0, 999, 999, -999, -999 };

    while (at < pool.nextPrim)
    {
        const POLY_FT4 *p = (const POLY_FT4 *)at;
        int lit = p->r0 > 90;
        Sign *s = lit ? &bright : &dull;

        CHECK(!lit || (dull.area == 0));

        if (p->code == 0x28)
        {
            CHECK(!ring);
            add(s, &p->x0, 2, 4);
        }
        else
        {
            const short *x = &p->x0;
            const unsigned char *u = &p->u0;
            int stride = (const short *)&p->x1 - x, left = (x[stride] - 16), top = (x[stride + 1] - 10);

            CHECK(ring && (p->code == 0x2E) && (p->clut != 0) && (port_page_slot(p->tpage) == 34) && (p->tpage & 0x4000));

            /* each corner shows the dot of its own place */
            for (i = 0; i < 4; i++)
            {
                CHECK((u[i * stride * 2] == (x[i * stride] - left) * 3) && (u[i * stride * 2 + 1] == (x[i * stride + 1] - top) * 5));
            }

            add(s, x, stride, 4);
        }

        at += getlen(p) + 1;
    }

    bright.area /= 2;
    dull.area /= 2;
}

/* the letters, and that nothing touches or leaves the bar */
static void read_picture(void)
{
    const FontChar *c = fontTracker.font_buffer;
    int wide = abs((signed char)fontPos[CROSS_PICTURE].w), last = fontTracker.font_buffIndex - 1, end;

    CHECK((c[0].c == '[') && (c[1].c == word[0]) && (c[last].c == word[strlen(word) - 1]));
    height = c[0].y;
    CHECK((c[1].y == height) && (height <= PLACE));
    end = c[last].x + FONT_CharSpacing(c[last].c, 8);

    /* the whole is in the middle, with the box round it */
    CHECK(abs(dull.x0 + end - 512) <= 2);
    CHECK((back.x0 <= dull.x0 - 5) && (back.x1 >= end + 4) && (back.y0 < dull.y0) && (back.y1 > dull.y1));

    /* the sign is round the button, and the word is beside it, as far as from another word */
    CHECK((abs(dull.x0 + dull.x1 - 2 * c[0].x - wide) <= 1) && (dull.x0 < c[0].x - 1) && (dull.x1 > c[0].x + wide + 1) && (c[1].x == dull.x1 + 9));
    CHECK((dull.y0 < height - 1) && (dull.y1 > height + LETTERS + 1) && (dull.y1 < BAR));
}

/* held: for how many ms */
static void picture(int scene, int held)
{
    pool.nextPrim = pool.prim;
    pool.lastPrim = pool.prim + COUNT(pool.prim);
    fontTracker.font_buffIndex = box = 0;
    port_skip_prompt_draw(scene, held);
    CHECK((box == 0) == (pool.nextPrim == pool.prim) && ((box == 0) == (fontTracker.font_buffIndex == 0)));
    read_sign();

    if (box != 0)
    {
        read_picture();
    }
}

/* the pictures of `ms` of a scene that have the prompt */
static int play(int ms, int scene, int held)
{
    int count = 0, end = now + ms;

    while ((int)now < end)
    {
        now += step;
        picture(scene, held);
        count += box != 0;
    }

    return count;
}

/* `ms` in which each picture has it, or none of them */
static int all(int ms, int held) { return play(ms, 1, held) >= ms / step; }
static int none(int ms, int held) { return play(ms, 1, held) == 0; }

static void test_time(void)
{
    int last;

    scenario = "no key, no prompt";
    play(100, 0, 0);
    CHECK(none(5000, 0));

    scenario = "a key: it slides in from above";
    g_port_presses++;
    CHECK(play(step, 1, 0) == 1);
    CHECK(height < 0);

    for (last = height; height < PLACE; last = height)
    {
        CHECK((play(step, 1, 0) == 1) && (height > last));
    }

    scenario = "it stays for 3 seconds, and slides out";
    CHECK(all(2500, 0) && (height == PLACE));
    play(700, 1, 0);
    CHECK(none(3000, 0));

    scenario = "a second key starts the 3 seconds again";
    g_port_presses++;
    play(2000, 1, 0);
    g_port_presses++;
    CHECK(all(2800, 0) && (height == PLACE));
    play(700, 1, 0);
    CHECK(none(1000, 0));

    scenario = "the button itself: in its place at once, and it stays while it is held";
    CHECK((play(step, 1, 1) == 1) && (height == PLACE));
    CHECK(all(6000, 500) && (height == PLACE));
    CHECK(all(2500, 0));
    play(1000, 1, 0);

    scenario = "a button that he holds from before the scene";
    play(100, 0, 0);
    CHECK((play(step, 1, 1) == 1) && (height == PLACE));
    play(100, 0, 0);

    scenario = "the button while it slides out";
    g_port_presses++;
    play(3000 + 200, 1, 0);
    CHECK((height < PLACE) && (play(step, 1, 1) == 1) && (height == PLACE));
    play(100, 0, 0);
}

/* part: of the hold in 1000, 0 if it is not held. The dull sign is always whole */
static void sign_at(int part)
{
    now += step;
    picture(1, part);
    CHECK((box != 0) && (dull.area > 0) && (bright.area <= dull.area));
}

static void test_ring(int width)
{
    int part, area = 0;

    scenario = "the ring";
    ring = 1;
    fontPos[CROSS_PICTURE].w = width;
    play(100, 0, 0);
    sign_at(1);
    CHECK((dull.area == 32 * 20) && (bright.area == 0));

    scenario = "the ring fills clockwise from the top";
    sign_at(125);
    CHECK((bright.area == 80) && (bright.x1 == dull.x1) && (bright.x0 == dull.x0 + 16) && (bright.y0 == dull.y0) && (bright.y1 == dull.y0 + 10));
    sign_at(250);
    CHECK((bright.area == 160) && (bright.x0 == dull.x0 + 16) && (bright.y1 == dull.y0 + 10));
    sign_at(500);
    CHECK((bright.area == 320) && (bright.x0 == dull.x0 + 16) && (bright.y1 == dull.y1));
    sign_at(750);
    CHECK((bright.area == 480) && (bright.x0 == dull.x0));
    sign_at(1000);
    CHECK(bright.area == dull.area);
    sign_at(1030);
    CHECK(bright.area == dull.area);

    for (part = 1; part <= 1000; part += 9, area = bright.area)
    {
        sign_at(part);
        CHECK((bright.area >= area) && (bright.area <= area + 20));
    }
}

static void test_frame(void)
{
    enum { AROUND = 2 * (36 + 32), HALF = 18 };        /* one unit high, or two wide. The sides have 16 */

    scenario = "the frame of a key";
    ring = 0;
    fontPos[CROSS_PICTURE].w = KEY;
    play(100, 0, 0);
    sign_at(1);
    CHECK((dull.x1 - dull.x0 == KEY + 8) && (dull.y1 - dull.y0 == 16) && (dull.area == AROUND) && (bright.area <= 1));

    scenario = "the frame fills clockwise from the top";
    sign_at(100);
    CHECK((bright.x0 == dull.x0 + HALF) && (bright.x1 < dull.x1) && (bright.y1 == dull.y0 + 1) && (bright.area > 10));
    sign_at(300);
    CHECK((bright.x0 == dull.x0 + HALF) && (bright.x1 == dull.x1) && (bright.y1 < dull.y1) && (bright.y1 > dull.y0 + 1));
    sign_at(500);
    CHECK((bright.area == AROUND / 2) && (bright.x0 == dull.x0 + HALF) && (bright.y1 == dull.y1));
    sign_at(700);
    CHECK((bright.area > AROUND / 2) && (bright.area < AROUND * 3 / 4 + 3) && (bright.x0 == dull.x0));
    sign_at(1000);
    CHECK(bright.area == AROUND);
}

/* the player lets go */
static void test_back(void)
{
    int area, whole, last;

    scenario = "it runs back in 200 ms";
    ring = 1;
    play(100, 0, 0);
    sign_at(900);
    whole = last = bright.area;

    for (area = step; area < 200; area += step)
    {
        sign_at(0);
        CHECK((bright.area < last) && (abs(bright.area - whole * (200 - area) / 200) <= 30));
        last = bright.area;
    }

    sign_at(0);
    CHECK((bright.area == 0) && (height == PLACE));

    scenario = "he holds it again, while it runs back";
    sign_at(900);
    sign_at(0);
    sign_at(100);
    CHECK((bright.area > 0) && (bright.area < 80));

    scenario = "the end of the scene empties it";
    sign_at(900);
    play(step, 0, 0);
    g_port_presses++;
    sign_at(0);
    CHECK(bright.area == 0);
    play(100, 0, 0);
}

static void test_widest(void)
{
    scenario = "the longest word of the five languages";
    word = "Bberspringen";
    play(step, 1, 500);
    word = "skip";
    play(100, 0, 0);
}

static void test_places(void)
{
    scenario = "a key in play, and then a scene";
    g_port_presses++;
    CHECK((play(100, 0, 0) == 0) && none(1000, 0));

    scenario = "the end of the scene takes it away, also for the next one";
    g_port_presses++;
    CHECK(play(1000, 1, 0) > 0);
    CHECK((play(step, 0, 0) == 0) && none(1000, 0));

    scenario = "a hint that still fades has the same places in the font";
    hint = 44;
    g_port_presses++;
    CHECK(none(1000, 0));
    hint = -1;
    CHECK(all(1000, 0));

    scenario = "a hint behind the bars, which only the July game draws";
    hint = 44;
    GlobalSave->flags = 0x1;
    g_port_presses++;
#ifdef VERSION_RETAIL
    CHECK(all(1000, 0) && (height == PLACE));
#else
    CHECK(none(1000, 0));
#endif
    hint = -1;
    GlobalSave->flags = 0;
    play(100, 0, 0);
}

int main(void)
{
    static GlobalSaveTracker save;

    GlobalSave = &save;
    gameTrackerX.primPool = &pool;
    gameTrackerX.drawOT = table;
    test_time();
    test_places();
    test_ring(XBOX);
    test_ring(DISC);
    test_frame();
    test_back();
    test_widest();
    step = 16;      /* 60 FPS */
    test_time();
    test_back();
    CHECK(textures == 1);

    return 0;
}
