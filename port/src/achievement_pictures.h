#ifndef REWRAITHED_ACHIEVEMENT_PICTURES_H
#define REWRAITHED_ACHIEVEMENT_PICTURES_H

/* The pictures of the port's achievements (port/src/achievement_pictures.c) */

#include "achievement_list.h"
#include "uncut_image.h"

#define PICTURE_SIZE        32
#define PICTURE_PITCH       36      /* a clear border, as an edge can show the texel next to it */
#define PICTURE_COLUMNS     7
#define PICTURE_U(picture)  ((picture) % PICTURE_COLUMNS * PICTURE_PITCH)     /* its place in the texture */
#define PICTURE_V(picture)  ((picture) / PICTURE_COLUMNS * PICTURE_PITCH)
#define PICTURE_TEXTURE     256     /* both sides. The rest is empty */

/* All pictures as one RGBA texture, from the disc and, for -uncut's rows, from the April
 * disc (`readApril`, or NULL). It returns how many there are. One that is missing leaves
 * its place empty, and the log names its file. */
int port_achievement_pictures(UncutReadFile readMain, UncutReadFile readApril, void *april,
                              unsigned char rgba[PICTURE_TEXTURE * PICTURE_TEXTURE * 4]);

#endif
