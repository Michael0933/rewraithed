/*
 * -uncut: light in the Smokestack's spectral realm (uncut_smokestack.c). In the Lost
 * Levels a floor of lair1 and beams of lair4 have none there. They are grey, and the
 * rest of the rooms is blue and green. This file writes into copies of the rooms:
 *
 *  - February has light on most of these faces. The others get that of the nearest one.
 *  - lair4, lair11, lair12, mrlock9 and mrlock12 show more of each other's pictures
 *    (uncut_textures.c).
 *  - lair10's shafts of daylight are dark there, as in February. So they do not show.
 *  - lair1 has no fog in the Lost Levels, so its far walls appeared at once. It gets that of lair32.
 *  - lair11 and the corridors beside the halls get it too. A doorway shows the next room with the
 *    shorter fog of the two, so a hall was one flat grey.
 *  - lair1's lava and walls do not cover nearer things, and do not vanish near the camera. They have
 *    the drawing order of February.
 *  - Two tiles of lair4's climbing wall have no picture. They get the one beside them.
 *
 * lair4, lair10, mrlock10 and mrlock12 have whole stones (uncut_tiles.c).
 * The scripts of lair4 and lair10 change too (uncut_lair_state.c), and so does lair4's door
 * (uncut_lair_doors.c). That door and mrlock12's have sounds (uncut_lair_scenes.c).
 * lair1 gets souls and sluagh (uncut_lair_lava.c).
 * lair11 has the scene after Turel's death (uncut_story_lines.c).
 *
 * Called from uncut_routes.c.
 */
#include "uncut_february_water.h"
#include "uncut_routes.h"
#include "uncut_script.h"

enum { LAIR1, LAIR4, LAIR10, ROOMS, MRLOCK10 = ROOMS * 2, MRLOCK12,      /* after ROOMS: February's three */
    LAIR11, LAIR12, MRLOCK9, LAIR24, LAIR25, MRLOCK11,      /* up to here the files have textures */
    LAIRDR, SKGATE, NDOOR, SKINNR9, ORACLE5,                /* lair4's door, and what has the sounds of the doors */
    LAIR3, LAIR5, LAIR15, LAIR19, LAIR23, LAIR26, LAIR27, LAIR28, LAIR29, LAIR30, FILES };      /* corridors, for their fog */

#define L4              (1 << LAIR4)
#define L11             (1 << LAIR11)
#define L12             (1 << LAIR12)
#define L24             (1 << LAIR24)
#define L25             (1 << LAIR25)
#define M9              (1 << MRLOCK9)
#define M10             (1 << MRLOCK10)
#define M11             (1 << MRLOCK11)
#define M12             (1 << MRLOCK12)

/* lair4, lair11 and mrlock12 have more pictures than a block, and each shows the others. The
 * pictures are at the places where most of what the doorways show is right. */
static const ImageMove moves[] =
{
    { 48, 0, 64, 63, 0, 48, 255, 288, 63, 464, 254, L4 | L12, L4 },
    { 48, 189, 64, 63, 0, 64, 252, 416, 126, 496, 253, L4 | L12 | M9, L4 },
    { 64, 0, 64, 63, 0, 64, 255, 320, 63, 224, 253, L4 | L12, L4 },
    { 64, 126, 64, 63, 0, 80, 253, 336, 126, 80, 253, L4 | L11 | L12 | M9, L4 },
    { 64, 189, 64, 63, 0, 80, 252, 464, 126, 256, 253, L4 | L12 | M9, L4 },
    { 80, 189, 64, 63, 0, 96, 252, 48, 189, 496, 249, L4 | M9, L4 },
    { 96, 63, 64, 63, 0, 112, 254, 400, 63, 480, 221, L4 | L11 | L12 | M12 | M9 | M11, L4 | M12 },
    { 96, 126, 64, 63, 0, 112, 253, 32, 189, 112, 253, L4 | L12 | M9, L4 },
    { 112, 63, 64, 63, 0, 128, 254, 304, 189, 480, 206, L4 | L11 | L12 | M12 | M9 | M11, L4 | M12 },
    { 112, 126, 64, 63, 0, 368, 252, 160, 126, 176, 253, L4 | L11 | L12 | M9, L4 },
    { 128, 63, 64, 63, 0, 144, 254, 112, 189, 480, 218, L4 | L11 | L12 | M12 | M9 | M11, L4 | M12 },
    { 128, 126, 64, 63, 0, 128, 253, 96, 126, 480, 255, L4 | L11 | L12 | M9, L4 },
    { 144, 63, 64, 63, 0, 400, 254, 192, 189, 496, 210, L4 | L11 | L12 | M12 | M9 | M11, L4 | M12 },
    { 144, 126, 64, 63, 0, 144, 253, 320, 126, 128, 253, L4 | L11 | L12 | M9, L4 },
    { 160, 63, 64, 63, 0, 432, 254, 160, 63, 480, 217, L4 | L11 | L12 | M12 | M9 | M11, L4 | M12 },
    { 160, 126, 64, 63, 0, 160, 253, 416, 189, 160, 253, L4 | L11 | L12 | M9, L4 },
    { 176, 63, 64, 63, 0, 160, 254, 288, 189, 480, 212, L4 | L11 | L12 | M12 | M9 | M11, L4 | M12 },
    { 176, 126, 64, 63, 0, 176, 253, 464, 189, 496, 223, L4 | L11 | L12 | M9, L4 },
    { 176, 189, 64, 63, 0, 480, 253, 176, 126, 480, 236, L4 | L11 | L12 | M9, L4 },
    { 192, 126, 64, 63, 0, 192, 253, 336, 189, 192, 253, L4 | L11 | L12 | M9, L4 },
    { 192, 189, 64, 63, 0, 496, 253, 16, 189, 496, 231, L4 | L11 | L12 | M9, L4 },
    { 208, 126, 64, 63, 0, 208, 253, 96, 63, 208, 253, L4 | L11 | L12 | M9, L4 },
    { 208, 189, 64, 63, 0, 0, 252, 112, 126, 0, 252, L4 | L11 | L12 | M9, L4 },
    { 224, 126, 64, 63, 0, 224, 253, 256, 126, 480, 244, L4 | L11 | L12 | M9, L4 },
    { 224, 189, 64, 63, 0, 208, 252, 128, 63, 272, 253, L4 | L11 | L12 | M9, L4 },
    { 240, 126, 64, 63, 0, 240, 253, 192, 126, 240, 253, L4 | L11 | L12 | M9, L4 },
    { 240, 189, 64, 63, 0, 224, 252, 80, 189, 432, 254, L4 | L11 | L12 | M9, L4 },
    { 256, 126, 64, 63, 0, 256, 253, 272, 126, 288, 253, L4 | L11 | L12 | M9, L4 },
    { 256, 189, 64, 63, 0, 240, 252, 208, 126, 480, 243, L4 | L11 | L12 | M9, L4 },
    { 272, 126, 64, 63, 0, 384, 252, 176, 63, 144, 253, L4 | L11 | L12 | M9, L4 },
    { 272, 189, 64, 63, 0, 256, 252, 272, 189, 496, 228, L4 | L12 | M9, L4 },
    { 288, 126, 64, 63, 0, 272, 253, 112, 63, 496, 246, L4 | L11 | L12 | M9, L4 },
    { 288, 189, 64, 63, 0, 272, 252, 432, 126, 480, 237, L4 | L11 | L12 | M9, L4 },
    { 304, 126, 64, 63, 0, 288, 253, 288, 126, 480, 249, L4 | L11 | L12 | M9, L4 },
    { 304, 189, 64, 63, 0, 288, 252, 368, 0, 480, 240, L4 | L11 | L12 | M9, L4 },
    { 320, 126, 64, 63, 0, 304, 253, 224, 126, 304, 253, L4 | L11 | L12 | M9, L4 },
    { 320, 189, 64, 63, 0, 304, 252, 208, 189, 160, 254, L4 | L11 | L12 | M9, L4 },
    { 336, 126, 64, 63, 0, 320, 253, 256, 189, 320, 253, L4 | L12 | M9, L4 },
    { 336, 189, 64, 63, 0, 320, 252, 240, 126, 144, 254, L4 | L11 | L12 | M9, L4 },
    { 352, 126, 64, 63, 0, 336, 253, 448, 126, 496, 207, L4 | L11 | L12 | M9, L4 },
    { 352, 189, 64, 63, 0, 336, 252, 448, 63, 112, 254, L4 | L11 | L12 | M9, L4 },
    { 368, 126, 64, 63, 0, 400, 253, 64, 63, 400, 253, L4 | M9, L4 },
    { 368, 189, 64, 63, 0, 352, 252, 144, 63, 432, 253, L4 | L11 | L12 | M9, L4 },
    { 384, 0, 64, 63, 0, 400, 255, 0, 126, 400, 255, L4 | M9, L4 },
    { 384, 126, 64, 63, 0, 416, 253, 128, 126, 416, 253, L4 | L11 | L12 | M9, L4 },
    { 384, 189, 64, 63, 0, 416, 252, 400, 126, 400, 254, L4 | L11 | L12 | M9, L4 },
    { 400, 0, 64, 63, 0, 416, 255, 400, 0, 368, 255, L4 | L11 | L12 | M9 | M10, L4 | M9 },
    { 400, 126, 64, 63, 0, 432, 253, 144, 126, 480, 253, L4 | L11 | L12 | M9, L4 },
    { 400, 189, 64, 63, 0, 432, 252, 304, 63, 384, 255, L4 | L12, L4 },
    { 416, 126, 64, 63, 0, 448, 253, 352, 126, 336, 253, L4 | L11 | L12 | M9, L4 },
    { 416, 189, 64, 63, 0, 448, 252, 272, 63, 448, 253, L4 | L11 | L12, L4 },
    { 432, 126, 64, 63, 0, 400, 252, 384, 0, 464, 253, L4 | L11 | L12 | M9, L4 },
    { 432, 189, 64, 63, 0, 464, 252, 192, 63, 464, 252, L4 | L11 | L12, L4 },
    { 448, 126, 64, 63, 0, 464, 253, 480, 141, 128, 254, L4 | L12 | M9, L4 },
    { 448, 189, 64, 63, 0, 480, 252, 272, 0, 480, 252, L4, L4 },
    { 464, 189, 64, 63, 0, 496, 252, 352, 189, 496, 252, L4 | M9, L4 },
    { 0, 0, 64, 63, 0, 0, 255, 0, 0, 224, 252, L4 | L11 | L12 | M12 | M9 | L24 | L25, L4 | L11 | L12 },
    { 0, 63, 64, 63, 0, 16, 254, 0, 63, 304, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 0, 126, 64, 63, 0, 496, 254, 0, 126, 480, 222, L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 0, 189, 64, 63, 0, 16, 252, 0, 189, 496, 251, L4 | L11 | M12 | L24, L11 },
    { 16, 0, 64, 63, 0, 16, 255, 16, 0, 480, 211, L4 | L11 | L12 | M12 | M9 | L24 | L25, L4 | L11 | L12 },
    { 16, 63, 64, 63, 0, 32, 254, 16, 63, 368, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 16, 126, 64, 63, 0, 0, 253, 16, 126, 448, 252, L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 16, 189, 64, 63, 0, 32, 252, 256, 189, 496, 213, L11 | M12 | L24, L11 },
    { 32, 0, 64, 63, 0, 32, 255, 32, 0, 480, 223, L4 | L11 | L12 | M12 | M9 | L24 | L25, L4 | L11 | L12 },
    { 32, 63, 64, 63, 0, 48, 254, 32, 63, 432, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 32, 126, 64, 63, 0, 16, 253, 32, 126, 352, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 32, 189, 64, 63, 0, 48, 252, 32, 189, 480, 238, L11 | M12 | L24, L11 },
    { 48, 0, 64, 63, 0, 48, 255, 48, 0, 336, 252, L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 48, 63, 64, 63, 0, 64, 254, 48, 63, 480, 207, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 48, 126, 64, 63, 0, 32, 253, 48, 126, 480, 220, L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 64, 0, 64, 63, 0, 64, 255, 64, 0, 480, 215, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 64, 63, 64, 63, 0, 80, 254, 64, 63, 480, 204, L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 80, 0, 64, 63, 0, 80, 255, 48, 189, 480, 230, L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 80, 63, 64, 63, 0, 96, 254, 80, 63, 496, 245, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 80, 126, 64, 63, 0, 96, 253, 80, 126, 480, 219, L4 | L11 | L12 | M12 | M9 | L24 | L25, L4 | L11 | L12 },
    { 96, 0, 64, 63, 0, 96, 255, 400, 189, 480, 246, L4 | L11 | M12 | L24, L11 },
    { 96, 189, 64, 63, 0, 112, 252, 96, 189, 240, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 112, 0, 64, 63, 0, 112, 255, 320, 189, 480, 224, L4 | L11 | M12 | L24, L11 },
    { 112, 189, 64, 63, 0, 160, 252, 432, 189, 160, 252, L4 | L11 | L12 | M12 | M9 | L24 | L25, L4 | L11 | L12 },
    { 128, 0, 64, 63, 0, 128, 255, 448, 189, 496, 214, L11 | M12 | L24, L11 },
    { 128, 189, 64, 63, 0, 128, 252, 384, 189, 128, 252, L4 | L11 | L12 | M12 | M9 | L24 | L25, L4 | L11 | L12 },
    { 144, 0, 64, 63, 0, 144, 255, 144, 0, 496, 221, L4 | L11 | M12 | L24, L11 },
    { 144, 189, 64, 63, 0, 176, 252, 144, 189, 288, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 160, 0, 64, 63, 0, 160, 255, 160, 0, 496, 212, L4 | L11 | M12 | L24, L11 },
    { 176, 0, 64, 63, 0, 208, 255, 176, 0, 496, 247, L4 | L11 | M12 | L24, L11 },
    { 192, 0, 64, 63, 0, 176, 255, 192, 0, 496, 233, L4 | L11 | M12 | L24, L11 },
    { 208, 0, 64, 63, 0, 224, 255, 208, 0, 480, 232, L4 | L11 | M12 | L24, L11 },
    { 224, 0, 64, 63, 0, 192, 255, 64, 189, 496, 226, L4 | L11 | M12 | L24, L11 },
    { 240, 0, 64, 63, 0, 240, 255, 240, 0, 320, 252, L4 | L11 | L12 | M12 | M9 | L24 | L25, L4 | L11 | L12 },
    { 256, 0, 64, 63, 0, 304, 255, 256, 0, 80, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 272, 0, 64, 63, 0, 256, 255, 272, 0, 416, 252, L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 288, 0, 64, 63, 0, 336, 255, 288, 0, 400, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 304, 0, 64, 63, 0, 272, 255, 304, 0, 96, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 320, 0, 64, 63, 0, 288, 255, 320, 0, 384, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 336, 0, 64, 63, 0, 320, 255, 352, 189, 496, 215, L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 352, 0, 64, 63, 0, 352, 255, 352, 0, 496, 239, L4 | L11 | L12 | M12 | M9 | M10 | L24 | M11, L4 | L11 | M12 | M9 },
    { 368, 0, 64, 63, 0, 384, 255, 368, 189, 480, 216, L4 | L11 | L12 | M12 | M9 | L24 | M11, L4 | L11 | M12 },
    { 384, 63, 64, 63, 0, 352, 254, 384, 63, 480, 225, L4 | L11 | M12 | L24, L11 },
    { 400, 63, 64, 63, 0, 368, 254, 272, 189, 480, 228, L11 | M12 | L24, L11 },
    { 416, 0, 64, 63, 0, 496, 255, 416, 0, 64, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 416, 63, 64, 63, 0, 416, 254, 416, 63, 496, 242, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 432, 0, 64, 63, 0, 432, 255, 432, 0, 480, 214, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 432, 63, 64, 63, 0, 384, 254, 432, 63, 256, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 448, 0, 64, 63, 0, 448, 255, 448, 0, 480, 205, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 448, 63, 64, 63, 0, 464, 254, 176, 189, 480, 213, L4 | L11 | L12 | M12 | M9 | L24 | M11, L4 | L11 | M12 },
    { 464, 0, 64, 63, 0, 464, 255, 464, 0, 480, 210, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 464, 63, 64, 63, 0, 480, 254, 464, 63, 480, 245, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 464, 126, 64, 63, 0, 352, 253, 464, 126, 480, 233, L11 | M12 | L24, L11 },
    { 480, 0, 20, 63, 0, 368, 255, 480, 0, 480, 209, L4 | L11 | L12 | M12 | M9 | L24 | M11, L4 | L11 | M12 },
    { 480, 78, 64, 63, 0, 48, 253, 480, 78, 272, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 480, 141, 64, 63, 0, 368, 253, 480, 141, 496, 224, L11 | M12 | L24, L11 },
    { 488, 0, 64, 15, 0, 480, 255, 488, 0, 480, 208, L4 | L11 | L12 | M12 | M9 | L24 | M11, L4 | L11 | M12 },
    { 488, 15, 64, 63, 0, 0, 254, 488, 15, 208, 252, L4 | L11 | L12 | M12 | L24 | L25, L11 | L12 },
    { 496, 78, 64, 63, 0, 64, 253, 496, 78, 496, 218, L4 | L11 | M12 | L24, L11 },
    { 496, 141, 64, 63, 0, 384, 253, 496, 141, 496, 208, L4 | L11 | M12 | L24, L11 },
    { 192, 63, 64, 63, 0, 176, 254, 304, 126, 352, 255, L12, L12 },
    { 64, 126, 64, 63, 0, 80, 253, 64, 126, 480, 251, L11 | M12 | M11, M12 },
    { 96, 126, 64, 63, 0, 400, 253, 96, 126, 496, 219, M12 | M11, M12 },
    { 112, 126, 64, 63, 0, 112, 253, 336, 0, 496, 234, L11 | M12 | M11, M12 },
    { 128, 126, 64, 63, 0, 128, 253, 128, 126, 496, 204, M12 | M11, M12 },
    { 144, 126, 64, 63, 0, 144, 253, 144, 126, 496, 238, M12 | M11, M12 },
    { 160, 126, 64, 63, 0, 160, 253, 160, 126, 496, 250, M12 | M11, M12 },
    { 176, 126, 64, 63, 0, 176, 253, 224, 0, 480, 242, L11 | M12 | M11, M12 },
    { 192, 63, 64, 63, 0, 176, 254, 192, 63, 496, 211, M12 | M9 | M10 | M11, M12 | M9 },
    { 192, 126, 64, 63, 0, 416, 253, 224, 189, 496, 244, L11 | M12 | M11, M12 },
    { 208, 63, 64, 63, 0, 192, 254, 208, 63, 496, 243, L4 | L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 208, 126, 64, 63, 0, 432, 253, 208, 126, 496, 222, M12 | M11, M12 },
    { 224, 63, 64, 63, 0, 208, 254, 224, 63, 480, 235, L4 | L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 224, 126, 64, 63, 0, 192, 253, 224, 126, 496, 241, M12 | M11, M12 },
    { 240, 63, 64, 63, 0, 224, 254, 240, 63, 496, 216, L4 | L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 240, 126, 64, 63, 0, 208, 253, 416, 189, 480, 248, M12 | M11, M12 },
    { 256, 63, 64, 63, 0, 240, 254, 256, 63, 496, 205, L4 | L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 256, 126, 64, 63, 0, 448, 253, 256, 126, 480, 250, M12 | M11, M12 },
    { 272, 63, 64, 63, 0, 256, 254, 128, 189, 496, 225, L4 | L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 272, 126, 64, 63, 0, 224, 253, 272, 126, 480, 234, M12 | M11, M12 },
    { 288, 63, 64, 63, 0, 272, 254, 288, 63, 496, 236, L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 288, 126, 64, 63, 0, 240, 253, 288, 126, 480, 229, M12 | M11, M12 },
    { 304, 63, 64, 63, 0, 288, 254, 304, 63, 496, 227, L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 304, 126, 64, 63, 0, 256, 253, 304, 126, 496, 230, L11 | M12 | M11, M12 },
    { 320, 63, 64, 63, 0, 448, 254, 320, 63, 496, 220, L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 320, 126, 64, 63, 0, 272, 253, 320, 126, 496, 229, M12 | M11, M12 },
    { 336, 63, 64, 63, 0, 304, 254, 336, 63, 480, 231, L4 | L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 336, 126, 64, 63, 0, 288, 253, 336, 126, 496, 206, M12 | M11, M12 },
    { 352, 63, 64, 63, 0, 320, 254, 352, 63, 480, 247, L4 | L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 352, 126, 64, 63, 0, 0, 252, 352, 126, 480, 227, M12 | M11, M12 },
    { 368, 63, 64, 63, 0, 336, 254, 368, 63, 496, 248, L4 | L11 | M12 | M9 | M10 | M11, M12 | M9 },
    { 368, 126, 64, 63, 0, 304, 253, 368, 126, 496, 237, L11 | M12 | M11, M12 },
    { 384, 126, 64, 63, 0, 464, 253, 384, 126, 480, 239, L11 | M12 | M11, M12 },
    { 400, 126, 64, 63, 0, 320, 253, 400, 126, 496, 209, M12 | M11, M12 },
    { 416, 126, 64, 63, 0, 480, 253, 416, 126, 496, 232, L11 | M12 | M11, M12 },
    { 432, 126, 64, 63, 0, 336, 253, 240, 189, 496, 240, L11 | M12 | M11, M12 },
    { 448, 126, 64, 63, 0, 496, 253, 128, 0, 480, 226, M12 | M11, M12 },
    { 0, 63, 64, 63, 0, 496, 255, 48, 126, 368, 254, L4 | M9 | M10, M9 },
    { 256, 0, 64, 63, 0, 256, 255, 48, 0, 64, 255, L4 | M9 | M10, M9 },
    { 272, 0, 64, 63, 0, 272, 255, 16, 126, 368, 253, L4 | M9 | M10, M9 },
    { 288, 0, 64, 63, 0, 288, 255, 448, 189, 80, 254, L4 | M9 | M10, M9 },
    { 304, 0, 64, 63, 0, 16, 254, 224, 189, 144, 255, L4 | M9 | M10, M9 },
    { 320, 0, 64, 63, 0, 304, 255, 64, 126, 240, 255, L4 | M9 | M10, M9 },
    { 336, 0, 64, 63, 0, 320, 255, 336, 0, 96, 253, L4 | M9 | M10, M9 },
    { 416, 0, 64, 63, 0, 336, 255, 224, 0, 32, 254, L4 | M9 | M10, M9 },
    { 432, 0, 64, 63, 0, 432, 255, 240, 189, 48, 253, L4 | M9 | M10, M9 },
    { 448, 0, 64, 63, 0, 448, 255, 384, 126, 48, 254, L4 | M9 | M10, M9 },
    { 464, 0, 64, 63, 0, 464, 255, 368, 126, 352, 254, L4 | M9 | M10, M9 },
    { 488, 15, 64, 63, 0, 0, 254, 304, 126, 64, 254, L4 | M9 | M10, M9 }
};

/* Pictures that a block has no place for. Each shows the one that stands there, with that one's colours */
static const ClutCopy stand[] =
{
    { L4, 336, 252, 64, 255 },
    { L4, 352, 255, 64, 254 },
    { L4, 416, 252, 480, 252 },
    { L4, 448, 252, 368, 253 },
    { L4, 480, 204, 400, 253 },
    { L4, 480, 220, 368, 254 },
    { L4, 480, 222, 400, 255 },
    { L4, 480, 228, 496, 228 },
    { L4, 480, 230, 496, 249 },
    { L4, 480, 233, 256, 253 },
    { L4, 480, 238, 112, 253 },
    { L4 | L11, 496, 211, 464, 252 },
    { L4, 496, 213, 320, 253 },
    { L4, 496, 214, 80, 254 },
    { L4, 496, 215, 496, 252 },
    { L4, 496, 220, 224, 253 },
    { L4, 496, 224, 128, 254 },
    { L4, 496, 227, 384, 255 },
    { L4, 496, 236, 464, 254 },
    { L11, 32, 252, 496, 231 },
    { L11, 112, 253, 480, 238 },
    { L11, 128, 254, 496, 224 },
    { L11, 192, 255, 480, 242 },
    { L11 | M9, 224, 253, 496, 220 },
    { L11, 256, 253, 480, 233 },
    { L11, 320, 253, 496, 213 },
    { L11, 320, 255, 496, 234 },
    { L11 | L12, 368, 254, 480, 221 },
    { L11 | M9, 384, 255, 496, 227 },
    { L11 | L12, 400, 253, 480, 204 },
    { L11 | L12, 400, 255, 480, 222 },
    { L11 | M9, 464, 254, 496, 236 },
    { L11, 480, 226, 128, 255 },
    { L11, 480, 227, 336, 253 },
    { L11, 480, 229, 480, 249 },
    { L11, 480, 234, 288, 253 },
    { L11, 480, 248, 160, 253 },
    { L11, 480, 250, 480, 244 },
    { L11 | L12, 480, 252, 416, 252 },
    { L11, 496, 204, 416, 253 },
    { L11, 496, 206, 80, 253 },
    { L11, 496, 209, 400, 254 },
    { L11, 496, 219, 480, 255 },
    { L11, 496, 222, 480, 243 },
    { L11, 496, 228, 480, 228 },
    { L11, 496, 229, 128, 253 },
    { L11, 496, 238, 480, 253 },
    { L11, 496, 241, 304, 253 },
    { L11 | L12, 496, 249, 480, 230 },
    { L11, 496, 250, 176, 253 },
    { L11 | L12, 496, 252, 496, 215 },
    { L11, 496, 253, 496, 232 },
    { L12, 368, 253, 128, 254 },
    { M9, 448, 253, 256, 254 },
    { M9, 464, 252, 496, 211 },
    { M9, 480, 252, 272, 255 },
    { M10, 48, 255, 64, 255 },
    { M10, 80, 253, 240, 255 },
    { M10, 256, 253, 64, 254 },
    { M10, 304, 253, 352, 254 },
    { M10, 464, 253, 48, 254 },
    { L25, 352, 255, 256, 253 }
};

#define WALL_LEFT       -4585   /* x of the tiles' edges, as he sees the wall */
#define WALL_RIGHT      -4309
#define PICTURE_END     62      /* the last texel of a tile */

/* In the Lost Levels all corners of these faces have one texel. February's picture has no ribs. So they
 * show the tile on their left, mirrored: its frame is on the wall's edge then. Call it before move_images.
 * Returns how many faces. */
static int fill_wall(Drm *d)
{
    static const short low[3] = { WALL_LEFT, 11664, 6394 }, high[3] = { WALL_RIGHT, 12192, 8954 };
    long i;
    int made = 0, c;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        const long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE, entry = ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF);
        int at[3][3], texel[3][2], down;

        if (!is_drawn(d, face) || !face_in_box(d, face, low, high) || (g16(d, entry) != g16(d, entry + 4)) || (g16(d, entry) != g16(d, entry + 8)))
        {
            continue;
        }

        for (c = 0; c < 3; c++)
        {
            face_corner(d, face, c, at[c]);
        }

        down = MIN(at[0][2], MIN(at[1][2], at[2][2]));

        for (c = 0; c < 3; c++)
        {
            texel[c][0] = (at[c][0] == WALL_LEFT) ? PICTURE_END : 0;
            texel[c][1] = (at[c][2] == down) ? PICTURE_END : 0;
        }

        point_entry(d, own_entry(d, i), 384, 189, 416, 252, texel);
        made++;
    }

    return made;
}

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    static const int same[3] = { 0, 0, 0 };
    static const int fog[] = { LAIR1, LAIR11, LAIR12, LAIR24, LAIR25, LAIR3, LAIR5, LAIR15, LAIR19, LAIR23, LAIR26, LAIR27, LAIR28, LAIR29, LAIR30 };
    int i;

    for (i = 0; i < ROOMS; i++)
    {
        if (!light_unlit(&level[i], &level[ROOMS + i], same) || ((i != LAIR10) && !spread_light(&level[i])))
        {
            return "the light of lair1, lair4 or lair10 is not as expected";
        }
    }

    sort_in_place(&level[LAIR1]);
    lava_creatures(&level[LAIR1]);

    for (i = 0; i < COUNT(fog); i++)
    {
        set_fog(&level[fog[i]], 7000, 10000);
    }

    if ((straighten_tiles(&level[LAIR4], NULL) != 37) || (straighten_tiles(&level[LAIR10], NULL) != 63) ||
        (straighten_tiles(&level[MRLOCK10], NULL) != 6) || (straighten_tiles(&level[MRLOCK12], NULL) != 76))
    {
        return "the tiles of lair4, lair10, mrlock10 or mrlock12 are not as expected";
    }

    if (fill_wall(&level[LAIR4]) != 4)
    {
        return "the climbing wall of lair4 is not as expected";
    }

    if (!move_images(room, LAIRDR, moves, COUNT(moves)))
    {
        return "the textures round lair4 and lair11 are not as expected";
    }

    copy_tables(room, stand, COUNT(stand));

    if (!february_pictures(room[MRLOCK11].image))       /* it shows mrlock6 */
    {
        return "the block of mrlock11 has no place for the water";
    }

    if (!lair4_sound(&level[LAIR4], &sounds[LAIR4], &sounds[SKINNR9]) || !take_sounds(&level[LAIRDR], &level[SKGATE]) ||
        !mrlock12_sound(&level[MRLOCK12], &level[NDOOR], &sounds[MRLOCK12], &sounds[ORACLE5]))
    {
        return "the doors of lair4 and mrlock12 have other scripts, or the disc has other sounds";
    }

    if (!story_line(&level[LAIR11], AFTER_TUREL))
    {
        return "lair11 has no place for the scene after Turel";
    }

    return (lair_state(&level[LAIR4], &level[LAIR10]) && lair4_doors(&level[LAIR4])) ? NULL : "the door of lair4 or the wall of lair10 is not as expected";
}

const Route lair_light_route =
{
    {
        { "lair1", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair4", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "ml" },
        { "lair10", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair1", NULL, FEBRUARY_16, READ_LEVEL },
        { "lair4", NULL, FEBRUARY_16, READ_LEVEL },
        { "lair10", NULL, FEBRUARY_16, READ_LEVEL },
        { "mrlock10", NULL, NULL, NEW_LEVEL | EARLIER_BLOCK, "ml" },
        { "mrlock12", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS, "ml" },
        { "lair11", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" },
        { "lair12", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" },
        { "mrlock9", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" },
        { "lair24", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" },      /* these show the rooms beside them */
        { "lair25", NULL, NULL, NEW_LEVEL | NEW_BLOCK, "ml" },
        { "mrlock11", NULL, NULL, NEW_BLOCK },
        { "lairdr", "lairdr", NULL, NEW_LEVEL },
        { "skgate", "skgate", NULL, READ_LEVEL },
        { "ndoor", "ndoor", NULL, READ_LEVEL },
        { "skinnr9", NULL, NULL, READ_SOUNDS },
        { "oracle5", NULL, NULL, READ_SOUNDS },
        { "lair3", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair5", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair15", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair19", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair23", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair26", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair27", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair28", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair29", NULL, NULL, NEW_LEVEL, "ml" },
        { "lair30", NULL, NULL, NEW_LEVEL, "ml" }
    },
    FILES, change_rooms
};
