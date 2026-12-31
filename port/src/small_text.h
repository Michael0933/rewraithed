#ifndef PORT_SMALL_TEXT_H
#define PORT_SMALL_TEXT_H

/* The game's letters in another size (port/src/small_text.c) */

#include <math.h>

/* 128 leaves a texel as it is */
typedef struct { unsigned char r, g, b; } SmallColour;

#define SMALL_TEXT_HEIGHT 12    /* of the letters at scale 1 */

static inline int nearest(float a)
{
    return (int)floorf(a + 0.5f);
}

/* room for a polygon in the frame's pool, or NULL when it is full */
void *port_small_polygon(int table, int words);
POLY_FT4 *port_small_texture(float x0, float y0, float x1, float y1, SmallColour c);

/* a text in UTF-8 becomes one in the font's codes, in its place. It never gets longer */
void port_font_text(char *text);

float port_small_text_width(const char *text, int length, float scale);
void port_small_text(const char *text, int length, float x, float y, float scale, SmallColour c);

/* how many letters of the text fit into this width. It never cuts a word, so one long word can be wider */
int port_small_text_line(const char *text, float width, float scale);

#endif
