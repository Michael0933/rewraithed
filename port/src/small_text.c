/*
 * The game's letters (FONT.c) in another size, for a text of the port's own,
 * and what goes with them: textures, blocks of one colour and the box of a hint.
 *
 * port_font_text makes any text ready for the font. Used by achievement_menu.c, subtitles.c,
 * language.c and skip_prompt.c.
 */
#include "common.h"
#include "small_text.h"
#include "Game/DRAW.h"
#include "Game/FONT.h"
#include "Game/GAMELOOP.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

extern GameTracker gameTrackerX;

/* FONT.c */
extern FontPos fontPos[];
extern char charMap[][3];
extern unsigned char fontTransTable[128];

void *port_small_polygon(int table, int words)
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

POLY_FT4 *port_small_texture(float x0, float y0, float x1, float y1, SmallColour c)
{
    POLY_FT4 *poly = (POLY_FT4 *)port_small_polygon(SMALL_FRONT, 9);

    if (poly != NULL)
    {
        poly->code = 0x2C;
        setRGB0(poly, c.r, c.g, c.b);
        setXY4(poly, nearest(x0), nearest(y0), nearest(x1), nearest(y0), nearest(x0), nearest(y1), nearest(x1), nearest(y1));
    }

    return poly;
}

void port_small_block(int table, float x0, float y0, float x1, float y1, SmallColour c)
{
    POLY_F4 *poly = (POLY_F4 *)port_small_polygon(table, 5);

    if (poly != NULL)
    {
        poly->code = 0x28;
        setRGB0(poly, c.r, c.g, c.b);
        setXY4(poly, nearest(x0), nearest(y0), nearest(x1), nearest(y0), nearest(x0), nearest(y1), nearest(x1), nearest(y1));
    }
}

void port_small_box(int width, int y0, int y1)
{
    int x0 = 251 - width / 2, x1 = 261 + width / 2, middle = (y0 + y1) / 2, i;

    for (i = 0; i < 2; i++)
    {
        DRAW_TranslucentQuad(x0 - 14, middle, x0, y1, x0, y0, x1, y1, 0, 0, 0, 0, gameTrackerX.primPool, &gameTrackerX.drawOT[1]);
        DRAW_TranslucentQuad(x0, y0, x1, y1, x1, y0, x1 + 14, middle, 0, 0, 0, 0, gameTrackerX.primPool, &gameTrackerX.drawOT[1]);
    }
}

/* a part of a letter. A negative size in the game's table is a mirrored part */
static void draw_part(const FontPos *part, float x, float y, float scale, SmallColour c)
{
    int w = (signed char)part->w, h = (signed char)part->h;
    int u0 = part->x + fontTracker.font_vramU, v0 = part->y + fontTracker.font_vramV, u1 = u0 + abs(w), v1 = v0 + abs(h);
    POLY_FT4 *poly = port_small_texture(x, y, x + abs(w) * scale, y + abs(h) * scale, c);

    if (poly != NULL)
    {
        setUV4(poly, (w < 0) ? u1 : u0, (h < 0) ? v1 : v0, (w < 0) ? u0 : u1, (h < 0) ? v1 : v0,
            (w < 0) ? u1 : u0, (h < 0) ? v0 : v1, (w < 0) ? u0 : u1, (h < 0) ? v0 : v1);
        poly->tpage = fontTracker.font_tpage | 0x4000;      /* no texture filter, as drawChar2DPoly */
        poly->clut = fontTracker.font_clut;
    }
}

/* The font has small letters only. The codes of the capitals are the letters with an accent. */
void port_font_text(char *text)
{
    static const struct { const char *utf8, *font; } signs[] =
    {
        { "\xC3\xA0", "F" }, { "\xC3\xA1", "T" }, { "\xC3\xA2", "D" }, { "\xC3\xA4", "E" },     /* a: grave, acute, circumflex, two dots */
        { "\xC3\xA8", "J" }, { "\xC3\xA9", "C" }, { "\xC3\xAA", "H" }, { "\xC3\xAB", "I" },     /* e */
        { "\xC3\xAC", "M" }, { "\xC3\xAD", "U" }, { "\xC3\xAE", "L" }, { "\xC3\xAF", "K" },     /* i */
        { "\xC3\xB2", "P" }, { "\xC3\xB3", "V" }, { "\xC3\xB4", "N" }, { "\xC3\xB6", "O" },     /* o */
        { "\xC3\xB9", "R" }, { "\xC3\xBA", "W" }, { "\xC3\xBB", "Q" }, { "\xC3\xBC", "B" },     /* u */
        { "\xC3\xA7", "A" }, { "\xC3\xB1", "X" }, { "\xC3\xBF", "S" }, { "\xC3\x9F", "G" },     /* c cedilla, n tilde, y with dots, sharp s */
        { "\xC2\xBF", "Y" }, { "\xC2\xA1", "Z" }, { "\xC2\xA0", " " }, { "\xE2\x80\xAF", " " },
        { "\xC5\x93", "oe" }, { "\xC5\x92", "oe" },
        { "\xE2\x80\x93", "-" }, { "\xE2\x80\x94", "-" }, { "\xE2\x80\x98", "'" }, { "\xE2\x80\x99", "'" }, { "\xE2\x80\xA6", "..." },
        { "\xD1\x81", "c" }           /* the Cyrillic letter, which some German and Italian texts have in its place */
    };
    unsigned char *at = (unsigned char *)text;
    char *to = text;
    int i;

    while (*at != '\0')
    {
        if (*at < 128)
        {
            *to++ = (*at == ';') ? ',' : tolower(*at);
            at++;
            continue;
        }

        if ((at[0] == 0xC3) && (at[1] >= 0x80) && (at[1] <= 0x9E))
        {
            at[1] += 0x20;      /* the small letter of a capital */
        }

        for (i = 0; (i < (int)(sizeof(signs) / sizeof(signs[0]))) && (strncmp((char *)at, signs[i].utf8, strlen(signs[i].utf8)) != 0); i++)
        {
        }

        if (i < (int)(sizeof(signs) / sizeof(signs[0])))
        {
            at += strlen(signs[i].utf8);
            memcpy(to, signs[i].font, strlen(signs[i].font));
            to += strlen(signs[i].font);
        }
        else
        {
            at++;               /* the font does not have it */
        }
    }

    while ((to > text) && isspace((unsigned char)to[-1]))
    {
        to--;
    }

    *to = '\0';
}

/* as FONT_DrawChar2D: a letter, what goes through it, and its accent */
static void draw_letter(unsigned char letter, float x, float y, float scale, SmallColour c)
{
    const char *part = charMap[fontTransTable[letter]];
    int width = FONT_CharSpacing(letter, 0) - 1, i;
    int height = ((signed char)part[0] >= 0) ? abs((signed char)fontPos[(int)part[0]].h) : SMALL_TEXT_HEIGHT;

    for (i = 0; i < 3; i++)
    {
        if ((signed char)part[i] >= 0)
        {
            const FontPos *p = &fontPos[(int)part[i]];
            int up = (i == 2) ? height - 1 : 0, down = (letter == '\'') ? 3 : 0;

            draw_part(p, x + (width - abs((signed char)p->w)) / 2 * scale, y + (SMALL_TEXT_HEIGHT - abs((signed char)p->h) - up + down) * scale, scale, c);
        }
    }
}

float port_small_text_width(const char *text, int length, float scale)
{
    int i, width = 0;

    for (i = 0; i < length; i++)
    {
        width += FONT_CharSpacing(text[i], 8);
    }

    return width * scale;
}

void port_small_text(const char *text, int length, float x, float y, float scale, SmallColour c)
{
    int i;

    for (i = 0; i < length; i++)
    {
        char letter = text[i];

        if (letter != ' ')
        {
            draw_letter(letter, x, y, scale, c);
        }

        x += FONT_CharSpacing(letter, 8) * scale;
    }
}

int port_small_text_line(const char *text, float width, float scale)
{
    int length = strcspn(text, " "), more;

    for (; text[length] == ' '; length = more)
    {
        more = length + 1 + strcspn(&text[length + 1], " ");

        if (port_small_text_width(text, more, scale) > width)
        {
            break;
        }
    }

    return length;
}
