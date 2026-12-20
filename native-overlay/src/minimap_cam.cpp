// Camera of the game's minimap. Addresses and offsets for build 1794606036 found by Logard0
// (Leonida-Map-Tracker-3D, MIT), read the same way: every read is fault-safe and read-only.
// PengVIn build: leonida-map-tracker/include/lmap_seh.h comes in first and takes over the name __try (from libstdc++
// too). A standard header added here must be added to the list at its top as well, or the Linux build breaks.
#include "minimap_cam.h"
#include "vicehook_dyn.h"
#include <windows.h>
#include <cstring>

namespace lmap {

namespace {

constexpr uintptr_t kRvaMapMgr               = 0x074FC260ull;
constexpr uintptr_t kRvaMapViewportMgr       = 0x07BC7E60ull;  // owns the active and rendered map viewports
constexpr uintptr_t kRvaVpCtxVtable          = 0x0630EBF8ull;  // vtable of a map viewport context
constexpr uintptr_t kMapMgrOpenFlagOffset    = 0x40Dull;
constexpr uintptr_t kVpMgrActivePtrsOffset   = 0x148ull;   // up to 2
constexpr uintptr_t kVpMgrActiveCountOffset  = 0x158ull;
constexpr uintptr_t kVpMgrRenderPtrsOffset   = 0x228ull;   // up to 2
constexpr uintptr_t kVpCtxIdOffset           = 0x19A30ull; // joaat of the viewport's name
constexpr uintptr_t kVpCtxSizeOffset         = 0x19A44ull;
constexpr uintptr_t kVpCtxZScaleOffset       = 0x19A90ull;
constexpr uintptr_t kVpCtxScissorActiveOffset = 0x19AADull;
constexpr uintptr_t kVpCtxGrcViewportOffset  = 0x1A4E0ull;
constexpr uintptr_t kVpCtxValidFlagOffset    = 0x1ABF4ull;
constexpr uintptr_t kGrcVpSizeOffset         = 0x404ull;
constexpr uintptr_t kGrcVpCamZOffset         = 0x738ull;
constexpr uintptr_t kGrcVpCropRectOffset     = 0x940ull;   // {left, bottom, right, top} in target pixels
constexpr uint32_t  kPauseMapId              = 0x0D90A8D1u; // joaat("pausemap")

inline bool ptrOk(uint64_t p) { return p >= 0x10000ull && (p >> 47) == 0 && (p & 3ull) == 0; }

inline bool validSize(float w, float h) {
    return std::isfinite(w) && std::isfinite(h) && w > 1.0f && w <= 16384.0f && h > 1.0f && h <= 16384.0f;
}

struct RawRadar {
    uint32_t id;
    float vpW, vpH, zPlane, zScale;
    uint8_t scissor;
    float crop[4];
    float m00[16], m40[16], m80[16], m200[16];
};

// The viewport contexts the game uses now; none while the pause map is open (no minimap then)
bool collectViewportsSeh(uintptr_t base, uint64_t out[4], int* count) {
    *count = 0;
    __try {
        const uint64_t mapMgr = *reinterpret_cast<const uint64_t*>(base + kRvaMapMgr);
        if (ptrOk(mapMgr) && *reinterpret_cast<const uint8_t*>(mapMgr + kMapMgrOpenFlagOffset) == 1) return false;
        const uint64_t vpMgr = *reinterpret_cast<const uint64_t*>(base + kRvaMapViewportMgr);
        if (!ptrOk(vpMgr)) return false;
        auto add = [&](uint64_t p) {
            if (!ptrOk(p) || *count >= 4) return;
            for (int i = 0; i < *count; ++i) if (out[i] == p) return;
            out[(*count)++] = p;
        };
        int active = *reinterpret_cast<const int32_t*>(vpMgr + kVpMgrActiveCountOffset);
        active = active < 0 ? 0 : (active > 2 ? 2 : active);
        for (int i = 0; i < active; ++i) add(*reinterpret_cast<const uint64_t*>(vpMgr + kVpMgrActivePtrsOffset + i * 8ull));
        for (int i = 0; i < 2; ++i) add(*reinterpret_cast<const uint64_t*>(vpMgr + kVpMgrRenderPtrsOffset + i * 8ull));
        return *count > 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *count = 0;
        return false;
    }
}

bool readViewportSeh(uintptr_t base, uint64_t vpCtx, RawRadar* out) {
    std::memset(out, 0, sizeof(*out));
    __try {
        if (*reinterpret_cast<const uint64_t*>(vpCtx) != static_cast<uint64_t>(base + kRvaVpCtxVtable)) return false;
        if (*reinterpret_cast<const uint8_t*>(vpCtx + kVpCtxValidFlagOffset) == 0) return false;
        const uintptr_t vp = static_cast<uintptr_t>(vpCtx + kVpCtxGrcViewportOffset);
        float w = *reinterpret_cast<const float*>(vpCtx + kVpCtxSizeOffset);
        float h = *reinterpret_cast<const float*>(vpCtx + kVpCtxSizeOffset + 4);
        if (!validSize(w, h)) {
            w = *reinterpret_cast<const float*>(vp + kGrcVpSizeOffset);
            h = *reinterpret_cast<const float*>(vp + kGrcVpSizeOffset + 4);
            if (!validSize(w, h)) return false;
        }
        // The four matrices read twice: the game thread may be writing them
        float b[4][16];
        bool same = false;
        for (int attempt = 0; attempt < 8 && !same; ++attempt) {
            std::memcpy(out->m00, reinterpret_cast<const void*>(vp + 0x000), 64);
            std::memcpy(out->m40, reinterpret_cast<const void*>(vp + 0x040), 64);
            std::memcpy(out->m80, reinterpret_cast<const void*>(vp + 0x080), 64);
            std::memcpy(out->m200, reinterpret_cast<const void*>(vp + 0x200), 64);
            MemoryBarrier();
            std::memcpy(b[0], reinterpret_cast<const void*>(vp + 0x000), 64);
            std::memcpy(b[1], reinterpret_cast<const void*>(vp + 0x040), 64);
            std::memcpy(b[2], reinterpret_cast<const void*>(vp + 0x080), 64);
            std::memcpy(b[3], reinterpret_cast<const void*>(vp + 0x200), 64);
            same = std::memcmp(out->m00, b[0], 64) == 0 && std::memcmp(out->m40, b[1], 64) == 0 &&
                   std::memcmp(out->m80, b[2], 64) == 0 && std::memcmp(out->m200, b[3], 64) == 0;
            if (!same) YieldProcessor();
        }
        if (!same) return false;
        out->id = *reinterpret_cast<const uint32_t*>(vpCtx + kVpCtxIdOffset);
        out->vpW = w;
        out->vpH = h;
        out->zPlane = *reinterpret_cast<const float*>(vp + kGrcVpCamZOffset);
        out->zScale = *reinterpret_cast<const float*>(vpCtx + kVpCtxZScaleOffset);
        out->scissor = *reinterpret_cast<const uint8_t*>(vpCtx + kVpCtxScissorActiveOffset);
        std::memcpy(out->crop, reinterpret_cast<const void*>(vp + kGrcVpCropRectOffset), 16);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

}  // namespace

namespace {
bool copySeh(uint64_t from, void* to, size_t size) {
    __try {
        std::memcpy(to, reinterpret_cast<const void*>(from), size);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
}  // namespace

bool MinimapCamReader::dumpViewport(void* out, size_t size) const {
    return ptrOk(m_lastVpCtx) && copySeh(m_lastVpCtx, out, size);
}

void MinimapCamReader::init(uintptr_t gameBase, bool verified) {
    m_base = gameBase;
    m_verified = verified && gameBase != 0;
    m_logged = false;
}

bool MinimapCamReader::poll(double playerWx, double playerWy, double playerWz, MinimapSnapshot& out) {
    out = MinimapSnapshot{};
    if (!m_verified) return false;
    uint64_t candidates[4] = {};
    int count = 0;
    if (!collectViewportsSeh(m_base, candidates, &count)) return false;

    MinimapSnapshot best;
    uint64_t bestCtx = 0;
    int bestScore = -1;
    for (int i = 0; i < count; ++i) {
        RawRadar raw;
        if (!readViewportSeh(m_base, candidates[i], &raw) || raw.id == kPauseMapId) continue;
        MinimapSnapshot cand;
        cand.active = true;
        cand.vpW = raw.vpW;
        cand.vpH = raw.vpH;
        cand.zPlane = std::isfinite(raw.zPlane) ? raw.zPlane : 0.0f;
        cand.zScale = std::isfinite(raw.zScale) ? raw.zScale : -1.0f;
        Mat4Col m00, m40, m80, m200;
        std::memcpy(m00.c, raw.m00, 64);
        std::memcpy(m40.c, raw.m40, 64);
        std::memcpy(m80.c, raw.m80, 64);
        std::memcpy(m200.c, raw.m200, 64);
        cand.fullComposite = NativeMapCamReader::computeFullComposite(m00, m40, m80, m200);
        // The crop only counts while the game's scissor is on
        const float l = raw.crop[0], bottom = raw.crop[1], r = raw.crop[2], t = raw.crop[3];
        if (raw.scissor != 0 && std::isfinite(l) && std::isfinite(bottom) && std::isfinite(r) && std::isfinite(t) &&
            r > l + 1.0f && bottom > t + 1.0f && l >= -1.0f && t >= -1.0f && r <= cand.vpW + 1.0f && bottom <= cand.vpH + 1.0f) {
            cand.hasCrop = true;
            cand.cropX = l;
            cand.cropY = t;
            cand.cropW = r - l;
            cand.cropH = bottom - t;
        }
        float nx = 0.0f, ny = 0.0f;
        if (!cand.projectWorldToNorm(playerWx, playerWy, cand.projZ(playerWz), nx, ny)) continue;
        if (nx < -0.15f || nx > 1.15f || ny < -0.15f || ny > 1.15f) continue;
        int score = 0;
        if (nx >= 0.0f && nx <= 1.0f && ny >= 0.0f && ny <= 1.0f) score += 2;
        if (std::fabs(cand.vpW - 994.0f) < 2.0f && std::fabs(cand.vpH - 624.0f) < 2.0f) score += 4;  // the radar's target
        if (score > bestScore) {
            best = cand;
            bestCtx = candidates[i];
            bestScore = score;
        }
    }
    if (!best.active) return false;
    m_lastVpCtx = bestCtx;
    out = best;
    if (!m_logged) {
        m_logged = true;
        vh::log("MinimapCam: radar %.0fx%.0f, crop %d (%.0f,%.0f %.0fx%.0f), zScale %.3f",
                out.vpW, out.vpH, out.hasCrop ? 1 : 0, out.cropX, out.cropY, out.cropW, out.cropH, out.zScale);
    }
    return true;
}

}  // namespace lmap
