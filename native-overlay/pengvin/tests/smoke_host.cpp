// A stand-in for PengVIn that loads the built mod, runs its script and overlay for a few seconds without the
// game, opens the menu with its key and saves what the overlay drew (meshes, pictures, the mod's glyphs; PengVIn's
// text as boxes) as a raw RGBA picture. Checks: the entry point takes the host, the overlay window comes up, the
// menu draws its text with the mod's fonts, every character has a glyph (Chinese ones only if fc-match finds a CJK
// font), the menu takes PengVIn's input focus, and the mod stops cleanly.
// Usage: smoke_host <mod folder> <data folder> <picture out.rgba>   (the picture is 1920x1080)
#include <dlfcn.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "pengvin_mod.h"

namespace {

constexpr int kW = 1920, kH = 1080;

std::string str(pengvin_utf8_t s) { return std::string(reinterpret_cast<const char*>(s.data), s.len); }
pengvin_utf8_t utf8(const std::string& s) { return {reinterpret_cast<const uint8_t*>(s.data()), s.size()}; }

// ---------------------------------------------------------------- fibers, one thread each, run during the tick

struct Fiber {
    pengvin_fiber_fn entry;
    uintptr_t user;
    std::thread thread;
    std::mutex mtx;
    std::condition_variable cv;
    bool running = false;
    bool done = false;
    bool cancelled = false;
    std::chrono::steady_clock::time_point resumeAt{};  // as PengVIn, a wait lasts at least its time
};
std::vector<Fiber*> g_fibers;
thread_local Fiber* t_fiber = nullptr;

uint64_t fiberSpawn(uintptr_t, pengvin_fiber_fn entry, uintptr_t user) {
    auto* f = new Fiber{entry, user, {}, {}, {}, false, false, false, {}};
    f->thread = std::thread([f] {
        t_fiber = f;
        {
            std::unique_lock<std::mutex> lk(f->mtx);
            f->cv.wait(lk, [f] { return f->running; });
        }
        f->entry(f->user);
        std::lock_guard<std::mutex> lk(f->mtx);
        f->done = true;
        f->running = false;
        f->cv.notify_all();
    });
    f->thread.detach();
    g_fibers.push_back(f);
    return reinterpret_cast<uint64_t>(f);
}

bool fiberCancel(uintptr_t, uint64_t handle) {
    auto* f = reinterpret_cast<Fiber*>(handle);
    std::lock_guard<std::mutex> lk(f->mtx);
    f->cancelled = true;
    return true;
}

bool fiberWait(uintptr_t, double ms) {
    Fiber* f = t_fiber;
    if (!f) return false;
    std::unique_lock<std::mutex> lk(f->mtx);
    f->resumeAt = std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                                                          std::chrono::duration<double, std::milli>(ms));
    f->running = false;
    f->cv.notify_all();
    f->cv.wait(lk, [f] { return f->running && !f->cancelled; });
    return true;
}

void runFibers() {
    for (Fiber* f : g_fibers) {
        std::unique_lock<std::mutex> lk(f->mtx);
        if (f->done || f->cancelled || std::chrono::steady_clock::now() < f->resumeAt) continue;
        f->running = true;
        f->cv.notify_all();
        f->cv.wait(lk, [f] { return !f->running; });
    }
}

// ---------------------------------------------------------------- input

std::atomic<bool> g_keys[256];
std::atomic<bool> g_focus{false};
std::atomic<float> g_px{0}, g_py{0};
std::mutex g_typedMtx;
std::deque<uint32_t> g_typed;

bool focus(uintptr_t, bool on) {
    g_focus = on;
    return true;
}
void blockTitle(uintptr_t, uint32_t) {}
bool isKeyDown(uint8_t vk) { return g_keys[vk]; }
bool padState(uint32_t, pengvin_pad_t*) { return false; }
bool pointerPos(float* x, float* y) {
    *x = g_px;
    *y = g_py;
    return true;
}
void cursorVisible(uintptr_t, bool) {}
bool windowFocused() { return true; }
void wantText(uintptr_t, bool) {}
size_t drainTyped(uintptr_t, uint32_t* out, size_t cap) {
    std::lock_guard<std::mutex> lk(g_typedMtx);
    size_t n = 0;
    while (n < cap && !g_typed.empty()) {
        out[n++] = g_typed.front();
        g_typed.pop_front();
    }
    return n;
}

// ---------------------------------------------------------------- the overlay: a small rasterizer

struct Canvas {
    uint32_t w = 0, h = 0;
    std::vector<uint8_t> rgba;
};
std::map<uint32_t, Canvas> g_canvases;
uint32_t g_nextCanvas = 1;
std::vector<float> g_pixels(static_cast<size_t>(kW) * kH * 4);  // straight RGBA over the "game"
std::vector<std::array<float, 4>> g_clips;
int g_meshes = 0, g_texts = 0, g_textured = 0, g_glyphMeshes = 0;

void blend(int x, int y, const float c[4]) {
    float* p = &g_pixels[(static_cast<size_t>(y) * kW + x) * 4];
    const float a = std::clamp(c[3], 0.0f, 1.0f);
    for (int i = 0; i < 3; ++i) p[i] = c[i] * a + p[i] * (1 - a);
}

bool clipped(int x, int y) {
    for (const auto& c : g_clips) {
        if (x + 0.5f < c[0] || y + 0.5f < c[1] || x + 0.5f >= c[0] + c[2] || y + 0.5f >= c[1] + c[3]) return true;
    }
    return false;
}

void sample(const Canvas& c, float u, float v, float out[4]) {
    const float x = std::clamp(u * c.w - 0.5f, 0.0f, c.w - 1.0f), y = std::clamp(v * c.h - 0.5f, 0.0f, c.h - 1.0f);
    const uint32_t x0 = static_cast<uint32_t>(x), y0 = static_cast<uint32_t>(y);
    const uint32_t x1 = std::min(x0 + 1, c.w - 1), y1 = std::min(y0 + 1, c.h - 1);
    const float tx = x - x0, ty = y - y0;
    for (int i = 0; i < 4; ++i) {
        auto at = [&](uint32_t px, uint32_t py) { return c.rgba[(static_cast<size_t>(py) * c.w + px) * 4 + i] / 255.0f; };
        out[i] = (at(x0, y0) * (1 - tx) + at(x1, y0) * tx) * (1 - ty) + (at(x0, y1) * (1 - tx) + at(x1, y1) * tx) * ty;
    }
}

void drawMesh(uintptr_t, uint32_t canvas, const pengvin_mesh_vertex_t* v, size_t, const uint32_t* idx, size_t count) {
    ++g_meshes;
    const Canvas* tex = nullptr;
    if (canvas) {
        auto it = g_canvases.find(canvas);
        if (it == g_canvases.end()) return;
        tex = &it->second;
        ++g_textured;
        if (tex->w == 1024 && tex->h == 1024) ++g_glyphMeshes;  // the mod's glyph atlas
    }
    for (size_t t = 0; t + 2 < count; t += 3) {
        const pengvin_mesh_vertex_t& a = v[idx[t]];
        const pengvin_mesh_vertex_t& b = v[idx[t + 1]];
        const pengvin_mesh_vertex_t& c = v[idx[t + 2]];
        const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
        const int x1 = std::min(kW - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));
        const int y0 = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
        const int y1 = std::min(kH - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                const float w0 = ((b.x - px) * (c.y - py) - (b.y - py) * (c.x - px)) / area;
                const float w1 = ((c.x - px) * (a.y - py) - (c.y - py) * (a.x - px)) / area;
                const float w2 = 1 - w0 - w1;
                if (w0 < 0 || w1 < 0 || w2 < 0 || clipped(x, y)) continue;
                float col[4] = {a.r * w0 + b.r * w1 + c.r * w2, a.g * w0 + b.g * w1 + c.g * w2,
                                a.b * w0 + b.b * w1 + c.b * w2, a.a * w0 + b.a * w1 + c.a * w2};
                if (tex) {
                    float s[4];
                    sample(*tex, a.u * w0 + b.u * w1 + c.u * w2, a.v * w0 + b.v * w1 + c.v * w2, s);
                    for (int i = 0; i < 4; ++i) col[i] *= s[i];
                }
                blend(x, y, col);
            }
        }
    }
}

void measure(uintptr_t, pengvin_utf8_t text, float scale, float* w, float* h) {
    size_t chars = 0;
    for (size_t i = 0; i < text.len; ++i) chars += (text.data[i] & 0xC0) != 0x80;
    *w = static_cast<float>(chars) * 8.0f * scale;
    *h = 18.0f * scale;
}

// Text as a box of its measured size, a little lighter than its colour
void text(uintptr_t ctx, float x, float y, pengvin_utf8_t t, float scale, float r, float g, float b, float a, int32_t align) {
    ++g_texts;
    float w = 0, h = 0;
    measure(ctx, t, scale, &w, &h);
    if (align == 1) x -= w / 2;
    if (align == 2) x -= w;
    const float col[4] = {r, g, b, a * 0.55f};
    for (int py = static_cast<int>(y + h * 0.2f); py < static_cast<int>(y + h * 0.8f); ++py) {
        for (int px = static_cast<int>(x); px < static_cast<int>(x + w); ++px) {
            if (px >= 0 && py >= 0 && px < kW && py < kH && !clipped(px, py)) blend(px, py, col);
        }
    }
}

void pushClip(uintptr_t, float x, float y, float w, float h) { g_clips.push_back({x, y, w, h}); }
void popClip(uintptr_t) {
    if (!g_clips.empty()) g_clips.pop_back();
}
uint32_t canvasCreate(uintptr_t, uint32_t w, uint32_t h) {
    if (w == 0 || h == 0 || w > 2048 || h > 2048) return 0;
    g_canvases[g_nextCanvas] = Canvas{w, h, std::vector<uint8_t>(static_cast<size_t>(w) * h * 4)};
    return g_nextCanvas++;
}
int32_t canvasUpdate(uintptr_t, uint32_t id, const uint8_t* rgba, size_t len, uint32_t stride) {
    auto it = g_canvases.find(id);
    if (it == g_canvases.end() || stride != it->second.w * 4 || len < it->second.rgba.size()) return -1;
    std::memcpy(it->second.rgba.data(), rgba, it->second.rgba.size());
    return 1;  // as PengVIn: nonzero when done
}
void canvasDestroy(uintptr_t, uint32_t id) { g_canvases.erase(id); }

void clearPicture() {
    for (size_t i = 0; i < g_pixels.size(); i += 4) {
        const size_t px = i / 4;
        const bool light = ((px % kW) / 40 + (px / kW) / 40) % 2;  // the "game": a grey checker
        g_pixels[i] = g_pixels[i + 1] = g_pixels[i + 2] = light ? 0.45f : 0.35f;
        g_pixels[i + 3] = 1;
    }
    g_meshes = g_texts = g_textured = g_glyphMeshes = 0;
}

// ---------------------------------------------------------------- the rest of the host

// Characters no font has, Chinese ones apart; Chinese ones count only if a CJK font was found
std::atomic<int> g_missingGlyphs{0}, g_missingCjk{0};
std::atomic<bool> g_noCjkFont{false};

bool isCjk(unsigned long cp) {
    return (cp >= 0x2E80 && cp <= 0x9FFF) || (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0xFE30 && cp <= 0xFE4F) ||
           (cp >= 0xFF00 && cp <= 0xFFEF) || cp >= 0x20000;
}

void hostLog(uintptr_t, pengvin_log_level_t level, pengvin_utf8_t msg) {
    const std::string text = str(msg);
    std::printf("[log %u] %s\n", level, text.c_str());
    if (text.find("no CJK font found") != std::string::npos) g_noCjkFont = true;
    const size_t at = text.find("no font has U+");
    if (at != std::string::npos) {
        const unsigned long cp = std::strtoul(text.c_str() + at + 14, nullptr, 16);
        ++(isCjk(cp) ? g_missingCjk : g_missingGlyphs);
    }
}
void hostToast(uintptr_t, pengvin_utf8_t msg, uint32_t) { std::printf("[toast] %s\n", str(msg).c_str()); }
bool nativeExists(uint64_t) { return false; }
bool nativeInvoke(uint64_t, const uint64_t*, size_t, uint64_t* results, size_t cap) {
    std::memset(results, 0, cap * sizeof(uint64_t));
    return true;
}
bool runGuarded(uintptr_t, pengvin_guarded_fn fn, uintptr_t arg, uint32_t*, uintptr_t*) {
    fn(arg);
    return true;
}
void outputSize(uintptr_t, uint32_t* w, uint32_t* h) {
    *w = kW;
    *h = kH;
}
bool playPcm(uintptr_t, uint32_t, uint32_t rate, uint16_t channels, const float*, size_t n, float) {
    std::printf("[audio] %zu samples at %u Hz, %u channel(s)\n", n, rate, channels);
    return true;
}
void clipStop(uintptr_t, uint32_t) {}
// Only fc-match runs, with which the mod looks for a CJK font; anything else is refused
int32_t runProgram(uintptr_t, const pengvin_program_run_t* run, pengvin_program_started_t* started) {
    if (std::strcmp(run->argv[0], "fc-match") != 0) {
        std::printf("[program] %s (refused in the test)\n", run->argv[0]);
        return 38;  // ENOSYS
    }
    int out[2];
    if (pipe(out) != 0) return errno;
    const pid_t pid = fork();
    if (pid == 0) {
        dup2(out[1], 1);
        close(out[0]);
        close(out[1]);
        execvp(run->argv[0], const_cast<char* const*>(run->argv));
        _exit(127);
    }
    const int err = errno;
    close(out[1]);
    if (pid < 0) {
        close(out[0]);
        return err;
    }
    started->pid = static_cast<uint32_t>(pid);
    started->output = out[0];
    started->errors = -1;
    return 0;
}

int failures = 0;
void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: %s <mod folder> <data folder> <picture out.rgba>\n", argv[0]);
        return 2;
    }
    const std::string modDir = argv[1], dataDir = argv[2];
    void* lib = dlopen((modDir + "/libleonida_map_tracker.so").c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        std::fprintf(stderr, "dlopen: %s\n", dlerror());
        return 1;
    }
    auto entry = reinterpret_cast<pengvin_mod_entry_fn>(dlsym(lib, PENGVIN_MOD_ENTRY_SYMBOL));
    check(entry != nullptr, "the library exports pengvin_mod_entry");
    if (!entry) return 1;

    static pengvin_host_api_t host{};
    host.abi_version = PENGVIN_MOD_ABI_VERSION;
    host.size = sizeof(host);
    host.mod_id = PENGVIN_UTF8_LIT("leonida-map-tracker");
    host.data_dir = utf8(dataDir);
    host.mod_dir = utf8(modDir);
    host.log = hostLog;
    host.toast = hostToast;
    host.natives.exists = nativeExists;
    host.natives.invoke = nativeInvoke;
    host.memory_ext.run_guarded = runGuarded;
    host.memory_ext.output_size = outputSize;
    host.input.focus = focus;
    host.input.block_title = blockTitle;
    host.input.is_key_down = isKeyDown;
    host.input.pad_state = padState;
    host.input.pointer_pos = pointerPos;
    host.input.set_cursor_visible = cursorVisible;
    host.input.window_focused = windowFocused;
    host.input_ext.set_want_text = wantText;
    host.input_ext.drain_typed = drainTyped;
    host.fibers.spawn = fiberSpawn;
    host.fibers.cancel = fiberCancel;
    host.fibers.wait = fiberWait;
    host.audio.clip_play_pcm = playPcm;
    host.audio.clip_stop = clipStop;
    host.programs.run = runProgram;

    static pengvin_overlay_t surface{};
    surface.size = sizeof(surface);
    surface.width = kW;
    surface.height = kH;
    surface.text = text;
    surface.measure = measure;
    surface.push_clip = pushClip;
    surface.pop_clip = popClip;
    surface.canvas_create = canvasCreate;
    surface.canvas_update = canvasUpdate;
    surface.canvas_destroy = canvasDestroy;
    surface.draw_mesh = drawMesh;

    pengvin_mod_callbacks_t cb{};
    check(entry(&host, &cb), "the mod starts");
    check(cb.tick && cb.overlay && cb.on_key && cb.on_mouse && cb.shutdown, "it gives its callbacks");

    auto frame = [&] {
        cb.tick(cb.user, 0, 1.0 / 60.0, true);
        runFibers();
        clearPicture();
        cb.overlay(cb.user, &surface);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    };
    for (int i = 0; i < 120; ++i) frame();
    check(g_meshes == 0 && g_texts == 0, "nothing is drawn while the map and the menu are closed");

    // The menu key: N, as ViceHook's keyboard handler and the key state both see it
    auto pressMenuKey = [&] {
        g_keys['N'] = true;
        cb.on_key(cb.user, 'N', true, 0, 0);
        for (int i = 0; i < 3; ++i) frame();
        g_keys['N'] = false;
        cb.on_key(cb.user, 'N', false, 0, 0);
    };
    pressMenuKey();
    for (int i = 0; i < 90 && !(g_focus && g_meshes > 0); ++i) frame();
    for (int i = 0; i < 30; ++i) frame();  // icons and text settle
    check(g_focus, "the open menu holds PengVIn's input focus");
    check(g_meshes > 0, "the menu draws shapes");
    check(g_glyphMeshes > 0, "the menu draws text with the mod's glyph atlas");
    check(g_texts == 0, "no text goes through PengVIn's font");
    std::printf("last frame: %d meshes (%d with a picture, %d of text), %d texts, %zu canvases\n", g_meshes, g_textured, g_glyphMeshes,
                g_texts, g_canvases.size());

    if (FILE* f = std::fopen(argv[3], "wb")) {
        std::vector<uint8_t> bytes(g_pixels.size());
        for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = static_cast<uint8_t>(std::lround(std::clamp(g_pixels[i], 0.0f, 1.0f) * 255));
        std::fwrite(bytes.data(), 1, bytes.size(), f);
        std::fclose(f);
    }

    // Escape closes the menu (sent to the window while it has the focus)
    check(cb.on_key(cb.user, 0x1B, true, 0, 0), "Escape on the open menu is the mod's");
    cb.on_key(cb.user, 0x1B, false, 0, 0);
    for (int i = 0; i < 20 && g_focus; ++i) frame();
    check(!g_focus, "closing the menu gives the input back");
    check(!cb.on_key(cb.user, 'W', true, 0, 0), "keys go to the game again");
    cb.on_key(cb.user, 'W', false, 0, 0);
    for (int i = 0; i < 30; ++i) frame();  // the key is ignored for a moment after a capture

    // Opened again: the mouse over it, a click and some typing
    pressMenuKey();
    for (int i = 0; i < 60 && !g_focus; ++i) frame();
    check(g_focus, "the menu opens again");
    g_px = 960;
    g_py = 540;
    for (int i = 0; i < 5; ++i) frame();
    check(cb.on_mouse(cb.user, 1, 0, 0, 0), "a click on the open menu is the mod's");
    cb.on_mouse(cb.user, 0, 0, 0, 0);
    check(!g_focus || cb.on_mouse(cb.user, 0, 0, 0, -1), "the wheel on the open menu is the mod's");
    {
        std::lock_guard<std::mutex> lk(g_typedMtx);
        for (char32_t c : std::u32string(U"é中")) g_typed.push_back(static_cast<uint32_t>(c));
    }
    for (int i = 0; i < 10; ++i) frame();

    const auto t0 = std::chrono::steady_clock::now();
    cb.shutdown(cb.user);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("shutdown took %.0f ms\n", ms);
    check(ms < 1500, "the mod stops quickly");
    check(g_missingGlyphs == 0, "every character drawn has a glyph");
    if (g_noCjkFont) std::printf("no CJK font: %d Chinese character(s) without a glyph not counted\n", g_missingCjk.load());
    else check(g_missingCjk == 0, "every Chinese character drawn has a glyph");
    std::printf("%s\n", failures ? "SMOKE TEST FAILED" : "smoke test passed");
    std::fflush(stdout);
    std::_Exit(failures ? 1 : 0);  // the cancelled script's thread stays parked: no unloading here
}
