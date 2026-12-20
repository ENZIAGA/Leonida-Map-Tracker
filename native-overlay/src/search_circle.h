#pragma once
// Anti-spoiler search circle: an uncollected marker is shown as a circle that holds it, of the radius the player
// chose, and never in its middle. The same circle every time (from the marker's own place, nothing random):
// a circle that moved each session would give the spot away after a few looks.
#include <cmath>
#include <cstdint>

namespace lmap {

// The circle's centre for a marker at (wx, wy): between 0.2 and 0.8 of the radius away from it.
inline void searchCircleCenter(double wx, double wy, double radiusM, double& cx, double& cy) {
    cx = wx;
    cy = wy;
    if (radiusM <= 0.0) return;
    // FNV-1a of the place to the decimetre: both sources of one spot get about the same circle
    const int64_t qx = static_cast<int64_t>(std::llround(wx * 10.0));
    const int64_t qy = static_cast<int64_t>(std::llround(wy * 10.0));
    uint64_t h = 1469598103934665603ull;
    for (const int64_t q : {qx, qy}) {
        uint64_t u = static_cast<uint64_t>(q);
        for (int i = 0; i < 8; ++i) {
            h ^= (u >> (8 * i)) & 0xFF;
            h *= 1099511628211ull;
        }
    }
    constexpr double kTwoPi = 6.283185307179586;
    const double turn = static_cast<double>(h & 0xFFFF) / 65536.0 * kTwoPi;
    const double off = radiusM * (0.2 + 0.6 * static_cast<double>((h >> 16) & 0xFFFF) / 65535.0);
    cx = wx + std::cos(turn) * off;
    cy = wy + std::sin(turn) * off;
}

}  // namespace lmap
