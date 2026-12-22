#pragma once
// A small menu at the controller, opened while playing. Not on the game's pause map: the game holds the mod's
// script there, nothing could be read or switched off.
// The method comes from CompletionistVI (github.com/bigFloofster/completionistVI, MIT), written again here: the
// buttons are read through the game's own controls (PAD::IS_CONTROL_PRESSED, then GET_CONTROL_UNBOUND_NORMAL), and
// while the menu is open the game's own uses of the buttons are switched off at every frame
// (PAD::DISABLE_CONTROL_ACTION), shooting too (PLAYER::DISABLE_PLAYER_FIRING). The names of the controls, and the
// lists switched off on foot and in a vehicle, are theirs (found in game on build 1.0.2.1).
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>
#include "game_build.h"
#include "vicehook_dyn.h"

namespace lmap {

enum PadButton : int { kPadR3 = 0, kPadL3, kPadUp, kPadDown, kPadLeft, kPadRight, kPadAccept, kPadBack, kPadButtons };

// The shortcut that opens and closes the menu: a stick pressed in, held, then the second button
enum class PadCombo : int { R3Down = 0, R3Up, R3Left, R3Right, L3R3 };
constexpr int kPadCombos = 5;

inline const char* padComboName(int combo) {
    static const char* const names[kPadCombos] = {"down", "up", "left", "right", "sticks"};
    return names[(combo >= 0 && combo < kPadCombos) ? combo : 0];
}
inline int padComboFromName(const std::string& name, int fallback = 0) {
    for (int i = 0; i < kPadCombos; ++i) {
        if (name == padComboName(i)) return i;
    }
    return fallback;
}
// What the menu shows for it (the same in every language)
inline const wchar_t* padComboLabel(int combo) {
    static const wchar_t* const labels[kPadCombos] = {L"R3 + ↓", L"R3 + ↑", L"R3 + ←", L"R3 + →", L"L3 + R3"};
    return labels[(combo >= 0 && combo < kPadCombos) ? combo : 0];
}
inline void padComboButtons(int combo, PadButton& first, PadButton& second) {
    first = kPadR3;
    switch (static_cast<PadCombo>(combo)) {
        case PadCombo::R3Up: second = kPadUp; break;
        case PadCombo::R3Left: second = kPadLeft; break;
        case PadCombo::R3Right: second = kPadRight; break;
        case PadCombo::L3R3: first = kPadL3; second = kPadR3; break;
        default: second = kPadDown; break;
    }
}

// The lines of the menu, top to bottom. Some are hidden at times (a bit per line, from the overlay): Reveal is there
// only while the route goes to a search circle, District only with MapGenie's markers.
// MapIcons, Minimap and Collected make the "Display" section (the icons shown or hidden).
enum class PadRow : int {
    Route = 0, Tour, Teleport, District, Category, TourLength, SearchCircle, Reveal, Collect, MapIcons, Minimap, Collected, Close
};
constexpr int kPadRows = 13;
constexpr uint32_t padRowBit(PadRow r) { return 1u << static_cast<int>(r); }

// What the menu asks of the mod (InputController::onPadCommand)
enum class PadCommand : int {
    None = 0, Route, Tour, CategoryPrev, CategoryNext, Collect,
    TourShorter, TourLonger, CircleSmaller, CircleLarger, Reveal,
    ToggleMapIcons, MinimapPrev, MinimapNext, ToggleCollected, Teleport,
    DistrictPrev, DistrictNext
};

struct PadState {
    bool down[kPadButtons] = {};
};

// Opens, moves and closes on presses (a button down now and not at the previous look).
class PadMenu {
public:
    // One look at the buttons. allowed: the menu may be open now (playing, the mod's menu and the game's map
    // closed); otherwise it closes. Returns what the mod must do (None also for a move inside the menu).
    // hidden: the lines not shown now (padRowBit); the moves go past them.
    PadCommand update(const PadState& now, int combo, bool allowed, uint32_t hidden = 0) {
        hidden &= ~padRowBit(PadRow::Route);  // never all hidden: the first line always stays
        PadButton first, second;
        padComboButtons(combo, first, second);
        const bool comboDown = now.down[first] && now.down[second];
        const auto pressed = [&](PadButton b) { return now.down[b] && !m_prev.down[b]; };
        const auto step = [&](int from, int dir) {
            int r = from;
            do r = (r + dir + kPadRows) % kPadRows;
            while (hidden & (1u << r));
            return r;
        };
        if (hidden & (1u << m_row)) m_row = step(m_row, 1);  // its line went away
        PadCommand out = PadCommand::None;
        if (!allowed) {
            m_open = false;
        } else if (comboDown && !m_comboWas) {
            m_open = !m_open;
            m_row = 0;
        } else if (m_open && !now.down[first]) {  // the first button held: the shortcut is being made, no move
            const auto row = static_cast<PadRow>(m_row);
            const bool left = pressed(kPadLeft), right = pressed(kPadRight);
            if (pressed(kPadBack)) {
                m_open = false;
            } else if (pressed(kPadUp)) {
                m_row = step(m_row, -1);
            } else if (pressed(kPadDown)) {
                m_row = step(m_row, 1);
            } else if (left || right) {  // the lines with a value: left and right change it
                switch (row) {
                    case PadRow::District: out = left ? PadCommand::DistrictPrev : PadCommand::DistrictNext; break;
                    case PadRow::Category: out = left ? PadCommand::CategoryPrev : PadCommand::CategoryNext; break;
                    case PadRow::TourLength: out = left ? PadCommand::TourShorter : PadCommand::TourLonger; break;
                    case PadRow::SearchCircle: out = left ? PadCommand::CircleSmaller : PadCommand::CircleLarger; break;
                    case PadRow::MapIcons: out = PadCommand::ToggleMapIcons; break;  // two values: either way
                    case PadRow::Minimap: out = left ? PadCommand::MinimapPrev : PadCommand::MinimapNext; break;
                    case PadRow::Collected: out = PadCommand::ToggleCollected; break;
                    default: break;
                }
            } else if (pressed(kPadAccept)) {
                switch (row) {
                    case PadRow::Route: out = PadCommand::Route; m_open = false; break;  // off to drive there
                    case PadRow::Tour: out = PadCommand::Tour; m_open = false; break;
                    case PadRow::Teleport: out = PadCommand::Teleport; m_open = false; break;
                    case PadRow::District: out = PadCommand::DistrictNext; break;
                    case PadRow::Category: out = PadCommand::CategoryNext; break;
                    case PadRow::TourLength: out = PadCommand::TourLonger; break;
                    case PadRow::SearchCircle: out = PadCommand::CircleLarger; break;
                    case PadRow::Reveal: out = PadCommand::Reveal; break;
                    case PadRow::Collect: out = PadCommand::Collect; break;
                    case PadRow::MapIcons: out = PadCommand::ToggleMapIcons; break;
                    case PadRow::Minimap: out = PadCommand::MinimapNext; break;
                    case PadRow::Collected: out = PadCommand::ToggleCollected; break;
                    case PadRow::Close: m_open = false; break;
                }
            }
        }
        m_comboWas = comboDown;
        m_prev = now;
        return out;
    }
    bool open() const { return m_open; }
    int row() const { return m_row; }

private:
    bool m_open = false;
    int m_row = 0;
    bool m_comboWas = false;
    PadState m_prev;
};

// The game's names of its controls are joaat hashes (lower case)
constexpr uint32_t controlHash(const char* name) {
    uint32_t h = 0;
    for (; *name; ++name) {
        uint32_t c = static_cast<unsigned char>(*name);
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        h += c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// The controls each button is read through, and those switched off for the game while the menu is open.
struct PadControls {
    std::vector<uint32_t> read[kPadButtons];        // anywhere
    std::vector<uint32_t> readCar[kPadButtons];     // in a vehicle also: the game turns its menu controls off there
    std::vector<uint32_t> blockFoot, blockCar;

    PadControls() {
        const auto add = [](std::vector<uint32_t>& to, std::initializer_list<const char*> names) {
            for (const char* n : names) to.push_back(controlHash(n));
        };
        add(read[kPadR3], {"INPUT_FRONTEND_RS", "INPUT_SCRIPT_RS", "INPUT_LOOK_BEHIND"});
        add(read[kPadL3], {"INPUT_FRONTEND_LS", "INPUT_SCRIPT_LS"});
        add(read[kPadUp], {"INPUT_SCRIPT_PAD_UP", "INPUT_FRONTEND_UP"});
        add(read[kPadDown], {"INPUT_SCRIPT_PAD_DOWN", "INPUT_FRONTEND_DOWN"});
        add(read[kPadLeft], {"INPUT_SCRIPT_PAD_LEFT", "INPUT_FRONTEND_LEFT"});
        add(read[kPadRight], {"INPUT_SCRIPT_PAD_RIGHT", "INPUT_FRONTEND_RIGHT"});
        add(read[kPadAccept], {"INPUT_FRONTEND_ACCEPT", "INPUT_SCRIPT_RDOWN"});
        add(read[kPadBack], {"INPUT_FRONTEND_CANCEL", "INPUT_SCRIPT_RRIGHT"});
        // The D-pad in a vehicle (CompletionistVI, found in game on build 1.0.2.1)
        add(readCar[kPadR3], {"INPUT_VEH_LOOK_BEHIND"});
        add(readCar[kPadL3], {"INPUT_VEH_HORN"});
        add(readCar[kPadUp], {"INPUT_INTERACT_OPTION1"});
        add(readCar[kPadDown], {"INPUT_REVEAL_HUD", "INPUT_INTERACT_OPTION2"});
        add(readCar[kPadLeft], {"INPUT_PLAYER_MENU"});
        add(readCar[kPadRight], {"INPUT_DETONATE"});
        add(blockCar, {"INPUT_INTERACT_OPTION2", "INPUT_VEH_ROOF", "INPUT_VEH_GRAPPLING_HOOK", "INPUT_QUICK_USE_ITEM",
                       "INPUT_VEH_SHUFFLE", "INPUT_VEH_DROP_PROJECTILE", "INPUT_PICKUP", "INPUT_VEH_HEADLIGHT",
                       "INPUT_CONTEXT", "INPUT_TALK", "INPUT_VEH_PASSENGER_AIM", "INPUT_VEH_PASSENGER_ATTACK"});
        add(blockFoot, {"INPUT_TOGGLE_HOLSTER", "INPUT_OPEN_WHEEL_MENU", "INPUT_OPEN_SATCHEL_MENU", "INPUT_SELECT_WEAPON",
                        "INPUT_SELECT_NEXT_WEAPON", "INPUT_SELECT_PREV_WEAPON", "INPUT_WEAPON_WHEEL_NEXT",
                        "INPUT_WEAPON_WHEEL_PREV", "INPUT_WEAPON_SPECIAL", "INPUT_WEAPON_SPECIAL_TWO", "INPUT_ATTACK",
                        "INPUT_ATTACK2", "INPUT_AIM", "INPUT_MELEE_ATTACK", "INPUT_MELEE_ATTACK_LIGHT",
                        "INPUT_MELEE_ATTACK_HEAVY", "INPUT_MELEE_ATTACK_ALTERNATE", "INPUT_MELEE_BLOCK", "INPUT_JUMP",
                        "INPUT_SPRINT", "INPUT_DUCK", "INPUT_DIVE", "INPUT_COVER", "INPUT_RELOAD", "INPUT_ENTER",
                        "INPUT_CONTEXT", "INPUT_CONTEXT_SECONDARY", "INPUT_TALK", "INPUT_PHONE", "INPUT_DETONATE",
                        "INPUT_THROW_GRENADE", "INPUT_INTERACTION_MENU", "INPUT_CHARACTER_WHEEL", "INPUT_SPECIAL_ABILITY",
                        "INPUT_LOOK_BEHIND", "INPUT_HUD_SPECIAL", "INPUT_MAP_POI", "INPUT_INTERACT_LOCKON",
                        "INPUT_INTERACT_OPTION1", "INPUT_INTERACT_OPTION2", "INPUT_LOOT", "INPUT_PICKUP",
                        "INPUT_QUICK_USE_ITEM", "INPUT_REVEAL_HUD", "INPUT_PLAYER_MENU", "INPUT_EMOTE_ACTION",
                        "INPUT_EMOTE_GREET", "INPUT_WHISTLE", "INPUT_CAMERA_SWITCH", "INPUT_SWITCH_SHOULDER",
                        "INPUT_NEXT_CAMERA", "INPUT_PHOTO_MODE"});
    }
};

// The natives the menu needs, on the build whose table was checked (as the routes). Shooting held is extra.
inline bool padMenuNativesPresent(uint32_t gameVersion) {
    using namespace vh::natives;
    return gameVersion == kKnownGameBuild && vh::nativeAvailable(ID_IS_CONTROL_PRESSED) &&
           vh::nativeAvailable(ID_GET_CONTROL_UNBOUND_NORMAL) && vh::nativeAvailable(ID_DISABLE_CONTROL_ACTION);
}
inline bool padFiringNativesPresent() {
    using namespace vh::natives;
    return vh::nativeAvailable(ID_PLAYER_ID) && vh::nativeAvailable(ID_DISABLE_PLAYER_FIRING);
}

inline bool controlDown(uint32_t control) {
    if (vh::natives::isControlPressed(0, control)) return true;
    const float v = vh::natives::getControlUnboundNormal(0, control);  // still moves where the game turned it off
    return std::isfinite(v) && std::fabs(v) > 0.5f;
}

// The buttons asked for (bits of PadButton), through the game. Reading costs two natives per name: with the menu
// closed only the shortcut's two buttons are asked.
inline PadState readPad(const PadControls& c, bool inVehicle, uint32_t which) {
    PadState s;
    for (int b = 0; b < kPadButtons; ++b) {
        if (!(which & (1u << b))) continue;
        for (uint32_t h : c.read[b]) {
            if (controlDown(h)) { s.down[b] = true; break; }
        }
        if (s.down[b] || !inVehicle) continue;
        for (uint32_t h : c.readCar[b]) {
            if (controlDown(h)) { s.down[b] = true; break; }
        }
    }
    return s;
}
inline uint32_t padComboMask(int combo) {
    PadButton first, second;
    padComboButtons(combo, first, second);
    return (1u << first) | (1u << second);
}
constexpr uint32_t kPadAllButtons = (1u << kPadButtons) - 1u;

// For this frame: the game does not act on the buttons the menu uses (called after reading them)
inline void holdGameControls(const PadControls& c, bool inVehicle, bool firing) {
    for (uint32_t h : inVehicle ? c.blockCar : c.blockFoot) vh::natives::disableControlAction(0, h);
    // On foot only, as CompletionistVI does: in a vehicle the game would not let it through
    if (firing && !inVehicle) vh::natives::disablePlayerFiring(vh::natives::playerId());
}

}  // namespace lmap
