// The fault guard behind lmap_seh.h's __try, implemented with PengVIn's run_guarded (../src/win32.cpp)
#pragma once

namespace lmap_seh {
// Runs fn(arg); false when it faulted
bool runGuarded(void (*fn)(void*), void* arg);
}  // namespace lmap_seh
