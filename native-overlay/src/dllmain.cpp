#include <windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include "game_sync.h"
#include "overlay_window.h"
#include "shared_state.h"
#include "ui_language.h"
#include "vicehook_dyn.h"

namespace {

HMODULE g_module = nullptr;
lmap::SharedBridge g_bridge;
lmap::OverlayWindow g_overlay;
std::atomic<bool> g_registered{false};

std::filesystem::path resolvePluginDataDir(HMODULE mod) {
    wchar_t pathBuf[MAX_PATH * 2] = {};
    DWORD len = GetModuleFileNameW(mod, pathBuf, static_cast<DWORD>(std::size(pathBuf)));
    std::filesystem::path modPath = (len > 0) ? std::filesystem::path(pathBuf) : std::filesystem::current_path();
    // Share the LeonidaMap data/icons/progress folder beside the .asi!
    return modPath.parent_path() / "LeonidaMap";
}

void onViceHookKey(DWORD key, WORD /*repeats*/, BYTE /*scanCode*/, BOOL /*isExtended*/,
                   BOOL /*isWithAlt*/, BOOL wasDownBefore, BOOL isUpNow) {
    if (isUpNow || wasDownBefore) return;
    const auto& cfg = g_overlay.config();
    if (cfg.menuKey != 0 && key == cfg.menuKey) {
        g_bridge.toggleMenuRequested.store(true, std::memory_order_release);
    } else if (cfg.overlayToggleKey != 0 && key == cfg.overlayToggleKey) {
        g_bridge.toggleOverlayRequested.store(true, std::memory_order_release);
    } else if (g_bridge.nativeMapOpen.load(std::memory_order_relaxed) &&
               !g_bridge.menuOpen.load(std::memory_order_relaxed)) {
        if (cfg.quickCollectKey != 0 && key == cfg.quickCollectKey) {
            g_bridge.quickCollectRequested.store(true, std::memory_order_release);
        } else if (cfg.quickTeleportKey != 0 && key == cfg.quickTeleportKey) {
            g_bridge.quickTeleportRequested.store(true, std::memory_order_release);
        } else if (key == VK_TAB) {
            g_bridge.quickSourceRequested.store(true, std::memory_order_release);
        } else if (key == VK_OEM_4) {
            g_bridge.syncDelayNudge.fetch_sub(1, std::memory_order_relaxed);
        } else if (key == VK_OEM_6) {
            g_bridge.syncDelayNudge.fetch_add(1, std::memory_order_relaxed);
        }
    }
}

void executeSafeTeleport(const lmap::TeleportRequest& req) {
    using namespace vh::natives;
    const auto language = g_overlay.config().uiLanguage;
    vh::Ped ped = playerPedId();
    if (!ped.valid() || !doesEntityExist(ped)) {
        vh::notify(lmap::uiText(language, "LeonidaNativeMap: Cannot teleport (player ped not ready)",
                               "LeonidaNativeMap: 无法传送（未检测到玩家角色）",
                               "LeonidaNativeMap : personnage indisponible pour la téléportation"));
        return;
    }

    vh::Entity target = ped;
    if (isPedSittingInAnyVehicle(ped)) {
        vh::Vehicle veh = getVehiclePedIsUsing(ped, FALSE);
        if (veh.valid() && doesEntityExist(veh)) {
            target = veh;
        }
    }

    float x = static_cast<float>(req.wx);
    float y = static_cast<float>(req.wy);

    vh::Vector3 holdPos{x, y, 45.0f, 0.0f};
    freezeEntityPosition(target, TRUE);
    requestCollisionAtCoord(holdPos);
    setEntityCoordsNoOffset(target, holdPos, FALSE, FALSE, FALSE, 0.0f);

    float groundZ = 0.0f;
    bool foundGround = false;
    DWORD startTick = GetTickCount();
    const float probeHeights[] = {600.0f, 350.0f, 180.0f, 90.0f, 45.0f, 20.0f, 5.0f};

    for (int frame = 0; frame < 95 && !g_bridge.shutdownRequested.load(); ++frame) {
        vh::wait(0);
        requestCollisionAtCoord(holdPos);
        for (float hz : probeHeights) {
            float gz = 0.0f;
            vh::Vector3 normal{};
            vh::Vector3 probe{x, y, hz, 0.0f};
            if (getGroundZAndNormal(probe, &gz, &normal) && std::isfinite(gz) && gz > -20.0f && gz < 1200.0f) {
                groundZ = gz;
                foundGround = true;
                break;
            }
        }
        if (foundGround && (hasCollisionLoadedAroundEntity(target) || frame >= 18)) break;
        if (GetTickCount() - startTick > 2200) break;
    }

    float finalZ = foundGround ? (groundZ + 1.2f) : 45.0f;
    vh::Vector3 finalPos{x, y, finalZ, 0.0f};
    setEntityCoordsNoOffset(target, finalPos, FALSE, FALSE, FALSE, 0.0f);
    freezeEntityPosition(target, FALSE);

    char msg[256];
    std::snprintf(msg, sizeof(msg),
                  lmap::uiText(language, "Teleported to %s (%.0f, %.0f, Z=%.1f)",
                               "已传送至 %s (%.0f, %.0f, Z=%.1f)",
                               "Téléportation vers %s (%.0f, %.0f, Z=%.1f)"),
                  req.label.c_str(), x, y, finalZ);
    vh::notify(msg);
}

uint32_t joaat(const std::string& text) {
    uint32_t h = 0;
    for (unsigned char c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c - 'A' + 'a');
        h += c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// Runs once at plugin load, well before the first script tick, so that auto_tracker's
// start-up announcement is queued in the socket until the overlay reads it.
DWORD WINAPI openGameFeedEarly(LPVOID) {
    g_bridge.gameFeed.open();
    return 0;
}

void scriptMain() {
    using namespace vh::natives;
    uint64_t ticks = 0;

    g_bridge.gameBase = vh::api().getGameBase ? vh::api().getGameBase() : nullptr;
    g_bridge.gameVersion = vh::api().getGameVersion ? vh::api().getGameVersion() : 0u;

    // Normally already open (see openGameFeedEarly); no-op then.
    g_bridge.gameFeed.open();

    auto dataDir = resolvePluginDataDir(g_module);
    vh::log("Initializing LeonidaNativeMap v1.0.0-fr.14 (base=0x%llX build=%u data=%s)",
            reinterpret_cast<unsigned long long>(g_bridge.gameBase),
            g_bridge.gameVersion,
            dataDir.string().c_str());
    g_overlay.start(g_module, dataDir, &g_bridge);

    bool hasCamRot = vh::nativeAvailable(ID_GET_GAMEPLAY_CAM_ROT);
    bool hasFade   = vh::nativeAvailable(ID_IS_SCREEN_FADED_OUT);
    bool hasSpeed  = vh::nativeAvailable(ID_GET_ENTITY_SPEED);
    bool hasInVeh  = vh::nativeAvailable(ID_IS_PED_SITTING_IN_ANY_VEHICLE);

    // Collectibles the game can be asked about directly (cards, flamingos, book swaps).
    // Only on the build whose native table was checked, a few items per tick, repeated
    // so that pickups made during play get ticked too.
    constexpr uint32_t kSyncBuild = 1794606036u;
    std::vector<uint32_t> scanHashes;
    std::vector<bool> scanByPosition;  // 'p' items: reported with the player position, never from the first pass
    std::vector<bool> scanReported;
    {
        lmap::GameItemMap gameItems;
        if (g_bridge.gameVersion == kSyncBuild && vh::nativeAvailable(ID_COLLECTABLE_GET_NUM_FOUND) &&
            gameItems.load(dataDir / "data" / "game_items.txt")) {
            for (const auto& item : gameItems.items()) {
                if (item.kind == 'c' || item.kind == 's' || item.kind == 'p') {
                    scanHashes.push_back(item.hash);
                    scanByPosition.push_back(item.kind == 'p');
                }
            }
            scanReported.assign(scanHashes.size(), false);
        }
        vh::log("Game sync: scanning %zu collectibles through the game", scanHashes.size());
    }

    // Gang locations (stat "ganglocationcleared" of the location) and weapon kits (held in a
    // story character's inventory): asked on the same build only, a few per tick, once the
    // collectibles pass has run. Same natives and arguments as public tracker plugins use.
    constexpr uint32_t kStatGangLocationCleared = 0x7B9F9321u;  // joaat("ganglocationcleared")
    std::vector<uint32_t> opHashes, kitHashes;
    std::vector<bool> opReported, kitReported;
    {
        lmap::GameItemMap gameItems;
        if (g_bridge.gameVersion == kSyncBuild && gameItems.load(dataDir / "data" / "game_items.txt")) {
            const bool statsOk = vh::nativeAvailable(ID_STAT_ID_GET_BOOL) && vh::nativeAvailable(ID_STAT_ID_IS_VALID);
            const bool inventoryOk = vh::nativeAvailable(ID_INVENTORY_GET_ITEM_COUNT) &&
                                     vh::nativeAvailable(ID_INVENTORY_GET_ID_FROM_PED);
            for (const auto& item : gameItems.items()) {
                if (item.kind == 'g' && statsOk) opHashes.push_back(item.hash);
                if (item.kind == 'k' && inventoryOk) kitHashes.push_back(item.hash);
            }
        }
        opReported.assign(opHashes.size(), false);
        kitReported.assign(kitHashes.size(), false);
        vh::log("Game sync: scanning %zu gang locations and %zu weapon kits through the game",
                opHashes.size(), kitHashes.size());
    }
    const bool hasCharacterInventory = vh::nativeAvailable(ID_INVENTORY_GET_CHARACTER_ID);
    size_t opCursor = 0, kitCursor = 0;
    uint64_t extraResumeTick = 0;
    bool extraSummaryLogged = false;
    size_t extraLastTotal = 0;
    uint32_t inventoryIds[4] = {0, 0, 0, 0};
    int inventoryCount = 0;
    bool inventoryLogged = false;
    uint64_t lastPedInventoryRaw = 0;
    const bool hasPedGotWeapon = vh::nativeAvailable(ID_HAS_PED_GOT_WEAPON);
    std::vector<bool> kitCarried(kitHashes.size(), false);  // diagnostic only: HAS_PED_GOT_WEAPON on the current ped
    // Research aid: if data/../probe_names.txt exists, ask the game about each candidate
    // collectible name once per session and write what it answers to probe_results.txt.
    std::vector<std::string> probeNames;
    std::vector<int> probeValues;
    if (!scanHashes.empty()) {
        std::ifstream probeFile(dataDir / "probe_names.txt");
        std::string line;
        while (probeFile.is_open() && std::getline(probeFile, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            if (!line.empty() && line[0] != '#') probeNames.push_back(line);
        }
        if (!probeNames.empty()) vh::log("Game probe: %zu candidate names to try", probeNames.size());
    }
    size_t probeCursor = 0;
    size_t scanCursor = 0;
    bool scanBaselineDone = false;  // first full pass: what was already found before this session
    uint64_t scanResumeTick = 0;
    uint64_t pedValidTicks = 0;

    while (!g_bridge.shutdownRequested.load(std::memory_order_relaxed)) {
        ++ticks;

        // 1. While Control Menu is open, block keyboard input to the game (controller untouched)
        if (g_bridge.menuOpen.load(std::memory_order_acquire)) {
            if (vh::api().blockGameInput) {
                vh::api().blockGameInput(vh::BLOCK_KEYBOARD);
            }
        }

        // 2. Process pending teleport request
        lmap::TeleportRequest tp{};
        if (g_bridge.takeTeleport(tp)) {
            executeSafeTeleport(tp);
        }

        // 3. Read player telemetry
        lmap::PlayerTelemetry tel{};
        tel.tickCount = ticks;
        tel.screenFadedOut = hasFade ? (isScreenFadedOut() != FALSE) : false;

        vh::Ped ped = playerPedId();
        if (ped.valid() && doesEntityExist(ped)) {
            vh::Vector3 pos = getEntityCoords(ped, FALSE);
            if (std::isfinite(pos.x) && std::isfinite(pos.y)) {
                tel.valid = true;
                tel.wx = pos.x;
                tel.wy = pos.y;
                tel.wz = pos.z;
                tel.pedHeadingRad = getEntityHeading(ped);
                tel.camHeadingRad = hasCamRot ? getGameplayCamRot(2).z : tel.pedHeadingRad;
                tel.speedMs = hasSpeed ? getEntitySpeed(ped) : 0.0f;
                tel.inVehicle = hasInVeh ? (isPedSittingInAnyVehicle(ped) != FALSE) : false;
            }
        }

        g_bridge.updateTelemetry(tel);

        // 4. Ask the game which collectibles are found (once a save is running)
        pedValidTicks = tel.valid ? pedValidTicks + 1 : 0;
        if (!scanHashes.empty() && pedValidTicks > 120 && ticks >= scanResumeTick &&
            g_bridge.gameSyncEnabled.load(std::memory_order_relaxed)) {
            for (int n = 0; n < 12 && scanCursor < scanHashes.size(); ++n, ++scanCursor) {
                if (scanReported[scanCursor]) continue;
                if (vh::invoke<int>(ID_COLLECTABLE_GET_NUM_FOUND, scanHashes[scanCursor]) > 0) {
                    scanReported[scanCursor] = true;
                    if (!scanByPosition[scanCursor]) {
                        g_bridge.pushFound(scanHashes[scanCursor]);
                    } else if (scanBaselineDone && tel.valid) {
                        g_bridge.pushFoundAt(scanHashes[scanCursor], tel.wx, tel.wy);
                    }
                }
            }
            if (scanCursor >= scanHashes.size()) {
                scanCursor = 0;
                scanBaselineDone = true;
                scanResumeTick = ticks + 90;  // short pause: a pickup must be seen while the player is still there
            }
        }

        // 4b. Gang locations cleared and weapon kits owned
        if ((!opHashes.empty() || !kitHashes.empty()) && scanBaselineDone && pedValidTicks > 120 &&
            ticks >= extraResumeTick && g_bridge.gameSyncEnabled.load(std::memory_order_relaxed)) {
            if (opCursor == 0 && kitCursor == 0) {
                // Inventories to look into, refreshed at the start of every pass
                inventoryCount = 0;
                uint64_t rawIds[4] = {0, 0, 0, 0};
                auto addInventory = [&](uint64_t raw) {
                    const uint32_t id = static_cast<uint32_t>(raw & 0xFFFFFFFFull);
                    if (id == 0 || id == 0xFFFFFFFFu || inventoryCount >= 4) return;
                    for (int i = 0; i < inventoryCount; ++i) if (inventoryIds[i] == id) return;
                    inventoryIds[inventoryCount++] = id;
                };
                if (!kitHashes.empty() && ped.valid()) {
                    rawIds[0] = vh::invoke<uint64_t>(ID_INVENTORY_GET_ID_FROM_PED, ped);
                    addInventory(rawIds[0]);
                    for (uint64_t character = 0; hasCharacterInventory && character <= 2; ++character) {
                        rawIds[character + 1] = vh::invoke<uint64_t>(ID_INVENTORY_GET_CHARACTER_ID, character);
                        addInventory(rawIds[character + 1]);
                    }
                    if (!inventoryLogged || rawIds[0] != lastPedInventoryRaw) {
                        inventoryLogged = true;
                        lastPedInventoryRaw = rawIds[0];
                        vh::log("Game sync: inventory ids raw: ped=0x%llX character0=0x%llX character1=0x%llX character2=0x%llX (%d usable)",
                                static_cast<unsigned long long>(rawIds[0]), static_cast<unsigned long long>(rawIds[1]),
                                static_cast<unsigned long long>(rawIds[2]), static_cast<unsigned long long>(rawIds[3]),
                                inventoryCount);
                    }
                }
            }
            int budget = 8;
            for (; budget > 0 && opCursor < opHashes.size(); --budget, ++opCursor) {
                if (opReported[opCursor]) continue;
                uint64_t statId[4] = {kStatGangLocationCleared, opHashes[opCursor], 0, 0};
                uint64_t value = 0;
                if (vh::invoke<int>(ID_STAT_ID_IS_VALID, reinterpret_cast<uint64_t>(statId)) != 0 &&
                    vh::invoke<int>(ID_STAT_ID_GET_BOOL, reinterpret_cast<uint64_t>(statId),
                                    reinterpret_cast<uint64_t>(&value)) != 0 &&
                    (value & 0xFFFFFFFFull) != 0) {
                    opReported[opCursor] = true;
                    g_bridge.pushFound(opHashes[opCursor]);
                }
            }
            for (; budget > 0 && opCursor >= opHashes.size() && kitCursor < kitHashes.size(); --budget, ++kitCursor) {
                if (kitReported[kitCursor]) continue;
                if (hasPedGotWeapon && ped.valid() && !kitCarried[kitCursor]) {
                    kitCarried[kitCursor] = (vh::invoke<uint64_t>(ID_HAS_PED_GOT_WEAPON, ped,
                        static_cast<uint64_t>(kitHashes[kitCursor]), static_cast<uint64_t>(0), static_cast<uint64_t>(0)) & 0xFF) == 1;
                }
                for (int i = 0; i < inventoryCount; ++i) {
                    if (vh::invoke<int>(ID_INVENTORY_GET_ITEM_COUNT, static_cast<uint64_t>(inventoryIds[i]),
                                        static_cast<uint64_t>(kitHashes[kitCursor]), static_cast<uint64_t>(0)) > 0) {
                        kitReported[kitCursor] = true;
                        g_bridge.pushFound(kitHashes[kitCursor]);
                        break;
                    }
                }
            }
            if (opCursor >= opHashes.size() && kitCursor >= kitHashes.size()) {
                size_t ops = 0, kits = 0, carried = 0;
                for (bool b : opReported) ops += b ? 1 : 0;
                for (bool b : kitReported) kits += b ? 1 : 0;
                for (bool b : kitCarried) carried += b ? 1 : 0;
                // First pass, then whenever something new shows up (another character's
                // inventory after a switch, a purchase, a location cleared)
                if (!extraSummaryLogged || ops + kits + carried != extraLastTotal) {
                    extraSummaryLogged = true;
                    extraLastTotal = ops + kits + carried;
                    vh::log("Game sync: %zu of %zu gang locations cleared, %zu of %zu weapon kits owned (%d inventories), %zu carried by the current character",
                            ops, opHashes.size(), kits, kitHashes.size(), inventoryCount, carried);
                    // What the game answered, for support: one id per line
                    std::ofstream state(dataDir / "sync_state.txt");
                    for (size_t i = 0; i < opHashes.size(); ++i) {
                        if (opReported[i]) state << "g " << std::hex << std::uppercase << opHashes[i] << '\n';
                    }
                    for (size_t i = 0; i < kitHashes.size(); ++i) {
                        if (kitReported[i]) state << "k " << std::hex << std::uppercase << kitHashes[i] << '\n';
                    }
                    for (size_t i = 0; i < kitHashes.size(); ++i) {
                        if (kitCarried[i]) state << "h " << std::hex << std::uppercase << kitHashes[i] << '\n';
                    }
                }
                opCursor = kitCursor = 0;
                extraResumeTick = ticks + 300;
            }
        }

        // 5. Optional research probe (see probe_names.txt above)
        if (probeCursor < probeNames.size() && pedValidTicks > 240) {
            for (int n = 0; n < 40 && probeCursor < probeNames.size(); ++n, ++probeCursor) {
                probeValues.push_back(vh::invoke<int>(ID_COLLECTABLE_GET_NUM_FOUND, joaat(probeNames[probeCursor])));
            }
            if (probeCursor >= probeNames.size()) {
                size_t found = 0;
                std::ofstream out(dataDir / "probe_results.txt");
                for (size_t i = 0; i < probeNames.size(); ++i) {
                    if (probeValues[i] != 0) ++found;
                    out << probeValues[i] << ' ' << probeNames[i] << '\n';
                }
                vh::log("Game probe: done, %zu of %zu names answered non-zero (probe_results.txt)",
                        found, probeNames.size());
            }
        }

        vh::wait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        g_module = hModule;

        if (!vh::resolveViceHook()) {
            OutputDebugStringA("[LeonidaNativeMap] ViceHook.dll not found; plugin inactive.\n");
            return TRUE;
        }

        if (vh::api().keyboardHandlerRegister) {
            vh::api().keyboardHandlerRegister(onViceHookKey);
        }
        vh::api().scriptRegister(hModule, scriptMain);
        g_registered.store(true, std::memory_order_release);
        if (HANDLE early = CreateThread(nullptr, 0, openGameFeedEarly, nullptr, 0, nullptr)) {
            CloseHandle(early);
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        g_bridge.shutdownRequested.store(true, std::memory_order_release);
        if (g_registered.exchange(false)) {
            if (vh::api().keyboardHandlerUnregister) {
                vh::api().keyboardHandlerUnregister(onViceHookKey);
            }
            if (vh::api().scriptUnregister) {
                vh::api().scriptUnregister(g_module);
            }
        }
        if (lpReserved == nullptr) {
            g_overlay.stop(true);
            g_bridge.gameFeed.close();  // frees the port if the overlay thread never ran
        }
    }
    return TRUE;
}
