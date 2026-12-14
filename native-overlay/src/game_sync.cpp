#include "game_sync.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

namespace lmap {

bool GameItemMap::load(const std::filesystem::path& path) {
    m_items.clear();
    m_byHash.clear();
    m_sets.clear();
    m_pools.clear();
    m_poolItems.clear();
    std::ifstream f(path);
    if (!f.is_open()) return false;
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream in(line);
        std::string hashHex, kind, key;
        if (!(in >> hashHex >> kind >> key)) continue;
        if (hashHex == "=") {  // "= <set name> <progress key>"
            m_sets[kind].progressKeys.push_back(key);
            continue;
        }
        if (hashHex == "@") {  // "@ <pool name> <progress key>"
            m_pools[kind].push_back(key);
            continue;
        }
        if (hashHex.size() != 8 || kind.size() != 1) continue;
        char* end = nullptr;
        const unsigned long hash = std::strtoul(hashHex.c_str(), &end, 16);
        if (end == nullptr || *end != '\0') continue;
        GameItem item;
        item.hash = static_cast<uint32_t>(hash);
        item.kind = kind[0];
        item.progressKey = key;
        if (m_byHash.emplace(item.hash, m_items.size()).second) {
            if (item.kind == 's') m_sets[item.progressKey].memberCount++;
            if (isPoolKind(item.kind)) m_poolItems[item.progressKey]++;
            m_items.push_back(std::move(item));
        }
    }
    return !m_items.empty();
}

void MinimapIconRules::defaultLabels() {
    m_labelFixed.clear();
    m_labelFixed['k'] = 0;            // weapon kits: the game's text uses the kit id as key
    m_labelFixed['*'] = 0x33E2E9FDu;  // "Pick-up"
}

uint32_t MinimapIconRules::labelFor(char kind, uint32_t itemHash) const {
    auto it = kind != 0 ? m_labelFixed.find(kind) : m_labelFixed.end();
    if (it == m_labelFixed.end()) it = m_labelFixed.find('*');
    if (it == m_labelFixed.end()) return 0;
    if (it->second != 0) return it->second;
    if (itemHash != 0) return itemHash;
    auto any = m_labelFixed.find('*');
    return any != m_labelFixed.end() ? any->second : 0;
}

bool MinimapIconRules::load(const std::filesystem::path& path) {
    m_rules.clear();
    defaultLabels();
    std::ifstream f(path);
    if (!f.is_open()) return false;
    std::string line;
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        if (line.rfind("label ", 0) == 0) {
            std::string word, kind, value;
            in >> word >> kind >> value;
            if (kind.size() == 1 && value == "item") {
                m_labelFixed[kind[0]] = 0;
            } else if (kind.size() == 1 && value.rfind("0x", 0) == 0) {
                m_labelFixed[kind[0]] = static_cast<uint32_t>(std::strtoul(value.c_str(), nullptr, 16));
            }
            continue;
        }
        MinimapIconRule rule;
        if (!(in >> rule.style >> rule.sprite)) continue;
        std::getline(in >> std::ws, rule.name);
        if (rule.name.empty()) continue;
        if (rule.sprite == "-") rule.sprite.clear();
        rule.styleHash = joaat(rule.style);
        rule.spriteHash = rule.sprite.empty() ? 0u : joaat(rule.sprite);
        m_rules.push_back(std::move(rule));
    }
    return !m_rules.empty();
}

void MinimapIconRules::loadDefaults() {
    m_rules.clear();
    defaultLabels();
    MinimapIconRule weapon;
    weapon.name = "Unique Weapon Variant";
    weapon.style = "blip_style_pickup_weapon";
    weapon.sprite = "blip_weapon_pistol";
    weapon.styleHash = joaat(weapon.style);
    weapon.spriteHash = joaat(weapon.sprite);
    m_rules.push_back(weapon);
}

const MinimapIconRule* MinimapIconRules::match(const std::string& category, const std::string& group) const {
    for (const auto& rule : m_rules) {
        if (rule.name == category) return &rule;
    }
    for (const auto& rule : m_rules) {
        if (rule.name == group) return &rule;
    }
    return nullptr;
}

bool parseStatProbeLine(const std::string& line, StatProbeEntry& out) {
    std::istringstream in(line);
    std::string label, type, base, qual;
    if (!(in >> label >> type >> base >> qual) || label.empty() || label[0] == '#') return false;
    if (type != "int" && type != "bool") return false;
    auto hex = [](const std::string& text, uint32_t& value) {
        if (text.size() < 3 || text.rfind("0x", 0) != 0) return false;
        char* end = nullptr;
        const unsigned long v = std::strtoul(text.c_str() + 2, &end, 16);
        if (end == nullptr || *end != '\0') return false;
        value = static_cast<uint32_t>(v);
        return true;
    };
    StatProbeEntry e;
    e.label = label;
    e.isBool = type == "bool";
    if (!hex(base, e.base) || !hex(qual, e.qualifier)) return false;
    out = e;
    return true;
}

std::string statProbeGroup(const std::string& label) {
    const size_t dot = label.rfind('.');
    if (dot == std::string::npos || label.size() - dot - 1 != 8) return label;
    for (size_t i = dot + 1; i < label.size(); ++i) {
        if (!std::isxdigit(static_cast<unsigned char>(label[i]))) return label;
    }
    return label.substr(0, dot);
}

void LearnedItems::load(const std::filesystem::path& path) {
    m_path = path;
    m_keys.clear();
    std::ifstream f(path);
    std::string line;
    while (f.is_open() && std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        std::string hashHex, key;
        if (!(in >> hashHex >> key) || hashHex.size() != 8) continue;
        char* end = nullptr;
        const unsigned long hash = std::strtoul(hashHex.c_str(), &end, 16);
        if (end == nullptr || *end != '\0') continue;
        m_keys.emplace(static_cast<uint32_t>(hash), key);
    }
}

const std::string* LearnedItems::find(uint32_t hash) const {
    auto it = m_keys.find(hash);
    return it == m_keys.end() ? nullptr : &it->second;
}

bool LearnedItems::add(uint32_t hash, const std::string& key) {
    if (key.empty() || !m_keys.emplace(hash, key).second) return false;
    if (m_path.empty()) return true;
    std::error_code ec;
    const bool fresh = !std::filesystem::exists(m_path, ec);
    std::ofstream f(m_path, std::ios::app);
    if (!f.is_open()) return true;
    if (fresh) {
        f << "# Learnt by LeonidaNativeMap: game id of a collectible matched by position -> its map marker.\n"
             "# A wrong line can be deleted; the pair is learnt again at the next pickup of that item.\n";
    }
    char hex[9];
    std::snprintf(hex, sizeof(hex), "%08X", hash);
    f << hex << ' ' << key << '\n';
    return true;
}

void GameSyncResolver::completePool(const GameItemMap& map, const std::string& pool,
                                    std::vector<std::string>& outKeys) {
    if (std::find(m_completedPools.begin(), m_completedPools.end(), pool) != m_completedPools.end()) return;
    const auto* keys = map.pool(pool);
    if (!keys) return;
    m_completedPools.push_back(pool);
    outKeys.insert(outKeys.end(), keys->begin(), keys->end());
}

void GameSyncResolver::resolve(const GameItemMap& map, const std::vector<uint32_t>& foundHashes,
                               std::vector<std::string>& outKeys, const LearnedItems* learned) {
    for (uint32_t hash : foundHashes) {
        const GameItem* item = map.find(hash);
        if (!item) continue;
        if (item->kind == 'n') {  // only ever reported once the whole category is found
            completePool(map, item->progressKey, outKeys);
            continue;
        }
        if (isPoolKind(item->kind)) {
            const auto* pool = map.pool(item->progressKey);
            const std::string* key = learned ? learned->find(hash) : nullptr;
            if (key && pool && std::find(pool->begin(), pool->end(), *key) != pool->end()) {
                outKeys.push_back(*key);
            }
            auto& seen = m_seenPoolItems[item->progressKey];
            if (std::find(seen.begin(), seen.end(), hash) != seen.end()) continue;
            seen.push_back(hash);
            const size_t count = map.poolItemCount(item->progressKey);
            if (pool && count == pool->size() && seen.size() == count) completePool(map, item->progressKey, outKeys);
            continue;
        }
        if (item->kind != 's') {
            outKeys.push_back(item->progressKey);
            continue;
        }
        auto setIt = map.sets().find(item->progressKey);
        if (setIt == map.sets().end() || setIt->second.memberCount == 0) continue;
        auto& seen = m_seenMembers[item->progressKey];
        if (std::find(seen.begin(), seen.end(), hash) != seen.end()) continue;
        seen.push_back(hash);
        if (seen.size() == setIt->second.memberCount) {
            outKeys.insert(outKeys.end(), setIt->second.progressKeys.begin(), setIt->second.progressKeys.end());
        }
    }
}

const GameItem* GameItemMap::find(uint32_t hash) const {
    auto it = m_byHash.find(hash);
    return it == m_byHash.end() ? nullptr : &m_items[it->second];
}

}  // namespace lmap
