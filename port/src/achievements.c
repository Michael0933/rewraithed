/*
 * RetroAchievements, casual mode only: the US release's PlayStation set
 * (game 11297) as it is. The client, its server calls and the hash are in
 * port/src/native/achievements_win32.c; this side decides whether it runs and
 * gives the set the PlayStation's memory as the US release laid it out.
 *
 * Off, for the whole session, in the July 14 prototype, with Earlier Areas or
 * Lost Levels loaded, when starting in an area of the launcher's Area list,
 * with any command-line option or launcher Parameter at all (-uncut, -area,
 * ...), with the debug menu unlocked, and from the moment a pause-menu cheat
 * code is entered: each changes what the set watches (units, abilities,
 * scripts) or hands out what it rewards. The launcher warns of these on Play.
 *
 * The memory: RetroAchievements reads the PlayStation's 2 MB of RAM as
 * $000000-$1FFFFF, and the scratchpad as $200000-$2003FF. The set reads
 * nine of the game's globals at the US release's addresses; here they are
 * the port's own variables, so each is listed below with its address there.
 * Everything else it reads it reaches through pointers into the heap, which
 * with achievements on sits where the US release had it
 * (port_memory_retail_heap) so that every pointer stays inside those 2 MB.
 * The game's structs are the US release's (the port is 32-bit, as was the
 * PlayStation), which the checks below keep so. The set knows Raziel's state
 * and the kind of a creature by the address of a function. So it reads the US
 * release's address there (ra_functions).
 *
 * The set is checked at the start of GAMELOOP_Process, and once more when
 * Raziel comes into another room, before the room's scripts run (fixup).
 */
#include <SDL.h>

#include <stddef.h>
#include <string.h>

#include "common.h"
#include "settings.h"
#include "Game/DEBUG.h"
#include "Game/MONSTER/HUMAN.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/RAZIEL/PUPPET.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "Game/SOUND.h"
#include "Overlays/wallcr/wallcr.h"
#include "port/cd_drive.h"
#include "port/memory_map.h"

extern GameTracker gameTrackerX;
extern MainTracker mainTrackerX;
extern WarpGateLoadInformation WarpGateLoadInfo;

int port_has_flag(const char *name);
int port_option_count(void);            /* pc_main.c */
const char *port_arg(const char *name);
void port_osd_note(const char *fmt, ...);
void port_memory_retail_heap(void);   /* memory.c */
void *port_ra_raziel(void);           /* fixup: RAZIEL.c's static Raziel */
void *port_ra_engaged(void);          /* fixup: RAZIEL.c's static EngagedList */

/* native/achievements_win32.c */
int port_ra_start(const char *user, const char *token, const char *exeName, const unsigned char *exe, unsigned int exeSize);
void port_ra_frame(int checks);
void port_ra_stop(void);

static int ra_on;
static int ra_last_vblank;

#if PORT_RETAIL
typedef char ra_check_gametracker[(sizeof(GameTracker) == 624) ? 1 : -1];
typedef char ra_check_maintracker[(sizeof(MainTracker) == 16) ? 1 : -1];
typedef char ra_check_player[(sizeof(Player) == 1468) ? 1 : -1];
typedef char ra_check_engaged[(sizeof(EngagedInstance) * 15 == 120) ? 1 : -1];
typedef char ra_check_warpgate[(sizeof(WarpGateLoadInformation) == 20) ? 1 : -1];
typedef char ra_check_level[(offsetof(GameTracker, level) == 0x28) ? 1 : -1];
typedef char ra_check_player_instance[(offsetof(GameTracker, playerInstance) == 0x2C) ? 1 : -1];
typedef char ra_check_pool[(offsetof(GameTracker, instancePool) == 0x38) ? 1 : -1];
typedef char ra_check_instance[(sizeof(Instance) == 0x268) ? 1 : -1];
#endif

#if PORT_RETAIL

/* the globals the set reads, at their addresses in the US release
 * (soul-re's config/retail/symbol_addrs.txt) */
typedef struct
{
    unsigned int address;
    unsigned int size;
    const void *(*where)(void);
} RaGlobal;

static const void *at_current_warp(void) { return &CurrentWarpNumber; }
static const void *at_global_save(void) { return &GlobalSave; }
static const void *at_debug_flags3(void) { return &debugRazielFlags3; }
static const void *at_game_tracker(void) { return &gameTrackerX; }
static const void *at_main_tracker(void) { return &mainTrackerX; }
static const void *at_warp_gate(void) { return &WarpGateLoadInfo; }
static const void *at_raziel(void) { return port_ra_raziel(); }
static const void *at_engaged(void) { return port_ra_engaged(); }

static const RaGlobal ra_globals[] = {
    { 0x0CF440, 4, at_current_warp },     /* CurrentWarpNumber */
    { 0x0CFAEC, 4, at_global_save },      /* GlobalSave (a pointer) */
    { 0x0CFDC4, 4, at_debug_flags3 },     /* debugRazielFlags3 */
    { 0x0D1010, 624, at_game_tracker },   /* gameTrackerX */
    { 0x0D1280, 16, at_main_tracker },    /* mainTrackerX */
    { 0x0D1960, 20, at_warp_gate },       /* WarpGateLoadInfo */
    { 0x0D5278, 1468, at_raziel },        /* Raziel (to PlayerData at 0x0D5834) */
    { 0x0D5988, 120, at_engaged },        /* EngagedList */
};

void StateHandlerPuppetShow(CharacterState *In, int CurrentSection, intptr_t Data);     /* RAZIEL.c */

/* the functions that the set knows, at their addresses in the US release */
static const struct
{
    unsigned int address;
    const void *function;
} ra_functions[] = {
    { 0x8009AA98, StateHandlerPuppetShow },
    { 0x8009AE34, StateHandlerMoveToPosition },
    { 0x800B12D0, RazielQuery },
    { 0x8007CDD8, HUMAN_Query },
    { 0x8007E414, MonsterQuery },
    { 0x80125E9C, WALLCR_Query },         /* in an overlay: where the set expects it */
};

/* a byte of the game's memory. In Raziel's state and in an instance's queryFunc
 * it is one of the US release's address */
static unsigned char ra_value(const unsigned char *at)
{
    const unsigned char *field = (const unsigned char *)&((Player *)port_ra_raziel())->State.SectionList[0].Process;
    Instance *instances = gameTrackerX.instancePool->instance;
    size_t offset = at - (const unsigned char *)instances;
    int i;

    if (offset < sizeof(gameTrackerX.instancePool->instance))
    {
        field = (const unsigned char *)&instances[offset / sizeof(Instance)].queryFunc;
    }

    if ((size_t)(at - field) < sizeof(void *))
    {
        for (i = 0; i < (int)(sizeof(ra_functions) / sizeof(ra_functions[0])); i++)
        {
            if (*(const void *const *)field == ra_functions[i].function)
            {
                return ((const unsigned char *)&ra_functions[i].address)[at - field];
            }
        }
    }

    return *at;
}

#define RA_HEAP_START  0x0DD3A4u
#define RA_RAM_END     0x200000u
#define RA_SCRATCH_END 0x200400u

static unsigned char ra_byte(unsigned int address)
{
    int i;

    for (i = 0; i < (int)(sizeof(ra_globals) / sizeof(ra_globals[0])); i++)
    {
        if ((address - ra_globals[i].address) < ra_globals[i].size)
        {
            return ra_value((const unsigned char *)ra_globals[i].where() + (address - ra_globals[i].address));
        }
    }

    if ((address >= RA_HEAP_START) && (address < RA_RAM_END))
    {
        return ra_value((const unsigned char *)(uintptr_t)(PORT_PSX_RAM + address));
    }

    if ((address >= RA_RAM_END) && (address < RA_SCRATCH_END))
    {
        return *(const unsigned char *)(uintptr_t)(PORT_PSX_SCRATCHPAD + (address - RA_RAM_END));
    }

    /* the kernel's RAM and the rest of the executable: the set reads address
     * 0 as a zero only */
    return 0;
}

/* rc_client's memory reads (native/achievements_win32.c) */
unsigned int port_ra_read(unsigned int address, unsigned char *buffer, unsigned int count)
{
    unsigned int i;

    if ((address >= RA_SCRATCH_END) || (count > (RA_SCRATCH_END - address)))
    {
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        buffer[i] = ra_byte(address + i);
    }

    return count;
}

#else

unsigned int port_ra_read(unsigned int address, unsigned char *buffer, unsigned int count)
{
    (void)address;
    (void)buffer;
    (void)count;
    return 0;
}

#endif

/* why achievements stay off this session, or NULL */
static const char *ra_off_reason(void)
{
#if !PORT_RETAIL
    return "the July 14 prototype";
#else
    if ((port_arg("-earlierareas") != NULL) || (port_settings.earlierAreas[0] != '\0'))
    {
        return "Earlier Areas or Lost Levels";
    }

    if (port_settings.area[0] != '\0')
    {
        return "a starting area chosen";
    }

    if (port_option_count() > 0)
    {
        return "command-line options";
    }

    /* Debug builds only: a Release build has no debug menu, whatever the
     * settings say (main_hooks.c) */
#if !defined(NDEBUG)
    if (port_settings.debugMenu)
    {
        return "the debug menu";
    }
#endif

    return NULL;
#endif
}

/* The boot executable, as RetroAchievements hashes a PlayStation disc: found
 * in the root directory of the disc's ISO 9660 file system. */
static unsigned char *ra_read_exe(const char *name, unsigned int *size)
{
    unsigned char sector[2048];
    unsigned char *exe;
    unsigned int dirLba, dirSize, offset, lba;
    size_t nameLen = strlen(name);

    if (!port_cd_read_data(16, sector) || (memcmp(sector + 1, "CD001", 5) != 0))
    {
        return NULL;
    }

    dirLba = sector[156 + 2] | (sector[156 + 3] << 8) | (sector[156 + 4] << 16) | ((unsigned int)sector[156 + 5] << 24);
    dirSize = sector[156 + 10] | (sector[156 + 11] << 8) | (sector[156 + 12] << 16) | ((unsigned int)sector[156 + 13] << 24);

    for (lba = dirLba; lba < dirLba + (dirSize + 2047) / 2048; lba++)
    {
        if (!port_cd_read_data((int)lba, sector))
        {
            return NULL;
        }

        for (offset = 0; (offset < 2048) && (sector[offset] != 0); offset += sector[offset])
        {
            const unsigned char *rec = sector + offset;
            unsigned int fileLba, fileSize, i;

            if ((rec[32] < nameLen) || (memcmp(rec + 33, name, nameLen) != 0) ||
                ((rec[32] != nameLen) && (rec[33 + nameLen] != ';')))
            {
                continue;
            }

            fileLba = rec[2] | (rec[3] << 8) | (rec[4] << 16) | ((unsigned int)rec[5] << 24);
            fileSize = rec[10] | (rec[11] << 8) | (rec[12] << 16) | ((unsigned int)rec[13] << 24);

            if ((fileSize == 0) || (fileSize > 0x200000))
            {
                return NULL;
            }

            exe = (unsigned char *)SDL_malloc(((fileSize + 2047) / 2048) * 2048);

            for (i = 0; i < (fileSize + 2047) / 2048; i++)
            {
                if ((exe == NULL) || !port_cd_read_data((int)(fileLba + i), exe + i * 2048))
                {
                    SDL_free(exe);
                    return NULL;
                }
            }

            *size = fileSize;
            return exe;
        }
    }

    return NULL;
}

/* pc_main.c, with the disc open and before the game starts (the heap moves) */
void port_achievements_init(void)
{
    const char *off;
    unsigned char *exe;
    unsigned int size;

    if (!port_settings.achievements || (port_settings.raUser[0] == '\0') || (port_settings.raToken[0] == '\0'))
    {
        return;
    }

    off = ra_off_reason();

    if (off != NULL)
    {
        printf("[rewraithed] RetroAchievements: off with %s\n", off);
        return;
    }

    exe = ra_read_exe("SLUS_007.08", &size);

    if (exe == NULL)
    {
        printf("[rewraithed] RetroAchievements: off, the disc is not the US release\n");
        return;
    }

    port_memory_retail_heap();

    ra_on = port_ra_start(port_settings.raUser, port_settings.raToken, "SLUS_007.08", exe, size);
    ra_last_vblank = VSync(-1);

    SDL_free(exe);
}

/* each frame (GAMELOOP_Process): the set is checked once per vblank, as an
 * emulator does, so that its frame counts and deltas mean what they did */
void port_achievements_frame(void)
{
    int now, checks;

    if (!ra_on)
    {
        return;
    }

    now = VSync(-1);
    checks = now - ra_last_vblank;
    ra_last_vblank = now;

    if (checks < 1)
    {
        checks = 1;
    }
    else if (checks > 4)
    {
        checks = 4;
    }

    port_ra_frame(checks);
}

/* DEBUG.c's process_cheat_codes, when a code is entered (fixup) */
void port_achievements_cheat(void)
{
    if (!ra_on)
    {
        return;
    }

    ra_on = 0;
    port_ra_stop();
    port_osd_note("Achievements off: cheat code used");
}

/* an unlock (native/achievements_win32.c): the sound the game makes when it
 * takes a cheat code (DEBUG.c's process_cheat_codes) */
void port_achievements_unlock_sound(void)
{
    SndPlayVolPan(21, 80, 64, 50);
}
