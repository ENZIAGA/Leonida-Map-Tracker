// A frame as the overlay window's device context records it, in output pixels, and the pictures it uses.
// Recorded on the overlay thread, drawn on PengVIn's HUD thread (frame.cpp): nothing in it changes once presented.
#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "pengvin_mod.h"

namespace lmap_d2d {

// One size of a picture, ready for a PengVIn canvas: at most 2048 pixels a side, the colour of the nearest
// visible pixel under transparent ones (so that bilinear sampling of straight alpha leaves no dark fringe).
// Under the picture, a transparent row then two white ones: plain shapes drawn between pictures sample the
// white, and so go in the same mesh as the pictures.
struct Level {
    static constexpr uint32_t kExtraRows = 3;

    uint32_t width = 0, height = 0;  // the canvas
    uint32_t imageHeight = 0;        // the picture's rows, at the top
    std::vector<uint8_t> rgba;

    float imageV(float v) const { return v * static_cast<float>(imageHeight) / static_cast<float>(height); }
    float whiteU() const { return 0.5f / static_cast<float>(width); }
    float whiteV() const { return static_cast<float>(imageHeight + 2) / static_cast<float>(height); }
};

struct Image {
    static constexpr uint32_t kMaxSide = 2048;  // PengVIn's largest canvas

    uint32_t width = 0, height = 0;
    // Straight alpha, top row first; moved into level 0 when that is made
    mutable std::vector<uint8_t> rgba;

    // Level 0 is the picture (shrunk to kMaxSide), each next one half the size. Made when first asked for.
    std::shared_ptr<const Level> level(int index) const;
    int levelCount() const;

private:
    mutable std::mutex m_mtx;
    mutable std::vector<std::shared_ptr<const Level>> m_levels;
};

// Triangles drawn with one picture (none: plain colour)
struct Batch {
    std::shared_ptr<const Level> level;
    std::vector<pengvin_mesh_vertex_t> vertices;
    std::vector<uint32_t> indices;
};

struct Rect {
    float left = 0, top = 0, right = 0, bottom = 0;
};

// Laid out when drawn, with the mod's fonts (text.h), or PengVIn's font and its measures if they are missing
struct TextBox {
    std::string utf8;
    Rect box;          // pixels
    float sizePx = 12;  // the font's em, in pixels
    int align = 0;      // 0 leading, 1 centre, 2 trailing
    int paragraph = 0;  // 0 top, 1 centre, 2 bottom
    bool wrap = true;
    bool ellipsis = false;
    bool clip = false;
    bool bold = false;  // semibold and heavier
    float color[4] = {1, 1, 1, 1};  // straight alpha
};

struct Op {
    enum class Kind : uint8_t { Batch, Text, PushClip, PopClip };
    Kind kind;
    uint32_t index;  // into batches, texts or clips
};

struct Frame {
    int width = 0, height = 0;  // pixels it was drawn for
    std::vector<Batch> batches;
    std::vector<TextBox> texts;
    std::vector<Rect> clips;
    std::vector<Op> ops;
};

}  // namespace lmap_d2d
