/*
 * -uncut: from Kain's Retreat over the bridge to the Cathedral's Pinnacle, and down behind Zephon.
 * The bridge is treat14 of the Lost Levels. Its far doorway has no number. The doorway's corners
 * are those of a blind arch of the Pinnacle. The Pinnacle is cathy56, the level that Load Lost
 * Levels makes from Defiance Remastered. In February 16 the Pinnacle's round door leads to cathy63, a tunnel that
 * goes down to Zephon's room (cathy55). April has the tunnel without the Pinnacle, and the retail
 * game has a wall in the tunnel's mouth.
 *
 *  - The arch is open. A new door behind the ring of the round one sinks, in place of its two flat layers.
 *  - cathy63 is April's. A wall of 2560 in it has nothing to climb, so the way goes down only.
 *  - Zephon's wall opens to April's corridor, and April's living door (sphincb) is in it until
 *    the valve of the Pinnacle starts the pipes.
 *  - Zephon's first scene waits until Raziel is in the room. It compares only x, which is also
 *    true in the tunnel.
 *  - The webs, the wind and the pipes are in uncut_pinnacle_pipes.c, the unfinished walls in
 *    uncut_pinnacle_walls.c, and the scene on the bridge in uncut_pinnacle_view.c.
 *
 * Two other builders make treat14 and cathy55. uncut_files.c keeps those until this way has run.
 * Called from uncut_routes.c.
 */
#include <stdlib.h>
#include <string.h>

#include "Libs/SDK.h"

#include "uncut_pinnacle.h"

/* doorways, as in February 16 where it has them */
enum { BRIDGE_DOORWAY = 29, ARCH_DOORWAY, ROUND_DOORWAY = 104, TUNNEL_TOP = 103, TUNNEL_END = 102, NEST_DOORWAY = 101 };

#define TUNNEL_ID       7435    /* UniqueIDs: the start marker of cathy63, */
#define SEAL_ID         7436    /* and the living door of cathy55. Nobody can kill them */

/* --- textures --- */

/* Each block has what shows through its doorways, and not all pictures of the rooms beside it (flat). The
 * first nine are the corridor's: the disc's block has them at other places. The last 15 are from finished rooms, for
 * uncut_pinnacle_walls.c. Nothing shows the tunnel's filler then, so its row only gives it colours that no other picture has. */
static const ImageMove moves[] =
{
    { 48, 192, 64, 64, 0, 384, 177, 272, 0, 416, 195, 0, APRIL_NEST },
    { 112, 129, 64, 64, 0, 384, 166, 304, 192, 416, 212, 0, APRIL_NEST },
    { 176, 64, 64, 64, 0, 384, 174, 352, 0, 416, 210, 0, APRIL_NEST },
    { 208, 192, 64, 64, 0, 384, 175, 32, 0, 416, 211, 0, APRIL_NEST },
    { 224, 128, 64, 64, 0, 384, 165, 288, 0, 416, 218, 0, APRIL_NEST },
    { 400, 0, 64, 64, 0, 384, 189, 384, 64, 432, 247, 0, APRIL_NEST },
    { 448, 192, 64, 64, 0, 384, 229, 400, 192, 432, 241, 0, APRIL_NEST },
    { 464, 0, 64, 64, 0, 384, 228, 96, 0, 416, 214, 0, APRIL_NEST },
    { 480, 128, 64, 64, 0, 384, 137, 288, 192, 416, 215, 0, APRIL_NEST },
    { 0, 0, 64, 64, 0, 16, 0, 64, 126, 144, 253, BRIDGE | PEAK, PEAK, 63 },
    { 32, 0, 64, 64, 0, 48, 0, 128, 63, 320, 255, BRIDGE | PEAK | TUNNEL, PEAK, 63 },
    { 64, 0, 64, 64, 0, 80, 0, 144, 126, 96, 253, BRIDGE | PEAK | TUNNEL, PEAK, 63 },
    { 96, 0, 64, 64, 0, 112, 0, 192, 63, 96, 252, BRIDGE | PEAK, PEAK, 63 },
    { 128, 0, 64, 64, 0, 144, 0, 96, 126, 352, 254, BRIDGE | PEAK, PEAK, 63 },
    { 160, 0, 64, 64, 0, 176, 0, 160, 0, 48, 252, PEAK, PEAK, 63 },
    { 192, 0, 64, 64, 0, 208, 0, 128, 126, 352, 255, BRIDGE | PEAK | TUNNEL, PEAK, 63 },
    { 256, 0, 64, 64, 0, 272, 0, 256, 0, 64, 255, PEAK, PEAK, 63 },
    { 288, 0, 64, 64, 0, 304, 0, 256, 63, 320, 254, PEAK, PEAK, 63 },
    { 320, 0, 64, 64, 0, 336, 0, 320, 0, 272, 255, PEAK, PEAK, 63 },
    { 416, 0, 64, 64, 0, 432, 0, 416, 0, 336, 255, PEAK, PEAK, 63 },
    { 448, 0, 64, 64, 0, 464, 0, 448, 63, 224, 244, PEAK, PEAK, 63 },
    { 480, 0, 64, 64, 0, 496, 0, 336, 63, 48, 253, PEAK, PEAK, 63 },
    { 16, 4, 64, 64, 0, 16, 1, 496, 189, 288, 255, BRIDGE | PEAK, PEAK, 63 },
    { 48, 4, 64, 64, 0, 48, 1, 320, 63, 432, 255, PEAK, PEAK, 63 },
    { 80, 4, 64, 64, 0, 80, 1, 32, 63, 496, 255, BRIDGE | PEAK, PEAK, 63 },
    { 112, 4, 64, 64, 0, 112, 1, 80, 63, 80, 252, PEAK | TUNNEL, PEAK, 63 },
    { 144, 4, 64, 64, 0, 144, 1, 384, 63, 336, 191, PEAK, PEAK, 63 },
    { 176, 4, 64, 64, 0, 176, 1, 176, 4, 80, 253, PEAK, PEAK, 63 },
    { 208, 4, 64, 64, 0, 208, 1, 208, 4, 368, 249, PEAK | TUNNEL, PEAK, 63 },
    { 240, 4, 64, 64, 0, 240, 1, 240, 4, 432, 245, PEAK, PEAK, 63 },
    { 272, 4, 64, 64, 0, 272, 1, 272, 4, 208, 255, PEAK, PEAK, 63 },
    { 304, 4, 64, 64, 0, 304, 1, 304, 4, 432, 246, PEAK, PEAK, 63 },
    { 336, 4, 64, 64, 0, 336, 1, 432, 0, 464, 252, PEAK, PEAK, 63 },
    { 368, 4, 64, 64, 0, 368, 1, 368, 4, 208, 253, PEAK, PEAK, 63 },
    { 400, 4, 64, 64, 0, 400, 1, 400, 4, 208, 252, PEAK, PEAK, 63 },
    { 464, 4, 64, 64, 0, 464, 1, 0, 0, 224, 240, PEAK | TUNNEL, PEAK, 63 },
    { 496, 4, 64, 64, 0, 496, 1, 192, 0, 448, 254, PEAK, PEAK, 63 },
    { 0, 64, 64, 64, 0, 16, 2, 0, 126, 224, 252, PEAK | TUNNEL, PEAK, 63 },
    { 32, 64, 64, 64, 0, 48, 2, 288, 126, 0, 253, PEAK, PEAK, 63 },
    { 64, 64, 64, 64, 0, 80, 2, 32, 126, 0, 254, PEAK, PEAK, 63 },
    { 96, 64, 64, 64, 0, 112, 2, 256, 126, 400, 254, PEAK, PEAK, 63 },
    { 128, 64, 64, 64, 0, 144, 2, 48, 126, 416, 254, PEAK, PEAK, 63 },
    { 160, 64, 64, 64, 0, 176, 2, 16, 63, 384, 252, BRIDGE | PEAK | TUNNEL, PEAK, 63 },
    { 192, 64, 64, 64, 0, 208, 2, 240, 132, 160, 253, PEAK, PEAK, 63 },
    { 224, 64, 64, 64, 0, 240, 2, 352, 64, 352, 191, PEAK, PEAK, 63 },
    { 256, 64, 64, 64, 0, 272, 2, 80, 126, 224, 248, BRIDGE | PEAK | TUNNEL, PEAK, 63 },
    { 288, 64, 64, 64, 0, 304, 2, 208, 132, 384, 254, PEAK, PEAK, 63 },
    { 320, 64, 64, 64, 0, 336, 2, 464, 63, 224, 249, BRIDGE | PEAK | TUNNEL, PEAK, 63 },
    { 352, 64, 64, 64, 0, 368, 2, 112, 126, 416, 252, BRIDGE | PEAK | TUNNEL, PEAK, 63 },
    { 384, 64, 64, 64, 0, 400, 2, 368, 132, 464, 255, PEAK, PEAK, 63 },
    { 416, 64, 64, 64, 0, 432, 2, 480, 189, 320, 191, PEAK, PEAK, 63 },
    { 448, 64, 64, 64, 0, 464, 2, 16, 126, 112, 253, PEAK | TUNNEL, PEAK, 63 },
    { 480, 64, 64, 64, 0, 496, 2, 224, 64, 224, 247, PEAK | TUNNEL, PEAK, 63 },
    { 16, 68, 64, 64, 0, 16, 3, 272, 131, 256, 255, PEAK, PEAK, 63 },
    { 48, 68, 64, 64, 0, 48, 3, 416, 63, 0, 252, PEAK, PEAK, 63 },
    { 80, 68, 64, 64, 0, 80, 3, 336, 0, 16, 254, PEAK, PEAK, 63 },
    { 112, 68, 64, 64, 0, 112, 3, 48, 63, 16, 252, BRIDGE | PEAK, PEAK, 63 },
    { 144, 68, 64, 64, 0, 144, 3, 480, 63, 16, 253, BRIDGE | PEAK, PEAK, 63 },
    { 272, 68, 64, 64, 0, 272, 3, 272, 68, 224, 246, PEAK, PEAK, 63 },
    { 304, 68, 64, 64, 0, 304, 3, 496, 0, 400, 255, PEAK, PEAK, 63 },
    { 336, 68, 64, 64, 0, 336, 3, 480, 0, 224, 239, PEAK, PEAK, 63 },
    { 368, 68, 64, 64, 0, 368, 3, 368, 68, 304, 255, PEAK, PEAK, 63 },
    { 400, 68, 64, 64, 0, 400, 3, 192, 126, 224, 241, PEAK, PEAK, 63 },
    { 432, 68, 64, 64, 0, 432, 3, 288, 63, 224, 245, PEAK, PEAK, 63 },
    { 464, 68, 64, 64, 0, 464, 3, 16, 0, 224, 238, PEAK | TUNNEL, PEAK, 63 },
    { 176, 0, 64, 64, 0, 384, 209, 144, 189, 144, 252, TUNNEL | NEST, TUNNEL, 63 },
    { 272, 0, 64, 64, 0, 384, 212, 144, 63, 416, 251, PEAK | TUNNEL | NEST, TUNNEL, 63 },
    { 288, 0, 64, 64, 0, 384, 208, 112, 189, 176, 254, TUNNEL | NEST, TUNNEL, 63 },
    { 304, 0, 64, 64, 0, 384, 204, 176, 0, 320, 63, TUNNEL | NEST, TUNNEL, 63 },
    { 336, 0, 64, 64, 0, 384, 196, 336, 0, 144, 254, TUNNEL, TUNNEL, 63 },
    { 352, 0, 64, 64, 0, 112, 128, 192, 189, 336, 127, TUNNEL, TUNNEL, 63 },
    { 368, 0, 64, 64, 0, 384, 169, 368, 0, 128, 254, TUNNEL | NEST, TUNNEL, 63 },
    { 400, 0, 64, 64, 0, 384, 189, 400, 0, 16, 255, 0, TUNNEL },
    { 432, 0, 64, 64, 0, 384, 214, 128, 189, 96, 255, PEAK | TUNNEL | NEST, TUNNEL, 63 },
    { 224, 64, 64, 64, 0, 384, 211, 160, 0, 416, 253, TUNNEL | NEST, TUNNEL, 63 },
    { 288, 64, 64, 64, 0, 384, 207, 80, 0, 336, 63, TUNNEL, TUNNEL, 63 },
    { 304, 64, 64, 64, 0, 384, 203, 176, 189, 80, 251, TUNNEL | NEST, TUNNEL, 63 },
    { 352, 64, 64, 64, 0, 384, 164, 96, 189, 160, 254, TUNNEL | NEST, TUNNEL, 63 },
    { 176, 128, 64, 64, 0, 384, 210, 240, 0, 368, 63, TUNNEL, TUNNEL, 63 },
    { 288, 128, 64, 64, 0, 384, 206, 160, 126, 176, 255, PEAK | TUNNEL | NEST, TUNNEL, 63 },
    { 304, 128, 64, 64, 0, 384, 202, 384, 128, 96, 254, TUNNEL, TUNNEL, 63 },
    { 336, 128, 64, 64, 0, 384, 194, 336, 128, 112, 254, TUNNEL, TUNNEL, 63 },
    { 288, 192, 64, 64, 0, 384, 205, 176, 63, 80, 249, TUNNEL | NEST, TUNNEL, 63 },
    { 304, 192, 64, 64, 0, 384, 201, 112, 0, 416, 250, TUNNEL | NEST, TUNNEL, 63 },
    { 336, 192, 64, 64, 0, 384, 193, 336, 192, 0, 255, TUNNEL, TUNNEL, 63 },
    { 352, 192, 64, 64, 0, 384, 172, 352, 192, 32, 127, TUNNEL, TUNNEL, 63 },
    { 400, 192, 64, 64, 0, 384, 213, 160, 63, 144, 255, PEAK | TUNNEL | NEST, TUNNEL, 63 },
    { 432, 192, 64, 64, 0, 384, 215, 160, 189, 304, 191, PEAK | TUNNEL | NEST, TUNNEL, 63 },
    { 224, 0, 64, 64, 0, 240, 0, 224, 0, 384, 249, PEAK | TUNNEL, PEAK, 63 },
    { 352, 0, 64, 64, 0, 368, 0, 352, 0, 224, 250, PEAK, PEAK, 63 },
    { 384, 0, 64, 64, 0, 400, 0, 384, 0, 224, 243, PEAK, PEAK, 63 },
    { 208, 68, 64, 64, 0, 208, 3, 208, 68, 32, 253, PEAK, PEAK, 63 },
    { 240, 68, 64, 64, 0, 240, 3, 240, 68, 32, 252, PEAK, PEAK, 63 },
    { 320, 0, 64, 64, 0, 384, 200, 320, 0, 416, 249, TUNNEL | NEST, TUNNEL, 63 },
    { 336, 64, 64, 64, 0, 384, 195, 336, 64, 448, 63, TUNNEL, TUNNEL, 63 },
    { 320, 192, 64, 64, 0, 384, 197, 320, 192, 80, 255, TUNNEL, TUNNEL, 63 },
    { 320, 64, 64, 64, 0, 384, 199, 320, 64, 80, 254, TUNNEL, TUNNEL, 63 },
    { 320, 128, 64, 64, 0, 384, 198, 320, 128, 240, 127, TUNNEL, TUNNEL, 63 },
    { 352, 128, 64, 64, 0, 384, 178, 0, 192, 80, 250, TUNNEL | NEST, TUNNEL, 63 },
    { 176, 68, 64, 64, 0, 176, 3, 288, 0, 32, 254, PEAK, PEAK, 63 },
    { 432, 4, 64, 64, 0, 432, 1, 432, 63, 464, 254, PEAK, PEAK, 63 },
    { 128, 0, 64, 64, 0, 80, 234, 208, 126, 192, 255, TUNNEL, VAULT, 63 },
    { 128, 64, 64, 64, 0, 80, 233, 208, 189, 0, 191, TUNNEL, VAULT, 63 },
    { 128, 128, 64, 64, 0, 80, 232, 240, 63, 384, 255, TUNNEL, VAULT, 63 },
    { 128, 192, 64, 64, 0, 80, 231, 32, 64, 464, 253, TUNNEL, VAULT, 63 },
    { 192, 0, 64, 64, 0, 240, 247, 144, 0, 112, 255, PEAK | TUNNEL | NEST, CELLAR, 63 },
    { 288, 192, 64, 64, 0, 240, 253, 128, 0, 160, 255, PEAK | TUNNEL | NEST, CELLAR, 63 },
    { 336, 192, 64, 64, 0, 432, 254, 304, 128, 128, 255, PEAK | TUNNEL | NEST, CELLAR, 63 },
    { 32, 0, 64, 64, 0, 416, 205, 0, 63, 160, 252, BRIDGE | PEAK | TUNNEL, NAVE, 63 },
    { 32, 64, 64, 64, 0, 416, 204, 464, 0, 176, 253, BRIDGE | PEAK | TUNNEL, NAVE, 63 },
    { 224, 0, 64, 64, 0, 416, 218, 464, 189, 192, 252, BRIDGE | PEAK | TUNNEL, NAVE, 63 },
    { 272, 0, 64, 64, 0, 416, 220, 176, 126, 192, 253, BRIDGE | PEAK | TUNNEL, NAVE, 63 },
    { 304, 0, 64, 64, 0, 416, 210, 224, 128, 128, 252, BRIDGE | PEAK | TUNNEL, NAVE, 63 },
    { 384, 0, 64, 64, 0, 416, 213, 448, 0, 128, 253, BRIDGE | PEAK | TUNNEL, NAVE, 63 },
    { 384, 64, 64, 64, 0, 416, 212, 112, 63, 176, 252, BRIDGE | PEAK | TUNNEL, NAVE, 63 },
    { 384, 128, 64, 64, 0, 416, 211, 352, 128, 112, 252, BRIDGE | PEAK | TUNNEL, NAVE, 63 }
};

/* the new places of two of them: the barrel of the round door's corridor, and the rock at the tunnel's upper end */
#define BARREL          128, 126, 63
#define ROCK            160, 63, 63

/* pictures that stay at their places */
static const SharedImage copies[] =
{
    { CATHY55, TUNNEL, 32, 0, 16, 64, 416, 211, 16 },
    { CATHY55, TUNNEL, 48, 0, 16, 64, 432, 240, 16 },
    { CATHY55, TUNNEL, 64, 0, 16, 64, 432, 236, 16 },
    { CATHY55, TUNNEL, 96, 0, 16, 64, 416, 214, 16 },
    { CATHY55, TUNNEL, 192, 0, 16, 64, 416, 202, 16 },
    { CATHY55, TUNNEL, 256, 0, 16, 64, 416, 198, 16 },
    { CATHY55, TUNNEL, 272, 0, 16, 64, 416, 195, 16 },
    { CATHY55, TUNNEL, 288, 0, 16, 64, 416, 218, 16 },
    { CATHY55, TUNNEL, 304, 0, 16, 64, 416, 208, 16 },
    { CATHY55, TUNNEL, 352, 0, 16, 64, 416, 210, 16 },
    { CATHY55, TUNNEL, 384, 0, 16, 64, 432, 248, 16 },
    { CATHY55, TUNNEL, 400, 0, 16, 64, 432, 244, 16 },
    { CATHY55, TUNNEL, 416, 0, 16, 64, 80, 213, 16 },
    { CATHY55, TUNNEL, 432, 0, 16, 64, 80, 207, 16 },
    { CATHY55, TUNNEL, 480, 0, 16, 64, 80, 192, 16 },
    { CATHY55, TUNNEL, 496, 0, 16, 128, 432, 251, 16 },
    { CATHY55, TUNNEL, 48, 64, 16, 64, 432, 239, 16 },
    { CATHY55, TUNNEL, 64, 64, 16, 64, 432, 235, 16 },
    { CATHY55, TUNNEL, 96, 64, 16, 64, 416, 213, 16 },
    { CATHY55, TUNNEL, 192, 64, 16, 64, 416, 201, 16 },
    { CATHY55, TUNNEL, 256, 64, 16, 64, 416, 197, 16 },
    { CATHY55, TUNNEL, 272, 64, 16, 64, 416, 194, 16 },
    { CATHY55, TUNNEL, 288, 64, 16, 64, 416, 217, 16 },
    { CATHY55, TUNNEL, 304, 64, 16, 64, 416, 205, 16 },
    { CATHY55, TUNNEL, 352, 64, 16, 64, 416, 209, 16 },
    { CATHY55, TUNNEL, 368, 64, 16, 64, 80, 234, 16 },
    { CATHY55, TUNNEL, 384, 64, 16, 64, 432, 247, 16 },
    { CATHY55, TUNNEL, 400, 64, 16, 64, 432, 243, 16 },
    { CATHY55, TUNNEL, 416, 64, 16, 64, 80, 212, 16 },
    { CATHY55, TUNNEL, 432, 64, 16, 64, 80, 206, 16 },
    { CATHY55, TUNNEL, 448, 64, 16, 64, 80, 203, 16 },
    { CATHY55, TUNNEL, 480, 64, 16, 64, 432, 254, 16 },
    { CATHY55, TUNNEL, 32, 128, 16, 64, 416, 255, 16 },
    { CATHY55, TUNNEL, 48, 128, 16, 64, 432, 238, 16 },
    { CATHY55, TUNNEL, 64, 128, 16, 128, 416, 199, 16 },
    { CATHY55, TUNNEL, 240, 128, 16, 64, 416, 204, 16 },
    { CATHY55, TUNNEL, 256, 128, 16, 128, 416, 196, 16 },
    { CATHY55, TUNNEL, 272, 128, 16, 64, 416, 193, 16 },
    { CATHY55, TUNNEL, 288, 128, 16, 64, 416, 216, 16 },
    { CATHY55, TUNNEL, 368, 128, 16, 64, 80, 233, 16 },
    { CATHY55, TUNNEL, 400, 128, 16, 64, 432, 242, 16 },
    { CATHY55, TUNNEL, 416, 128, 16, 64, 80, 211, 16 },
    { CATHY55, TUNNEL, 432, 128, 16, 64, 80, 205, 16 },
    { CATHY55, TUNNEL, 448, 128, 16, 64, 80, 202, 16 },
    { CATHY55, TUNNEL, 480, 128, 16, 64, 432, 253, 16 },
    { CATHY55, TUNNEL, 496, 128, 16, 64, 432, 250, 16 },
    { CATHY55, TUNNEL, 16, 192, 16, 64, 80, 193, 16 },
    { CATHY55, TUNNEL, 32, 192, 16, 64, 416, 254, 16 },
    { CATHY55, TUNNEL, 48, 192, 16, 64, 432, 237, 16 },
    { CATHY55, TUNNEL, 240, 192, 16, 64, 416, 203, 16 },
    { CATHY55, TUNNEL, 272, 192, 16, 64, 416, 192, 16 },
    { CATHY55, TUNNEL, 288, 192, 16, 64, 416, 215, 16 },
    { CATHY55, TUNNEL, 304, 192, 16, 64, 416, 212, 16 },
    { CATHY55, TUNNEL, 400, 192, 16, 64, 432, 241, 16 },
    { CATHY55, TUNNEL, 448, 192, 16, 64, 80, 201, 16 },
    { CATHY55, TUNNEL, 480, 192, 16, 64, 432, 252, 16 },
    { CATHY55, TUNNEL, 496, 192, 16, 64, 432, 249, 16 },
    { TREAT14, PEAK, 32, 0, 32, 63, 256, 253, 256 },
    { TREAT14, PEAK, 64, 0, 16, 63, 448, 252, 16 },
    { TREAT14, PEAK, 80, 0, 16, 63, 320, 252, 16 },
    { TREAT14, PEAK, 96, 0, 32, 63, 256, 253, 256 },
    { TREAT14, PEAK, 64, 63, 16, 63, 224, 253, 16 },
    { TREAT14, PEAK, 96, 63, 16, 63, 0, 255, 16 },
    { TREAT14, PEAK, 496, 63, 16, 63, 16, 255, 16 },
    { TREAT14, PEAK, 320, 126, 32, 63, 256, 253, 256 },
    { TREAT14, PEAK, 416, 126, 16, 63, 64, 252, 16 },
    { TREAT14, PEAK, 432, 126, 16, 63, 368, 255, 16 },
    { TREAT14, PEAK, 448, 126, 32, 63, 208, 242, 256 },
    { TREAT14, PEAK, 480, 126, 16, 63, 144, 252, 16 },
    { TREAT14, PEAK, 496, 126, 16, 63, 400, 252, 16 },
    { TREAT14, PEAK, 0, 189, 16, 63, 272, 252, 16 },
    { TREAT14, PEAK, 16, 189, 16, 63, 448, 255, 16 },
    { TREAT14, PEAK, 32, 189, 32, 63, 256, 253, 256 },
    { TREAT14, PEAK, 64, 189, 32, 63, 256, 253, 256 },
    { TREAT14, PEAK, 96, 189, 16, 63, 32, 255, 16 },
    { TREAT14, PEAK, 112, 189, 16, 63, 48, 255, 16 },
    { TREAT14, PEAK, 144, 189, 16, 63, 80, 255, 16 },
    { TREAT14, PEAK, 176, 189, 16, 63, 224, 255, 16 },
    { TREAT14, PEAK, 192, 189, 16, 63, 240, 255, 16 }
};

/* The Pinnacle's pictures that the blocks of the bridge, and some also of the tunnel, have no place for. From the arch Raziel
 * sees them on the far wall, in one colour. What is missing at the other doorways is too small to see. */
static const SharedImage flat[] =
{
    { CATHY56, BRIDGE, 0, 126, 16, 63, 224, 252, 16 },
    { CATHY56, BRIDGE, 16, 0, 16, 63, 224, 238, 16 },
    { CATHY56, BRIDGE, 16, 126, 16, 63, 112, 253, 16 },
    { CATHY56, BRIDGE, 32, 126, 16, 63, 0, 254, 16 },
    { CATHY56, BRIDGE, 80, 63, 16, 63, 80, 252, 16 },
    { CATHY56, BRIDGE, 208, 4, 16, 63, 368, 249, 16 },
    { CATHY56, BRIDGE, 208, 68, 16, 63, 32, 253, 16 },
    { CATHY56, BRIDGE, 224, 0, 16, 63, 384, 249, 16 },
    { CATHY56, BRIDGE, 224, 64, 16, 63, 224, 247, 16 },
    { CATHY56, BRIDGE, 240, 68, 16, 63, 32, 252, 16 },
    { CATHY56, BRIDGE, 256, 63, 16, 63, 320, 254, 16 },
    { CATHY56, BRIDGE, 256, 126, 16, 63, 400, 254, 16 },
    { CATHY56, BRIDGE, 272, 131, 16, 63, 256, 255, 16 },
    { CATHY56, BRIDGE, 288, 0, 16, 63, 32, 254, 16 },
    { CATHY56, BRIDGE, 288, 126, 16, 63, 0, 253, 16 },
    { CATHY56, BRIDGE, 336, 0, 16, 63, 16, 254, 16 },
    { CATHY56, BRIDGE, 336, 63, 16, 63, 48, 253, 16 },
    { CATHY56, BRIDGE, 416, 63, 16, 63, 0, 252, 16 },
    { CATHY56, BRIDGE, 496, 0, 16, 63, 400, 255, 16 },
    { CATHY56, TUNNEL, 64, 126, 16, 63, 144, 253, 16 },
    { CATHY56, TUNNEL, 192, 63, 16, 63, 96, 252, 16 },
    { CATHY56, TUNNEL, 352, 0, 16, 63, 224, 250, 16 },
    { CATHY56, TUNNEL, 384, 0, 16, 63, 224, 243, 16 },
    { CATHY56, TUNNEL, 432, 63, 16, 63, 464, 254, 16 },
    { CATHY56, TUNNEL, 448, 63, 16, 63, 224, 244, 16 },
    { CATHY56, TUNNEL | BRIDGE, 176, 4, 16, 63, 80, 253, 16 },
    { CATHY56, TUNNEL | BRIDGE, 192, 126, 16, 63, 224, 241, 16 },
    { CATHY56, TUNNEL | BRIDGE, 208, 132, 16, 63, 384, 254, 16 },
    { CATHY56, TUNNEL | BRIDGE, 240, 4, 16, 63, 432, 245, 16 },
    { CATHY56, TUNNEL | BRIDGE, 240, 132, 16, 63, 160, 253, 16 },
    { CATHY56, TUNNEL | BRIDGE, 272, 4, 16, 63, 208, 255, 16 },
    { CATHY56, TUNNEL | BRIDGE, 272, 68, 16, 63, 224, 246, 16 },
    { CATHY56, TUNNEL | BRIDGE, 288, 63, 16, 63, 224, 245, 16 },
    { CATHY56, TUNNEL | BRIDGE, 304, 4, 16, 63, 432, 246, 16 },
    { CATHY56, TUNNEL | BRIDGE, 320, 63, 16, 63, 432, 255, 16 },
    { CATHY56, TUNNEL | BRIDGE, 352, 64, 16, 63, 352, 191, 16 },
    { CATHY56, TUNNEL | BRIDGE, 368, 4, 16, 63, 208, 253, 16 },
    { CATHY56, TUNNEL | BRIDGE, 368, 132, 16, 63, 464, 255, 16 },
    { CATHY56, TUNNEL | BRIDGE, 384, 63, 16, 63, 336, 191, 16 },
    { CATHY56, TUNNEL | BRIDGE, 400, 4, 16, 63, 208, 252, 16 },
    { CATHY56, TUNNEL | BRIDGE, 416, 0, 16, 63, 336, 255, 16 },
    { CATHY56, TUNNEL | BRIDGE, 432, 0, 16, 63, 464, 252, 16 },
    { CATHY56, TUNNEL | BRIDGE, 480, 0, 16, 63, 224, 239, 16 },
    { CATHY56, TUNNEL | BRIDGE, 480, 189, 16, 63, 320, 191, 16 },
    { CATHY63, NEST, 240, 0, 16, 63, 368, 63, 16 },
    { CATHY63, NEST, 320, 64, 16, 63, 80, 254, 16 },
    { CATHY63, NEST, 320, 192, 16, 63, 80, 255, 16 },
    { CATHY63, NEST, 336, 0, 16, 63, 144, 254, 16 },
    { CATHY63, NEST, 336, 128, 16, 63, 112, 254, 16 },
    { CATHY63, NEST, 336, 192, 16, 63, 0, 255, 16 },
    { CATHY63, NEST, 384, 128, 16, 63, 96, 254, 16 },
    { CATHY63, PEAK, 112, 0, 16, 63, 416, 250, 16 },
    { CATHY63, PEAK, 208, 126, 16, 63, 192, 255, 16 },
    { CATHY63, PEAK, 240, 63, 16, 63, 384, 255, 16 },
    { CATHY63, PEAK, 320, 0, 16, 63, 416, 249, 16 }
};

/* --- the doorways --- */

#define ARCH_FACES      8
#define WALL_FACES      4
#define RIM_FAR         210     /* the tunnel's edge is up to this far from the round door's */

static const short bridge_shift[3] = { 10190, 8950, -14071 };       /* from treat14 to cathy56 */
static const short tunnel_shift[3] = { 2820, -1932, -13265 };       /* from cathy63 to cathy56 */
static const int same_place[3];

/* The bridge's trigger gives the arch its shape. Seen from the Pinnacle its corners go the other way
 * round. 1, or 0. */
static int open_arch(Drm *bridge, Drm *peak)
{
    static const short place[3] = { 177, -8411, 15704 }, low[3] = { 10360, -830, 0 }, high[3] = { 10440, 810, 1640 };
    static const short edge[4][3] = { { 177, -9774, 14084 }, { 177, -9512, 15704 }, { 177, -8411, 15704 }, { 177, -8149, 14084 } };
    short corner[4][3];
    int i;

    for (i = 0; i < 4 * 3; i++)
    {
        corner[i / 3][i % 3] = (short)(edge[i / 3][i % 3] + bridge_shift[i % 3]);
    }

    return number_trigger(bridge, place, BRIDGE_DOORWAY) && link_doorway(bridge, BRIDGE_DOORWAY, "cathy56", ARCH_DOORWAY) &&
        (drop_faces(peak, low, high) == ARCH_FACES) && add_trigger(peak, corner, ARCH_DOORWAY) && link_doorway(peak, ARCH_DOORWAY, "treat14", BRIDGE_DOORWAY);
}

/* The tunnel's edge goes to the corners of the round door's corridor. 1, or 0. */
static int open_tunnel(Drm *peak, Drm *tunnel)
{
    static const short edge[4][3] = { { 7560, 923, 10393 }, { 7560, 2897, 10393 }, { 7560, 2897, 12313 }, { 7560, 923, 12313 } };
    static const short low[3] = { 7540, 900, 10380 }, high[3] = { 7600, 2920, 12330 };
    const short back[3] = { -tunnel_shift[0], -tunnel_shift[1], -tunnel_shift[2] };
    static const short hall_low[3] = { 3340, -400, 900 }, hall_high[3] = { 4607, 1010, 4200 };     /* cathy55 has the same faces */
    short corner[4][3];
    int i;

    if (drop_faces(tunnel, hall_low, hall_high) == 0)
    {
        return 0;
    }

    for (i = 0; i < 4 * 3; i++)
    {
        corner[3 - i / 3][i % 3] = (short)(edge[i / 3][i % 3] + tunnel_shift[i % 3]);
    }

    return fit_corners(tunnel, low, high, peak, back, RIM_FAR) && add_trigger(peak, corner, ROUND_DOORWAY) &&
        link_doorway(peak, ROUND_DOORWAY, "cathy63", TUNNEL_TOP) && add_trigger(tunnel, edge, TUNNEL_TOP) &&
        link_doorway(tunnel, TUNNEL_TOP, "cathy56", ROUND_DOORWAY) && link_doorway(tunnel, TUNNEL_END, "cathy55", NEST_DOORWAY);
}

/* The round door's corridor is a barrel, and the tunnel starts as an octagon with a gable. Seen from the
 * Pinnacle the barrel is wider over the gable, and seen from the tunnel the octagon is wider at the floor.
 * Faces close what is between them, on each side. 1, or 0. */
static int close_joint(Drm *peak, Drm *tunnel)
{
    enum { OVER = 9, UNDER = 11 };
    /* the barrel's edge over the gable, from one eave to the other */
    static const short over[OVER][3] =
    {
        { 10389, 942, -1719 }, { 10375, 803, -1400 }, { 10361, 642, -1187 }, { 10401, 353, -1008 }, { 10441, -16, -952 },
        { 10401, -397, -1008 }, { 10361, -686, -1187 }, { 10375, -847, -1400 }, { 10389, -986, -1719 }
    };
    /* the same down to the floor, and the octagon's two lowest corners */
    static const short under[UNDER][3] =
    {
        { 10389, 926, -2137 }, { 10388, 735, -2504 }, { 10405, 577, -2670 }, { 10414, 315, -2804 }, { 10423, -13, -2872 }, { 10414, -360, -2804 },
        { 10405, -622, -2670 }, { 10388, -780, -2504 }, { 10389, -971, -2137 }, { 10373, 730, -2872 }, { 10373, -775, -2872 }
    };
    static const Quad gable[] =
    {
        { { 0, 2, 1, 1 }, BARREL }, { { 0, 3, 2, 2 }, BARREL }, { { 0, 4, 3, 3 }, BARREL },
        { { 8, 5, 4, 4 }, BARREL }, { { 8, 6, 5, 5 }, BARREL }, { { 8, 7, 6, 6 }, BARREL }
    };
    static const Quad floor[] =
    {
        { { 9, 0, 1, 1 }, ROCK }, { { 9, 1, 2, 2 }, ROCK }, { { 9, 2, 3, 3 }, ROCK }, { { 9, 3, 4, 4 }, ROCK },
        { { 10, 4, 5, 5 }, ROCK }, { { 10, 5, 6, 6 }, ROCK }, { { 10, 6, 7, 7 }, ROCK }, { { 10, 7, 8, 8 }, ROCK }
    };
    short corner[UNDER][3];
    int i;

    for (i = 0; i < UNDER * 3; i++)
    {
        corner[i / 3][i % 3] = (short)(under[i / 3][i % 3] - tunnel_shift[i % 3]);
    }

    return add_quads(peak, over, OVER, gable, COUNT(gable)) && add_quads(tunnel, corner, UNDER, floor, COUNT(floor));
}

/* 1, or 0. The new trigger comes before the new faces: the signals' faces must be the last ones. */
static int open_nest(Drm *d, Drm *april)
{
    static const short corner[4][3] = { { 4606, -372, 1570 }, { 4606, -372, 4130 }, { 4606, 1009, 4130 }, { 4606, 1009, 1570 } };
    static const short wall_low[3] = { 3271, -330, 990 }, wall_high[3] = { 3370, 960, 1640 };
    static const short low[3] = { 3350, -400, 900 }, high[3] = { 4610, 1010, 4200 };

    return add_trigger(d, corner, NEST_DOORWAY) && link_doorway(d, NEST_DOORWAY, "cathy63", TUNNEL_END) &&
        (drop_faces(d, wall_low, wall_high) == WALL_FACES) && take_faces(d, april, low, high, same_place);
}

/* --- Zephon's room --- */

/* His first scene (event 3) also asks if Raziel is in the room. 1, or 0. */
static int hold_scene(Drm *d)
{
    enum { MEETING = 3 };
    static const short end[] = { ENDIF };
    long ev = find_event(d, MEETING);
    const short in_room[] = { PLAYER, ATTR(ATTR_INUNIT), OBJ(event_object(d, ev, EVENT_ID_AREA, 0, g32(d, L_UNIT_ID), 0)), AND, ENDIF };
    const Edit asks = SWAP(end, in_room);

    return (ev != 0) && (d->body[ev + E_NUMACTIONS] == 1) && edit_script(d, ev, E_CONDITIONS, 0, &asks, 1);
}

/* The living door is shut in the mouth of the tunnel, until the valve of the Pinnacle starts the pipes. An older save can have
 * the end of the puzzle without the valve. Its clip 0 shuts the door. 1, or 0. */
static int seal_mouth(Drm *d, Drm *april)
{
    enum { EVENT = 5, SHUT = 30 };      /* the clip's last frame: 14 steps of 214 between its keys, and a frame is 100 */
    enum { LOADED, ENDED, STARTS, SEAL };
    static const ObjectCopy door = { "sphincb", 1, 0, SEAL_ID };
    static const short shuts[] = { LOADED_WITH(LOADED, ENDED, 0, AND) }, shut[] = { DO, POSE(SEAL, SHUT, ATTR_SET), DONE };
    static const short opens[] = { IF, OBJ(LOADED), ATTR(ATTR_CROSSED), END, VARIABLE(ENDED, 0), VARIABLE(STARTS, 0), PLUS, NUM(1), AT_LEAST, END, ENDIF };
    static const short open[] = { DO, POSE(SEAL, 0, ATTR_SET), DONE };
    long ev;

    if ((find_event(d, EVENT) != 0) || !copy_objects(d, april, &door, 1, NULL))
    {
        return 0;
    }

    add_object_name(d, "sphincb");
    ev = add_event(d, EVENT);

    {
        const long unit = g32(d, L_UNIT_ID), pinnacle = hash_unit("cathy56");
        const int index[] =
        {
            event_object(d, ev, EVENT_ID_SIGNAL, -4, unit, 0), event_object(d, ev, EVENT_ID_EVENT, PINNACLE_END, pinnacle, 0),
            event_object(d, ev, EVENT_ID_EVENT, PINNACLE_EVENT, pinnacle, 0), object_by_id(d, ev, SEAL_ID)
        };

        add_action(d, ev, shuts, COUNT(shuts), shut, COUNT(shut), index);
        add_action(d, ev, opens, COUNT(opens), open, COUNT(open), index);
    }

    return !d->bad;
}

/* --- all of it --- */

/* The Pinnacle's light in the spectral realm follows the rule of the rooms at its two ends. The
 * tunnel has the light of its neighbours at its doorways. 1, or 0. */
static int join_rooms_light(Drm *level)
{
    enum { REACH = 40 };
    Drm *const lit[] = { &level[TREAT14], &level[CATHY55] };

    return light_like(&level[CATHY56], lit, COUNT(lit)) && join_light(&level[CATHY63], TUNNEL_TOP, &level[CATHY56], ROUND_DOORWAY, REACH) &&
        join_light(&level[CATHY63], TUNNEL_END, &level[CATHY55], NEST_DOORWAY, REACH);
}

/* NULL, or what is not as expected */
static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    if (ptr(&level[TREAT14], L_MUSIC) == 0)
    {
        return "the way to Kain's Retreat is not there";        /* uncut_lair_retreat.c names the music */
    }

    if (!move_images(room, PINNACLE_FILES, moves, COUNT(moves)))
    {
        return "the textures are not as expected";
    }

    share_images(room, copies, COUNT(copies));
    flat_images(room, flat, COUNT(flat));

    if (!open_arch(&level[TREAT14], &level[CATHY56]))
    {
        return "the arch between treat14 and cathy56 is not as expected";
    }

    if (!open_tunnel(&level[CATHY56], &level[CATHY63]) || !close_joint(&level[CATHY56], &level[CATHY63]))
    {
        return "the round door of cathy56 or April's cathy63 is not as expected";
    }

    if (!pinnacle_walls(level, moves, COUNT(moves)))
    {
        return "the unfinished walls of cathy56 or cathy63 are not as expected";
    }

    if (!open_nest(&level[CATHY55], &level[APRIL_CATHY55]))
    {
        return "the wall behind Zephon is not as expected";
    }

    if (!hold_scene(&level[CATHY55]) || !seal_mouth(&level[CATHY55], &level[APRIL_CATHY55]))
    {
        return "the scripts of cathy55 or April's sphincb are not as expected";
    }

    if (!join_rooms_light(level))
    {
        return "the light of cathy56 or cathy63 is not as expected";
    }

    /* The Pinnacle was made in a copy of Zephon's room, with its near fog and the music of a boss. April's
     * tunnel has a light grey behind it. */
    take_fog(&level[CATHY56], &level[TREAT14]);
    p32(&level[CATHY56], L_UNIT_FLAGS, g32(&level[CATHY56], L_UNIT_FLAGS) & ~FLAG_BATTLE);
    name_music(&level[CATHY56], "kn");      /* Kain's, from the valve on (music_change.c) */
    take_water(&level[CATHY63], &level[CATHY56]);
    name_objects(&level[CATHY63], NULL, 0);

    if (!renumber_intros(&level[CATHY63], TUNNEL_ID))
    {
        return "cathy63 has no start";
    }

    if (!pinnacle_view(&level[TREAT14], &level[CATHY1], &sounds[TREAT14], &sounds[CATHY1]))
    {
        return "the scene on the bridge treat14 is not as expected";
    }

    return pinnacle_pipes(level, sounds);
}

const Route pinnacle_route =
{
    {
        { "treat14", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS },
        { "cathy56", NULL, LOST, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS },
        { "cathy63", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "wc" },
        { "cathy55", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "cathy55", NULL, APRIL, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
        { "cathy36", NULL, NULL, READ_LEVEL | READ_SOUNDS },
        { "cathy38", NULL, NULL, READ_LEVEL | READ_SOUNDS },
        { "skinnr14", NULL, NULL, READ_LEVEL | READ_SOUNDS },
        { "cathy1", NULL, NULL, READ_LEVEL | READ_SOUNDS },
        { "cathy8", NULL, NULL, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
        { "cathy19", NULL, NULL, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
        { "cathy65", NULL, NULL, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
        { "web", "web", APRIL, NEW_LEVEL | NEW_BLOCK },
        { "sphincb", "sphincb", APRIL, NEW_LEVEL | NEW_BLOCK },
        { "cathy8", NULL, APRIL, READ_SOUNDS }
    },
    PINNACLE_FILES, change_rooms
};
