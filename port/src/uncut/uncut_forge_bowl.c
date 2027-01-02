/*
 * -uncut: the smaller bowl of the Spirit Forge and the Sunlight Forge. Both rooms of the Lost
 * Levels have the same bowl on the same step.
 *
 *  - The bowl is smaller. The retail game made the one of the Fire Forge smaller too. So
 *    Raziel can stand on the step, and the point of his blade reaches the bowl's middle.
 *  - The step's side is a slope that Raziel can walk up.
 *  - The hall's floor ends at the step, and the step's top at the bowl. Else the floor
 *    shows through the step, and Raziel walks through the bowl.
 *
 * Called from the two forges' builders.
 */
#include <math.h>

#include "uncut_forges.h"
#include "uncut_link.h"

/* Heights from the bowl's floor. Its rim is at 185. */
#define STEP_TOP        5
#define STEP_MIDDLE     -75
#define IN_BOWL         -1      /* the bowl's own floor, just under its side */

#define BOWL_CORNERS    48      /* four rings of twelve */

int fit_forge_bowl(Drm *d, const ForgeBowl *b)
{
    const short near[2] = { 280, b->middle[2] }, far[2] = { 540, (short)(b->middle[2] + 185) };     /* its foot and its rim. The step and what is over it stay */

    return pull_ring(d, b->middle, near, far, BOWL_PERCENT) >= BOWL_CORNERS;
}

int fit_forge_floors(Drm *d, Drm *scratch, const ForgeBowl *b)
{
    /* Raziel slides down from 45 degrees on, and the step's side is nearly upright. So its rings of corners
     * go in or out: the edge of its top, the middle, and the foot. */
    const struct { short near, far, height; } ring[] = { { 580, 760, STEP_TOP }, { 600, 770, STEP_MIDDLE }, { 680, 880, b->foot } };
    const short floor = b->middle[2], foot = (short)(floor + b->foot);
    long corner = ptr(d, T(d) + T_VERTICES), v;
    short in[OUTLINE_CORNERS + 1][2], round[OUTLINE_CORNERS + 1][2], step[OUTLINE_CORNERS + 1][2];
    int corners[3], i;

    /* the foot is a little over the floor. Now it goes on into it */
    for (v = 0; v < g32(d, T(d) + T_NUMVERTICES); v++, corner += VERTEX_SIZE)
    {
        int at[3];
        double r;

        read_place(d, corner, at);
        r = hypot(at[0] - b->middle[0], at[1] - b->middle[1]);

        if ((at[2] >= floor - 152) && (at[2] <= floor - 130) && (r >= 680) && (r <= 880))
        {
            p16(d, corner + 4, foot);
        }
    }

    for (i = 0; i < COUNT(ring); i++)
    {
        const short near[2] = { ring[i].near, (short)(floor + ring[i].height) }, far[2] = { ring[i].far, near[1] };

        pull_ring(d, b->middle, near, far, b->percent[i]);
    }

    corners[0] = find_outline(d, b->middle, floor, 250, 1.04, in);
    corners[1] = find_outline(d, b->middle, floor, 400, 0.99, round);
    corners[2] = find_outline(d, b->middle, foot, 1000, 0.99, step);

    return copy_floor(d, scratch, in, corners[0], floor + STEP_TOP, floor + IN_BOWL) &&
        cut_floor(d, scratch, round, corners[1], floor + STEP_TOP) && cut_floor(d, scratch, step, corners[2], floor + b->floor);
}
