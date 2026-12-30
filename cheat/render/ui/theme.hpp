// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

// ROB RUN // menu theme.
//
// Flat graphite surfaces, one warm accent, hairline borders.  The accent only
// ever marks state (selected tab, switch on, slider fill), so nothing in the
// menu competes with the red/blue the ESP already draws over the game.
#pragma once

#include "imgui.h"

namespace rui {

// sw3yx menu theme: copied from the Worex "Quantum Deep Space" palette.
struct Palette {
    ImVec4 window    = ImColor(5, 8, 17, 255);
    ImVec4 sidebar   = ImColor(11, 16, 28, 255);
    ImVec4 card      = ImColor(15, 22, 38, 255);
    ImVec4 field     = ImColor(21, 31, 51, 255);
    ImVec4 field_hot = ImColor(29, 42, 68, 255);
    ImVec4 border    = ImColor(41, 52, 76, 255);
    ImVec4 divider   = ImColor(27, 37, 57, 255);
    ImVec4 accent    = ImColor(6, 182, 212, 255);
    ImVec4 accent_hi = ImColor(34, 211, 238, 255);
    ImVec4 green     = ImColor(16, 185, 129, 255);
    ImVec4 red       = ImColor(244, 63, 94, 255);
    ImVec4 text_hi   = ImColor(248, 250, 252, 255);
    ImVec4 text      = ImColor(148, 163, 184, 255);
    ImVec4 muted     = ImColor(100, 116, 139, 255);
    ImVec4 faint     = ImColor(70, 85, 110, 255);
    ImVec4 black     = ImColor(0, 0, 0, 255);
};

inline Palette col;

// Drawing happens in local 0..(win_w, win_h) space and the finished vertex
// buffer is shifted by origin, so every hit test can use the same coords.
inline ImVec2 origin(0.f, 0.f);

struct Metrics {
    float win_w   = 1060.f;
    float win_h   = 780.f;
    float sidebar = 210.f;
    float radius  = 14.f;

    float title_y  = 26.f;   // page title baseline
    float tab_y    = 62.f;   // sub-tab strip
    float div_y    = 100.f;  // hairline under the header

    float card_pad  = 14.f;
    float card_head = 44.f;  // title band inside a card

    float row       = 40.f;
    float row_slide = 52.f;
    float row_combo = 44.f;
    float row_kv    = 24.f;
    float row_note  = 18.f;
    float section_h = 30.f;
    float row_in    = 14.f;
    float row_r     = 8.f;
};

inline Metrics met;

namespace fonts {
inline ImFont* body     = nullptr;  // 15 px regular
inline ImFont* caption  = nullptr;  // 13 px regular
inline ImFont* micro    = nullptr;  // 10.5 px regular
inline ImFont* caps     = nullptr;  // 11 px bold, uppercase
inline ImFont* caps_big = nullptr;  // 15 px bold, uppercase
inline ImFont* title    = nullptr;  // 20 px bold
inline ImFont* display  = nullptr;  // 24 px bold
}

inline ImU32 u32(const ImVec4& c, float a = 1.f) {
    return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, c.w * a));
}

inline ImVec4 mix(const ImVec4& a, const ImVec4& b, float t) {
    t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
    return ImVec4(a.x + (b.x - a.x) * t,
                  a.y + (b.y - a.y) * t,
                  a.z + (b.z - a.z) * t,
                  a.w + (b.w - a.w) * t);
}

inline ImVec4 alpha(const ImVec4& c, float a) {
    return ImVec4(c.x, c.y, c.z, c.w * a);
}

} // namespace rui
