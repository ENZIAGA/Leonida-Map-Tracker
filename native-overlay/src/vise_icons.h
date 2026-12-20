#pragma once
// The mod's own icons on the game's blips, when VISE (github.com/letilav0/VISE) runs the game.
//
// VISE runs ViceHook plugins through its own ViceHook.dll, and its core (vise_core.dll) hands out a table of
// calls on the game's UI (vise_core_get_gameui_api). Two of them are used here: map_sprite_add bakes an
// RGBA picture into a sprite of the game's, map_style_add makes a blip style that draws that sprite. A blip
// added with that style (MAP::BLIP_ADD_FOR_COORDS, as the minimap blips already are) shows the mod's icon,
// drawn by the game itself on the minimap and on the pause map. Without VISE nothing here does anything.
//
// VISE keeps every name for the whole session and shares them between every mod: at most 64 sprite names and
// 64 style names in all. The mod takes a few: one of each per category it shows, up to kMaxNames, and the
// categories past that keep the game's icons.
//
// All the calls are made on the script thread: VISE refuses its map calls anywhere else.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "icon_pixels.h"
#include "vise/game_ui.hpp"

namespace lmap {

class ViseMapIcons {
public:
    static constexpr int kMaxNames = 40;  // of VISE's 64, for the other mods

    using GetApiFn = int(VISE_CALL*)(void* out, uint32_t size);

    // Finds VISE's core in the game. Cheap; true when it is there and hands out a table with the map calls.
    bool attach() {
        if (m_tried) return m_ok;
        m_tried = true;
        HMODULE core = GetModuleHandleW(L"vise_core.dll");
        if (!core) return false;
        auto get = reinterpret_cast<GetApiFn>(GetProcAddress(core, "vise_core_get_gameui_api"));
        return attachTo(get);
    }

    // The same, from a given function (the tests give their own).
    bool attachTo(GetApiFn get) {
        m_tried = true;
        m_ok = false;
        if (!get) return false;
        vise_gameui_api_v1 api{};
        if (!get(&api, sizeof(api))) return false;
        constexpr size_t kNeeded = offsetof(vise_gameui_api_v1, map_sprite_remove) + sizeof(api.map_sprite_remove);
        if (api.size < kNeeded || !api.map_style_add || !api.map_style_remove || !api.map_sprite_add ||
            !api.map_sprite_remove) {
            return false;
        }
        m_api = api;
        m_ok = true;
        return true;
    }

    bool ready() const { return m_ok && !m_off; }
    int namesUsed() const { return static_cast<int>(m_names.size()); }
    // Why the last icon could not be made, for the log ("" when none failed).
    const std::string& lastError() const { return m_lastError; }

    // The style hash that draws this icon, made the first time it is asked for. 0: none (VISE absent, the
    // names used up, or VISE refused it), and the blip keeps the game's icon.
    uint32_t styleFor(const std::string& name, const IconPixels& icon) {
        if (!ready() || name.empty() || icon.rgba.empty()) return 0;
        auto it = m_names.find(name);
        if (it != m_names.end()) return it->second.style;
        if (static_cast<int>(m_names.size()) >= kMaxNames) return 0;
        Entry& e = m_names[name];  // a failed name is kept too, so it is not asked for again

        vise_gameui_map_sprite_v1 sprite{};
        sprite.size = sizeof(sprite);
        sprite.name = name.c_str();
        sprite.rgba = icon.rgba.data();
        sprite.width = static_cast<uint32_t>(icon.width);
        sprite.height = static_cast<uint32_t>(icon.height);
        sprite.shape = VISE_GAMEUI_MAP_SPRITE_FRAME_NONE;  // the icon as it is: the themes draw their own frame
        uint32_t spriteHash = 0;
        const vise_status_t made = m_api.map_sprite_add(m_api.ctx, &sprite, &spriteHash);
        if (made != VISE_OK || spriteHash == 0) {
            fail(name, "map_sprite_add", made);
            return 0;
        }
        e.sprite = spriteHash;

        vise_gameui_map_style_v1 style{};
        style.size = sizeof(style);
        style.name = name.c_str();
        style.sprite = spriteHash;  // parent 0: the safehouse's style, so the map's filters show it with those
        uint32_t styleHash = 0;
        const vise_status_t styled = m_api.map_style_add(m_api.ctx, &style, &styleHash);
        if (styled != VISE_OK || styleHash == 0) {
            fail(name, "map_style_add", styled);
            return 0;
        }
        e.style = styleHash;
        return styleHash;
    }

    // Gives VISE its holds back: the blips of these styles must be gone first.
    void releaseAll() {
        if (!m_ok) return;
        for (auto& [name, e] : m_names) {
            if (e.style) m_api.map_style_remove(m_api.ctx, e.style);
            if (e.sprite) m_api.map_sprite_remove(m_api.ctx, e.sprite);
            e.style = e.sprite = 0;
        }
        m_names.clear();
    }

private:
    struct Entry {
        uint32_t sprite = 0;
        uint32_t style = 0;
    };

    void fail(const std::string& name, const char* call, vise_status_t status) {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "%s refused %s (%d)", call, name.c_str(), static_cast<int>(status));
        m_lastError = buf;
        // Off for the session when VISE says its map surfaces are not there at all
        if (status == VISE_ERR_NOT_SUPPORTED) m_off = true;
        Entry& e = m_names[name];
        if (e.sprite && !e.style) {
            m_api.map_sprite_remove(m_api.ctx, e.sprite);
            e.sprite = 0;
        }
        // Not ready yet (the game still loading) or not on the script thread: asked again next time
        if (status == VISE_ERR_UNAVAILABLE) m_names.erase(name);
    }

    vise_gameui_api_v1 m_api{};
    bool m_tried = false;
    bool m_ok = false;
    bool m_off = false;
    std::unordered_map<std::string, Entry> m_names;
    std::string m_lastError;
};

}  // namespace lmap
