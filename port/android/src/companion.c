/* WebAssembly side of the Thor companion. Only the game thread touches game objects. */
#include "common.h"
#include "Game/GLYPH.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/STREAM.h"

extern MainTracker mainTrackerX;
extern GameTracker gameTrackerX;
extern void *port_ra_raziel(void);
extern const char *port_region_of(const char *unit);
extern void host_player_status(const int *state, const char *room, const char *region);
extern int host_glyph_request(void);
extern int host_panel_icons(const unsigned short *vram, const void *textures, const void *colors);
extern unsigned short vram[];

/* Same layout as the array read by ThorPanel. Costs occupy the last seven words. */
static int state[20];
static int have_icons;

void port_panel_glyphs(Instance *instance)
{
    GlyphData *wheel = instance->extraData;
    const GlyphTuneData *tune = instance->object->data;
    int request = host_glyph_request();
    int open = wheel->glyph_open && wheel->process == _GlyphSelectProcess;
    state[11] = state[12] = 0;
    if (!tune || !instance->parent || instance->parent != gameTrackerX.playerInstance)
        return;
    if (!have_icons)
    {
        /* FX_MakeGlyphIcon uses the first seven consecutive textures of model 0. */
        _Static_assert(sizeof(TextureMT3) == 16 && sizeof(POLY_2G4) == 68, "PSX HUD layout");
        have_icons = host_panel_icons(vram, FX_GetTextureObject(instance->object, 0, 0), tune->color_array);
    }
    for (int i = 0; i < 7; ++i)
        state[13 + i] = tune->glyph_costs[i];
    if (!open)
        return;

    /* Select only. The original confirm handler enforces realm, energy and casting rules. */
    if (request >= 1 && request <= 7 && gameTrackerX.gameMode != 6 &&
        (INSTANCE_Query(instance->parent, queryRazielAbilities) & (1u << (17 + request))))
    {
        int steps = (request - wheel->selectedGlyph + 7) % 7;
        wheel->glyph_movement = steps <= 3 ? 1 : -1;
        wheel->selectedGlyph = request;
        wheel->target_glyph_rotation = (request - 1) * 585;
    }
    state[11] = wheel->selectedGlyph;
    state[12] = (INSTANCE_Query(instance->parent, queryGlyphStatus) >> 18) & 127;
}

void port_panel_publish(void)
{
    const Player *p = port_ra_raziel();
    int plane = (mainTrackerX.mainState == 1 && gameTrackerX.playerInstance) ? p->CurrentPlane : 0;
    StreamUnit *unit = plane ? STREAM_GetStreamUnitWithID(gameTrackerX.StreamUnitID) : NULL;
    const char *room = unit ? unit->baseAreaName : "";
    const char *region = port_region_of(room);
    state[0] = plane;
    /* Match FX_Health_Spiral. The bottom 100000 belong to the Spectral realm. */
    state[1] = p->HitPoints - (plane == 1 ? 100000 : 0);
    state[2] = plane == 1 ? p->HealthScale * 100000 : 100000;
    state[3] = p->GlyphManaBalls;
    state[4] = p->GlyphManaMax;
    state[5] = p->HealthBalls;
    state[6] = (p->Abilities >> 18) & 63;
    state[7] = gameTrackerX.currentTime;
    state[8] = p->Abilities;
    state[9] = unit ? unit->StreamUnitID : -1;
    state[10] = unit && WARPGATE_GetWarpRoomIndex(unit->baseAreaName) >= 0 ? (unit->flags & 8 ? 2 : 1) : 0;
    if (!plane)
    {
        for (int i = 11; i < 20; ++i) state[i] = 0;
        host_glyph_request();
    }
    host_player_status(state, room, region ? region : "Nosgoth");
}
