#pragma once
// A text of the mod's own on a blip: what the game's card shows when its map selector is on the blip.
// MAP::_BLIP_SET_TEXT (0x6D506409F43F5177, build 1794606036) takes the blip and a text object: at +0x18 a
// provider whose fourth method gives the C string, which the game copies during the call. Found and proven
// in play by MP Framework's player blips (github.com/MP-Framework/Multiplayer-Framework, mods/sixm).
// The game reads '~' and '<' as markup, so a name goes through blipTextFor first.

#include <cstddef>
#include <cstdint>
#include <string>

namespace lmap {

constexpr uint64_t ID_BLIP_SET_TEXT = 0x6D506409F43F5177ull;
constexpr size_t kBlipTextMaxChars = 48;

// A marker's name (UTF-8) as a blip's text: no control characters, no markup, at most kBlipTextMaxChars
// characters, no spaces at the ends. Empty when nothing is left: the blip keeps the text of its key.
inline std::string blipTextFor(const std::string& name) {
    std::string out;
    size_t chars = 0;
    for (size_t i = 0; i < name.size() && chars < kBlipTextMaxChars;) {
        const unsigned char c = static_cast<unsigned char>(name[i]);
        size_t len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 0;
        if (len == 0 || i + len > name.size()) {  // not UTF-8: left out
            ++i;
            continue;
        }
        bool whole = true;
        for (size_t k = 1; k < len; ++k) whole = whole && (static_cast<unsigned char>(name[i + k]) >> 6) == 0x2;
        if (!whole) {
            ++i;
            continue;
        }
        if (len == 1 && (c < 0x20 || c == 0x7F || c == '~' || c == '<' || c == '>')) {
            if (c == '\t' || c == '\n' || c == '\r') {  // a break in the name: one space
                if (!out.empty() && out.back() != ' ') {
                    out += ' ';
                    ++chars;
                }
            }
            ++i;
            continue;
        }
        out.append(name, i, len);
        ++chars;
        i += len;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    const size_t first = out.find_first_not_of(' ');
    return first == std::string::npos ? std::string() : out.substr(first);
}

// The text object the game reads. It lives for the call only: the game copies the words.
class BlipText {
public:
    explicit BlipText(const std::string& words) : provider_{methods_, words.c_str()} {
        methods_[3] = reinterpret_cast<const void*>(&BlipText::provided);
        object_[3] = reinterpret_cast<uint64_t>(&provider_);
    }
    BlipText(const BlipText&) = delete;
    BlipText& operator=(const BlipText&) = delete;
    uint64_t object() { return reinterpret_cast<uint64_t>(object_); }
    // What the game gets back from the provider's fourth method, for the tests
    const char* provide() const { return provided(&provider_, 0); }

private:
    struct Provider {
        const void* const* methods;
        const char* text;
    };
    // Called by the game, in its own calling convention
#if defined(_WIN32)
    static const char* provided(const Provider* self, uint64_t) { return self->text; }
#else
    __attribute__((ms_abi)) static const char* provided(const Provider* self, uint64_t) { return self->text; }
#endif
    const void* methods_[4] = {nullptr, nullptr, nullptr, nullptr};
    Provider provider_;
    alignas(16) uint64_t object_[4] = {0, 0, 0, 0};
};

}  // namespace lmap
