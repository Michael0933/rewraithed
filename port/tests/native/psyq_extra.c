/* LoadAverageCol (port/src/psyq_extra.c) rounds the sum of both colours' parts, not each part. */
#include "common.h"
#include "../common/check.h"

void LoadAverageCol(u_char *v0, u_char *v1, long p0, long p1, u_char *v2);

int main(void)
{
    int p0, p1, a, b, i;

    scenario = "blend of two colours";

    for (p0 = 0; p0 <= 4096; p0 += 256)
    {
        for (p1 = 0; p1 <= 4096; p1 += 256)
        {
            for (a = 0; a < 256; a += 5)
            {
                for (b = 0; b < 256; b += 3)
                {
                    u_char from[3] = { a, 255 - a, a / 2 }, to[3] = { b, b / 2, 255 - b };
                    u_char out[4] = { 0, 0, 0, 77 };

                    LoadAverageCol(from, to, p0, p1, out);

                    for (i = 0; i < 3; i++)
                    {
                        CHECK(out[i] == (u_char)((from[i] * p0 + to[i] * p1) >> 12));
                    }

                    CHECK(out[3] == 77);
                }
            }
        }
    }

    return 0;
}
