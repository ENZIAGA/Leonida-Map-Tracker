#include <windows.h>
#include <winhttp.h>
#include "update_check.h"

namespace lmap {
namespace {

std::string latestReleaseUrl() {
    struct Handle {
        HINTERNET h = nullptr;
        ~Handle() { if (h) WinHttpCloseHandle(h); }
    } session, connection, request;
    session.h = WinHttpOpen(L"Leonida-Map-Tracker", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                            WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session.h) return {};
    WinHttpSetTimeouts(session.h, 5000, 5000, 5000, 5000);
    connection.h = WinHttpConnect(session.h, L"github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connection.h) return {};
    request.h = WinHttpOpenRequest(connection.h, L"HEAD", L"/dimouch-design/Leonida-Map-Tracker/releases/latest", nullptr,
                                   WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!request.h) return {};
    // The answer wanted is the redirection itself; no cookie kept or sent
    DWORD off = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES;
    WinHttpSetOption(request.h, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof(off));
    if (!WinHttpSendRequest(request.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) return {};
    if (!WinHttpReceiveResponse(request.h, nullptr)) return {};
    wchar_t location[512] = {};
    DWORD bytes = sizeof(location) - sizeof(wchar_t);
    if (!WinHttpQueryHeaders(request.h, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX, location, &bytes,
                             WINHTTP_NO_HEADER_INDEX)) return {};
    std::string out;
    for (const wchar_t* c = location; *c; ++c) {
        if (*c > 126) return {};
        out.push_back(static_cast<char>(*c));
    }
    return out;
}

}  // namespace

unsigned long __stdcall UpdateCheck::run(void* param) {
    {
        std::unique_ptr<std::shared_ptr<Shared>> shared(static_cast<std::shared_ptr<Shared>*>(param));
        const std::string latest = versionFromReleaseUrl(latestReleaseUrl());
        std::lock_guard<std::mutex> lk((*shared)->mtx);
        (*shared)->latest = latest;
        (*shared)->done = true;
    }
    HMODULE self = nullptr;  // the reference taken in start(), given back with the thread
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&UpdateCheck::run), &self);
    FreeLibraryAndExitThread(self, 0);
}

void UpdateCheck::start() {
    if (m_shared) return;
    m_shared = std::make_shared<Shared>();
    // The plugin stays in memory until the answer came, even if it is unloaded meanwhile
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&UpdateCheck::run), &self)) return;
    auto* param = new std::shared_ptr<Shared>(m_shared);
    if (HANDLE thread = CreateThread(nullptr, 0, &UpdateCheck::run, param, 0, nullptr)) {
        CloseHandle(thread);
    } else {
        delete param;
        FreeLibrary(self);
    }
}

std::string UpdateCheck::takeNewer() {
    if (!m_shared) return {};
    std::lock_guard<std::mutex> lk(m_shared->mtx);
    if (!m_shared->done) return {};
    m_shared->done = false;
    return isNewerVersion(m_shared->latest, kVersion) ? m_shared->latest : std::string{};
}

}  // namespace lmap
