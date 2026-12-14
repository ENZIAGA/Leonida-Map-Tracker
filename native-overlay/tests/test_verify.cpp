#include <windows.h>
#include <d3d11.h>
#include <d2d1_1.h>
#include <wrl/client.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include "../src/game_sync.h"
#include "../src/app_state.h"
#include "../src/native_map_cam.h"
#include "../src/tile_manager.h"
#include "../src/ui_renderer.h"

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::fprintf(stderr, "[FAIL] Line %d: %s\n", __LINE__, #expr); \
        return 1; \
    } \
} while (0)

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

#ifdef LEONIDA_ASSETS_DIR
    std::filesystem::path assetsDir = std::filesystem::u8path(LEONIDA_ASSETS_DIR);
#else
    std::filesystem::path assetsDir = std::filesystem::current_path() / "assets";
#endif
    if (argc > 1 && argv[1] && argv[1][0]) {
        assetsDir = std::filesystem::u8path(argv[1]);
    }
    std::filesystem::path tmpIni = std::filesystem::temp_directory_path() / "leonidanativemap_test.ini";

    // 1. Config INI, ui_language & sync_delay_ms round-trip tests (pure KB/M, no gamepad)
    lmap::Config cfg;
    cfg.parseKeys();
    CHECK(cfg.menuKey == 'N');
    CHECK(cfg.overlayToggleKey == 'O');
    CHECK(cfg.quickCollectKey == 'C');
    CHECK(cfg.quickTeleportKey == 'G');
    CHECK(cfg.syncDelayMs == 40);
    cfg.syncDelayMs = 55;
    {
        CHECK(cfg.showTracker && cfg.trackerCorner == 1);
        lmap::Config tracker = cfg;
        tracker.showTracker = false;
        tracker.trackerCorner = 3;
        CHECK(tracker.trackerX < 0.0f && tracker.trackerY < 0.0f);
        tracker.trackerX = 1830.5f;
        tracker.trackerY = 212.0f;
        CHECK(tracker.save(tmpIni));
        lmap::Config savedTracker;
        CHECK(savedTracker.load(tmpIni));
        CHECK(!savedTracker.showTracker && savedTracker.trackerCorner == 3);
        CHECK(savedTracker.trackerX == 1830.5f && savedTracker.trackerY == 212.0f);
    }
    for (auto lang : {lmap::UiLanguage::En, lmap::UiLanguage::Zh, lmap::UiLanguage::Fr}) {
        cfg.uiLanguage = lang;
        CHECK(cfg.save(tmpIni));
        lmap::Config saved;
        saved.uiLanguage = lang == lmap::UiLanguage::En ? lmap::UiLanguage::Zh : lmap::UiLanguage::En;
        CHECK(saved.load(tmpIni));
        CHECK(saved.menuKey == 'N');
        CHECK(saved.syncDelayMs == 55);
        CHECK(saved.uiLanguage == lang);
    }
    std::filesystem::remove(tmpIni);
    std::printf("[PASS] Config INI, ui_language & sync_delay_ms persistence (KB/M only)\n");

    // 2. Native MapCam 4-matrix FullComposite projection math test (matches 0x144F1D350 + 0x142A7D600)
    lmap::Mat4Col id{};
    for (int i = 0; i < 4; ++i) id.c[i][i] = 1.0f;

    auto makePanSnap = [&](float cx, float cy) {
        lmap::Mat4Col mView = id;
        mView.c[3][0] = -cx;
        mView.c[3][1] = -cy;
        lmap::Mat4Col mProj = id;
        mProj.c[0][0] = 0.25f;
        mProj.c[1][1] = -0.25f;
        lmap::Mat4Col mScr = id;
        mScr.c[3][0] = 960.0f;
        mScr.c[3][1] = 540.0f;

        lmap::NativeMapSnapshot s{};
        s.active = true;
        s.vpW = 1920.0f;
        s.vpH = 1080.0f;
        s.zPlane = 10.0f;
        s.camCenterX = cx;
        s.camCenterY = cy;
        s.fullComposite = lmap::NativeMapCamReader::computeFullComposite(id, mView, mProj, mScr);
        return s;
    };

    lmap::NativeMapSnapshot snap = makePanSnap(1000.0f, 500.0f);
    float nx = 0.0f, ny = 0.0f;
    CHECK(snap.projectWorldToNorm(1000.0, 500.0, 10.0, nx, ny));
    CHECK(std::fabs(nx - 0.5f) < 1e-5f && std::fabs(ny - 0.5f) < 1e-5f);
    CHECK(snap.projectWorldToNorm(1400.0, 900.0, 10.0, nx, ny));
    CHECK(std::fabs(nx - (1060.0f / 1920.0f)) < 1e-5f);
    CHECK(std::fabs(ny - (440.0f / 1080.0f)) < 1e-5f);
    std::printf("[PASS] Native grcViewport 4-matrix projection math verified (exact match)\n");

    // VODKA at 150% DPI reports 5160x2160, but its matrix projects into 3440x1440.
    auto vodkawide = snap;
    vodkawide.vpW = 5160.0f;
    vodkawide.vpH = 2160.0f;
    vodkawide.fullComposite.c[3][0] += 760.0f;
    vodkawide.fullComposite.c[3][1] += 180.0f;
    CHECK(vodkawide.projectWorldToNorm(1000.0, 500.0, 10.0, nx, ny));
    CHECK(std::abs(nx - 1.0f / 3.0f) < 1e-5f && std::abs(ny - 1.0f / 3.0f) < 1e-5f);
    CHECK(vodkawide.resolveProjectionExtent(3439.0f, 1440.0f));
    float sx = 0.0f, sy = 0.0f;
    CHECK(vodkawide.projectWorldToDip(1400.0, 900.0, 3439.0f / 1.5f, 1440.0f / 1.5f, sx, sy));
    CHECK(std::abs(sx * 1.5f - 1820.0f) < 0.01f && std::abs(sy * 1.5f - 620.0f) < 0.01f);
    auto matchingViewport = snap;
    CHECK(!matchingViewport.resolveProjectionExtent(1920.0f, 1080.0f));
    auto scaledProjection = snap;
    scaledProjection.vpW = 2880.0f;
    scaledProjection.vpH = 1620.0f;
    scaledProjection.fullComposite.c[3][0] += 480.0f;
    scaledProjection.fullComposite.c[3][1] += 270.0f;
    CHECK(!scaledProjection.resolveProjectionExtent(1920.0f, 1080.0f));

    // Forcing 3440x1440 in the launcher: the 4K map matrix and the 5160x2160 UI coexist.
    auto forcedOutput = snap;
    forcedOutput.vpW = 5160.0f;
    forcedOutput.vpH = 2160.0f;
    forcedOutput.fullComposite.c[3][0] += 960.0f;
    forcedOutput.fullComposite.c[3][1] += 540.0f;
    CHECK(forcedOutput.projectWorldToNorm(1000.0, 500.0, 10.0, nx, ny));
    CHECK(std::abs(nx - 1920.0f / 5160.0f) < 1e-5f && std::abs(ny - 0.5f) < 1e-5f);
    CHECK(forcedOutput.resolveProjectionExtent(3439.0f, 1440.0f));
    CHECK(forcedOutput.vpW == 3840.0f && forcedOutput.vpH == 2160.0f);
    CHECK(forcedOutput.projectWorldToDip(1400.0, 900.0, 3439.0f / 1.5f, 1440.0f / 1.5f, sx, sy));
    CHECK(std::abs(sx - (2020.0f / 3840.0f) * (3439.0f / 1.5f)) < 0.01f);
    CHECK(std::abs(sy - (980.0f / 2160.0f) * (1440.0f / 1.5f)) < 0.01f);
    lmap::MapProjectionExtent projection;
    auto movingCamera = forcedOutput;
    movingCamera.vpW = 5160.0f;
    projection.apply(movingCamera, 3439, 1440);
    CHECK(movingCamera.vpW == 3840.0f);
    movingCamera.vpW = 5160.0f;
    movingCamera.fullComposite.c[3][0] += 20.0f;
    projection.apply(movingCamera, 3439, 1440);
    CHECK(movingCamera.vpW == 3840.0f);
    movingCamera.vpW = 5160.0f;
    projection.apply(movingCamera, 2560, 1440);
    CHECK(movingCamera.vpW == 5160.0f);
    std::printf("[PASS] VODKA ultrawide projection at 150%% DPI and with forced output resolution\n");

    // 3. CameraSyncBuffer motion-sync tests (keyframe dedup, positive delay lerp, resting anchor, negative extrap + stop decay)
    {
        lmap::CameraSyncBuffer buf;
        // Game pans at 45 FPS (~22ms/frame), +100m in X per game frame; overlay polls every 8ms
        auto s0 = makePanSnap(1000.0f, 500.0f);
        auto s1 = makePanSnap(1100.0f, 500.0f);
        auto s2 = makePanSnap(1200.0f, 500.0f);
        auto s3 = makePanSnap(1300.0f, 500.0f);

        buf.push(1.000, s0);
        buf.push(1.008, s0);  // duplicate same game frame -> must NOT create staircase entry
        buf.push(1.016, s0);
        buf.push(1.022, s1);
        buf.push(1.030, s1);
        buf.push(1.044, s2);
        buf.push(1.066, s3);
        CHECK(buf.size() == 4);
        lmap::NativeMapSnapshot held{};
        CHECK(buf.holdLast(1.140, 33, held));
        CHECK(held.camCenterX == s3.camCenterX);
        // A capture missed mid-pan stays on the delayed timeline (targetT=1.047, between s2@1.044 and s3@1.066)
        CHECK(buf.holdLast(1.080, 33, held));
        CHECK(std::fabs(held.camCenterX - (1200.0f + 100.0f * 3.0f / 22.0f)) < 0.5f);
        CHECK(buf.holdLast(1.080, 0, held));
        CHECK(held.camCenterX == s3.camCenterX);
        CHECK(!buf.holdLast(1.170, 33, held));

        // Positive delay: at now=1.066 with delay=33ms -> targetT=1.033 (exact midpoint between s1@1.022 and s2@1.044)
        lmap::NativeMapSnapshot out{};
        CHECK(buf.sample(1.066, 33, out));
        CHECK(std::fabs(out.camCenterX - 1150.0f) < 0.5f);
        CHECK(out.projectWorldToNorm(1150.0, 500.0, 10.0, nx, ny));
        CHECK(std::fabs(nx - 0.5f) < 1e-4f);

        // Zero delay: returns freshest keyframe immediately
        CHECK(buf.sample(1.066, 0, out));
        CHECK(std::fabs(out.camCenterX - 1300.0f) < 1e-4f);

        // Negative delay (-11ms) while actively moving: extrapolates half a frame ahead (1350.0)
        CHECK(buf.sample(1.066, -11, out));
        CHECK(std::fabs(out.camCenterX - 1350.0f) < 1.0f);

        // Once stopped (age > 2.6 * dt), negative delay settles cleanly to exact resting position (1300.0)
        CHECK(buf.sample(1.140, -11, out));
        CHECK(std::fabs(out.camCenterX - 1300.0f) < 1e-4f);

        // Resting anchor test: idle for 2 seconds, then starts panning to s4@3.140
        buf.push(3.124, s3);  // last seen stationary
        auto s4 = makePanSnap(1400.0f, 500.0f);
        buf.push(3.140, s4);
        // Sample at now=3.172 with delay=40ms -> targetT=3.132 (midpoint between anchor@3.124 and s4@3.140)
        CHECK(buf.sample(3.172, 40, out));
        CHECK(std::fabs(out.camCenterX - 1350.0f) < 1.0f);
    }
    std::printf("[PASS] CameraSyncBuffer latency compensation, dedup, resting anchor & stop-decay verified\n");

    // 4. Load Gamersky + MapGenie datasets
    lmap::OverlayAppState st;
    st.baseDir = assetsDir;
    st.cfg = cfg;
    st.nativeMap = snap;
    CHECK(st.data.loadAll(assetsDir));
    CHECK(st.data.gamersky.markers.size() > 4000);
    CHECK(st.data.mapgenie.markers.size() > 4000);
    for (const auto& marker : st.data.mapgenie.markers) {
        if (marker.id != 1098212 || marker.wdescFr.empty()) continue;
        CHECK(marker.displayTitle(lmap::UiLanguage::Fr) == L"Otis Adams – Bleu sarcelle");
        CHECK(marker.displayTitle(lmap::UiLanguage::En) == L"Otis Adams - Teal");
        CHECK(marker.displayDescription(lmap::UiLanguage::Fr).find(L"chaise noire") != std::wstring::npos);
        CHECK(marker.displayDescription(lmap::UiLanguage::En).find(L"black chair") != std::wstring::npos);
        CHECK(marker.progressKey == "mg:1098212");
        std::vector<lmap::MarkerRef> hits;
        st.data.search(lmap::MapSource::MapGenie, "BLEU SARCELLE", marker.wx, marker.wy,
                       false, hits, 120, lmap::UiLanguage::Fr);
        CHECK(!hits.empty() && st.data.getMarker(hits.front())->id == marker.id);
        std::printf("[PASS] French MapGenie card, original text, search, and progress key\n");
    }
    {
        // Collection tracker: one row per group, enabled categories only, started first, completed last
        // (in-memory counts only, restored afterwards)
        auto& ds = st.data.mapgenie;
        std::vector<lmap::MapDataStore::TrackerEntry> entries;
        int coll = 0, total = 0;
        std::vector<int> saved;
        int expectedTotal = 0, enabledCats = 0;
        for (auto& c : ds.categories) {
            saved.push_back(c.collectedCount);
            c.collectedCount = 0;
            if (c.enabled) { expectedTotal += c.totalCount; ++enabledCats; }
        }
        st.data.trackerEntries(lmap::MapSource::MapGenie, entries, coll, total);
        CHECK(entries.size() >= 3 && static_cast<int>(entries.size()) < enabledCats);
        CHECK(coll == 0 && total == expectedTotal);
        int rowsTotal = 0;
        for (const auto& e : entries) {
            CHECK(ds.categories[e.catIdx].enabled && ds.categories[e.catIdx].groupIndex == e.groupIdx);
            rowsTotal += e.total;
        }
        CHECK(rowsTotal == expectedTotal);
        const auto startedEntry = entries.back();
        const auto doneEntry = entries.front();
        CHECK(startedEntry.total >= 2);
        ds.categories[startedEntry.catIdx].collectedCount = 1;
        for (int ci : ds.groups[doneEntry.groupIdx].categoryIndices) {
            if (ds.categories[ci].enabled) ds.categories[ci].collectedCount = ds.categories[ci].totalCount;
        }
        st.data.trackerEntries(lmap::MapSource::MapGenie, entries, coll, total);
        CHECK(entries.front().groupIdx == startedEntry.groupIdx && entries.front().collected == 1);
        CHECK(entries.back().groupIdx == doneEntry.groupIdx && entries.back().collected == doneEntry.total);
        CHECK(coll == 1 + doneEntry.total && total == expectedTotal);
        for (size_t i = 0; i < saved.size(); ++i) ds.categories[i].collectedCount = saved[i];
        std::printf("[PASS] Collection tracker: %zu tracked groups, %d markers\n", entries.size(), total);
    }
    {
        // Game progress sync: hash table, add-only marking (in memory, restored afterwards)
        lmap::GameItemMap items;
        CHECK(items.load(assetsDir / "data" / "game_items.txt"));
        CHECK(items.items().size() >= 600);
        CHECK(items.find(0x12345678u) == nullptr);
        const lmap::GameItem* fresh = nullptr;
        size_t resolved = 0;
        for (const auto& item : items.items()) {
            CHECK(items.find(item.hash) == &item);
            CHECK(item.kind == 'c' || item.kind == 'g' || item.kind == 'k' ||
                  item.kind == 's' || item.kind == 'p' || item.kind == 'n');
            if (item.kind == 's') {
                CHECK(items.sets().count(item.progressKey) == 1);
                ++resolved;
                continue;
            }
            if (item.kind == 'p' || item.kind == 'n') {
                CHECK(items.pool(item.progressKey) != nullptr && !items.pool(item.progressKey)->empty());
                ++resolved;
                continue;
            }
            bool known = false;
            for (const auto& m : st.data.mapgenie.markers) {
                if (m.progressKey == item.progressKey) { known = true; break; }
            }
            if (known) ++resolved;
            if (known && !fresh && !st.data.progress.isCollected(item.progressKey)) fresh = &item;
        }
        CHECK(resolved == items.items().size());
        CHECK(fresh != nullptr);
        int collBefore = 0, totalBefore = 0, collAfter = 0, totalAfter = 0;
        st.data.totalsFor(lmap::MapSource::MapGenie, collBefore, totalBefore);
        const std::vector<std::string> keys = {fresh->progressKey, "mg:0-unknown", fresh->progressKey};
        CHECK(st.data.markCollectedKeys(keys, false) == 1);
        CHECK(st.data.progress.isCollected(fresh->progressKey));
        CHECK(st.data.markCollectedKeys(keys, false) == 0);
        st.data.totalsFor(lmap::MapSource::MapGenie, collAfter, totalAfter);
        CHECK(collAfter == collBefore + 1 && totalAfter == totalBefore);
        st.data.progress.collected.erase(fresh->progressKey);
        st.data.mapgenie.recountCollected(st.data.progress);
        st.data.totalsFor(lmap::MapSource::MapGenie, collAfter, totalAfter);
        CHECK(collAfter == collBefore);
        // Sets: nothing until every member is found, then all the set's markers at once, only once
        CHECK(items.sets().count("kenton_wrecks") == 1);
        const auto& kenton = items.sets().at("kenton_wrecks");
        CHECK(kenton.memberCount == 30 && kenton.progressKeys.size() == 35);
        for (const auto& key : kenton.progressKeys) {
            bool known = false;
            for (const auto& m : st.data.mapgenie.markers) {
                if (m.progressKey == key) { known = true; break; }
            }
            CHECK(known);
        }
        std::vector<uint32_t> members;
        for (const auto& item : items.items()) {
            if (item.kind == 's' && item.progressKey == "kenton_wrecks") members.push_back(item.hash);
        }
        CHECK(members.size() == 30);
        lmap::GameSyncResolver resolver;
        std::vector<std::string> resolvedKeys;
        std::vector<uint32_t> partial(members.begin(), members.end() - 1);
        partial.push_back(fresh->hash);
        partial.push_back(members.front());  // duplicate member must not count twice
        resolver.resolve(items, partial, resolvedKeys);
        CHECK(resolvedKeys.size() == 1 && resolvedKeys[0] == fresh->progressKey);
        resolvedKeys.clear();
        resolver.resolve(items, {members.back()}, resolvedKeys);
        CHECK(resolvedKeys.size() == 35);
        resolvedKeys.clear();
        resolver.resolve(items, members, resolvedKeys);
        CHECK(resolvedKeys.empty());

        // Position pools: the nearest uncollected marker of the pool, never one already collected
        {
            const auto* ahol = items.pool("ahol");
            CHECK(ahol != nullptr && ahol->size() == 112);
            CHECK(items.pool("watch") != nullptr && items.pool("watch")->size() == 34);
            const lmap::Marker* target = nullptr;
            for (const auto& m : st.data.mapgenie.markers) {
                if (m.progressKey == ahol->front()) { target = &m; break; }
            }
            CHECK(target != nullptr);
            const bool wasCollected = st.data.progress.isCollected(target->progressKey);
            st.data.progress.collected.erase(target->progressKey);
            double dist = -1.0;
            CHECK(st.data.nearestUncollectedKey(*ahol, target->wx + 3.0, target->wy - 4.0, 60.0, &dist) == target->progressKey);
            CHECK(std::fabs(dist - 5.0) < 0.01);
            CHECK(st.data.nearestUncollectedKey(*ahol, target->wx + 3.0, target->wy - 4.0, 4.0).empty());
            {
                // Minimap targets: nearest first, only enabled categories, never collected ones
                auto& ds = st.data.mapgenie;
                const bool wasEnabled = ds.categories[target->catIndex].enabled;
                ds.categories[target->catIndex].enabled = true;
                std::vector<lmap::MapDataStore::NearbyMarker> nearby;
                st.data.nearestUncollected(lmap::MapSource::MapGenie, target->wx, target->wy, 300.0, 5, nearby);
                CHECK(!nearby.empty() && nearby.size() <= 5 && nearby.front().progressKey == target->progressKey);
                for (size_t i = 1; i < nearby.size(); ++i) CHECK(nearby[i - 1].dist <= nearby[i].dist && nearby[i].dist <= 300.0);
                st.data.nearestUncollected(lmap::MapSource::Gamersky, target->wx, target->wy, 300.0, 5, nearby);
                for (const auto& n : nearby) CHECK(n.progressKey != target->progressKey);
                ds.categories[target->catIndex].enabled = false;
                st.data.nearestUncollected(lmap::MapSource::MapGenie, target->wx, target->wy, 300.0, 5, nearby);
                for (const auto& n : nearby) CHECK(n.progressKey != target->progressKey);
                ds.categories[target->catIndex].enabled = true;
                st.data.progress.collected.insert(target->progressKey);
                st.data.nearestUncollected(lmap::MapSource::MapGenie, target->wx, target->wy, 300.0, 5, nearby);
                for (const auto& n : nearby) CHECK(n.progressKey != target->progressKey);
                st.data.progress.collected.erase(target->progressKey);
                ds.categories[target->catIndex].enabled = wasEnabled;
            }
            st.data.progress.collected.insert(target->progressKey);
            CHECK(st.data.nearestUncollectedKey(*ahol, target->wx, target->wy, 1.0).empty());
            if (!wasCollected) st.data.progress.collected.erase(target->progressKey);
            st.data.mapgenie.recountCollected(st.data.progress);
            // A 'p' hash alone never yields a key through the plain resolver
            uint32_t poolHash = 0;
            for (const auto& item : items.items()) {
                if (item.kind == 'p') { poolHash = item.hash; break; }
            }
            std::vector<std::string> none;
            lmap::GameSyncResolver plain;
            plain.resolve(items, {poolHash}, none);
            CHECK(poolHash != 0 && none.empty());
            // Category counters (kind 'n'): the reading category points at the reading markers
            // (one per title of the 45 the game counts, so it can never be reported complete;
            // a counter reported without a position is tested below)
            const lmap::GameItem* reading = items.find(0xF00DFD81u);
            CHECK(reading != nullptr && reading->kind == 'n' && reading->progressKey == "reading");
            CHECK(items.pool("reading") != nullptr && items.pool("reading")->size() == 60);
            // Minimap icon rules: a category rule wins over its group's rule
            lmap::MinimapIconRules iconRules;
            CHECK(iconRules.load(assetsDir / "data" / "minimap_icons.txt"));
            const lmap::MinimapIconRule* weaponRule = iconRules.match("Unique Weapon Variant", "Exploration");
            CHECK(weaponRule != nullptr && weaponRule->sprite == "blip_weapon_pistol" &&
                  weaponRule->spriteHash == lmap::joaat("blip_weapon_pistol"));
            const lmap::MinimapIconRule* bookRule = iconRules.match("Magazine, Book, or Comic", "Exploration");
            CHECK(bookRule != nullptr && bookRule->sprite.empty() && bookRule->spriteHash == 0 &&
                  bookRule->styleHash == lmap::joaat("blip_style_investigation"));
            CHECK(iconRules.match("ATM", "Points of Interest") == nullptr);
            for (const auto& rule : iconRules.rules()) {
                bool named = false;
                for (const auto& c : st.data.mapgenie.categories) named = named || c.name == rule.name;
                for (const auto& g : st.data.mapgenie.groups) named = named || g.name == rule.name;
                CHECK(named);
            }
            CHECK(iconRules.labelFor('k', 0xCB1AC53u) == 0xCB1AC53u);   // weapon kit: its own name
            CHECK(iconRules.labelFor('c', 0x00F01FA2u) == 0x33E2E9FDu);  // anything else: "Pick-up"
            CHECK(iconRules.labelFor(0, 0) == 0x33E2E9FDu);
            CHECK(iconRules.labelFor('k', 0) == 0x33E2E9FDu);
            lmap::MinimapIconRules defaults;
            defaults.loadDefaults();
            CHECK(defaults.match("Unique Weapon Variant", "") != nullptr && defaults.match("Safe", "Robberies") == nullptr);
            size_t counters = 0;
            for (const auto& item : items.items()) counters += item.kind == 'n' ? 1 : 0;
            CHECK(counters == 6);

            // Catch-up at load for 'p' items: the learnt marker of an id, kept on disk
            auto poolHashes = [&](const std::string& pool) {
                std::vector<uint32_t> out;
                for (const auto& item : items.items()) {
                    if (item.kind == 'p' && item.progressKey == pool) out.push_back(item.hash);
                }
                return out;
            };
            const std::vector<uint32_t> aholIds = poolHashes("ahol");
            const std::vector<uint32_t> watchIds = poolHashes("watch");
            CHECK(aholIds.size() == 112 && items.poolItemCount("ahol") == 112);
            CHECK(watchIds.size() == 34 && items.poolItemCount("watch") == 34);
            const std::filesystem::path learnedPath = std::filesystem::temp_directory_path() / "leonidanativemap_learned_test.txt";
            std::filesystem::remove(learnedPath);
            {
                lmap::LearnedItems learned;
                learned.load(learnedPath);
                CHECK(learned.size() == 0 && learned.find(aholIds[0]) == nullptr);
                CHECK(learned.add(aholIds[0], ahol->front()));
                CHECK(!learned.add(aholIds[0], ahol->back()));
                CHECK(learned.add(watchIds[0], ahol->front()));  // a marker of another pool: never used
            }
            lmap::LearnedItems learned;
            learned.load(learnedPath);
            CHECK(learned.size() == 2 && learned.find(aholIds[0]) && *learned.find(aholIds[0]) == ahol->front());
            std::vector<std::string> caught;
            lmap::GameSyncResolver catchUp;
            catchUp.resolve(items, {aholIds[0], watchIds[0]}, caught, &learned);
            CHECK(caught.size() == 1 && caught[0] == ahol->front());
            std::filesystem::remove(learnedPath);
            // A pool with as many ids as markers: all its markers once every id is found, only once
            caught.clear();
            std::vector<uint32_t> watchAllButOne(watchIds.begin(), watchIds.end() - 1);
            catchUp.resolve(items, watchAllButOne, caught, nullptr);
            CHECK(caught.empty());
            catchUp.resolve(items, {watchIds.back()}, caught, nullptr);
            CHECK(caught.size() == 34 && caught == *items.pool("watch"));
            caught.clear();
            catchUp.resolve(items, watchIds, caught, nullptr);
            CHECK(caught.empty());
            // ...never for a pool with fewer ids than markers
            CHECK(items.poolItemCount("hoop") < items.pool("hoop")->size());
            catchUp.resolve(items, poolHashes("hoop"), caught, nullptr);
            CHECK(caught.empty());
            // A category counter reported without a position means the whole category is found
            uint32_t catId = 0;
            for (const auto& item : items.items()) {
                if (item.kind == 'n' && item.progressKey == "cat_37aacdeb") catId = item.hash;
            }
            CHECK(catId == 0x37AACDEBu);
            catchUp.resolve(items, {catId}, caught, nullptr);
            CHECK(caught.size() == 24 && caught == *items.pool("cat_37aacdeb"));
            caught.clear();
            catchUp.resolve(items, {catId}, caught, nullptr);
            CHECK(caught.empty());
            std::printf("[PASS] Catch-up at load: learnt markers, complete pools and categories\n");
        }

        std::printf("[PASS] Game sync: %zu game items resolve to markers, add-only marking\n", items.items().size());
    }
    std::printf("[PASS] Datasets loaded: Gamersky=%zu markers, MapGenie=%zu markers\n",
                st.data.gamersky.markers.size(), st.data.mapgenie.markers.size());

    // 5. Headless Direct2D + WIC IconAtlas + Native Overlay + 3-Tab Control Menu render test
    Microsoft::WRL::ComPtr<ID3D11Device> d3dDev;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3dCtx;
    D3D_FEATURE_LEVEL fl{};
    CHECK(SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr,
                                      D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                                      D3D11_SDK_VERSION, &d3dDev, &fl, &d3dCtx)));
    Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDev;
    CHECK(SUCCEEDED(d3dDev.As(&dxgiDev)));
    Microsoft::WRL::ComPtr<ID2D1Factory1> d2dFactory;
    D2D1_FACTORY_OPTIONS opts{};
    CHECK(SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1),
                                      &opts, reinterpret_cast<void**>(d2dFactory.GetAddressOf()))));
    Microsoft::WRL::ComPtr<ID2D1Device> d2dDev;
    CHECK(SUCCEEDED(d2dFactory->CreateDevice(dxgiDev.Get(), &d2dDev)));
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> d2dCtx;
    CHECK(SUCCEEDED(d2dDev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &d2dCtx)));

    D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        96.0f, 96.0f);
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> rt;
    CHECK(SUCCEEDED(d2dCtx->CreateBitmap(D2D1::SizeU(1920, 1080), nullptr, 0, bp, &rt)));
    d2dCtx->SetTarget(rt.Get());

    lmap::IconAtlasManager icons;
    CHECK(icons.init(assetsDir, d2dCtx.Get()));
    CHECK(icons.gamerskyAtlas() != nullptr && icons.mapgenieAtlas() != nullptr);
    std::printf("[PASS] WIC decoded Gamersky & MapGenie icon atlases\n");

    lmap::UiRenderer ui;
    CHECK(ui.init(d2dFactory.Get(), d2dCtx.Get()));

    lmap::PlayerTelemetry tel{};
    tel.valid = true;
    tel.wx = 1000.0;
    tel.wy = 500.0;
    tel.wz = 12.0;

    // Test passive native-map pin projection & hover card
    st.menuOpen = false;
    st.hoveredMarker = {lmap::MapSource::Gamersky, 0};
    ui.render(d2dCtx.Get(), st, icons, tel, 1920.0f, 1080.0f);
    CHECK(!st.visiblePins.empty());
    std::printf("[PASS] Native map projection rendered %zu visible markers in viewport\n", st.visiblePins.size());

    // Test every language across all 3 tabs, including the language and sync delay buttons.
    st.menuOpen = true;
    st.pinnedMarker = {lmap::MapSource::Gamersky, 0};
    bool foundSyncMinus = false, foundSyncPlus = false, foundLangBtn = false;
    for (auto lang : {lmap::UiLanguage::Zh, lmap::UiLanguage::En, lmap::UiLanguage::Fr}) {
        st.cfg.uiLanguage = lang;
        for (int t = 0; t < 3; ++t) {
            st.activeTab = static_cast<lmap::MenuTab>(t);
            ui.render(d2dCtx.Get(), st, icons, tel, 1920.0f, 1080.0f);
            CHECK(!st.buttons.empty());
            for (const auto& b : st.buttons) {
                if (b.id == lmap::BTN_LANG_TOGGLE) foundLangBtn = true;
                if (t == 2 && b.id == lmap::SET_SYNC_DELAY_MINUS) foundSyncMinus = true;
                if (t == 2 && b.id == lmap::SET_SYNC_DELAY_PLUS) foundSyncPlus = true;
            }
        }
    }
    CHECK(foundSyncMinus && foundSyncPlus && foundLangBtn);

    // Test optional nearby gameplay HUD
    st.nativeMap.active = false;
    st.menuOpen = false;
    st.cfg.showNearbyHud = true;
    ui.render(d2dCtx.Get(), st, icons, tel, 1920.0f, 1080.0f);

    ui.shutdown();
    icons.shutdown();
    CoUninitialize();
    std::printf("[PASS] All Direct2D render passes succeeded (NativeMap + 3-Tab Menu + DetailCard + NearbyHUD)\n");
    return 0;
}
