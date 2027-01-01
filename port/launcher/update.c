/*
 * The launcher's updates, for two kinds of builds on GitHub (fmil95/rewraithed):
 * the latest stable release, and the pre-release "nightly" of the newest main.
 * The version tells if a stable release is newer. A nightly has its commit for
 * that, as main can have an older version than the latest release.
 *
 * GitHub gives the size and the SHA-256 of each file. A download that does not
 * have both is never written to disk.
 *
 * editor.c downloads Blender with the same tasks.
 *
 * update_install is in port/linux/launcher/win32_qt.cpp for the other systems.
 * On Windows, its own tar.exe unpacks the zip (_win32.zip, or _debug-win32.zip
 * for a debug build) beside the game. Windows can rename a file in use (the
 * launcher itself), but not overwrite it. So each old file first gets the name
 * <name>.old. If one file can't be replaced, all old files go back. The next
 * start of the launcher deletes the .old files (update_cleanup).
 */
#include "update.h"

#include <rapi/rc_api_common.h>
#include <winhttp.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifdef _WIN32
#include <bcrypt.h>
#endif

#define RELEASES        "https://api.github.com/repos/fmil95/rewraithed/releases/"
#define FILES           "https://github.com/fmil95/rewraithed/releases/download/"
#define ANSWER_LIMIT    (1 << 20)

#if defined(__APPLE__)
#define FILE_SUFFIX     "_macos.dmg"
#elif !defined(_WIN32)
#define FILE_SUFFIX     "_linux.tar.gz"
#elif defined(_DEBUG)
#define FILE_SUFFIX     "_debug-win32.zip"
#else
#define FILE_SUFFIX     "_win32.zip"
#endif

const char *update_build = REWRAITHED_BUILD;

int update_own_nightly(void)
{
    return (update_build[0] != '\0') && (strcmp(update_build, "stable") != 0);
}

void update_version(wchar_t *out, int size)
{
    swprintf(out, size, update_own_nightly() ? L"%s nightly %.7hs" : L"%s", REWRAITHED_VERSION, update_build);
}

/* --- HTTP ----------------------------------------------------------------- */

/* length: the bytes so far. Gives 0 to end the request. */
static int progress(void *arg, size_t length)
{
    UpdateTask *task = (UpdateTask *)arg;
    DWORD before = task->got;

    task->got = task->before + (DWORD)length;

    if (!task->stop && ((task->got >> 18) != (before >> 18)))
    {
        PostMessageW(task->hwnd, WM_APP_UPDATE, 0, 0);
    }

    return !task->stop && !task->cancel && (task->got <= task->limit);
}

/* the answer's body into task->data. 0 if it is not whole. */
static int receive(HINTERNET request, const wchar_t *range, UpdateTask *task)
{
    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    size_t length = 0;

#ifndef _WIN32
    WinHttpSetProgress(request, progress, task);
#endif

    if (!WinHttpSendRequest(request, (range != NULL) ? range : L"Accept: application/vnd.github+json", (DWORD)-1L,
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, NULL) ||
        !WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
            &status, &statusSize, WINHTTP_NO_HEADER_INDEX))
    {
        return 0;
    }

    if (status != (DWORD)((range != NULL) ? 206 : 200))
    {
        if (status == 404)
        {
            task->error = L"GitHub does not have this build now";
        }

        return 0;
    }

    for (;;)
    {
        DWORD available = 0;
        DWORD read = 0;
        char *grown;

        if (!WinHttpQueryDataAvailable(request, &available))
        {
            return 0;
        }

        grown = (char *)realloc(task->data, length + available + 1);

        if (grown == NULL)
        {
            return 0;
        }

        task->data = grown;
        grown[length] = '\0';

        if (available == 0)
        {
            return 1;
        }

        if (!WinHttpReadData(request, grown + length, available, &read) || !progress(task, length + read))
        {
            return 0;
        }

        length += read;
    }
}

int update_get(const char *url, const wchar_t *range, UpdateTask *task)
{
    URL_COMPONENTSW uc;
    wchar_t wide[256];
    wchar_t host[256];
    wchar_t path[1024];
    HINTERNET session, connect, request;
    int ok;

    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 1024;
    swprintf(wide, 256, L"%hs", url);

    if (!WinHttpCrackUrl(wide, 0, 0, &uc))
    {
        return 0;
    }

    /* Windows checks the certificate, and does not follow a redirect from HTTPS to HTTP */
    session = WinHttpOpen(L"Rewraithed-Launcher/" REWRAITHED_VERSION, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    connect = (session != NULL) ? WinHttpConnect(session, host, uc.nPort, 0) : NULL;
    request = (connect != NULL) ? WinHttpOpenRequest(connect, L"GET", path, NULL, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : NULL;
    ok = (request != NULL) && receive(request, range, task);

    if (request != NULL) WinHttpCloseHandle(request);
    if (connect != NULL) WinHttpCloseHandle(connect);
    if (session != NULL) WinHttpCloseHandle(session);

    return ok;
}

/* --- the latest release ---------------------------------------------------- */

/* "0.99j" against "0.99k", "1.0": runs of digits by value, other characters
 * as they are */
static int version_compare(const char *a, const char *b)
{
    while (*a || *b)
    {
        if (isdigit((unsigned char)*a) && isdigit((unsigned char)*b))
        {
            unsigned long na = strtoul(a, (char **)&a, 10);
            unsigned long nb = strtoul(b, (char **)&b, 10);

            if (na != nb)
            {
                return (na < nb) ? -1 : 1;
            }
        }
        else
        {
            if (*a != *b)
            {
                return (*a < *b) ? -1 : 1;
            }

            a++;
            b++;
        }
    }

    return 0;
}

/* a string of GitHub's answer, "" for none. The buffer of response keeps it. */
static const char *text(rc_api_response_t *response, const rc_json_field_t *field)
{
    const char *value = NULL;

    return (rc_json_get_string(&value, &response->buffer, field, field->name) && (value != NULL)) ? value : "";
}

/* the file for this system goes into release */
static void read_files(UpdateRelease *release, rc_api_response_t *response, const rc_json_field_t *assets)
{
    rc_json_field_t fields[] = { RC_JSON_NEW_FIELD("browser_download_url"), RC_JSON_NEW_FIELD("digest"), RC_JSON_NEW_FIELD("size") };
    rc_json_field_t list = { 0 };
    rc_json_iterator_t files;
    uint32_t count;

    rc_json_get_optional_array(&count, &list, assets, assets->name);
    files.json = list.value_start;
    files.end = list.value_end;

    while ((count-- > 0) && rc_json_get_array_entry_object(fields, 3, &files))
    {
        const char *url = text(response, &fields[0]);
        const char *digest = text(response, &fields[1]);

        if (strstr(url, FILE_SUFFIX) != NULL)
        {
            snprintf(release->url, sizeof(release->url), "%s", url);
            snprintf(release->sha256, sizeof(release->sha256), "%s", (strncmp(digest, "sha256:", 7) == 0) ? digest + 7 : "");
            rc_json_get_optional_unum(&release->size, &fields[2], "size", 0);
        }
    }
}

/* "2026-12-26T..." to "December 26, 2026" */
static void read_date(const char *from, char *out, size_t size)
{
    static const char *const months[] = { "January", "February", "March", "April", "May", "June", "July", "August",
        "September", "October", "November", "December" };
    unsigned year, month, day;

    out[0] = '\0';

    if ((sscanf(from, "%4u-%2u-%2uT", &year, &month, &day) == 3) && (month >= 1) && (month <= 12))
    {
        snprintf(out, size, "%s %u, %u", months[month - 1], day, year);
    }
}

/* only text: no control characters */
static void read_notes(const char *from, wchar_t *out)
{
    int size = MultiByteToWideChar(CP_UTF8, 0, from, -1, NULL, 0);
    wchar_t *wide = (wchar_t *)calloc(size + 1, sizeof(wchar_t));
    int n = 0;
    int i;

    if (wide != NULL)
    {
        MultiByteToWideChar(CP_UTF8, 0, from, -1, wide, size);

        for (i = 0; wide[i] && (n < UPDATE_NOTES - 2); i++)
        {
            if (wide[i] == L'\n')
            {
                out[n++] = L'\r';
                out[n++] = L'\n';
            }
            else if ((wide[i] >= 0x20) && ((wide[i] < 0x7F) || (wide[i] > 0x9F)))
            {
                out[n++] = wide[i];
            }
        }
    }

    out[n] = L'\0';
    free(wide);
}

void update_read(UpdateRelease *release, const char *json)
{
    /* the reader wants its own two first */
    rc_json_field_t fields[] = { RC_JSON_NEW_FIELD("Success"), RC_JSON_NEW_FIELD("Error"), RC_JSON_NEW_FIELD("tag_name"),
        RC_JSON_NEW_FIELD("target_commitish"), RC_JSON_NEW_FIELD("published_at"), RC_JSON_NEW_FIELD("body"), RC_JSON_NEW_FIELD("assets") };
    rc_api_server_response_t answer = { json, strlen(json), 200 };
    rc_api_response_t response;
    int newer;

    memset(&response, 0, sizeof(response));
    rc_buffer_init(&response.buffer);

    if ((rc_json_parse_server_response(&response, &answer, fields, 7) == RC_OK) && (fields[2].value_start != NULL))
    {
        const char *version = text(&response, &fields[release->nightly ? 3 : 2]);

        if (release->nightly)
        {
            newer = strcmp(version, update_build) != 0;
            snprintf(release->version, sizeof(release->version), "%.7s", version);
        }
        else
        {
            char own[32];

            snprintf(own, sizeof(own), "%ls", REWRAITHED_VERSION);
            version += (*version == 'v');
            newer = update_own_nightly() || (version_compare(version, own) > 0);
            snprintf(release->version, sizeof(release->version), "%s", version);
        }

        read_date(text(&response, &fields[4]), release->date, sizeof(release->date));
        read_notes(text(&response, &fields[5]), release->notes);
        read_files(release, &response, &fields[6]);

        if (!newer)
        {
            release->found = UPDATE_NONE;
        }
        else if (release->url[0] == '\0')
        {
            release->found = UPDATE_NO_FILE;
        }
        else if ((strncmp(release->url, FILES, strlen(FILES)) == 0) && (release->sha256[0] != '\0'))
        {
            release->found = (!release->nightly && update_own_nightly()) ? UPDATE_BACK : UPDATE_NEWER;
        }
    }

    rc_buffer_destroy(&response.buffer);
}

/* every check of the downloaded file */
int update_verify(const UpdateRelease *release, const char *data, DWORD size)
{
    char sha256[65];

    update_sha256(data, size, sha256);

    return (size == release->size) && (sha256[0] != '\0') && (strcmp(sha256, release->sha256) == 0);
}

/* --- threads ---------------------------------------------------------------- */

static void drop(UpdateTask *task)
{
    if (InterlockedDecrement(&task->users) == 0)
    {
        free(task->data);
        free(task);
    }
}

void update_let_go(UpdateTask *task)
{
    if (task != NULL)
    {
        task->stop = 1;
        drop(task);
    }
}

/* the check, or the download of the release */
static const wchar_t *look_or_download(UpdateTask *task)
{
    int download = task->release.url[0] != '\0';
    const char *url = download ? task->release.url : task->release.nightly ? RELEASES "tags/nightly" : RELEASES "latest";

    if (!update_get(url, NULL, task))
    {
        return (task->error != NULL) ? task->error : download ? L"Could not download the update" : L"Could not reach GitHub";
    }

    if (!download)
    {
        update_read(&task->release, task->data);
        return (task->release.found == UPDATE_FAILED) ? L"GitHub's answer has a fault" : NULL;
    }

    return update_verify(&task->release, task->data, task->got) ? NULL : L"The download is damaged, so it was not installed";
}

static DWORD WINAPI task_thread(LPVOID param)
{
    UpdateTask *task = (UpdateTask *)param;

    task->error = task->work(task);
    InterlockedIncrement(&task->done);

    if (!task->stop)
    {
        PostMessageW(task->hwnd, WM_APP_UPDATE, 0, 0);
    }

    drop(task);

    return 0;
}

UpdateTask *update_run(HWND hwnd, const wchar_t *(*work)(UpdateTask *), const UpdateRelease *from)
{
    UpdateTask *task = (UpdateTask *)calloc(1, sizeof(*task));
    HANDLE thread;

    if (task == NULL)
    {
        return NULL;
    }

    if (from != NULL)
    {
        task->release = *from;
    }

    task->hwnd = hwnd;
    task->work = work;
    task->limit = (task->release.size != 0) ? task->release.size : ANSWER_LIMIT;
    task->users = 2;
    thread = CreateThread(NULL, 0, task_thread, task, 0, NULL);

    if (thread == NULL)
    {
        free(task);
        return NULL;
    }

    CloseHandle(thread);
    return task;
}

UpdateTask *update_start(HWND hwnd, int nightly, const UpdateRelease *file)
{
    static UpdateRelease newest;

    newest.nightly = nightly;
    return update_run(hwnd, look_or_download, (file != NULL) ? file : &newest);
}

/* --- Windows ---------------------------------------------------------------- */

#ifdef _WIN32

/* of data, or of file */
static void sha256(const char *data, DWORD size, FILE *file, char out[65])
{
    static char bytes[1 << 16];     /* one file at a time */
    BCRYPT_ALG_HANDLE algorithm = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    UCHAR digest[32];
    int ok;
    int i;

    out[0] = '\0';
    ok = (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) >= 0) &&
        (BCryptCreateHash(algorithm, &hash, NULL, 0, NULL, 0, 0) >= 0) &&
        (BCryptHashData(hash, (PUCHAR)data, size, 0) >= 0);

    while (ok && (file != NULL) && ((size = (DWORD)fread(bytes, 1, sizeof(bytes), file)) > 0))
    {
        ok = BCryptHashData(hash, (PUCHAR)bytes, size, 0) >= 0;
    }

    if (ok && (BCryptFinishHash(hash, digest, sizeof(digest), 0) >= 0))
    {
        for (i = 0; i < 32; i++)
        {
            snprintf(out + 2 * i, 3, "%02x", digest[i]);
        }
    }

    if (hash != NULL) BCryptDestroyHash(hash);
    if (algorithm != NULL) BCryptCloseAlgorithmProvider(algorithm, 0);
}

void update_sha256(const char *data, DWORD size, char out[65])
{
    sha256(data, size, NULL, out);
}

void update_sha256_file(FILE *file, char out[65])
{
    sha256(NULL, 0, file, out);
}

int update_can_install(void)
{
    return 1;
}

#define WORK_FOLDER L"rewraithed-update"

static void exe_folder(wchar_t *out)
{
    wchar_t *slash;

    GetModuleFileNameW(NULL, out, MAX_PATH);
    slash = wcsrchr(out, L'\\');

    if (slash != NULL)
    {
        *slash = L'\0';
    }
}

static int run_wait(wchar_t *cmdline)
{
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD code = 1;

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);

    if (!CreateProcessW(NULL, cmdline, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
    {
        return 0;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    return code == 0;
}

void update_remove_tree(const wchar_t *dir)
{
    wchar_t query[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;

    swprintf(query, MAX_PATH, L"%s\\*", dir);
    h = FindFirstFileW(query, &fd);

    if (h != INVALID_HANDLE_VALUE)
    {
        do
        {
            wchar_t path[MAX_PATH];

            if ((wcscmp(fd.cFileName, L".") == 0) || (wcscmp(fd.cFileName, L"..") == 0))
            {
                continue;
            }

            swprintf(path, MAX_PATH, L"%s\\%s", dir, fd.cFileName);

            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                update_remove_tree(path);
            }
            else
            {
                DeleteFileW(path);
            }
        } while (FindNextFileW(h, &fd));

        FindClose(h);
    }

    RemoveDirectoryW(dir);
}

/* the .old files in dir: deleted, or back to their names */
static void old_files(const wchar_t *dir, int restore)
{
    wchar_t old[MAX_PATH];
    wchar_t name[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;

    swprintf(old, MAX_PATH, L"%s\\*.old", dir);
    h = FindFirstFileW(old, &fd);

    if (h == INVALID_HANDLE_VALUE)
    {
        return;
    }

    do
    {
        swprintf(old, MAX_PATH, L"%s\\%s", dir, fd.cFileName);
        swprintf(name, MAX_PATH, L"%.*s", (int)wcslen(old) - 4, old);

        if (restore)
        {
            MoveFileExW(old, name, MOVEFILE_REPLACE_EXISTING);
        }
        else
        {
            DeleteFileW(old);
        }
    } while (FindNextFileW(h, &fd));

    FindClose(h);
}

/* the unpacked files of from into to: all of them, or none and the reason */
static int replace_files(const wchar_t *from, const wchar_t *to, wchar_t *error, int errorLen)
{
    int ok = 1;
    int pass;

    old_files(to, 0);

    /* first all old files get their .old name, then the new ones come */
    for (pass = 0; ok && (pass < 2); pass++)
    {
        wchar_t src[MAX_PATH];
        wchar_t dst[MAX_PATH];
        wchar_t old[MAX_PATH];
        WIN32_FIND_DATAW fd;
        HANDLE h;

        swprintf(src, MAX_PATH, L"%s\\*", from);
        h = FindFirstFileW(src, &fd);
        ok = h != INVALID_HANDLE_VALUE;

        while (ok)
        {
            swprintf(src, MAX_PATH, L"%s\\%s", from, fd.cFileName);
            swprintf(dst, MAX_PATH, L"%s\\%s", to, fd.cFileName);
            swprintf(old, MAX_PATH, L"%s.old", dst);

            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                /* disc and proto, which are empty */
                if (pass == 1) CreateDirectoryW(dst, NULL);
            }
            else if (pass == 1)
            {
                ok = MoveFileW(src, dst);
            }
            else if (GetFileAttributesW(dst) != INVALID_FILE_ATTRIBUTES)
            {
                ok = MoveFileW(dst, old);
            }

            if (!ok)
            {
                swprintf(error, errorLen, L"%s is in use. Close the game and try again.", fd.cFileName);
            }
            else if (!FindNextFileW(h, &fd))
            {
                break;
            }
        }

        FindClose(h);
    }

    if (!ok)
    {
        old_files(to, 1);
    }

    return ok;
}

int update_replace(const wchar_t *dir, const char *zip, DWORD size, wchar_t *error, int errorLen)
{
    wchar_t work[MAX_PATH];
    wchar_t archive[MAX_PATH];
    wchar_t files[MAX_PATH];
    wchar_t sys[MAX_PATH];
    wchar_t cmd[3 * MAX_PATH + 64];
    FILE *f;
    int ok;

    swprintf(work, MAX_PATH, L"%s\\" WORK_FOLDER, dir);
    swprintf(archive, MAX_PATH, L"%s\\update.zip", work);
    swprintf(files, MAX_PATH, L"%s\\files", work);
    update_remove_tree(work);
    CreateDirectoryW(work, NULL);
    CreateDirectoryW(files, NULL);
    f = _wfopen(archive, L"wb");
    ok = (f != NULL) && (fwrite(zip, 1, size, f) == size);

    if ((f != NULL) && (fclose(f) != 0))
    {
        ok = 0;
    }

    if (!ok)
    {
        swprintf(error, errorLen, L"It can't write to its folder.");
    }
    else
    {
        /* Windows 10 and later have bsdtar, which reads zips */
        GetSystemDirectoryW(sys, MAX_PATH);
        swprintf(cmd, sizeof(cmd) / sizeof(cmd[0]), L"\"%s\\tar.exe\" -xf \"%s\" -C \"%s\"", sys, archive, files);
        ok = run_wait(cmd);

        if (!ok)
        {
            swprintf(error, errorLen, L"It could not be unpacked.");
        }
    }

    ok = ok && replace_files(files, dir, error, errorLen);
    update_remove_tree(work);

    return ok;
}

int update_install(const char *data, DWORD size, wchar_t *error, int errorLen)
{
    wchar_t dir[MAX_PATH];
    wchar_t exe[MAX_PATH];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;

    exe_folder(dir);

    if (!update_replace(dir, data, size, error, errorLen))
    {
        return 0;
    }

    /* the new launcher */
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);

    if (CreateProcessW(exe, NULL, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi))
    {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }

    return 1;
}

static void delete_leftovers(void)
{
    wchar_t dir[MAX_PATH];
    wchar_t work[MAX_PATH];

    exe_folder(dir);
    swprintf(work, MAX_PATH, L"%s\\" WORK_FOLDER, dir);

    /* while another launcher installs, a failure needs the .old files */
    if (GetFileAttributesW(work) == INVALID_FILE_ATTRIBUTES)
    {
        old_files(dir, 0);
    }
}

static DWORD WINAPI cleanup_thread(LPVOID param)
{
    (void)param;
    delete_leftovers();

    /* right after an update, the old launcher can still run: again, once it is gone */
    Sleep(3000);
    delete_leftovers();

    return 0;
}

void update_cleanup(void)
{
    HANDLE thread = CreateThread(NULL, 0, cleanup_thread, NULL, 0, NULL);

    if (thread != NULL)
    {
        CloseHandle(thread);
    }
}

#endif
