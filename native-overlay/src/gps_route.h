#pragma once
// The mod's own GPS route, drawn like a mission's in a GPS slot of the game, to a blip of the mod's.
// The player's own destination stays theirs. Only where VISE 0.9.8 or newer runs the game: it offers
// VISE::_START_GPS_ROUTE_TO_BLIP (github.com/letilav0/VISE, docs/gps-route.md). Elsewhere, or when the
// game refuses, the mod falls back on the player's destination (HUD::_SET_NEW_WAYPOINT_AT_COORD).
//
// The game's calls are handed in (GpsRouteOps), so the steps are tested without the game.

#include <cstdint>
#include <functional>

namespace lmap {

// VISE's own natives, by the hash VISE registers them under ("VISEGPS2")
constexpr uint64_t ID_VISE_START_GPS_ROUTE_TO_BLIP = 0x5649534547505332ull;
// PATH::_STOP_ROUTE_IN_GPS_SLOT(int slot), MAP::BLIP_ADD_MODIFIER(int blip, hash) on build 1794606036
constexpr uint64_t ID_STOP_ROUTE_IN_GPS_SLOT = 0xFD65655FBAC675BEull;
constexpr uint64_t ID_BLIP_ADD_MODIFIER = 0x40E921D099D2C9B5ull;

constexpr uint32_t kGpsRouteBlipStyle = 0x1857A152u;     // the objective's mark
constexpr uint32_t kGpsRouteColour = 0x0490DEB3u;        // COLOR_OBJECTIVE, a mission's pink
constexpr uint32_t kGpsRouteKeepDistance = 0x11FE3AE6u;  // the distance stays under the mark near the target

// Slot 0 is the player's destination and slot 1 the game's missions: the mod's default keeps out of both.
constexpr int kGpsRouteDefaultSlot = 2;
inline bool gpsRouteSlotValid(int slot) { return slot >= 1 && slot <= 255; }

struct GpsRouteOps {
    std::function<int(double x, double y, double z)> addBlip;  // 0: refused
    std::function<bool(int blip)> blipExists;
    std::function<void(int blip)> removeBlip;
    std::function<bool(int slot, int blip)> start;  // false: VISE could not start it
    std::function<void(int slot)> stop;
};

class GpsRoute {
public:
    bool active() const { return blip_ != 0; }
    double wx() const { return wx_; }
    double wy() const { return wy_; }
    int slot() const { return slot_; }

    // A route to the point, in place of the one before. False: nothing is left on, the caller falls back.
    bool set(const GpsRouteOps& ops, int slot, double x, double y, double z) {
        clear(ops);
        if (!gpsRouteSlotValid(slot)) return false;
        const int blip = ops.addBlip(x, y, z);
        if (blip == 0 || !ops.blipExists(blip)) return false;
        if (!ops.start(slot, blip)) {
            ops.removeBlip(blip);
            return false;
        }
        blip_ = blip;
        slot_ = slot;
        wx_ = x;
        wy_ = y;
        return true;
    }

    // The route first, then its blip
    void clear(const GpsRouteOps& ops) {
        if (blip_ == 0) return;
        ops.stop(slot_);
        if (ops.blipExists(blip_)) ops.removeBlip(blip_);
        blip_ = 0;
    }

    // The game dropped the blip by itself (another save loaded): the route went with it
    void poll(const GpsRouteOps& ops) {
        if (blip_ == 0 || ops.blipExists(blip_)) return;
        ops.stop(slot_);
        blip_ = 0;
    }

private:
    int blip_ = 0;
    int slot_ = 0;
    double wx_ = 0.0, wy_ = 0.0;
};

}  // namespace lmap
