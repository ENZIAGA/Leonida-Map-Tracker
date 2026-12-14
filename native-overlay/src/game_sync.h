#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace lmap {

// Game collectible hash -> progress key of the matching map marker (data/game_items.txt,
// built by scripts/build_game_item_map.py).
struct GameItem {
    uint32_t hash = 0;
    // 'c' collectible (the game can be asked), 'w' item only learnt from the UDP feed or a save,
    // 'g' gang location (the game can be asked through its "cleared" stat),
    // 'k' weapon kit (the game can be asked through the characters' inventories),
    // 's' member of a set (the game can be asked; progressKey holds the set name),
    // 'p' item matched by position (the game can be asked; progressKey holds the pool name)
    char kind = 'c';
    std::string progressKey;
};

// Items the game only numbers: their markers are ticked together once every member is found.
struct GameItemSet {
    size_t memberCount = 0;
    std::vector<std::string> progressKeys;
};

class GameItemMap {
public:
    bool load(const std::filesystem::path& path);
    const GameItem* find(uint32_t hash) const;
    const std::vector<GameItem>& items() const { return m_items; }
    const std::unordered_map<std::string, GameItemSet>& sets() const { return m_sets; }
    // Markers a 'p' item of that pool can be: the nearest uncollected one around the player is ticked.
    const std::vector<std::string>* pool(const std::string& name) const {
        auto it = m_pools.find(name);
        return it == m_pools.end() ? nullptr : &it->second;
    }

private:
    std::vector<GameItem> m_items;
    std::unordered_map<std::string, GameItemSet> m_sets;
    std::unordered_map<std::string, std::vector<std::string>> m_pools;
    std::unordered_map<uint32_t, size_t> m_byHash;
};

// Extracts the item hash of an auto_tracker "progress_update" datagram; false for anything else.
bool parseProgressUpdate(const char* text, uint32_t& outHash);

// Turns hashes the game reports as found into progress keys: one key per plain item, and the
// keys of a set once all its members have been seen. Remembers set members across calls.
class GameSyncResolver {
public:
    void resolve(const GameItemMap& map, const std::vector<uint32_t>& foundHashes,
                 std::vector<std::string>& outKeys);

private:
    std::unordered_map<std::string, std::vector<uint32_t>> m_seenMembers;
};

// Non-blocking UDP socket on 127.0.0.1:8766, where the third-party auto_tracker plugin
// announces the items the game reports as found. Receive-only.
class GameFeedSocket {
public:
    bool open();
    void close();
    bool isOpen() const { return m_socket != ~static_cast<uintptr_t>(0); }
    // Appends the hashes of every queued progress_update; returns how many were read.
    // With outTexts, also appends the raw datagram of each one (same order as the hashes).
    int drain(std::vector<uint32_t>& outHashes, std::vector<std::string>* outTexts = nullptr);

private:
    uintptr_t m_socket = ~static_cast<uintptr_t>(0);
    bool m_wsaStarted = false;
};

}  // namespace lmap
