#pragma once
#include <cstdint>

namespace lmap {

// The one build of the game whose natives, statistics and map camera were checked
inline constexpr uint32_t kKnownGameBuild = 1794606036u;

// 0: ViceHook does not say which build it is
inline bool unsupportedGameBuild(uint32_t build) { return build != 0 && build != kKnownGameBuild; }

}  // namespace lmap
