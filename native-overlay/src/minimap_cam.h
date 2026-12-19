#pragma once
// Camera of the game's minimap (the "radar"), read-only. The way to find and read it comes from
// Logard0's fork Leonida-Map-Tracker-3D (MIT): https://github.com/Logard0/Leonida-Map-Tracker-3D
#include <cmath>
#include <cstdint>
#include <deque>
#include "native_map_cam.h"

namespace lmap {

struct MinimapSnapshot {
    bool active = false;
    float vpW = 0.0f, vpH = 0.0f;  // the radar's render target, 994 x 624 on build 1794606036
    bool hasCrop = false;           // the part of the target shown in the HUD frame, when the game crops it
    float cropX = 0.0f, cropY = 0.0f, cropW = 0.0f, cropH = 0.0f;
    float zPlane = 0.0f;  // camera centre Z, already scaled
    float zScale = -1.0f; // what the game multiplies a blip's Z by before projecting it
    Mat4Col fullComposite{};
    // How far the player moved since the minimap the game shows: icons are drawn shifted by it, so the
    // map's turn and its move can each have their own delay (MinimapDelayBuffer)
    double shiftWx = 0.0, shiftWy = 0.0;

    // The Z the game itself would use for a blip at height wz
    double projZ(double wz) const {
        if (std::isfinite(zScale) && zScale >= 0.0f && zScale <= 4.0f) return wz * static_cast<double>(zScale);
        return static_cast<double>(zPlane);
    }

    // World point -> 0..1 across the minimap frame (outside it below 0 or above 1)
    bool projectWorldToNorm(double wx, double wy, double wz, float& nx, float& ny) const {
        if (!active || vpW <= 1.0f || vpH <= 1.0f) return false;
        const float x = static_cast<float>(wx), y = static_cast<float>(wy), z = static_cast<float>(wz);
        const auto& c = fullComposite.c;
        const float cx = c[0][0] * x + c[1][0] * y + c[2][0] * z + c[3][0];
        const float cy = c[0][1] * x + c[1][1] * y + c[2][1] * z + c[3][1];
        const float cw = c[0][3] * x + c[1][3] * y + c[2][3] * z + c[3][3];
        if (!std::isfinite(cw) || cw <= 1e-4f) return false;
        const float left = hasCrop ? cropX : 0.0f, top = hasCrop ? cropY : 0.0f;
        const float w = hasCrop && cropW > 1.0f ? cropW : vpW, h = hasCrop && cropH > 1.0f ? cropH : vpH;
        nx = (cx / cw - left) / w;
        ny = (cy / cw - top) / h;
        return std::isfinite(nx) && std::isfinite(ny);
    }

    bool sameView(const MinimapSnapshot& o) const {
        return active == o.active && vpW == o.vpW && vpH == o.vpH && hasCrop == o.hasCrop && cropX == o.cropX &&
               cropY == o.cropY && cropW == o.cropW && cropH == o.cropH && zPlane == o.zPlane &&
               zScale == o.zScale && fullComposite.equals(o.fullComposite) && shiftWx == o.shiftWx &&
               shiftWy == o.shiftWy;
    }
};

// The game shows a minimap camera a little after it can be read: the icons would slide ahead of the
// map while it moves, then settle. The camera of delayMs ago, between two reads, and apart from it
// the player's move over another delay: in game the turn shows sooner than the move.
class MinimapDelayBuffer {
public:
    void clear() { m_samples.clear(); }
    size_t size() const { return m_samples.size(); }
    void push(double timeSec, const MinimapSnapshot& snap, double playerWx, double playerWy) {
        m_samples.push_back({timeSec, snap, playerWx, playerWy});
        while (!m_samples.empty() && m_samples.front().timeSec < timeSec - kKeepSec) m_samples.pop_front();
    }
    bool sample(double nowSec, int delayMs, MinimapSnapshot& out) const {
        if (m_samples.empty()) return false;
        const double t = nowSec - std::max(0, delayMs) * 0.001;
        if (delayMs <= 0 || t >= m_samples.back().timeSec) { out = m_samples.back().snap; return true; }
        if (t <= m_samples.front().timeSec) { out = m_samples.front().snap; return true; }
        for (size_t i = m_samples.size() - 1; i > 0; --i) {
            const Entry& a = m_samples[i - 1];
            const Entry& b = m_samples[i];
            if (t < a.timeSec) continue;
            const double span = b.timeSec - a.timeSec;
            const float f = span > 1e-6 ? static_cast<float>((t - a.timeSec) / span) : 1.0f;
            out = b.snap;
            if (a.snap.active && b.snap.active && a.snap.vpW == b.snap.vpW && a.snap.vpH == b.snap.vpH) {
                for (int col = 0; col < 4; ++col)
                    for (int row = 0; row < 4; ++row)
                        out.fullComposite.c[col][row] =
                            a.snap.fullComposite.c[col][row] + (b.snap.fullComposite.c[col][row] - a.snap.fullComposite.c[col][row]) * f;
                out.zPlane = a.snap.zPlane + (b.snap.zPlane - a.snap.zPlane) * f;
            }
            return true;
        }
        out = m_samples.back().snap;
        return true;
    }

    // How far the player moved from fromDelayMs to delayMs before now (the camera's turn is drawn
    // fromDelayMs late, the player's move delayMs late)
    bool playerShift(double nowSec, int delayMs, double& dx, double& dy, int fromDelayMs = 0) const {
        dx = dy = 0.0;
        if (m_samples.empty()) return false;
        double fx = 0.0, fy = 0.0, tx = 0.0, ty = 0.0;
        playerAt(nowSec - std::max(0, fromDelayMs) * 0.001, fx, fy);
        playerAt(nowSec - std::max(0, delayMs) * 0.001, tx, ty);
        dx = fx - tx;
        dy = fy - ty;
        return true;
    }

private:
    void playerAt(double t, double& wx, double& wy) const {
        const Entry& last = m_samples.back();
        wx = last.wx;
        wy = last.wy;
        if (t >= last.timeSec) return;
        wx = m_samples.front().wx;
        wy = m_samples.front().wy;
        for (size_t i = m_samples.size() - 1; i > 0; --i) {
            const Entry& a = m_samples[i - 1];
            const Entry& b = m_samples[i];
            if (t < a.timeSec) continue;
            const double span = b.timeSec - a.timeSec;
            const double f = span > 1e-6 ? (t - a.timeSec) / span : 1.0;
            wx = a.wx + (b.wx - a.wx) * f;
            wy = a.wy + (b.wy - a.wy) * f;
            return;
        }
    }

    static constexpr double kKeepSec = 0.5;
    struct Entry {
        double timeSec = 0.0;
        MinimapSnapshot snap;
        double wx = 0.0, wy = 0.0;  // the player, read with the camera
    };
    std::deque<Entry> m_samples;
};

class MinimapCamReader {
public:
    // gameBase from ViceHook; verified: the build was checked by the map camera's reader
    void init(uintptr_t gameBase, bool verified);
    // False (out inactive) when the minimap is not drawn: pause map open, no radar viewport, player off it
    bool poll(double playerWx, double playerWy, double playerWz, MinimapSnapshot& out);

    // Research (cursor_probe=3): the radar's viewport context last chosen, bytes [0, size), fault-safe
    bool dumpViewport(void* out, size_t size) const;

private:
    uint64_t m_lastVpCtx = 0;
    uintptr_t m_base = 0;
    bool m_verified = false;
    bool m_logged = false;
};

}  // namespace lmap
