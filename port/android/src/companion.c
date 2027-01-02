/* WebAssembly side of the Thor companion. Only the game thread touches game objects. */
#include "common.h"
#include "panel_state.h"
#include "game_folders.h"
#include "proto_disc.h"
#include "uncut_spirit.h"
#include "uncut_glyphs.h"
#include "Game/GLYPH.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/STREAM.h"
#include "Game/SAVEINFO.h"
#include "Game/OBTABLE.h"

extern MainTracker mainTrackerX;
extern GameTracker gameTrackerX;
extern void *port_ra_raziel(void);
extern const char *port_region_of(const char *unit);
extern void host_player_status(const int *state, const char *room, const char *region);
extern int host_glyph_request(void);
extern int host_panel_icons(const unsigned short *vram, const void *textures, const void *colors);
extern unsigned short vram[];

/* Same layout as the array read by ThorPanel. Costs occupy words 13-20. A positive Spirit cost enables the eighth slot. */
static int state[PANEL_WORDS];
extern void port_map_update(StreamUnit *unit, int *state);

/* Journal identity follows the save contents, including when a slot is reused.
 * 21-22: fingerprint, 23: new-game/load generation, 24: save generation. */
void port_panel_save(const void *data, int bytes, int event)
{
    const unsigned char *src = data;
    unsigned long long id = 0;
    if (src && bytes > 0 && bytes <= SAVE_DATABYTES - 384)
    {
        id = 14695981039346656037ULL;
        for (int i = 0; i < bytes; ++i)
            id = (id ^ src[i]) * 1099511628211ULL;
    }
    state[21] = (int)id;
    state[22] = (int)(id >> 32);
    ++state[event == 2 ? 24 : 23];
}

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

extern int port_panel_fx_busy(void);
extern void _GlyphSwitchProcess(Instance *, void (*)());
extern Instance *razGetHeldWeapon(void);
extern int StateHandlerDecodeHold(int *, int *);
extern void StateHandlerGlyphs(CharacterState *, int, intptr_t);
static int touch_slot, accepted_slot;

/* Queue the spell until all three character sections have entered the state.
 * Switching sections purges their old event queues. */
void port_panel_accept(int slot)
{
    accepted_slot = slot;
}

/* Check again after any movement transition. Use the same restrictions as
 * _GlyphSelectProcess without entering its presentation or slowing time. */
int port_panel_ready(Instance *instance, int slot)
{
    if (!instance || !instance->extraData || !instance->object || !instance->object->data ||
        slot < 1 || slot > port_uncut_glyphs() || gameTrackerX.gameMode == 6 || port_panel_fx_busy() ||
        STREAM_IsMorphInProgress()) return 0;
    Instance *hero = instance->parent;
    const Player *p = port_ra_raziel();
    GlyphData *wheel = instance->extraData;
    GlyphTuneData *tune = instance->object->data;
    unsigned bit = 1u << (17 + slot);
    return hero && hero == gameTrackerX.playerInstance &&
        /* Generic remains installed after the spell animation has finished. */
        (wheel->process == _GlyphSelectProcess || p->State.SectionList[0].Process != StateHandlerGlyphs) &&
        STREAM_GetLevelWithID(hero->currentStreamUnitID) &&
        !INSTANCE_Query(hero, queryPlayerInPuppetShow) &&
        (INSTANCE_Query(hero, queryRazielAbilities) & bit) &&
        (INSTANCE_Query(hero, queryGlyphStatus) & bit) &&
        (int)INSTANCE_Query(hero, 32) >= port_uncut_glyph_cost(tune->glyph_costs, slot);
}

static void port_panel_cast(Instance *instance, int slot)
{
    GlyphData *wheel = instance->extraData;
    wheel->selectedGlyph = slot;
    wheel->target_glyph_rotation = wheel->glyph_rotation = port_uncut_glyph_rotation(slot);
    _GlyphSwitchProcess(instance, _GlyphGenericProcess);
}

static void panel_name(int word, const Instance *instance)
{
    const char *name = instance && instance->object ? instance->object->name : NULL;
    if (name) memcpy(&state[word], name, 8);
}

/* Inside the normal input poll the engagement list is live. Copy only fixed
 * width object names, never the game pointers. DecodeHold is read-only. */
int port_panel_input(void)
{
    const Player *p = port_ra_raziel();
    unsigned mask = p->Senses.EngagedMask;
    int slot = touch_slot;
    touch_slot = 0;
    memset(&state[25], 0, 8 * sizeof(int));
    if (gameTrackerX.gameMode == 6 || !gameTrackerX.playerInstance) return 0;
    Instance *weapon = razGetHeldWeapon();
    if (weapon == p->soulReaver && weapon)
        state[30] = 1;
    else if (weapon)
        panel_name(27, weapon);
    if ((mask & 0x340) && p->Senses.EngagedList)
    {
        int index = (mask & 0x200) ? 9 : (mask & 0x100) ? 8 : 6;
        Instance *target = p->Senses.EngagedList[index].instance;
        if (target)
        {
            panel_name(25, target);
            /* Same MonsterAttributes signature checked by MON_DefaultInit. */
            const MonsterAttributes *attributes = target->data;
            if (target != gameTrackerX.playerInstance && attributes &&
                attributes->magicnum == 0xACE00065 && target->extraData)
            {
                const MonsterVars *mv = target->extraData;
                state[31] = mv->hitPoints;
                state[32] = mv->maxHitPoints;
            }
            int message = 0, data = 0;
            if (StateHandlerDecodeHold(&message, &data) && (data || message == 0x800010 || message == 0x80000))
                state[29] = message;
        }
    }
    return slot && port_panel_ready(p->GlyphSystem, slot) ? slot : 0;
}

void port_panel_glyphs(Instance *instance)
{
    GlyphData *wheel = instance->extraData;
    const GlyphTuneData *tune = instance->object->data;
    int request = host_glyph_request();
    int accepted = accepted_slot;
    accepted_slot = touch_slot = 0;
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
    int count = port_uncut_glyphs();
    /* One-based glyph IDs in menu order. Zero marks the unused retail slot. */
    state[PANEL_GLYPH_ORDER + 7] = 0;
    for (int i = 0; i < count; ++i)
        state[PANEL_GLYPH_ORDER + i] = port_uncut_slot_glyph(i);
    for (int i = 0; i < count; ++i)
        state[13 + i] = port_uncut_glyph_cost(tune->glyph_costs, i + 1);
    /* Query 19 dereferences the player level. During transfers it can be absent.
     * Publish availability even with the menu closed for the spiral shortcut. */
    if (gameTrackerX.gameMode == 6 || !STREAM_GetLevelWithID(instance->parent->currentStreamUnitID))
        return;
    state[12] = (INSTANCE_Query(instance->parent, queryGlyphStatus) >> 18) & ((1 << count) - 1);
    if (accepted)
    {
        port_panel_cast(instance, accepted);
        return;
    }
    if (request < 0 && request >= -count && port_panel_ready(instance, -request))
    {
        if (open) port_panel_cast(instance, -request);
        else touch_slot = -request;
        return;
    }
    if (!open) return;

    /* Swipes still steer the physical ring when it is open. */
    if (request >= 1 && request <= count &&
        (INSTANCE_Query(instance->parent, queryRazielAbilities) & (1u << (17 + request))))
    {
        int target = port_uncut_glyph_rotation(request);
        int distance = (target - port_uncut_glyph_rotation(wheel->selectedGlyph)) & 4095;
        wheel->glyph_movement = distance <= 2048 ? 1 : -1;
        wheel->selectedGlyph = request;
        wheel->target_glyph_rotation = target;
    }
    state[11] = wheel->selectedGlyph;

}

extern long port_warp_count(void);
extern STracker StreamTracker;

static void capture_gate_atlas(void)
{
    extern void host_gate_atlas(const unsigned short *pixels);
    char folder[512], image[512];
    game_folder(FOLDER_DISC, folder, sizeof(folder));
    if (!proto_disc_image_in(folder, image, sizeof(image))) return;
    ProtoBigFile *disc = proto_bigfile_open(image);
    if (!disc) return;
    long size = 0;
    unsigned char *crm = proto_bigfile_read(disc, "\\kain2\\area\\under\\bin\\under3.crm", &size);
    if (crm && size == 36 + 512 * 256 * 2)
        host_gate_atlas((const unsigned short *)(crm + 36));
    free(crm);
    proto_bigfile_close(disc);
}

/* Retail Level.streamUnitID in WarpRoomArray order. WARPGATE_IsItActive
 * reads puzzle 1, variable 0. Check loaded rooms too, since changes there
 * may not yet be serialized. Learn the two optional mod IDs when loaded. */
static void panel_gates(void)
{
    static int ids[16] = {-9232, 15047, 7004, 1001, 3410, -4741, -4737,
        6454, 390, 21425, 1871, 7032, -26875, -23379};
    static int attempted;
    if (!attempted)
    {
        attempted = 1;
        capture_gate_atlas();
    }
    /* Retail eaggotu intro IDs. Mana capacity also increases when learning
     * spells, so use the same persistent pickup bits as INSTANCE_PlainDeath. */
    static const int upgrades[] = {4202, 5211, 2218, 2334, 2598};
    state[35] = 0;
    for (int i = 0; i < 5; ++i)
        if (SAVE_IsUniqueIDDeadDead(upgrades[i])) state[35] |= 1 << i;

    int count = port_warp_count();
    int active = 0;
    for (int i = 0; i < 16; ++i)
    {
        StreamUnit *unit = &StreamTracker.StreamList[i];
        if (unit->used != 2 || !(unit->flags & 1)) continue;
        int gate = WARPGATE_GetWarpRoomIndex(unit->baseAreaName);
        if (gate < 0 || gate >= count) continue;
        ids[gate] = unit->StreamUnitID;
        if (unit->flags & 8) active |= 1 << gate;
    }
    for (int i = 0; i < count; ++i)
    {
        if (!ids[i] || (active & (1 << i))) continue;
        SavedBasic *e = SAVE_GetSavedEvent(ids[i], 1);
        if (!e) continue;
        int unlocked = e->savedID == SAVED_ID_EVENT ? ((SavedEvent *)e)->eventVariables[0]
            : ((SavedEventSmallVars *)e)->eventVariables[0];
        if (unlocked == 1) active |= 1 << i;
    }
    state[33] = count;
    state[34] = (gameTrackerX.streamFlags & 0x400000) ? (1 << count) - 1 : active;
}

extern int host_warp_request(void);
extern WarpGateLoadInformation WarpGateLoadInfo;
/* Positive 1..16 previews a room, its negative confirms that exact room.
 * Discard input during transitions. Never replay a swipe after a load. */
int port_panel_warp_input(int pad)
{
    int request = host_warp_request();
    if (!request || (pad & 0xF) || !WARPGATE_IsWarpgateInUse() || gameTrackerX.gameMode == 6)
        return 0;
    if (request == 17) return -1;
    if (!WARPGATE_IsWarpgateReady()) return 0;
    if (request < 0)
        return request == -(CurrentWarpNumber + 1) && WARPGATE_IsWarpgateUsable();

    int target = request - 1;
    if (WarpGateLoadInfo.warpFaceInstance && target < port_warp_count()
        && target != CurrentWarpNumber && target != WARPGATE_GetWarpRoomIndex(gameTrackerX.baseAreaName)) {
        /* Use the normal sound, cover fade and unloading of the previous room.
         * The new room isn't read until the cover has closed. */
        WARPGATE_IncrementIndex();
        CurrentWarpNumber = target;
    }
    return 0;
}

void port_panel_publish(void)
{
    const Player *p = port_ra_raziel();
    int plane = (mainTrackerX.mainState == 1 && gameTrackerX.playerInstance) ? p->CurrentPlane : 0;
    StreamUnit *unit = plane ? STREAM_GetStreamUnitWithID(gameTrackerX.StreamUnitID) : NULL;
    const char *room = unit ? unit->baseAreaName : "";
    const char *region = port_region_of(room);
    static int nextGatePoll;
    if (unit && (!state[0] || state[9] != unit->StreamUnitID || --nextGatePoll <= 0))
    {
        panel_gates();
        nextGatePoll = 30;
    }
    int in_gate = plane && WARPGATE_IsWarpgateInUse() && gameTrackerX.gameMode != 6;
    state[PANEL_WARP] = in_gate ? CurrentWarpNumber + 1 : 0;
    state[PANEL_WARP_HOME] = in_gate ? WARPGATE_GetWarpRoomIndex(gameTrackerX.baseAreaName) : -1;
    state[PANEL_WARP_STATUS] = !in_gate || !WARPGATE_IsWarpgateReady() ? 0 :
                               WARPGATE_IsWarpgateUsable() ? 2 : 1;
    if (!in_gate) host_warp_request();
    state[0] = plane;
    /* Match FX_Health_Spiral. The bottom 100000 belong to the Spectral realm. */
    state[1] = p->HitPoints - (plane == 1 ? 100000 : 0);
    state[2] = plane == 1 ? p->HealthScale * 100000 : 100000;
    state[3] = p->GlyphManaBalls;
    state[4] = p->GlyphManaMax;
    state[5] = p->HealthBalls;
    state[6] = (p->Abilities >> 18) & (state[20] ? 0xbf : 0x3f);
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
        accepted_slot = touch_slot = 0;
        memset(&state[25], 0, 8 * sizeof(int));
        host_glyph_request();
    }
    state[PANEL_TIME_OF_DAY] = plane ? (int)gameTrackerX.timeOfDay : -1;
    state[PANEL_HUMAN_OPINION] = (plane && GlobalSave) ? (int)GlobalSave->humanOpinionOfRaziel : 0;
    port_map_update(unit, state);
    host_player_status(state, room, region ? region : "Nosgoth");
}
