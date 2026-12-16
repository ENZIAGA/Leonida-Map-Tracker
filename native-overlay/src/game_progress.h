#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace lmap {

// The game's own 100% checklist: the stat "totalprogressmade" keeps the share done of each line, in percent.
// Lines, goals, weights and qualifiers as listed by SumoNoir Achievements,
// Copyright (c) 2026 SumoNoir (github.com/Sumo1433), MIT License.
constexpr uint32_t kStatTotalProgress = 0xD3526971u;

enum class ProgressUnit { Count, Dollars, Percent };

struct ProgressLine {
    int group;             // 0 story and tasks, 1 exploration and activities, 2 discovery
    const char* textKey;
    int goal;
    int weight;            // share of the 100%
    uint32_t qualifier;
    ProgressUnit unit;
    // One marker stands for one unit of the game's count: both can be set side by side
    bool comparable;
    std::vector<int> categories;  // MapGenie category ids, empty: nothing on the map
};

constexpr int kProgressGroups = 3;
constexpr size_t kProgressLines = 35;

inline const std::array<ProgressLine, kProgressLines>& progressLines() {
    using U = ProgressUnit;
    static const std::array<ProgressLine, kProgressLines> lines = {{
        {0, "progress.story", 0, 50, 0xAE6E9C22u, U::Percent, false, {}},
        {0, "progress.tasks", 101, 6, 0x9CF7E52Du, U::Count, false, {}},
        {0, "progress.gangs", 39, 3, 0x336165A1u, U::Count, true, {29133, 29134, 29135, 29136, 29137, 29138, 29139, 29140, 29141}},
        {0, "progress.banks", 22, 2, 0xFF8E60ABu, U::Count, true, {29022, 29023}},
        {0, "progress.payday", 7, 2, 0x394A10CCu, U::Count, true, {29024}},
        {0, "progress.smash", 34, 2, 0x03DB1CA3u, U::Count, true, {29025, 29026, 29027}},
        {0, "progress.stickups", 50, 2, 0x9FD5C77Fu, U::Count, false, {29051, 29052, 29054}},
        {0, "progress.drugs", 100000, 2, 0x986F9D9Bu, U::Dollars, false, {}},
        {0, "progress.jewelry", 100000, 2, 0x830D57D1u, U::Dollars, false, {}},
        {0, "progress.bills", 250000, 2, 0xF2100F6Eu, U::Dollars, false, {}},
        {0, "progress.vaults", 8, 2, 0x7AEE1FA5u, U::Count, false, {}},
        {0, "progress.vehicles_sold", 200000, 2, 0x45D2D4C4u, U::Dollars, false, {}},
        {1, "progress.kenton", 5, 1, 0x064B814Au, U::Count, false, {29149}},
        {1, "progress.cards", 15, 1, 0x09055145u, U::Count, false,
         {29167, 29168, 29169, 29170, 29171, 29172, 29173, 29174, 29175, 29176, 29177, 29178, 29112, 29113, 29114, 29179, 29180, 29181}},
        {1, "progress.waink", 100, 1, 0x3854E2D1u, U::Count, true, {29065, 29066, 29067, 29152, 29153}},
        {1, "progress.underwater", 33, 1, 0x3C1FF692u, U::Count, true, {29150}},
        {1, "progress.reading", 30, 1, 0xA224761Eu, U::Count, false, {29120}},
        {1, "progress.meditation", 15, 1, 0xE07DDDC2u, U::Count, true, {29196}},
        {1, "progress.flamingos", 100, 1, 0x66D7B9DDu, U::Count, true, {29182}},
        {1, "progress.playlists", 2, 1, 0x69ED6ABBu, U::Count, false, {29143}},
        {1, "progress.styles", 70, 1, 0x8B41AF94u, U::Count, false, {}},
        {1, "progress.races", 30, 1, 0xD70BB3FCu, U::Count, false, {29086, 29087, 29088, 29089, 29090, 29091}},
        {1, "progress.race_golds", 10, 1, 0x785B43AAu, U::Count, false, {29085}},
        {1, "progress.range_golds", 42, 1, 0x3568F5FEu, U::Count, false, {29017}},
        {1, "progress.video_games", 4, 1, 0xE92206E3u, U::Count, false, {29028}},
        {1, "progress.pool", 5, 1, 0xDA956BABu, U::Count, false, {29061}},
        {1, "progress.minigolf", 2, 1, 0xEF2D00A2u, U::Count, true, {29015}},
        {1, "progress.hoops", 90, 1, 0x57682BABu, U::Count, true, {29011}},
        {1, "progress.drones", 42, 1, 0xED95C41Du, U::Count, true, {29142}},
        {1, "progress.stunts", 300, 1, 0x0A1A8FE7u, U::Count, true, {29019, 29057, 29059, 29060}},
        {1, "progress.challenges", 70, 1, 0xA1A4B648u, U::Count, false, {}},
        {1, "progress.bret", 15, 1, 0xA49F352Bu, U::Count, false, {}},
        {2, "progress.vehicles_scanned", 200, 1, 0x7FDAF325u, U::Count, false, {}},
        {2, "progress.weapons", 50, 1, 0x7F85CC27u, U::Count, false, {}},
        {2, "progress.animals", 100, 1, 0xE759C3F0u, U::Count, false, {}},
    }};
    return lines;
}

// What the game last answered, in percent; -1: no answer.
struct GameProgress {
    float total = -1.0f;
    std::array<float, kProgressLines> share;
    GameProgress() { share.fill(-1.0f); }
    bool known() const { return total >= 0.0f; }
};

// The share in an answer of the game, -1 when it cannot be one.
inline float checkedShare(bool answered, float value) {
    if (!answered || !std::isfinite(value) || value < 0.0f || value > 100.5f) return -1.0f;
    return value > 100.0f ? 100.0f : value;
}

// How many units of the goal a share stands for; -1 when unknown.
inline int progressCount(const ProgressLine& line, float share) {
    if (share < 0.0f) return -1;
    return static_cast<int>(std::lround(static_cast<double>(line.goal) * share / 100.0));
}

// Share done of a whole group, its lines weighted as the game does; -1 when no line is known.
inline float groupShare(const GameProgress& p, int group) {
    const auto& lines = progressLines();
    double done = 0.0, weight = 0.0;
    bool any = false;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].group != group) continue;
        weight += lines[i].weight;
        if (p.share[i] < 0.0f) continue;
        done += lines[i].weight * p.share[i] / 100.0;
        any = true;
    }
    return any ? static_cast<float>(100.0 * done / weight) : -1.0f;
}

// "110 290": digits grouped with a thin no-break space, or a comma in English
inline std::wstring groupedNumber(int n, bool comma) {
    std::wstring s = std::to_wstring(n);
    for (int at = static_cast<int>(s.size()) - 3; at > 0; at -= 3) s.insert(static_cast<size_t>(at), 1, comma ? L',' : L'\x202F');
    return s;
}

}  // namespace lmap
