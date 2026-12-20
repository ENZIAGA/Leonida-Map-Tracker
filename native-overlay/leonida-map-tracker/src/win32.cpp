// kernel32, winmm, shell32 and winhttp, as far as the mod calls them (see ../include/lmap_win32.h).
#include <windows.h>
#include <winhttp.h>

#include <fcntl.h>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

#include "lmap_seh_api.h"
#include "pengvin.h"

namespace {

thread_local DWORD t_lastError = 0;

DWORD errorFromErrno(int e) {
    switch (e) {
        case ENOENT: return ERROR_FILE_NOT_FOUND;
        case ENOTDIR: return ERROR_PATH_NOT_FOUND;
        case EACCES:
        case EPERM: return ERROR_ACCESS_DENIED;
        case EBUSY: return ERROR_SHARING_VIOLATION;
        default: return 0x1F;  // ERROR_GEN_FAILURE
    }
}

BOOL failWithErrno() {
    t_lastError = errorFromErrno(errno);
    return FALSE;
}

// ---------------------------------------------------------------- handles

struct Object {
    virtual ~Object() = default;
    // WAIT_OBJECT_0 or WAIT_TIMEOUT
    virtual DWORD wait(DWORD ms) { return WAIT_OBJECT_0; }
};

struct Event : Object {
    explicit Event(bool manual, bool initial) : manual(manual), signaled(initial) {}
    void set() {
        std::lock_guard<std::mutex> lk(mtx);
        signaled = true;
        cv.notify_all();
    }
    void reset() {
        std::lock_guard<std::mutex> lk(mtx);
        signaled = false;
    }
    DWORD wait(DWORD ms) override {
        std::unique_lock<std::mutex> lk(mtx);
        const auto ready = [this] { return signaled; };
        if (ms == INFINITE) cv.wait(lk, ready);
        else if (!cv.wait_for(lk, std::chrono::milliseconds(ms), ready)) return WAIT_TIMEOUT;
        if (!manual) signaled = false;
        return WAIT_OBJECT_0;
    }
    const bool manual;
    bool signaled;
    std::mutex mtx;
    std::condition_variable cv;
};

// A named mutex only says whether its name is taken (SingleInstance)
struct NamedMutex : Object {};

struct Timer : Object {
    std::chrono::steady_clock::time_point due{};
    DWORD wait(DWORD ms) override {
        const auto now = std::chrono::steady_clock::now();
        if (due <= now) return WAIT_OBJECT_0;
        const auto left = due - now;
        if (ms != INFINITE && left > std::chrono::milliseconds(ms)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
            return WAIT_TIMEOUT;
        }
        std::this_thread::sleep_for(left);
        return WAIT_OBJECT_0;
    }
};

struct File : Object {
    explicit File(int fd) : fd(fd) {}
    ~File() override { if (fd >= 0) ::close(fd); }
    int fd;
};

struct Box {
    std::shared_ptr<Object> object;
    std::wstring name;
};

std::mutex g_namesMtx;
std::map<std::wstring, std::weak_ptr<Object>> g_names;

HANDLE boxed(std::shared_ptr<Object> object, const wchar_t* name = nullptr) {
    auto* box = new Box{std::move(object), name ? name : L""};
    return box;
}

Object* unbox(HANDLE h) {
    if (!h || h == INVALID_HANDLE_VALUE) return nullptr;
    return static_cast<Box*>(h)->object.get();
}

template <typename T>
std::shared_ptr<T> named(const wchar_t* name, bool& existed, std::shared_ptr<T> fresh) {
    existed = false;
    if (!name || !*name) return fresh;
    std::lock_guard<std::mutex> lk(g_namesMtx);
    auto& slot = g_names[name];
    if (auto old = std::dynamic_pointer_cast<T>(slot.lock())) {
        existed = true;
        return old;
    }
    slot = fresh;
    return fresh;
}

std::filesystem::path g_modulePath;

// The swap chain's frame latency object: signalled at each overlay frame
const auto g_frameEvent = std::make_shared<Event>(false, false);

}  // namespace

// Faults in `fn` (a read of the game's memory that went wrong) end it, as __except does on Windows.
// Without PengVIn's guard the read is not made at all (false, as after a fault): unguarded, a bad pointer
// during a load would take the game down.
bool lmap_seh::runGuarded(void (*fn)(void*), void* arg) {
    const pengvin_host_api_t* api = lmap_pv::host();
    if (!api || api->size < offsetof(pengvin_host_api_t, memory_ext) + sizeof(api->memory_ext) || !api->memory_ext.run_guarded) {
        return false;
    }
    struct Call {
        void (*fn)(void*);
        void* arg;
    } call{fn, arg};
    uint32_t signal = 0;
    uintptr_t addr = 0;
    return api->memory_ext.run_guarded(
        api->memory_ext.ctx, [](uintptr_t p) {
            auto* c = reinterpret_cast<Call*>(p);
            c->fn(c->arg);
        },
        reinterpret_cast<uintptr_t>(&call), &signal, &addr);
}

DWORD GetLastError() { return t_lastError; }
void SetLastError(DWORD error) { t_lastError = error; }

ULONGLONG GetTickCount64() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<ULONGLONG>(ts.tv_sec) * 1000ull + static_cast<ULONGLONG>(ts.tv_nsec / 1000000);
}
void Sleep(DWORD ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

void GetLocalTime(SYSTEMTIME* out) {
    if (!out) return;
    timespec ts{};
    clock_gettime(CLOCK_REALTIME, &ts);
    tm t{};
    localtime_r(&ts.tv_sec, &t);
    out->wYear = static_cast<WORD>(t.tm_year + 1900);
    out->wMonth = static_cast<WORD>(t.tm_mon + 1);
    out->wDayOfWeek = static_cast<WORD>(t.tm_wday);
    out->wDay = static_cast<WORD>(t.tm_mday);
    out->wHour = static_cast<WORD>(t.tm_hour);
    out->wMinute = static_cast<WORD>(t.tm_min);
    out->wSecond = static_cast<WORD>(t.tm_sec);
    out->wMilliseconds = static_cast<WORD>(ts.tv_nsec / 1000000);
}

DWORD GetCurrentProcessId() { return static_cast<DWORD>(getpid()); }
DWORD GetCurrentThreadId() { return static_cast<DWORD>(gettid()); }

void OutputDebugStringA(LPCSTR text) {
    if (!text) return;
    std::string line = text;
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
    if (!line.empty()) lmap_pv::log(PENGVIN_LOG_DEBUG, line);
}

BOOL CloseHandle(HANDLE h) {
    if (!h || h == INVALID_HANDLE_VALUE) return h != nullptr;
    auto* box = static_cast<Box*>(h);
    if (!box->name.empty()) {
        std::lock_guard<std::mutex> lk(g_namesMtx);
        auto it = g_names.find(box->name);
        if (it != g_names.end() && it->second.lock() == box->object && box->object.use_count() == 1) g_names.erase(it);
    }
    delete box;
    return TRUE;
}

HANDLE CreateMutexW(void*, BOOL, LPCWSTR name) {
    bool existed = false;
    auto mutex = named<NamedMutex>(name, existed, std::make_shared<NamedMutex>());
    t_lastError = existed ? ERROR_ALREADY_EXISTS : ERROR_SUCCESS;
    return boxed(mutex, name);
}

HANDLE CreateEventW(void*, BOOL manualReset, BOOL initialState, LPCWSTR name) {
    bool existed = false;
    auto event = named<Event>(name, existed, std::make_shared<Event>(manualReset != FALSE, initialState != FALSE));
    t_lastError = existed ? ERROR_ALREADY_EXISTS : ERROR_SUCCESS;
    return boxed(event, name);
}

HANDLE OpenEventW(DWORD, BOOL, LPCWSTR name) {
    if (!name) return nullptr;
    std::lock_guard<std::mutex> lk(g_namesMtx);
    auto it = g_names.find(name);
    if (it == g_names.end()) {
        t_lastError = ERROR_FILE_NOT_FOUND;
        return nullptr;
    }
    auto event = std::dynamic_pointer_cast<Event>(it->second.lock());
    if (!event) {
        t_lastError = ERROR_FILE_NOT_FOUND;
        return nullptr;
    }
    return new Box{event, name};
}

BOOL SetEvent(HANDLE h) {
    auto* event = dynamic_cast<Event*>(unbox(h));
    if (!event) return FALSE;
    event->set();
    return TRUE;
}

BOOL ResetEvent(HANDLE h) {
    auto* event = dynamic_cast<Event*>(unbox(h));
    if (!event) return FALSE;
    event->reset();
    return TRUE;
}

HANDLE CreateWaitableTimerExW(void*, LPCWSTR, DWORD, DWORD) { return boxed(std::make_shared<Timer>()); }

BOOL SetWaitableTimer(HANDLE h, const LARGE_INTEGER* due, LONG, void*, void*, BOOL) {
    auto* timer = dynamic_cast<Timer*>(unbox(h));
    if (!timer || !due) return FALSE;
    // Negative: relative, in 100 ns units (the only form the mod uses)
    const LONGLONG ticks = due->QuadPart < 0 ? -due->QuadPart : 0;
    timer->due = std::chrono::steady_clock::now() + std::chrono::microseconds(ticks / 10);
    return TRUE;
}

DWORD WaitForSingleObject(HANDLE h, DWORD ms) {
    Object* object = unbox(h);
    return object ? object->wait(ms) : WAIT_FAILED;
}
DWORD WaitForSingleObjectEx(HANDLE h, DWORD ms, BOOL) { return WaitForSingleObject(h, ms); }

namespace {
struct ThreadStart {
    LPTHREAD_START_ROUTINE start;
    LPVOID param;
};
void* threadMain(void* p) {
    std::unique_ptr<ThreadStart> start(static_cast<ThreadStart*>(p));
    start->start(start->param);
    return nullptr;
}
}  // namespace

HANDLE CreateThread(void*, size_t, LPTHREAD_START_ROUTINE start, LPVOID param, DWORD, LPDWORD id) {
    pthread_t thread{};
    auto* arg = new ThreadStart{start, param};
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    const int rc = pthread_create(&thread, &attr, threadMain, arg);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        delete arg;
        return nullptr;
    }
    if (id) *id = 0;
    return boxed(std::make_shared<Object>());
}

// PengVIn never unloads a mod's library (no dlclose): no reference to count, only the thread ends
void FreeLibraryAndExitThread(HMODULE, DWORD) { pthread_exit(nullptr); }
BOOL FreeLibrary(HMODULE) { return TRUE; }

// ---------------------------------------------------------------- modules

HMODULE GetModuleHandleW(LPCWSTR name) {
    if (!name) return reinterpret_cast<HMODULE>(&g_modulePath);
    if (_wcsicmp(name, L"ViceHook.dll") == 0) return lmap_pv::viceHookModule();
    return nullptr;  // no frame generation library, no Wine's ntdll
}

BOOL GetModuleHandleExW(DWORD, LPCWSTR, HMODULE* out) {
    if (out) *out = reinterpret_cast<HMODULE>(&g_modulePath);
    return TRUE;
}

DWORD GetModuleFileNameW(HMODULE module, LPWSTR out, DWORD size) {
    if (!out || size == 0) return 0;
    std::string path;
    if (module) {
        path = g_modulePath.string();
    } else {
        std::error_code ec;
        path = std::filesystem::read_symlink("/proc/self/exe", ec).string();
    }
    const std::wstring wide = lmap_pv::widen(path);
    if (wide.empty() || wide.size() >= size) return 0;
    std::wmemcpy(out, wide.c_str(), wide.size() + 1);
    return static_cast<DWORD>(wide.size());
}

FARPROC GetProcAddress(HMODULE module, LPCSTR name) {
    if (module != lmap_pv::viceHookModule() || !name) return nullptr;
    return lmap_pv::viceHookProc(name);
}

LPWSTR GetCommandLineW() {
    static wchar_t empty[1] = {0};
    return empty;
}
LPWSTR* CommandLineToArgvW(LPCWSTR, int* count) {
    if (count) *count = 0;
    return nullptr;
}
HGLOBAL LocalFree(HGLOBAL mem) {
    std::free(mem);
    return nullptr;
}

// ---------------------------------------------------------------- files

HANDLE CreateFileW(const char* path, DWORD access, DWORD, void*, DWORD disposition, DWORD, HANDLE) {
    int flags = O_CLOEXEC;
    if ((access & GENERIC_READ) && (access & GENERIC_WRITE)) flags |= O_RDWR;
    else if (access & GENERIC_WRITE) flags |= O_WRONLY;
    else flags |= O_RDONLY;
    if (disposition == CREATE_ALWAYS) flags |= O_CREAT | O_TRUNC;
    const int fd = ::open(path, flags, 0644);
    if (fd < 0) {
        failWithErrno();
        return INVALID_HANDLE_VALUE;
    }
    t_lastError = ERROR_SUCCESS;
    return boxed(std::make_shared<File>(fd));
}

BOOL ReadFile(HANDLE h, void* out, DWORD size, DWORD* got, void*) {
    auto* file = dynamic_cast<File*>(unbox(h));
    if (got) *got = 0;
    if (!file) return FALSE;
    ssize_t n;
    do {
        n = ::read(file->fd, out, size);
    } while (n < 0 && errno == EINTR);
    if (n < 0) return failWithErrno();
    if (got) *got = static_cast<DWORD>(n);
    return TRUE;
}

BOOL WriteFile(HANDLE h, const void* data, DWORD size, DWORD* written, void*) {
    auto* file = dynamic_cast<File*>(unbox(h));
    if (written) *written = 0;
    if (!file) return FALSE;
    const auto* p = static_cast<const char*>(data);
    DWORD done = 0;
    while (done < size) {
        const ssize_t n = ::write(file->fd, p + done, size - done);
        if (n < 0) {
            if (errno == EINTR) continue;
            return failWithErrno();
        }
        done += static_cast<DWORD>(n);
    }
    if (written) *written = done;
    return TRUE;
}

BOOL FlushFileBuffers(HANDLE h) {
    auto* file = dynamic_cast<File*>(unbox(h));
    return file && ::fsync(file->fd) == 0 ? TRUE : FALSE;
}

BOOL DeleteFileW(const char* path) { return ::unlink(path) == 0 ? TRUE : failWithErrno(); }

BOOL CopyFileW(const char* from, const char* to, BOOL failIfExists) {
    std::error_code ec;
    const auto option = failIfExists ? std::filesystem::copy_options::none : std::filesystem::copy_options::overwrite_existing;
    if (std::filesystem::copy_file(from, to, option, ec)) return TRUE;
    t_lastError = errorFromErrno(ec.value());
    return FALSE;
}

BOOL MoveFileExW(const char* from, const char* to, DWORD) {
    return ::rename(from, to) == 0 ? TRUE : failWithErrno();
}

// The replaced file is kept as the backup, then the replacement takes its name in one step
BOOL ReplaceFileW(const char* replaced, const char* replacement, const char* backup, DWORD, void*, void*) {
    if (backup && !CopyFileW(replaced, backup, FALSE)) return FALSE;
    return MoveFileExW(replacement, replaced, MOVEFILE_REPLACE_EXISTING);
}

DWORD GetFileAttributesW(const char* path) {
    struct stat st{};
    if (::stat(path, &st) != 0) {
        failWithErrno();
        return INVALID_FILE_ATTRIBUTES;
    }
    return FILE_ATTRIBUTE_NORMAL;
}
BOOL SetFileAttributesW(const char*, DWORD) { return TRUE; }

// ---------------------------------------------------------------- text

namespace {

// Decodes one code point; false on a malformed sequence (then one byte is skipped)
bool decodeUtf8(const unsigned char*& p, const unsigned char* end, char32_t& out) {
    const unsigned char c = *p;
    int extra = 0;
    char32_t cp = 0;
    if (c < 0x80) {
        cp = c;
    } else if ((c & 0xE0) == 0xC0) {
        cp = c & 0x1F;
        extra = 1;
    } else if ((c & 0xF0) == 0xE0) {
        cp = c & 0x0F;
        extra = 2;
    } else if ((c & 0xF8) == 0xF0) {
        cp = c & 0x07;
        extra = 3;
    } else {
        ++p;
        return false;
    }
    if (end - p <= extra) {
        ++p;
        return false;
    }
    for (int i = 1; i <= extra; ++i) {
        if ((p[i] & 0xC0) != 0x80) {
            ++p;
            return false;
        }
        cp = (cp << 6) | (p[i] & 0x3F);
    }
    static constexpr char32_t kMin[4] = {0, 0x80, 0x800, 0x10000};
    if (cp < kMin[extra] || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
        ++p;
        return false;
    }
    p += extra + 1;
    out = cp;
    return true;
}

void encodeUtf8(char32_t cp, std::string& out) {
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

// Lower case without the C library's locale: PengVIn leaves the process in the "C" locale, where towlower
// only knows ASCII. Latin-1, Latin Extended-A, Greek and Cyrillic, the scripts of the mod's texts.
wchar_t lowerChar(wchar_t c) {
    if (c < 0x80) return static_cast<wchar_t>(std::towlower(static_cast<wint_t>(c)));
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 0x20;
    if (c == 0x130) return L'i';
    if (c == 0x178) return 0xFF;
    if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) return (c & 1) ? c : c + 1;
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) return (c & 1) ? c + 1 : c;
    if (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) return c + 0x20;
    if (c >= 0x400 && c <= 0x40F) return c + 0x50;
    if (c >= 0x410 && c <= 0x42F) return c + 0x20;
    return c;
}

// Lower case without accents, for searching as Windows does with NORM_IGNORECASE | NORM_IGNORENONSPACE
wchar_t foldChar(wchar_t c) {
    c = lowerChar(c);
    static const struct {
        const wchar_t* from;
        wchar_t to;
    } kFold[] = {
        {L"àáâãäåāăą", L'a'}, {L"çćĉċč", L'c'}, {L"ďđ", L'd'}, {L"èéêëēĕėęě", L'e'}, {L"ĝğġģ", L'g'},
        {L"ĥħ", L'h'}, {L"ìíîïĩīĭįı", L'i'}, {L"ĵ", L'j'}, {L"ķ", L'k'}, {L"ĺļľŀł", L'l'},
        {L"ñńņňŉ", L'n'}, {L"òóôõöøōŏő", L'o'}, {L"ŕŗř", L'r'}, {L"śŝşš", L's'}, {L"ţťŧ", L't'},
        {L"ùúûüũūŭůűų", L'u'}, {L"ŵ", L'w'}, {L"ýÿŷ", L'y'}, {L"źżž", L'z'}, {L"ё", L'е'}, {L"й", L'и'},
    };
    if (c < 0xC0 || (c > 0x17F && c != L'ё' && c != L'й')) return c;
    for (const auto& f : kFold) {
        if (std::wcschr(f.from, c)) return f.to;
    }
    return c;
}

}  // namespace

int MultiByteToWideChar(UINT, DWORD flags, const char* in, int inLen, wchar_t* out, int outLen) {
    if (!in) return 0;
    const size_t len = inLen < 0 ? std::strlen(in) + 1 : static_cast<size_t>(inLen);
    bool valid = true;
    const std::wstring wide = lmap_pv::widen(in, len, &valid);
    if (!valid && (flags & MB_ERR_INVALID_CHARS)) {
        t_lastError = 1113;  // ERROR_NO_UNICODE_TRANSLATION
        return 0;
    }
    if (out) {
        if (static_cast<int>(wide.size()) > outLen) {
            t_lastError = 122;  // ERROR_INSUFFICIENT_BUFFER
            return 0;
        }
        std::wmemcpy(out, wide.data(), wide.size());
    }
    return static_cast<int>(wide.size());
}

int WideCharToMultiByte(UINT, DWORD, const wchar_t* in, int inLen, char* out, int outLen, const char*, BOOL* usedDefault) {
    if (usedDefault) *usedDefault = FALSE;
    if (!in) return 0;
    const size_t len = inLen < 0 ? std::wcslen(in) + 1 : static_cast<size_t>(inLen);
    const std::string bytes = lmap_pv::narrow(in, len);
    if (out) {
        if (static_cast<int>(bytes.size()) > outLen) {
            t_lastError = 122;
            return 0;
        }
        std::memcpy(out, bytes.data(), bytes.size());
    }
    return static_cast<int>(bytes.size());
}

int CompareStringOrdinal(const wchar_t* a, int aLen, const wchar_t* b, int bLen, BOOL ignoreCase) {
    const size_t na = aLen < 0 ? std::wcslen(a) : static_cast<size_t>(aLen);
    const size_t nb = bLen < 0 ? std::wcslen(b) : static_cast<size_t>(bLen);
    for (size_t i = 0; i < na && i < nb; ++i) {
        wint_t ca = static_cast<wint_t>(a[i]), cb = static_cast<wint_t>(b[i]);
        if (ignoreCase) {
            ca = static_cast<wint_t>(lowerChar(static_cast<wchar_t>(ca)));
            cb = static_cast<wint_t>(lowerChar(static_cast<wchar_t>(cb)));
        }
        if (ca != cb) return ca < cb ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
    }
    return na == nb ? CSTR_EQUAL : (na < nb ? CSTR_LESS_THAN : CSTR_GREATER_THAN);
}

int FindNLSStringEx(const wchar_t*, DWORD flags, const wchar_t* source, int sourceLen, const wchar_t* value, int valueLen,
                    int* found, void*, void*, LPARAM) {
    const size_t ns = sourceLen < 0 ? std::wcslen(source) : static_cast<size_t>(sourceLen);
    const size_t nv = valueLen < 0 ? std::wcslen(value) : static_cast<size_t>(valueLen);
    if (nv == 0 || nv > ns) return -1;
    std::wstring s(source, ns), v(value, nv);
    if (flags & (NORM_IGNORECASE | NORM_IGNORENONSPACE)) {
        for (wchar_t& c : s) c = foldChar(c);
        for (wchar_t& c : v) c = foldChar(c);
    }
    const size_t at = s.find(v);
    if (at == std::wstring::npos) return -1;
    if (found) *found = static_cast<int>(nv);
    return static_cast<int>(at);
}

// The language of the desktop, from the locale variables ("fr_FR.UTF-8" -> "fr-FR")
BOOL GetUserPreferredUILanguages(DWORD, ULONG* count, wchar_t* buffer, ULONG* size) {
    std::string code;
    for (const char* var : {"LC_ALL", "LC_MESSAGES", "LANG"}) {
        const char* v = std::getenv(var);
        if (v && *v && std::strcmp(v, "C") != 0 && std::strcmp(v, "POSIX") != 0) {
            code = v;
            break;
        }
    }
    code = code.substr(0, code.find_first_of(".@"));
    for (char& c : code) if (c == '_') c = '-';
    if (code.empty()) code = "en-US";
    const std::wstring wide = lmap_pv::widen(code);
    const ULONG needed = static_cast<ULONG>(wide.size() + 2);  // the list ends with two NULs
    if (count) *count = 1;
    if (!buffer) {
        if (size) *size = needed;
        return TRUE;
    }
    if (!size || *size < needed) {
        t_lastError = 122;
        return FALSE;
    }
    std::wmemcpy(buffer, wide.c_str(), wide.size());
    buffer[wide.size()] = 0;
    buffer[wide.size() + 1] = 0;
    *size = needed;
    return TRUE;
}

int _wcsicmp(const wchar_t* a, const wchar_t* b) { return wcscasecmp(a, b); }

namespace lmap_pv {

std::wstring widen(const char* s, size_t len, bool* valid) {
    std::wstring out;
    out.reserve(len);
    const auto* p = reinterpret_cast<const unsigned char*>(s);
    const auto* end = p + len;
    while (p < end) {
        char32_t cp = 0xFFFD;
        if (!decodeUtf8(p, end, cp)) {
            cp = 0xFFFD;
            if (valid) *valid = false;
        }
        out.push_back(static_cast<wchar_t>(cp));
    }
    return out;
}

std::string narrow(const wchar_t* s, size_t len) {
    std::string out;
    out.reserve(len);
    for (size_t i = 0; i < len; ++i) encodeUtf8(static_cast<char32_t>(s[i]), out);
    return out;
}

void setModulePath(const std::filesystem::path& path) { g_modulePath = path; }

void* frameLatencyEvent() { return boxed(g_frameEvent); }
void signalFrame() { g_frameEvent->set(); }

bool runProgram(const char* const* argv, bool network, std::string* output) {
    const pengvin_host_api_t* api = host();
    if (!api || api->size < sizeof(pengvin_host_api_t) || !api->programs.run || !argv || !argv[0]) return false;
    uint32_t argc = 0;
    while (argv[argc]) ++argc;
    pengvin_program_run_t run{};
    run.size = sizeof(run);
    run.argc = argc;
    run.argv = argv;
    run.input = -1;
    run.extra = 0;
    run.flags = network ? PENGVIN_PROGRAM_NETWORK : 0u;
    pengvin_program_started_t started{};
    started.size = sizeof(started);
    const int32_t rc = api->programs.run(api->programs.ctx, &run, &started);
    if (rc != 0) {
        log(PENGVIN_LOG_WARN, std::string("Could not start ") + argv[0] + " (errno " + std::to_string(rc) + ")");
        return false;
    }
    if (output) {
        char buf[4096];
        for (;;) {
            const ssize_t n = ::read(started.output, buf, sizeof(buf));
            if (n > 0) output->append(buf, static_cast<size_t>(n));
            else if (n < 0 && errno == EINTR) continue;
            else break;
        }
    }
    if (started.output >= 0) ::close(started.output);
    if (started.errors >= 0) ::close(started.errors);
    return true;
}

}  // namespace lmap_pv

// ---------------------------------------------------------------- shell32, winmm, ole32

HINSTANCE ShellExecuteW(HWND, LPCWSTR, LPCWSTR file, LPCWSTR, LPCWSTR, int) {
    if (!file) return nullptr;
    const std::string target = lmap_pv::narrow(file, std::wcslen(file));
    const char* argv[] = {"xdg-open", target.c_str(), nullptr};
    // As on Windows, the browser a link starts has the network
    const bool web = target.rfind("http://", 0) == 0 || target.rfind("https://", 0) == 0;
    return reinterpret_cast<HINSTANCE>(static_cast<intptr_t>(lmap_pv::runProgram(argv, web, nullptr) ? 42 : 2));
}

// A 16-bit PCM WAV in memory (the collect chime), played on PengVIn's first clip slot; null stops it
BOOL PlaySoundW(LPCWSTR sound, HMODULE, DWORD flags) {
    const pengvin_host_api_t* api = lmap_pv::host();
    if (!api) return FALSE;
    if (!sound) {
        if (api->audio.clip_stop) api->audio.clip_stop(api->audio.ctx, 0);
        return TRUE;
    }
    if (!(flags & SND_MEMORY) || !api->audio.clip_play_pcm) return FALSE;
    const auto* wav = reinterpret_cast<const uint8_t*>(sound);
    if (std::memcmp(wav, "RIFF", 4) != 0 || std::memcmp(wav + 8, "WAVE", 4) != 0) return FALSE;
    uint32_t riffSize = 0;
    std::memcpy(&riffSize, wav + 4, 4);
    uint16_t channels = 0, bits = 0;
    uint32_t rate = 0;
    const uint8_t* data = nullptr;
    uint32_t dataBytes = 0;
    for (uint32_t at = 12; at + 8 <= riffSize + 8;) {
        uint32_t chunk = 0;
        std::memcpy(&chunk, wav + at + 4, 4);
        if (std::memcmp(wav + at, "fmt ", 4) == 0 && chunk >= 16) {
            std::memcpy(&channels, wav + at + 10, 2);
            std::memcpy(&rate, wav + at + 12, 4);
            std::memcpy(&bits, wav + at + 22, 2);
        } else if (std::memcmp(wav + at, "data", 4) == 0) {
            data = wav + at + 8;
            dataBytes = chunk;
            break;
        }
        at += 8 + chunk + (chunk & 1);
    }
    if (!data || bits != 16 || channels == 0 || rate == 0) return FALSE;
    std::vector<float> samples(dataBytes / 2);
    for (size_t i = 0; i < samples.size(); ++i) {
        int16_t s = 0;
        std::memcpy(&s, data + i * 2, 2);
        samples[i] = static_cast<float>(s) / 32768.0f;
    }
    return api->audio.clip_play_pcm(api->audio.ctx, 0, rate, channels, samples.data(), samples.size(), 1.0f) ? TRUE : FALSE;
}

HRESULT CoInitializeEx(void*, DWORD) { return S_OK; }
void CoUninitialize() {}

// ---------------------------------------------------------------- winhttp: one HEAD request, through curl

namespace {
struct HttpHandle {
    std::wstring server;
    std::wstring verb;
    std::wstring path;
    bool secure = false;
    std::string location;
    bool answered = false;
};
}  // namespace

HINTERNET WinHttpOpen(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD) { return new HttpHandle{}; }
BOOL WinHttpSetTimeouts(HINTERNET, int, int, int, int) { return TRUE; }

HINTERNET WinHttpConnect(HINTERNET, LPCWSTR server, INTERNET_PORT, DWORD) {
    auto* h = new HttpHandle{};
    h->server = server ? server : L"";
    return h;
}

HINTERNET WinHttpOpenRequest(HINTERNET connection, LPCWSTR verb, LPCWSTR path, LPCWSTR, LPCWSTR, LPCWSTR*, DWORD flags) {
    auto* c = static_cast<HttpHandle*>(connection);
    auto* h = new HttpHandle{};
    h->server = c ? c->server : L"";
    h->verb = verb ? verb : L"GET";
    h->path = path ? path : L"/";
    h->secure = (flags & WINHTTP_FLAG_SECURE) != 0;
    return h;
}

BOOL WinHttpSetOption(HINTERNET, DWORD, LPVOID, DWORD) { return TRUE; }

// Redirections are not followed (the only request asks where one leads), and no cookie is kept
BOOL WinHttpSendRequest(HINTERNET request, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR) {
    auto* h = static_cast<HttpHandle*>(request);
    if (!h || h->server.empty() || h->verb != L"HEAD") return FALSE;
    const std::string url = std::string(h->secure ? "https://" : "http://") + lmap_pv::narrow(h->server) + lmap_pv::narrow(h->path);
    const char* argv[] = {"curl", "--silent", "--head", "--max-time", "10", "--output", "/dev/null",
                          "--write-out", "%{redirect_url}", "--", url.c_str(), nullptr};
    std::string out;
    if (!lmap_pv::runProgram(argv, true, &out)) return FALSE;
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' ')) out.pop_back();
    h->location = out;
    h->answered = true;
    return TRUE;
}

BOOL WinHttpReceiveResponse(HINTERNET request, LPVOID) {
    auto* h = static_cast<HttpHandle*>(request);
    return h && h->answered ? TRUE : FALSE;
}

BOOL WinHttpQueryHeaders(HINTERNET request, DWORD info, LPCWSTR, LPVOID buffer, LPDWORD length, LPDWORD) {
    auto* h = static_cast<HttpHandle*>(request);
    if (!h || info != WINHTTP_QUERY_LOCATION || h->location.empty() || !buffer || !length) return FALSE;
    const std::wstring wide = lmap_pv::widen(h->location);
    const DWORD bytes = static_cast<DWORD>(wide.size() * sizeof(wchar_t));
    if (bytes + sizeof(wchar_t) > *length) return FALSE;
    std::wmemcpy(static_cast<wchar_t*>(buffer), wide.c_str(), wide.size() + 1);
    *length = bytes;
    return TRUE;
}

BOOL WinHttpCloseHandle(HINTERNET h) {
    delete static_cast<HttpHandle*>(h);
    return TRUE;
}
