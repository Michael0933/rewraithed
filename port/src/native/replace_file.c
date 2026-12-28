/*
 * A new file takes the place of an old one in one step, so there is never half a file. It
 * returns 1, or 0 for a failure. The C library's rename does not replace a file on Windows.
 *
 * Called from write_file in achievement_list.c.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int port_replace_file(const char *from, const char *to)
{
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING) != 0;
}
