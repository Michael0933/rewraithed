/* A top-down survey of the current terrain and its live stream connections.
 * Run on the game thread only. Local coordinates survive world relocation. */
#include "common.h"
#include "Game/STREAM.h"
#include <stdio.h>

extern GameTracker gameTrackerX;
extern STracker StreamTracker;
extern int host_map_requested(void);
extern void host_map_geometry(const int *words, int count);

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

void port_map_update(StreamUnit *unit, int *state)
{
    Instance *player = gameTrackerX.playerInstance;
    Terrain *terrain = unit && unit->level ? unit->level->terrain : NULL;
    state[40] = 0;
    if (!player || !terrain || !terrain->BSPTreeArray || terrain->numBSPTrees <= 0) return;
    const Position *origin = &terrain->BSPTreeArray[0].globalOffset;
    state[36] = player->position.x - origin->x;
    state[37] = player->position.y - origin->y;
    state[38] = player->position.z - origin->z;
    state[39] = player->rotation.z & 4095;
    // Invalidate a survey as neighbours finish streaming or the realm changes.
    for (int i = 0; i < 16; ++i)
        if (StreamTracker.StreamList[i].used == 2) state[40] |= 1 << i;
    if (STREAM_IsMorphInProgress()) state[40] |= 1 << 16;
    if (!host_map_requested()) return;

    long *list = terrain->StreamUnits;
    int count = list && *list > 0 && *list <= MAX_EXITS ? *list : 0;
    const StreamUnitPortal *exits = count ? (const StreamUnitPortal *)(list + 1) : NULL;
    snapshot[0] = state[9];
    snapshot[1] = state[0];
    snapshot[2] = state[23];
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
    snapshot[4] = at = survey(terrain, origin, at, 1);
    for (int i = 0; i < count; ++i)
    {
        StreamUnit *other = STREAM_GetStreamUnitWithID(exits[i].streamID);
        if (!other || other == unit || !other->level || (exits[i].flags & 1)) continue;
        int j = 0;
        while (j < i && exits[j].streamID != exits[i].streamID) ++j;
        if (j == i) at = survey(other->level->terrain, origin, at, 0);
    }
    printf("[rewraithed] map %.16s: %d exits, %d terrain triangles, %d neighbouring triangles\n",
        unit->baseAreaName, count, (snapshot[4] - 5 - 7*count) / 10, (at - snapshot[4]) / 10);
    host_map_geometry(snapshot, at);
}
