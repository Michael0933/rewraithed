#pragma once
#include <windows.h>
typedef struct PortHttp *HINTERNET;
enum { WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY = 4, INTERNET_DEFAULT_HTTPS_PORT = 443, WINHTTP_FLAG_SECURE = 0x800000 };
#define WINHTTP_NO_PROXY_NAME NULL
#define WINHTTP_NO_PROXY_BYPASS NULL
#define WINHTTP_NO_REFERER NULL
#define WINHTTP_DEFAULT_ACCEPT_TYPES NULL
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
BOOL WinHttpReadData(HINTERNET, void *, DWORD, DWORD *);
BOOL WinHttpCloseHandle(HINTERNET);
#ifdef __cplusplus
}
#endif
