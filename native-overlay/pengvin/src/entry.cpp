// PengVIn's entry point: the mod starts as its .asi does under ViceHook (DllMain), with its folder in the
// mod's data folder, and PengVIn's callbacks feed the emulated ViceHook and overlay window.
#include <windows.h>

#include <atomic>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "pengvin.h"
#include "text.h"

BOOL DllMain(HMODULE module, DWORD reason, LPVOID reserved);  // dllmain.cpp

// pengvin-mariottide-mods names it leonida_mod_entry: its library's own pengvin_mod_entry (Rust) calls it
#ifndef LMAP_ENTRY_NAME
#define LMAP_ENTRY_NAME pengvin_mod_entry
#endif

namespace {

// Read by every thread of the mod, cleared at shutdown while a late one may still read it
std::atomic<const pengvin_host_api_t*> g_host{nullptr};
HMODULE g_module = nullptr;

std::filesystem::path pathOf(pengvin_utf8_t s) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(s.data), s.len));
}

// The shipped data and icons, copied over the ones in the data folder; what the player made stays
// (settings, progress, presets, filters, learnt items), and so does a shipped file the player changed
// since the last copy (data/minimap_icons.txt, a language file): newer than the stamp written after it
void copyAssets(const std::filesystem::path& from, const std::filesystem::path& to) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path stamp = to / ".shipped";
    const fs::file_time_type lastCopy = fs::last_write_time(stamp, ec);
    const bool copiedBefore = !ec;
    for (const char* dir : {"data", "icons"}) {
        if (!fs::is_directory(from / dir, ec)) continue;
        std::error_code failed;
        for (auto it = fs::recursive_directory_iterator(from / dir, ec); !ec && it != fs::recursive_directory_iterator();
             it.increment(ec)) {
            std::error_code fileEc;
            if (!it->is_regular_file(fileEc)) continue;
            const fs::path target = to / dir / it->path().lexically_relative(from / dir);
            const fs::file_time_type changed = fs::last_write_time(target, fileEc);
            if (!fileEc && copiedBefore && changed > lastCopy) {
                // Said, or a player who once edited a shipped file never knows it is no longer updated
                lmap_pv::log(PENGVIN_LOG_INFO, "[LeonidaMap] kept your changed " + (std::string(dir) + "/" +
                             it->path().lexically_relative(from / dir).generic_string()) + " (not updated)");
                continue;
            }
            fs::create_directories(target.parent_path(), fileEc);
            if (!fs::copy_file(it->path(), target, fs::copy_options::overwrite_existing, fileEc) && !failed) failed = fileEc;
        }
        if (ec && !failed) failed = ec;
        if (failed) lmap_pv::log(PENGVIN_LOG_WARN, std::string("[LeonidaMap] Could not copy ") + dir + ": " + failed.message());
    }
    { std::ofstream touch(stamp); }
    fs::last_write_time(stamp, fs::file_time_type::clock::now(), ec);
}

// PengVIn's SDK asks that no exception leave a callback: one that would (a path, memory) is logged and
// the callback does nothing more, rather than taking the game down
template <typename R, typename F>
R guarded(const char* where, R otherwise, F&& body) {
    try {
        return body();
    } catch (const std::exception& e) {
        lmap_pv::log(PENGVIN_LOG_ERROR, std::string("[LeonidaMap] error in ") + where + ": " + e.what());
    } catch (...) {
        lmap_pv::log(PENGVIN_LOG_ERROR, std::string("[LeonidaMap] unknown error in ") + where);
    }
    return otherwise;
}

void onTick(uintptr_t, uint32_t, double, bool) {
    guarded("tick", true, [] {
        lmap_pv::startScript();
        lmap_pv::onTick();
        return true;
    });
}

void onOverlay(uintptr_t, const pengvin_overlay_t* surface) {
    guarded("overlay", true, [surface] {
        lmap_pv::drawOverlay(surface);
        return true;
    });
}

bool onKey(uintptr_t, uint8_t vk, bool down, uint16_t repeats, uint8_t modifiers) {
    return guarded("key", false, [=] { return lmap_pv::onKey(vk, down, repeats, modifiers); });
}

bool onMouse(uintptr_t, uint8_t buttons, int32_t dx, int32_t dy, int32_t wheel) {
    return guarded("mouse", false, [=] { return lmap_pv::onMouse(buttons, dx, dy, wheel); });
}

void onShutdown(uintptr_t) {
    lmap_pv::runUnloadHandler();
    lmap_pv::releaseWindowFocus();
    // Waits for the overlay thread, up to half a second. PengVIn never unloads a mod's library: what the
    // thread still runs after it is done needs no waiting for.
    // A thread not done by then is left running (OverlayWindow::stop, as under Windows' loader lock), and so
    // may be the update check's: their later calls find no host (null below), and PengVIn refuses calls from
    // a mod it shut down anyway. The process ends soon after: PengVIn shuts its mods down only on exit.
    DllMain(g_module, DLL_PROCESS_DETACH, nullptr);
    lmap_pv::dropFrames();
    lmap_pv::setHost(nullptr);
}

}  // namespace

namespace lmap_pv {

const pengvin_host_api_t* host() { return g_host.load(std::memory_order_acquire); }
void setHost(const pengvin_host_api_t* api) { g_host.store(api, std::memory_order_release); }

void log(pengvin_log_level_t level, const std::string& text) {
    const pengvin_host_api_t* h = host();
    if (h && h->log) h->log(h->ctx, level, utf8(text));
}

void toast(const std::string& text, uint32_t ms) {
    const pengvin_host_api_t* h = host();
    if (h && h->toast) h->toast(h->ctx, utf8(text), ms);
}

}  // namespace lmap_pv

extern "C" __attribute__((visibility("default"))) bool LMAP_ENTRY_NAME(const pengvin_host_api_t* host,
                                                                       pengvin_mod_callbacks_t* callbacks) {
    // Fibers (ABI 1.2) run the script; programs (1.4) are only for the update check and links
    if (!host || !callbacks || host->abi_version != PENGVIN_MOD_ABI_VERSION ||
        host->size < offsetof(pengvin_host_api_t, draw2d)) {
        return false;
    }
    lmap_pv::setHost(host);
    if (host->size < offsetof(pengvin_host_api_t, memory_ext) + sizeof(host->memory_ext) || !host->memory_ext.run_guarded) {
        lmap_pv::log(PENGVIN_LOG_WARN, "[LeonidaMap] this PengVIn has no guarded memory read: the game's map and minimap are not read (no icons on them)");
    }

    const std::filesystem::path dataDir = pathOf(host->data_dir);
    std::error_code ec;
    std::filesystem::create_directories(dataDir / "LeonidaMap", ec);
    copyAssets(pathOf(host->mod_dir) / "LeonidaMap", dataDir / "LeonidaMap");
    // Read from the mod's folder, not copied: PengVIn's font has only ASCII and a few symbols
    if (!lmap_pv::text::loadFonts(pathOf(host->mod_dir) / "fonts")) {
        lmap_pv::log(PENGVIN_LOG_WARN, "[LeonidaMap] fonts/NotoSans-Regular.ttf missing: text drawn with PengVIn's font, accents and symbols as ?");
    }
    // The mod's folder is beside its .asi: here, the data folder
    lmap_pv::setModulePath(dataDir / "LeonidaNativeMap.asi");
    g_module = GetModuleHandleW(nullptr);

    callbacks->size = sizeof(*callbacks);
    callbacks->user = 0;
    callbacks->tick = onTick;
    callbacks->overlay = onOverlay;
    callbacks->on_key = onKey;
    callbacks->on_mouse = onMouse;
    callbacks->on_gamepad = nullptr;
    callbacks->shutdown = onShutdown;

    DllMain(g_module, DLL_PROCESS_ATTACH, nullptr);
    return true;
}
