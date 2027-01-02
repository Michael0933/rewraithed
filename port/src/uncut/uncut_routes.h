/*
 * -uncut: the ways between rooms as in the prototypes (uncut_routes.c). They lead to
 * the Oracle's Cave, the Smokestack, the Undercity, four glyphs, four forges, the Pillars, Kain's Retreat,
 * the sounding pipes of the Cathedral and the Pinnacle.
 */
#ifndef REWRAITHED_UNCUT_ROUTES_H
#define REWRAITHED_UNCUT_ROUTES_H

#include <stddef.h>

#include "uncut_link.h"     /* Drm, LinkRoom */
#include "uncut_script.h"   /* Bank */

/* A file by its game path: malloc'd, or NULL. `build` is a prototype's date,
 * LOST, or NULL for the disc and then the Lost Levels. */
typedef unsigned char *(*RouteRead)(void *ctx, const char *build, const char *path, long *size);

typedef enum
{
    WAY_SMOKESTACK,             /* with the Oracle's Cave and the Stone Forge */
    WAY_UNDERCITY,
    WAY_SPIRIT_FORGE,
    WAY_FIRE_FORGE,
    WAY_SOUND_GLYPH,
    WAY_SUNLIGHT_GLYPH,
    WAY_FORCE_GLYPH,
    WAY_SOUND_FORGE,
    WAY_TOWER,                  /* the window of the Water Glyph's tower, and no gate in the pipe under it */
    WAY_PILLARS,                /* into the Pillars. Zephon comes before Kain */
    WAY_CITADEL,                /* the rooms of the Human Citadel load what a worshipper needs */
    WAY_RETREAT,                /* from the Smokestack up to Kain's Retreat */
    WAY_KAIN3,                  /* the third Kain fight, in the rooms that WAY_RETREAT made */
    WAY_RETREAT_SEAL,           /* the door for the amplified Reaver on the way to the bridge, when WAY_KAIN3 is made */
    WAY_CATHEDRAL,              /* into the sounding pipes of the Cathedral */
    WAY_REED,                   /* the reed in the ring round its fans, in the rooms that WAY_CATHEDRAL made */
    WAY_PINNACLE,               /* over the bridge to the Cathedral's Pinnacle, and down behind Zephon */
    WAY_LAST_RUSH,              /* vampires for the Pinnacle and the way down, in the rooms that WAY_CATHEDRAL and WAY_PINNACLE made */
    UNCUT_WAYS
} UncutWay;

/* The rooms of the way change and go to `add`, or none of them when a file is missing
 * or not as expected. Returns 1, or 0. `report` tells what was made or why not. */
int uncut_way(UncutWay way, RouteRead read, UncutAddFile add, void *ctx, char *report, size_t reportSize);

/* 1 if the game got the rooms of the way at this start */
int uncut_way_made(UncutWay way);

/* The rooms of other files that tell the story when WAY_PILLARS is made: out5
 * (uncut_force_altar.c) and under1 (uncut_kain2.c). They are in uncut_pillars_story.c.
 * 1, or 0. */
int first_order_out5(Drm *d);
int first_order_under1(Drm *d);

/* The Elder God's lines after the last bosses (uncut_story_lines.c): 1, or 0. `story_line` is the scene on the
 * way out of the fight, in city9, lair11 or retreat1. The others change his place under1, the top of the ramp
 * behind Rahab (aluka44), and Ariel's scenes. */
typedef enum { AFTER_PRIESTESS, AFTER_TUREL, AFTER_KAIN3, STORY_BOSSES } StoryBoss;
int story_line(Drm *d, StoryBoss boss);
int story_lines_under1(Drm *d);
int story_line_aluka44(Drm *d);
int ariel_leaves(Drm *pillars1);

/* --- the parts of a way, for uncut_routes.c --- */

#define READ_LEVEL      1       /* the .drm */
#define NEW_LEVEL       2       /* the .drm, which the way changes */
#define READ_BLOCK      4       /* the .crm */
#define NEW_BLOCK       8       /* the .crm, which the way changes */
#define READ_SOUNDS     16      /* the .snf and the .smf */
#define NEW_SOUNDS      32      /* the two for a room that has none, which the way makes */
#define EARLIER_BLOCK   128     /* the .crm that an earlier way of the group changes and serves. This one goes on with it */
#define MOVE_PICTURES   64      /* its texture entries follow the pictures, also in a level that the way only reads */

#define FEBRUARY        "1999-02-04"
#define FEBRUARY_16     "1999-02-16"
#define APRIL           "1999-04-14"
#define LOST            "lost"          /* the Lost Levels' room, where the disc has one with that name */

typedef struct
{
    const char *name;           /* a room, or an object with a new name */
    const char *newName;
    const char *build;          /* as in RouteRead */
    short parts;
    const char *music;          /* the area's (name_music), or NULL: the file's own */
} RouteFile;

#define ROUTE_FILES     40      /* the first 31 have a bit in ImageMove.rooms */

typedef struct
{
    RouteFile file[ROUTE_FILES];
    int files;

    /* changes the files, in the order of the list: NULL, or what is not as
     * expected. In `room`, `level` is NULL for a level without NEW_LEVEL or MOVE_PICTURES.
     * `sounds` is empty for a file without them. */
    const char *(*change)(Drm *level, LinkRoom *room, Bank *sounds);
} Route;

extern const Route oracle_route;        /* uncut_oracle_route.c */
extern const Route smokestack_route;    /* uncut_smokestack.c */
extern const Route lair_light_route;    /* uncut_lair_light.c */
extern const Route undercity_route;     /* uncut_undercity.c */
extern const Route citadel_route;       /* uncut_citadel_night.c */
extern const Route spirit_forge_route;  /* uncut_spirit_forge.c */
extern const Route fire_forge_route;    /* uncut_fire_forge.c */
extern const Route sound_way_route;     /* uncut_sound_way.c */
extern const Route sunlight_way_route;  /* uncut_sunlight_way.c */
extern const Route force_altar_route;   /* uncut_force_altar.c */
extern const Route sound_forge_route;   /* uncut_sound_forge.c */
extern const Route tower_window_route;  /* uncut_tower_window.c */
extern const Route pillars_way_route;   /* uncut_pillars_way.c */
extern const Route lair_retreat_route;  /* uncut_lair_retreat.c */
extern const Route kain3_route;         /* uncut_kain3.c */
extern const Route retreat_seal_route;  /* uncut_retreat_seal.c */
extern const Route cathedral_route;     /* uncut_cathedral_pipes.c */
extern const Route cathedral_reed_route; /* uncut_cathedral_reed.c */
extern const Route pinnacle_route;      /* uncut_pinnacle.c */
extern const Route last_rush_route;     /* uncut_last_rush.c */

/* The files of the Undercity: a place in its list, and a bit of ImageMove.rooms for those with textures */
enum
{
    CITY8, CITY9, CITY10, CITY11, CITY12, CITY16, UNDRCT1, UNDRCT2, UNDRCT3, UNDRCT4, UNDRCT5, UNDRCT8, UNDRCT9, UNDRCT10, UNDRCT11,
    UNDRCT12, UNDRCT15, UNDRCT16, UNDRCT17, UNDRCT20, UNDRCT21, UNDRCT22, UNDRCT23, UNDRCT24, UNDRCT25, UNDRCT26,
    DISC_CITY9,                 /* the disc's, for its contents */
    FEB_UNDRCT1, FEB_UNDRCT10, FEB_UNDRCT11, FEB_UNDRCT22,      /* February 16's, for their bends and the railing */
    UNDERCITY_ROOMS,            /* up to here the files have textures */
    HUBA4 = UNDERCITY_ROOMS, NIGHTA4,       /* the disc's, for the sounds of a door and a reward */
    FEB_UNDRCT3,                /* February 16's, for the block's alcove */
    UNDERCITY_FILES
};

/* Its rooms show the right textures through their doorways, and the pipe has
 * undrct1's stones (uncut_undercity_rooms.c). 1, or 0. */
int undercity_textures(Drm *level, LinkRoom *room);

/* The room loads what a worshipper needs (uncut_citadel_night.c). */
void citadel_objects(Drm *d);

/* undrct17's two switches open its upper doors. A gate that shuts on its block opens again,
 * undrct5's takes the block of undrct8, and undrct12's the one behind the bars (uncut_undercity_rooms.c). 1, or 0. */
int undercity_scripts(Drm *level);

/* The Priestess' fight in undrct17 (uncut_priestess_scene.c), and its scenes
 * (uncut_priestess_story.c). undrct17 gets a bank of sounds. 1, or 0. */
int priestess_fight(Drm *level, Bank *sounds);

/* The three gates fill the main chamber 640 higher, and undrct4 is full with the third
 * water. The water falls when undrct5's gate shuts. The surface has no double tiles, no hole
 * at the middle tower, and one light in both halves (uncut_undercity_water.c). 1, or 0. */
int undercity_water(Drm *level);

/* undrct1's walkway gets an edge that Raziel can hold, undrct12 its bars, and the
 * ramps over stairs go. Two levers get a step. undrct3's block gets its alcove, and the wall round that covers it.
 * undrct1's lowest lamp comes out of the wall. The main chamber's walls and the doorway between its two halves go up
 * into the fog (uncut_undercity_rooms.c). 1, or 0. */
int undercity_walls(Drm *level);

/* The way behind the Priestess' hall (uncut_under_priestess.c). undrct17's upper doors, undrct24 and undrct25 get their looks.
 * A door comes between undrct25 and city9, and undrct25 gets a bank of sounds. Call it after the other changes.
 * `scratch` is a room that nobody needs any more. NULL, or what is not as expected. */
const char *under_priestess(Drm *level, const LinkRoom *room, Bank *sounds, Drm *scratch);

/* The prototypes' rooms get their doorways and contents, and city20 its wall
 * (uncut_morlock_caves.c). The last three are the disc's rooms. 1, or 0. */
int morlock_caves(Drm *mrlock1, Drm *mrlock7, Drm *mrlock8, Drm *city20, Drm *disc1, Drm *disc7, Drm *disc8);

/* The sacrifice at the altar of mrlock8, `d`, and how Raziel takes the Spirit Glyph (uncut_spirit_altar.c).
 * morlock_caves is first. `sunlight` is the disc's sunrm1. `bank` gets the sound of its scene. 1, or 0. */
int spirit_altar(Drm *d, Drm *sunlight, Bank *bank, const Bank *sunlightBank);

/* Two souls and two sluagh are in lair1, where the lava makes Raziel a spirit (uncut_lair_lava.c). */
void lava_creatures(Drm *d);

/* The free intro `it` is the Turelim on mrlock2's balcony now (uncut_canyon_balcony.c). */
void balcony_guard(Drm *d, long it);

/* The balcony gets a wall, and Raziel can climb the rock across from it. The pictures are at
 * their new places. `ribs` is the one of the climbing wall. 1, or 0. */
int canyon_balcony(Drm *d, const ImageMove *ribs);

/* lair4's door stays open after a return. The amplified force breaks lair10's wall, which lets
 * the sunlight in (uncut_lair_state.c). 1, or 0. */
int lair_state(Drm *lair4, Drm *lair10);

/* The doors of lair2, lair4 and lair9 do not go through walls and floors (uncut_lair_doors.c). 1, or 0.
 * lair9's show the pictures `emblem` of dndoor, which are at their places in the block. They are in the order of
 * the door from its lowest row up, each from the left. In the lowest row the two ends have the first one. */
#define EMBLEM_PICTURES 8
int lair2_doors(Drm *d);
int lair4_doors(Drm *d);
int lair9_doors(Drm *d, const SharedImage *emblem);

/* The doors, the dials and the device of the Smokestack have sounds, and the scenes show what moves
 * (uncut_lair_scenes.c). `sounds` is the room's empty bank, and `disc` has the sfx: that of skinnr9 for
 * lair2 and lair4, of oracle5 for mrlock12, and of mrlock2 for the others. `room` is the place in lair7, lair17,
 * lair21. 1, or 0. */
int lair2_scenes(Drm *d, Bank *sounds, const Bank *disc);
int lair4_sound(Drm *d, Bank *sounds, const Bank *disc);
int mrlock12_sound(Drm *d, Drm *ndoor, Bank *sounds, const Bank *disc);
int lair9_scenes(Drm *d, Drm *mrdoora, Bank *sounds, const Bank *disc);
int dial_scene(Drm *d, int room, Drm *lair9, Bank *sounds, const Bank *disc);
int device_sounds(Drm *d, Drm *mrdial);

/* mrlock4's puzzle (uncut_morlock_water.c). `sounds` gets those of nighta5
 * (`crank`), whose crank moves water too. 1, or 0. */
int morlock_water(Drm *d, Bank *sounds, Drm *crank, const Bank *crankSounds);

/* The Stone Forge in nightb7, `d`, behind nightb5 (uncut_stone_forge.c). `light` is a second copy of it, and is
 * changed. `hall` is the disc's nightb10. The pictures are at their new places. The ronins do not come along. 1, or 0. */
int stone_forge(Drm *d, Drm *light, Drm *nightb5, Drm *hall);

/* The pictures of the Sound Forge's bell, in the order of the list that sound_bell gets */
enum { BELL_STONE, BELL_MOULDING, BELL_SLAB, BELL_BRONZE, BELL_BAND, BELL_PICTURES };

/* The bell stands in the hall of the Sound Forge (uncut_sound_bell.c). `february` is
 * February 16's cathy44, which is changed. `picture` has the pictures, which are at their
 * new places in the block of `forge`. 1, or 0. */
#define BELL_X          -3109   /* its axis, and the top of its step */
#define BELL_Y          29531
#define BELL_STEP       11117
int sound_bell(Drm *forge, Drm *february, const ImageMove *picture);

/* The Elder God's lines and Ariel's count when Zephon comes before Kain
 * (uncut_pillars_story.c). 1, or 0. */
int pillars_story(Drm *cathy55, Drm *pillars1, Drm *pillars9);

#endif
