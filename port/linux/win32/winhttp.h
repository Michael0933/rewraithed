#pragma once
#include <windows.h>
typedef struct PortHttp *HINTERNET;
enum { WINHTTP_ACCESS_TYPE_DEFAULT_PROXY = 0, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY = 4, INTERNET_DEFAULT_HTTPS_PORT = 443, WINHTTP_FLAG_SECURE = 0x800000,
    INTERNET_SCHEME_HTTPS = 2, WINHTTP_QUERY_STATUS_CODE = 19, WINHTTP_QUERY_FLAG_NUMBER = 0x20000000 };
typedef struct { DWORD dwStructSize; int nScheme, nPort; wchar_t *lpszHostName, *lpszUrlPath, *lpszExtraInfo;
    DWORD dwHostNameLength, dwUrlPathLength, dwExtraInfoLength; } URL_COMPONENTS, URL_COMPONENTSW;
#define WINHTTP_NO_PROXY_NAME NULL
#define WINHTTP_NO_PROXY_BYPASS NULL
#define WINHTTP_NO_REFERER NULL
#define WINHTTP_DEFAULT_ACCEPT_TYPES NULL
#define WINHTTP_NO_ADDITIONAL_HEADERS NULL
#define WINHTTP_NO_REQUEST_DATA NULL
#define WINHTTP_HEADER_NAME_BY_INDEX NULL
#define WINHTTP_NO_HEADER_INDEX NULL
#ifdef __cplusplus
extern "C" {
#endif
HINTERNET WinHttpOpen(const wchar_t *agent, DWORD, const wchar_t *, const wchar_t *, DWORD);
HINTERNET WinHttpConnect(HINTERNET, const wchar_t *host, int port, DWORD);
HINTERNET WinHttpOpenRequest(HINTERNET, const wchar_t *verb, const wchar_t *path, const wchar_t *, const wchar_t *,
    const wchar_t **, DWORD);
BOOL WinHttpSetTimeouts(HINTERNET, int, int, int, int);
BOOL WinHttpSendRequest(HINTERNET, const wchar_t *headers, DWORD, void *body, DWORD size, DWORD, DWORD_PTR);
BOOL WinHttpReceiveResponse(HINTERNET, void *);
BOOL WinHttpCrackUrl(const wchar_t *url, DWORD, DWORD, URL_COMPONENTS *);
BOOL WinHttpQueryHeaders(HINTERNET, DWORD, const wchar_t *, void *, DWORD *, DWORD *);
BOOL WinHttpQueryDataAvailable(HINTERNET, DWORD *);
BOOL WinHttpReadData(HINTERNET, void *, DWORD, DWORD *);
BOOL WinHttpCloseHandle(HINTERNET);
/* Only here: WinHttpReceiveResponse gets the whole answer, and calls this with its length so far. 0 stops it. */
void WinHttpSetProgress(HINTERNET, int (*progress)(void *arg, size_t length), void *arg);
#ifdef __cplusplus
}
#endif
