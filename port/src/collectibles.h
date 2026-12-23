/*
 * Collectible tracker (collectibles.c).
 */
#ifndef PORT_COLLECTIBLES_H
#define PORT_COLLECTIBLES_H

enum { COLLECT_HEALTH, COLLECT_ENERGY, COLLECT_GLYPH, COLLECT_KINDS };

/* found and total of each kind, all over the game and in one region */
typedef struct
{
    int found[COLLECT_KINDS];
    int total[COLLECT_KINDS];
    int regionFound[COLLECT_KINDS];     /* upgrades only */
    int regionTotal[COLLECT_KINDS];
} CollectCounts;

/* everything counted, with `region`'s own (a region name as
 * port_region_of gives it; NULL for none) */
void port_collectibles_count(CollectCounts *c, const char *region);

/* the start of FONT_Flush (osd.c): the pause screen's lines, and a note as
 * something is found */
void port_collectibles_draw(void);

#endif
