/* The letters of small_text.c, as polygons: which text they are, and where. */
#ifndef REWRAITHED_TEST_LETTERS_H
#define REWRAITHED_TEST_LETTERS_H

#include "check.h"
#include "Game/FONT.h"

#include <ctype.h>

enum { ANY = -1 };      /* brightness */

extern FontPos fontPos[];
extern char charMap[][3];
extern unsigned char fontTransTable[128];

typedef struct { int part, x0, y0, x1, y1, bright; } Letter;

static int accents;     /* 1: a capital of an expected text is the font's code of a letter with an accent */

static Letter letter[1000];
static int letters;

static void read_letter(const POLY_FT4 *p)
{
    int part = 0;

    CHECK(p->code == 0x2C);

    while ((abs((signed char)fontPos[part].x) != p->u0) || (abs((signed char)fontPos[part].y) != p->v0))
    {
        part++;
    }

    letter[letters++] = (Letter){ part, p->x0, p->y0, p->x3, p->y3, p->r0 };
}

static const char *parts_of(char c)
{
    return charMap[fontTransTable[accents ? c : tolower(c)]];
}

/* of how many parts, which are one polygon each */
static int text_parts(const char *text)
{
    int count = 0, i;

    for (; *text != '\0'; text++)
    {
        for (i = 0; (*text != ' ') && (i < 3); i++)
        {
            count += ((signed char)parts_of(*text)[i] >= 0);
        }
    }

    return count;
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
        const char *map = parts_of(*text);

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

#endif
