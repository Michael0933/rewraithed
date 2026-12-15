/*
 * The game heap.
 *
 * On the PSX the heap (MEMPACK) starts right after the executable
 * (overlayAddress) and runs to the top of main RAM. Here it occupies the
 * PSX-style RAM view mapped at 0x80000000 (port/src/native/psx_memory_win32.c),
 * so everything the game loads gets PSX-style addresses.
 */
#include "common.h"
#include "port/memory_map.h"
#include "Game/MEMPACK.h"

void *overlayAddress = (void *)(uintptr_t)PORT_HEAP_START;
long port_heap_size = PORT_HEAP_END - PORT_HEAP_START;

/* With RetroAchievements on (achievements.c): the US release's own heap, from
 * the end of its executable (overlayAddress there) to the top of its 2 MB,
 * less the 4 KB MEMPACK_Init leaves. RetroAchievements sees the PlayStation's
 * 2 MB only, and its set follows pointers into the heap. Before MEMPACK_Init. */
static int retail_heap;

void port_memory_retail_heap(void)
{
    retail_heap = 1;
    overlayAddress = (void *)(uintptr_t)0x800DD3A4u;
    port_heap_size = (long)((PORT_PSX_RAM + 0x200000u - 0x1000u) - 0x800DD3A4u);
}

/* GAMELOOP's primitive pools (fixup), which the port makes larger than the US
 * release did (for the Dreamcast models). With the heap at its US release
 * size they would not leave it the room it had, so they go right above it,
 * into the PSX RAM view the heap no longer uses (out of the 2 MB
 * RetroAchievements reads, which never looks at them). */
void *port_prim_base(long size)
{
    if (retail_heap && (size <= (long)(PORT_HEAP_END - (PORT_PSX_RAM + 0x200000u))))
    {
        return (void *)(uintptr_t)(PORT_PSX_RAM + 0x200000u);
    }

    return MEMPACK_Malloc(size, MEMORY_TYPE_GAME_STATIC);
}
