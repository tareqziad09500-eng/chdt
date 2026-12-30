// ==========================================================================
//  sw3yx // old 2_src_port rr_aim.c aim assistance ported onto HVR
// ==========================================================================

#pragma once

#include <vector>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <algorithm>
#include <windows.h>
#include "../game/sdk.hpp"
#include "../util/math.hpp"

// Old 2_src_port menu_bridge defaults.  Everything is off until the operator
// explicitly enables it in the menu; the aim key is a virtual-key code, Alt
// (VK_MENU 0x12) by default, matching the original aim configuration.
struct AimbotConfig {
    bool  enabled = false;
    bool  show_fov = true;
    bool  show_target = true;
    int   aim_key = 0x12;          // virtual-key code, default Alt
    int   region = 0;              // 0 Head, 1 Neck, 2 Chest, 3 Pelvis, 4 Closest,
                                   // 5 Arms, 6 Legs, 7 Face, 8 Hands, 9 Feet
    float fov = 150.0f;            // acquisition ring radius in screen pixels
    int   aim_cal = 100;           // counts per reference pixel * 100
    float max_range = 0.0f;        // 0 = unlimited, otherwise metres
    bool  target_clan = false;     // include clan members as targets
    bool  target_police = false;   // include police co-workers as targets
    float head_dy = 0.0f;          // head trim in millimetres
    float head_dy_female = 40.0f;  // old female trim; HVR has no sex field
    bool  skip_down = false;       // skip knocked-down players
    bool  silent = false;          // redirect LookDirection instead of mouse
    bool  role_police = true;
    bool  role_robber = true;
    bool  role_civil = true;
    bool  los = false;             // unavailable: no world raycast in HVR
    bool  closest_first = false;   // only for priority 0
    int   priority = 0;            // 0 FOV nearest, 1 dist+centre, 2 weakest, 3 nearest cursor

    static constexpr int kKeyCount = 5;
    static int key_vk_at(int idx) {
        static const int vks[kKeyCount] = {
            VK_MENU, VK_RBUTTON, VK_XBUTTON2, VK_XBUTTON1, VK_LBUTTON
        };
        return (idx >= 0 && idx < kKeyCount) ? vks[idx] : VK_MENU;
    }
    static int key_index_from_vk(int vk) {
        for (int i = 0; i < kKeyCount; ++i)
            if (key_vk_at(i) == vk) return i;
        return 0;
    }
};

class Aimbot {
public:
    enum State { Off, Released, NoTarget, Acquired, Tracking, Lost };

    Aimbot() = default;

    State state() const { return m_state; }
    const char* state_name() const {
        switch (m_state) {
            case Off: return "off";
            case Released: return "released";
            case NoTarget: return "no target";
            case Acquired: return "acquired";
            case Tracking: return "tracking";
            case Lost: return "lost";
        }
        return "?";
    }
    uint64_t target() const { return m_target; }
    Vec2 screen_error() const { return m_err; }
    Vec2 aim_screen() const { return m_aim_screen; }
    int sent_x() const { return m_sent_x; }
    int sent_y() const { return m_sent_y; }

    bool has_aim_dir() const { return m_has_aim_dir; }
    Vec3 aim_dir() const { return m_aim_dir; }
    bool locked_hot() const { return m_target != 0; }
    int  locked_bone() const { return m_last_group; }
    Vec3 aim_point_world() const { return m_aim_point; }

    const char* actuator_name() const { return m_act; }
    int rej_flags() const { return m_rej_flags; }
    int rej_rel() const { return m_rej_rel; }
    int rej_dist() const { return m_rej_dist; }
    int rej_point() const { return m_rej_point; }
    int rej_ring() const { return m_rej_ring; }
    bool in_grace() const { return m_have_grace; }
    bool using_silent() const { return m_act && std::strcmp(m_act, "silent") == 0; }

    void set_game_window(HWND hwnd) { m_game = hwnd; }
    void set_look_dir_pusher(std::function<bool(const Vec3&)> push) {
        m_push_look_dir = std::move(push);
    }

    static int key_vk(int idx) { return AimbotConfig::key_vk_at(idx); }

    // ---- HVR 23-joint rig mapped onto the old aim groups ------------------
    static bool rig_point(const Entity& e, int idx, Vec3& out) {
        if (idx < 0 || idx >= 23) return false;
        if (!((e.sb_ok >> (unsigned)idx) & 1u)) return false;
        const Vec3& p = e.sb[idx];
        const float dx = p.x - e.position.x;
        const float dy = p.y - e.position.y;
        const float dz = p.z - e.position.z;
        if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz)) return false;
        if (dx * dx + dy * dy + dz * dz > 36.0f) return false;
        out = p;
        return true;
    }

    static const int* group_joints(int group, int& count) {
        static const int kAll[23] = {
            0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22
        };
        static const int kNeck[3]   = { 3, 5, 9 };
        static const int kChest[2]  = { 2, 1 };
        static const int kPelvis[3] = { 0, 13, 18 };
        static const int kArms[8]   = { 5, 6, 7, 8, 9, 10, 11, 12 };
        static const int kLegs[6]   = { 13, 14, 15, 18, 19, 20 };
        static const int kHands[2]  = { 8, 12 };
        static const int kFeet[6]   = { 15, 16, 17, 20, 21, 22 };
        static const int kHead[1]   = { 4 };
        switch (group) {
            case 0: case 7: count = 1; return kHead;
            case 1: count = 3; return kNeck;
            case 2: count = 2; return kChest;
            case 3: count = 3; return kPelvis;
            case 4: count = 23; return kAll;
            case 5: count = 8; return kArms;
            case 6: count = 6; return kLegs;
            case 8: count = 2; return kHands;
            case 9: count = 6; return kFeet;
            default: count = 1; return kHead;
        }
    }

    static int primary_joint(int group) {
        switch (group) {
            case 0: return 4;   // sb[4] M_head_1_jnt
            case 1: return 3;   // sb[3] M_neck_jnt
            case 2: return 2;   // sb[2] M_spine_3_jnt
            case 3: return 0;   // sb[0] M_spine_1_jnt
            case 7: return 4;   // face / head anchor
            default: return -1;
        }
    }

    static int estimate_slot(int group) {
        switch (group) {
            case 0: case 7: return 0;
            case 1: return 1;
            case 2: case 4: case 5: case 8: return 2;
            case 3: case 6: case 9: return 3;
            default: return 2;
        }
    }

    static bool aim_point(const Entity& e, int group, Vec3& out,
                          const Matrix4x4* view = nullptr, int w = 0, int h = 0) {
        if (group < 0 || group >= 10) group = 0;

        // Full-rig path: fixed primary anchor first, then nearest valid joint
        // of the group (measured on screen when a view is available).
        const int primary = primary_joint(group);
        if (primary >= 0 && rig_point(e, primary, out)) return true;

        int count = 0;
        const int* joints = group_joints(group, count);
        bool found = false;
        float best = 0.f;
        const bool can_score = view && w > 1 && h > 1;
        const float cx = w * 0.5f, cy = h * 0.5f;
        for (int i = 0; i < count; ++i) {
            const int idx = joints[i];
            if (primary >= 0 && idx == primary) continue;
            Vec3 p;
            if (!rig_point(e, idx, p)) continue;
            float score = 0.f;
            if (can_score) {
                Vec2 sp;
                if (!world_to_screen(p, sp, *view, w, h)) continue;
                const float sx = sp.x - cx, sy = sp.y - cy;
                score = sx * sx + sy * sy;
                if (!std::isfinite(score)) continue;
            }
            if (!found || score < best) {
                out = p;
                best = score;
                found = true;
            }
        }
        if (found) return true;

        // No usable skeleton joint: old group_point estimates from position.
        auto accept_est = [&](Vec3 p) -> bool {
            const float dx = p.x - e.position.x;
            const float dy = p.y - e.position.y;
            const float dz = p.z - e.position.z;
            if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz)) return false;
            if (dx * dx + dy * dy + dz * dz > 36.0f) return false;
            out = p;
            return true;
        };

        if (e.has_skeleton && e.spine.size() == 6) {
            const auto& s = e.spine;
            Vec3 p{};
            switch (group) {
                case 0: case 7:
                    p = Vec3{ (s[4].x + s[5].x) * 0.5f,
                              (s[4].y + s[5].y) * 0.5f,
                              (s[4].z + s[5].z) * 0.5f };
                    break;
                case 1: p = s[3]; break;
                case 2: p = s[2]; break;
                case 3: p = s[0]; break;
                case 4: case 5: case 8: p = s[2]; break;
                case 6: case 9: p = s[0]; break;
                default: p = s[2]; break;
            }
            if (std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
                (p.x != 0.f || p.y != 0.f || p.z != 0.f) && accept_est(p))
                return true;
        }

        static const float kStanding[4] = { 1.65f, 1.48f, 1.20f, 0.88f };
        static const float kCrouched[4] = { 1.00f, 0.90f, 0.72f, 0.48f };
        const int slot = estimate_slot(group);
        Vec3 est = e.position;
        est.y += (e.crouch == 1) ? kCrouched[slot] : kStanding[slot];
        if (accept_est(est)) return true;

        if (std::isfinite(e.head.x) && std::isfinite(e.head.y) && std::isfinite(e.head.z)) {
            out = e.head;
            return true;
        }
        return false;
    }

    struct Pick {
        const Entity* e = nullptr;
        Vec3 point{};
        float dx = 0.f, dy = 0.f;
    };
    struct Track {
        uint64_t addr = 0;
        int      id = 0;
        Vec3     point{};
        Vec3     velocity{};
        uint32_t point_ms = 0;
        bool     primed = false;
    };
    struct Steer {
        float carry_x = 0.f, carry_y = 0.f;
        int   dir_x = 0, dir_y = 0;
    };

    // ---- target eligibility ------------------------------------------------
    static bool looks_downed(const Entity& e) {
        if (e.in_vehicle || e.vehicle_id != 0) return false;
        if (!e.knocked) return false;
        if (!std::isfinite(e.head.y)) return false;
        float feet = NAN;
        Vec3 p;
        if (rig_point(e, 17, p)) feet = p.y;
        if (rig_point(e, 22, p)) feet = std::isnan(feet) ? p.y : std::fmin(feet, p.y);
        if (!std::isfinite(feet)) feet = e.position.y;
        return (e.head.y - feet) < 0.9f;
    }

    static bool role_allowed(const Entity& e, const AimbotConfig& cfg) {
        std::string role = e.role_id;
        if (role.empty()) role = entity_role_text(e);
        if (role.empty()) return true;
        if (role_contains_ci(role, "cop") || role_contains_ci(role, "police"))
            return cfg.role_police;
        if (role_contains_ci(role, "robber"))
            return cfg.role_robber;
        return cfg.role_civil;
    }

    // ---- tracking / steering (old rr_aim_track_point / rr_aim_step) --------
    static void track_reset(Track& t) { t = Track{}; }

    static bool track_point(Track& track, const Entity& e, const Vec3& point,
                            uint32_t now_ms, uint32_t age_ms, Vec3& out) {
        if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z))
            return false;
        if (age_ms > 80u) age_ms = 80u;
        const bool same = track.primed && track.addr == e.ptr && track.id == e.id;
        const uint32_t since = track.point_ms ? (now_ms - track.point_ms) : 0u;
        if (!same || since == 0u || since > 200u) {
            track.addr = e.ptr;
            track.id = e.id;
            track.point = point;
            track.velocity = Vec3{ 0, 0, 0 };
            track.point_ms = now_ms;
            track.primed = true;
            out = point;
            return true;
        }
        const float dt = (float)since * 0.001f;
        const float dx = point.x - track.point.x;
        const float dy = point.y - track.point.y;
        const float dz = point.z - track.point.z;
        const float jump = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (!std::isfinite(jump) || jump > 0.25f) {
            track.point = point;
            track.velocity = Vec3{ 0, 0, 0 };
        } else {
            const float blend = 1.0f - std::exp(-dt / 0.003f);
            const Vec3 previous = track.point;
            track.point.x += dx * blend;
            track.point.y += dy * blend;
            track.point.z += dz * blend;

            const float inverse = 1.0f / dt;
            Vec3 raw{
                (track.point.x - previous.x) * inverse,
                (track.point.y - previous.y) * inverse,
                (track.point.z - previous.z) * inverse
            };
            const float speed = std::sqrt(raw.x * raw.x + raw.y * raw.y + raw.z * raw.z);
            if (!std::isfinite(speed) || speed > 6.0f) raw = Vec3{ 0, 0, 0 };
            const float vb = 1.0f - std::exp(-dt / 0.055f);
            track.velocity.x += (raw.x - track.velocity.x) * vb;
            track.velocity.y += (raw.y - track.velocity.y) * vb;
            track.velocity.z += (raw.z - track.velocity.z) * vb;
            if (std::sqrt(track.velocity.x * track.velocity.x +
                          track.velocity.z * track.velocity.z) < 0.18f)
                track.velocity = Vec3{ 0, 0, 0 };
        }
        track.point_ms = now_ms;
        out = track.point;

        float lead_seconds = ((float)age_ms + dt * 2000.0f) * 0.001f;
        if (lead_seconds > 0.095f) lead_seconds = 0.095f;
        float lx = track.velocity.x * lead_seconds;
        float lz = track.velocity.z * lead_seconds;
        const float lead = std::sqrt(lx * lx + lz * lz);
        if (lead > 0.55f) { lx *= 0.55f / lead; lz *= 0.55f / lead; }
        out.x += lx;
        out.z += lz;
        return true;
    }

    static int aim_axis(float error, float gain, float limit, float& carry, int& dir) {
        float step = error * gain + carry;
        if (step > limit) step = limit;
        else if (step < -limit) step = -limit;
        const int want = step > 0.0f ? 1 : (step < 0.0f ? -1 : 0);
        if (want && dir && want != dir && std::fabs(step) < 1.0f) {
            carry = 0.0f;
            return 0;
        }
        if (want) dir = want;
        const int counts = (int)step;
        float rest = step - (float)counts;
        if (rest > 1.0f) rest = 1.0f;
        else if (rest < -1.0f) rest = -1.0f;
        carry = rest;
        return counts;
    }

    static void aim_step(Steer& state, float dx, float dy, float fov, int height,
                         int cal, uint32_t elapsed_ms, int& mx, int& my) {
        mx = my = 0;
        if (!std::isfinite(dx) || !std::isfinite(dy) ||
            !(fov > 10.0f && fov < 170.0f) || height < 16) {
            state = Steer{};
            return;
        }
        if (elapsed_ms > 80u) {
            state = Steer{};
            return;
        }
        float scale = (1080.0f / (float)height) *
                      (std::tan(fov * 3.14159265f / 360.0f) / 0.57735027f);
        if (!(cal > 0)) cal = 100;
        const float calib = (float)cal / 100.0f;
        scale *= calib;

        if (std::fabs(dx) < 0.28f) dx = 0.0f;
        if (std::fabs(dy) < 0.28f) dy = 0.0f;
        if (dx == 0.0f && dy == 0.0f) {
            state.carry_x = state.carry_y = 0.0f;
            return;
        }

        float dt = (float)elapsed_ms;
        if (dt < 2.0f) dt = 2.0f;
        if (dt > 32.0f) dt = 32.0f;
        float gain = 1.0f - std::exp(-dt / 2.5f);
        const float err = std::sqrt(dx * dx + dy * dy);
        if (err > 8.0f) gain = 1.0f;
        if (gain > 1.0f) gain = 1.0f;

        const float limit = 480.0f * calib;
        mx = aim_axis(dx * scale, gain, limit, state.carry_x, state.dir_x);
        my = aim_axis(dy * scale, gain, limit, state.carry_y, state.dir_y);
    }

    // ---- main tick ---------------------------------------------------------
    void run(const std::vector<Entity>& entities, const Vec3& cam_pos,
             const Vec3& cam_fwd, const Matrix4x4& view, int w, int h, float fov,
             const AimbotConfig& cfg, bool menu_open, bool focused, bool cam_valid) {
        const uint32_t now = (uint32_t)GetTickCount();
        m_has_aim_dir = false;
        m_sent_x = m_sent_y = 0;
        m_rej_flags = m_rej_rel = m_rej_dist = m_rej_point = m_rej_ring = 0;

        if (!cfg.enabled) {
            reset_all();
            m_target = 0;
            m_state = Off;
            m_act = "off";
            return;
        }

        const bool held = (GetAsyncKeyState(cfg.aim_key & 0xFF) & 0x8000) != 0;
        if (!held) {
            m_lock_addr = 0;
            m_lock_id = 0;
            m_have_grace = false;
            m_target = 0;
            reset_state();
            m_state = Released;
            m_act = "released";
            return;
        }

        if (menu_open || !focused || !cam_valid || entities.empty() || w < 16 || h < 16) {
            reset_state();
            m_target = 0;
            m_state = (menu_open || !focused || !cam_valid) ? Released : NoTarget;
            m_act = "gated";
            return;
        }

        // One correction per game frame: between frames the camera has not
        // moved, so another correction would stack on unconsumed input.
        const uint32_t elapsed = now - m_last_update;
        if (elapsed < 3u) return;
        if (elapsed < 8u && m_have_last_cam && !camera_advanced(cam_pos, cam_fwd, fov))
            return;
        m_last_update = now;

        const int group = std::max(0, std::min(9, cfg.region));
        Pick pick = pick_target(entities, cam_pos, view, w, h, cfg, group);

        if (!pick.e) {
            // Brief miss: keep the last aim for ~140 ms so the lock does not
            // hop to a neighbour on a stale or NaN rig frame.
            if (m_lock_addr && m_have_grace &&
                (int32_t)(now - m_grace_until) <= 0) {
                pick.dx = m_grace_dx;
                pick.dy = m_grace_dy;
                m_err = Vec2{ pick.dx, pick.dy };
                m_state = Lost;
                if (cfg.silent) return;
                int mx = 0, my = 0;
                aim_step(m_steer, pick.dx, pick.dy, fov, h, cfg.aim_cal, elapsed, mx, my);
                m_sent_x = mx; m_sent_y = my;
                m_act = "mouse-grace";
                move_mouse(mx, my);
                if (mx || my) remember_camera(cam_pos, cam_fwd, fov);
                return;
            }
            reset_state();
            m_lock_addr = 0;
            m_lock_id = 0;
            m_have_grace = false;
            m_target = 0;
            m_state = NoTarget;
            m_act = "no target";
            return;
        }

        const Entity* p = pick.e;
        const bool had_lock = m_lock_addr != 0;
        const bool switched = had_lock && (p->ptr != m_lock_addr || p->id != m_lock_id);
        if (!had_lock || m_last_group != group || switched) {
            m_steer = Steer{};
            track_reset(m_track);
        }
        m_lock_addr = p->ptr;
        m_lock_id = p->id;
        m_target = p->ptr;
        m_last_group = group;
        m_state = (!had_lock || switched) ? Acquired : Tracking;

        m_aim_screen = Vec2{ w * 0.5f + pick.dx, h * 0.5f + pick.dy };

        Vec3 aim = pick.point;
        if (track_point(m_track, *p, pick.point, now, 0u, aim)) {
            aim.y += cfg.head_dy * 0.001f;   // mm trim
            Vec2 sp;
            if (world_to_screen(aim, sp, view, w, h)) {
                const float dx = sp.x - w * 0.5f;
                const float dy = sp.y - h * 0.5f;
                if (std::isfinite(dx) && std::isfinite(dy)) {
                    pick.dx = dx;
                    pick.dy = dy;
                    m_grace_dx = dx;
                    m_grace_dy = dy;
                    m_grace_until = now + 140u;
                    m_have_grace = true;
                    m_aim_screen = sp;
                }
            }
        }

        const Vec3 dir{ aim.x - cam_pos.x, aim.y - cam_pos.y, aim.z - cam_pos.z };
        m_aim_dir = dir;
        m_aim_point = aim;
        m_has_aim_dir = true;
        m_err = Vec2{ pick.dx, pick.dy };

        if (cfg.silent) {
            const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            m_act = "silent";
            if (len > 1e-4f && std::isfinite(len) && m_push_look_dir) {
                Vec3 n{ dir.x / len, dir.y / len, dir.z / len };
                m_push_look_dir(n);
            }
            remember_camera(cam_pos, cam_fwd, fov);
            return;
        }

        int mx = 0, my = 0;
        aim_step(m_steer, pick.dx, pick.dy, fov, h, cfg.aim_cal, elapsed, mx, my);
        m_sent_x = mx;
        m_sent_y = my;
        m_act = "mouse";
        move_mouse(mx, my);
        if (mx || my) remember_camera(cam_pos, cam_fwd, fov);
    }

private:
    Pick pick_target(const std::vector<Entity>& entities, const Vec3& cam_pos,
                     const Matrix4x4& view, int w, int h, const AimbotConfig& cfg,
                     int group) {
        m_rej_flags = m_rej_rel = m_rej_dist = m_rej_point = m_rej_ring = 0;
        const float radius = cfg.fov > 0.f ? cfg.fov : 150.0f;

        // Hard lock: while the held player remains valid it keeps the slot,
        // outside the acquisition ring and against a closer candidate.
        if (m_lock_addr) {
            for (const auto& e : entities) {
                if (e.ptr != m_lock_addr || e.id != m_lock_id) continue;
                float dist = 0.f;
                if (!lock_candidate(e, cfg, cam_pos, dist)) return Pick{};
                Pick pk;
                if (!pick_point(e, group, view, w, h, pk.point, pk.dx, pk.dy))
                    return Pick{};
                pk.e = &e;
                return pk;
            }
            return Pick{};
        }

        const float acquire = radius * 0.88f;
        Pick best{};
        float best_priority = INFINITY;
        float best_d2 = INFINITY;
        for (const auto& e : entities) {
            float dist = 0.f;
            if (!lock_candidate(e, cfg, cam_pos, dist)) continue;
            Pick pk;
            if (!pick_point(e, group, view, w, h, pk.point, pk.dx, pk.dy)) {
                ++m_rej_point;
                continue;
            }
            const float d2 = pk.dx * pk.dx + pk.dy * pk.dy;
            if (!std::isfinite(d2) || d2 > acquire * acquire) {
                ++m_rej_ring;
                continue;
            }
            const float screen = std::sqrt(d2);
            float priority = 0.f;
            switch (cfg.priority) {
                case 1:
                    priority = dist * (1.0f + screen / (acquire > 1.0f ? acquire : 1.0f));
                    break;
                case 2:
                    priority = e.health >= 0 ? (float)e.health : 1.0e9f;
                    break;
                case 3:
                    priority = d2;
                    break;
                default:
                    if (cfg.closest_first)
                        priority = dist * (1.0f + screen / (acquire > 1.0f ? acquire : 1.0f));
                    else
                        priority = d2;
                    break;
            }
            if (!std::isfinite(priority)) priority = 1.0e9f;
            if (priority < best_priority ||
                (priority == best_priority && d2 < best_d2)) {
                pk.e = &e;
                best = pk;
                best_priority = priority;
                best_d2 = d2;
            }
        }
        return best;
    }

    bool lock_candidate(const Entity& e, const AimbotConfig& cfg,
                        const Vec3& cam_pos, float& dist) {
        if (!e.ptr || e.dead || e.local || e.hidden_in_object == 1) {
            ++m_rej_flags;
            return false;
        }
        if (cfg.skip_down && looks_downed(e)) {
            ++m_rej_flags;
            return false;
        }
        if (!role_allowed(e, cfg)) {
            ++m_rej_rel;
            return false;
        }
        const unsigned allowed = (cfg.target_clan ? kRelClan : 0u) |
                                 (cfg.target_police ? kRelPolice : 0u);
        if ((e.relationships & ~allowed) != 0u) {
            ++m_rej_rel;
            return false;
        }
        dist = cam_pos.distance(e.position);
        if (!std::isfinite(dist)) {
            ++m_rej_dist;
            return false;
        }
        if (cfg.max_range > 0.f && dist > cfg.max_range) {
            ++m_rej_dist;
            return false;
        }
        return true;
    }

    static bool pick_point(const Entity& e, int group, const Matrix4x4& view,
                           int w, int h, Vec3& point, float& dx, float& dy) {
        const float cx = w * 0.5f, cy = h * 0.5f;
        Vec2 sp;
        Vec3 p;
        if (!aim_point(e, group, p, &view, w, h)) {
            if (!std::isfinite(e.head.x) || !std::isfinite(e.head.y) ||
                !std::isfinite(e.head.z))
                return false;
            p = e.head;
            if (!world_to_screen(p, sp, view, w, h)) return false;
            point = p;
            dx = sp.x - cx;
            dy = sp.y - cy;
            return std::isfinite(dx) && std::isfinite(dy);
        }
        if (!world_to_screen(p, sp, view, w, h)) return false;
        point = p;
        dx = sp.x - cx;
        dy = sp.y - cy;
        return std::isfinite(dx) && std::isfinite(dy);
    }

    static void move_mouse(int dx, int dy) {
        if (!dx && !dy) return;
        INPUT in{};
        in.type = INPUT_MOUSE;
        in.mi.dx = dx;
        in.mi.dy = dy;
        in.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_MOVE_NOCOALESCE;
        SendInput(1, &in, sizeof(in));
    }

    bool camera_advanced(const Vec3& pos, const Vec3& fwd, float fov) const {
        if (std::fabs(m_last_cam_pos.x - pos.x) > 0.001f ||
            std::fabs(m_last_cam_pos.y - pos.y) > 0.001f ||
            std::fabs(m_last_cam_pos.z - pos.z) > 0.001f) return true;
        if (std::fabs(m_last_cam_fwd.x - fwd.x) > 1e-4f ||
            std::fabs(m_last_cam_fwd.y - fwd.y) > 1e-4f ||
            std::fabs(m_last_cam_fwd.z - fwd.z) > 1e-4f) return true;
        if (std::fabs(m_last_fov - fov) > 0.01f) return true;
        return false;
    }

    void remember_camera(const Vec3& pos, const Vec3& fwd, float fov) {
        m_last_cam_pos = pos;
        m_last_cam_fwd = fwd;
        m_last_fov = fov;
        m_have_last_cam = true;
    }

    void reset_state() {
        m_steer = Steer{};
        track_reset(m_track);
    }

    void reset_all() {
        reset_state();
        m_lock_addr = 0;
        m_lock_id = 0;
        m_have_grace = false;
        m_grace_dx = m_grace_dy = 0.f;
        m_grace_until = 0;
        m_last_group = -1;
        m_err = Vec2{};
        m_aim_screen = Vec2{};
        m_aim_point = Vec3{};
        m_aim_dir = Vec3{};
        m_last_update = 0;
    }

    State m_state = Off;
    uint64_t m_target = 0;
    uint64_t m_lock_addr = 0;
    int m_lock_id = 0;
    int m_last_group = -1;
    Vec2 m_err{}, m_aim_screen{};
    Vec3 m_aim_point{}, m_aim_dir{};
    int m_sent_x = 0, m_sent_y = 0;
    bool m_has_aim_dir = false;
    Track m_track{};
    Steer m_steer{};
    float m_grace_dx = 0.f, m_grace_dy = 0.f;
    uint32_t m_grace_until = 0;
    bool m_have_grace = false;
    uint32_t m_last_update = 0;
    Vec3 m_last_cam_pos{}, m_last_cam_fwd{};
    float m_last_fov = 0.f;
    bool m_have_last_cam = false;
    int m_rej_flags = 0, m_rej_rel = 0, m_rej_dist = 0, m_rej_point = 0, m_rej_ring = 0;
    const char* m_act = "off";
    HWND m_game = nullptr;
    std::function<bool(const Vec3&)> m_push_look_dir;
};
