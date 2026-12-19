// The mod's fonts and their glyph atlas (text.h).
#include "text.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "pengvin.h"

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

namespace {

namespace fs = std::filesystem;

// ---------------------------------------------------------------- fonts

struct Face {
    std::vector<unsigned char> bytes;  // stb reads the font from here: kept while the face is used
    stbtt_fontinfo info{};
    bool ok = false;
};

// The order code points are looked for in, after Bold or Regular
enum FaceId : uint8_t { kRegular, kBold, kSymbols, kCjk, kFaces };
Face g_faces[kFaces];
bool g_loaded = false;

bool openFace(Face& face, const fs::path& path, int index) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    face.bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    if (face.bytes.empty()) return false;
    const int offset = stbtt_GetFontOffsetForIndex(face.bytes.data(), index);
    face.ok = offset >= 0 && stbtt_InitFont(&face.info, face.bytes.data(), offset) != 0;
    if (!face.ok) face.bytes.clear();
    return face.ok;
}

// Chinese, from the system's fonts: none is shipped with the mod
void findCjkFont() {
    const char* argv[] = {"fc-match", "-f", "%{file}\t%{index}", "sans-serif:lang=zh-cn", nullptr};
    std::string out;
    if (lmap_pv::runProgram(argv, false, &out) && !out.empty()) {
        const size_t tab = out.find('\t');
        const std::string file = out.substr(0, tab);
        const int index = tab == std::string::npos ? 0 : std::atoi(out.c_str() + tab + 1);
        Face& face = g_faces[kCjk];
        if (openFace(face, file, index) && stbtt_FindGlyphIndex(&face.info, 0x4E2D) != 0) {  // 中
            lmap_pv::log(PENGVIN_LOG_INFO, "[LeonidaMap] Chinese text drawn with " + file);
            return;
        }
        face = Face{};
    }
    lmap_pv::log(PENGVIN_LOG_WARN, "[LeonidaMap] no CJK font found (fc-match sans-serif:lang=zh-cn): Chinese text shows as ?");
}

// The face and glyph a code point is drawn with
struct Pick {
    uint8_t face = kFaces;  // kFaces: nothing drawn (control and zero-width characters)
    int glyph = 0;
    int advance = 0;  // font units
};
std::unordered_map<uint32_t, Pick> g_picks;  // code point << 1 | bold
std::unordered_set<char32_t> g_missing;
std::unordered_map<uint64_t, int> g_kerns;  // face, two glyphs -> font units

// Emoji: no shipped font has them, and the system's (Noto Color Emoji, Twemoji) are colour bitmaps stb cannot draw
bool emoji(char32_t cp) { return (cp >= 0x1F300 && cp <= 0x1FAFF) || (cp >= 0x2700 && cp <= 0x27BF); }

bool ignorable(char32_t cp) {
    return cp < 0x20 || (cp >= 0x200B && cp <= 0x200F) || cp == 0x2060 || (cp >= 0xFE00 && cp <= 0xFE0F) || cp == 0xFEFF;
}

const Pick& pick(char32_t cp, bool bold) {
    const uint32_t key = static_cast<uint32_t>(cp) << 1 | (bold ? 1u : 0u);
    auto it = g_picks.find(key);
    if (it != g_picks.end()) return it->second;
    Pick p;
    if (!ignorable(cp)) {
        const uint8_t primary = bold && g_faces[kBold].ok ? kBold : kRegular;
        for (const uint8_t id : {primary, static_cast<uint8_t>(kSymbols), static_cast<uint8_t>(kCjk)}) {
            // The Chinese font is looked for the first time a character needs it: a whole CJK font read, and
            // fc-match run, at every launch for players who never show Chinese, slowed the game's start
            static bool cjkLooked = false;
            if (id == kCjk && !cjkLooked) {
                cjkLooked = true;
                findCjkFont();
            }
            if (!g_faces[id].ok) continue;
            const int glyph = stbtt_FindGlyphIndex(&g_faces[id].info, static_cast<int>(cp));
            if (glyph != 0) {
                p.face = id;
                p.glyph = glyph;
                break;
            }
        }
        if (p.face == kFaces) {
            const bool skipped = emoji(cp);  // nothing rather than ?
            if (g_missing.insert(cp).second) {
                char hex[16];
                std::snprintf(hex, sizeof(hex), "U+%04X", static_cast<unsigned>(cp));
                lmap_pv::log(PENGVIN_LOG_WARN, skipped ? std::string("[LeonidaMap] no emoji font: ") + hex + " not drawn"
                                                       : std::string("[LeonidaMap] no font has ") + hex);
            }
            if (!skipped) {
                p.face = primary;
                p.glyph = stbtt_FindGlyphIndex(&g_faces[primary].info, '?');
            }
        }
        if (p.face != kFaces) {
            int lsb = 0;
            stbtt_GetGlyphHMetrics(&g_faces[p.face].info, p.glyph, &p.advance, &lsb);
        }
    }
    return g_picks.emplace(key, p).first->second;
}

int kern(uint8_t face, int a, int b) {
    const uint64_t key = static_cast<uint64_t>(face) << 32 | static_cast<uint64_t>(a & 0xFFFF) << 16 | static_cast<uint64_t>(b & 0xFFFF);
    auto it = g_kerns.find(key);
    if (it != g_kerns.end()) return it->second;
    const int k = stbtt_GetGlyphKernAdvance(&g_faces[face].info, a, b);
    if (g_kerns.size() > 100000) g_kerns.clear();
    g_kerns.emplace(key, k);
    return k;
}

// Sizes go by quarters of a pixel: what is measured is what is drawn
int quarters(float emPx) { return std::clamp(static_cast<int>(std::lround(emPx * 4)), 1, 0xFFFF); }
float scaleOf(uint8_t face, int q) { return stbtt_ScaleForMappingEmToPixels(&g_faces[face].info, q * 0.25f); }

// Calls glyphAt(pick, pen) for each glyph drawn, the pen in pixels from the start; returns the line's width
template <class F>
float walk(const std::string& utf8, int q, bool bold, F&& glyphAt) {
    float pen = 0;
    const Pick* prev = nullptr;
    for (const wchar_t c : lmap_pv::widen(utf8)) {
        const Pick& p = pick(static_cast<char32_t>(c), bold);
        if (p.face == kFaces) continue;
        const float scale = scaleOf(p.face, q);
        if (prev && prev->face == p.face) pen += scale * static_cast<float>(kern(p.face, prev->glyph, p.glyph));
        glyphAt(p, pen);
        pen += scale * static_cast<float>(p.advance);
        prev = &p;
    }
    return pen;
}

// ---------------------------------------------------------------- the atlas

constexpr uint32_t kAtlas = 1024;
constexpr uint32_t kPad = 1;  // transparent texels between glyphs
constexpr int kPhases = 4;    // glyphs rasterised at quarters of a pixel across: whole pixels drawn, spacing kept

struct Glyph {
    uint16_t x = 0, y = 0, w = 0, h = 0;  // in the atlas
    int16_t xoff = 0, yoff = 0;           // from the pen on the baseline
};
std::unordered_map<uint64_t, Glyph> g_glyphs;  // face, phase, size in quarter pixels, glyph
std::vector<uint8_t> g_atlas;                  // RGBA: white, the coverage in alpha
std::vector<uint8_t> g_bitmap;
uint32_t g_shelfX = 0, g_shelfY = 0, g_shelfH = 0;
uint32_t g_dirtyTop = kAtlas, g_dirtyBottom = 0;  // rows not uploaded yet
uint32_t g_canvas = 0;
bool g_warnedCanvas = false;

void markDirty(uint32_t top, uint32_t bottom) {
    g_dirtyTop = std::min(g_dirtyTop, top);
    g_dirtyBottom = std::max(g_dirtyBottom, bottom);
}

// Every glyph goes, to be rasterised again when next drawn
void clearAtlas() {
    g_glyphs.clear();
    g_atlas.assign(static_cast<size_t>(kAtlas) * kAtlas * 4, 255);
    for (size_t i = 3; i < g_atlas.size(); i += 4) g_atlas[i] = 0;
    g_shelfX = g_shelfY = g_shelfH = 0;
    markDirty(0, kAtlas);
}

bool place(uint32_t w, uint32_t h, Glyph& g) {
    const uint32_t pw = w + kPad, ph = h + kPad;
    if (g_shelfX + pw > kAtlas) {
        g_shelfY += g_shelfH;
        g_shelfX = g_shelfH = 0;
    }
    if (pw > kAtlas || g_shelfY + ph > kAtlas) return false;
    g.x = static_cast<uint16_t>(g_shelfX);
    g.y = static_cast<uint16_t>(g_shelfY);
    g_shelfX += pw;
    g_shelfH = std::max(g_shelfH, ph);
    return true;
}

const Glyph& glyphOf(const Pick& p, int q, int phase, bool& cleared) {
    const uint64_t key = static_cast<uint64_t>(p.face) << 40 | static_cast<uint64_t>(phase) << 32 | static_cast<uint64_t>(q) << 16 |
                         static_cast<uint64_t>(p.glyph & 0xFFFF);
    auto it = g_glyphs.find(key);
    if (it != g_glyphs.end()) return it->second;
    const stbtt_fontinfo& info = g_faces[p.face].info;
    const float scale = scaleOf(p.face, q);
    const float shift = static_cast<float>(phase) / kPhases;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    stbtt_GetGlyphBitmapBoxSubpixel(&info, p.glyph, scale, scale, shift, 0, &x0, &y0, &x1, &y1);
    Glyph g;
    g.xoff = static_cast<int16_t>(x0);
    g.yoff = static_cast<int16_t>(y0);
    const uint32_t w = static_cast<uint32_t>(std::max(0, x1 - x0)), h = static_cast<uint32_t>(std::max(0, y1 - y0));
    if (w > 0 && h > 0) {
        if (g_atlas.empty()) clearAtlas();
        // Placed once: "cleared" may come true from an earlier glyph of the frame, and is no reason to place
        // this one again
        bool placed = place(w, h, g);
        if (!placed) {
            clearAtlas();
            cleared = true;
            placed = place(w, h, g);
        }
        if (!placed) return g_glyphs.emplace(key, g).first->second;  // larger than the atlas: not drawn
        g.w = static_cast<uint16_t>(w);
        g.h = static_cast<uint16_t>(h);
        g_bitmap.assign(static_cast<size_t>(w) * h, 0);
        stbtt_MakeGlyphBitmapSubpixel(&info, g_bitmap.data(), static_cast<int>(w), static_cast<int>(h), static_cast<int>(w), scale, scale,
                                      shift, 0, p.glyph);
        for (uint32_t row = 0; row < h; ++row) {
            uint8_t* dst = &g_atlas[((static_cast<size_t>(g.y) + row) * kAtlas + g.x) * 4 + 3];
            for (uint32_t col = 0; col < w; ++col) dst[col * 4] = g_bitmap[static_cast<size_t>(row) * w + col];
        }
        markDirty(g.y, g.y + h);
    }
    return g_glyphs.emplace(key, g).first->second;
}

void quads(std::vector<pengvin_mesh_vertex_t>& vertices, std::vector<uint32_t>& indices, const std::string& utf8, float x,
           float top, int q, bool bold, const float color[4], bool& cleared) {
    const Face& regular = g_faces[kRegular];
    int ascent = 0, descent = 0, gap = 0;
    stbtt_GetFontVMetrics(&regular.info, &ascent, &descent, &gap);
    const float baseline = std::round(top + scaleOf(kRegular, q) * static_cast<float>(ascent));
    walk(utf8, q, bold, [&](const Pick& p, float pen) {
        // Whole pixels at one texel each: sharp
        float whole = std::floor(x + pen);
        int phase = static_cast<int>(std::lround((x + pen - whole) * kPhases));
        if (phase == kPhases) {
            whole += 1;
            phase = 0;
        }
        const Glyph& g = glyphOf(p, q, phase, cleared);
        if (g.w == 0) return;
        const float gx = whole + g.xoff, gy = baseline + g.yoff;
        const float u0 = g.x / static_cast<float>(kAtlas), v0 = g.y / static_cast<float>(kAtlas);
        const float u1 = (g.x + g.w) / static_cast<float>(kAtlas), v1 = (g.y + g.h) / static_cast<float>(kAtlas);
        const uint32_t base = static_cast<uint32_t>(vertices.size());
        const float c0 = color[0], c1 = color[1], c2 = color[2], c3 = color[3];
        vertices.push_back({gx, gy, u0, v0, c0, c1, c2, c3});
        vertices.push_back({gx + g.w, gy, u1, v0, c0, c1, c2, c3});
        vertices.push_back({gx + g.w, gy + g.h, u1, v1, c0, c1, c2, c3});
        vertices.push_back({gx, gy + g.h, u0, v1, c0, c1, c2, c3});
        for (const uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u}) indices.push_back(base + i);
    });
}

}  // namespace

namespace lmap_pv::text {

bool loadFonts(const fs::path& dir) {
    if (!openFace(g_faces[kRegular], dir / "NotoSans-Regular.ttf", 0)) return false;
    if (!openFace(g_faces[kBold], dir / "NotoSans-Bold.ttf", 0)) log(PENGVIN_LOG_WARN, "[LeonidaMap] NotoSans-Bold.ttf missing");
    if (!openFace(g_faces[kSymbols], dir / "NotoSansSymbols2-Regular.ttf", 0)) log(PENGVIN_LOG_WARN, "[LeonidaMap] NotoSansSymbols2-Regular.ttf missing");
    g_loaded = true;  // the Chinese font later, when a character needs it (pick)
    return true;
}

bool loaded() { return g_loaded; }

float width(const std::string& utf8, float emPx, bool bold) {
    return walk(utf8, quarters(emPx), bold, [](const Pick&, float) {});
}

float lineHeight(float emPx) {
    int ascent = 0, descent = 0, gap = 0;
    stbtt_GetFontVMetrics(&g_faces[kRegular].info, &ascent, &descent, &gap);
    return scaleOf(kRegular, quarters(emPx)) * static_cast<float>(ascent - descent + gap);
}

bool appendLine(std::vector<pengvin_mesh_vertex_t>& vertices, std::vector<uint32_t>& indices, const std::string& utf8,
                float x, float top, float emPx, bool bold, const float color[4]) {
    const size_t firstVertex = vertices.size(), firstIndex = indices.size();
    bool cleared = false;
    quads(vertices, indices, utf8, x, top, quarters(emPx), bold, color, cleared);
    if (cleared) {
        // The atlas filled up during the line: its first glyphs were rasterised before the atlas was emptied
        vertices.resize(firstVertex);
        indices.resize(firstIndex);
        bool again = false;
        quads(vertices, indices, utf8, x, top, quarters(emPx), bold, color, again);
    }
    return cleared;
}

uint32_t atlasCanvas(const pengvin_overlay_t* s) {
    if (g_atlas.empty()) clearAtlas();
    if (!g_canvas) {
        if (!s->canvas_create || !s->canvas_update) return 0;
        g_canvas = s->canvas_create(s->ctx, kAtlas, kAtlas);
        if (!g_canvas) {
            if (!std::exchange(g_warnedCanvas, true)) log(PENGVIN_LOG_WARN, "[LeonidaMap] PengVIn refused the text's canvas");
            return 0;
        }
        markDirty(0, kAtlas);
    }
    if (g_dirtyTop < g_dirtyBottom) {
        const uint32_t stride = kAtlas * 4;
        const uint32_t rows = g_dirtyBottom - g_dirtyTop;
        // Both answer nonzero when done
        const bool done = s->canvas_update_rect && rows < kAtlas
                              ? s->canvas_update_rect(s->ctx, g_canvas, 0, g_dirtyTop, kAtlas, rows, &g_atlas[static_cast<size_t>(g_dirtyTop) * stride],
                                                      static_cast<size_t>(rows) * stride, stride) != 0
                              : s->canvas_update(s->ctx, g_canvas, g_atlas.data(), g_atlas.size(), stride) != 0;
        if (!done) {
            if (!std::exchange(g_warnedCanvas, true)) log(PENGVIN_LOG_WARN, "[LeonidaMap] PengVIn refused the text's glyphs");
            dropAtlas(s);
            return 0;
        }
        g_dirtyTop = kAtlas;
        g_dirtyBottom = 0;
    }
    return g_canvas;
}

void dropAtlas(const pengvin_overlay_t* s) {
    if (g_canvas && s->canvas_destroy) s->canvas_destroy(s->ctx, g_canvas);
    g_canvas = 0;
    markDirty(0, kAtlas);
}

}  // namespace lmap_pv::text
