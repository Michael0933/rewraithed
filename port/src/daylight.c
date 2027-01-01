/*
 * Day and night, as in the April 14, 1999 prototype. The release still runs the
 * clock, and one day is 144 minutes of play. Its units still hold the light of
 * dawn, day, dusk and night, but nothing applies it. The player turns it on and
 * off (port/src/game_options.c). It is on by default only with -uncut.
 *
 *  - In rooms open to the sky, the terrain's colours and the background follow
 *    the clock (Level.TODLighting, Level.TODbackColor).
 *    Sunbeams (BSP tree flag 0x40) fade out for the night. Called from
 *    GAMELOOP_Process, STREAM_FinishLoad and the plane shift in STREAM.c
 *    (fixups), from the vertex objects' routine (port/src/hasm/hasm_vm.c), and
 *    from the page of the options menu.
 *  - The sun burns vampires by day only. Called from MON_CheckTerrain (fixup).
 *  - Fledglings beside the open follow Raziel out while it does not burn. This is
 *    the port's own list. Called from MON_ValidUnit (fixup).
 *  - The music has its night mix outdoors. Called from ProcessInteractiveMusic
 *    in RAZIEL.c (fixup).
 *  - A save keeps the time. Called from SAVEINFO.c (fixups).
 *  - With -uncut and no cycle, a script that waits for the night does not wait.
 *    Called from EVENT_GetGameValue in EVENT.c (fixup).
 */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/HASM.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "Game/PSX/AADLIB.h"
#include "daylight.h"
#include "uncut_kain3_rules.h"
#include "port_options.h"
#include "settings.h"

#include <string.h>

#define FULL            4096    /* full light, or a whole realm */

#define UNIT_OUTDOORS   0x2
#define UNIT_EXTRA      0x4000  /* the music's other piece, or its night mix */
#define UNIT_DAYLIGHT   0x8000  /* no unit on the disc has it. follow_clock sets it */

#define TREE_SUNBEAM    0x40
#define CLEAR           2       /* the bit of a clear face in TVertex.code */
#define VMO_COLORS      0x4

#define DAY             700
#define NIGHT           1900
#define PHASE_DAY       2       /* GAMELOOP_GetTimeOfDayIdx: 0 night, 1 dawn, 3 dusk */

extern MusicLoadInfo musicInfo;     /* SOUND.c */
void GAMELOOP_CalcGameTime(void);
int EnterCriticalSection(void);
void ExitCriticalSection(void);

/* Rooms where the disc's outdoor flag is not what the player sees.
 * 1: open to the sky, without the flag. They would stay as bright as day at night.
 * 0: inside, with the flag. They would be almost black at night. */
static const struct
{
    const char *name;
    int open;
} rooms[] =
{
    {"clfpil1", 1}, {"huba2", 1}, {"out6", 1}, {"out7", 1}, {"pillars6", 1}, {"pillars7", 1},
    {"city1", 0}, {"nighta3", 0},
};

int *port_daylight_option(void)
{
    return port_has_flag("-uncut") ? &port_settings.uncutDayNight : &port_settings.dayNight;
}

static int enabled(void)
{
    return *port_daylight_option();
}

/* The two phases around the time, and how far it is between them. Dawn and
 * dusk reach their own light half-way, at 30 minutes. */
static int phases(int *from, int *to)
{
    int minute = gameTrackerX.timeOfDay % 100;

    *from = *to = GAMELOOP_GetTimeOfDayIdx(gameTrackerX.timeOfDay);

    if (*from == 0 || *from == PHASE_DAY)
    {
        return 0;
    }

    if (minute < 30)
    {
        *from -= 1;
    }
    else
    {
        *to = (*to + 1) & 3;
        minute -= 30;
    }

    return (minute * FULL) / 30;
}

static int between(int from, int to, int ratio)
{
    return from + (((to - from) * ratio) >> 12);
}

static void light(Level *level, int *rgb)
{
    int from, to, i;
    int ratio = phases(&from, &to);

    for (i = 0; i < 3; i++)
    {
        rgb[i] = (level->unitFlags & UNIT_DAYLIGHT) ? between(level->TODLighting[from][i], level->TODLighting[to][i], ratio) : FULL;
    }
}

/* How much of the Spectral realm shows, also half-way through a shift. */
static int spectral(int shifting)
{
    int fade = shifting ? (gameTrackerX.gameData.asmData.MorphTime * FULL) / 1000 : 0;

    return (gameTrackerX.gameData.asmData.MorphType != 0) ? (FULL - fade) : fade;
}

void port_daylight_tint(Level *level, long *r, long *g, long *b)
{
    int rgb[3];

    light(level, rgb);

    *r = (*r * rgb[0]) >> 12;
    *g = (*g * rgb[1]) >> 12;
    *b = (*b * rgb[2]) >> 12;
}

/* The game writes a vertex in full light first. This puts the light of the time
 * over it, as far as the Material realm shows. */
void port_daylight_vertex(Level *level, TVertex *v)
{
    int rgb[3];
    int fade = spectral(gameTrackerX.gameData.asmData.MorphTime != 1000);

    light(level, rgb);

    v->r0 = (v->r0 * between(rgb[0], FULL, fade)) >> 12;
    v->g0 = (v->g0 * between(rgb[1], FULL, fade)) >> 12;
    v->b0 = (v->b0 * between(rgb[2], FULL, fade)) >> 12;
}

/* The terrain's colours in the Material realm. */
static void daylight_terrain(Level *level)
{
    Terrain *terrain = level->terrain;
    TVertex *v;

    for (v = terrain->vertexList; v < &terrain->vertexList[terrain->numVertices]; v++)
    {
        v->r0 = (v->rgb15 & 0x1F) << 3;
        v->g0 = (v->rgb15 >> 2) & 0xF8;
        v->b0 = (v->rgb15 >> 7) & 0xF8;

        port_daylight_vertex(level, v);
    }
}

/* The third Kain fight needs the rays of its arena, at each hour (uncut_kain3_arena.c) */
int port_daylight_always(const Level *level)
{
    return port_has_flag("-uncut") && _stricmp(level->worldName, KAIN3_ARENA) == 0;
}

/* Sunbeams have their full colour by day and none at night. A floor with the same flag, on
 * which the sun shines (lair10), keeps its light. */
static void sunbeams(Level *level, int fade)
{
    static const int strength[4] = {0, FULL / 2, FULL, FULL / 2};
    Terrain *terrain = level->terrain;
    BSPTree *tree;
    BSPLeaf *leaf;
    int from, to, i, j;
    int ratio = phases(&from, &to);
    int sun = (!enabled() || port_daylight_always(level)) ? FULL : between(strength[from], strength[to], ratio);

    for (tree = terrain->BSPTreeArray; tree < &terrain->BSPTreeArray[terrain->numBSPTrees]; tree++)
    {
        if (!(tree->flags & TREE_SUNBEAM))
        {
            continue;
        }

        for (leaf = tree->startLeaves; leaf < tree->endLeaves; leaf++)
        {
            for (i = 0; i < leaf->numFaces; i++)
            {
                unsigned short corner[3] = {leaf->faceList[i].face.v0, leaf->faceList[i].face.v1, leaf->faceList[i].face.v2};

                for (j = 0; j < 3; j++)
                {
                    TVertex *v = &terrain->vertexList[corner[j]];
                    int material = v->rgb15;
                    int other = (terrain->MorphColorList != NULL) ? terrain->MorphColorList[corner[j]].morphColor15 : material;

                    if (!(v->code & CLEAR))
                    {
                        continue;
                    }

                    v->r0 = (between((material & 0x1F) << 3, (other & 0x1F) << 3, fade) * sun) >> 12;
                    v->g0 = (between((material >> 2) & 0xF8, (other >> 2) & 0xF8, fade) * sun) >> 12;
                    v->b0 = (between((material >> 7) & 0xF8, (other >> 7) & 0xF8, fade) * sun) >> 12;
                }
            }
        }
    }
}

static void background(Level *level)
{
    int from, to;
    int ratio = phases(&from, &to);

    if (level->unitFlags & UNIT_DAYLIGHT)
    {
        level->backColorR = between(level->TODbackColor[from][0], level->TODbackColor[to][0], ratio);
        level->backColorG = between(level->TODbackColor[from][1], level->TODbackColor[to][1], ratio);
        level->backColorB = between(level->TODbackColor[from][2], level->TODbackColor[to][2], ratio);
    }
}

/* Marks a room that follows the clock. */
static void follow_clock(Level *level)
{
    int open = level->unitFlags & UNIT_OUTDOORS;
    int i;

    for (i = 0; i < (int)(sizeof(rooms) / sizeof(rooms[0])); i++)
    {
        if (_stricmp(level->worldName, rooms[i].name) == 0)
        {
            open = rooms[i].open;
        }
    }

    /* The disc's flag itself stays: the night music and the sun on vampires read it. */
    if (open && !(level->unitFlags & UNIT_DAYLIGHT))
    {
        level->unitFlags |= UNIT_DAYLIGHT;

        /* By day the release shows the unit's own background. The table of cathy1
         * has another. */
        memcpy(level->TODbackColor[PHASE_DAY], &level->backColorR, sizeof(level->TODbackColor[PHASE_DAY]));
    }
}

/* The game has just loaded the unit, in the full light of its realm. */
void port_daylight_load(StreamUnit *unit)
{
    Level *level = unit->level;

    if (!enabled())
    {
        return;
    }

    follow_clock(level);
    background(level);
    unit->FogColor = *(long *)&level->backColorR;

    if ((level->unitFlags & UNIT_DAYLIGHT) && (gameTrackerX.gameData.asmData.MorphType == 0))
    {
        daylight_terrain(level);
    }

    sunbeams(level, spectral(0));
}

/* Called each frame, and when the player turns the cycle on or off. The light of
 * the loaded units changes with the clock. */
void port_daylight_update(void)
{
    static int last = -1;
    static int applied;     /* the choice that the loaded units show */
    int on = enabled();
    int material = (gameTrackerX.gameData.asmData.MorphType == 0);
    int i, j;

    /* A plane shift ends first. */
    if ((gameTrackerX.gameData.asmData.MorphTime != 1000) ||
        ((on == applied) && (!on || (gameTrackerX.timeOfDay == last))))
    {
        return;
    }

    last = gameTrackerX.timeOfDay;
    applied = on;

    for (i = 0; i < 16; i++)
    {
        Level *level = StreamTracker.StreamList[i].level;
        int follows;

        if (StreamTracker.StreamList[i].used != 2)
        {
            continue;
        }

        if (on)
        {
            follow_clock(level);
            background(level);
        }

        follows = level->unitFlags & UNIT_DAYLIGHT;

        if (!on && follows)
        {
            memcpy(&level->backColorR, level->TODbackColor[PHASE_DAY], sizeof(level->TODbackColor[PHASE_DAY]));
            level->unitFlags &= ~UNIT_DAYLIGHT;
        }

        /* The Spectral realm has its own light. The shift back restores the
         * Material realm's. */
        if (follows && material)
        {
            daylight_terrain(level);
        }

        sunbeams(level, spectral(0));

        /* The terrain's colours replaced those of the vertex objects. A stopped
         * object has no next step to write them again. */
        for (j = 0; follows && material && (j < level->numVMObjects); j++)
        {
            if (level->vmobjectList[j].flags & VMO_COLORS)
            {
                VM_ProcessVMObjectSetColor_S(level, &level->vmobjectList[j]);
            }
        }
    }
}

/* Called at each step of the plane shift, after the terrain's colours. */
void port_daylight_shift(Level *level)
{
    if (enabled() && (level->terrain->MorphDiffList != NULL))
    {
        sunbeams(level, spectral(1));
    }
}

int port_daylight_sun(void)
{
    return !enabled() || (GAMELOOP_GetTimeOfDay() == DAY);
}

/* A list of rooms or a guard range holds these fledglings in a room that leads outside. April's
 * lists are empty. A freed one stays free until his room loads again: with his list set
 * outside, he stands still and does not look at Raziel. */
void port_daylight_free(Instance *instance)
{
    static const short held[] =
    {
        1806, 1807,             /* cathy3 */
        4016, 4017,             /* cathy53 */
        621,                    /* hubb2 */
        1411,                   /* filtuna1 */
        2844, 2845,             /* tompil4 */
        3315, 3314, 1574        /* huba11, huba14, huba3 */
    };
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    int i;

    if (port_daylight_sun())
    {
        return;
    }

    for (i = 0; i < (int)(sizeof(held) / sizeof(held[0])); i++)
    {
        if (instance->introUniqueID == held[i])
        {
            mv->validUnits[0] = 0;
            mv->guardRange = 0x7FFF;
        }
    }
}

/* Kain's music lost its night mix when the July prototype gave its variable
 * to another piece. In April's mix, one part of the first sequence replaces
 * another, and both are still on the disc. The music's own script opens the
 * day's part and closes the night's each time its mood changes. */
static int kainNight;

static void kain_music(int night)
{
    enum { DAY_PART = 1 << 13, NIGHT_PART = 1 << 7 };
    AadSequenceSlot *slot = aadMem->sequenceSlots[1];

    EnterCriticalSection();

    if (night && !(slot->channelMute & DAY_PART))
    {
        aadMuteChannels(slot, DAY_PART);
        aadUnMuteChannels(slot, NIGHT_PART);
        kainNight = 1;
    }
    else if (!night && kainNight && ((slot->channelMute & (DAY_PART | NIGHT_PART)) == DAY_PART))
    {
        aadUnMuteChannels(slot, DAY_PART);
        aadMuteChannels(slot, NIGHT_PART);
    }

    ExitCriticalSection();
}

/* The value of the music's extra variable (SOUND_MODIFIER_EXTRA_MUSIC). */
long port_daylight_music(Level *level)
{
    /* The music with a night mix there. "ml" and "uc" have none. */
    static const char mixes[][3] = {"al", "ct", "pl", "sk", "st", "uw", "wc"};
    const char *music = level->dynamicMusicName;
    int playing, kain, night, i;

    /* The old song plays until the new one loads. In Kain's, the variable
     * selects another piece. */
    playing = (music != NULL) && (musicInfo.state == MUSIC_STATE_IDLE) &&
              (_strnicmp(music, musicInfo.currentMusicName, 2) == 0);
    kain = playing && (_strnicmp(music, "kn", 2) == 0);
    night = enabled() && playing && (level->unitFlags & UNIT_OUTDOORS) && (GAMELOOP_GetTimeOfDay() == NIGHT);

    if (kain)
    {
        kain_music(night);
    }

    if (!kain || !night)
    {
        kainNight = 0;
    }

    for (i = 0; night && (i < (int)(sizeof(mixes) / sizeof(mixes[0]))); i++)
    {
        if (_strnicmp(music, mixes[i], 2) == 0)
        {
            return UNIT_EXTRA;
        }
    }

    return level->unitFlags & UNIT_EXTRA;
}

/* The two scenes of city9 wait for the night. Without the cycle they would play at a part
 * of the day that the player does not see. No script of the disc asks for the hour. */
int port_daylight_script(void)
{
    return (port_has_flag("-uncut") && !enabled()) ? NIGHT : GAMELOOP_GetTimeOfDay();
}

/* The save has no field for the time. The minute of the day goes in the bits
 * of its flags that the game does not use. It counts from noon, where the
 * clock starts. So a new game and a save without the time are at noon. */
#define SAVE_FLAGS          0xF
#define MINUTE_MS           6000    /* 60000 / gameTrackerX.multGameTime */

void port_daylight_save(void)
{
    if (enabled())
    {
        unsigned long minute = (gameTrackerX.currentTimeOfDayTime / MINUTE_MS) % 1440;

        GlobalSave->flags = (short)((GlobalSave->flags & SAVE_FLAGS) | (minute << SAVE_MINUTE_SHIFT) |
                                    (port_has_flag("-uncut") ? 0 : SAVE_NOT_UNCUT));
    }
}

void port_daylight_restore(void)
{
    if (enabled())
    {
        gameTrackerX.currentTimeOfDayTime = (((unsigned short)GlobalSave->flags & ~SAVE_NOT_UNCUT) >> SAVE_MINUTE_SHIFT) * MINUTE_MS;

        /* The first units load before the next frame. */
        GAMELOOP_CalcGameTime();
    }
}
