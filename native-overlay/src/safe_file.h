#pragma once
#include <windows.h>
#include <filesystem>
#include <string>

namespace lmap {

// Files holding what the player did: never left half written, and "cannot be read now" is never
// taken for "does not exist" (the next save would replace the player's file with a new one).
enum class FileRead { Absent, Read, Locked };

// The suffix (ASCII) is added as the path's own characters: with GCC 11, path += L".bak" converts the
// whole path to wide characters first, which throws for a folder name beyond ASCII
inline std::filesystem::path withSuffix(const std::filesystem::path& path, const wchar_t* suffix) {
    std::filesystem::path::string_type text = path.native();
    for (const wchar_t* c = suffix; *c; ++c) text += static_cast<std::filesystem::path::value_type>(*c);
    return std::filesystem::path(text);
}

// Another program (antivirus, backup, sync) may hold the file for a moment: tried again up to waitMs.
inline FileRead readWholeFile(const std::filesystem::path& path, std::string& out, DWORD waitMs = 0) {
    const ULONGLONG end = GetTickCount64() + waitMs;
    for (;;) {
        out.clear();
        const HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                     nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            bool ok = true;
            char buf[65536];
            for (DWORD got = 0;;) {
                ok = ReadFile(h, buf, sizeof(buf), &got, nullptr) != FALSE;
                if (!ok || got == 0) break;
                out.append(buf, got);
            }
            CloseHandle(h);
            if (ok) return FileRead::Read;
        } else {
            const DWORD error = GetLastError();
            if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) return FileRead::Absent;
        }
        if (GetTickCount64() >= end) return FileRead::Locked;
        Sleep(50);
    }
}

// Written beside the file, pushed to the disk, then swapped in. With keepPrevious, the file it replaces
// becomes "<name>.bak". False: the file is as it was.
inline bool writeWholeFile(const std::filesystem::path& path, const std::string& text, bool keepPrevious = false, int tries = 6) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    const auto tmp = withSuffix(path, L".tmp");
    const auto bak = withSuffix(path, L".bak");
    {
        const HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;
        DWORD written = 0;
        const bool ok = WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) != FALSE &&
                        written == text.size() && FlushFileBuffers(h) != FALSE;
        CloseHandle(h);
        if (!ok) {
            DeleteFileW(tmp.c_str());
            return false;
        }
    }
    const auto exists = [](const std::filesystem::path& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; };
    for (int i = 0; i < tries; ++i) {
        if (i > 0) Sleep(20);
        if (keepPrevious && exists(path)) {
            SetFileAttributesW(bak.c_str(), FILE_ATTRIBUTE_NORMAL);  // a copy of a protected file is protected too
            if (ReplaceFileW(path.c_str(), tmp.c_str(), bak.c_str(), REPLACEFILE_IGNORE_MERGE_ERRORS, nullptr, nullptr)) return true;
            // A drive without this function: a plain copy first. Otherwise the file is held: tried again
            if (i + 1 < tries || (exists(path) && !CopyFileW(path.c_str(), bak.c_str(), FALSE))) continue;
        }
        if (MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    }
    if (exists(path)) DeleteFileW(tmp.c_str());  // else it is the only copy left, found at the next start
    return false;
}

}  // namespace lmap
