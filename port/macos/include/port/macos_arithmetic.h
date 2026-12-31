/* Force-included ahead of the converted C (cmake/MacOS.cmake). WebAssembly stops the program at
 * these operations, but the game needs a result:
 * - A division by zero gives the R3000's result, as in port/linux/src/startup.c.
 * - A float outside the range of an integer gives x86's result. */
#ifndef REWRAITHED_MACOS_ARITHMETIC_H
#define REWRAITHED_MACOS_ARITHMETIC_H

#include "w2c2_base.h"

#undef I32_DIV_S
#undef I32_REM_S
#undef I64_DIV_S
#undef I64_REM_S
#undef DIV_U
#undef REM_U
#define I32_DIV_S(x, y) divide32((I32)(x), (I32)(y))
#define I32_REM_S(x, y) remainder32((I32)(x), (I32)(y))
#define I64_DIV_S(x, y) divide64((I64)(x), (I64)(y))
#define I64_REM_S(x, y) remainder64((I64)(x), (I64)(y))
#define DIV_U(x, y) ((y) == 0 ? ~(y) : (x) / (y))
#define REM_U(x, y) ((y) == 0 ? (x) : (x) % (y))

static inline U32 divide32(I32 x, I32 y)
{
    return (y == 0) ? ((x < 0) ? 1u : ~0u) : (y == -1) ? 0u - (U32)x : (U32)(x / y);
}

static inline U32 remainder32(I32 x, I32 y)
{
    return (y == 0) ? (U32)x : (y == -1) ? 0 : (U32)(x % y);
}

static inline U64 divide64(I64 x, I64 y)
{
    return (y == 0) ? ((x < 0) ? 1ull : ~0ull) : (y == -1) ? 0ull - (U64)x : (U64)(x / y);
}

static inline U64 remainder64(I64 x, I64 y)
{
    return (y == 0) ? (U64)x : (y == -1) ? 0 : (U64)(x % y);
}

#undef I32_TRUNC_SAT_S_F32
#undef I32_TRUNC_SAT_S_F64
#undef I32_TRUNC_SAT_U_F32
#undef I32_TRUNC_SAT_U_F64
#define I32_TRUNC_SAT_S_F32(x) truncate_to_32(x)
#define I32_TRUNC_SAT_S_F64(x) truncate_to_32(x)
#define I32_TRUNC_SAT_U_F32(x) (U32)truncate_to_64(x)
#define I32_TRUNC_SAT_U_F64(x) (U32)truncate_to_64(x)

static inline U32 truncate_to_32(F64 x)
{
    return (x > -2147483649.0 && x < 2147483648.0) ? (U32)(I32)x : 0x80000000u;
}

static inline U64 truncate_to_64(F64 x)
{
    return (x >= -9223372036854775808.0 && x < 9223372036854775808.0) ? (U64)(I64)x : 1ull << 63;
}

#endif
