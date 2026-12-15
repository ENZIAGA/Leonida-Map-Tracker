#pragma once
#include <windows.h>

namespace lmap {

// Extended styles of the overlay window. Menu closed: the mouse must reach the game's window below.
// WS_EX_TRANSPARENT alone does not let it through to a window of another thread: without
// WS_EX_LAYERED, Windows sends the wheel (always for the window under the cursor) to the overlay.
// WS_EX_LAYERED stays on with the menu open, where the window takes the mouse again.
inline constexpr DWORD overlayExStyle(bool menuOpen) {
    constexpr DWORD base = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
                           WS_EX_LAYERED;
    return menuOpen ? base : base | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
}

// Sets the styles on the window (new or existing); the caller applies them with SWP_FRAMECHANGED.
inline void applyOverlayStyle(HWND hwnd, bool menuOpen) {
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, static_cast<LONG_PTR>(overlayExStyle(menuOpen)));
    SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);  // a layered window is not shown without it
}

}  // namespace lmap
