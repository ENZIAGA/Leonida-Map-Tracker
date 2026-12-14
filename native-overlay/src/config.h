#pragma once
#include <windows.h>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_set>
#include "coords.h"

namespace lmap {

enum class MapSource : int {
    Gamersky = 0,  // 游民星空 中文
    MapGenie = 1,  // MapGenie EN
    Both     = 2,  // 双源合并
};

enum class UiLanguage : int {
    Zh = 0,  // 简体中文
    En = 1,  // English
    Fr = 2,  // Français
};

inline UiLanguage detectSystemUiLanguage() {
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
        case LANG_CHINESE: return UiLanguage::Zh;
        case LANG_FRENCH: return UiLanguage::Fr;
        default: return UiLanguage::En;
    }
}

struct Config {
    // Keyboard-only hotkeys (no gamepad bindings)
    UINT menuKey          = 'N';     // Open/close Control Menu
    UINT overlayToggleKey = 'O';     // Show/hide markers on native game map
    UINT quickCollectKey  = 'C';     // Toggle collected on hovered marker (on native map)
    UINT quickTeleportKey = 'G';     // Teleport to hovered marker (on native map)
    std::string menuKeyName          = "N";
    std::string overlayToggleKeyName = "O";
    std::string quickCollectKeyName  = "C";
    std::string quickTeleportKeyName = "G";

    // Overlay display & motion-sync settings
    UiLanguage uiLanguage  = detectSystemUiLanguage();
    MapSource source       = (uiLanguage == UiLanguage::Zh) ? MapSource::Gamersky : MapSource::MapGenie;
    bool overlayEnabled    = true;
    bool showDetailOnHover = true;
    bool hideCollected     = false;
    bool showNearbyHud     = false;
    bool showMapBanner     = true;
    bool showTracker       = true;
    bool gameSync          = true;   // tick markers the game itself reports as found
    int minimapBlips       = 0;      // game blips on the nearest uncollected markers (0 = off, max 40)
    int minimapBlipRange   = 300;    // metres around the player
    std::string minimapBlipStyle = "blip_style_pickup_object";
    int cursorProbe = 0;  // research: 1 marks the map centre and pan target on the map, 2 also logs map object changes (cursor_probe.txt)
    bool minimapBlipCatalog = false;  // research: show the candidates of data/minimap_catalog.txt around the player once
    float trackerX         = -1.0f;  // free position in DIPs after a mouse drag; negative = use trackerCorner
    float trackerY         = -1.0f;
    int trackerCorner      = 1;  // 0 top-left, 1 top-right, 2 bottom-left, 3 bottom-right
    float iconScale        = 1.0f;
    float overlayOpacity   = 0.94f;
    float menuOpacity      = 0.94f;
    int syncDelayMs        = 40;     // Pipeline latency compensation in ms (-50..150, live-tunable via '[' / ']')
    double offsetWx        = 0.0;
    double offsetWy        = 0.0;

    Calibration cal;

    void parseKeys();
    bool load(const std::filesystem::path& iniPath);
    bool save(const std::filesystem::path& iniPath) const;

    static UINT parseKeyName(const std::string& name, UINT fallback);
};

struct ProgressStore {
    std::unordered_set<std::string> collected;

    bool isCollected(const std::string& key) const {
        return collected.find(key) != collected.end();
    }

    bool toggle(const std::string& key) {
        auto it = collected.find(key);
        if (it != collected.end()) {
            collected.erase(it);
            return false;
        }
        collected.insert(key);
        return true;
    }

    bool load(const std::filesystem::path& jsonPath);
    bool save(const std::filesystem::path& jsonPath) const;
};

}  // namespace lmap
