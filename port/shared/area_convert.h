/*
 * The converter of the Remaster's areas: units of its AREA folders into the files
 * that the PSX game reads. Called from lost_levels.c and e3_levels.c.
 *
 * The Remaster's units are PSX levels already. Their textures are not: they point into
 * 256x256 16-bit pages (TEXTURES.BIG and the others). The converter cuts out what the
 * faces use and encodes it as the PSX does (4-bit and 8-bit textures with colour tables).
 * Then it lays it out in each unit's 512x256 texture block, with its neighbours' textures.
 */
#ifndef REWRAITHED_AREA_CONVERT_H
#define REWRAITHED_AREA_CONVERT_H

#include <stddef.h>
#include <stdint.h>

#define BLOCK_W         512
#define BLOCK_H         256
#define BLOCK_WORDS     (BLOCK_W / 64)
#define MAX_UNITS       128
#define UNIT_NAME       16

/* some units of a group, by their number in it */
typedef struct
{
    uint64_t bits[MAX_UNITS / 64];
} UnitSet;

typedef struct Region Region;
typedef struct Table Table;

typedef struct
{
    long off;               /* in the unit's body */
    int page;
    int tpage;
    int us[3];
    int vs[3];
    int box[4];             /* x0 y0 x1 y1 on the page */
    Region *region;
    int regionBox[4];       /* the unit's merged box it is part of */
    int done;               /* the caller pointed it already */
    unsigned char *at;      /* its bytes when not in the unit's body (an object's, area_convert_objects) */
} Entry;

typedef struct
{
    char name[UNIT_NAME];
    unsigned char *data;
    long size;
    long body;
    uint32_t terrain;
    uint32_t ani;
    UnitSet neighbours;
    UnitSet neighbourOf;   /* the units that have this one as a neighbour */
    Entry *entries;
    int entryCount;
    char path[64];          /* where it goes, from the output folder */
} Unit;

typedef struct
{
    Unit units[MAX_UNITS];
    int unitCount;
    Region **regions;
    int regionCount;
    Table *tables;
    int tableCount;
    uint64_t (*occupied)[BLOCK_H][BLOCK_WORDS];
    char error[256];
    /* a unit whose block the caller started, if `image` is there: its number, the block,
     * and for each unit the places that are taken in it */
    int started;
    uint16_t *image;
    uint64_t (*preset)[BLOCK_H][BLOCK_WORDS];
    /* the objects its units place that draw from their unit's textures
     * (area_convert_objects), written beside the units */
    struct
    {
        char name[UNIT_NAME];
        unsigned char *data;
        long size;
    } objects[32];
    int objectCount;
} Group;

static inline uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* how many texels a word of the block has: mode 0 is 4-bit, 1 is 8-bit, 2 is 16-bit */
static inline int per_word(int mode)
{
    return (mode == 0) ? 4 : ((mode == 1) ? 2 : 1);
}

static inline unsigned char *entry_bytes(Unit *u, const Entry *e)
{
    return (e->at != NULL) ? e->at : u->data + u->body + e->off;
}

/* The Remaster's folder for the functions below. area_convert_close forgets its pages */
void area_convert_open(const char *remaster);
void area_convert_close(void);

/* a texture page, 256x256 with the PSX's colours, or NULL */
const uint16_t *area_convert_page(int n);

/* Adds all units of a pattern in the Remaster's folder ("AREA\UNDRCT\BIN\*.PCM"). The group stays in
 * the order of the names. 0 if there is none or one can't be read, which g->error then says */
int area_convert_units(Group *g, const char *pattern);

/* The objects that the units place and that have no textures of their own: their texture
 * entries join the unit's. Each comes from the first of the Remaster's `folders` that has
 * it, up to a NULL ("OBJECT"). 0 and g->error without memory */
int area_convert_objects(Group *g, const char *const *folders);

/* Lays out the textures and writes each unit to <out>\<path>.drm and .crm. 0 and g->error if it can't */
int area_convert_group(Group *g, const char *out);

/* Writes the objects of area_convert_objects to <out>\kain2\object. 0 and g->error if it can't */
int area_convert_write_objects(Group *g, const char *out);

/* Copies all objects of one of the Remaster's folders ("OBJECT") to <out>\kain2\object, and counts them.
 * 0 without the folder, or when one can't be written */
int area_convert_copy_objects(const char *folder, const char *out, int *copied);

void area_convert_free(Group *g);

/* `pix` with at most 16 colours, and the colours, sorted. Returns how many there are */
int area_convert_sixteen_colours(uint16_t *pix, int w, int h, uint16_t colours[16]);
int area_convert_colour_order(const void *a, const void *b);    /* of `colours`, for bsearch */

#endif
