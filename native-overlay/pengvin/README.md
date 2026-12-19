# Leonida-Map-Tracker for PengVIn

PengVIn (shared over [Radicle](https://radicle.xyz)) runs the game natively on Linux, the same build the mod
knows (1.0.2.1, `1794606036`), and loads native mods: `.so` libraries with a C interface (`sdk/pengvin_mod.h`).
This folder builds the mod as one of them, from `native-overlay/src` **unchanged**.

Experimental: built and tested without the game (below), not yet confirmed in the game.

## How it works

The sources are compiled against stand-ins for the Windows headers they include (`include/`), and the part of
Windows they call is done with PengVIn's interface (`src/`):

| Windows / ViceHook | PengVIn |
|---|---|
| `DllMain`, the plugin folder beside the `.asi` | `pengvin_mod_entry`; the folder is `LeonidaMap` in the mod's data folder |
| ViceHook's script, `scriptWait` | a PengVIn fiber on the script thread, `fibers.wait` |
| ViceHook's natives (`nativeInit`, `nativePush64`, `nativeCall`) | `natives.invoke` |
| ViceHook's keyboard handler, `blockGameInput`, pad, notifications, log | `on_key`, `input.block_title`, `input.pad_state`, `toast`, `log` |
| `__try` / `__except` around reads of the game's memory | `memory_ext.run_guarded` |
| the overlay window and its messages | the overlay window takes PengVIn's exclusive input focus while the menu is open; keys, typed text, mouse and wheel become its messages |
| Direct2D drawing, DirectWrite text, WIC pictures, the swap chain | each frame is recorded as triangles in output pixels (with a one-pixel fading edge for antialiasing) and text boxes; `Present` hands it to PengVIn's overlay callback, which draws it with `draw_mesh` and lays out the text with PengVIn's font; pictures become canvases, in halved sizes for icons drawn small |
| `PlaySoundW` (collect chime), `ShellExecuteW` (links), WinHTTP (update check) | `audio.clip_play_pcm`, `xdg-open` and `curl` started through `programs.run` (with the network: `curl` for the update check, when the player agreed to it, and `xdg-open` for http(s) links, as the browser has it on Windows) |

What is not there: pasting into the search box (no clipboard), the font's family and weight (PengVIn's font),
pre-drawn pin sprites (pins are drawn directly), and the copied window of Proton (not needed).

## Building

g++ 12 or later (or clang++ 15 or later):

```sh
native-overlay/pengvin/build.sh            # or --debug; CXX, CXXFLAGS and LDFLAGS are used
native-overlay/pengvin/tests/smoke.sh      # loads the built mod into a stand-in for PengVIn
```

`dist/leonida-map-tracker/` is the mod's folder: `mod.toml`, `libleonida_map_tracker.so` and `LeonidaMap/`
(the shipped data and icons, copied into the data folder at each start, except the files changed there since
the last copy; settings, progress and presets stay there). Copy it into PengVIn's mods folder and turn it on
in the launcher's **Mods** tab.

The smoke test starts the mod without the game, opens its menu with `N`, checks that it draws, takes and gives
back the input focus and stops in time, and leaves the menu as drawn in `build/smoke_menu.rgba`.

## Licences

The code of this folder is MIT, as the rest of the mod. `sdk/pengvin_mod.h` is PengVIn's, under
**GPL-3.0-or-later** ([licenses/GPL-3.0.txt](../../licenses/GPL-3.0.txt)): the Linux library built with it is
distributed under GPL-3.0-or-later as a whole. `third_party/stb_image.h` is Sean Barrett's, MIT or public domain.
