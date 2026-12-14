#pragma once
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include "game_sync.h"

namespace lmap {

struct PlayerTelemetry {
    bool valid = false;
    double wx = 0.0;
    double wy = 0.0;
    double wz = 0.0;
    float pedHeadingRad = 0.0f;
    float camHeadingRad = 0.0f;
    float speedMs = 0.0f;
    bool inVehicle = false;
    bool screenFadedOut = false;
    uint64_t tickCount = 0;
};

struct TeleportRequest {
    bool pending = false;
    double wx = 0.0;
    double wy = 0.0;
    std::string label;
};

struct SharedBridge {
    void* gameBase = nullptr;
    uint32_t gameVersion = 0;

    std::mutex telemetryMtx;
    PlayerTelemetry telemetry;

    std::mutex tpMtx;
    TeleportRequest tpReq;

    std::atomic<bool> menuOpen{false};
    std::atomic<bool> nativeMapOpen{false};
    std::atomic<bool> toggleMenuRequested{false};
    std::atomic<bool> toggleOverlayRequested{false};
    std::atomic<bool> quickCollectRequested{false};
    std::atomic<bool> quickTeleportRequested{false};
    std::atomic<bool> quickSourceRequested{false};
    std::atomic<int>  syncDelayNudge{0};  // +/- steps from '[' and ']' hotkeys
    std::atomic<bool> shutdownRequested{false};

    // Game progress sync: the script thread queues hashes the game reports as found,
    // the overlay thread turns them into collected markers.
    std::atomic<bool> gameSyncEnabled{true};
    std::mutex foundMtx;
    std::vector<uint32_t> foundHashes;
    GameFeedSocket gameFeed;  // opened by the script thread, drained and closed by the overlay thread

    // Items matched by position: hash plus where the player stood when the game first reported it.
    struct FoundAt {
        uint32_t hash = 0;
        double wx = 0.0;
        double wy = 0.0;
    };
    std::vector<FoundAt> foundAt;

    void pushFoundAt(uint32_t hash, double wx, double wy) {
        std::lock_guard<std::mutex> lk(foundMtx);
        foundAt.push_back({hash, wx, wy});
    }

    void takeFoundAt(std::vector<FoundAt>& out) {
        std::lock_guard<std::mutex> lk(foundMtx);
        out.insert(out.end(), foundAt.begin(), foundAt.end());
        foundAt.clear();
    }

    void pushFound(uint32_t hash) {
        std::lock_guard<std::mutex> lk(foundMtx);
        foundHashes.push_back(hash);
    }

    void takeFound(std::vector<uint32_t>& out) {
        std::lock_guard<std::mutex> lk(foundMtx);
        out.insert(out.end(), foundHashes.begin(), foundHashes.end());
        foundHashes.clear();
    }

    void updateTelemetry(const PlayerTelemetry& t) {
        std::lock_guard<std::mutex> lk(telemetryMtx);
        telemetry = t;
    }

    PlayerTelemetry readTelemetry() {
        std::lock_guard<std::mutex> lk(telemetryMtx);
        return telemetry;
    }

    void requestTeleport(double wx, double wy, const std::string& label) {
        std::lock_guard<std::mutex> lk(tpMtx);
        tpReq.pending = true;
        tpReq.wx = wx;
        tpReq.wy = wy;
        tpReq.label = label;
    }

    bool takeTeleport(TeleportRequest& out) {
        std::lock_guard<std::mutex> lk(tpMtx);
        if (!tpReq.pending) return false;
        out = tpReq;
        tpReq.pending = false;
        return true;
    }
};

}  // namespace lmap
