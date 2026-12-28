/* WebAssembly side of the Thor companion. Only the game thread touches game objects. */
#include "common.h"
#include "Game/GLYPH.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/STREAM.h"
#include "Game/OBTABLE.h"

extern MainTracker mainTrackerX;
extern GameTracker gameTrackerX;
extern void *port_ra_raziel(void);
extern const char *port_region_of(const char *unit);
extern void host_player_status(const int *state, const char *room, const char *region);
extern int host_glyph_request(void);
extern int host_panel_icons(const unsigned short *vram, const void *textures, const void *colors);
extern unsigned short vram[];

/* Same layout as the array read by ThorPanel. Costs occupy words 13-19. */
static int state[21];
static int have_icons;
extern int host_panel_slice(const unsigned short *pixels);

/* HUD_Draw rotates object 24 a quarter turn around X, then in steps of
 * 72 degrees around Z. Cache one front-facing wedge about its pivot. */
static void capture_slice(void)
{
    static int ready;
    static unsigned short pixels[96 * 96];
    Object *obj = (Object *)objectAccess[24].object;
    if (ready || !obj || !obj->modelList || !obj->modelList[0]) return;
    Model *m = obj->modelList[0];
    int radius = 0, visible = 0;
    for (int i = 0; i < m->numVertices; ++i)
    {
        Vertex a = m->vertexList[i].vertex;
        int r2 = a.x * a.x + a.z * a.z;
        if (r2 > radius) radius = r2;
    }
    if (!radius) return;
    float scale = 47.0f / __builtin_sqrtf(radius);
    /* The ordering table draws the last submitted face first. */
    for (int i = m->numFaces - 1; i >= 0; --i)
    {
        MFace *face = &m->faceList[i];
        TextureMT3 *t = (TextureMT3 *)face->color;
        Vertex a = m->vertexList[face->face.v0].vertex;
        Vertex b = m->vertexList[face->face.v1].vertex;
        Vertex c = m->vertexList[face->face.v2].vertex;
        int bx = b.x - a.x, by = a.z - b.z, cx = c.x - a.x, cy = a.z - c.z;
        int det = bx * cy - by * cx;
        if (det >= 0 || !t) continue;
        int depth = (t->tpage >> 7) & 3;
        if (depth == 3) continue;
        int bits = 4 << depth, per = 16 / bits;
        for (int y = 0; y < 96; ++y)
        for (int x = 0; x < 96; ++x)
        {
            float dx = (x - 47.5f) / scale - a.x, dy = (y - 47.5f) / scale + a.z;
            float s = (dx * cy - dy * cx) / det, q = (dy * bx - dx * by) / det;
            if (s < 0 || q < 0 || s + q > 1) continue;
            int u = t->u0 + s * (t->u1 - t->u0) + q * (t->u2 - t->u0) + .5f;
            int v = t->v0 + s * (t->v1 - t->v0) + q * (t->v2 - t->v0) + .5f;
            unsigned word = vram[((t->tpage & 16) * 16 + v) * 1024 + (((t->tpage & 15) * 64 + u / per) & 1023)];
            int index = (word >> ((u % per) * bits)) & ((1 << bits) - 1);
            unsigned short color = depth == 2 ? index :
                vram[((t->clut >> 6) & 511) * 1024 + (((t->clut & 63) * 16 + index) & 1023)];
            if (color)
            {
                pixels[y * 96 + x] = color;
                visible++;
            }
        }
    }
    if (visible) ready = host_panel_slice(pixels);
}

void port_panel_glyphs(Instance *instance)
{
    GlyphData *wheel = instance->extraData;
    const GlyphTuneData *tune = instance->object->data;
    int request = host_glyph_request();
    int open = wheel->glyph_open && wheel->process == _GlyphSelectProcess;
    state[11] = state[12] = state[20] = 0;
    if (!tune || !instance->parent || instance->parent != gameTrackerX.playerInstance)
        return;
    capture_slice();
    if (!have_icons)
    {
        /* FX_MakeGlyphIcon uses the first seven consecutive textures of model 0. */
        _Static_assert(sizeof(TextureMT3) == 16 && sizeof(POLY_2G4) == 68, "PSX HUD layout");
        have_icons = host_panel_icons(vram, FX_GetTextureObject(instance->object, 0, 0), tune->color_array);
    }
    for (int i = 0; i < 7; ++i)
        state[13 + i] = tune->glyph_costs[i];
    /* Query 19 dereferences the player level. During transfers it can be absent.
     * Publish availability even with the menu closed for the spiral shortcut. */
    if (gameTrackerX.gameMode == 6 || !STREAM_GetLevelWithID(instance->parent->currentStreamUnitID))
        return;
    state[12] = (INSTANCE_Query(instance->parent, queryGlyphStatus) >> 18) & 127;
    if (!open)
        return;

    /* Positive requests select. Negative requests confirm only the settled selection. */
    if (request >= 1 && request <= 7 &&
        (INSTANCE_Query(instance->parent, queryRazielAbilities) & (1u << (17 + request))))
    {
        int steps = (request - wheel->selectedGlyph + 7) % 7;
        wheel->glyph_movement = steps <= 3 ? 1 : -1;
        wheel->selectedGlyph = request;
        wheel->target_glyph_rotation = (request - 1) * 585;
    }
    state[11] = wheel->selectedGlyph;
    state[20] = wheel->glyph_time == 4096 && wheel->glyph_rotation == wheel->target_glyph_rotation;
    if (request < 0 && request == -state[11] && state[20])
        INSTANCE_Post(instance, 0x80000000, 0);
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
    /* -1 locked, 0 dormant, positive IDs follow ReaverTuneData. */
    state[7] = -1;
    if (plane && (p->Abilities & 8))
    {
        const ReaverData *blade = p->soulReaver ? p->soulReaver->extraData : NULL;
        state[7] = blade && blade->ReaverOn && blade->ReaverTargetScale ? blade->CurrentReaver : 0;
    }
    state[8] = p->Abilities;
    state[9] = unit ? unit->StreamUnitID : -1;
    state[10] = unit && WARPGATE_GetWarpRoomIndex(unit->baseAreaName) >= 0 ? (unit->flags & 8 ? 2 : 1) : 0;
    if (!plane)
    {
        for (int i = 11; i < 21; ++i) state[i] = 0;
        host_glyph_request();
    }
    host_player_status(state, room, region ? region : "Nosgoth");
}
