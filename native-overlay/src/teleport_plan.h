#pragma once
#include <cstdint>

namespace lmap {

// When to look for the ground after a teleport, and when to give up. No game call here: the script
// thread feeds it once per tick, so the rules can be tested outside the game.
// Multi-tick teleport with a collision wait: idea and timings by Logard0 (Leonida-Map-Tracker-3D, MIT).
class TeleportWait {
public:
    enum class Action { Wait, Probe, GiveUp };

    static constexpr int kMinTicks = 3;             // the collision flag may still be the old place's
    static constexpr int kCollisionTicks = 2;       // loaded this many ticks in a row
    static constexpr uint64_t kWaterMs = 1500;      // loaded this long without ground: water will do
    static constexpr uint64_t kProbeMs = 2000;      // collision loaded but no ground found
    static constexpr uint64_t kStreamMs = 8000;     // collision never loaded
    static constexpr uint64_t kStreamMapMs = 15000; // the same while the pause map is open

    void start(uint64_t nowMs) {
        *this = TeleportWait{};
        m_startMs = nowMs;
    }

    Action tick(uint64_t nowMs, bool mapOpen, bool collisionLoaded) {
        ++m_ticks;
        // The game may not load anything while its map is open: the wait starts again once it is closed
        if (m_mapWasOpen && !mapOpen) m_startMs = nowMs;
        m_mapWasOpen = mapOpen;

        if (nowMs - m_startMs >= (mapOpen ? kStreamMapMs : kStreamMs)) {
            // One last look before giving up: the collision flag is not always raised
            if (m_lastLook) return Action::GiveUp;
            m_lastLook = true;
            return Action::Probe;
        }
        if (m_ticks < kMinTicks || !collisionLoaded) {
            m_loadedTicks = 0;
            return Action::Wait;
        }
        if (m_loadedTicks++ == 0) m_loadedMs = nowMs;
        if (m_loadedTicks < kCollisionTicks) return Action::Wait;
        return nowMs - m_loadedMs >= kProbeMs ? Action::GiveUp : Action::Probe;
    }

    uint64_t elapsedMs(uint64_t nowMs) const { return nowMs - m_startMs; }
    int loadedTicks() const { return m_loadedTicks; }
    bool waterAlone(uint64_t nowMs) const {
        return m_lastLook || (m_loadedTicks >= kCollisionTicks && nowMs - m_loadedMs >= kWaterMs);
    }

private:
    uint64_t m_startMs = 0;
    uint64_t m_loadedMs = 0;
    int m_ticks = 0;
    int m_loadedTicks = 0;
    bool m_mapWasOpen = false;
    bool m_lastLook = false;
};

// What the game said about the destination
struct TeleportFloor {
    bool hasGround = false;
    float groundZ = 0.0f;
    bool hasWater = false;
    float waterZ = 0.0f;
};

// After a landing on water alone, the ground may still turn up above the player: land that was slow to
// load, as the game also gives a water level under the land.
inline bool teleportSankUnderGround(const TeleportFloor& f, float playerZ) {
    return f.hasGround && f.groundZ < 1200.0f && f.groundZ > playerZ + 1.0f;
}

// Where to put the player: on the ground, or at the surface when the ground is under water. Out at
// sea the game gives no ground at all: the water is enough then, once the ground had its chance
// (waterAlone), as a ground still loading must not be mistaken for the sea. False: nowhere to land.
inline bool teleportArrivalZ(const TeleportFloor& f, bool waterAlone, float& outZ) {
    const bool underWater = f.hasWater && f.waterZ > f.groundZ + 1.0f;
    if (f.hasGround && f.groundZ < 1200.0f && (underWater || f.groundZ > -20.0f)) {
        outZ = underWater ? f.waterZ + 0.5f : f.groundZ + 1.2f;
        return true;
    }
    if (f.hasWater && waterAlone) {
        outZ = f.waterZ + 0.5f;
        return true;
    }
    return false;
}

}  // namespace lmap
