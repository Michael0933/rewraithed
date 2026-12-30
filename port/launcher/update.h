/*
 * The launcher's updates from GitHub (update.c), without their window
 * (update_window.c): stable releases and nightly builds.
 */
#ifndef REWRAITHED_UPDATE_H
#define REWRAITHED_UPDATE_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>

/* posted to the window of an UpdateTask when it has news: progress, or the end */
#define WM_APP_UPDATE (WM_APP + 1)

#define UPDATE_NOTES 16384

/* what a check found */
enum { UPDATE_FAILED, UPDATE_NO_FILE, UPDATE_NONE, UPDATE_NEWER, UPDATE_BACK };

typedef struct
{
    int nightly;                    /* the kind of build to look for */
    int found;                      /* UPDATE_*: _BACK is from a nightly to the stable release */
    char version[32];               /* "0.99x", or the short commit of a nightly */
    char date[32];                  /* "December 26, 2026" */
    char url[256];                  /* its file for this system */
    char sha256[65];
    uint32_t size;
    wchar_t notes[UPDATE_NOTES];    /* plain text, with \r\n */
} UpdateRelease;

/* A check or a download in a thread. The window can let go of it at any time. */
typedef struct UpdateTask
{
    HWND hwnd;
    const wchar_t *(*work)(struct UpdateTask *task);    /* what the thread does. It gives the error. */
    volatile LONG users;            /* the window and the thread */
    volatile LONG stop, done;
    volatile LONG cancel;           /* as stop, but the window waits for the end */
    volatile DWORD got;             /* bytes, with those before */
    DWORD before, limit;            /* the bytes of earlier parts of the file, and the most for got */
    char *data;                     /* the answer or the file, 0-terminated */
    const wchar_t *error;           /* for the player, or NULL */
    UpdateRelease release;
} UpdateTask;

/* "stable", the commit of a nightly, or "" for a build that does not update itself */
extern const char *update_build;

int update_own_nightly(void);

/* "0.99x", or "0.99x nightly 099dad5" */
void update_version(wchar_t *out, int size);

/* Downloads file, or looks for the newest build if it is NULL. NULL if no thread can start. */
UpdateTask *update_start(HWND hwnd, int nightly, const UpdateRelease *file);

/* Runs work in a thread. from: the release to start with, or NULL. NULL if no thread can start. */
UpdateTask *update_run(HWND hwnd, const wchar_t *(*work)(UpdateTask *), const UpdateRelease *from);

/* Puts the answer of url into task->data. range: a header as "Range: bytes=0-9" for a part of a file, or NULL.
 * 0 if the answer is not whole, or if the server does not give a part as a part. */
int update_get(const char *url, const wchar_t *range, UpdateTask *task);

/* stops the task, without waiting for its thread. task can be NULL. */
void update_let_go(UpdateTask *task);

/* Fills release from GitHub's answer. It is empty before, but for the kind of build in release->nightly. */
void update_read(UpdateRelease *release, const char *json);

/* 1 if data is the file that GitHub's answer describes */
int update_verify(const UpdateRelease *release, const char *data, DWORD size);

/* The system's part, in update.c for Windows and else in win32_qt.cpp. */

/* in hexadecimal digits, or "" if it fails */
void update_sha256(const char *data, DWORD size, char out[65]);
void update_sha256_file(FILE *file, char out[65]);

/* deletes a folder and what is in it */
void update_remove_tree(const wchar_t *dir);

/* 0 where the player downloads the file with the browser */
int update_can_install(void);

/* replaces the program with the one in data, or gives 0 and the reason. Then it starts the new one, if it can. */
int update_install(const char *data, DWORD size, wchar_t *error, int errorLen);

/* deletes what an update left: at the start of the launcher */
void update_cleanup(void);

#ifdef _WIN32
/* the part of update_install that changes the files in dir: all of them or none */
int update_replace(const wchar_t *dir, const char *zip, DWORD size, wchar_t *error, int errorLen);
#endif

#endif
