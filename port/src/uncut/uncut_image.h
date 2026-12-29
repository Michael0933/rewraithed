/*
 * -uncut: a level or an object of the game as a memory image, for the builders
 * that change one at start-up (uncut_image.c).
 */
#ifndef REWRAITHED_UNCUT_IMAGE_H
#define REWRAITHED_UNCUT_IMAGE_H

#include <stddef.h>

/* a file of the disc by game path ("\kain2\area\..."): malloc'd, or NULL */
typedef unsigned char *(*UncutReadFile)(void *ctx, const char *path, long *size);

/* a file to serve in its place (copied) */
typedef void (*UncutAddFile)(void *ctx, const char *path, const unsigned char *data, long size);

/* Terrain fields, from the level's first word */
#define T(d)            g32(d, 0)
#define T_NUMINTROS     0x08
#define T_INTROS        0x0C
#define T_NUMVERTICES   0x10
#define T_NUMFACES      0x14
#define T_NUMNORMALS    0x18
#define T_VERTICES      0x1C
#define T_FACES         0x20
#define T_NORMALS       0x24
#define T_ANIMATED      0x28    /* a count, then the pictures that move */
#define T_PORTALS       0x30
#define T_TEXSTART      0x34
#define T_TEXEND        0x38
#define T_MORPHDIFF     0x3C
#define T_MORPHCOLOR    0x40
#define T_NUMTREES      0x44
#define T_TREES         0x48
#define T_MORPHNORMALS  0x4C
#define T_SIGNALS       0x50
#define INTRO_SIZE      0x4C
#define PORTAL_SIZE     0x5C
#define FACE_SIZE       12
#define VERTEX_SIZE     12
#define ENTRY_SIZE      12
#define TREE_SIZE       0x24
#define NODE_SIZE       0x2C
#define LEAF_SIZE       0x30
#define ANI_SIZE        0x20    /* a picture that moves: DrMoveAniTexDestInfo, then its frames */
#define ANI_FRAMES      0x18    /* their count */
#define FRAME_SIZE      8
#define MORPH_SIZE      14      /* MorphVertex: how far the corner moves, its number, and its place */
#define SIGNAL_END      15
#define SIGNAL_STREAM   18

/* Intro fields: an object of the room */
#define I_NUMBER        0x10    /* Intro.intronum */
#define I_ID            0x14    /* its UniqueID */
#define I_TURN          0x1C    /* the turn about z, of 4096 */
#define I_LIGHT         0x1E    /* the room's group of lights */
#define I_PLACE         0x20    /* x, y, z */
#define I_FLAGS         0x2C
#define I_DATA          0x30
#define I_PATH          0x38    /* a MultiSpline */
#define I_SIGNAL        0x3C
#define I_SPECTRAL_PLACE 0x44

/* StreamUnitPortal fields. The name of the unit behind it is at 0. */
#define P_NUMBER        0x10    /* of the doorway's signal */
#define P_UNIT          0x14    /* the ID of the unit behind it */
#define P_LOW           0x18    /* its box */
#define P_HIGH          0x20
#define P_FACES         0x2C    /* two triangles, each with three corners of 8 bytes */
#define P_PLACES        8       /* all its places: the box's two, then the six corners */
#define P_PLACE(k)      ((((k) < 2) ? P_LOW : P_FACES - 16) + (k) * 8)

/* TFace fields. The three corners are at 0. */
#define F_FLAGS         6
#define F_NORMAL        8
#define F_ENTRY         10      /* the place in the texture entries, or in the signals */

/* BSPTree and BSPLeaf fields. A tree has pointers to its root and to the first and the last leaf. */
#define TREE_FLAGS      0x12
#define TREE_ID         0x1A
#define TREE_MOVER      0x1C    /* the UniqueID of the object that moves it */
#define LEAF_FACES      8
#define LEAF_COUNT      0x0C    /* how many faces */
#define LEAF_FLAGS      0x0E
#define LEAF_BOX        0x10    /* low x, y, z, high x, y, z. Then the same in the spectral realm */

/* Level and Event fields */
#define L_WATER         0x38    /* the height of the room's water, or NO_WATER */
#define NO_WATER        (-32767)
#define L_NUMINTROS     0x78    /* the list of the terrain, one more time */
#define L_INTROS        0x7C
#define L_ANIMATED      0x80    /* pictures that move, as T_ANIMATED */
#define L_OBJECTS       0x8C    /* the names of the objects that the room loads */
#define L_NAME          0x98
#define L_VRAM_SIZE     0x9C    /* of its texture block */
#define L_LOADED_SIGNAL 0xBC    /* Level.startUnitLoadedSignal: signal -4 of the scripts */
#define L_UNIT_FLAGS    0xCC    /* Level.unitFlags: under water (1), outdoors, and the music */
#define FLAG_FORGE      0x100   /* the forges' part of the music (ProcessInteractiveMusic) */
#define FLAG_GLYPH      0x200   /* and the glyph rooms' */
#define FLAG_BATTLE     0x400   /* and that of a boss's room */
#define L_SIGNALS       0xD0    /* the list of MultiSignals, then its end */
#define L_SIGNALS_END   0xD4
#define L_EVENTS        0xDC    /* PuzzleInstances: a count, then the events */
#define L_PLAN_MARKERS  0xE0    /* a count and a list: x, y, z and the ID */
#define L_SOUNDS        0xE8    /* the count of SFXMkr, then the list */
#define L_MUSIC         0xF4    /* dynamicMusicName: two letters, or 0 */
#define L_UNIT_ID       0xF8
#define E_NUMOBJECTS    2       /* a short */
#define E_NUMACTIONS    4       /* a byte */
#define E_OBJECTS       0x10
#define E_CONDITIONS    0x14
#define E_ACTIONS       0x18
#define EVENT_SIZE      0x1C
#define SFXMKR_SIZE     0x24
#define ROT_KEY_SIZE    10      /* SplineRotKey: the frames, and the turn as a quaternion */

/* a unit's textures (.crm): the header, then a block of words */
#define BLOCK_W         512
#define BLOCK_H         256
#define CRM_HEADER      36
#define CRM_SIZE        (CRM_HEADER + BLOCK_W * BLOCK_H * 2)

/* a .drm: the body (Level at 0) and the body offsets that hold pointers */
typedef struct
{
    unsigned char *body;
    long size;
    long *relocs;       /* sorted body offsets of the pointers */
    long count;
    int bad;            /* a read or a write outside the body, or no memory */
} Drm;

/* The file as an image: 1, or 0 for one that is not as the game's are. Each
 * pointer leads into the body, or to its end. The caller frees it, also after 0. */
int drm_load(Drm *d, const unsigned char *data, long size);

/* drm_load for a level. These lists are in the body too: objects, terrain, groups,
 * doorways, moving pictures and things, places, sounds, and events with their
 * scripts. For the rest (signals, paths, the numbers in a face) there is `bad`. */
int level_load(Drm *d, const unsigned char *data, long size);

unsigned char *drm_save(Drm *d, long *outSize);
void drm_free(Drm *d);

long g32(Drm *d, long off);
void p32(Drm *d, long off, long v);
int g16(Drm *d, long off);
void p16(Drm *d, long off, int v);

/* a pointer, or 0 where the word isn't one */
long ptr(Drm *d, long off);
void add_reloc(Drm *d, long off);

/* `n` zero bytes at the end of the body, 4-byte aligned: their offset */
long append(Drm *d, long n);

/* `n` zero bytes at `at` (a multiple of 4). Pointers to `at` or after follow */
void insert(Drm *d, long at, long n);

/* `n` bytes of `s` at `from` copied to the end of `d`: their offset */
long copy_in(Drm *d, Drm *s, long from, long n);

/* The list at the pointer `field` goes to the end of the body and grows from
 * `oldBytes` to `newBytes`: its new place. The caller adds the relocations of a
 * list of pointers. */
long move_to_end(Drm *d, long field, long oldBytes, long newBytes);

/* a 16-byte name field */
void set_name16(Drm *d, long off, const char *name);

/* the intro list grown by `more` at the body's end: its new place */
long grow_intros(Drm *d, int more);

/* The room plays this music. uncut_lost_music.c gives it to an area. But the game
 * serves the first file added, so a room that a builder adds does not get it there. */
void name_music(Drm *d, const char *music);

/* a unit's stream unit ID, from its name (LOAD_HashUnit) */
long hash_unit(const char *name);

/* `name` joins the object list: 16-byte names, then 255 */
void add_object_name(Drm *d, const char *name);

/* the game path of a unit's file */
void area_path(const char *unit, const char *ext, char *out, size_t size);

/* a unit's file, as UncutReadFile and UncutAddFile have it */
unsigned char *read_unit_file(UncutReadFile read, void *ctx, const char *unit, const char *ext, long *size);
void add_unit_file(UncutAddFile add, void *ctx, const char *unit, const char *ext, const unsigned char *data, long size);

/* what a texture entry reads of the unit's texture block. A block's x is the entry's less BLOCK_W */
typedef struct
{
    long off;               /* in the unit's body */
    int x0, y0, x1, y1;     /* its texels in the block, inclusive */
    int clutX, clutY, clutW;
    int region;
} Tex;

void read_tex(const unsigned char *e, Tex *x);

/* a rectangle of one block to a place of another */
void copy_rect(unsigned short *to, int tx, int ty, const unsigned short *from, int fx, int fy, int w, int h);

#endif
