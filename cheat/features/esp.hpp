// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once
#include <vector>
#include <string>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
#include "../util/math.hpp"
#include "../game/sdk.hpp"

struct ImDrawList;

struct EspConfig {
    bool enabled = true;

    bool box = true;
    int box_style = 0;
    bool box_fill = false;
    float box_rounding = 0.f;

    bool skeleton = true;
    bool skeleton_limbs = true;
    bool head_circle = true;
    float skel_distance = 150.f;

    bool head_dot = false;
    bool cat_ears = false;

    // Relationship visibility filters (old show_clan / show_police).
    bool clan = true;
    bool police = true;

    bool name = true;
    bool role = true;
    bool vehicle = false;
    bool radar_world = false;
    bool distance = true;
    bool weapon = true;
    bool health_num = false;
    bool weapon_icon = false;
    bool armor = true;
    bool crouch = false;

    bool health_bar = false;
    float hp_bar_width = 4.f;
    bool hp_gradient = true;
    int hp_thresh_high = 60;
    int hp_thresh_mid = 30;
    float hp_high[4] = { 0.36f, 0.86f, 0.45f, 1.f };
    float hp_mid[4]  = { 0.96f, 0.80f, 0.25f, 1.f };
    float hp_low[4]  = { 0.95f, 0.30f, 0.28f, 1.f };

    bool tracers = false;
    int tracer_origin = 0;

    // Off-screen direction arrows.
    bool  arrows = false;
    float arrow_size = 13.f;
    float arrow_color[4] = { 0.90f, 0.92f, 0.97f, 1.f };

    bool team_check = false;
    bool show_dead = true;
    bool draw_local = false;
    float max_distance = 300.f;
    float line_w = 1.f;

    // Player chams: skins the shared character mesh to each live rig.
    bool  chams_enabled = true;
    bool  chams_override_color = false;
    float chams_color[4] = { 0.34f, 0.66f, 1.0f, 1.0f };
    float chams_opacity = 0.40f;
    float chams_distance = 0.f;   // 0 = Max ESP Distance

    float color[4] = { 0.85f, 0.35f, 0.72f, 1.0f };
    float local_color[4] = { 0.38f, 0.68f, 0.96f, 1.f };
    bool  override_element_colors = false;
    float box_color[4]        = { 0.85f, 0.35f, 0.72f, 1.f };
    float box_color2[4]       = { 0.38f, 0.68f, 0.96f, 1.f };
    float skel_color[4]       = { 0.96f, 0.97f, 0.99f, 1.f };
    float skel_color2[4]      = { 0.90f, 0.92f, 0.96f, 1.f };
    float head_dot_color[4]   = { 0.72f, 0.56f, 0.38f, 1.f };
    float head_dot_color2[4]  = { 0.85f, 0.60f, 0.34f, 1.f };
    float view_angle_col[4]   = { 0.46f, 0.42f, 0.68f, 1.f };
    bool  radar_enabled = true;
    float radar_size    = 170.f;
    float radar_range   = 150.f;
    bool  radar_names   = false;
    bool  radar_dist    = false;
    bool  radar_rotate  = true;
    float radar_x       = -1.f;
    float radar_y       = 24.f;

    bool role_filter[7] = { true, true, true, true, true, true, true };
    float role_color[7][4] = {
        { 0.45f, 0.85f, 0.62f, 1.f },
        { 0.42f, 0.90f, 0.34f, 1.f },
        { 1.00f, 0.32f, 0.22f, 1.f },
        { 0.30f, 0.58f, 1.00f, 1.f },
        { 1.00f, 0.48f, 0.82f, 1.f },
        { 0.42f, 0.86f, 0.95f, 1.f },
        { 0.95f, 0.90f, 0.42f, 1.f },
    };
};

struct EspDraw {
    struct Box { float x1, y1, x2, y2; float r, g, b, a; float thickness; bool filled; float rounding = 0.f; };
    struct Text { float x, y; char buf[96]; float r, g, b, a; bool centered; bool boxed; float size = 0.f; bool outline = true; };
    struct Line { float x1, y1, x2, y2; float r, g, b, a; float thickness; };
    struct Circle { float x, y, radius; float r, g, b, a; float thickness; bool filled; };
    struct Tri { float x1, y1, x2, y2, x3, y3; float r, g, b, a; };
    struct Grad { float x1, y1, x2, y2; float r1, g1, b1, a1; float r2, g2, b2, a2; };
    struct Img { float x, y, w, h; float a; char item[40]; };
    struct Badge { float x, y; char buf[40]; float r, g, b, a; };

    std::vector<Box> boxes;
    std::vector<Text> texts;
    std::vector<Line> lines;
    std::vector<Circle> circles;
    std::vector<Tri> tris;
    std::vector<Grad> grads;
    std::vector<Img> imgs;
    std::vector<Badge> badges;

    int skel_drawn = 0;
    int skel_no_data = 0;
    int skel_proj = 0;
    int skel_range = 0;
    int skel_refonly = 0;
    int skip_local = 0;
    int skip_dead = 0;
    int skip_team = 0;
    int skip_dist = 0;
    int skip_role = 0;
    int skip_w2s = 0;
};

inline void weapon_label(const char* id, char* out, size_t cap) {
    out[0] = 0;
    if (!id || !id[0] || cap < 2) return;
    size_t n = 0;
    for (; id[n] && n < 22 && n < cap - 1; n++) {
        char c = id[n];
        if (c == '_') break;
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        out[n] = c;
    }
    out[n] = 0;
}

// Old palette slots (menu_webview defaults), returned as 0..1 floats.
inline void rr_slot_rgb(int i, float& r, float& g, float& b) {
    static const unsigned char kSlots[15][3] = {
        {  86, 168, 255 }, { 255,  86,  86 }, { 120, 255, 140 }, {  86, 255, 246 },
        { 158, 158, 158 }, { 255, 255, 255 }, { 255, 255, 255 }, { 255, 255, 255 },
        { 255, 255, 255 }, { 255, 255, 255 }, { 255, 255, 255 }, { 120, 255, 140 },
        { 255, 176,  66 }, { 139,  92, 246 }, { 220, 220, 220 },
    };
    if (i < 0 || i >= 15) i = 6;
    r = kSlots[i][0] / 255.f;
    g = kSlots[i][1] / 255.f;
    b = kSlots[i][2] / 255.f;
}

// Old rr_draw.c role_color / player_color.
inline void rr_player_color_role(const Entity& e, const std::string& role, float out[3]) {
    if (e.relationships & kRelClan) {
        out[0] = 218.f / 255.f; out[1] = 153.f / 255.f; out[2] = 255.f / 255.f;
        return;
    }
    if (e.relationships & kRelPolice) {
        out[0] = 86.f / 255.f; out[1] = 255.f / 255.f; out[2] = 246.f / 255.f;
        return;
    }
    if (e.dead) {
        rr_slot_rgb(5, out[0], out[1], out[2]);
        return;
    }
    if (role_contains_ci(role, "cop")) {
        out[0] = 90.f / 255.f; out[1] = 170.f / 255.f; out[2] = 255.f / 255.f; return;
    }
    if (role_contains_ci(role, "robber")) {
        out[0] = 255.f / 255.f; out[1] = 86.f / 255.f; out[2] = 86.f / 255.f; return;
    }
    if (role_contains_ci(role, "hubber") || role_contains_ci(role, "civilian")) {
        out[0] = 220.f / 255.f; out[1] = 220.f / 255.f; out[2] = 220.f / 255.f; return;
    }
    if (role_contains_ci(role, "citizen")) {
        out[0] = 200.f / 255.f; out[1] = 230.f / 255.f; out[2] = 200.f / 255.f; return;
    }
    rr_slot_rgb(0, out[0], out[1], out[2]);
}

inline void rr_player_color(const Entity& e, float out[3]) {
    rr_player_color_role(e, entity_role_ref(e), out);
}

class Esp {
public:
    void build(EspDraw& d, const std::vector<Entity>& entities, const Vec3& local_pos,
               const Matrix4x4& view, int w, int h, const EspConfig& cfg,
               const std::vector<WorldCar>* cars = nullptr) const {
        d.boxes.clear();
        d.texts.clear();
        d.lines.clear();
        d.circles.clear();
        d.tris.clear();
        d.grads.clear();
        d.imgs.clear();
        d.badges.clear();
        d.skel_drawn = d.skel_no_data = d.skel_proj = d.skel_range = d.skel_refonly = 0;
        d.skip_local = d.skip_dead = d.skip_team = d.skip_dist = d.skip_role = d.skip_w2s = 0;
        if (!cfg.enabled) return;

        const size_t n = entities.size();
        if (d.lines.capacity() < n * 14)  d.lines.reserve(n * 14);
        if (d.texts.capacity() < n * 10)  d.texts.reserve(n * 10);
        if (d.boxes.capacity() < n * 4)   d.boxes.reserve(n * 4);
        if (d.circles.capacity() < n * 4) d.circles.reserve(n * 4);
        if (d.tris.capacity() < n * 4)    d.tris.reserve(n * 4);
        if (d.grads.capacity() < n * 8)   d.grads.reserve(n * 8);
        if (d.imgs.capacity() < n)        d.imgs.reserve(n);
        if (d.badges.capacity() < n * 2)  d.badges.reserve(n * 2);

        const float maxd = cfg.max_distance > 1.f ? cfg.max_distance : 600.f;
        const float fw = (float)w, fh = (float)h;
        const float line_w = std::max(1.f, std::min(4.f, cfg.line_w));
        const float th_high = (float)cfg.hp_thresh_high / 100.f;
        const float th_mid = (float)cfg.hp_thresh_mid / 100.f;
        const unsigned rel_allowed = (cfg.clan ? kRelClan : 0u) | (cfg.police ? kRelPolice : 0u);

        int local_team = 0;
        bool have_local = false;
        for (const auto& e : entities) {
            if (e.local) { local_team = e.team; have_local = true; break; }
        }

        // Old show_self diagnostic at the top-left corner.
        if (cfg.draw_local) {
            const Entity* self = nullptr;
            for (const auto& e0 : entities) {
                if (e0.local) { self = &e0; break; }
            }
            EspDraw::Text t{};
            t.x = 12.f; t.y = 12.f;
            t.r = 227.f / 255.f; t.g = 215.f / 255.f; t.b = 252.f / 255.f;
            t.a = 1.f; t.centered = false; t.size = 12.f;
            std::snprintf(t.buf, sizeof(t.buf), "%s",
                          !self ? "SELF: unavailable" :
                          (self->hidden_in_object ? "SELF: hiding object detected"
                                                  : "SELF: no hiding object detected"));
            d.texts.push_back(t);
        }

        const float white[3] = { 1.f, 1.f, 1.f };

        for (const auto& e : entities) {
            if (e.local && !cfg.draw_local) { d.skip_local++; continue; }
            if (e.dead && !cfg.show_dead) { d.skip_dead++; continue; }
            if (cfg.team_check && have_local && !e.local && e.team == local_team) { d.skip_team++; continue; }
            if ((e.relationships & ~rel_allowed) != 0u) { d.skip_role++; continue; }

            const float dist = local_pos.distance(e.position);
            if (dist > maxd) { d.skip_dist++; continue; }

            const std::string& rtxt = entity_role_ref(e);
            float col[3];
            rr_player_color_role(e, rtxt, col);
            const float alpha = e.dead ? 0.60f : 1.0f;   // downed players dim to 60%
            float skel_col[3] = { col[0], col[1], col[2] };
            float head_col[3] = { col[0], col[1], col[2] };
            float name_col[3] = { white[0], white[1], white[2] };
            if (cfg.override_element_colors) {
                auto use4 = [](float dst[3], const float src[4]) {
                    dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2];
                };
                if (e.local) use4(col, cfg.local_color);
                else if (e.dead) use4(col, cfg.box_color2);
                else use4(col, cfg.box_color);
                use4(skel_col, e.local ? cfg.skel_color : cfg.skel_color2);
                use4(head_col, e.dead ? cfg.head_dot_color2 : cfg.head_dot_color);
                use4(name_col, cfg.local_color);
            }

            // Old feet/head geometry: world_to_screen of origin and head.
            Vec3 top = e.head;
            if (!std::isfinite(top.x) || !std::isfinite(top.y) || !std::isfinite(top.z))
                top = Vec3{ e.position.x, e.position.y + e.height, e.position.z };
            if (e.in_vehicle && e.sb_ok == 0u)
                top = Vec3{ e.position.x, e.position.y + 1.45f, e.position.z };

            Vec2 feet_s{}, head_s{};
            const bool feet_ok = world_to_screen(e.position, feet_s, view, w, h);
            const bool head_ok = world_to_screen(top, head_s, view, w, h);
            if ((!feet_ok && !head_ok) || !std::isfinite(feet_s.x) || !std::isfinite(feet_s.y) ||
                !std::isfinite(head_s.x) || !std::isfinite(head_s.y)) { d.skip_w2s++; continue; }

            const float fx = feet_s.x, fy = feet_s.y;
            const float hx = head_s.x, hy = head_s.y;
            float bh = std::fabs(fy - hy);
            if (bh < 4.f) bh = 4.f;
            if (e.in_vehicle && bh > 420.f) bh = 420.f;
            float bw = bh * (e.in_vehicle ? 1.30f : 0.52f) + std::fabs(hx - fx);
            const float bx = (fx + hx) * 0.5f - bw * 0.5f;
            const float by = std::min(hy, fy);
            if (bx < -200.f || bx > fw + 200.f || by < -200.f || by > fh + 200.f) continue;

            const float cx = (bx + bw * 0.5f);

            // --- old corner_box: 8 segments only ---------------------------
            if (cfg.box) {
                if (cfg.box_fill) {
                    d.boxes.push_back({ bx, by, bx + bw, by + bh, col[0], col[1], col[2],
                                        0.10f, 0.f, true, cfg.box_rounding });
                }
                float clx = bw * 0.28f, cly = bh * 0.28f;
                if (clx < 3.f) clx = 3.f;
                if (cly < 3.f) cly = 3.f;
                const float l = bx, t = by, r = bx + bw, b = by + bh;
                auto seg = [&](float x1, float y1, float x2, float y2) {
                    d.lines.push_back({ x1, y1, x2, y2, col[0], col[1], col[2], alpha, line_w });
                };
                seg(l, t, l + clx, t);
                seg(l, t, l, t + cly);
                seg(r, t, r - clx, t);
                seg(r, t, r, t + cly);
                seg(l, b, l + clx, b);
                seg(l, b, l, b - cly);
                seg(r, b, r - clx, b);
                seg(r, b, r, b - cly);
            }

            // --- old show_head: filled head marker at the actual head point -
            if (cfg.head_circle) {
                float r = bw * 0.11f;
                if (r < 2.f) r = 2.f;
                if (r > 9.f) r = 9.f;
                d.circles.push_back({ hx, hy, r, head_col[0], head_col[1], head_col[2], alpha, 0.f, true });
            }

            // --- old skeleton: body joints only, hidden/seated rules --------
            const uint32_t full_mask = (1u << 23) - 1u;
            const bool full_rig = (e.sb_ok & full_mask) == full_mask;
            if (cfg.skeleton && (!e.in_vehicle || full_rig) && e.hidden_in_object == 0 &&
                (cfg.skel_distance <= 0.f || dist <= cfg.skel_distance)) {
                const size_t lines_before = d.lines.size();
                const size_t circ_before = d.circles.size();

                if (e.sb_ok != 0u) {
                    Vec2 sp[23];
                    bool sv[23];
                    const int max_pairs = cfg.skeleton_limbs ? 21 : 4;
                    uint32_t need = 0u;
                    for (int k = 0; k < max_pairs; k++)
                        need |= (1u << kSkelPairs[k][0]) | (1u << kSkelPairs[k][1]);
                    for (int i = 0; i < 23; i++)
                        sv[i] = ((e.sb_ok >> i) & 1u) != 0u && ((need >> i) & 1u) != 0u &&
                                world_to_screen(e.sb[i], sp[i], view, w, h);
                    for (int k = 0; k < max_pairs; k++) {
                        const int a = kSkelPairs[k][0], b2 = kSkelPairs[k][1];
                        if (!sv[a] || !sv[b2]) continue;
                        if (e.sb[a].distance(e.sb[b2]) < 0.005f) continue;
                        d.lines.push_back({ sp[a].x, sp[a].y, sp[b2].x, sp[b2].y,
                                            skel_col[0], skel_col[1], skel_col[2], alpha, line_w });
                    }
                } else if (e.has_skeleton && e.spine.size() == 6) {
                    Vec2 pts[6];
                    bool v[6];
                    int nproj = 0;
                    for (int i = 0; i < 6; i++) {
                        v[i] = world_to_screen(e.spine[(size_t)i], pts[i], view, w, h);
                        if (v[i]) nproj++;
                    }
                    if (nproj < 2) d.skel_proj++;
                    if (nproj >= 2) {
                        d.skel_drawn++;
                        for (int i = 1; i < 6; i++) {
                            if (!v[i - 1] || !v[i]) continue;
                            if (e.spine[(size_t)i].distance(e.spine[(size_t)i - 1]) < 0.005f) continue;
                            d.lines.push_back({ pts[i - 1].x, pts[i - 1].y, pts[i].x, pts[i].y,
                                                skel_col[0], skel_col[1], skel_col[2], alpha, line_w });
                        }
                        if (!e.has_limbs && v[2] && v[3] &&
                            (std::fabs(pts[2].x - pts[3].x) > 1.f || std::fabs(pts[2].y - pts[3].y) > 1.f)) {
                            d.lines.push_back({ pts[2].x - bw * 0.30f, pts[2].y,
                                                pts[2].x + bw * 0.30f, pts[2].y,
                                                skel_col[0], skel_col[1], skel_col[2], alpha, line_w * 0.9f });
                        }
                        const int hi = v[5] ? 5 : (v[4] ? 4 : 3);
                        if (v[hi]) {
                            float r = std::fabs(fy - pts[hi].y) * 0.075f;
                            if (r < 2.5f) r = 2.5f;
                            if (r > 11.f) r = 11.f;
                            d.circles.push_back({ pts[hi].x, pts[hi].y - r * 0.5f, r,
                                                  skel_col[0], skel_col[1], skel_col[2], alpha, 0.f, true });
                        }
                    }
                } else {
                    // No rig yet: two-segment torso fallback.
                    const float mid = by + bh * 0.55f;
                    d.lines.push_back({ fx, by + bh * 0.10f, fx, mid, skel_col[0], skel_col[1], skel_col[2], alpha, line_w });
                    d.lines.push_back({ fx, mid, fx, by + bh, skel_col[0], skel_col[1], skel_col[2], alpha, line_w });
                    d.lines.push_back({ fx - bw * 0.30f, mid, fx + bw * 0.30f, mid,
                                        skel_col[0], skel_col[1], skel_col[2], alpha, line_w });
                }

                const size_t lines_after = d.lines.size() - lines_before;
                if (lines_after >= 2 || d.circles.size() > circ_before) d.skel_refonly++;
                if (e.sb_ok == 0u && e.spine.size() != 6) {
                    // fallback still produced a torso marker; nothing else to count
                }
            } else if (cfg.skeleton && e.in_vehicle) {
                d.skel_range++;
            }

            // --- optional extras (off by default, kept from HVR menu) -------
            if (cfg.tracers) {
                const float ox = fw * 0.5f;
                const float oy = (cfg.tracer_origin == 1) ? fh * 0.5f : fh;
                d.lines.push_back({ ox, oy, fx, by + bh, col[0], col[1], col[2], alpha * 0.75f, line_w * 0.8f });
            }

            if (cfg.health_bar && e.health >= 0.f) {
                const float denom = (e.max_health > 1.f) ? e.max_health : 100.f;
                float ratio = e.health / denom;
                ratio = std::min(1.f, std::max(0.f, ratio));
                const float bar_w = std::min(std::max(1.f, cfg.hp_bar_width), 6.f);
                const float bx2 = bx - 4.f;
                const float bx1 = bx2 - bar_w;
                const float full_h = bh;
                d.boxes.push_back({ bx1 - 1.f, by - 1.f, bx2 + 1.f, by + bh + 1.f, 0.f, 0.f, 0.f, 0.95f, 1.f, true, 0.f });
                d.boxes.push_back({ bx1, by, bx2, by + bh, 0.216f, 0.227f, 0.267f, 0.95f, 0.f, true, 0.f });
                const float bar_h = full_h * ratio;
                if (bar_h >= 1.f) {
                    float r, g, b;
                    if (!cfg.hp_gradient) {
                        const float* pick = cfg.hp_high;
                        if (ratio < th_high) {
                            pick = cfg.hp_low;
                            if (ratio >= std::min(th_high, th_mid)) pick = cfg.hp_mid;
                        }
                        r = pick[0]; g = pick[1]; b = pick[2];
                    } else {
                        float t = 0.f;
                        const float* a3 = cfg.hp_low;
                        const float* b3 = cfg.hp_mid;
                        if (ratio >= th_high) { t = 1.f; a3 = cfg.hp_mid; b3 = cfg.hp_high; }
                        else if (ratio >= th_mid) {
                            t = (th_high > th_mid) ? (ratio - th_mid) / (th_high - th_mid) : 1.f;
                            a3 = cfg.hp_mid; b3 = cfg.hp_high;
                        } else {
                            t = (th_mid > 0.f) ? ratio / th_mid : 1.f;
                        }
                        r = a3[0] + (b3[0] - a3[0]) * t;
                        g = a3[1] + (b3[1] - a3[1]) * t;
                        b = a3[2] + (b3[2] - a3[2]) * t;
                    }
                    d.boxes.push_back({ bx1, by + bh - bar_h, bx2, by + bh, r, g, b, 1.f, 0.f, true, 0.f });
                }
            }

            if (cfg.cat_ears && by > -100.f && bh >= 14.f) {
                const float er = std::max(6.f, bw * 0.30f);
                const float base = by + 1.f;
                auto ear = [&](float tipx, float innerx) {
                    const float tx = tipx, ty = base - er * 1.5f;
                    const float ax = innerx, ay = base + er * 0.2f;
                    const float bx2 = tipx + (innerx - tipx) * 0.9f, by2 = base + er * 0.2f;
                    d.tris.push_back({ tx, ty, ax, ay, bx2, by2, 0.f, 0.f, 0.f, 0.9f });
                    const float gx = (tx + ax + bx2) / 3.f, gy = (ty + ay + by2) / 3.f;
                    d.tris.push_back({ gx + (tx - gx) * 0.78f, gy + (ty - gy) * 0.78f,
                                       gx + (ax - gx) * 0.78f, gy + (ay - gy) * 0.78f,
                                       gx + (bx2 - gx) * 0.78f, gy + (by2 - gy) * 0.78f,
                                       col[0], col[1], col[2], alpha });
                };
                ear(cx - bw * 0.10f, cx - bw * 0.38f);
                ear(cx + bw * 0.10f, cx + bw * 0.38f);
            }

            // --- old role badge: under the name, within 120 m --------------
            const bool near_player = dist < 120.f;
            if (cfg.name && cfg.role && near_player && (!rtxt.empty() || e.relationships)) {
                const char* rt = nullptr;
                if ((e.relationships & 3u) == 3u) rt = "CLAN / POLICE";
                else if (e.relationships & kRelClan) rt = "CLAN MEMBER";
                else if (e.relationships & kRelPolice) rt = "POLICE COWORKER";
                else if (role_contains_ci(rtxt, "cop")) rt = "COP";
                else if (role_contains_ci(rtxt, "robber")) rt = "ROBBER";
                else if (role_contains_ci(rtxt, "hubber")) rt = "CIVILIAN";
                else if (!role_contains_ci(rtxt, "citizen")) rt = nullptr;
                else rt = "CITIZEN";
                if (rt) {
                    EspDraw::Badge bd{};
                    bd.x = fx; bd.y = by - 34.f;
                    std::snprintf(bd.buf, sizeof(bd.buf), "%s", rt);
                    bd.r = col[0]; bd.g = col[1]; bd.b = col[2];
                    bd.a = 170.f / 255.f;
                    d.badges.push_back(bd);
                }
            }

            // --- old name label --------------------------------------------
            if (cfg.name) {
                char nb[64];
                nb[0] = 0;
                if (e.local) std::snprintf(nb, sizeof(nb), "YOU");
                else if (!e.name.empty()) std::snprintf(nb, sizeof(nb), "%s", e.name.c_str());
                else if (e.id != 0) std::snprintf(nb, sizeof(nb), "#%d", e.id);
                if (nb[0]) {
                    EspDraw::Text t{};
                    t.x = fx; t.y = by - 15.f;
                    t.r = name_col[0]; t.g = name_col[1]; t.b = name_col[2]; t.a = 1.f;
                    t.centered = true; t.size = 12.f;
                    std::snprintf(t.buf, sizeof(t.buf), "%s", nb);
                    d.texts.push_back(t);
                }
            }

            // --- HIDING at by - 49 (only confirmed hiding objects) ---------
            if (e.hidden_in_object == 1) {
                EspDraw::Text t{};
                t.x = fx; t.y = by - 49.f;
                t.r = col[0]; t.g = col[1]; t.b = col[2]; t.a = alpha;
                t.centered = true; t.size = 12.f;
                std::snprintf(t.buf, sizeof(t.buf), "%s", "HIDING");
                d.texts.push_back(t);
            }

            // --- IN <vehicle> / IN VEHICLE at by - 49 -----------------------
            if (e.in_vehicle) {
                EspDraw::Text t{};
                t.x = fx; t.y = by - 49.f;
                t.r = col[0]; t.g = col[1]; t.b = col[2]; t.a = alpha;
                t.centered = true; t.size = 12.f;
                if (!e.vehicle_name.empty())
                    std::snprintf(t.buf, sizeof(t.buf), "IN %s", e.vehicle_name.c_str());
                else
                    std::snprintf(t.buf, sizeof(t.buf), "IN VEHICLE");
                d.texts.push_back(t);
            }

            // --- labels below the box in old order --------------------------
            float label_y = by + bh + 2.f;
            if (cfg.distance) {
                float r, g, b;
                rr_slot_rgb(8, r, g, b);
                EspDraw::Text t{};
                t.x = fx; t.y = label_y;
                t.r = r; t.g = g; t.b = b; t.a = 1.f; t.centered = true; t.size = 11.f;
                std::snprintf(t.buf, sizeof(t.buf), "%d m", (int)(dist + 0.5f));
                d.texts.push_back(t);
                label_y += 12.f;
            }
            if (cfg.weapon && !e.item.empty()) {
                char wb[24];
                weapon_label(e.item.c_str(), wb, sizeof(wb));
                if (wb[0]) {
                    float r, g, b;
                    rr_slot_rgb(7, r, g, b);
                    EspDraw::Text t{};
                    t.x = fx; t.y = label_y;
                    t.r = r; t.g = g; t.b = b; t.a = 1.f; t.centered = true; t.size = 10.f;
                    std::snprintf(t.buf, sizeof(t.buf), "%s", wb);
                    d.texts.push_back(t);
                    label_y += 11.f;
                }
            }
            if (cfg.health_num && e.health >= 0.f) {
                float r, g, b;
                rr_slot_rgb(6, r, g, b);
                EspDraw::Text t{};
                t.x = fx; t.y = label_y;
                t.r = r; t.g = g; t.b = b; t.a = 1.f; t.centered = true; t.size = 10.f;
                std::snprintf(t.buf, sizeof(t.buf), "HP: %d", (int)(e.health + 0.5f));
                d.texts.push_back(t);
                label_y += 11.f;
            }
            if (cfg.crouch && e.crouch == 1) {
                float r, g, b;
                rr_slot_rgb(6, r, g, b);
                EspDraw::Text t{};
                t.x = fx; t.y = label_y;
                t.r = r; t.g = g; t.b = b; t.a = 1.f; t.centered = true; t.size = 10.f;
                std::snprintf(t.buf, sizeof(t.buf), "CROUCHING");
                d.texts.push_back(t);
                label_y += 11.f;
            }
            if (cfg.armor && e.armor == 1) {
                float r, g, b;
                rr_slot_rgb(9, r, g, b);
                EspDraw::Text t{};
                t.x = fx + bw * 0.5f + 3.f; t.y = by + 2.f;
                t.r = r; t.g = g; t.b = b; t.a = 1.f; t.centered = false; t.size = 9.f;
                std::snprintf(t.buf, sizeof(t.buf), "ARMOR");
                d.texts.push_back(t);
            }
            if (e.dead) {
                float r, g, b;
                rr_slot_rgb(5, r, g, b);
                EspDraw::Text t{};
                t.x = fx; t.y = by + bh * 0.5f;
                t.r = r; t.g = g; t.b = b; t.a = 1.f; t.centered = true; t.size = 10.f;
                std::snprintf(t.buf, sizeof(t.buf), "DOWN");
                d.texts.push_back(t);
            }

            if (cfg.weapon_icon && !e.item.empty()) {
                EspDraw::Img im{};
                im.x = cx;
                im.y = by + bh + 4.f;
                im.h = std::max(16.f, std::min(30.f, bh * 0.22f));
                im.w = 0.f;
                im.a = 0.95f;
                std::snprintf(im.item, sizeof(im.item), "%s", e.item.c_str());
                d.imgs.push_back(im);
            }
        }

        // --- old vehicle markers (amber dot + name [occupants] (dist)) ------
        if (cfg.vehicle && cars && !cars->empty()) {
            for (const auto& c : *cars) {
                if (c.id == 0) continue;
                const float dist = local_pos.distance(c.pos);
                if (dist > maxd || dist < 0.01f) continue;
                Vec2 s{};
                if (!world_to_screen(c.pos, s, view, w, h)) continue;
                if (!std::isfinite(s.x) || !std::isfinite(s.y)) continue;
                if (s.x < -200.f || s.x > fw + 200.f || s.y < -200.f || s.y > fh + 200.f) continue;
                const float ar = 255.f / 255.f, ag = 214.f / 255.f, ab = 110.f / 255.f;
                d.circles.push_back({ s.x, s.y, 4.f, ar, ag, ab, 1.f, 0.f, true });
                char name[80];
                if (c.name[0]) std::snprintf(name, sizeof(name), "%s", c.name);
                else std::snprintf(name, sizeof(name), "%s", c.kind == 3 ? "Helicopter" : "Car");
                EspDraw::Text t{};
                t.x = s.x; t.y = s.y + 6.f;
                t.r = ar; t.g = ag; t.b = ab; t.a = 1.f; t.centered = true; t.size = 12.f;
                if (c.occupied)
                    std::snprintf(t.buf, sizeof(t.buf), "%s [%d] (%.0f m)", name, c.occupants, dist);
                else
                    std::snprintf(t.buf, sizeof(t.buf), "%s (%.0f m)", name, dist);
                d.texts.push_back(t);
            }
        }
    }
};

// Off-screen direction arrows. On-screen targets are left alone; anything that
// projects outside the viewport (or sits behind the camera) gets a chevron on a
// ring around the crosshair that points the short way to them.
inline int build_arrows(EspDraw& d, const std::vector<Entity>& entities,
                        const Vec3& cam_pos, const Vec3& cam_right, const Vec3& cam_up,
                        const Vec3& cam_fwd, const Matrix4x4& view, int w, int h,
                        const EspConfig& cfg) {
    if (!cfg.arrows) return 0;

    const float fw = (float)w, fh = (float)h;
    const Vec2 c{ fw * 0.5f, fh * 0.5f };
    const float ring = std::min(fw, fh) * 0.36f;
    const float margin = 26.f;
    const float size = std::max(7.f, std::min(26.f, cfg.arrow_size));
    const float maxd = cfg.max_distance > 1.f ? cfg.max_distance : 600.f;
    const float* cc = cfg.arrow_color;
    const unsigned rel_allowed = (cfg.clan ? kRelClan : 0u) | (cfg.police ? kRelPolice : 0u);

    int drawn = 0;
    for (const auto& e : entities) {
        if (e.local && !cfg.draw_local) continue;
        if (e.dead && !cfg.show_dead) continue;
        if ((e.relationships & ~rel_allowed) != 0u) continue;
        const float dist = cam_pos.distance(e.position);
        if (dist > maxd || dist < 1.f) continue;

        Vec3 t = e.head;
        if (!std::isfinite(t.x) || !std::isfinite(t.y) || !std::isfinite(t.z))
            t = Vec3{ e.position.x, e.position.y + e.height * 0.85f, e.position.z };

        float dx = 0.f, dy = 0.f;
        bool behind = false;
        Vec2 s;
        if (world_to_screen(t, s, view, w, h)) {
            if (s.x > -margin && s.x < fw + margin && s.y > -margin && s.y < fh + margin)
                continue;                       // already visible
            dx = s.x - c.x;
            dy = s.y - c.y;
        } else {
            const Vec3 v{ t.x - cam_pos.x, t.y - cam_pos.y, t.z - cam_pos.z };
            const float rx = v.dot(cam_right);
            const float uy = v.dot(cam_up);
            const float fz = v.dot(cam_fwd);
            behind = fz <= 0.1f;
            if (std::fabs(rx) < 1e-3f && std::fabs(uy) < 1e-3f) {
                dx = 1.f; dy = 0.f;
            } else {
                dx = rx;
                dy = -uy;
                if (behind && std::fabs(fz) > 1e-3f) {
                    dx = rx;
                    dy = -uy;
                }
            }
        }

        float len = std::sqrt(dx * dx + dy * dy);
        if (!(len > 1e-4f)) { dx = 0.f; dy = -1.f; len = 1.f; }
        dx /= len; dy /= len;

        Vec2 p{ c.x + dx * ring, c.y + dy * ring };
        p.x = std::max(margin, std::min(fw - margin, p.x));
        p.y = std::max(margin, std::min(fh - margin, p.y));

        const float px = -dy, py = dx;
        const Vec2 tip{ p.x + dx * size, p.y + dy * size };
        const Vec2 b0{ p.x - dx * size * 0.45f + px * size * 0.66f,
                       p.y - dy * size * 0.45f + py * size * 0.66f };
        const Vec2 b1{ p.x - dx * size * 0.45f - px * size * 0.66f,
                       p.y - dy * size * 0.45f - py * size * 0.66f };

        const float a = std::min(1.f, cc[3]);
        d.tris.push_back({ tip.x, tip.y, b0.x, b0.y, b1.x, b1.y,
                           cc[0], cc[1], cc[2], a * 0.22f });
        d.lines.push_back({ tip.x, tip.y, b0.x, b0.y, cc[0], cc[1], cc[2], a, 1.8f });
        d.lines.push_back({ b0.x, b0.y, b1.x, b1.y, cc[0], cc[1], cc[2], a, 1.8f });
        d.lines.push_back({ b1.x, b1.y, tip.x, tip.y, cc[0], cc[1], cc[2], a, 1.8f });

        if (dist >= 25.f) {
            EspDraw::Text tx{};
            tx.x = p.x;
            tx.y = p.y + size * 1.15f;
            tx.r = cc[0]; tx.g = cc[1]; tx.b = cc[2]; tx.a = a * 0.9f;
            tx.centered = true;
            std::snprintf(tx.buf, sizeof(tx.buf), "%d m", (int)(dist + 0.5f));
            d.texts.push_back(tx);
        }
        drawn++;
    }
    return drawn;
}
