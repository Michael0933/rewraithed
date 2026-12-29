/* A top-down survey of the current terrain and its live stream connections.
 * Run on the game thread only. Local coordinates survive world relocation. */
#include "common.h"
#include "room_map.h"
#include "Game/SAVEINFO.h"
#include "uncut_spirit.h"
#include <SDL.h>
#include <string.h>

extern GameTracker gameTrackerX;
extern STracker StreamTracker;

/* RoomMap.java: id, realm, load generation, exit count, end of current
 * room. Exits are xyz and 16 bytes of name. Triangles have three xy
 * pairs, three elevations and packed vertex light (-1 for a wall).
 * Neighbouring rooms contribute only floors, after the current room. */
enum { MAX_EXITS = 32, MAX_FACES = 32768, WORDS = 5 + 7 * MAX_EXITS + 10 * MAX_FACES };
static int snapshot[WORDS];

static int light(const TVertex *v)
{
    return (v->r0 + 2 * v->g0 + v->b0) / 4;
}

static int survey(const Terrain *terrain, const Position *origin, int at, int current)
{
    if (!terrain || !terrain->vertexList || !terrain->faceList || !terrain->BSPTreeArray)
        return at;
    for (int i = 0; i < terrain->numBSPTrees; ++i)
    {
        const BSPTree *tree = &terrain->BSPTreeArray[i];
        if (tree->ID < 0 || !tree->startLeaves || !tree->endLeaves) continue;
        int dx = tree->globalOffset.x - origin->x;
        int dy = tree->globalOffset.y - origin->y;
        int dz = tree->globalOffset.z - origin->z;
        for (const BSPLeaf *leaf = tree->startLeaves; leaf < tree->endLeaves; ++leaf)
        {
            if (!leaf->faceList || leaf->numFaces <= 0 ||
                leaf->faceList < terrain->faceList ||
                leaf->faceList + leaf->numFaces > terrain->faceList + terrain->numFaces) continue;
            for (int j = 0; j < leaf->numFaces; ++j)
            {
                if (at + 10 > WORDS) return at;
                const Face *f = &leaf->faceList[j].face;
                if (f->v0 >= terrain->numVertices || f->v1 >= terrain->numVertices ||
                    f->v2 >= terrain->numVertices) continue;
                const Vertex *a = &terrain->vertexList[f->v0].vertex;
                const Vertex *b = &terrain->vertexList[f->v1].vertex;
                const Vertex *c = &terrain->vertexList[f->v2].vertex;
                // Use the actual morphed vertices, as COLLIDE_MakeNormal does.
                float ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z;
                float vx = c->x - a->x, vy = c->y - a->y, vz = c->z - a->z;
                float nx = uy*vz - uz*vy, ny = uz*vx - ux*vz, nz = ux*vy - uy*vx;
                int wall = nx*nx + ny*ny > 3*nz*nz;
                if (wall ? !current : nz <= 0) continue;
                snapshot[at++] = a->x + dx;
                snapshot[at++] = a->y + dy;
                snapshot[at++] = b->x + dx;
                snapshot[at++] = b->y + dy;
                snapshot[at++] = c->x + dx;
                snapshot[at++] = c->y + dy;
                snapshot[at++] = a->z + dz;
                snapshot[at++] = b->z + dz;
                snapshot[at++] = c->z + dz;
                snapshot[at++] = wall ? -1 : light(&terrain->vertexList[f->v0]) |
                    (light(&terrain->vertexList[f->v1]) << 8) | (light(&terrain->vertexList[f->v2]) << 16);
            }
        }
    }
    return at;
}

int port_map_track(StreamUnit *unit, MapPosition *pos)
{
    Instance *player = gameTrackerX.playerInstance;
    Terrain *terrain = unit && unit->level ? unit->level->terrain : NULL;
    if (!player || !terrain || !terrain->BSPTreeArray || terrain->numBSPTrees <= 0) return 0;
    const Position *origin = &terrain->BSPTreeArray[0].globalOffset;
    pos->x = player->position.x - origin->x;
    pos->y = player->position.y - origin->y;
    pos->z = player->position.z - origin->z;
    pos->heading = player->rotation.z & 4095;
    pos->streams = 0;
    // Invalidate a survey as neighbours finish streaming or the realm changes.
    for (int i = 0; i < 16; ++i)
        if (StreamTracker.StreamList[i].used == 2) pos->streams |= 1 << i;
    if (STREAM_IsMorphInProgress()) pos->streams |= 1 << 16;
    return 1;
}

/* Intros survive when a scripted pickup is waiting to spawn. Cache positions
 * only, never pointers into rooms that may stream out between frames. */
static void scan_pickups(MapPickups *items, const Level *level, const Position *origin)
{
    static const char *const names[] = {
        "gforce", "gstone", "gsound", "gwater", "gfire", "gsnlght", NULL, "ispirit"
    };
    if (!level->introList) return;
    for (int i = 0; i < level->numIntros; ++i)
    {
        const Intro *intro = &level->introList[i];
        if (intro->UniqueID < 0) continue;
        int type = MAP_FIRST_GLYPH;
        unsigned ability = 0;
        if (!SDL_strcasecmp(intro->name, "healthu")) type = MAP_HEALTH_PIECE;
        else if (!SDL_strcasecmp(intro->name, "eaggotu")) type = MAP_ENERGY_UPGRADE;
        else
        {
            for (int j = 0; j < (int)SDL_arraysize(names); ++j)
                if (names[j] && !SDL_strcasecmp(intro->name, names[j]))
                {
                    type = MAP_FIRST_GLYPH + j;
                    ability = 1u << (18+j);
                    break;
                }
            if (!ability || (ability == ABILITY_SPIRIT_GLYPH && port_uncut_glyphs() != 8)) continue;
        }
        /* An altar can contain several instances for the same spell. */
        int j = 0;
        while (j < items->count && items->markers[j].id != intro->UniqueID &&
               (!ability || items->markers[j].ability != ability)) ++j;
        if (j < items->count) continue;
        if (items->count == SDL_arraysize(items->markers)) return;
        MapPickup *m = &items->markers[items->count++];
        m->x = intro->position.x - origin->x;
        m->y = intro->position.y - origin->y;
        m->z = intro->position.z - origin->z;
        m->id = intro->UniqueID;
        m->type = type;
        m->ability = ability;
        m->taken = 0;
    }
}

int port_map_refresh_pickups(MapPickups *items, unsigned abilities)
{
    int changed = 0;
    for (int i = 0; i < items->count; ++i)
    {
        MapPickup *m = &items->markers[i];
        int taken = m->ability ? (abilities & m->ability) != 0 : SAVE_IsUniqueIDDeadDead(m->id);
        /* The Uncut health piece in huba16 moved from huba18. */
        if (m->type == MAP_HEALTH_PIECE && (m->id == 4194 || m->id == 6453))
            taken |= SAVE_IsUniqueIDDeadDead(m->id == 4194 ? 6453 : 4194);
        changed |= taken != m->taken;
        m->taken = taken;
    }
    return changed;
}

const int *port_map_survey(StreamUnit *unit, int plane, int generation, int *length,
                           MapPickups *items)
{
    const Terrain *terrain = unit->level->terrain;
    const Position *origin = &terrain->BSPTreeArray[0].globalOffset;

    long *list = terrain->StreamUnits;
    int count = list && *list > 0 && *list <= MAX_EXITS ? *list : 0;
    const StreamUnitPortal *exits = count ? (const StreamUnitPortal *)(list + 1) : NULL;
    snapshot[0] = unit->StreamUnitID;
    snapshot[1] = plane;
    snapshot[2] = generation;
    snapshot[3] = count;
    int at = 5;
    for (int i = 0; i < count; ++i)
    {
        const StreamUnitPortal *p = &exits[i];
        snapshot[at++] = (p->minx + p->maxx) / 2 - origin->x;
        snapshot[at++] = (p->miny + p->maxy) / 2 - origin->y;
        snapshot[at++] = (p->minz + p->maxz) / 2 - origin->z;
        memcpy(snapshot + at, p->tolevelname, 16);
        at += 4;
    }
    if (items)
    {
        items->count = 0;
        scan_pickups(items, unit->level, origin);
    }
    snapshot[4] = at = survey(terrain, origin, at, 1);
    for (int i = 0; i < count; ++i)
    {
        StreamUnit *other = STREAM_GetStreamUnitWithID(exits[i].streamID);
        if (!other || other == unit || !other->level || (exits[i].flags & 1)) continue;
        int j = 0;
        while (j < i && exits[j].streamID != exits[i].streamID) ++j;
        if (j == i)
        {
            if (items) scan_pickups(items, other->level, origin);
            at = survey(other->level->terrain, origin, at, 0);
        }
    }
    *length = at;
    return snapshot;
}
