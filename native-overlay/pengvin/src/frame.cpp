// The overlay window's last frame, drawn on every PengVIn overlay frame while the window is shown: triangles
// with draw_mesh, pictures through canvases made when first drawn, text laid out with PengVIn's font.
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "frame.h"
#include "pengvin.h"

using lmap_d2d::Frame;
using lmap_d2d::Level;
using lmap_d2d::Op;
using lmap_d2d::TextBox;

namespace {

std::mutex g_frameMtx;
std::shared_ptr<const Frame> g_latest;
std::atomic<bool> g_dropCanvases{false};

// ---------------------------------------------------------------- canvases (HUD thread only)

constexpr size_t kMostCanvasBytes = 48u << 20;  // of PengVIn's 64 MiB, for everyone
constexpr size_t kMostCanvases = 48;            // of its 64
constexpr uint64_t kRetryRefusedFrames = 300;   // about five seconds

struct Canvas {
    std::weak_ptr<const Level> level;
    uint32_t id = 0;
    size_t bytes = 0;
    uint64_t usedAt = 0;
};
std::unordered_map<const Level*, Canvas> g_canvases;
size_t g_canvasBytes = 0;
uint64_t g_frameNo = 0;
bool g_canvasRefused = false;

void destroyCanvas(const pengvin_overlay_t* s, Canvas& c) {
    if (c.id && s->canvas_destroy) s->canvas_destroy(s->ctx, c.id);
    g_canvasBytes -= c.bytes;
}

void dropAllCanvases(const pengvin_overlay_t* s) {
    for (auto& [key, c] : g_canvases) destroyCanvas(s, c);
    g_canvases.clear();
}

// Pictures no frame holds any more go, then the least recently drawn until there is room
void makeRoom(const pengvin_overlay_t* s, size_t bytes) {
    for (auto it = g_canvases.begin(); it != g_canvases.end();) {
        if (it->second.level.expired()) {
            destroyCanvas(s, it->second);
            it = g_canvases.erase(it);
        } else {
            ++it;
        }
    }
    while (!g_canvases.empty() && (g_canvasBytes + bytes > kMostCanvasBytes || g_canvases.size() >= kMostCanvases)) {
        auto oldest = std::min_element(g_canvases.begin(), g_canvases.end(),
                                       [](const auto& a, const auto& b) { return a.second.usedAt < b.second.usedAt; });
        if (oldest->second.usedAt == g_frameNo) break;  // all needed by this frame
        destroyCanvas(s, oldest->second);
        g_canvases.erase(oldest);
    }
}

uint32_t canvasFor(const pengvin_overlay_t* s, const std::shared_ptr<const Level>& level) {
    auto it = g_canvases.find(level.get());
    if (it != g_canvases.end() && !it->second.level.expired()) {
        // A picture PengVIn refused (id 0) is asked for again only every few seconds, not at every frame
        if (it->second.id == 0 && g_frameNo - it->second.usedAt < kRetryRefusedFrames) return 0;
        if (it->second.id != 0) {
            it->second.usedAt = g_frameNo;
            return it->second.id;
        }
    }
    if (it != g_canvases.end()) {
        destroyCanvas(s, it->second);
        g_canvases.erase(it);
    }
    if (!s->canvas_create || !s->canvas_update) return 0;
    const size_t bytes = level->rgba.size();
    makeRoom(s, bytes);
    const uint32_t id = s->canvas_create(s->ctx, level->width, level->height);
    if (id == 0 || s->canvas_update(s->ctx, id, level->rgba.data(), bytes, level->width * 4) != 0) {
        if (id && s->canvas_destroy) s->canvas_destroy(s->ctx, id);
        if (!std::exchange(g_canvasRefused, true)) {
            lmap_pv::log(PENGVIN_LOG_WARN, "[LeonidaMap] PengVIn refused a picture of " + std::to_string(level->width) + "x" +
                                               std::to_string(level->height) + ": icons may be missing");
        }
        g_canvases[level.get()] = Canvas{level, 0, 0, g_frameNo};
        return 0;
    }
    g_canvases[level.get()] = Canvas{level, id, bytes, g_frameNo};
    g_canvasBytes += bytes;
    return id;
}

// ---------------------------------------------------------------- text (HUD thread only)

struct Line {
    std::string text;
    float width = 0;
};

struct Layout {
    std::vector<Line> lines;
    float scale = 1;
    float lineHeight = 0;
};

std::unordered_map<std::string, float> g_widths;  // text + scale -> width
std::unordered_map<std::string, Layout> g_layouts;
float g_unitLine = 0;  // line height at scale 1
float g_measuredFor = 0;

float measure(const pengvin_overlay_t* s, const std::string& text, float scale) {
    if (text.empty()) return 0;
    std::string key = text;
    key.push_back('\0');
    key.append(reinterpret_cast<const char*>(&scale), sizeof(scale));
    auto it = g_widths.find(key);
    if (it != g_widths.end()) return it->second;
    float w = 0, h = 0;
    s->measure(s->ctx, lmap_pv::utf8(text), scale, &w, &h);
    if (g_widths.size() > 20000) g_widths.clear();
    g_widths.emplace(std::move(key), w);
    return w;
}

// Byte offsets of each code point
std::vector<size_t> codePoints(const std::string& s) {
    std::vector<size_t> at;
    for (size_t i = 0; i < s.size(); ++i) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) at.push_back(i);
    }
    return at;
}

// The longest start of `text` that fits in `width` with "…" after it
std::string ellipsize(const pengvin_overlay_t* s, const std::string& text, float scale, float width) {
    const std::vector<size_t> at = codePoints(text);
    size_t lo = 0, hi = at.size();
    while (lo < hi) {
        const size_t mid = (lo + hi + 1) / 2;
        const size_t end = mid < at.size() ? at[mid] : text.size();  // the first `mid` code points
        if (measure(s, text.substr(0, end) + "\u2026", scale) <= width) lo = mid;
        else hi = mid - 1;
    }
    const size_t end = lo < at.size() ? at[lo] : text.size();
    std::string out = text.substr(0, end);
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out + "\u2026";
}

// Words to lines no wider than `width`; a word wider than that is cut between characters
void wrapParagraph(const pengvin_overlay_t* s, const std::string& para, float scale, float width, std::vector<Line>& out) {
    std::string line;
    size_t i = 0;
    const size_t linesBefore = out.size();  // `out` holds the lines of the paragraphs before too
    auto flush = [&] {
        out.push_back({line, measure(s, line, scale)});
        line.clear();
    };
    while (i <= para.size()) {
        size_t end = para.find(' ', i);
        if (end == std::string::npos) end = para.size();
        const std::string word = para.substr(i, end - i);
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (measure(s, candidate, scale) <= width || (line.empty() && word.empty())) {
            line = candidate;
        } else if (!line.empty() && measure(s, word, scale) <= width) {
            flush();
            line = word;
        } else {
            // Character by character (also how text without spaces, as Chinese, is broken)
            if (!line.empty()) line.push_back(' ');
            const std::vector<size_t> at = codePoints(word);
            for (size_t k = 0; k < at.size(); ++k) {
                const std::string ch = word.substr(at[k], (k + 1 < at.size() ? at[k + 1] : word.size()) - at[k]);
                if (!line.empty() && measure(s, line + ch, scale) > width) flush();
                line += ch;
            }
        }
        i = end + 1;
    }
    if (!line.empty() || out.size() == linesBefore) flush();
}

const Layout& layoutOf(const pengvin_overlay_t* s, const TextBox& t) {
    const float width = t.box.right - t.box.left;
    // About the height of Segoe UI's line, which the mod's boxes are made for
    const float scale = std::clamp(t.sizePx * 1.3f / std::max(g_unitLine, 1.0f), 0.25f, 16.0f);
    std::string key = t.utf8;
    key.push_back('\0');
    const float parts[2] = {scale, t.wrap ? std::round(width) : (t.ellipsis ? std::round(width) : -1.0f)};
    key.append(reinterpret_cast<const char*>(parts), sizeof(parts));
    auto it = g_layouts.find(key);
    if (it != g_layouts.end()) return it->second;

    Layout layout;
    layout.scale = scale;
    float w = 0, h = 0;
    s->measure(s->ctx, PENGVIN_UTF8_LIT("Ag"), scale, &w, &h);
    layout.lineHeight = h;
    size_t start = 0;
    while (start <= t.utf8.size()) {
        size_t end = t.utf8.find('\n', start);
        if (end == std::string::npos) end = t.utf8.size();
        std::string para = t.utf8.substr(start, end - start);
        if (!para.empty() && para.back() == '\r') para.pop_back();
        if (t.wrap && width > 0) {
            wrapParagraph(s, para, scale, width, layout.lines);
        } else {
            float lw = measure(s, para, scale);
            if (t.ellipsis && width > 0 && lw > width) {
                para = ellipsize(s, para, scale, width);
                lw = measure(s, para, scale);
            }
            layout.lines.push_back({para, lw});
        }
        start = end + 1;
    }
    if (g_layouts.size() > 4000) g_layouts.clear();
    return g_layouts.emplace(std::move(key), std::move(layout)).first->second;
}

void drawText(const pengvin_overlay_t* s, const TextBox& t, float sx, float sy) {
    if (!s->text || !s->measure) return;
    const Layout& layout = layoutOf(s, t);
    const float total = layout.lineHeight * static_cast<float>(layout.lines.size());
    const float boxH = t.box.bottom - t.box.top;
    float y = t.box.top;
    if (t.paragraph == 1) y += (boxH - total) * 0.5f;
    else if (t.paragraph == 2) y = t.box.bottom - total;
    const float x = t.align == 1 ? (t.box.left + t.box.right) * 0.5f : t.align == 2 ? t.box.right : t.box.left;
    if (t.clip && s->push_clip) s->push_clip(s->ctx, t.box.left * sx, t.box.top * sy, (t.box.right - t.box.left) * sx, boxH * sy);
    for (const Line& line : layout.lines) {
        if (!line.text.empty()) {
            s->text(s->ctx, x * sx, y * sy, lmap_pv::utf8(line.text), layout.scale, t.color[0], t.color[1], t.color[2], t.color[3], t.align);
        }
        y += layout.lineHeight;
    }
    if (t.clip && s->pop_clip) s->pop_clip(s->ctx);
}

}  // namespace

namespace lmap_pv {

void present(std::shared_ptr<const lmap_d2d::Frame> frame) {
    std::lock_guard<std::mutex> lk(g_frameMtx);
    g_latest = std::move(frame);
}

void dropFrames() {
    {
        std::lock_guard<std::mutex> lk(g_frameMtx);
        g_latest.reset();
    }
    g_dropCanvases.store(true);
}

void drawOverlay(const pengvin_overlay_t* s) {
    if (!s || s->size < sizeof(pengvin_overlay_t)) return;
    setOutputSize(static_cast<int>(s->width), static_cast<int>(s->height));
    signalFrame();
    ++g_frameNo;
    if (g_dropCanvases.exchange(false)) dropAllCanvases(s);
    if (!overlayShown()) return;
    std::shared_ptr<const Frame> frame;
    {
        std::lock_guard<std::mutex> lk(g_frameMtx);
        frame = g_latest;
    }
    if (!frame || frame->width <= 0 || frame->height <= 0) return;

    if (s->measure && g_measuredFor != s->height) {  // PengVIn's font follows the picture's height
        g_measuredFor = s->height;
        float w = 0;
        s->measure(s->ctx, PENGVIN_UTF8_LIT("Ag"), 1.0f, &w, &g_unitLine);
        g_widths.clear();
        g_layouts.clear();
    }
    const float sx = s->width / static_cast<float>(frame->width), sy = s->height / static_cast<float>(frame->height);
    const bool scaled = std::fabs(sx - 1.0f) > 1e-3f || std::fabs(sy - 1.0f) > 1e-3f;
    std::vector<pengvin_mesh_vertex_t> moved;
    int clips = 0;
    for (const Op& op : frame->ops) {
        switch (op.kind) {
            case Op::Kind::Batch: {
                const lmap_d2d::Batch& b = frame->batches[op.index];
                if (!s->draw_mesh || b.indices.empty()) break;
                uint32_t canvas = 0;
                if (b.level && (canvas = canvasFor(s, b.level)) == 0) break;
                const pengvin_mesh_vertex_t* v = b.vertices.data();
                if (scaled) {
                    moved = b.vertices;
                    for (auto& m : moved) {
                        m.x *= sx;
                        m.y *= sy;
                    }
                    v = moved.data();
                }
                s->draw_mesh(s->ctx, canvas, v, b.vertices.size(), b.indices.data(), b.indices.size());
                break;
            }
            case Op::Kind::Text:
                drawText(s, frame->texts[op.index], sx, sy);
                break;
            case Op::Kind::PushClip: {
                const lmap_d2d::Rect& r = frame->clips[op.index];
                if (s->push_clip) {
                    s->push_clip(s->ctx, r.left * sx, r.top * sy, (r.right - r.left) * sx, (r.bottom - r.top) * sy);
                    ++clips;
                }
                break;
            }
            case Op::Kind::PopClip:
                if (clips > 0 && s->pop_clip) {
                    s->pop_clip(s->ctx);
                    --clips;
                }
                break;
        }
    }
    while (clips-- > 0) s->pop_clip(s->ctx);
}

}  // namespace lmap_pv
