/* The floors that a builder cut: their area, and what is over a place. Include it after small_room.h. */
#ifndef REWRAITHED_TEST_FLOOR_AREA_H
#define REWRAITHED_TEST_FLOOR_AREA_H

/* how many leaves of the room's first group have the face */
static int in_leaf(Drm *d, long face)
{
    long tree = find_tree(d, 0), leaf;
    int found = 0;

    for (leaf = ptr(d, tree + 4); leaf < ptr(d, tree + 8); leaf += LEAF_SIZE)
    {
        found += (face >= ptr(d, leaf + 8)) && (face < ptr(d, leaf + 8) + g16(d, leaf + 0xC) * FACE_SIZE);
    }

    return found;
}

/* the area of the faces at that height, and how many of them are over (x, y) */
static double floor_area(Drm *d, int z, int x, int y, int *over)
{
    double area = 0;
    long i;

    for (i = 0, *over = 0; i < g32(d, T(d) + T_NUMFACES); i++)
    {
        const long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE;
        int at[3][3], k, in = 1;
        double size;

        for (k = 0; k < 3; k++)
        {
            corner(d, face, k, at[k]);
        }

        if (!in_leaf(d, face) || (at[0][2] != z) || (at[1][2] != z) || (at[2][2] != z))
        {
            continue;
        }

        for (k = 0; k < 3; k++)
        {
            const int *a = at[k], *b = at[(k + 1) % 3];

            in = in && ((double)(b[0] - a[0]) * (y - a[1]) - (double)(b[1] - a[1]) * (x - a[0]) >= 0);
        }

        size = ((double)(at[1][0] - at[0][0]) * (at[2][1] - at[0][1]) - (double)(at[1][1] - at[0][1]) * (at[2][0] - at[0][0])) / 2;
        area += size;
        *over += in;
        CHECK(size > 0);
    }

    return area;
}

static double polygon(int sides, double r) { return sides / 2.0 * r * r * sin(2 * M_PI / sides); }

#endif
