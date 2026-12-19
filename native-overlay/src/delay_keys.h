#pragma once
#include <windows.h>
#include <string>
#include <string_view>

namespace lmap {

// The two keys that tune a delay are the two to the right of P, wherever the keyboard puts its letters:
// '[' and ']' on a QWERTY keyboard, '^' and '$' on a French AZERTY one (where the virtual keys of '[' and
// ']' are ')' and '^', far from each other, and '[' itself needs AltGr). The texts name them '[' and ']':
// they are shown with the names the player's keyboard gives them.
struct DelayKeys {
    UINT minus = VK_OEM_4, plus = VK_OEM_6;
    bool standard() const { return minus == VK_OEM_4 && plus == VK_OEM_6; }
    bool has(UINT vk) const { return vk == minus || vk == plus; }
};

// From the virtual keys the keyboard layout gives for the two places. A layout that does not say (none, or
// a stand-in for Windows that answers with the place itself) keeps '[' and ']'
inline DelayKeys delayKeysFrom(UINT atLeft, UINT atRight) {
    if (atLeft < 0x30 || atRight < 0x30 || atLeft > 0xFE || atRight > 0xFE || atLeft == atRight) return {};
    return {atLeft, atRight};
}

inline DelayKeys delayKeys() {
    constexpr UINT kScanToKey = 1;  // MAPVK_VSC_TO_VK
    return delayKeysFrom(MapVirtualKeyW(0x1A, kScanToKey), MapVirtualKeyW(0x1B, kScanToKey));
}

// The character a key types alone ('^' for a dead key too); empty when it types none
inline std::wstring delayKeyName(UINT vk) {
    constexpr UINT kKeyToChar = 2;  // MAPVK_VK_TO_CHAR
    const UINT ch = MapVirtualKeyW(vk, kKeyToChar) & 0xFFFF;
    return ch > 0x20 && ch != 0x7F ? std::wstring(1, static_cast<wchar_t>(ch)) : std::wstring();
}

// A text that names the keys '[' and ']', with other names for them. The brackets that only frame something
// stay: "[%ls]" around a key's name, and the outer pair of "[[/]]". forFormat: the text goes through
// swprintf afterwards, a '%' in a name must stay one.
inline std::wstring withDelayKeyNames(std::wstring_view text, std::wstring minus, std::wstring plus, bool forFormat) {
    if (minus.empty() || plus.empty()) return std::wstring(text);
    if (forFormat) {
        for (std::wstring* name : {&minus, &plus}) {
            for (size_t at = name->find(L'%'); at != std::wstring::npos; at = name->find(L'%', at + 2)) name->insert(at, 1, L'%');
        }
    }
    std::wstring out;
    out.reserve(text.size() + 8);
    for (size_t i = 0; i < text.size(); ++i) {
        const wchar_t c = text[i];
        const wchar_t next = i + 1 < text.size() ? text[i + 1] : L'\0';
        if (c == L'[' && next != L'%' && next != L'[') {
            out += minus;
        } else if (c == L']' && !(i >= 1 && text[i - 1] == L']') && !(i >= 3 && text.substr(i - 3, 3) == L"%ls")) {
            out += plus;
        } else {
            out += c;
        }
    }
    return out;
}

inline std::wstring showDelayKeys(const std::wstring& text, bool forFormat = false) {
    const DelayKeys keys = delayKeys();
    if (keys.standard()) return text;
    return withDelayKeyNames(text, delayKeyName(keys.minus), delayKeyName(keys.plus), forFormat);
}

}  // namespace lmap
