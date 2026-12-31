/* Force-included in port/linux/src/winhttp.c (cmake/Android.cmake): Android's C library has no
 * explicit_bzero. The empty assembly keeps the compiler from leaving the memset out. */
#ifndef REWRAITHED_ANDROID_CRT_H
#define REWRAITHED_ANDROID_CRT_H

#include <string.h>

static inline void explicit_bzero(void *data, size_t size)
{
    memset(data, 0, size);
    __asm__ __volatile__("" : : "r"(data) : "memory");
}

#endif
