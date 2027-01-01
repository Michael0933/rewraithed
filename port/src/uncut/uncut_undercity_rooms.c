/*
 * -uncut: the rooms of the Undercity (undrct1 to undrct26) after the
 * conversion of the Lost Levels, in copies (uncut_undercity.c):
 *
 *  - Video memory holds the textures of the room that Raziel is in. In some
 *    rooms, another neighbour's images are at the places that the next room
 *    needs. These images move to places that are free in all of these rooms.
 *  - The scripts of undrct17's upper doors name switches that the room does
 *    not have. They get those that stand beside the doors.
 *  - A gate that shuts on its block opens again.
 *  - The gate of undrct5 takes undrct8's block, and undrct12's takes the one behind the bars. The two
 *    beside the levers go.
 *  - The levers of undrct5 and undrct12 stand on a step, out of the blocks' way.
 *  - undrct3's block stands in its alcove again, as in February. The wall round it covers the block.
 *  - undrct1's lowest lamp comes out of the wall.
 *  - The walls of the chamber (undrct1 and undrct22) go up into the fog, and the doorway
 *    between its two halves goes up with them.
 *  - Raziel can hold the end of undrct1's wooden walkway. It gets an upright face.
 *  - undrct12's bars are whole.
 *  - The stairs of four rooms are free of the ramps that lie over them.
 *
 * Called from uncut_undercity.c.
 */
#include "uncut_routes.h"

/* the rooms whose block gets an image */
#define U1              (1 << UNDRCT1)
#define U2              (1 << UNDRCT2)
#define U3              (1 << UNDRCT3)
#define U4              (1 << UNDRCT4)
#define U5              (1 << UNDRCT5)
#define U8              (1 << UNDRCT8)
#define U9              (1 << UNDRCT9)
#define U10             (1 << UNDRCT10)
#define U11             (1 << UNDRCT11)
#define U12             (1 << UNDRCT12)
#define U15             (1 << UNDRCT15)
#define U16             (1 << UNDRCT16)
#define U20             (1 << UNDRCT20)
#define U21             (1 << UNDRCT21)
#define U22             (1 << UNDRCT22)
#define U26             (1 << UNDRCT26)
#define U_CITY9         (1 << CITY9)
#define U_CITY12        (1 << CITY12)
#define U_CITY16        (1 << CITY16)
#define PIPE            (U_CITY12 | U_CITY16)
#define RAILING         (U1 | U2 | U4 | U10 | U15 | U22 | U_CITY16)         /* these show undrct1 or undrct22 */
#define FEBRUARYS       ((1 << FEB_UNDRCT1) | (1 << FEB_UNDRCT22))
#define CITADEL         ((1 << CITY8) | (1 << CITY9) | (1 << CITY10) | (1 << UNDRCT25))

/* Each image that moves goes from its place in the file to its last one. The
 * blocks do not have room for all images. Two of undrct12 with more than 256
 * colours are not in undrct11's. A few small ones are not in undrct16's and
 * undrct26's.
 *
 * The bricks and the floor of February's pipe are the same pictures as those of
 * undrct1. That room has nothing like the iron plates (the first six), so they
 * become three of its stones. That look is this port's choice, not the
 * prototype's. The pipe starts with undrct1's block, so none of its images is
 * written. The stones' places are also free in the blocks of the cistern and of
 * the cellar, which shows the pipe's elbow.
 *
 * undrct15's image at (128, 0) gets another colour table only. undrct1 and
 * undrct16 have the same image with the old table. Both are right, because the
 * conversion puts the colours in the same order as move_images. */
static const ImageMove moves[] =
{
    /* April's city9 */
    { 0, 64, 64, 64, 0, 384, 228, 0, 0, 448, 255, CITADEL, U_CITY9 },
    { 0, 192, 64, 64, 0, 384, 141, 0, 64, 432, 255, CITADEL, U_CITY9 },
    { 16, 0, 64, 64, 0, 384, 140, 0, 128, 416, 255, CITADEL, U_CITY9 },
    { 16, 128, 64, 64, 0, 384, 138, 0, 192, 368, 255, CITADEL, U_CITY9 },
    { 16, 192, 64, 64, 0, 384, 132, 16, 128, 320, 255, CITADEL, U_CITY9 },
    { 32, 64, 64, 64, 0, 384, 130, 16, 192, 304, 255, CITADEL, U_CITY9 },
    { 80, 64, 64, 64, 0, 384, 137, 32, 64, 288, 255, CITADEL, U_CITY9 },
    { 96, 0, 64, 64, 0, 384, 131, 32, 128, 272, 255, CITADEL, U_CITY9 },
    { 96, 64, 64, 64, 0, 384, 129, 32, 192, 256, 255, CITADEL, U_CITY9 },
    { 96, 128, 64, 64, 0, 384, 128, 48, 0, 240, 255, CITADEL, U_CITY9 },
    { 112, 128, 64, 64, 0, 384, 135, 48, 64, 224, 255, CITADEL, U_CITY9 },
    { 112, 192, 64, 64, 0, 384, 167, 48, 128, 208, 255, CITADEL, U_CITY9 },
    { 128, 64, 64, 64, 0, 384, 172, 48, 192, 176, 255, CITADEL, U_CITY9 },
    { 128, 128, 64, 64, 0, 384, 178, 64, 64, 160, 255, CITADEL, U_CITY9 },
    { 128, 192, 64, 64, 0, 384, 169, 64, 128, 448, 254, CITADEL, U_CITY9 },
    { 176, 0, 64, 64, 0, 384, 133, 64, 192, 432, 254, CITADEL, U_CITY9 },
    { 176, 64, 64, 64, 0, 384, 236, 160, 64, 368, 254, CITADEL, U_CITY9 },
    { 208, 192, 64, 64, 0, 384, 170, 160, 128, 320, 254, CITADEL, U_CITY9 },
    { 224, 0, 64, 64, 0, 384, 139, 112, 191, 304, 254, CITADEL, U_CITY9 },
    { 224, 64, 64, 64, 0, 384, 145, 128, 0, 288, 254, CITADEL, U_CITY9 },
    { 256, 0, 64, 64, 0, 384, 165, 128, 64, 272, 254, CITADEL, U_CITY9 },
    { 384, 0, 64, 64, 0, 384, 174, 128, 128, 256, 254, CITADEL, U_CITY9 },
    { 384, 64, 64, 64, 0, 384, 173, 256, 128, 160, 253, CITADEL, U_CITY9 },
    { 416, 224, 32, 32, 0, 384, 150, 160, 0, 448, 253, CITADEL, U_CITY9 },
    { 432, 0, 64, 64, 0, 384, 136, 144, 0, 224, 254, CITADEL, U_CITY9 },
    { 432, 64, 64, 64, 0, 384, 143, 144, 64, 208, 254, CITADEL, U_CITY9 },
    { 432, 192, 64, 64, 0, 384, 166, 144, 128, 176, 254, CITADEL, U_CITY9 },
    { 448, 192, 64, 64, 0, 384, 134, 144, 192, 160, 254, CITADEL, U_CITY9 },

    /* February's pipe */
    { 32, 0, 64, 63, 0, 0, 252, 176, 126, 192, 254, 0, PIPE },
    { 336, 0, 64, 63, 0, 0, 233, 224, 126, 240, 254, 0, PIPE },
    { 336, 64, 64, 63, 0, 192, 237, 112, 126, 128, 254, 0, PIPE },
    { 368, 0, 64, 63, 0, 0, 251, 224, 126, 240, 254, 0, PIPE },
    { 368, 64, 64, 63, 0, 0, 234, 176, 126, 192, 254, 0, PIPE },
    { 496, 0, 64, 63, 0, 0, 253, 112, 126, 128, 254, 0, PIPE },
    { 48, 64, 64, 63, 0, 0, 245, 64, 0, 64, 255, 0, U_CITY16 },
    { 48, 128, 64, 63, 0, 0, 244, 208, 0, 208, 255, 0, U_CITY16 },
    { 48, 192, 64, 63, 0, 0, 243, 96, 63, 32, 255, 0, U_CITY16 },
    { 336, 128, 64, 63, 0, 0, 246, 384, 190, 368, 252, 0, U_CITY16 },
    { 400, 0, 64, 63, 0, 0, 241, 288, 189, 320, 253, 0, U_CITY16 },
    { 480, 32, 64, 63, 0, 0, 242, 96, 0, 192, 255, 0, U_CITY16 },
    { 480, 96, 64, 63, 0, 0, 254, 128, 63, 272, 252, 0, U_CITY16 },
    { 480, 160, 64, 63, 0, 192, 236, 144, 63, 256, 252, 0, U_CITY16 },

    /* the Undercity's rooms */
    { 0, 0, 64, 63, 0, 0, 255, 96, 63, 32, 255, U_CITY12 | U_CITY16 | U1 | U2 | U3 | U4 | U5 | U8 | U10 | U11 | U12 | U15 | U20 | U21 | U22,
      U1 | U2 | U4 | U5 | U10 | U11 | U20 | U21 },
    { 16, 0, 64, 63, 0, 16, 255, 128, 63, 272, 252, U_CITY12 | U_CITY16 | U1 | U2 | U3 | U4 | U5 | U8 | U10 | U11 | U12 | U15 | U20 | U21 |
      U22 | U26, U1 | U2 | U3 | U4 | U5 | U10 | U11 | U20 | U21 },
    { 32, 0, 64, 63, 0, 32, 255, 384, 190, 368, 252, U_CITY12 | U_CITY16 | U1 | U2 | U3 | U4 | U5 | U8 | U10 | U11 | U12 | U15 | U20 | U21 |
      U22, U1 | U2 | U4 | U5 | U10 | U11 | U20 | U21 },
    { 48, 0, 64, 63, 0, 48, 255, 144, 63, 256, 252, U_CITY12 | U_CITY16 | U1 | U2 | U3 | U4 | U5 | U10 | U11 | U12 | U15 | U20 | U21 | U22 |
      U26, U1 | U2 | U3 | U4 | U10 | U11 | U20 | U21 },
    { 64, 63, 64, 63, 0, 336, 255, 16, 0, 336, 255, U_CITY16 | U1 | U2 | U4 | U15 | U22, U1 },
    { 256, 189, 64, 63, 0, 288, 253, 48, 0, 304, 252, U_CITY16 | U1 | U2 | U4 | U15 | U22, U1 },
    { 80, 0, 64, 63, 0, 80, 255, 64, 63, 16, 255, U1 | U2 | U3 | U4 | U5 | U10 | U11 | U12 | U20 | U21 | U22 | U26, U2 | U3 | U4 | U10 | U11
      | U20 | U21 },
    { 0, 0, 64, 63, 0, 0, 255, 464, 189, 112, 69, U3 | U20 | U26, U3 },
    { 0, 126, 64, 63, 0, 112, 254, 176, 63, 0, 255, U3 | U5 | U8 | U9 | U20 | U21 | U26, U3 | U5 | U8 },
    { 32, 0, 64, 63, 0, 32, 255, 480, 189, 112, 68, U3 | U20 | U26, U3 },
    { 32, 189, 64, 31, 1, 256, 252, 64, 189, 464, 254, U3 | U20 | U26, U3 },
    { 64, 63, 64, 63, 1, 0, 252, 224, 126, 304, 255, U3 | U20 | U26, U3 },
    { 64, 189, 64, 31, 1, 256, 252, 464, 126, 368, 255, U3 | U20 | U26, U3 },
    { 80, 126, 64, 63, 0, 80, 254, 480, 63, 480, 252, U3 | U5 | U8 | U9 | U20 | U21 | U26, U3 | U5 | U8 },
    { 96, 63, 64, 63, 1, 256, 252, 160, 63, 112, 67, U3 | U20 | U26, U3 },
    { 96, 126, 64, 63, 0, 144, 254, 192, 126, 448, 253, U3 | U5 | U8 | U9 | U20 | U21 | U26, U3 | U5 | U8 },
    { 96, 189, 64, 31, 1, 160, 250, 208, 189, 288, 253, U3 | U20 | U26, U3 },
    { 112, 126, 64, 63, 0, 96, 254, 192, 63, 352, 252, U3 | U5 | U8 | U9 | U20 | U21 | U26, U3 | U5 | U8 },
    { 128, 63, 64, 63, 1, 256, 252, 256, 189, 464, 253, U1 | U3 | U4 | U5 | U8 | U20 | U21 | U26, U3 | U4 | U5 | U21 },
    { 128, 189, 64, 31, 1, 160, 250, 80, 189, 272, 253, U3 | U20 | U26, U3 },
    { 136, 126, 64, 63, 1, 0, 252, 160, 189, 480, 253, U3 | U5 | U8 | U20 | U21 | U26, U3 | U5 },
    { 160, 189, 64, 31, 1, 160, 250, 480, 126, 480, 254, U3 | U20 | U26, U3 },
    { 168, 126, 64, 63, 1, 160, 250, 208, 126, 144, 254, U3 | U5 | U8 | U20 | U21 | U26, U3 | U5 },
    { 176, 63, 64, 63, 0, 336, 255, 288, 189, 256, 255, U3 | U5 | U8 | U10 | U11 | U12 | U20 | U21 | U22 | U26, U3 | U5 | U10 | U11 },
    { 192, 63, 64, 63, 0, 368, 255, 336, 189, 464, 252, U3 | U5 | U8 | U10 | U11 | U12 | U20 | U21 | U22 | U26, U3 | U5 | U10 | U11 },
    { 200, 126, 64, 63, 1, 160, 250, 80, 126, 112, 254, U3 | U5 | U8 | U20 | U21 | U26, U3 | U5 },
    { 232, 126, 64, 63, 1, 256, 252, 48, 189, 416, 254, U3 | U20 | U26, U3 },
    { 264, 126, 64, 63, 1, 160, 250, 224, 189, 48, 255, U3 | U20 | U26, U3 },
    { 304, 0, 64, 63, 0, 256, 255, 80, 0, 416, 252, U1 | U3 | U4 | U5 | U10 | U11 | U12 | U20 | U21 | U22 | U26, U3 | U4 | U10 | U11 | U21 },
    { 328, 126, 64, 63, 1, 160, 250, 144, 189, 256, 253, U3 | U20 | U26, U3 },
    { 352, 63, 64, 63, 0, 432, 255, 192, 189, 448, 252, U3 | U5 | U8 | U9 | U20 | U21 | U26, U3 | U5 | U8 },
    { 368, 63, 64, 63, 0, 0, 254, 160, 126, 0, 254, U3 | U5 | U8 | U9 | U20 | U21 | U26, U3 | U5 | U8 },
    { 400, 63, 64, 63, 1, 0, 252, 352, 189, 288, 252, U3 | U5 | U8 | U11 | U12 | U20 | U21 | U26, U3 | U5 | U12 },
    { 400, 126, 64, 63, 1, 160, 250, 400, 63, 352, 253, U3 | U20 | U26, U3 },
    { 432, 63, 64, 63, 0, 400, 255, 144, 126, 416, 253, U3 | U20 | U26, U3 },
    { 432, 126, 64, 31, 1, 160, 250, 128, 189, 464, 255, U3 | U20 | U26, U3 },
    { 464, 126, 64, 63, 1, 160, 250, 112, 126, 336, 253, U3 | U20 | U26, U3 },
    { 480, 63, 64, 63, 0, 416, 255, 272, 189, 336, 252, U3 | U5 | U8 | U11 | U12 | U20 | U21 | U26, U3 | U5 | U12 },
    { 96, 63, 64, 63, 1, 256, 252, 112, 63, 80, 252, U1 | U4 | U5 | U8 | U21, U4 | U5 | U21 },
    { 64, 63, 64, 63, 1, 0, 252, 400, 189, 400, 252, U4 | U5 | U8 | U10 | U11 | U12 | U21 | U22, U5 | U10 | U11 | U21 },
    { 80, 0, 64, 63, 0, 80, 255, 464, 189, 96, 254, U5 | U8 | U21, U5 },
    { 144, 0, 64, 63, 0, 144, 255, 416, 189, 144, 252, U5 | U8 | U9 | U21, U5 | U8 },
    { 208, 0, 64, 63, 0, 208, 255, 208, 0, 400, 255, U5 | U8 | U21, U5 },
    { 432, 63, 64, 63, 0, 400, 255, 224, 189, 416, 253, U5 | U8 | U21, U5 },
    { 432, 126, 64, 31, 1, 160, 250, 480, 189, 304, 252, U5 | U8 | U21, U5 },
    { 464, 126, 64, 63, 1, 256, 252, 0, 126, 384, 253, U5 | U8 | U21, U5 },
    { 64, 0, 64, 63, 0, 64, 255, 112, 126, 432, 253, U5 | U8 | U9, U8 | U9 },
    { 320, 0, 64, 63, 0, 192, 255, 368, 63, 48, 252, U5 | U8 | U9, U8 | U9 },
    { 0, 0, 64, 63, 0, 0, 255, 80, 0, 496, 253, U8 | U9, U9 },
    { 32, 0, 20, 63, 1, 160, 250, 248, 128, 368, 253, U8 | U9, U9 },
    { 64, 63, 64, 15, 1, 160, 251, 480, 126, 224, 252, U8 | U9, U9 },
    { 64, 78, 64, 15, 1, 160, 251, 496, 189, 416, 252, U8 | U9, U9 },
    { 80, 0, 64, 63, 1, 160, 249, 96, 126, 32, 252, U8 | U9, U9 },
    { 96, 63, 64, 63, 1, 160, 249, 208, 189, 256, 252, U8 | U9, U9 },
    { 128, 0, 64, 63, 0, 32, 255, 176, 189, 0, 252, U8 | U9, U9 },
    { 128, 63, 64, 63, 1, 160, 249, 176, 126, 320, 252, U8 | U9, U9 },
    { 136, 126, 64, 63, 1, 160, 249, 320, 0, 192, 252, U8 | U9, U9 },
    { 160, 0, 64, 63, 0, 128, 255, 320, 189, 208, 252, U8 | U9, U9 },
    { 168, 126, 64, 63, 1, 160, 251, 0, 0, 160, 252, U8 | U9, U9 },
    { 176, 63, 64, 63, 1, 160, 251, 144, 0, 432, 252, U8 | U9, U9 },
    { 200, 126, 64, 63, 1, 160, 251, 432, 189, 64, 252, U8 | U9, U9 },
    { 208, 0, 64, 63, 1, 160, 251, 144, 63, 464, 128, U8 | U9, U9 },
    { 336, 0, 64, 63, 0, 160, 255, 80, 63, 464, 127, U8 | U9, U9 },
    { 368, 0, 64, 63, 0, 208, 255, 352, 63, 112, 252, U8 | U9, U9 },
    { 384, 63, 64, 63, 0, 400, 255, 448, 189, 144, 255, U8 | U9, U9 },
    { 384, 126, 64, 63, 0, 256, 255, 144, 126, 176, 252, U8 | U9, U9 },
    { 464, 126, 64, 63, 0, 288, 255, 32, 0, 464, 126, U8 | U9, U9 },
    { 480, 63, 64, 63, 0, 224, 255, 304, 189, 400, 253, U8 | U9, U9 },
    { 480, 126, 64, 63, 0, 352, 255, 368, 189, 128, 252, U8 | U9, U9 },
    { 96, 63, 64, 63, 1, 160, 251, 432, 189, 48, 255, U10 | U11 | U12 | U22, U10 | U11 },
    { 432, 63, 64, 63, 0, 400, 255, 496, 189, 352, 255, U10 | U11 | U12, U11 },
    { 0, 63, 96, 95, 1, 160, 251, 0, 126, 368, 255, U11 | U12, U12 },
    { 0, 158, 64, 63, 1, 160, 249, 416, 63, 464, 255, U11 | U12, U12 },
    { 128, 63, 64, 63, 1, 256, 254, 448, 189, 304, 252, U11 | U12, U12 },
    { 352, 0, 64, 63, 1, 160, 249, 16, 0, 480, 252, U11 | U12, U12 },
    { 464, 126, 64, 63, 1, 256, 252, 32, 0, 0, 255, U11 | U12, U12 },
    { 80, 0, 64, 63, 0, 256, 255, 448, 189, 432, 250, U1 | U15 | U16, U15 },
    { 128, 0, 64, 63, 0, 80, 255, 128, 0, 432, 251, U1 | U15 | U16, U15 },
    { 160, 0, 64, 63, 0, 128, 255, 480, 189, 240, 252, U1 | U15 | U16, U15 },
    { 224, 0, 64, 63, 0, 160, 255, 496, 189, 496, 253, U1 | U15 | U16, U15 },
    { 240, 0, 64, 63, 0, 224, 255, 464, 189, 416, 250, U1 | U15 | U16, U15 },
    /* the railing's wood */
    { 352, 128, 64, 64, 0, 64, 227, 32, 0, 0, 252, RAILING, FEBRUARYS, 63 },
    { 224, 64, 64, 64, 0, 48, 210, 304, 0, 16, 252, RAILING, FEBRUARYS, 63 },
    { 224, 128, 64, 64, 0, 48, 209, 304, 189, 32, 252, RAILING, FEBRUARYS, 63 }
};

/* Images that stay at their places, which are free in the blocks of more rooms */
static const SharedImage copies[] =
{
    { UNDRCT1, U8, 96, 0, 16, 63, 192, 255, 16 },
    { UNDRCT1, U4 | U22, 80, 63, 16, 63, 368, 255, 16 },
    { UNDRCT1, U22, 176, 63, 16, 63, 336, 253, 16 },
    { UNDRCT1, U22, 192, 63, 16, 63, 32, 253, 16 },
    { UNDRCT2, U8, 224, 0, 16, 63, 224, 255, 16 },
    { UNDRCT3, U8, 128, 0, 16, 63, 128, 255, 16 },
    { UNDRCT3, U8, 160, 0, 16, 63, 160, 255, 16 },
    { UNDRCT3, U8, 368, 0, 16, 63, 352, 255, 16 },
    { UNDRCT3, U8, 384, 63, 16, 127, 96, 255, 16 },
    { UNDRCT8, U5, 48, 0, 16, 63, 48, 255, 16 },
    { UNDRCT8, U5, 304, 0, 16, 63, 80, 255, 16 },
    { UNDRCT9, U8, 16, 0, 16, 63, 16, 255, 16 },
    { UNDRCT9, U8, 400, 63, 16, 63, 416, 255, 16 },
    { UNDRCT9, U8, 416, 63, 16, 63, 448, 255, 16 },
    { UNDRCT9, U8, 144, 189, 16, 63, 336, 253, 16 },
    { UNDRCT10, U11, 0, 63, 63, 63, 0, 0, 0 },
    { UNDRCT16, U15, 0, 0, 16, 63, 0, 255, 16 },
    { UNDRCT17, U16, 280, 0, 16, 63, 96, 255, 16 }
};

/* The pipe's pictures have 64 lines, from a multiple of 32 on. undrct1's are
 * without the last one. */
static void drop_last_line(Drm *d)
{
    long o = ptr(d, T(d) + T_TEXSTART), end = ptr(d, T(d) + T_TEXEND);
    int k;

    for (; (o + ENTRY_SIZE <= end) && (end <= d->size); o += ENTRY_SIZE)
    {
        for (k = 1; k < ENTRY_SIZE; k += 4)
        {
            d->body[o + k] = (unsigned char)(d->body[o + k] - (d->body[o + k] % 32 == 31));
        }
    }
}

int undercity_textures(Drm *level, LinkRoom *room)
{
    drop_last_line(&level[CITY12]);
    drop_last_line(&level[CITY16]);
    room[CITY12].base = room[CITY16].base = room[UNDRCT1].image;

    if (!move_images(room, UNDERCITY_ROOMS, moves, COUNT(moves)))
    {
        return 0;
    }

    share_images(room, copies, COUNT(copies));

    /* April's city9 gets the images of the rooms beside it. The cistern and the
     * pipe get each other's. The cellar shows the cistern with the pipe's elbow. The
     * warp gate's room keeps its files, so its places are free in the room beside it. */
    return copy_images(&level[CITY11], room[CITY11].image, room[CITY12].image) &&
        copy_images(&level[CITY12], room[CITY12].image, room[CITY11].image) &&
        copy_images(&level[CITY12], room[CITY12].image, room[CITY10].image) &&
        copy_images(&level[CITY8], room[CITY8].image, room[CITY9].image) &&
        copy_images(&level[CITY10], room[CITY10].image, room[CITY9].image) &&
        copy_images(&level[UNDRCT25], room[UNDRCT25].image, room[CITY9].image) &&
        copy_images(&level[UNDRCT23], room[UNDRCT23].image, room[UNDRCT26].image);
}

/* --- the scripts --- */

/* The two upper doors of undrct17 open with the switches beside them. Their
 * scripts name switches that the room does not have. */
static int fit_switches(Drm *d)
{
    /* the event, the UniqueID that it names, and the switch beside its door */
    static const struct { int event, gone, num; } doors[] = { { 6, 751, 1 }, { 7, 750, 2 } };
    int i;

    for (i = 0; i < COUNT(doors); i++)
    {
        long ob = find_object(d, find_event(d, doors[i].event), EVENT_ID_INSTANCE, O_ID, doors[i].gone);
        long intro = find_intro(d, "plswtch", doors[i].num);

        if ((ob == 0) || (intro == 0))
        {
            return 0;
        }

        p32(d, ob + O_ID, g32(d, intro + I_ID));
    }

    return 1;
}

/* A gate opens again when the block gets under it too late. In the Lost Levels it shuts on the
 * block, out of Raziel's reach, and the lever is dead then.
 *
 * Event 1 opens the gate, and both of its conditions ask for the lever. One is for a shut
 * gate (state 0). The other is for a gate that comes down after the puzzle was solved
 * (state 5). Here the first one is for both states. The second one asks for the block, not
 * for the lever. */
static int open_again(Drm *d)
{
    static const short state[] = { VARIABLE(1, 0) }, shut[] = { VARIABLE(1, 0), NUM(5), REMAINDER, NUM(0), AND };
    static const short lever[] = { OBJ(0), ATTR(ATTR_SWITCHON) };
    static const short place[] = { OBJ(2), ATTR(ATTR_POSITION), OBJ(3), ATTR(ATTR_POSITION) };
    static const short under[] = { OBJ(2), ATTR(ATTR_POSITION), OBJ(3), ATTR(ATTR_POSITION), AND };
    static const Edit edit[] =
    {
        { lever, COUNT(lever), NULL, 0, NULL, 0 },
        { state, COUNT(state), NULL, 0, shut, COUNT(shut) },
        { place, COUNT(place), NULL, 0, under, COUNT(under) }
    };
    long ev = find_event(d, 1);

    return (ev != 0) && (d->body[ev + E_NUMACTIONS] == 2) &&
           edit_script(d, ev, E_CONDITIONS, 0, &edit[1], 1) && edit_script(d, ev, E_CONDITIONS, 1, edit, COUNT(edit));
}

#define GATE_EVENTS     6       /* the events 1 to 6 are the gate's. The last one shuts it after the puzzle was solved */
#define GONE_BLOCK5     7448    /* UniqueIDs that no save has */
#define GONE_BLOCK12    7449
#define ROOM_REACH      10000   /* more than the rooms are long */
#define ROOM_HEIGHT     2000    /* undrct12's passage behind the bars is 2560 over the marker, and undrct5's pit 1920 under it */

/* The gate takes block `num` of the room `from`. The Lost Levels have another block near the lever, and it goes. In an
 * old save that one can have solved the gate. Then the gate stays open: it shuts only for a block that is in
 * the room at the marker's height, but not on the marker.
 * Raziel must be in the room too. He can shove undrct5's block in from undrct8, and water that moves while he goes
 * through a doorway ends at a wrong height (EVENT_ProcessMovingWater). */
static int take_block(Drm *d, Drm *from, int num, long gone)
{
    static const short block[] = { OBJ(2), ATTR(ATTR_POSITION) };
    static const short away[] =
    {
        OBJ(2), ATTR(ATTR_POSITION), ATTR(ATTR_CYLINDER), ROOM_REACH, ROOM_HEIGHT, OBJ(3), ATTR(ATTR_POSITION), AND,
        PLAYER, ATTR(ATTR_POSITION), ATTR(ATTR_SPHERE), ROOM_REACH, OBJ(3), ATTR(ATTR_POSITION), AND,
        OBJ(2), ATTR(ATTR_POSITION), OBJ(3), ATTR(ATTR_POSITION), NOT_EQUAL
    };
    static const Edit edit = { block, COUNT(block), NULL, 0, away, COUNT(away) };
    long own = find_intro(d, "pshblk", 0), other = find_intro(from, "pshblk", num), ob = (own != 0) && (other != 0);
    int event;

    for (event = 1; (event <= GATE_EVENTS) && (ob != 0); event++)
    {
        ob = find_object(d, find_event(d, event), EVENT_ID_INSTANCE, O_ID, g32(d, own + I_ID));

        if (ob != 0)
        {
            p32(d, ob + O_UNIT, g32(from, L_UNIT_ID));
            p32(d, ob + O_ID, g32(from, other + I_ID));
        }
    }

    return (ob != 0) && edit_script(d, find_event(d, GATE_EVENTS), E_CONDITIONS, 0, &edit, 1) && hide_object(d, "pshblk", 0, gone);
}

int undercity_scripts(Drm *level)
{
    return fit_switches(&level[UNDRCT17]) && open_again(&level[UNDRCT3]) && open_again(&level[UNDRCT5]) && open_again(&level[UNDRCT12]) &&
           take_block(&level[UNDRCT5], &level[UNDRCT8], 0, GONE_BLOCK5) && take_block(&level[UNDRCT12], &level[UNDRCT12], 2, GONE_BLOCK12);
}

/* --- the walls --- */

/* The wooden walkway of undrct1 has an opening over the water. Its floor is one flat
 * sheet, and Raziel holds only an edge with an upright face. The lowest beam of the
 * walkway's own picture is that face. */
static int add_edge(Drm *d)
{
    static const short corner[][3] =
    {
        { 12800, 4470, -6047 }, { 13440, 4470, -6047 }, { 14080, 4470, -6047 },
        { 12800, 4470, -6187 }, { 13440, 4470, -6187 }, { 14080, 4470, -6187 }
    };
    static const Quad quad[] =
    {
        { { 3, 4, 1, 0 }, 48, 126, 63, 48 }, { { 4, 5, 2, 1 }, 48, 126, 63, 48 },
        { { 4, 3, 0, 1 }, 48, 126, 63, 48 }, { { 5, 4, 1, 2 }, 48, 126, 63, 48 }        /* from the walkway */
    };

    return add_quads(d, corner, COUNT(corner), quad, COUNT(quad));
}

#define PANELS          7
#define ROWS            3
#define BAR_FACES       92      /* 72 of the 84 halves of the panels, and 20 across the room */
#define WALL_X          19840   /* the wall at both ends of the bars */
/* the height of a face's normal: a wall's is less than STEEP, and a floor's is more than NEAR_FLAT. A ramp has 3663 */
#define STEEP           1024
#define NEAR_FLAT       4000

/* a face of the bars: it has one of their two pictures, or it stands where they stand */
static int is_bar(Drm *d, long face)
{
    int k, at[3], out = 0;
    Tex x;

    if (drawn_entry(d, face, &x) == 0)
    {
        return 0;
    }

    for (k = 0; k < 3; k++)
    {
        face_corner(d, face, k, at);
        out = out || (at[0] > WALL_X);
    }

    return ((x.clutY == 255) && ((x.clutX == 432) || (x.clutX == 368))) || (out && (abs(normal_z(d, face)) < STEEP));
}

/* The bars round undrct12's upper floor. February 4 has them whole. Later builds lack some of
 * their faces, others show a floor, and some go across the room. All go, and new ones
 * have the same two pictures, seen from both sides. The wooden base under the bars also
 * gets its front, which no build has. */
static int fit_bars(Drm *d)
{
    static const short ring[PANELS + 1][2] =
    {
        { WALL_X, 19200 }, { 20480, 19371 }, { 20948, 19840 }, { 21120, 20480 }, { 21120, 21120 }, { 20948, 21760 }, { 20480, 22228 }, { WALL_X, 22400 }
    };
    static const short height[ROWS + 1] = { -3961, -3481, -2841, -2201 };
    static const short low[3] = { WALL_X, 19200, -3961 }, high[3] = { 21120, 22400, -2201 };
    static const Quad row[ROWS] = { { { 0 }, 352, 63, 95, 0, 1 }, { { 0 }, 0, 126, 95 }, { { 0 }, 352, 63, 95 } };
    enum { WIDE = PANELS + 1, CORNERS = (ROWS + 1) * WIDE, FRONT = 3 };
    short corner[CORNERS + 2][3];
    Quad quad[PANELS * ROWS * 2 + 1];
    int i, k;

    for (i = 0; i < CORNERS + 2; i++)
    {
        const short *at = ring[(i < CORNERS) ? i % WIDE : FRONT + i - CORNERS];

        corner[i][0] = at[0];
        corner[i][1] = at[1];
        corner[i][2] = (i < CORNERS) ? height[i / WIDE] : -4121;
    }

    for (i = 0; i < PANELS * ROWS * 2; i++)
    {
        int r = i / 2 / PANELS, a = r * WIDE + i / 2 % PANELS, inner = i & 1;

        quad[i] = row[r];

        for (k = 0; k < 4; k++)
        {
            quad[i].at[k] = (unsigned char)(a + (((k == 0) || (k == 3)) ? inner : !inner) + ((k > 1) ? WIDE : 0));
        }
    }

    quad[i] = (Quad){ { CORNERS, CORNERS + 1, FRONT + 1, FRONT }, 448, 189, 63 };

    return (drop_some(d, low, high, is_bar) == BAR_FACES) && add_quads(d, corner, COUNT(corner), quad, COUNT(quad));
}

static int is_ramp(Drm *d, long face)
{
    int z = normal_z(d, face);

    return (z > STEEP) && (z < NEAR_FLAT);
}

/* A ramp lies over these stairs, and the steps come through it. The stairs are whole
 * under it, so the ramp goes. undrct25 keeps its ramp: it does not show, and Raziel walks on
 * it, not on the steps. */
static int free_stairs(Drm *level)
{
    static const struct { int room, faces; short low[3], high[3]; } stairs[] =
    {
        { UNDRCT3, 6, { 21740, 7340, -12140 }, { 23700, 8660, -11460 } },
        { UNDRCT8, 16, { 2800, -1610, -4925 }, { 4750, 980, -3610 } },
        { UNDRCT9, 6, { 4770, 4470, -4780 }, { 6090, 6420, -4100 } },
        { UNDRCT9, 6, { 4770, -1930, -4140 }, { 6090, 20, -3460 } },
        { UNDRCT9, 6, { 2850, -15, -4140 }, { 11210, 1300, -3460 } },
        { UNDRCT9, 8, { 2850, 3190, -4140 }, { 11210, 4500, -3460 } },
        { UNDRCT9, 6, { 7970, -1930, -4140 }, { 9290, 20, -3460 } },
        { UNDRCT9, 6, { 7970, 4470, -4780 }, { 9290, 6420, -4100 } },
        { UNDRCT12, 37, { 16600, 16600, -6700 }, { 20500, 19240, -4740 } },
        { UNDRCT12, 6, { 21100, 18540, -5420 }, { 23700, 19860, -4740 } }
    };
    int i;

    for (i = 0; i < COUNT(stairs); i++)
    {
        if (drop_some(&level[stairs[i].room], stairs[i].low, stairs[i].high, is_ramp) != stairs[i].faces)
        {
            return 0;
        }
    }

    return 1;
}

/* The Lost Levels' walls end 640 over the last ring, and undrct22 has no fog that hides their end. Raziel can
 * also jump over their doorway between the two halves. Then he is still in the old half for the game. */
#define WALL_TOPS       (-300)  /* all walls that end over this height go on */
#define INTO_FOG        8032    /* 11 tiles over the towers. The fog ends 8000 from the camera */
#define HIGHER          6       /* undrct22 is so much higher than undrct1 */

static int raise_chamber(Drm *half, Drm *other)
{
    take_fog(other, half);

    return raise_walls(half, WALL_TOPS, INTO_FOG) && raise_walls(other, WALL_TOPS, INTO_FOG + HIGHER) &&
           raise_doorway(half, 99, INTO_FOG) && raise_doorway(other, 98, INTO_FOG + HIGHER);
}

#define STEP            160     /* the height of undrct3's step, which is a curb's */

/* Two levers stand on the bare floor, in the way of the blocks. They get a step of one tile as undrct3's lever
 * has it, beside the curb and with the curb's picture. The floor under it stays: in an old save a block can
 * stand on that tile, and it would fall out of the room. */
static int raise_levers(Drm *level)
{
    /* the corner of the tile with the lowest x and y, the floor, and the side with the curb (as in `side`) */
    static const struct { int room; short x, y, z; int curb; short pictureX, pictureY; } step[] =
    {
        { UNDRCT5, 12800, 23040, -4121, 2, 160, 189 }, { UNDRCT12, 15360, 21760, -6681, 3, 192, 0 }
    };
    static const unsigned char side[][4] = { { 1, 3, 5, 7 }, { 0, 2, 3, 1 }, { 2, 4, 5, 3 }, { 4, 6, 7, 5 }, { 6, 0, 1, 7 } };      /* the top, -y, +x, +y, -x */
    int i, k;

    for (i = 0; i < COUNT(step); i++)
    {
        Drm *d = &level[step[i].room];
        const short low[3] = { step[i].x, step[i].y, step[i].z }, high[3] = { step[i].x + TILE, step[i].y + TILE, step[i].z + STEP };
        short corner[8][3];
        Quad quad[COUNT(side)];
        int quads = 0;
        long lever;

        for (k = 0; k < COUNT(corner); k++)         /* round the tile, each with the one over it */
        {
            corner[k][0] = ((k >= 2) && (k < 6)) ? high[0] : low[0];
            corner[k][1] = (k >= 4) ? high[1] : low[1];
            corner[k][2] = (k & 1) ? high[2] : low[2];
        }

        for (k = 0; k < COUNT(side); k++)
        {
            if (k != step[i].curb)
            {
                quad[quads++] = (Quad){ { side[k][0], side[k][1], side[k][2], side[k][3] }, step[i].pictureX, step[i].pictureY, 63 };
            }
        }

        if (!add_quads(d, corner, COUNT(corner), quad, quads) || ((lever = find_intro(d, "lngswch", 0)) == 0))
        {
            return 0;
        }

        p16(d, lever + I_PLACE + 4, high[2]);
    }

    return 1;
}

/* The block of undrct3 stood in an alcove in the wall in February. The Lost Levels shut the alcove and put
 * the block in the middle of the room. The room still has the alcove's pictures. The light at the back and the
 * block's place are those of February's room. */
static int open_alcove(Drm *d, Drm *february)
{
    /* the opening, then the back: each from the lowest corner to the highest one */
    static const short corner[][3] =
    {
        { 21119, 6079, -12121 }, { 21119, 6719, -12121 }, { 21119, 6079, -11481 }, { 21119, 6719, -11481 },
        { 20479, 6079, -12121 }, { 20479, 6719, -12121 }, { 20479, 6079, -11481 }, { 20479, 6719, -11481 }
    };
    static const Quad quad[] =
    {
        { { 4, 5, 7, 6 }, 208, 63, 63 }, { { 0, 4, 6, 2 }, 208, 63, 63 }, { { 5, 1, 3, 7 }, 208, 63, 63 },       /* the back and the two sides */
        { { 4, 0, 1, 5 }, 224, 126, 63 }, { { 6, 7, 3, 2 }, 144, 126, 63 }                                     /* the floor and the roof */
    };
    long block, before;
    int k, light[6];

    /* add_quads moves the room's objects, so the block comes after it */
    if ((drop_faces(d, corner[0], corner[3]) != 2) || !add_quads(d, corner, COUNT(corner), quad, COUNT(quad)) ||
        ((block = find_intro(d, "pshblk", 0)) == 0) || ((before = find_intro(february, "pshblk", 0)) == 0))
    {
        return 0;
    }

    for (k = 4; k < COUNT(corner); k++)
    {
        const long dark = find_corner(february, corner[k]);

        if (dark < 0)
        {
            return 0;
        }

        get_light(february, dark, light);
        put_light(d, find_corner(d, corner[k]), light);
    }

    memcpy(d->body + block + I_PLACE, february->body + before + I_PLACE, 3 * sizeof(short));

    return !d->bad && !february->bad;
}

/* The wall round the alcove is almost as far away as the block, so the game draws the block over it. The wall sorts nearer.
 * Beside the alcove, -10 would cover Raziel's arm when he slides along it. Over it, -3 would cover the edge of a lamp.
 * 1, or 0 for another wall. */
static int cover_block(Drm *d)
{
    static const short beside[2][3] = { { 21119, 5439, -12121 }, { 21119, 7360, -11481 } };
    static const short over[2][3] = { { 21119, 5439, -11481 }, { 21119, 7360, -10841 } };

    return (push_faces(d, 0, beside, -6) == 4) && (push_faces(d, 0, over, -2) == 6);
}

/* The lamp hangs 279 inside its wall in all builds, and the others 50 to 68. It goes 217 to +y, out of the wall.
 * 1, or 0 for no such lamp. */
static int move_lamp(Drm *d)
{
    const long lamp = find_intro(d, "lantrn", 0);

    if (lamp == 0)
    {
        return 0;
    }

    p16(d, lamp + I_PLACE + 2, g16(d, lamp + I_PLACE + 2) + 217);

    return 1;
}

int undercity_walls(Drm *level)
{
    return raise_levers(level) && open_alcove(&level[UNDRCT3], &level[FEB_UNDRCT3]) && cover_block(&level[UNDRCT3]) &&
           add_edge(&level[UNDRCT1]) && move_lamp(&level[UNDRCT1]) && fit_bars(&level[UNDRCT12]) && free_stairs(level) &&
           raise_chamber(&level[UNDRCT1], &level[UNDRCT22]);
}
