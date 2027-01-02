/*
 * -uncut: a level or an object of the game as a memory image, for the builders
 * that change one at start-up (uncut_image.c).
 */
#ifndef REWRAITHED_UNCUT_IMAGE_H
#define REWRAITHED_UNCUT_IMAGE_H

#include <stddef.h>

#include "common.h"

/* a file of the disc by game path ("\kain2\area\..."): malloc'd, or NULL */
typedef unsigned char *(*UncutReadFile)(void *ctx, const char *path, long *size);

/* a file to serve in its place (copied) */
typedef void (*UncutAddFile)(void *ctx, const char *path, const unsigned char *data, long size);

/* files of the disc that more than one builder reads: Dumah's reward scene with its sounds, and the Turelim */
#define UNCUT_NIGHTA4       "\\kain2\\area\\nighta\\bin\\nighta4.drm"
#define UNCUT_NIGHTA4_SNF   "\\kain2\\area\\nighta\\bin\\nighta4.snf"
#define UNCUT_NIGHTA4_SMF   "\\kain2\\area\\nighta\\bin\\nighta4.smf"
#define UNCUT_MORLOCK_DRM   "\\kain2\\object\\morlock\\morlock.drm"

/* The place of a field in the game's own struct, and the size of a struct */
#define FIELD(s, f)     ((int)offsetof(s, f))
#define SIZE(s)         ((int)sizeof(s))

/* Terrain fields, from the level's first word */
#define T(d)            g32(d, 0)
#define T_NUMINTROS     FIELD(Terrain, numIntros)
#define T_INTROS        FIELD(Terrain, introList)
#define T_NUMVERTICES   FIELD(Terrain, numVertices)
#define T_NUMFACES      FIELD(Terrain, numFaces)
#define T_NUMNORMALS    FIELD(Terrain, numNormals)
#define T_VERTICES      FIELD(Terrain, vertexList)
#define T_FACES         FIELD(Terrain, faceList)
#define T_NORMALS       FIELD(Terrain, normalList)
#define T_ANIMATED      FIELD(Terrain, aniList)         /* a count, then the pictures that move */
#define T_PORTALS       FIELD(Terrain, StreamUnits)
#define T_TEXSTART      FIELD(Terrain, StartTextureList)
#define T_TEXEND        FIELD(Terrain, EndTextureList)
#define T_MORPHDIFF     FIELD(Terrain, MorphDiffList)
#define T_MORPHCOLOR    FIELD(Terrain, MorphColorList)
#define T_NUMTREES      FIELD(Terrain, numBSPTrees)
#define T_TREES         FIELD(Terrain, BSPTreeArray)
#define T_MORPHNORMALS  FIELD(Terrain, morphNormalIdx)
#define T_SIGNALS       FIELD(Terrain, signals)
#define INTRO_SIZE      SIZE(Intro)
#define PORTAL_SIZE     SIZE(StreamUnitPortal)
#define FACE_SIZE       SIZE(TFace)
#define VERTEX_SIZE     SIZE(TVertex)
#define ENTRY_SIZE      SIZE(TextureFT3)
#define TREE_SIZE       SIZE(BSPTree)
#define NODE_SIZE       SIZE(BSPNode)
#define LEAF_SIZE       SIZE(BSPLeaf)
#define ANI_SIZE        FIELD(DrMoveAniTexDestInfo, frame) /* a picture that moves: DrMoveAniTexDestInfo, then its frames */
#define ANI_FRAMES      FIELD(DrMoveAniTexDestInfo, numFrames) /* their count */
#define ANI_LIST        FIELD(DrMoveAniTex, aniTexInfo)
#define ANI_Y           FIELD(DrMoveAniTexDestInfo, pixDstY) /* its x is at 0 */
#define ANI_CLUT_X      FIELD(DrMoveAniTexDestInfo, clutDstX)
#define ANI_CLUT_Y      FIELD(DrMoveAniTexDestInfo, clutDstY)
#define FRAME_SIZE      SIZE(DrMoveAniTexSrcInfo)
#define MORPH_SIZE      SIZE(MorphVertex)               /* how far the corner moves, its number, and its place */
#define MORPH_CORNER    FIELD(MorphVertex, vindex)      /* less than 0 ends the list */
#define MORPH_PLACE     FIELD(MorphVertex, hx)
#define SIGNAL_END      15
#define SIGNAL_STREAM   18

/* Intro fields: an object of the room */
#define I_NUMBER        FIELD(Intro, intronum)
#define I_ID            FIELD(Intro, UniqueID)          /* its UniqueID */
#define I_TURN          FIELD(Intro, rotation.z)        /* the turn about z, of 4096 */
#define I_LIGHT         FIELD(Intro, rotation.pad)      /* the room's group of lights */
#define I_PLACE         FIELD(Intro, position)          /* x, y, z */
#define I_FLAGS         FIELD(Intro, flags)
#define I_DATA          FIELD(Intro, data)
#define I_PATH          FIELD(Intro, multiSpline)
#define I_SIGNAL        FIELD(Intro, dsignal)
#define I_SPECTRAL_PLACE FIELD(Intro, spectralPosition)

/* StreamUnitPortal fields. The name of the unit behind it is at 0. */
#define P_NUMBER        FIELD(StreamUnitPortal, MSignalID) /* of the doorway's signal */
#define P_UNIT          FIELD(StreamUnitPortal, streamID) /* the ID of the unit behind it */
#define P_LOW           FIELD(StreamUnitPortal, minx)   /* its box */
#define P_HIGH          FIELD(StreamUnitPortal, maxx)
#define P_FACES         FIELD(StreamUnitPortal, t1)     /* two triangles, each with three corners of 8 bytes */
#define P_PLACES        8       /* all its places: the box's two, then the six corners */
#define P_PLACE(k)      ((((k) < 2) ? P_LOW : P_FACES - 16) + (k) * 8)

/* TFace fields. The three corners are at 0. */
#define F_FLAGS         FIELD(TFace, attr)
#define F_NORMAL        FIELD(TFace, normal)
#define F_ENTRY         FIELD(TFace, textoff)           /* the place in the texture entries, or in the signals */

/* BSPTree, BSPNode and BSPLeaf fields. The pointer to a tree's root is at 0, and so is the sphere of a node or leaf. */
#define TREE_LEAVES     FIELD(BSPTree, startLeaves)
#define TREE_LEAVES_END FIELD(BSPTree, endLeaves)
#define TREE_FLAGS      FIELD(BSPTree, flags)
#define TREE_ID         FIELD(BSPTree, ID)
#define TREE_MOVER      FIELD(BSPTree, splineID)        /* the UniqueID of the object that moves it */
#define NODE_FLAGS      FIELD(BSPNode, flags)
#define NODE_FRONT      FIELD(BSPNode, front)           /* then the back */
#define NODE_BACK       FIELD(BSPNode, back)
#define NODE_SPECTRAL   FIELD(BSPNode, spectralSphere)
#define NODE_ERRORS     FIELD(BSPNode, front_spectral_error) /* front and back, then the same in the material realm */
#define SPHERE_RADIUS   FIELD(Sphere_noSq, radius)
#define LEAF_FACES      FIELD(BSPLeaf, faceList)
#define LEAF_COUNT      FIELD(BSPLeaf, numFaces)
#define LEAF_FLAGS      FIELD(BSPLeaf, flags)
#define LEAF_BOX        FIELD(BSPLeaf, box)             /* low x, y, z, high x, y, z. Then the same in the spectral realm */
#define LEAF_SPECTRAL   FIELD(BSPLeaf, spectralSphere)

/* TextureFT3 fields. The first corner's place in the picture is at 0. */
#define TEX_CLUT        FIELD(TextureFT3, clut)
#define TEX_CORNER2     FIELD(TextureFT3, u1)
#define TEX_PAGE        FIELD(TextureFT3, tpage)
#define TEX_CORNER3     FIELD(TextureFT3, u2)
#define TEX_FLAGS       FIELD(TextureFT3, attr)
#define PAGE_CLEAR      0x20    /* TEX_PAGE: additive colour, for a face that is clear */

#define VERTEX_CODE     FIELD(TVertex, code)            /* the draw command. A face that is drawn whole has that of its first corner, */
#define CODE_CLEAR      2       /* and most parts of a near one have the third's. The bit for a clear face */

/* MultiSignal: the count is at 0 */
#define SIGNAL_NUMBER   FIELD(MultiSignal, signalNum)
#define SIGNAL_LIST     FIELD(MultiSignal, signalList)

#define SPLINE_COUNT    FIELD(Spline, numkeys)          /* the same in an RSpline. The keys are at 0 */
#define CODE_WORDS      FIELD(ScriptPCode, data)        /* a script: the size of its words is at 0 */

/* Level and Event fields */
#define L_WATER         FIELD(Level, waterZLevel)       /* the height of the room's water, or NO_WATER */
#define NO_WATER        (-32767)
#define L_NUMINTROS     FIELD(Level, numIntros)         /* the list of the terrain, one more time */
#define L_INTROS        FIELD(Level, introList)
#define L_ANIMATED      FIELD(Level, bgAniList)         /* pictures that move, as T_ANIMATED */
#define L_OBJECTS       FIELD(Level, objectNameList)    /* the names of the objects that the room loads */
#define L_NAME          FIELD(Level, worldName)
#define L_LOADED_SIGNAL FIELD(Level, startUnitLoadedSignal) /* signal -4 of the scripts */
#define L_UNIT_FLAGS    FIELD(Level, unitFlags)         /* under water (1), outdoors, and the music */
#define FLAG_OUTDOORS   0x2     /* the light of the hour, and the night's music */
#define FLAG_SUSPENSE   0x4     /* more of the area's music, also with no enemy near */
#define FLAG_PUZZLE     0x20    /* a mix of the area's music for a puzzle. Kain's has none */
#define FLAG_FORGE      0x100   /* the forges' part of the music (ProcessInteractiveMusic) */
#define FLAG_GLYPH      0x200   /* and the glyph rooms' */
#define FLAG_BATTLE     0x400   /* and that of a boss's room */
#define L_SIGNALS       FIELD(Level, SignalListStart)   /* the list of MultiSignals, then its end */
#define L_SIGNALS_END   FIELD(Level, SignalListEnd)
#define L_EVENTS        FIELD(Level, PuzzleInstances)   /* a count, then the events */
#define L_PLAN_MARKERS  FIELD(Level, NumberOfPlanMarkers) /* their count. A marker is x, y, z and the ID */
#define L_MARKER_LIST   FIELD(Level, PlanMarkerList)
#define L_SOUNDS        FIELD(Level, NumberOfSFXMarkers) /* their count */
#define L_SOUND_LIST    FIELD(Level, SFXMarkerList)
#define L_MUSIC         FIELD(Level, dynamicMusicName)  /* two letters, or 0 */
#define L_UNIT_ID       FIELD(Level, streamUnitID)
#define E_NUMOBJECTS    FIELD(Event, numInstances)      /* a short */
#define E_NUMACTIONS    FIELD(Event, numActions)        /* a byte */
#define E_OBJECTS       FIELD(Event, instanceList)
#define E_CONDITIONS    FIELD(Event, conditionalList)
#define E_ACTIONS       FIELD(Event, actionList)
#define EVENT_SIZE      SIZE(Event)
#define SFXMKR_SIZE     SIZE(SFXMkr)
#define SFXMKR_ID       FIELD(SFXMkr, uniqueID)
#define SFXMKR_PLACE    FIELD(SFXMkr, pos)
#define ROT_KEY_SIZE    SIZE(SplineRotKey)              /* the frames, and the turn as a quaternion */

/* a unit's textures (.crm): the header, then a block of words */
#define BLOCK_W         512
#define BLOCK_H         256
#define CRM_HEADER      36
#define CRM_WIDTH       (CRM_HEADER - 8)                /* of the block, in words */
#define CRM_HEIGHT      (CRM_HEADER - 4)
#define CRM_SIZE        (CRM_HEADER + BLOCK_W * BLOCK_H * 2)

#define COUNT(w)        ((int)(sizeof(w) / sizeof((w)[0])))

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

/* the three shorts of a place, a corner or a normal */
void read_place(Drm *d, long at, int place[3]);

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

/* `name` joins the object list, if it is not there: 16-byte names, then 255 */
void add_object_name(Drm *d, const char *name);

/* the game path of a unit's file */
void area_path(const char *unit, const char *ext, char *out, size_t size);

/* a unit's file, as UncutReadFile and UncutAddFile have it */
unsigned char *read_unit_file(UncutReadFile read, void *ctx, const char *unit, const char *ext, long *size);
void add_unit_file(UncutAddFile add, void *ctx, const char *unit, const char *ext, const unsigned char *data, long size);

/* The room `unit` with the changes of `change`, which returns 0 for a room that is not as expected: 1, or 0 with no file */
int change_unit(UncutReadFile read, UncutAddFile add, void *ctx, const char *unit, int (*change)(Drm *d));

/* what a texture entry reads of the unit's texture block. A block's x is the entry's less BLOCK_W */
typedef struct
{
    int x0, y0, x1, y1;     /* its texels in the block, inclusive */
    int clutX, clutY, clutW;
} Tex;

void read_tex(const unsigned char *e, Tex *x);

/* A texture file (.crm) of any size. A damaged one has the width 0, and all its words are 0 */
typedef struct
{
    unsigned char *data;        /* the whole file. The caller frees it */
    int width, height;          /* of the block, in words */
} CrmBlock;

/* 0, and no `data`, without the file */
int crm_load(CrmBlock *b, UncutReadFile read, void *ctx, const char *path);

/* a word of the block, or 0 outside it, which is a clear texel */
int crm_word(const CrmBlock *b, int x, int y);

/* the colour of a texel of 16 colours. `palette` is the game's CLUT word */
int crm_texel(const CrmBlock *b, int palette, int x, int y);

/* a rectangle of one block to a place of another */
void copy_rect(unsigned short *to, int tx, int ty, const unsigned short *from, int fx, int fy, int w, int h);

#endif
