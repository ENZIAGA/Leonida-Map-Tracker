// Structured exception handling for the two files that read the game's memory under it
// (native_map_cam.cpp, minimap_cam.cpp), included first in them by the build (-include).
//
// `__try { body } __except (filter) { return false; }`, as they write it, becomes
// `if (lmap_seh::Guard g{}; true) return g % [&]() { body }; else { return false; }`: the body runs as a lambda
// under PengVIn's fault guard, and a fault gives the body's type value-initialized (false). libstdc++ names its
// own macros __try too: the standard headers these files use are read first, then the names are taken over.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <deque>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "lmap_seh_api.h"

namespace lmap_seh {

struct Guard {
    template <typename F>
    auto operator%(F&& body) -> decltype(body()) {
        using R = decltype(body());
        struct Env {
            F* body;
            R out;
        } env{&body, R{}};
        runGuarded([](void* p) {
            auto* e = static_cast<Env*>(p);
            e->out = (*e->body)();
        }, &env);
        return env.out;
    }
};
}  // namespace lmap_seh

#undef __try
#undef __except
#define __try if (::lmap_seh::Guard lmap_seh_guard{}; true) return lmap_seh_guard % [&]()
#define __except(filter) ; else
