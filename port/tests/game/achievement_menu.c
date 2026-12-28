/*
 * The list of the port's achievements in the menus (achievement_menu.c), with the game's
 * menus (MENU.c, MENUDEFS.c, MENUUTIL.c) and letters (FONT.c). The keys go in as the pad's
 * commands, and the test reads the polygons that come out: the letters, the pictures and
 * the lines.
 */
#include "common.h"
#include "achievement_list.h"
#include "achievement_menu.h"
#include "Game/FONT.h"
#include "Game/GAMELOOP.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUDEFS.h"
#include "../common/achievement_start.h"

enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, TRIANGLE = 0x10, CROSS = 0x80 };
enum { MAIN = 4, PAUSED = 6, SCREEN = 8 };
enum { BRIGHT = 128, HEADING = 102, DULL = 79, GOLD = 160, ANY = -1 };     /* the chosen row is bright */

extern FontPos fontPos[];
extern char charMap[][3];
extern unsigned char fontTransTable[128];

int main_menu(void *gt, int index);

GameTracker gameTrackerX;

/* menu_push copies the format of the menu before, which the first one does not have */
static struct { char before[sizeof(menu_stack_t)]; menu_t menu; } menus;
static PrimPool pool;
static unsigned long *table[4];
static long command[2][5];
static int sounds, boxes, redraws;
static language_t language;

void port_osd_draw(void) { }
unsigned long SndPlay(unsigned int sample) { (void)sample; return ++sounds; }
void MENUFACE_ChangeStateRandomly(int index) { (void)index; }
void GAMEPAD_DisplayControllerStatus(int ypos) { (void)ypos; }
void GAMELOOP_Set_Pause_Redraw(void) { redraws++; }
language_t localstr_get_language(void) { return language; }

char *localstr_get(localstr_t id)
{
    switch (id)
    {
    case LOCALSTR_start_game: return "start game";
    case LOCALSTR_options: return "options";
    case LOCALSTR_paused: return "paused";
    case LOCALSTR_resume_game: return "resume";
    case LOCALSTR_save_game: return "save game";
    case LOCALSTR_quit_game: return "quit game";
    case LOCALSTR_done: return "done";
    default: return ".";
    }
}

/* the pause's box */
void DRAW_TranslucentQuad(short x0, short y0, short x1, short y1, short x2, short y2, short x3, short y3, short r, short g, short b, short abr, PrimPool *primPool, unsigned long **ot)
{
    short x[4] = { x0, x1, x2, x3 }, y[4] = { y0, y1, y2, y3 };
    int i;

    (void)r, (void)g, (void)b, (void)abr;
    CHECK((primPool == &pool) && (ot == &table[1]));

    for (i = 0; i < 4; i++)
    {
        CHECK((x[i] >= 78) && (x[i] <= 434) && (y[i] >= 22) && (y[i] <= 218));
    }

    boxes++;
}

/* --- one frame, and what it draws --- */

typedef struct { int part, x0, y0, x1, y1, bright; } Letter;

static Letter letter[1000];
static struct { int x0, y0, x1, y1, u, v, bright; } picture[20];
static struct { int x0, y0, x1, y1; } block[20];
static int letters, pictures, blocks;

static void read_polygons(void)
{
    const unsigned long *at = pool.prim;

    letters = pictures = blocks = 0;

    while (at < pool.nextPrim)
    {
        const POLY_FT4 *p = (const POLY_FT4 *)at;

        if (p->code == 0x28)
        {
            const POLY_F4 *f = (const POLY_F4 *)at;

            block[blocks].x0 = f->x0, block[blocks].y0 = f->y0, block[blocks].x1 = f->x3, block[blocks++].y1 = f->y3;
        }
        else if (p->tpage & 0x8000)
        {
            CHECK((p->code == 0x2E) && (p->tpage & 0x0800) && (p->clut != 0));
            picture[pictures].x0 = p->x0, picture[pictures].y0 = p->y0, picture[pictures].x1 = p->x3, picture[pictures].y1 = p->y3;
            CHECK((p->u3 - p->u0 == 32) && (p->v3 - p->v0 == 32));
            picture[pictures].u = p->u0, picture[pictures].v = p->v0, picture[pictures++].bright = p->r0;
        }
        else
        {
            int part = 0;

            CHECK(p->code == 0x2C);

            while ((abs((signed char)fontPos[part].x) != p->u0) || (abs((signed char)fontPos[part].y) != p->v0))
            {
                part++;
            }

            letter[letters++] = (Letter){ part, p->x0, p->y0, p->x3, p->y3, p->r0 };
        }

        at += getlen(p) + 1;
    }

    CHECK(at == pool.nextPrim);
}

/* the game's order: the menu, with the keys that go down in this frame and those that are down */
static void frame(int pressed, int down)
{
    pool.nextPrim = pool.prim;
    pool.lastPrim = pool.prim + COUNT(pool.prim);
    fontTracker.font_buffIndex = 0;
    gameTrackerX.controlCommand[0][1] = pressed;
    gameTrackerX.controlCommand[0][0] = down;
    gameTrackerX.vblCount++;
    boxes = 0;
    menu_process(&menus.menu);
    CHECK((menus.menu.nitems <= COUNT(menus.menu.items)) && (menus.menu.nbytes <= (int)sizeof(menus.menu.bytes)) && (menus.menu.nmenus <= COUNT(menus.menu.stack)));
}

static void press(int key)
{
    frame(key, key);
    frame(0, 0);
}

/* Where is this text in the picture, with letters of this brightness? 0: nowhere, 2: it is the
 * last one that was drawn. It compares the places in the font's texture, as 0 and o have the
 * same one */
static int shows(const char *text, int bright)
{
    const FontPos *part[200], *drawn[COUNT(letter)];
    int count = 0, all = 0, i, k;

    for (; *text != '\0'; text++)
    {
        const char *map = charMap[fontTransTable[tolower(*text)]];

        for (i = 0; (*text != ' ') && (i < 3); i++)
        {
            if ((signed char)map[i] >= 0)
            {
                part[count++] = &fontPos[(int)map[i]];
            }
        }
    }

    for (i = 0; i < letters; i++)
    {
        if ((bright == ANY) || (letter[i].bright == bright))
        {
            drawn[all++] = &fontPos[letter[i].part];
        }
    }

    for (i = 0; i + count <= all; i++)
    {
        for (k = 0; (k < count) && (drawn[i + k]->x == part[k]->x) && (drawn[i + k]->y == part[k]->y); k++)
        {
        }

        if (k == count)
        {
            return (i + count == all) ? 2 : 1;
        }
    }

    return 0;
}

/* a frame of the game: what comes before its drawing, then the HUD */
static int hides_hud(void)
{
    port_achievement_menu_before_draw();

    return port_achievement_menu_hides_hud();
}

static menu_fn_t *top(void) { return menus.menu.stack[menus.menu.nmenus - 1].fn; }

static void begin(int mode)
{
    fontTracker.font_tpage = 5;
    gameTrackerX.primPool = &pool;
    gameTrackerX.drawOT = table;
    gameTrackerX.menu = &menus.menu;
    gameTrackerX.gameMode = mode;
    menu_initialize(&menus.menu, &gameTrackerX);
    menu_set(&menus.menu, menudefs_main_menu);

    if (mode == PAUSED)
    {
        menu_set(&menus.menu, menudefs_pause_menu);
    }
    else
    {
        menu_pop(&menus.menu);            /* as flashStart, when the title is over */
        menu_push(&menus.menu, main_menu);
    }

    frame(0, 0);
}

/* with the keys, from the entry in the menu */
static void open_list(int mode)
{
    int i;

    begin(mode);

    for (i = 0; i < ((mode == PAUSED) ? 3 : 2); i++)
    {
        press(DOWN);
    }

    press(CROSS);
    CHECK(top() == port_achievement_menu);
    read_polygons();
}

static void go_to(int row)
{
    int i;

    for (i = 0; i < row; i++)
    {
        press(DOWN);
    }

    read_polygons();
}

/* --- the entry --- */

static void check_items(const char *const *text, int count)
{
    int i;

    CHECK(menus.menu.nitems == count);

    for (i = 0; i < count; i++)
    {
        CHECK(strcmp(menus.menu.items[i].text, text[i]) == 0);
    }
}

/* in the menu before, at the entry, with one sound */
static void check_back(int mode, int depth, int heard)
{
    CHECK((menus.menu.nmenus == depth) && (menus.menu.stack[depth - 1].index == ((mode == PAUSED) ? 4 : 2)) && (sounds == heard));
}

static void entry(int mode)
{
    static const char *const in_main[] = { "start game", "options", "achievements" };
    static const char *const in_pause[] = { "paused", "resume", "save game", "options", "achievements", "quit game" };
    int before, depth;

    begin(mode);
    check_items((mode == PAUSED) ? in_pause : in_main, (mode == PAUSED) ? COUNT(in_pause) : COUNT(in_main));
    depth = menus.menu.nmenus;
    open_list(mode);
    CHECK(menus.menu.nmenus == depth + 1);
    CHECK((boxes > 0) == (mode == PAUSED));             /* the frame of the main menu stays as it is */
    before = sounds;
    press(CROSS);                                       /* there is nothing to choose */
    CHECK((top() == port_achievement_menu) && (sounds == before));
    press(TRIANGLE);
    check_back(mode, depth, before + 1);
    press(CROSS);
    press(UP);
    before = sounds;
    press(CROSS);                                       /* on "done" */
    check_back(mode, depth, before + 1);
    press(CROSS);
    press(UP);
    before = sounds;
    press(TRIANGLE);
    check_back(mode, depth, before + 1);

    if (mode == PAUSED)
    {
        gameTrackerX.streamFlags = 0x4;                 /* the pause of a place without a menu */
        frame(0, 0);
        CHECK(menus.menu.nitems == 2);
    }
}

/* --- the keys --- */

/* the rows that a new game hides, by their IDs in the file */
static const char hidden_rows[] = "melchiah\nkain\nzephon\ntomb\nguard\nrahab\ndumah\nend\nstronghold\nu_turel\nu_priestess\nu_order\nu_spirit\nu_glyphs\nu_agony\n";

static int is_chosen(int row)
{
    read_polygons();

    return shows(port_achievement_list_row(row).title, BRIGHT);
}

/* "Done" is one word of its own, in the middle below the rows. It is bright with a back when it
 * is chosen, and then no row is. Else it is dull */
static void check_done(int mode, int lit)
{
    const int middle = (mode == PAUSED) ? 257 : 133, below = (mode == PAUSED) ? 190 : 184, right = (mode == PAUSED) ? 303 : 216;
    int i, word = 0, bright = 0, x0 = 512, x1 = 0;

    read_polygons();

    for (i = 0; i < letters; i++)
    {
        const Letter *l = &letter[i];

        bright += (l->bright == BRIGHT);

        if ((l->y0 > below) && (l->x1 < right))
        {
            CHECK(l->bright == (lit ? BRIGHT : DULL));
            word++;
            x0 = (l->x0 < x0) ? l->x0 : x0;
            x1 = (l->x1 > x1) ? l->x1 : x1;
        }
    }

    CHECK((word == 4) && shows("done", lit ? BRIGHT : DULL) && (abs((x0 + x1) / 2 - middle) <= 2));
    CHECK((menus.menu.stack[menus.menu.nmenus - 1].index == 1) == lit);

    if (lit)
    {
        const int back = blocks - 1;

        CHECK((bright == 4) && !shows("points", ANY) && !shows("locked", ANY));
        CHECK((block[back].x0 < x0) && (block[back].x1 > x1) && (block[back].y1 - block[back].y0 < 20) && (block[back].x1 - block[back].x0 < 80));
    }
}

/* The bar beside the list is as far down as the list */
static void check_bar(int row, int rows)
{
    int first = (row < SCREEN / 2) ? 0 : (row > rows - SCREEN + SCREEN / 2) ? rows - SCREEN : row - SCREEN / 2;
    int bar = (blocks >= 3) ? 1 : 0, height = block[bar + 1].y1 - block[bar + 1].y0;        /* the chosen row's back, the bar and its line */

    CHECK((block[bar].x0 == block[bar + 1].x0) && (block[bar].y0 >= block[bar + 1].y0) && (block[bar].y1 <= block[bar + 1].y1));
    CHECK(abs((block[bar].y0 - block[bar + 1].y0) - height * first / rows) <= 1);
}

static void keys(int mode)
{
    int last = port_achievement_list_rows() - 1, i, before;

    open_list(mode);
    CHECK(is_chosen(0));
    before = sounds;
    check_done(mode, 0);
    press(UP);
    check_done(mode, 1);
    CHECK(sounds == before + 1);
    press(LEFT);
    press(RIGHT);
    check_done(mode, 1);
    CHECK(sounds == before + 1);
    press(DOWN);
    CHECK(is_chosen(0) && (sounds == before + 2));
    check_done(mode, 0);
    press(LEFT);
    CHECK(is_chosen(0) && (sounds == before + 2));      /* a page does not go to it */
    before = sounds;

    for (i = 1; i <= last; i++)
    {
        press(DOWN);
        CHECK(is_chosen(i) && !is_chosen(i - 1) && (sounds == before + i));
        check_bar(i, last + 1);
    }

    press(RIGHT);
    CHECK(is_chosen(last) && (sounds == before + last));
    press(DOWN);
    check_done(mode, 1);
    CHECK(sounds == before + last + 1);
    press(DOWN);
    CHECK(is_chosen(0));
    press(UP);
    press(UP);
    CHECK(is_chosen(last));
    check_bar(last, last + 1);
    press(LEFT);
    CHECK(is_chosen(last - SCREEN));
    press(RIGHT);
    CHECK(is_chosen(last));
    press(UP);
    CHECK(is_chosen(last - 1));

    for (i = 0; i < 8; i++)
    {
        press(LEFT);
    }

    CHECK(is_chosen(0));
    press(RIGHT);
    CHECK(is_chosen(SCREEN));

    /* the next time it starts at the top */
    press(TRIANGLE);
    press(CROSS);
    CHECK(is_chosen(0));
}

/* a held key: one step, a wait of a third of a second, then twelve in a second */
static void held(int mode)
{
    int i, before;

    open_list(mode);
    before = sounds;
    frame(DOWN, DOWN);

    for (i = 0; i < 18; i++)
    {
        frame(0, DOWN);
    }

    CHECK(is_chosen(1));

    for (i = 0; i < 3 + 9 * 5; i++)
    {
        frame(0, DOWN);
    }

    CHECK(is_chosen(11) && (sounds == before + 11));
    frame(0, 0);
    frame(0, DOWN);                                     /* down again, but nobody pressed it in this menu */

    for (i = 0; i < 60; i++)
    {
        frame(0, DOWN);
    }

    CHECK(is_chosen(11));

    /* it stops at the last row, and the next press goes on. Still held, it does not leave "done" */
    frame(0, 0);
    frame(DOWN, DOWN);

    for (i = 0; i < 400; i++)
    {
        frame(0, DOWN);
    }

    CHECK(is_chosen(port_achievement_list_rows() - 1));
    frame(0, 0);
    frame(DOWN, DOWN);

    for (i = 0; i < 60; i++)
    {
        frame(0, DOWN);
    }

    check_done(mode, 1);
    frame(0, 0);
    frame(DOWN, DOWN);

    for (i = 0; i < 60; i++)
    {
        frame(0, DOWN);
    }

    CHECK(is_chosen(0));                                /* one step only */
}

/* the key that opened the list, or that is down from the menu before */
static void held_from_before(int mode)
{
    int i;

    open_list(mode);

    for (i = 0; i < 60; i++)
    {
        frame(0, CROSS | DOWN);
    }

    CHECK(is_chosen(0));
}

/* --- what a row shows --- */

/* seven in a line of the texture, 36 texels from one to the next */
static void check_picture(int n, int which)
{
    CHECK((n < pictures) && (picture[n].u == which % 7 * 36) && (picture[n].v == which / 7 * 36));
}

static void hides(int mode)
{
    int rows, i, k;

    open_list(mode);
    rows = port_achievement_list_rows();

    for (i = 0; i < rows; i++)
    {
        AchievementRow r = port_achievement_list_row(i);
        int first = (i < SCREEN / 2) ? 0 : (i > rows - SCREEN + SCREEN / 2) ? rows - SCREEN : i - SCREEN / 2;
        int seen = 0, marks = 0, large = 0;

        read_polygons();

        for (k = first; k < first + SCREEN; k++)
        {
            AchievementRow other = port_achievement_list_row(k);

            CHECK((shows(other.title, ANY) != 0) == !other.hidden);

            if (!other.hidden)
            {
                check_picture(seen++, other.picture);
            }
        }

        /* a hidden row has a question mark there, left of the titles */
        for (k = 0; k < letters; k++)
        {
            marks += (letter[k].bright < BRIGHT / 2) && (letter[k].x1 < ((mode == PAUSED) ? 120 : 71));
            large += (letter[k].bright < BRIGHT / 2) && (letter[k].x0 > 303) && (letter[k].y1 < 82);
        }

        CHECK(marks == SCREEN - seen);
        CHECK(large == ((mode == PAUSED) && r.hidden));

        if ((mode == PAUSED) && !r.hidden)
        {
            check_picture(seen++, r.picture);           /* the larger one */
        }

        CHECK(pictures == seen);
        CHECK(!r.unlocked && (shows("locked", ANY) == 2) && !shows("unlocked", ANY));
        CHECK((shows("?????", BRIGHT) != 0) == r.hidden);

        for (k = 0; k < pictures; k++)
        {
            CHECK(picture[k].bright < BRIGHT / 2);
        }

        press(DOWN);
    }
}

static void shows_unlocked(int mode)
{
    char count[16];

    open_list(mode);
    snprintf(count, sizeof(count), "1/%d", port_achievement_list_rows());
    CHECK(shows(count, ANY) && shows("5 points", ANY) && (shows("unlocked", ANY) == 2));
    CHECK((picture[0].bright == BRIGHT) && (picture[1].bright < BRIGHT / 2));
    press(DOWN);
    read_polygons();
    CHECK((shows("locked", ANY) == 2) && !shows("unlocked", ANY));
}

/* --- all texts fit --- */

/* the space for the list: left, right, top, bottom, and where the text beside it starts */
static void check_fits(int mode)
{
    const int left = (mode == PAUSED) ? 90 : 49, right = (mode == PAUSED) ? 423 : 216, top = (mode == PAUSED) ? 30 : 26, bottom = (mode == PAUSED) ? 210 : 198;
    const int middle = (mode == PAUSED) ? 303 : right;
    int i, k, last = 240, text = 0;

    read_polygons();

    for (i = 0; i < letters; i++)
    {
        const Letter *l = &letter[i];

        CHECK((l->x0 >= left) && (l->x1 <= right) && (l->y0 >= top) && (l->y1 <= bottom) && (l->x1 > l->x0) && (l->y1 > l->y0));
        CHECK((l->x1 <= middle) || (l->x0 >= middle));  /* no title goes over the bar */

        /* two letters are not in one place. An accent may touch its letter */
        for (k = 0; k < i; k++)
        {
            CHECK((l->x0 >= letter[k].x1 - 1) || (l->x1 <= letter[k].x0 + 1) || (l->y0 >= letter[k].y1 - 1) || (l->y1 <= letter[k].y0 + 1));
        }

        /* the points, or why nothing unlocks. The gold count is at the top */
        last = ((l->bright == GOLD) && (l->y0 > 100) && (l->y0 < last)) ? l->y0 : last;
    }

    /* the text of the row ends above them */
    for (i = 0; i < letters; i++)
    {
        text = ((letter[i].bright == HEADING) && (letter[i].y1 > text)) ? letter[i].y1 : text;
    }

    CHECK((last < 240) && (text <= last + 1));

    for (i = 0; i < pictures; i++)
    {
        CHECK((picture[i].x0 >= left) && (picture[i].x1 <= right) && (picture[i].y0 >= top) && (picture[i].y1 <= bottom));
    }

    for (i = 0; i < blocks; i++)
    {
        CHECK((block[i].x0 >= left) && (block[i].x1 <= right) && (block[i].y0 >= top) && (block[i].y1 <= bottom));
    }
}

static void fits(int mode)
{
    int i;

    open_list(mode);

    for (i = 0; i < port_achievement_list_rows(); i++)
    {
        CHECK(is_chosen(i));
        check_fits(mode);
        press(DOWN);
    }

    CHECK(pool.nextPrim < pool.prim + 4000);
    CHECK(menus.menu.stack[menus.menu.nmenus - 1].index == 1);      /* after the last row */
    check_done(mode, 1);
}

static const struct { const char *option, *value, *line; } reason[] =
{
    { "-earlierareas", "lost", "off: earlier areas" }, { "-area", "city5", "off: a chosen start area" },
    { "-allglyphs", NULL, "off: given abilities" }, { "-allwarp", NULL, "off: open warp gates" }, { "-debugmenu", NULL, "off: the debug menu" }, { "", NULL, "off: a cheat code" }
};

static void tells_why(int mode)
{
    int i;

    for (i = 0; i < COUNT(reason); i++)
    {
        option = (reason[i].option[0] != '\0') ? reason[i].option : NULL;
        option_value = reason[i].value;

        if (option == NULL)
        {
            port_achievement_list_cheat();
        }

        open_list(mode);
        go_to(9);
        check_fits(mode);
        CHECK(shows("off:", ANY) && !shows("points", ANY));
        CHECK(shows(reason[i].line, GOLD));
    }
}

static void languages(int mode)
{
    for (language = 0; language < language_num_states; language++)
    {
        int i, end = 0;

        open_list(mode);
        check_fits(mode);

        for (i = 0; letter[i].bright == HEADING; i++)
        {
            end = letter[i].x1;
        }

        /* the count is right of it, on the same line */
        CHECK((i >= (int)strlen(port_achievement_menu_name())) && (letter[i].bright == GOLD) && (letter[i].y1 > letter[0].y0) && (letter[i].x0 > end));
    }

    /* the French one has a grave accent over its e */
    language = language_french;
    open_list(mode);
    CHECK((letters > 7) && (letter[5].y1 <= letter[4].y0 + 1) && (letter[5].x0 >= letter[4].x0 - 1));
}

/* --- the picture behind the list --- */

static void behind(int unused)
{
    int i;

    (void)unused;
    begin(PAUSED);
    CHECK((hides_hud() == 0) && (redraws == 0));
    pool.nextPrim = pool.prim;
    CHECK((port_achievement_menu_no_health() == 0) && (pool.nextPrim == pool.prim));
    open_list(PAUSED);

    for (i = 0; i < 3; i++)
    {
        CHECK((hides_hud() == 1) && (redraws == 1));      /* made again one time */
    }

    pool.nextPrim = pool.prim;
    CHECK(port_achievement_menu_no_health() == 1);
    read_polygons();
    CHECK((blocks == 1) && (block[0].x1 == block[0].x0) && (block[0].y1 == block[0].y0) && (((uintptr_t)table[1] & 0xFFFFFF) == ((uintptr_t)pool.prim & 0xFFFFFF)));
    press(TRIANGLE);
    CHECK((hides_hud() == 0) && (redraws == 2));
    press(CROSS);
    CHECK((hides_hud() == 1) && (redraws == 3));
    gameTrackerX.gameMode = 0;                          /* Start ends the pause */
    CHECK((hides_hud() == 0) && (redraws == 3));

    open_list(MAIN);
    CHECK((hides_hud() == 0) && (port_achievement_menu_no_health() == 0));
}

/* a pool that the picture has filled: letters are missing, and nothing goes over its end */
static void full_pool(int mode)
{
    open_list(mode);
    pool.nextPrim = pool.prim;
    pool.lastPrim = pool.prim + 200;
    port_achievement_menu(&gameTrackerX, 0);
    CHECK((pool.nextPrim > pool.prim + 150) && (pool.nextPrim <= pool.lastPrim));
    read_polygons();
}

int main(void)
{
    static const struct { const char *name; void (*play)(int); const char *file; } test[] =
    {
        { "the entry", entry, NULL }, { "the keys", keys, hidden_rows }, { "a held key", held, hidden_rows }, { "a key from the menu before", held_from_before, NULL },
        { "hidden and locked rows", hides, NULL }, { "an unlocked row", shows_unlocked, "flesh\n" }, { "the texts of all rows", fits, hidden_rows },
        { "why nothing unlocks", tells_why, NULL }, { "each language", languages, NULL }, { "a full pool", full_pool, NULL }
    };
    int i, mode;

    CHECK(mkdtemp(folder) != NULL);

    for (i = 0; i < COUNT(test); i++)
    {
        for (mode = 0; mode < 4; mode++)
        {
            scenario = test[i].name;
            uncut = mode & 1;
            write_file(test[i].file);
            run_start(test[i].play, (mode & 2) ? PAUSED : MAIN);
            write_file(NULL);
        }
    }

    scenario = "the picture behind the list";
    run_start(behind, 0);
    CHECK(rmdir(folder) == 0);

    return 0;
}
