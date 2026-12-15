/*
 * The RetroAchievements client (rcheevos' rc_client) and its server calls
 * (WinHTTP). What it reads and when it is on: port/src/achievements.c.
 *
 * Casual mode only: hardcore unlocks are not offered for ports. The login is
 * the token the launcher got from the server; this side never sees a
 * password. Each server call runs on a thread of its own, and its answer is
 * handed to rc_client on the game's thread, at the next frame.
 */
#include <windows.h>
#include <winhttp.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rc_client.h"
#include "rhash/md5.h"

#ifndef REWRAITHED_VERSION_TEXT
#define REWRAITHED_VERSION_TEXT "0"
#endif

unsigned int port_ra_read(unsigned int address, unsigned char *buffer, unsigned int count);   /* achievements.c */
void port_osd_note(const char *fmt, ...);                                                     /* osd.c */
void port_achievements_unlock_sound(void);                                                    /* achievements.c */

static rc_client_t *ra_client;
static char ra_user_agent[128];
static wchar_t ra_user_agent_w[128];

/* answers waiting for the game's thread */
typedef struct RaAnswer
{
    struct RaAnswer *next;
    rc_client_server_callback_t callback;
    void *callbackData;
    char *body;
    size_t bodyLength;
    int status;
} RaAnswer;

typedef struct
{
    char *url;
    char *post;
    char *contentType;
    rc_client_server_callback_t callback;
    void *callbackData;
} RaCall;

static CRITICAL_SECTION ra_lock;
static RaAnswer *ra_answers;
static RaAnswer **ra_answers_tail = &ra_answers;
static volatile LONG ra_calls_running;

static char *ra_strdup(const char *s)
{
    char *d;

    if (s == NULL)
    {
        return NULL;
    }

    d = (char *)malloc(strlen(s) + 1);

    if (d != NULL)
    {
        strcpy(d, s);
    }

    return d;
}

static wchar_t *ra_widen(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (n + 1));

    if (w != NULL)
    {
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    }

    return w;
}

/* one HTTPS request; *status: the HTTP status, or a client error */
static char *ra_http(const RaCall *call, size_t *length, int *status)
{
    URL_COMPONENTS parts;
    wchar_t host[256], path[2048];
    wchar_t *url;
    HINTERNET session = NULL, connection = NULL, request = NULL;
    char *body = NULL;
    size_t used = 0, room = 0;
    DWORD code = 0, codeSize = sizeof(code), got;
    const wchar_t *type = L"Content-Type: application/x-www-form-urlencoded";
    wchar_t typeHeader[256];

    *length = 0;
    *status = RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR;

    url = ra_widen(call->url);

    if (url == NULL)
    {
        return NULL;
    }

    memset(&parts, 0, sizeof(parts));
    parts.dwStructSize = sizeof(parts);
    parts.lpszHostName = host;
    parts.dwHostNameLength = sizeof(host) / sizeof(host[0]);
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = sizeof(path) / sizeof(path[0]);
    parts.dwExtraInfoLength = 1;

    if (!WinHttpCrackUrl(url, 0, 0, &parts))
    {
        free(url);
        *status = RC_API_SERVER_RESPONSE_CLIENT_ERROR;
        return NULL;
    }

    /* the query string follows the path */
    if (parts.lpszExtraInfo != NULL)
    {
        wcsncat(path, parts.lpszExtraInfo, (sizeof(path) / sizeof(path[0])) - wcslen(path) - 1);
    }

    if (call->contentType != NULL)
    {
        wchar_t *t = ra_widen(call->contentType);

        if (t != NULL)
        {
            _snwprintf(typeHeader, sizeof(typeHeader) / sizeof(typeHeader[0]) - 1, L"Content-Type: %s", t);
            typeHeader[sizeof(typeHeader) / sizeof(typeHeader[0]) - 1] = 0;
            type = typeHeader;
            free(t);
        }
    }

    session = WinHttpOpen(ra_user_agent_w, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);

    if (session != NULL)
    {
        WinHttpSetTimeouts(session, 10000, 10000, 30000, 30000);
        connection = WinHttpConnect(session, host, parts.nPort, 0);
    }

    if (connection != NULL)
    {
        request = WinHttpOpenRequest(connection, (call->post != NULL) ? L"POST" : L"GET", path, NULL,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
            (parts.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0);
    }

    if ((request != NULL) &&
        WinHttpSendRequest(request, (call->post != NULL) ? type : WINHTTP_NO_ADDITIONAL_HEADERS, (DWORD)-1L,
            (LPVOID)call->post, (call->post != NULL) ? (DWORD)strlen(call->post) : 0,
            (call->post != NULL) ? (DWORD)strlen(call->post) : 0, 0) &&
        WinHttpReceiveResponse(request, NULL) &&
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
            &code, &codeSize, WINHTTP_NO_HEADER_INDEX))
    {
        for (;;)
        {
            DWORD avail = 0;

            if (!WinHttpQueryDataAvailable(request, &avail) || (avail == 0))
            {
                break;
            }

            if (used + avail + 1 > room)
            {
                char *more;

                room = (used + avail + 1) * 2;
                more = (char *)realloc(body, room);

                if (more == NULL)
                {
                    break;
                }

                body = more;
            }

            if (!WinHttpReadData(request, body + used, avail, &got) || (got == 0))
            {
                break;
            }

            used += got;
        }

        if (body != NULL)
        {
            body[used] = '\0';
        }

        *status = (int)code;
        *length = used;
    }

    if (request != NULL)
    {
        WinHttpCloseHandle(request);
    }

    if (connection != NULL)
    {
        WinHttpCloseHandle(connection);
    }

    if (session != NULL)
    {
        WinHttpCloseHandle(session);
    }

    free(url);
    return body;
}

static DWORD WINAPI ra_call_thread(LPVOID param)
{
    RaCall *call = (RaCall *)param;
    RaAnswer *answer = (RaAnswer *)calloc(1, sizeof(RaAnswer));

    if (answer != NULL)
    {
        answer->callback = call->callback;
        answer->callbackData = call->callbackData;
        answer->body = ra_http(call, &answer->bodyLength, &answer->status);

        EnterCriticalSection(&ra_lock);
        *ra_answers_tail = answer;
        ra_answers_tail = &answer->next;
        LeaveCriticalSection(&ra_lock);
    }

    free(call->url);
    free(call->post);
    free(call->contentType);
    free(call);
    InterlockedDecrement(&ra_calls_running);
    return 0;
}

static void RC_CCONV ra_server_call(const rc_api_request_t *request, rc_client_server_callback_t callback,
    void *callbackData, rc_client_t *client)
{
    RaCall *call = (RaCall *)calloc(1, sizeof(RaCall));
    HANDLE thread;

    (void)client;

    if (call != NULL)
    {
        call->url = ra_strdup(request->url);
        call->post = ra_strdup(request->post_data);
        call->contentType = ra_strdup(request->content_type);
        call->callback = callback;
        call->callbackData = callbackData;

        InterlockedIncrement(&ra_calls_running);
        thread = CreateThread(NULL, 0, ra_call_thread, call, 0, NULL);

        if (thread != NULL)
        {
            CloseHandle(thread);
            return;
        }

        InterlockedDecrement(&ra_calls_running);
        free(call->url);
        free(call->post);
        free(call->contentType);
        free(call);
    }

    {
        rc_api_server_response_t response;

        memset(&response, 0, sizeof(response));
        response.http_status_code = RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR;
        callback(&response, callbackData);
    }
}

/* the answers that came in, to rc_client, on the game's thread */
static void ra_deliver(void)
{
    RaAnswer *list;

    EnterCriticalSection(&ra_lock);
    list = ra_answers;
    ra_answers = NULL;
    ra_answers_tail = &ra_answers;
    LeaveCriticalSection(&ra_lock);

    while (list != NULL)
    {
        RaAnswer *next = list->next;
        rc_api_server_response_t response;

        response.body = list->body;
        response.body_length = list->bodyLength;
        response.http_status_code = list->status;
        list->callback(&response, list->callbackData);

        free(list->body);
        free(list);
        list = next;
    }
}

static uint32_t RC_CCONV ra_read_memory(uint32_t address, uint8_t *buffer, uint32_t count, rc_client_t *client)
{
    (void)client;
    return port_ra_read(address, buffer, count);
}

static void RC_CCONV ra_log(const char *message, const rc_client_t *client)
{
    (void)client;
    printf("[rewraithed] RetroAchievements: %s\n", message);
}

static void RC_CCONV ra_event(const rc_client_event_t *event, rc_client_t *client)
{
    (void)client;

    switch (event->type)
    {
    case RC_CLIENT_EVENT_ACHIEVEMENT_TRIGGERED:
        port_osd_note("Achievement: %s", event->achievement->title);
        port_achievements_unlock_sound();
        break;
    case RC_CLIENT_EVENT_GAME_COMPLETED:
        port_osd_note("Every achievement earned");
        break;
    case RC_CLIENT_EVENT_SERVER_ERROR:
        printf("[rewraithed] RetroAchievements: server error in %s: %s\n",
            event->server_error->api, event->server_error->error_message);
        break;
    case RC_CLIENT_EVENT_DISCONNECTED:
        port_osd_note("RetroAchievements: unlocks pending, offline");
        break;
    case RC_CLIENT_EVENT_RECONNECTED:
        port_osd_note("RetroAchievements: unlocks sent");
        break;
    default:
        break;
    }
}

static void RC_CCONV ra_game_loaded(int result, const char *error, rc_client_t *client, void *userdata)
{
    rc_client_user_game_summary_t summary;

    (void)userdata;

    if (result != RC_OK)
    {
        printf("[rewraithed] RetroAchievements: no set loaded: %s\n", (error != NULL) ? error : "?");
        port_osd_note("RetroAchievements: no set (%s)", (error != NULL) ? error : "?");
        return;
    }

    rc_client_get_user_game_summary(client, &summary);
    port_osd_note("RetroAchievements: %u of %u earned (casual)", summary.num_unlocked_achievements, summary.num_core_achievements);
}

static char ra_hash[33];

static void RC_CCONV ra_logged_in(int result, const char *error, rc_client_t *client, void *userdata)
{
    (void)userdata;

    if (result != RC_OK)
    {
        printf("[rewraithed] RetroAchievements: login failed: %s\n", (error != NULL) ? error : "?");
        port_osd_note("RetroAchievements: login failed");
        return;
    }

    rc_client_begin_load_game(client, ra_hash, ra_game_loaded, NULL);
}

/* The version as numbers, as RetroAchievements asks of a User-Agent:
 * "0.99s" is 0.99.19 (Beta 19, the letter's place in the alphabet). */
static void ra_version(char *out, size_t size)
{
    const char *v = REWRAITHED_VERSION_TEXT;
    size_t n = strlen(v);

    if ((n > 0) && (v[n - 1] >= 'a') && (v[n - 1] <= 'z'))
    {
        snprintf(out, size, "%.*s.%d", (int)(n - 1), v, v[n - 1] - 'a' + 1);
    }
    else
    {
        snprintf(out, size, "%s", v);
    }
}

static const char *ra_windows(void)
{
    typedef LONG (WINAPI *RtlGetVersionFn)(OSVERSIONINFOW *);
    RtlGetVersionFn get = (RtlGetVersionFn)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
    OSVERSIONINFOW info;

    memset(&info, 0, sizeof(info));
    info.dwOSVersionInfoSize = sizeof(info);

    if ((get == NULL) || (get(&info) != 0))
    {
        return "Windows";
    }

    if (info.dwMajorVersion >= 10)
    {
        return (info.dwBuildNumber >= 22000) ? "Windows 11" : "Windows 10";
    }

    return "Windows";
}

/* RetroAchievements' PlayStation hash: MD5 of the boot executable's name
 * (no ";1") and the executable as far as its header says it reaches */
static void ra_hash_exe(const char *name, const unsigned char *exe, unsigned int size)
{
    md5_state_t md5;
    md5_byte_t digest[16];
    unsigned int length = size;
    int i;

    if ((size >= 32) && (memcmp(exe, "PS-X EXE", 8) == 0))
    {
        length = (exe[28] | (exe[29] << 8) | (exe[30] << 16) | ((unsigned int)exe[31] << 24)) + 2048;

        if (length > size)
        {
            length = size;
        }
    }

    md5_init(&md5);
    md5_append(&md5, (const md5_byte_t *)name, (int)strlen(name));
    md5_append(&md5, exe, (int)length);
    md5_finish(&md5, digest);

    for (i = 0; i < 16; i++)
    {
        snprintf(ra_hash + i * 2, 3, "%02x", digest[i]);
    }
}

int port_ra_start(const char *user, const char *token, const char *exeName, const unsigned char *exe, unsigned int exeSize)
{
    char version[32], clause[64];

    InitializeCriticalSection(&ra_lock);

    ra_client = rc_client_create(ra_read_memory, ra_server_call);

    if (ra_client == NULL)
    {
        return 0;
    }

    ra_version(version, sizeof(version));
    rc_client_get_user_agent_clause(ra_client, clause, sizeof(clause));
    snprintf(ra_user_agent, sizeof(ra_user_agent), "Rewraithed/%s (%s) %s", version, ra_windows(), clause);
    MultiByteToWideChar(CP_UTF8, 0, ra_user_agent, -1, ra_user_agent_w, sizeof(ra_user_agent_w) / sizeof(ra_user_agent_w[0]));

    rc_client_enable_logging(ra_client, RC_CLIENT_LOG_LEVEL_INFO, ra_log);
    rc_client_set_event_handler(ra_client, ra_event);
    rc_client_set_hardcore_enabled(ra_client, 0);
    rc_client_set_unofficial_enabled(ra_client, 0);

    ra_hash_exe(exeName, exe, exeSize);
    printf("[rewraithed] RetroAchievements: %s, disc %s\n", ra_user_agent, ra_hash);

    rc_client_begin_login_with_token(ra_client, user, token, ra_logged_in, NULL);
    return 1;
}

void port_ra_frame(int checks)
{
    if (ra_client == NULL)
    {
        return;
    }

    ra_deliver();

    while (checks-- > 0)
    {
        rc_client_do_frame(ra_client);
    }
}

/* off for the rest of the session (a cheat code): the set is let go; calls
 * already sent finish on their own and their answers are dropped */
void port_ra_stop(void)
{
    if (ra_client == NULL)
    {
        return;
    }

    ra_deliver();
    rc_client_unload_game(ra_client);
}
