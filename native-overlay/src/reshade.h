#pragma once
#include <windows.h>
#ifdef _WIN32
#include <psapi.h>
#include <vector>
#endif

namespace lmap {

// Whether a module of the game's process exports this symbol, whatever its file is called.
inline bool loadedModuleExports(const char* symbol) {
#ifdef _WIN32
    std::vector<HMODULE> modules(512);
    DWORD bytes = 0;
    for (;;) {
        const DWORD room = static_cast<DWORD>(modules.size() * sizeof(HMODULE));
        if (!K32EnumProcessModules(GetCurrentProcess(), modules.data(), room, &bytes)) return false;
        if (bytes <= room) break;
        modules.resize(bytes / sizeof(HMODULE) + 64);
    }
    modules.resize(bytes / sizeof(HMODULE));
    for (HMODULE module : modules) {
        HMODULE held = nullptr;  // it could be unloaded meanwhile
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(module), &held)) continue;
        const bool found = GetProcAddress(held, symbol) != nullptr;
        FreeLibrary(held);
        if (found) return true;
    }
#else
    (void)symbol;  // PengVIn: no Windows modules
#endif
    return false;
}

// ReShade is installed as dxgi.dll, d3d12.dll or any name another mod loads: its export says it is there
inline bool reshadeLoaded() { return loadedModuleExports("ReShadeVersion"); }

// Whether the picture is copied to the window. overlay_copy of the .ini: 1 always, 0 only where there is no
// DirectComposition (Wine), not written (-1): with ReShade too. With it the menu closed after a second or two
// and no icon was shown, and copying the picture settled it (#21).
inline bool copyWanted(int overlayCopy, bool reshade) { return overlayCopy > 0 || (overlayCopy < 0 && reshade); }

}  // namespace lmap
