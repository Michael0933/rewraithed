/* A page of the game's menus (MENU.c): its lines, and a button on one of them. */
#ifndef REWRAITHED_TEST_MENU_PAGE_H
#define REWRAITHED_TEST_MENU_PAGE_H

#include "check.h"
#include "Game/GAMELOOP.h"
#include "Game/MENU/MENU.h"

#include <string.h>

static menu_t menu;

/* the lines of the page */
static const char *lines(void)
{
    static char text[300];
    int i;

    menu_build(&menu);
    text[0] = '\0';

    for (i = 1; i < menu.nitems; i++)
    {
        strcat(strcat(text, (i > 1) ? ", " : ""), menu.items[i].text);
    }

    return text;
}

#define SHOWS_LINES(expected) do { \
    if (strcmp(lines(), expected) != 0) \
    { \
        fprintf(stderr, "%s %s (%d): \"%s\"\n", VARIANT, scenario, __LINE__, lines()); \
        abort(); \
    } \
} while (0)

/* a button on the line that starts with text */
static void press_line(const char *text, menu_ctrl_t ctrl)
{
    int i;

    menu_build(&menu);

    for (i = 1; i < menu.nitems; i++)
    {
        if (strncmp(menu.items[i].text, text, strlen(text)) == 0)
        {
            CHECK(menu.items[i].fn(&gameTrackerX, menu.items[i].parameter, ctrl) != 0);
            return;
        }
    }

    CHECK(!"the page has no such line");
}

#endif
