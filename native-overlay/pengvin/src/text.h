// The mod's text, drawn with its own fonts (stb_truetype) rather than PengVIn's, whose atlas has only ASCII and
// a few symbols: Noto Sans Regular and Bold, Noto Sans Symbols 2 from the mod's folder, then the system's CJK
// font. Glyphs are rasterised into one atlas canvas, white with the coverage in alpha, and drawn as textured
// quads tinted by their vertices' colour. Sizes are em in output pixels.
// loadFonts runs once at startup, before the first overlay frame; everything else on PengVIn's HUD thread.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "pengvin_mod.h"

namespace lmap_pv::text {

// False if Noto Sans Regular is missing: then the text goes through PengVIn's font
bool loadFonts(const std::filesystem::path& dir);
bool loaded();

float width(const std::string& utf8, float emPx, bool bold);
float lineHeight(float emPx);

// One quad per glyph of a line whose top left is (x, top), for draw_mesh with atlasCanvas. True if the atlas
// filled up and was emptied: the quads appended before this call show glyphs that are gone, make them again.
bool appendLine(std::vector<pengvin_mesh_vertex_t>& vertices, std::vector<uint32_t>& indices, const std::string& utf8,
                float x, float top, float emPx, bool bold, const float color[4]);

// The atlas' canvas, made when needed, with the glyphs rasterised since the last call uploaded; 0 if refused
uint32_t atlasCanvas(const pengvin_overlay_t* s);
// The canvas goes (the glyphs stay, uploaded again with the next canvas)
void dropAtlas(const pengvin_overlay_t* s);

}  // namespace lmap_pv::text
