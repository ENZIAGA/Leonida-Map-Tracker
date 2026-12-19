// Linux stand-in for the Windows header of that name: see lmap_win32.h. The one request the mod makes
// (where GitHub's "latest release" page leads) goes through curl, run by PengVIn.
#pragma once
#include "lmap_win32.h"

typedef void* HINTERNET;
typedef WORD INTERNET_PORT;
#define INTERNET_DEFAULT_HTTPS_PORT 443
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4ul
#define WINHTTP_NO_PROXY_NAME nullptr
#define WINHTTP_NO_PROXY_BYPASS nullptr
#define WINHTTP_NO_REFERER nullptr
#define WINHTTP_DEFAULT_ACCEPT_TYPES nullptr
#define WINHTTP_FLAG_SECURE 0x00800000ul
#define WINHTTP_OPTION_DISABLE_FEATURE 63ul
#define WINHTTP_DISABLE_COOKIES 0x1ul
#define WINHTTP_DISABLE_REDIRECTS 0x2ul
#define WINHTTP_NO_ADDITIONAL_HEADERS nullptr
#define WINHTTP_NO_REQUEST_DATA nullptr
#define WINHTTP_QUERY_LOCATION 33ul
#define WINHTTP_HEADER_NAME_BY_INDEX nullptr
#define WINHTTP_NO_HEADER_INDEX nullptr

HINTERNET WinHttpOpen(LPCWSTR agent, DWORD access, LPCWSTR proxy, LPCWSTR bypass, DWORD flags);
BOOL WinHttpSetTimeouts(HINTERNET h, int resolve, int connect, int send, int receive);
HINTERNET WinHttpConnect(HINTERNET session, LPCWSTR server, INTERNET_PORT port, DWORD reserved);
HINTERNET WinHttpOpenRequest(HINTERNET connection, LPCWSTR verb, LPCWSTR path, LPCWSTR version, LPCWSTR referrer,
                             LPCWSTR* accept, DWORD flags);
BOOL WinHttpSetOption(HINTERNET h, DWORD option, LPVOID buffer, DWORD length);
BOOL WinHttpSendRequest(HINTERNET request, LPCWSTR headers, DWORD headersLength, LPVOID optional, DWORD optionalLength,
                        DWORD totalLength, DWORD_PTR context);
BOOL WinHttpReceiveResponse(HINTERNET request, LPVOID reserved);
BOOL WinHttpQueryHeaders(HINTERNET request, DWORD info, LPCWSTR name, LPVOID buffer, LPDWORD length, LPDWORD index);
BOOL WinHttpCloseHandle(HINTERNET h);
