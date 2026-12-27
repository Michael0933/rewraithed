/* The launcher's update checks (port/launcher/update.c): what it takes from GitHub's answer, what it
 * refuses, and on Windows the install into a folder of its own. Linux runs it with the launcher's
 * libraries, Windows with its own ones. */
#include "update.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT(a)    ((int)(sizeof(a) / sizeof((a)[0])))
#define FILES       "https://github.com/fmil95/rewraithed/releases/download/"
#define NEW         "1111111111111111111111111111111111111111"
#define OWN         "2222222222222222222222222222222222222222"
#ifdef _WIN32
#define OURS        "_win32.zip"
#else
#define OURS        "_linux.tar.gz"
#endif

static const char file[] = "the new version";
static char fileHash[65];
static int failures;
static UpdateRelease found;

static void check(int ok, const char *scenario, const char *what)
{
    if (!ok)
    {
        fprintf(stderr, "FAIL: %s: %s\n", scenario, what);
        failures++;
    }
}

/* what a scenario changes in a good answer. NULL: as in the good one. */
typedef struct
{
    const char *tag, *commit, *date, *notes, *url, *digest, *size, *end;
} Answer;

/* an answer with GitHub's order and nesting, and other systems' files before ours */
static char *answer(const Answer *a, int nightly)
{
    const char *tag = a->tag ? a->tag : nightly ? "nightly" : "v99.0";
    char url[400], digest[100];
    char *json = (char *)malloc(300000);

    snprintf(url, sizeof(url), "%s%s/rewraithed%s", FILES, tag, OURS);
    snprintf(digest, sizeof(digest), "\"sha256:%s\"", fileHash);
    snprintf(json, 300000,
        "{\"url\": \"https://api.github.com/x\", \"id\": 496723689, \"author\": {\"login\": \"a\", \"site_admin\": false},\n"
        " \"tag_name\": \"%s\", \"target_commitish\": \"%s\", \"draft\": false, \"published_at\": \"%s\",\n"
        " \"assets\": [\n"
        "  {\"name\": \"a\", \"size\": 1, \"digest\": null, \"browser_download_url\": \"" FILES "%s/rewraithed_debug-win32.zip\"},\n"
        "  {\"name\": \"b\", \"uploader\": {\"id\": 1, \"tags\": [1, -2.5, [], {}]}, \"size\": %s, \"digest\": %s,\n"
        "   \"browser_download_url\": \"%s\"},\n"
        "  {\"name\": \"c\", \"size\": 3, \"digest\": \"sha256:0\", \"browser_download_url\": \"" FILES "%s/rewraithed_other.dmg\"}],\n"
        " \"body\": %s}%s",
        tag, a->commit ? a->commit : nightly ? NEW : "main", a->date ? a->date : "2026-12-26T05:17:00Z", tag,
        a->size ? a->size : "15", a->digest ? a->digest : digest, a->url ? a->url : url, tag,
        a->notes ? a->notes : "\"Notes\"", a->end ? a->end : "");
    return json;
}

static int read_answer(const Answer *a, const char *build, int nightly)
{
    char *json = answer(a, nightly);

    memset(&found, 0, sizeof(found));
    found.nightly = nightly;
    update_build = build;
    update_read(&found, json);
    free(json);
    return found.found;
}

static void compares(void)
{
    static const struct
    {
        const char *name, *build;
        int nightly;
        Answer answer;
        int found;
        const char *version;
    } rows[] = {
        { "stable, newer", "stable", 0, { 0 }, UPDATE_NEWER, "99.0" },
        { "stable, a later letter", "stable", 0, { "v0.99z" }, UPDATE_NEWER, "0.99z" },
        { "stable, a longer number", "stable", 0, { "v0.100a" }, UPDATE_NEWER, "0.100a" },
        { "stable, older", "stable", 0, { "v0.9" }, UPDATE_NONE, "0.9" },
        { "stable, an earlier letter", "stable", 0, { "v0.99a" }, UPDATE_NONE, "0.99a" },
        { "stable, no v", "stable", 0, { "99.0" }, UPDATE_NEWER, "99.0" },
        { "stable to nightly", "stable", 1, { 0 }, UPDATE_NEWER, "1111111" },
        { "nightly, another commit", OWN, 1, { 0 }, UPDATE_NEWER, "1111111" },
        { "nightly, the same commit", OWN, 1, { NULL, OWN }, UPDATE_NONE, "2222222" },
        { "nightly to a newer stable", OWN, 0, { 0 }, UPDATE_BACK, "99.0" },
        { "nightly to an older stable", OWN, 0, { "v0.1" }, UPDATE_BACK, "0.1" },
        { "no file for this system", "stable", 0, { .url = FILES "v99.0/rewraithed_other.zip" }, UPDATE_NO_FILE, "99.0" },
        { "no file, but nothing newer", "stable", 0, { .tag = "v0.1", .url = FILES "v0.1/x.zip" }, UPDATE_NONE, "0.1" },
    };
    char own[40];
    Answer same = { own };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        check(read_answer(&rows[i].answer, rows[i].build, rows[i].nightly) == rows[i].found, rows[i].name, "found");
        check(strcmp(found.version, rows[i].version) == 0, rows[i].name, "version");
        check(strcmp(found.date, "December 26, 2026") == 0, rows[i].name, "date");
        check(wcscmp(found.notes, L"Notes") == 0, rows[i].name, "notes");
    }

    snprintf(own, sizeof(own), "v%ls", REWRAITHED_VERSION);
    check(read_answer(&same, "stable", 0) == UPDATE_NONE, "stable, the same", "found");

    read_answer(&rows[0].answer, "stable", 0);
    check(strcmp(found.url, FILES "v99.0/rewraithed" OURS) == 0, "a good answer", "address");
    check(found.size == strlen(file), "a good answer", "size");
    check(strcmp(found.sha256, fileHash) == 0, "a good answer", "checksum");
}

static void refuses(void)
{
#define HASH "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
    static const struct
    {
        const char *name;
        Answer answer;
    } rows[] = {
        { "no checksum", { .digest = "null" } },
        { "another algorithm", { .digest = "\"sha512:" HASH "\"" } },
        { "another host", { .url = "https://example.com/fmil95/rewraithed/releases/download/v99.0/a" OURS } },
        { "a longer host", { .url = "https://github.com.evil.example/fmil95/rewraithed/releases/download/v99.0/a" OURS } },
        { "another repository", { .url = "https://github.com/evil/rewraithed/releases/download/v99.0/a" OURS } },
        { "http", { .url = "http://github.com/fmil95/rewraithed/releases/download/v99.0/a" OURS } },
        { "an open list", { .notes = "\"a\", \"b\": [1, 2" } },
    };
    char *json = answer(&rows[0].answer, 0);
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        check(read_answer(&rows[i].answer, "stable", 0) == UPDATE_FAILED, rows[i].name, "refused");
    }

    json[strlen(json) / 2] = '\0';
    memset(&found, 0, sizeof(found));
    update_read(&found, json);
    check(found.found == UPDATE_FAILED, "a cut answer", "refused");
    memset(&found, 0, sizeof(found));
    update_read(&found, "{}");
    check(found.found == UPDATE_FAILED, "an empty answer", "refused");
    free(json);
}

static void notes(void)
{
    static const struct
    {
        const char *name, *json;
        const wchar_t *text;
    } rows[] = {
        { "escapes", "\"a\\\"b\\\\c\\/d\"", L"a\"b\\c/d" },
        { "letters", "\"\\u00e9 \\ud83d\\ude00 \xc3\xa9\"", L"\u00e9 \U0001F600 \u00e9" },
        { "line ends", "\"a\\nb\\r\\nc\"", L"a\r\nb\r\nc" },
        { "control characters", "\"a\\u0007\\u001b[1m\\u007f\\u0085b\"", L"a[1mb" },
        { "no notes", "null", L"" },
    };
    static char big[60000];
    Answer a = { .notes = big };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        Answer one = { .notes = rows[i].json };

        check(read_answer(&one, "stable", 0) == UPDATE_NEWER, rows[i].name, "found");
        check(wcscmp(found.notes, rows[i].text) == 0, rows[i].name, "text");
    }

    /* longer than the limit */
    big[0] = '"';

    for (i = 0; i < 20000; i++)
    {
        memcpy(big + 1 + 2 * i, "\\n", 2);
    }

    strcpy(big + 40001, "\"");
    check(read_answer(&a, "stable", 0) == UPDATE_NEWER, "many lines", "found");
    check((wcslen(found.notes) < UPDATE_NOTES) && (wcslen(found.notes) % 2 == 0), "many lines", "length");
}

static void checksums(void)
{
    static const Answer good;
    char hash[65];

    /* a published test value */
    update_sha256("abc", 3, hash);
    check(strcmp(hash, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0, "SHA-256", "abc");

    read_answer(&good, "stable", 0);
    check(update_verify(&found, file, (DWORD)strlen(file)), "the file", "taken");
    check(!update_verify(&found, "the new versiom", (DWORD)strlen(file)), "another file of the same size", "refused");
    check(!update_verify(&found, file, (DWORD)strlen(file) - 1), "a file that is too small", "refused");
    found.size++;
    check(!update_verify(&found, file, (DWORD)strlen(file)), "another size with the right checksum", "refused");
}

#ifdef _WIN32

static wchar_t scratch[MAX_PATH];

static wchar_t *in(const wchar_t *name)
{
    static wchar_t paths[4][MAX_PATH];
    static int next;
    wchar_t *path = paths[next++ % 4];

    swprintf(path, MAX_PATH, L"%s\\%s", scratch, name);
    return path;
}

static void write_file(const wchar_t *name, const char *text)
{
    FILE *f = _wfopen(in(name), L"wb");

    fputs(text, f);
    fclose(f);
}

static int has(const wchar_t *name, const char *text)
{
    char bytes[64] = "";
    FILE *f = _wfopen(in(name), L"rb");

    if (f == NULL)
    {
        return text == NULL;
    }

    bytes[fread(bytes, 1, 63, f)] = '\0';
    fclose(f);
    return (text != NULL) && (strcmp(bytes, text) == 0);
}

static int run(const wchar_t *format, ...)
{
    wchar_t command[2000];
    va_list args;

    va_start(args, format);
    vswprintf(command, 2000, format, args);
    va_end(args);
    return _wsystem(command);
}

/* the number of files and folders in the game's folder */
static int entries(void)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(in(L"game\\*"), &fd);
    int n = 0;

    do
    {
        n += fd.cFileName[0] != L'.';
    } while (FindNextFileW(h, &fd));

    FindClose(h);
    return n;
}

static void old_game(void)
{
    run(L"rmdir /s /q \"%s\" 2>nul", in(L"game"));
    CreateDirectoryW(in(L"game"), NULL);
    write_file(L"game\\a.exe", "old a");
    write_file(L"game\\b.exe", "old b");
    write_file(L"game\\z.exe", "old z");
    write_file(L"game\\rewraithed.ini", "settings");
}

static void installs(void)
{
    static char zip[100000];
    wchar_t error[200];
    HANDLE locked;
    DWORD size;
    FILE *f;

    GetTempPathW(MAX_PATH, scratch);
    swprintf(scratch + wcslen(scratch), 60, L"rewraithed test %lu", GetCurrentProcessId());
    CreateDirectoryW(scratch, NULL);
    CreateDirectoryW(in(L"new"), NULL);
    CreateDirectoryW(in(L"new\\disc"), NULL);
    write_file(L"new\\a.exe", "new a");
    write_file(L"new\\b.exe", "new b");
    write_file(L"new\\c.dll", "new c");
    write_file(L"new\\z.exe", "new z");
    check(run(L"cd /d \"%s\" && tar.exe -a -cf ..\\new.zip *", in(L"new")) == 0, "install", "tar.exe");
    f = _wfopen(in(L"new.zip"), L"rb");
    size = (DWORD)fread(zip, 1, sizeof(zip), f);
    fclose(f);

    /* a.exe runs: it can be renamed. The .old file is from an update before. */
    old_game();
    write_file(L"game\\a.exe.old", "older a");
    locked = CreateFileW(in(L"game\\a.exe"), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    check(update_replace(in(L"game"), zip, size, error, 200), "install", "done");
    CloseHandle(locked);
    check(has(L"game\\a.exe", "new a") && has(L"game\\b.exe", "new b") && has(L"game\\z.exe", "new z"), "install", "new files");
    check(has(L"game\\c.dll", "new c"), "install", "a file that was not there");
    check(has(L"game\\a.exe.old", "old a") && has(L"game\\z.exe.old", "old z"), "install", "the old files, for the next start");
    check(has(L"game\\rewraithed.ini", "settings"), "install", "the settings stay");
    check(entries() == 9, "install", "nothing more in the folder");

    /* the last file is locked: all go back */
    old_game();
    locked = CreateFileW(in(L"game\\z.exe"), GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    check(!update_replace(in(L"game"), zip, size, error, 200), "a locked file", "not done");
    check(wcsstr(error, L"z.exe is in use") != NULL, "a locked file", "the reason");
    CloseHandle(locked);
    check(has(L"game\\a.exe", "old a") && has(L"game\\b.exe", "old b") && has(L"game\\z.exe", "old z"), "a locked file", "old files");
    check(entries() == 4, "a locked file", "nothing is left over");

    old_game();
    check(!update_replace(in(L"game"), zip, size / 2, error, 200) && has(L"game\\a.exe", "old a") && (entries() == 4),
        "a cut zip", "nothing changes");

    write_file(L"file", "");
    check(!update_replace(in(L"file"), zip, size, error, 200) && (wcsstr(error, L"write") != NULL), "no folder", "the reason");

    run(L"rmdir /s /q \"%s\"", scratch);

    /* the clean-up at start, while another launcher installs and without one */
    GetModuleFileNameW(NULL, scratch, MAX_PATH);
    *wcsrchr(scratch, L'\\') = L'\0';
    write_file(L"game.old", "old");
    CreateDirectoryW(in(L"rewraithed-update"), NULL);
    update_cleanup();
    Sleep(500);
    check(has(L"game.old", "old"), "clean-up", "waits for an install");
    RemoveDirectoryW(in(L"rewraithed-update"));
    update_cleanup();
    Sleep(500);
    check(has(L"game.old", NULL), "clean-up", "the old files");
}

#endif

int main(void)
{
    wchar_t version[64];

    update_sha256(file, (DWORD)strlen(file), fileHash);
    compares();
    refuses();
    notes();
    checksums();
#ifdef _WIN32
    installs();
#endif
    update_build = OWN;
    update_version(version, 64);
    check(wcscmp(version, REWRAITHED_VERSION L" nightly 2222222") == 0, "a nightly", "its name");
    update_build = "stable";
    update_version(version, 64);
    check(wcscmp(version, REWRAITHED_VERSION) == 0, "a stable build", "its name");
    printf("update: %s\n", failures ? "failed" : "ok");
    return failures != 0;
}
