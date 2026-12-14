#include <winsock2.h>
#include <ws2tcpip.h>
#include "game_sync.h"
#include <algorithm>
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

void GameSyncResolver::resolve(const GameItemMap& map, const std::vector<uint32_t>& foundHashes,
                               std::vector<std::string>& outKeys) {
    for (uint32_t hash : foundHashes) {
        const GameItem* item = map.find(hash);
        if (!item) continue;
        if (item->kind == 'p' || item->kind == 'n') continue;  // need a position, handled apart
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

bool parseProgressUpdate(const char* text, uint32_t& outHash) {
    if (!text || !std::strstr(text, "\"type\":\"progress_update\"")) return false;
    static const char kField[] = "\"item_hash\":\"0x";
    const char* p = std::strstr(text, kField);
    if (!p) return false;
    p += sizeof(kField) - 1;
    char* end = nullptr;
    const unsigned long long value = std::strtoull(p, &end, 16);
    if (end == p || *end != '"') return false;
    outHash = static_cast<uint32_t>(value & 0xFFFFFFFFull);
    return true;
}

bool GameFeedSocket::open() {
    if (isOpen()) return true;
    if (!m_wsaStarted) {
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
        m_wsaStarted = true;
    }
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return false;

    // The start-up announcement is a burst of several hundred datagrams.
    int bufferBytes = 1 << 20;
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&bufferBytes), sizeof(bufferBytes));
    u_long nonBlocking = 1;
    ioctlsocket(s, FIONBIO, &nonBlocking);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8766);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(s, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) != 0) {
        closesocket(s);
        return false;
    }
    m_socket = static_cast<uintptr_t>(s);
    return true;
}

void GameFeedSocket::close() {
    if (isOpen()) {
        closesocket(static_cast<SOCKET>(m_socket));
        m_socket = ~static_cast<uintptr_t>(0);
    }
    // Winsock stays initialised: close() can run while the plugin unloads.
}

int GameFeedSocket::drain(std::vector<uint32_t>& outHashes, std::vector<std::string>* outTexts) {
    if (!isOpen()) return 0;
    int read = 0;
    char buf[2048];
    // Bounded per call so a flood cannot stall a frame.
    for (int i = 0; i < 512; ++i) {
        const int n = recv(static_cast<SOCKET>(m_socket), buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        buf[n] = '\0';
        uint32_t hash = 0;
        if (parseProgressUpdate(buf, hash)) {
            outHashes.push_back(hash);
            if (outTexts) outTexts->emplace_back(buf, static_cast<size_t>(n));
            ++read;
        }
    }
    return read;
}

}  // namespace lmap
