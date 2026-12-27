#ifndef PORT_CARD_IMAGE_H
#define PORT_CARD_IMAGE_H

/* A memory card's image file (port/src/memcard.c describes the layout). */

#define CARD_SIZE     0x20000
#define BLOCK_SIZE    0x2000
#define FRAME_SIZE    128
#define CARD_BLOCKS   15

#define DIR_FIRST     0x51     /* in use: first, middle, last block */
#define DIR_MIDDLE    0x52
#define DIR_LAST      0x53
#define DIR_FREE      0xA0

static inline void frame_checksum(unsigned char *frame)
{
    unsigned char x = 0;
    int i;

    for (i = 0; i < FRAME_SIZE - 1; i++)
    {
        x ^= frame[i];
    }

    frame[FRAME_SIZE - 1] = x;
}

#endif
