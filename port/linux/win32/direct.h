#pragma once
int CreateDirectoryA(const char *, void *);
#define _mkdir(path) CreateDirectoryA(path, 0)
