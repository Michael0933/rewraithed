/* The WinHTTP calls of the RetroAchievements client and sign-in, and of the updates, on libcurl.
 * It is loaded when first used: distributions do not all let its 32-bit and 64-bit
 * development files be installed together, and the games run without it. */
#include <windows.h>
#include <winhttp.h>

#include <unistd.h>

#include <SDL.h>

/* from curl/curl.h; libcurl.so.4 keeps these */
enum { CURLOPT_WRITEDATA = 10001, CURLOPT_URL = 10002, CURLOPT_LOW_SPEED_LIMIT = 19, CURLOPT_LOW_SPEED_TIME = 20,
    CURLOPT_FOLLOWLOCATION = 52, CURLOPT_CONNECTTIMEOUT = 78, CURLOPT_REDIR_PROTOCOLS = 182, CURLPROTO_HTTPS = 2,
    CURLOPT_POSTFIELDS = 10015, CURLOPT_USERAGENT = 10018, CURLOPT_HTTPHEADER = 10023, CURLOPT_POSTFIELDSIZE = 60,
    CURLOPT_CAINFO = 10065, CURLOPT_NOSIGNAL = 99, CURLOPT_WRITEFUNCTION = 20011, CURLINFO_RESPONSE_CODE = 0x200002 };

static struct
{
    void *(*init)(void);
    int (*setopt)(void *, int, ...);
    int (*perform)(void *);
    int (*getinfo)(void *, int, ...);
    void (*cleanup)(void *);
    void *(*append)(void *, const char *);
    void (*free_all)(void *);
} curl;

static int load_curl(void)
{
    static SDL_SpinLock lock;
    static int loaded;

    SDL_AtomicLock(&lock);
    if (!loaded)
    {
        void *lib = SDL_LoadObject("libcurl.so.4");

        loaded = lib && (curl.init = SDL_LoadFunction(lib, "curl_easy_init")) &&
            (curl.setopt = SDL_LoadFunction(lib, "curl_easy_setopt")) &&
            (curl.perform = SDL_LoadFunction(lib, "curl_easy_perform")) &&
            (curl.getinfo = SDL_LoadFunction(lib, "curl_easy_getinfo")) &&
            (curl.cleanup = SDL_LoadFunction(lib, "curl_easy_cleanup")) &&
            (curl.append = SDL_LoadFunction(lib, "curl_slist_append")) &&
            (curl.free_all = SDL_LoadFunction(lib, "curl_slist_free_all"));
        if (!loaded)
        {
            fprintf(stderr, "[rewraithed] libcurl: %s\n", SDL_GetError());
        }
    }
    SDL_AtomicUnlock(&lock);
    return loaded;
}

struct PortHttp
{
    char agent[256], host[256], path[2048], type[256], verb[8];
    int port;
    const void *body;
    long size;
    char *answer;
    size_t length, at;
    long status;
    int (*progress)(void *, size_t);
    void *arg;
};

#define NARROW(in, out) WideCharToMultiByte(CP_UTF8, 0, in, -1, out, sizeof(out), NULL, NULL)

HINTERNET WinHttpOpen(const wchar_t *agent, DWORD access, const wchar_t *proxy, const wchar_t *bypass, DWORD flags)
{
    HINTERNET h = calloc(1, sizeof(*h));
    char *os;

    (void)access, (void)proxy, (void)bypass, (void)flags;
    NARROW(agent, h->agent);
    if ((os = strstr(h->agent, "(Windows)")))
    {
        memmove(os + 7, os + 9, strlen(os + 9) + 1);
        memcpy(os, "(Linux)", 7);
    }
    return h;
}

static HINTERNET copy(HINTERNET from)
{
    HINTERNET h = malloc(sizeof(*h));
    *h = *from;
    return h;
}

HINTERNET WinHttpConnect(HINTERNET s, const wchar_t *host, int port, DWORD reserved)
{
    HINTERNET h = copy(s);
    (void)reserved;
    NARROW(host, h->host);
    h->port = port;
    return h;
}

HINTERNET WinHttpOpenRequest(HINTERNET c, const wchar_t *verb, const wchar_t *path, const wchar_t *version,
    const wchar_t *referer, const wchar_t **types, DWORD flags)
{
    HINTERNET h = copy(c);
    (void)version, (void)referer, (void)types, (void)flags; /* always HTTPS */
    NARROW(verb, h->verb);
    NARROW(path, h->path);
    return h;
}

BOOL WinHttpSetTimeouts(HINTERNET h, int a, int b, int c, int d) { (void)h, (void)a, (void)b, (void)c, (void)d; return TRUE; }

BOOL WinHttpSendRequest(HINTERNET h, const wchar_t *headers, DWORD length, void *body, DWORD size, DWORD total,
    DWORD_PTR context)
{
    (void)length, (void)total, (void)context;
    if (headers)
    {
        NARROW(headers, h->type);
    }
    h->body = body;
    h->size = (long)size;
    return TRUE;
}

static size_t receive(char *bytes, size_t unit, size_t count, void *arg)
{
    HINTERNET h = arg;
    size_t n = unit * count;
    char *more = (h->length + n <= 256u << 20) ? realloc(h->answer, h->length + n) : NULL;

    if (!more)
    {
        return 0;
    }
    h->answer = more;
    memcpy(more + h->length, bytes, n);
    h->length += n;
    return h->progress && !h->progress(h->arg, h->length) ? 0 : n;
}

void WinHttpSetProgress(HINTERNET h, int (*progress)(void *, size_t), void *arg)
{
    h->progress = progress;
    h->arg = arg;
}

BOOL WinHttpReceiveResponse(HINTERNET h, void *reserved)
{
    void *easy, *headers;
    char url[2400];
    int result;

    (void)reserved;
    if (!load_curl() || !(easy = curl.init()))
    {
        return FALSE;
    }
    headers = *h->type ? curl.append(NULL, h->type) : NULL;
    snprintf(url, sizeof(url), "https://%s:%d%s", h->host, h->port, h->path);
    curl.setopt(easy, CURLOPT_URL, url);
    curl.setopt(easy, CURLOPT_USERAGENT, h->agent);
    curl.setopt(easy, CURLOPT_HTTPHEADER, headers);
    curl.setopt(easy, CURLOPT_REDIR_PROTOCOLS, (long)CURLPROTO_HTTPS);
    /* the AppImage has Ubuntu's libcurl, and other systems keep the certificates in another place */
    if (access("/etc/ssl/certs/ca-certificates.crt", R_OK) != 0)
    {
        static const char *const files[] = {"/etc/ssl/ca-bundle.pem" /* openSUSE */, "/etc/pki/tls/certs/ca-bundle.crt" /* RHEL */};

        for (int i = 0; i < 2; i++)
        {
            if (access(files[i], R_OK) == 0)
            {
                curl.setopt(easy, CURLOPT_CAINFO, files[i]);
            }
        }
    }
    /* a large file can take long, but not without data for 30 seconds */
    curl.setopt(easy, CURLOPT_CONNECTTIMEOUT, 30L);
    curl.setopt(easy, CURLOPT_LOW_SPEED_LIMIT, 1L);
    curl.setopt(easy, CURLOPT_LOW_SPEED_TIME, 30L);
    curl.setopt(easy, CURLOPT_NOSIGNAL, 1L);
    curl.setopt(easy, CURLOPT_WRITEFUNCTION, receive);
    curl.setopt(easy, CURLOPT_WRITEDATA, h);
    if (!strcmp(h->verb, "POST"))
    {
        curl.setopt(easy, CURLOPT_POSTFIELDSIZE, h->size);
        curl.setopt(easy, CURLOPT_POSTFIELDS, h->body ? h->body : "");
    }
    else
    {
        curl.setopt(easy, CURLOPT_FOLLOWLOCATION, 1L); /* a sign-in goes to no other address */
    }
    result = curl.perform(easy);
    curl.getinfo(easy, CURLINFO_RESPONSE_CODE, &h->status);
    curl.free_all(headers);
    curl.cleanup(easy);
    return result == 0;
}

BOOL WinHttpQueryHeaders(HINTERNET h, DWORD what, const wchar_t *name, void *out, DWORD *size, DWORD *index)
{
    (void)what, (void)name, (void)size, (void)index;
    *(DWORD *)out = (DWORD)h->status;
    return TRUE;
}

BOOL WinHttpQueryDataAvailable(HINTERNET h, DWORD *size)
{
    *size = (DWORD)(h->length - h->at);
    return TRUE;
}

BOOL WinHttpReadData(HINTERNET h, void *out, DWORD size, DWORD *got)
{
    *got = (DWORD)(h->length - h->at < size ? h->length - h->at : size);
    if (*got)
    {
        memcpy(out, h->answer + h->at, *got);
    }
    h->at += *got;
    return TRUE;
}

BOOL WinHttpCloseHandle(HINTERNET h)
{
    if (h->answer)
    {
        explicit_bzero(h->answer, h->length); /* the sign-in's token */
    }
    free(h->answer);
    free(h);
    return TRUE;
}

BOOL WinHttpCrackUrl(const wchar_t *url, DWORD length, DWORD flags, URL_COMPONENTS *parts)
{
    const wchar_t *host = wcsstr(url, L"https://"), *path;
    size_t n;

    (void)length, (void)flags;
    if (host != url)
    {
        return FALSE;
    }
    host += 8;
    n = wcscspn(host, L"/:");
    path = host + wcscspn(host, L"/");
    if (n >= parts->dwHostNameLength || wcslen(path) >= parts->dwUrlPathLength)
    {
        return FALSE;
    }
    wmemcpy(parts->lpszHostName, host, n);
    parts->lpszHostName[n] = 0;
    wcscpy(parts->lpszUrlPath, *path ? path : L"/"); /* with the query */
    parts->lpszExtraInfo = NULL;
    parts->nScheme = INTERNET_SCHEME_HTTPS;
    parts->nPort = host[n] == L':' ? (int)wcstol(host + n + 1, NULL, 10) : INTERNET_DEFAULT_HTTPS_PORT;
    return TRUE;
}
