#pragma once
// The controller on the game's pause map (issue 19): a button held on the marker of the card marks it found or
// teleports there, as the keyboard's C and G do.
// The game holds the mod's script while its map is open: nothing can be switched off for it there
// (pad_menu.h). So a button is HELD, not pressed: a short press stays the game's, the mod acts only after
// kMapPadHoldSec. The pad is read by the overlay's own thread: XInput (Xbox controllers), or ViceHook's
// state when it has one (a PlayStation controller with VODKA's "PlayStation input = SDL").
#include <windows.h>
#include <xinput.h>
#include <cctype>
#include <cstdint>
#include <string>
#include "vicehook_dyn.h"

namespace lmap {

// XInput's bits
enum MapPadBit : uint32_t {
    MAPPAD_LS = 0x0040, MAPPAD_RS = 0x0080, MAPPAD_LB = 0x0100, MAPPAD_RB = 0x0200,
    MAPPAD_A = 0x1000, MAPPAD_B = 0x2000, MAPPAD_X = 0x4000, MAPPAD_Y = 0x8000,
};
constexpr uint32_t kMapPadFaceAndShoulders = MAPPAD_LS | MAPPAD_RS | MAPPAD_LB | MAPPAD_RB | MAPPAD_A | MAPPAD_B |
                                             MAPPAD_X | MAPPAD_Y;
constexpr double kMapPadHoldSec = 0.5;

struct MapPadName { uint32_t bit; const char* name; const wchar_t* label; };
// The label gives the PlayStation button too
inline constexpr MapPadName kMapPadNames[] = {
    {MAPPAD_Y, "Y", L"Y / △"}, {MAPPAD_X, "X", L"X / □"}, {MAPPAD_A, "A", L"A / ✕"}, {MAPPAD_B, "B", L"B / ○"},
    {MAPPAD_LB, "LB", L"LB / L1"}, {MAPPAD_RB, "RB", L"RB / R1"}, {MAPPAD_LS, "LS", L"L3"}, {MAPPAD_RS, "RS", L"R3"},
};

// "Y", "lb", "none" (0); anything else gives the fallback
inline uint32_t mapPadButtonFromName(const std::string& text, uint32_t fallback) {
    std::string t;
    for (char c : text) {
        if (c != ' ' && c != '\t') t += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    if (t == "NONE" || t.empty()) return 0;
    for (const auto& b : kMapPadNames) {
        if (t == b.name) return b.bit;
    }
    return fallback;
}
inline const char* mapPadButtonName(uint32_t bit) {
    for (const auto& b : kMapPadNames) {
        if (b.bit == bit) return b.name;
    }
    return "none";
}
inline const wchar_t* mapPadButtonLabel(uint32_t bit) {
    for (const auto& b : kMapPadNames) {
        if (b.bit == bit) return b.label;
    }
    return L"";
}

enum class MapPadAction : int { None = 0, Collect, Teleport };

// One button held long enough, once per press. armed: there is a marker to act on; without one the press is
// dropped (it must be let go and pressed again on a marker).
class MapPadHold {
public:
    MapPadAction update(uint32_t buttons, uint32_t collectBit, uint32_t teleportBit, bool armed, double dt) {
        const bool c = collectBit != 0 && (buttons & collectBit);
        const bool t = teleportBit != 0 && (buttons & teleportBit) && teleportBit != collectBit;
        const MapPadAction now = (c && !t) ? MapPadAction::Collect : (t && !c) ? MapPadAction::Teleport : MapPadAction::None;
        if (now == MapPadAction::None) {
            m_held = MapPadAction::None;
            m_spent = false;
            m_sec = 0.0;
            return MapPadAction::None;
        }
        if (now != m_held) {  // another button, or a new press
            m_held = now;
            m_spent = !armed;
            m_sec = 0.0;
        }
        if (m_spent) return MapPadAction::None;
        if (!armed) {
            m_spent = true;
            return MapPadAction::None;
        }
        m_sec += dt;
        if (m_sec < kMapPadHoldSec) return MapPadAction::None;
        m_spent = true;
        return now;
    }
    // The button being held toward an action, and how far (0..1); None when nothing is under way
    MapPadAction holding() const { return (m_held != MapPadAction::None && !m_spent) ? m_held : MapPadAction::None; }
    float progress() const {
        return holding() == MapPadAction::None ? 0.0f : static_cast<float>(m_sec / kMapPadHoldSec);
    }

private:
    MapPadAction m_held = MapPadAction::None;
    bool m_spent = false;
    double m_sec = 0.0;
};

// The buttons of every controller, as one mask of XInput's bits. connected: one was seen.
class MapPadReader {
public:
    uint32_t read(bool& connected) {
        connected = false;
        uint32_t out = 0;
        if (vh::api().getPadState) {
            vh::VhPad pad{};
            if (vh::api().getPadState(&pad) != FALSE) {
                connected = true;
                out |= pad.buttons;
            }
        }
        const uint64_t nowMs = GetTickCount64();
        if (nowMs < m_xinputNextMs) return out & kMapPadFaceAndShoulders;
        using GetState = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
        static const GetState getState = [] {
            HMODULE dll = LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
            return dll ? reinterpret_cast<GetState>(reinterpret_cast<void*>(GetProcAddress(dll, "XInputGetState")))
                       : nullptr;
        }();
        bool any = false;
        for (DWORD i = 0; getState && i < XUSER_MAX_COUNT; ++i) {
            XINPUT_STATE s{};
            if (getState(i, &s) != ERROR_SUCCESS) continue;
            any = true;
            out |= s.Gamepad.wButtons;
        }
        if (!any) m_xinputNextMs = nowMs + 2000;  // asking for a controller that is not there is slow
        connected = connected || any;
        return out & kMapPadFaceAndShoulders;
    }

private:
    uint64_t m_xinputNextMs = 0;
};

}  // namespace lmap
