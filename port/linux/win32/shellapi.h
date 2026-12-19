#pragma once
#include <windows.h>
#ifdef __cplusplus
extern "C"
#endif
HINSTANCE ShellExecuteA(HWND, const char *verb, const char *file, const char *, const char *, int);
