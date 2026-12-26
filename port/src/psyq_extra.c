/*
 * PsyQ library functions the game uses that PsyCross does not provide.
 */
#include "common.h"

/* --- libgte ------------------------------------------------------------- */

MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1)
{
    MATRIX t;
    int i, j;

    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            t.m[i][j] = m0->m[j][i];
        }
    }

    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            m1->m[i][j] = t.m[i][j];
        }
    }

    return m1;
}

/* Same GTE sequence as the PsyQ gte_LoadAverageShort12 macro. */
void LoadAverageShort12(SVECTOR *v0, SVECTOR *v1, long p0, long p1, SVECTOR *v2)
{
    gte_lddp(p0);
    gte_ldsv(v0);
    gte_gpf12();
    gte_lddp(p1);
    gte_ldsv(v1);
    gte_gpl12();
    gte_stsv(v2);
}

/* Adds the parts of both colours, then rounds the sum. The game blends light and fog
 * into their last colour in each frame, so a rounded part makes them too dark. */
void LoadAverageCol(u_char *v0, u_char *v1, long p0, long p1, u_char *v2)
{
    VECTOR sum;

    gte_lddp(p0);
    gte_ldcv(v0);
    gte_gpf0();
    gte_lddp(p1);
    gte_ldcv(v1);
    gte_gpl0();
    gte_stlvnl(&sum);
    v2[0] = sum.vx >> 12;
    v2[1] = sum.vy >> 12;
    v2[2] = sum.vz >> 12;
}

/* RotMatrixZYX is with the C versions of the game's assembly (hasm/hasm_math.c). */

/* --- libgpu ------------------------------------------------------------- */

void SetDrawStp(DR_STP *p, int pbw)
{
    setlen(p, 2);
    p->code[0] = 0xE6000000 | (pbw != 0);
    p->code[1] = 0;
}

/* --- libcd -------------------------------------------------------------- */

int StCdIntrFlag;

int CdReset(int mode)
{
    (void)mode;
    return 1;
}

/* Disc check (CdlGetID): always pass. */
int checkagain(void)
{
    return 0;
}
