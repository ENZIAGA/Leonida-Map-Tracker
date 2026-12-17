#pragma once
#include <cstdint>

namespace lmap {

// The look of the menu, the cards and the messages follows the icon style chosen (Config::iconStyle).
// The drawing code names its colours as it always did, in one palette; each theme says what they become.
enum class UiLook : int { Neon = 0, Arcade = 1, Stickers = 2 };
constexpr int kUiLooks = 3;

struct ThemeColour { uint32_t from, to[kUiLooks]; };

inline constexpr ThemeColour kThemeColours[] = {
    // panels
    {0x0B101C, {0x0C0A18, 0x20254A, 0xFFFAF0}}, {0x0C1220, {0x0C0A18, 0x20254A, 0xFFFAF0}},
    {0x0A0F1A, {0x0C0A18, 0x20254A, 0xFFFAF0}}, {0x0E1626, {0x0C0A18, 0x20254A, 0xFFFAF0}},
    // lines of a list, under the mouse
    {0x131B2C, {0x151126, 0x2A3060, 0xF6EFE1}}, {0x1C2840, {0x2A1F48, 0x3F4889, 0xFFE9A8}},
    // fields and bars
    {0x161E2F, {0x15112A, 0x363D73, 0xEAE2D2}}, {0x162033, {0x15112A, 0x2A3060, 0xF1E9DA}},
    {0x1B2336, {0x1D1836, 0x363D73, 0xE2D8C5}}, {0x192132, {0x15112A, 0x363D73, 0xEAE2D2}},
    // thin lines and borders
    {0x24314A, {0x3A3360, 0x10132B, 0xDDD2BE}}, {0x2B3850, {0x3A3360, 0x10132B, 0xDDD2BE}},
    {0x2F3F5E, {0x4A4370, 0x5862A8, 0xC9BDA6}}, {0x475A7B, {0x6A5F9C, 0x7680C8, 0xA99F8C}},
    {0x4A5F86, {0x6A5F9C, 0x5862A8, 0xC9BDA6}}, {0x5A6C8C, {0x6A5F9C, 0x7680C8, 0xA99F8C}},
    // texts, from the brightest
    {0xFFFFFF, {0xFFFFFF, 0xFFFFFF, 0x2B2D42}}, {0xEDF5FF, {0xF4EEFF, 0xFFFFFF, 0x2B2D42}},
    {0xE8F1FF, {0xF4EEFF, 0xFFFFFF, 0x2B2D42}}, {0xE8F2FF, {0xF4EEFF, 0xFFFFFF, 0x2B2D42}},
    {0xE8F3FF, {0xF4EEFF, 0xFFFFFF, 0x2B2D42}}, {0xDCE8F8, {0xE4DCF6, 0xE6EAFF, 0x2B2D42}},
    {0xC8D6EA, {0xD5CCEE, 0xD4DAF5, 0x4A4C63}}, {0xB9C8E0, {0xD5CCEE, 0xD4DAF5, 0x4A4C63}},
    {0x9BB0CE, {0xA79FC8, 0xA9B2E0, 0x696775}}, {0x95B2D6, {0xA79FC8, 0xA9B2E0, 0x696775}},
    {0x95A9C8, {0xA79FC8, 0xA9B2E0, 0x696775}}, {0x8FA5C8, {0xA79FC8, 0xA9B2E0, 0x696775}},
    {0x8CA0C2, {0xA79FC8, 0xA9B2E0, 0x696775}}, {0x7D92A8, {0x9189B4, 0xA9B2E0, 0x696775}},
    {0x7C8CA8, {0x9189B4, 0xA9B2E0, 0x696775}}, {0x7084A6, {0x9189B4, 0xA9B2E0, 0x696775}},
    {0x7083A3, {0x9189B4, 0xA9B2E0, 0x696775}}, {0x6E80A0, {0x9189B4, 0xA9B2E0, 0x696775}},
    // accents
    {0x38E8FF, {0x38E8FF, 0x7FD4FF, 0x0B72A2}}, {0x38D9A9, {0x6CF2C8, 0x7EE081, 0x15794E}},
    {0xFF4DA6, {0xFF4DA6, 0xF5C518, 0xDB2E64}}, {0xFFAA3B, {0xFFB84D, 0xFFB347, 0xA85600}},
    {0xFFD166, {0xFFD166, 0xF5C518, 0x8F5200}}, {0xFF5E7E, {0xFF5E7E, 0xFF8A8A, 0xC8283E}},
    {0xFF6B6B, {0xFF6B6B, 0xFF8A8A, 0xC8283E}}, {0xC070FF, {0xC58BFF, 0xC79BFF, 0x7A3DB8}},
};

inline uint32_t themed(UiLook look, uint32_t rgb) {
    for (const auto& c : kThemeColours) if (c.from == rgb) return c.to[static_cast<int>(look)];
    return rgb;
}

inline float brightness(uint32_t rgb) {
    return (0.2126f * ((rgb >> 16) & 0xFF) + 0.7152f * ((rgb >> 8) & 0xFF) + 0.0722f * (rgb & 0xFF)) / 255.0f;
}

// A family's own colour used for a text: darker on the light panel, lighter on the dark ones, or it
// could not be read
inline uint32_t inkOn(UiLook look, uint32_t rgb) {
    rgb = themed(look, rgb);
    const bool paper = look == UiLook::Stickers;
    for (int i = 0; i < 20 && (paper ? brightness(rgb) > 0.36f : brightness(rgb) < 0.50f); ++i) {
        uint32_t out = 0;
        for (int shift : {16, 8, 0}) {
            const uint32_t v = (rgb >> shift) & 0xFF;
            out |= (paper ? v * 9 / 10 : v + (255 - v) / 10) << shift;
        }
        rgb = out;
    }
    return rgb;
}

// The text of a button, chosen or not
inline uint32_t buttonInk(UiLook look, bool active) {
    if (look == UiLook::Arcade) return active ? 0x10132B : 0xFFFFFF;
    if (look == UiLook::Stickers) return active ? 0xFFFFFF : 0x2B2D42;
    return active ? 0xFFFFFF : 0xD5CCEE;
}

}  // namespace lmap
