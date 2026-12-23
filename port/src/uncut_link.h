/*
 * -uncut: a way between two rooms that their data no longer has (uncut_link.c).
 */
#ifndef REWRAITHED_UNCUT_LINK_H
#define REWRAITHED_UNCUT_LINK_H

#include "uncut_forges.h"   /* Drm */

/* Terrain fields, from the level's first word */
#define T(d)            g32(d, 0)
#define T_NUMVERTICES   0x10
#define T_NUMFACES      0x14
#define T_VERTICES      0x1C
#define T_FACES         0x20
#define T_PORTALS       0x30
#define T_TEXSTART      0x34
#define T_TEXEND        0x38
#define T_MORPHCOLOR    0x40
#define T_NUMTREES      0x44
#define T_TREES         0x48
#define T_MORPHNORMALS  0x4C
#define T_SIGNALS       0x50
#define PORTAL_SIZE     0x5C
#define FACE_SIZE       12
#define VERTEX_SIZE     12
#define ENTRY_SIZE      12
#define SIGNAL_END      15
#define SIGNAL_STREAM   18

/* a unit's textures (.crm): the header, then a block of words */
#define BLOCK_W         512
#define BLOCK_H         256
#define CRM_HEADER      36
#define CRM_SIZE        (CRM_HEADER + BLOCK_W * BLOCK_H * 2)

/* The first face of the trigger with signal number `num`, or 0. Its second
 * face is the next one. */
long signal_face(Drm *d, int num);

/* A new MultiSignal at the end of the unit's signals, for scripts alone or
 * with an empty stream signal. Returns its offset, which the faces name. */
int add_signal(Drm *d, int num, int stream);

/* The doorway with trigger `num` leads to doorway `there` of the unit
 * `target`: 1, or 0 for no such trigger. A missing portal gets the shape of
 * the trigger's faces. Each side needs its own call. */
int link_doorway(Drm *d, int num, const char *target, int there);

/* An image of the texture block that moves, as 16 colours, to a place that is
 * free in each room that shows it */
typedef struct
{
    short x, y;                 /* in words and lines of the block */
    short w, h;                 /* in texels */
    short mode;                 /* 0: 16 colours, 1: 256, 2: the words are colours */
    short clutX, clutY;
    short toX, toY;
    short toClutX, toClutY;
    short rooms;                /* bit k: room k */
} ImageMove;

typedef struct
{
    Drm *level;                 /* NULL: its texture entries stay */
    unsigned char *image;       /* the .crm */
} LinkRoom;

/* Moves the images of the rooms with a level: 1, or 0 for one that `move`
 * does not have. */
int move_images(const LinkRoom *room, int rooms, const ImageMove *move, int moves);

/* `d`'s images join the .crm `to` at their places: 1, or 0 for an image that
 * is not in the block */
int copy_images(Drm *d, const unsigned char *from, unsigned char *to);

#endif
