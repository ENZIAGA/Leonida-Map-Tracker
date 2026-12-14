#pragma once
#include "config.h"

namespace lmap {

template <typename Char>
const Char* uiText(UiLanguage language, const Char* en, const Char* zh, const Char* fr) {
    switch (language) {
        case UiLanguage::Zh: return zh;
        case UiLanguage::Fr: return fr;
        default: return en;
    }
}

}  // namespace lmap
