#pragma once
// Camera of the game's minimap (the "radar"), read-only. The way to find and read it comes from
// Logard0's fork Leonida-Map-Tracker-3D (MIT): https://github.com/Logard0/Leonida-Map-Tracker-3D
#include <cmath>
#include <cstdint>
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
               zScale == o.zScale && fullComposite.equals(o.fullComposite);
    }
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
