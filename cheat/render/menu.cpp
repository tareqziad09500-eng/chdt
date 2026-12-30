// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

// sw3yx // Worex-style native ImGui menu ported onto the rui layer.
#include "overlay.hpp"
#include "../features/esp.hpp"
#include "../features/aimbot.hpp"
#include "imgui.h"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <string>
#include <vector>

// DebugState is defined in main.cpp (this file is #include'd there).
extern DebugState dbg;

static const char* bone_label(int b) {
    static const char* names[] = {
        "Head", "Neck", "Chest", "Pelvis", "Closest Joint",
        "Arms", "Legs", "Face", "Hands", "Feet"
    };
    return (b >= 0 && b < 10) ? names[b] : "-";
}

static const char* akey_label(int idx) {
    static const char* names[] = {
        "Alt (Menu)", "Right Mouse", "Mouse 5", "Mouse 4", "Left Mouse"
    };
    return (idx >= 0 && idx < 5) ? names[idx] : "-";
}

static int  g_main_tab = 0;   // 0 Aim, 1 Visuals, 2 Radar, 3 World, 4 Skin, 5 Settings
static int  g_aim_sub  = 0;   // Aimbot / Triggerbot
static int  g_vis_sub  = 0;   // Players / Labels / Loot
static int  g_world_sub = 0;  // Environment / Casino
static int  g_skin_sub = 0;   // General / Outfit / Vehicles / Weapons

static void draw_field_notes(ImDrawList*, const char*) {}

// ---------------------------------------------------------------------------
// Entry point: sw3yx / Worex-style shell rendered with the native rui layer
// ---------------------------------------------------------------------------
inline void render_menu(bool& open, EspConfig& esp, AimbotConfig& aim, FovConfig& fov, bool& unload_requested) {
    if (!open) return;

    rui::met.win_w      = 1060.f;
    rui::met.win_h      = 780.f;
    rui::met.sidebar    = 210.f;
    rui::met.radius     = 14.f;
    rui::met.title_y    = 22.f;
    rui::met.card_head  = 36.f;
    rui::met.row        = 30.f;
    rui::met.row_slide  = 42.f;
    rui::met.row_combo  = 38.f;
    rui::met.row_kv     = 22.f;
    rui::met.row_note   = 16.f;
    rui::met.section_h  = 26.f;
    rui::met.row_in     = 12.f;

    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0.f, 0.f));
    ImGui::SetNextWindowSize(ImVec2(rui::met.win_w, rui::met.win_h));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::Begin("##sw3yx_menu", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                 ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    rui::shell(dl);
    rui::brand(dl);

    static const char* kPages[] = {
        "Aim Assist & Ballistics", "Visuals & ESP", "Mini-Radar",
        "World & Environment", "Skin & Character", "Settings & Palette"
    };
    const float fps = dbg.frame_ms > 0.01f ? 1000.f / dbg.frame_ms : 0.f;
    if (rui::header(dl, kPages[std::max(0, std::min(5, g_main_tab))],
                   dbg.driver_connected, fps)) {
        open = false;
    }

    // ---- left navigation dock (copied from the Worex rail)
    struct NavDef { const char* id; const char* glyph; const char* label; const char* sub; };
    static const NavDef kNav[] = {
        { "nav_aim",      "a", "Aim",      "Ballistics & Lock" },
        { "nav_visuals",  "e", "Visuals",  "Players, HUD & Loot" },
        { "nav_radar",    "e", "Radar",    "2D Tactical Scope" },
        { "nav_world",    "c", "World",    "Physics & Roulette" },
        { "nav_skin",     "m", "Skin",     "Skins & Characters" },
        { "nav_settings", "m", "Settings", "Themes & Config" },
    };
    float ny = 104.f;
    for (int i = 0; i < 6; ++i) {
        const bool sel = (g_main_tab == i);
        if (rui::nav_item(dl, kNav[i].id, kNav[i].glyph, kNav[i].label,
                          12.f, rui::met.sidebar - 12.f, ny, 50.f, sel))
            g_main_tab = i;
        rui::text(dl, rui::fonts::micro, 56.f, ny + 30.f,
                  rui::u32(sel ? rui::col.text : rui::col.muted), kNav[i].sub);
        ny += 56.f;
    }

    // ---- sidebar footer
    {
        const float fy = rui::met.win_h - 86.f;
        dl->AddLine(ImVec2(18.f, fy), ImVec2(rui::met.sidebar - 18.f, fy),
                    rui::u32(rui::col.divider), 1.f);
        dl->AddCircleFilled(ImVec2(25.f, fy + 22.f), 3.2f,
                            rui::u32(dbg.driver_connected ? rui::col.green : rui::col.red), 12);
        rui::text(dl, rui::fonts::caps, 36.f, fy + 14.f, rui::u32(rui::col.text_hi), "sw3yx 1.2.1");
        rui::text(dl, rui::fonts::micro, 18.f, fy + 38.f, rui::u32(rui::col.muted),
                  "Local session  |  No telemetry");
        rui::text(dl, rui::fonts::micro, 18.f, fy + 54.f, rui::u32(rui::col.faint),
                  "sw3yx layout  |  Native overlay");
    }

    // ---- page subtitle tabs
    const float WX0 = 232.f, WX1 = 1038.f;
    const float LX0 = 232.f, LX1 = 629.f;   // left card column
    const float RX0 = 641.f, RX1 = 1038.f;  // right card column
    dl->AddLine(ImVec2(WX0, 96.f), ImVec2(WX1, 96.f), rui::u32(rui::col.divider), 1.f);

    auto section_heading = [&](const char* title, const char* sub) {
        rui::text(dl, rui::fonts::caption, WX0 + 2.f, 64.f, rui::u32(rui::col.text), title);
        if (sub && sub[0])
            rui::text(dl, rui::fonts::micro, WX0 + 2.f + rui::text_width(rui::fonts::caption, title) + 10.f,
                      67.f, rui::u32(rui::col.muted), sub);
    };

    static const char* kAimTabs[]   = { "Aimbot", "Triggerbot" };
    static const char* kVisTabs[]   = { "Players", "Labels", "Chams", "Loot", "Camera" };
    static const char* kWorldTabs[] = { "Environment", "Casino" };
    static const char* kSkinTabs[]  = { "General", "Outfit", "Vehicles", "Weapons" };

    // =====================================================================
    // AIM
    // =====================================================================
    if (g_main_tab == 0) {
        rui::tabs(dl, "aim_tabs", kAimTabs, 2, &g_aim_sub, WX0 + 2.f, 58.f);
        section_heading(g_aim_sub == 0 ? "Aimbot" : "Triggerbot",
                        g_aim_sub == 0 ? "Trajectory calculation, joint locking and FOV acquisition."
                                       : "Instant target activation and timing controls.");

        if (g_aim_sub == 0) {
            static const char* kBoneGroups[] = {
                "Head", "Neck", "Chest", "Pelvis", "Closest Joint",
                "Arms", "Legs", "Face", "Hands", "Feet"
            };
            static const char* kBindKeys[] = {
                "Alt (Menu)", "Right Mouse", "Mouse 5", "Mouse 4", "Left Mouse"
            };
            static const char* kAimPriority[] = {
                "FOV Nearest", "Distance + Center", "Weakest Health", "Nearest Cursor"
            };

            // ---- left: Aim Targeting
            rui::card_begin(dl, "aim_target", "Aim Targeting", LX0, 108.f, LX1, 548.f);
            rui::card_section(dl, "Acquisition");
            rui::toggle_row(dl, "Enable Aimbot", &aim.enabled);
            rui::toggle_row(dl, "Draw FOV Circle", &aim.show_fov);
            rui::toggle_row(dl, "Lock Marker", &aim.show_target);
            rui::toggle_row(dl, "Target Clan Members", &aim.target_clan);
            rui::toggle_row(dl, "Target Police Coworkers", &aim.target_police);
            rui::card_section(dl, "Role Filters");
            rui::toggle_row(dl, "Police", &aim.role_police);
            rui::toggle_row(dl, "Robber", &aim.role_robber);
            rui::toggle_row(dl, "Civilian", &aim.role_civil);
            rui::disabled_row(dl, "Visible Only (LOS)", "Not available");
            rui::note_row(dl, "Aimbot is off by default. LOS wall checks are not available in HVR.",
                          rui::col.muted);
            rui::card_end();

            // ---- left: Combat Audio & Hit Sounds
            rui::card_begin(dl, "aim_audio", "Combat Audio & Hit Sounds", LX0, 560.f, LX1, 692.f);
            rui::disabled_row(dl, "Hit Sound Effect");
            rui::disabled_row(dl, "Hit Sound Volume");
            rui::note_row(dl, "Combat audio cues are not included in this build.", rui::col.muted);
            rui::card_end();

            // ---- right: Control & Dynamics
            rui::card_begin(dl, "aim_control", "Control & Steering", RX0, 108.f, RX1, 452.f);
            rui::card_section(dl, "Targeting");
            rui::combo_row(dl, "Target Bone Group", &aim.region, kBoneGroups, 10);
            int key_idx = AimbotConfig::key_index_from_vk(aim.aim_key);
            if (rui::combo_row(dl, "Hold Activation Key", &key_idx, kBindKeys, 5))
                aim.aim_key = AimbotConfig::key_vk_at(key_idx);
            rui::slider_row(dl, "FOV Radius", &aim.fov, 30.f, 600.f, "%.0f px");
            float cal = (float)aim.aim_cal;
            if (rui::slider_row(dl, "Aim Calibration", &cal, 10.f, 2000.f, "%.0f"))
                aim.aim_cal = std::max(10, std::min(2000, (int)(cal + 0.5f)));
            rui::slider_row(dl, "Max Aim Range", &aim.max_range, 0.f, 1000.f, "%.0f m");
            rui::slider_row(dl, "Head Trim", &aim.head_dy, -200.f, 200.f, "%.0f mm");
            rui::note_row(dl, "Max Aim Range 0 = unlimited. Female head trim is not available.",
                          rui::col.muted);
            rui::card_end();

            // ---- right: Advanced Aim
            rui::card_begin(dl, "aim_advanced", "Advanced Aim", RX0, 464.f, RX1, 692.f);
            rui::toggle_row(dl, "Skip Knocked Down", &aim.skip_down);
            rui::toggle_row(dl, "Silent Aim (LookDirection)", &aim.silent);
            rui::toggle_row(dl, "Closest Target First", &aim.closest_first);
            rui::combo_row(dl, "Target Priority", &aim.priority, kAimPriority, 4);
            rui::note_row(dl, "Silent Aim writes the local LookDirection instead of the mouse.",
                          rui::col.muted);
            rui::note_row(dl, "Closest First applies to the FOV Nearest priority.", rui::col.muted);
            rui::card_end();
        } else {
            rui::card_begin(dl, "trig_main", "Zero-Latency Triggerbot", LX0, 108.f, LX1, 412.f);
            rui::disabled_row(dl, "Enable Triggerbot");
            rui::disabled_row(dl, "Always Active (No Key)");
            rui::disabled_row(dl, "Team Check");
            rui::note_row(dl, "Triggerbot is not included in this sw3yx build.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "trig_bind", "Triggerbot Timing & Bind", RX0, 108.f, RX1, 412.f);
            rui::disabled_row(dl, "Triggerbot Hold Key");
            rui::disabled_row(dl, "Trigger Delay");
            rui::disabled_row(dl, "Hit Sound Effect");
            rui::note_row(dl, "No trigger input is written by the external backend.", rui::col.muted);
            rui::card_end();
        }
    }
    // =====================================================================
    // VISUALS
    // =====================================================================
    else if (g_main_tab == 1) {
        rui::tabs(dl, "vis_tabs", kVisTabs, 5, &g_vis_sub, WX0 + 2.f, 58.f);
        section_heading(g_vis_sub == 0 ? "Players" :
                        (g_vis_sub == 1 ? "Labels" :
                        (g_vis_sub == 2 ? "Chams" :
                        (g_vis_sub == 3 ? "Loot" : "FOV Changer"))),
                        g_vis_sub == 0 ? "Target filtering, player rendering and colors."
                                       : (g_vis_sub == 1 ? "Player info labels and health palette."
                                       : (g_vis_sub == 2 ? "Skinned character mesh rendering on the live rig."
                                       : (g_vis_sub == 3 ? "World loot, containers and rarity filters."
                                                         : "Wider field of view through the Cinemachine camera lens."))));

        if (g_vis_sub == 0) {
            static const char* kEspStyles[] = { "Cyber Visor", "Prism Edge", "Wire 3D" };
            static const char* kSnaplines[] = { "Bottom Center", "Screen Center" };

            rui::card_begin(dl, "vis_master", "Master & Targets", LX0, 108.f, LX1, 396.f);
            rui::toggle_row(dl, "Enable Overlay", &esp.enabled);
            rui::toggle_row(dl, "Show Own Character", &esp.draw_local);
            rui::toggle_row(dl, "Team Check", &esp.team_check);
            rui::toggle_row(dl, "Show Dead", &esp.show_dead);
            rui::combo_row(dl, "ESP Design", &esp.box_style, kEspStyles, 3);
            rui::toggle_row(dl, "Clan Members", &esp.clan);
            rui::toggle_row(dl, "Police Coworkers", &esp.police);
            rui::note_row(dl, "Vehicle chams and loot are not available in this build.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "vis_render", "Player Rendering", LX0, 408.f, LX1, 762.f);
            rui::toggle_row(dl, "Bounding Boxes", &esp.box);
            rui::toggle_row(dl, "Bone Skeleton", &esp.skeleton);
            rui::toggle_row(dl, "Skeleton Limbs", &esp.skeleton_limbs);
            rui::toggle_row(dl, "Head Marker", &esp.head_circle);
            rui::disabled_row(dl, "Head Dot (not in original ESP)");
            rui::toggle_row(dl, "Cat Ears", &esp.cat_ears);
            rui::toggle_row(dl, "Snaplines", &esp.tracers);
            rui::combo_row(dl, "Snapline Origin", &esp.tracer_origin, kSnaplines, 2);
            rui::toggle_row(dl, "Offscreen Arrows", &esp.arrows);
            rui::card_end();

            rui::card_begin(dl, "vis_range", "Distance & Stroke", RX0, 108.f, RX1, 432.f);
            rui::slider_row(dl, "Max ESP Distance", &esp.max_distance, 50.f, 1500.f, "%.0f m");
            rui::slider_row(dl, "Skeleton Distance", &esp.skel_distance, 0.f, 1500.f, "%.0f m");
            rui::slider_row(dl, "Overlay Line Width", &esp.line_w, 1.f, 4.f, "%.1f px");
            rui::slider_row(dl, "Health Bar Width", &esp.hp_bar_width, 1.f, 6.f, "%.1f px");
            rui::slider_row(dl, "Offscreen Arrow Size", &esp.arrow_size, 6.f, 26.f, "%.0f px");
            rui::toggle_row(dl, "Health Bar", &esp.health_bar);
            rui::toggle_row(dl, "Health Gradient", &esp.hp_gradient);
            rui::card_end();

            rui::card_begin(dl, "vis_colors", "Marker Colors", RX0, 444.f, RX1, 762.f);
            rui::toggle_row(dl, "Override Element Colors", &esp.override_element_colors);
            rui::colour_row(dl, "Box Top", esp.box_color);
            rui::colour_row(dl, "Box Bottom", esp.box_color2);
            rui::colour_row(dl, "Skeleton Local", esp.skel_color);
            rui::colour_row(dl, "Skeleton Target", esp.skel_color2);
            rui::colour_row(dl, "Head Marker", esp.head_dot_color);
            rui::colour_row(dl, "Local Player", esp.local_color);
            rui::colour_row(dl, "Offscreen Arrow", esp.arrow_color);
            rui::card_end();
        } else if (g_vis_sub == 1) {
            rui::card_begin(dl, "lbl_info", "Player Info Labels", LX0, 108.f, LX1, 580.f);
            rui::toggle_row(dl, "Player Name", &esp.name);
            rui::toggle_row(dl, "Class / Role Badge", &esp.role);
            rui::toggle_row(dl, "Distance", &esp.distance);
            rui::toggle_row(dl, "Health Number", &esp.health_num);
            rui::toggle_row(dl, "Weapon Label", &esp.weapon);
            rui::disabled_row(dl, "Weapon Icon");
            rui::toggle_row(dl, "Vehicle Marker", &esp.vehicle);
            rui::toggle_row(dl, "Armor Tag", &esp.armor);
            rui::toggle_row(dl, "Crouch Tag", &esp.crouch);
            rui::disabled_row(dl, "Cash Indicator");
            float hp_hi = (float)esp.hp_thresh_high;
            if (rui::slider_row(dl, "HP High Threshold", &hp_hi, 50.f, 100.f, "%.0f%%"))
                esp.hp_thresh_high = std::max(0, std::min(100, (int)(hp_hi + 0.5f)));
            float hp_mid = (float)esp.hp_thresh_mid;
            if (rui::slider_row(dl, "HP Mid Threshold", &hp_mid, 10.f, 60.f, "%.0f%%"))
                esp.hp_thresh_mid = std::max(0, std::min(100, (int)(hp_mid + 0.5f)));
            rui::note_row(dl, "Cash indicators and loot markers are not available in this build.", rui::col.muted);
            rui::card_end();

            char ent_buf[32], drawn_buf[32], ft_buf[32], cham_buf[32];
            std::snprintf(ent_buf, sizeof(ent_buf), "%d", dbg.entity_count);
            std::snprintf(drawn_buf, sizeof(drawn_buf), "%d", dbg.drawn_count);
            std::snprintf(ft_buf, sizeof(ft_buf), "%.1f ms", dbg.frame_ms);
            if (!esp.enabled || !esp.chams_enabled)
                std::snprintf(cham_buf, sizeof(cham_buf), "Off");
            else
                std::snprintf(cham_buf, sizeof(cham_buf), "%d mesh%s", dbg.cham_players,
                              dbg.cham_players == 1 ? "" : "es");
            rui::card_begin(dl, "lbl_live", "Live Status", RX0, 108.f, RX1, 420.f);
            rui::card_section(dl, "Session");
            rui::kv_row(dl, "ESP State", esp.enabled ? "Enabled" : "Disabled",
                        esp.enabled ? rui::col.green : rui::col.red);
            rui::kv_row(dl, "Entities", ent_buf, rui::col.text_hi);
            rui::kv_row(dl, "Drawn Elements", drawn_buf, rui::col.text_hi);
            rui::kv_row(dl, "Chams", cham_buf, rui::col.text_hi);
            rui::kv_row(dl, "View Matrix", dbg.have_view ? "Ready" : "Waiting",
                        dbg.have_view ? rui::col.green : rui::col.accent);
            rui::kv_row(dl, "Driver Link", dbg.driver_connected ? "Online" : "Offline",
                        dbg.driver_connected ? rui::col.green : rui::col.red);
            rui::kv_row(dl, "Frame Time", ft_buf, rui::col.text);
            rui::kv_row(dl, "Menu Hotkey", "INSERT / F2 / F9", rui::col.text);
            rui::kv_row(dl, "Stream Proof", "Always On", rui::col.green);
            rui::note_row(dl, "Label changes apply live on the next frame.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "lbl_hpcol", "Health Bar Palette", RX0, 432.f, RX1, 640.f);

            rui::colour_row(dl, "Healthy Segment", esp.hp_high);
            rui::colour_row(dl, "Mid Segment", esp.hp_mid);
            rui::colour_row(dl, "Low Segment", esp.hp_low);
            rui::note_row(dl, "Gradient blends these three colors across the bar.", rui::col.muted);
            rui::card_end();
        } else if (g_vis_sub == 2) {
            rui::card_begin(dl, "cham_cfg", "Player Chams", LX0, 108.f, LX1, 392.f);
            rui::toggle_row(dl, "Enable Player Chams", &esp.chams_enabled);
            rui::toggle_row(dl, "Use Custom Chams Color", &esp.chams_override_color);
            rui::colour_row(dl, "Chams Color", esp.chams_color);
            rui::slider_row(dl, "Chams Opacity", &esp.chams_opacity, 0.f, 1.f, "%.2f");
            rui::slider_row(dl, "Chams Distance", &esp.chams_distance, 0.f, 1500.f, "%.0f m");
            rui::note_row(dl, "Chams Distance 0 m follows Max ESP Distance.", rui::col.muted);
            rui::note_row(dl, "Opacity 0.40 matches the original 0x66 alpha.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "cham_filters", "Visibility Filters", LX0, 404.f, LX1, 560.f);
            rui::toggle_row(dl, "Show Own Character", &esp.draw_local);
            rui::toggle_row(dl, "Clan Members", &esp.clan);
            rui::toggle_row(dl, "Police Coworkers", &esp.police);
            rui::note_row(dl, "Chams share the ESP self and relationship filters.", rui::col.muted);
            rui::card_end();

            char cham_mode[48], cham_dist[32], cham_players[32], cham_tris[32], cham_op[32];
            std::snprintf(cham_mode, sizeof(cham_mode), "%s",
                          esp.chams_override_color ? "Custom color" : "Player / role colors");
            if (esp.chams_distance > 0.f)
                std::snprintf(cham_dist, sizeof(cham_dist), "%.0f m", esp.chams_distance);
            else
                std::snprintf(cham_dist, sizeof(cham_dist), "Max ESP (%.0f m)", esp.max_distance);
            std::snprintf(cham_players, sizeof(cham_players), "%d", dbg.cham_players);
            std::snprintf(cham_tris, sizeof(cham_tris), "%d", dbg.cham_tris);
            std::snprintf(cham_op, sizeof(cham_op), "%.2f", esp.chams_opacity);
            rui::card_begin(dl, "cham_status", "Chams Status", RX0, 108.f, RX1, 420.f);
            rui::card_section(dl, "Renderer");
            rui::kv_row(dl, "Player Chams", esp.chams_enabled ? "Enabled" : "Disabled",
                        esp.chams_enabled ? rui::col.green : rui::col.muted);
            rui::kv_row(dl, "Color Mode", cham_mode, rui::col.text);
            rui::kv_row(dl, "Opacity", cham_op, rui::col.text);
            rui::kv_row(dl, "Distance", cham_dist, rui::col.text);
            rui::kv_row(dl, "Live Meshes", cham_players, rui::col.text_hi);
            rui::kv_row(dl, "Triangles", cham_tris, rui::col.text_hi);
            rui::note_row(dl, "Vehicle chams and loot overlays are not available in this build.",
                          rui::col.muted);
            rui::card_end();
        } else if (g_vis_sub == 4) {
            rui::card_begin(dl, "fov_cfg", "FOV Changer", LX0, 108.f, LX1, 400.f);
            rui::toggle_row(dl, "Enable FOV Changer", &fov.enabled);
            rui::slider_row(dl, "Field of View", &fov.fov, fov.min_fov, fov.max_fov, "%.0f deg");
            rui::disabled_row(dl, "Toggle Hotkey", "X (game focused)");
            rui::note_row(dl, "Press X in-game with the menu closed to toggle the FOV lock.", rui::col.muted);
            rui::note_row(dl, "Method: CinemachineBrain virtual camera lens (guide brain+0xA0 -> +0xB8).", rui::col.muted);
            rui::note_row(dl, "No raw camera or skybox writes; the original FOV is restored on disable/unload/reload.", rui::col.muted);
            rui::card_end();

            char fov_state[32], fov_live[32], fov_eff[32], fov_tgt[32], fov_wr[64];
            std::snprintf(fov_state, sizeof(fov_state), "%s", fov.enabled ? "Enabled" : "Disabled");
            std::snprintf(fov_live, sizeof(fov_live), "%s", dbg.fov_live ? "Live" : (fov.enabled ? "Waiting" : "Off"));
            std::snprintf(fov_eff, sizeof(fov_eff), "%.1f deg", dbg.fov_val);
            std::snprintf(fov_tgt, sizeof(fov_tgt), "%.0f deg", fov.fov);
            std::snprintf(fov_wr, sizeof(fov_wr), "%llu writes / %llu restores",
                          (unsigned long long)dbg.fov_writes, (unsigned long long)dbg.fov_restores);
            rui::card_begin(dl, "fov_status", "FOV Status", RX0, 108.f, RX1, 400.f);
            rui::card_section(dl, "Readout");
            rui::kv_row(dl, "FOV Changer", fov_state, fov.enabled ? rui::col.green : rui::col.muted);
            rui::kv_row(dl, "Lens Override", fov_live, dbg.fov_live ? rui::col.green : rui::col.text);
            rui::kv_row(dl, "Effective FOV", fov_eff, rui::col.text_hi);
            rui::kv_row(dl, "Target FOV", fov_tgt, rui::col.text);
            rui::kv_row(dl, "Toggle Hotkey", "X", rui::col.text);
            rui::kv_row(dl, "Method", "Cinemachine lens", rui::col.text);
            rui::kv_row(dl, "Lens I/O", fov_wr, rui::col.text);
            rui::kv_row(dl, "Detail", dbg.fov_diag.c_str(), rui::col.muted);
            rui::note_row(dl, "ESP projection and aimbot acquisition use the overridden FOV while live.", rui::col.muted);
            rui::card_end();
        } else {
            rui::card_begin(dl, "loot_entities", "Loot Entities", LX0, 108.f, LX1, 430.f);
            rui::disabled_row(dl, "Loose World Items");
            rui::disabled_row(dl, "Loot Spawn Nodes");
            rui::disabled_row(dl, "Containers & Safes");
            rui::disabled_row(dl, "Doors & Portals");
            rui::disabled_row(dl, "Dropped Player Loot");
            rui::disabled_row(dl, "Vehicle Cargo Loot");
            rui::note_row(dl, "Loot ESP and container markers are not available in this build.",
                          rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "loot_rarity", "Rarity Filter", RX0, 108.f, RX1, 430.f);
            rui::disabled_row(dl, "No Rarity");
            rui::disabled_row(dl, "Common");
            rui::disabled_row(dl, "Uncommon");
            rui::disabled_row(dl, "Rare");
            rui::disabled_row(dl, "Epic");
            rui::disabled_row(dl, "Legendary");
            rui::disabled_row(dl, "Exotic");
            rui::note_row(dl, "Rarity tiers are not available in this build.", rui::col.muted);
            rui::card_end();
        }
    }
    // =====================================================================
    // RADAR
    // =====================================================================
    else if (g_main_tab == 2) {
        section_heading("Mini-Radar", "Original top-left minimap overlay, camera-forward."
                                        " World markers and labels are not available.");
        rui::card_begin(dl, "radar_cfg", "Radar Configuration", LX0, 108.f, LX1, 424.f);
        rui::toggle_row(dl, "Show Mini-Radar", &esp.radar_enabled);
        rui::toggle_row(dl, "Clan Members", &esp.clan);
        rui::toggle_row(dl, "Police Coworkers", &esp.police);
        rui::disabled_row(dl, "Include World Markers");
        rui::slider_row(dl, "Radar Zoom Radius", &esp.radar_range, 25.f, 500.f, "%.0f m");
        rui::note_row(dl, "Transparent centre overlays the game's minimap; drag to reposition.",
                      rui::col.muted);
        rui::note_row(dl, "Fixed top-left anchor and camera-forward rotation; no HUD size.",
                      rui::col.muted);
        rui::card_end();

        char rng_buf[32], pos_buf[64];
        std::snprintf(rng_buf, sizeof(rng_buf), "%.0f m", esp.radar_range);
        if (esp.radar_x < 0.f)
            std::snprintf(pos_buf, sizeof(pos_buf), "Minimap anchor (auto)");
        else
            std::snprintf(pos_buf, sizeof(pos_buf), "%.0f, %.0f", esp.radar_x, esp.radar_y);

        rui::card_begin(dl, "radar_status", "Radar Status", RX0, 108.f, RX1, 424.f);
        rui::card_section(dl, "Readout");
        rui::kv_row(dl, "Radar", esp.radar_enabled ? "Visible" : "Hidden",
                    esp.radar_enabled ? rui::col.green : rui::col.muted);
        rui::kv_row(dl, "Zoom Radius", rng_buf, rui::col.text_hi);
        rui::kv_row(dl, "Position", pos_buf, rui::col.text);
        rui::kv_row(dl, "Rotation", "Camera forward", rui::col.text);
        rui::kv_row(dl, "Names / Distance", "Not available", rui::col.muted);
        rui::kv_row(dl, "World Markers", "Not available", rui::col.muted);
        rui::card_end();
    }
    // =====================================================================
    // WORLD
    // =====================================================================
    else if (g_main_tab == 3) {
        rui::tabs(dl, "world_tabs", kWorldTabs, 2, &g_world_sub, WX0 + 2.f, 58.f);
        section_heading(g_world_sub == 0 ? "Environment" : "Casino",
                        g_world_sub == 0 ? "Vision, fog, recoil, loot and freecam modules."
                                         : "Roulette signal prediction and live table HUD.");

        if (g_world_sub == 0) {
            rui::card_begin(dl, "world_vision", "Vision & Blinding Effects", LX0, 108.f, LX1, 346.f);
            rui::disabled_row(dl, "Anti-Flash (No Blind)");
            rui::disabled_row(dl, "Anti-Smoke (Clear Sight)");
            rui::disabled_row(dl, "Disable World Fog");
            rui::disabled_row(dl, "Custom Fog Tuning");
            rui::disabled_row(dl, "Fog Density");
            rui::disabled_row(dl, "Fog Start Distance");
            rui::note_row(dl, "World visual overrides are not included in this build.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "world_recoil", "Memory No-Recoil", LX0, 358.f, LX1, 478.f);
            rui::disabled_row(dl, "Enable Memory No-Recoil");
            rui::disabled_row(dl, "No-Recoil Strength");
            rui::note_row(dl, "Memory no-recoil is not available in this build.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "world_loot", "Instant Loot & Item Prices", LX0, 490.f, LX1, 606.f);
            rui::disabled_row(dl, "Enable Instant Loot");
            rui::disabled_row(dl, "Always Show Item Prices");
            rui::note_row(dl, "Instant loot and price badges are not available.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "world_freecam", "Freecam", LX0, 618.f, LX1, 762.f);
            rui::disabled_row(dl, "Enable Freecam");
            rui::disabled_row(dl, "Toggle Hotkey");
            rui::disabled_row(dl, "Freeze Character Input");
            rui::note_row(dl, "Fly speed and sensitivity tuning are not available.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "world_weather", "Fog & Weather", RX0, 108.f, RX1, 414.f);
            rui::disabled_row(dl, "Weather & Atmosphere");
            rui::disabled_row(dl, "Strength");
            rui::disabled_row(dl, "Hue");
            rui::disabled_row(dl, "Rain Simulation");
            rui::disabled_row(dl, "Snowfall");
            rui::disabled_row(dl, "Haze");
            rui::disabled_row(dl, "Vignette");
            rui::disabled_row(dl, "Lightning Flashes");
            rui::note_row(dl, "Weather simulation is not included in this build.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "world_tracers", "Shot Tracers", RX0, 426.f, RX1, 600.f);
            rui::disabled_row(dl, "Show Shot Tracers");
            rui::disabled_row(dl, "Tracer Fade Duration");
            rui::disabled_row(dl, "Tracer Stroke Width");
            rui::disabled_row(dl, "Tracer Glow Bloom");
            rui::note_row(dl, "Bullet trajectory rendering is not available.", rui::col.muted);
            rui::card_end();
        } else {
            rui::card_begin(dl, "casino_cfg", "Roulette Predictor Settings", LX0, 108.f, LX1, 420.f);
            rui::disabled_row(dl, "Enable Roulette Signal");
            rui::disabled_row(dl, "Show On-Screen Signal HUD");
            rui::disabled_row(dl, "Live Casino Radar");
            rui::note_row(dl, "Casino prediction and the roulette HUD are not included in this build.",
                          rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "casino_info", "Table & Rule Info", RX0, 108.f, RX1, 420.f);
            rui::card_section(dl, "Availability");
            rui::kv_row(dl, "Roulette Signal", "Not available", rui::col.muted);
            rui::kv_row(dl, "Signal HUD", "Not available", rui::col.muted);
            rui::kv_row(dl, "Table Readout", "Not available", rui::col.muted);
            rui::note_row(dl, "This tab keeps the sw3yx layout; no casino module is loaded.",
                          rui::col.muted);
            rui::card_end();
        }
    }
    // =====================================================================
    // SKIN
    // =====================================================================
    else if (g_main_tab == 4) {
        rui::tabs(dl, "skin_tabs", kSkinTabs, 4, &g_skin_sub, WX0 + 2.f, 58.f);
        section_heading(kSkinTabs[std::max(0, std::min(3, g_skin_sub))],
                        g_skin_sub == 0 ? "Skin unlocker and 3D logo modules."
                                        : "Character customization module.");

        if (g_skin_sub == 0) {
            rui::card_begin(dl, "skin_unlock", "Skin Unlocker", LX0, 108.f, LX1, 360.f);
            rui::disabled_row(dl, "Unlock All Skins");
            rui::note_row(dl, "Unlocks all paid, Battle Pass and locked skins.", rui::col.muted);
            rui::note_row(dl, "Not available in this sw3yx build.", rui::col.muted);
            rui::card_end();

            rui::card_begin(dl, "skin_logo", "3D SW3YX Logo", RX0, 108.f, RX1, 430.f);
            rui::disabled_row(dl, "Show 3D Logo");
            rui::disabled_row(dl, "Design");
            rui::disabled_row(dl, "Size");
            rui::disabled_row(dl, "Speed");
            rui::note_row(dl, "Extruded 3D logo rendering is not available in this build.",
                          rui::col.muted);
            rui::card_end();
        } else {
            const char* title = g_skin_sub == 1 ? "Outfit Changer"
                              : g_skin_sub == 2 ? "Vehicle Skin Changer" : "Weapon Skin Changer";
            const char* row = g_skin_sub == 1 ? "Outfit Changer"
                            : g_skin_sub == 2 ? "Vehicle Skin Changer" : "Weapon Skin Changer";
            rui::card_begin(dl, "skin_soon", title, LX0, 108.f, WX1, 380.f);
            rui::disabled_row(dl, row, "Coming soon");
            rui::note_row(dl, "Not available in this sw3yx build.", rui::col.muted);
            rui::card_end();
        }
    }
    // =====================================================================
    // SETTINGS
    // =====================================================================
    else {
        section_heading("Settings & Palette", "Interface, hotkeys, profile and color palettes.");

        rui::card_begin(dl, "set_iface", "Interface & Display", LX0, 108.f, LX1, 318.f);
        rui::disabled_row(dl, "Hide on Alt-Tab (Game Focus)", "Always on");
        rui::disabled_row(dl, "Stream Proof (OBS / Discord Hide)", "Always on");
        rui::disabled_row(dl, "Menu Toggle Hotkey", "INSERT / F2 / F9");
        rui::note_row(dl, "Focus and capture exclusion follow the game window.", rui::col.muted);
        rui::card_end();

        static const char* kAimKeys[] = {
            "Alt (Menu)", "Right Mouse", "Mouse 5", "Mouse 4", "Left Mouse"
        };
        rui::card_begin(dl, "set_keys", "Hotkeys & System Focus", LX0, 330.f, LX1, 528.f);
        int key_idx = AimbotConfig::key_index_from_vk(aim.aim_key);
        if (rui::combo_row(dl, "Aim Activation Key", &key_idx, kAimKeys, 5))
            aim.aim_key = AimbotConfig::key_vk_at(key_idx);
        rui::disabled_row(dl, "Triggerbot Hold Key");
        rui::disabled_row(dl, "Freecam Toggle Key");
        rui::disabled_row(dl, "Menu Toggle Hotkey", "INSERT / F2 / F9");
        rui::note_row(dl, "Aim key values are shared with the Aim page.", rui::col.muted);
        rui::card_end();

        rui::card_begin(dl, "set_profile", "Profile & Security", LX0, 540.f, LX1, 762.f);
        rui::card_section(dl, "Runtime");
        rui::kv_row(dl, "Session", "Local only", rui::col.green);
        rui::kv_row(dl, "Authorization", "Offline (no server)", rui::col.text);
        rui::kv_row(dl, "Telemetry", "None", rui::col.text);
        rui::kv_row(dl, "Hypervisor", "hyper-reV channel", rui::col.text);
        rui::kv_row(dl, "Build", "sw3yx 1.2.1", rui::col.text);
        if (rui::button_row(dl, "unload_btn", "UNLOAD & DETACH", true))
            unload_requested = true;
        rui::card_end();

        rui::card_begin(dl, "set_markers", "Markers Palette", RX0, 108.f, RX1, 472.f);
        rui::toggle_row(dl, "Override Element Colors", &esp.override_element_colors);
        rui::colour_row(dl, "Default Target Box", esp.box_color);
        rui::colour_row(dl, "Downed Player Marker", esp.box_color2);
        rui::colour_row(dl, "Bone Skeleton", esp.skel_color);
        rui::colour_row(dl, "Head Marker", esp.head_dot_color);
        rui::colour_row(dl, "Player Name Label", esp.local_color);
        rui::colour_row(dl, "Offscreen Arrow", esp.arrow_color);
        rui::note_row(dl, "Box, skeleton, head and player colors.", rui::col.muted);
        rui::card_end();

        rui::card_begin(dl, "set_hud", "HUD & Reticle Palette", RX0, 484.f, RX1, 762.f);
        rui::colour_row(dl, "Health High", esp.hp_high);
        rui::colour_row(dl, "Health Mid", esp.hp_mid);
        rui::colour_row(dl, "Health Low", esp.hp_low);
        rui::card_space(4.f);
        rui::note_row(dl, "HUD accent uses sw3yx Arctic Cyan (#06B6D4).", rui::col.muted);
        rui::note_row(dl, "FOV ring uses the fixed overlay reticle tone.", rui::col.muted);
        rui::card_end();
    }

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

// ---------------------------------------------------------------------------
// ESP overlay renderer: old rr_draw.c Direct2D look on the ImGui draw list.
// Text is top-left anchored, centred by measured width; outlined labels use
// the same 4-direction 1 px black halo (0xC0000000) as gpu.cpp text_run.
// ---------------------------------------------------------------------------
inline void esp_text(ImDrawList* dl, ImFont* font, const char* s, float x, float y,
                     float size, ImU32 col, bool outline) {
    if (!s || !s[0]) return;
    if (outline) {
        static const float ox[4] = { -1.f, 1.f, 0.f, 0.f };
        static const float oy[4] = { 0.f, 0.f, -1.f, 1.f };
        for (int i = 0; i < 4; ++i)
            dl->AddText(font, size, ImVec2(x + ox[i], y + oy[i]),
                        IM_COL32(0, 0, 0, 192), s);
    }
    dl->AddText(font, size, ImVec2(x, y), col, s);
}

inline void draw_esp(ImDrawList* dl, const EspDraw& d) {
    if (!dl) return;
    ImFont* font = ImGui::GetFont();

    // Filled boxes are an optional HVR extra; old boxes are corner strokes only.
    for (const auto& g : d.grads) {
        const ImU32 c0 = ImGui::ColorConvertFloat4ToU32(ImVec4(g.r1, g.g1, g.b1, g.a1));
        const ImU32 c1 = ImGui::ColorConvertFloat4ToU32(ImVec4(g.r2, g.g2, g.b2, g.a2));
        dl->AddRectFilledMultiColor(ImVec2(g.x1, g.y1), ImVec2(g.x2, g.y2), c0, c0, c1, c1);
    }
    for (const auto& t : d.tris) {
        dl->AddTriangleFilled(ImVec2(t.x1, t.y1), ImVec2(t.x2, t.y2), ImVec2(t.x3, t.y3),
            ImGui::ColorConvertFloat4ToU32(ImVec4(t.r, t.g, t.b, t.a)));
    }
    for (const auto& b : d.boxes) {
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(b.r, b.g, b.b, b.a));
        if (b.filled)
            dl->AddRectFilled(ImVec2(b.x1, b.y1), ImVec2(b.x2, b.y2), col, b.rounding);
        else
            dl->AddRect(ImVec2(b.x1, b.y1), ImVec2(b.x2, b.y2), col, b.rounding, 0,
                        b.thickness > 0.f ? b.thickness : 1.f);
    }

    // Old r_ellipse / r_fill_ellipse: stroke clamps to >= 1 px.
    for (const auto& c : d.circles) {
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(c.r, c.g, c.b, c.a));
        if (c.filled) dl->AddEllipseFilled(ImVec2(c.x, c.y), ImVec2(c.radius, c.radius), col);
        else          dl->AddEllipse(ImVec2(c.x, c.y), ImVec2(c.radius, c.radius), col, 0.f, 0,
                                     c.thickness > 0.f ? c.thickness : 1.f);
    }

    // Old r_line + gpu_pen: width clamps to >= 1 px per segment.
    for (const auto& l : d.lines) {
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(l.r, l.g, l.b, l.a));
        dl->AddLine(ImVec2(l.x1, l.y1), ImVec2(l.x2, l.y2), col,
                    l.thickness > 0.f ? l.thickness : 1.f);
    }

    // Old role badge: filled pill ellipse (bg alpha 170), 13 px dark text.
    for (const auto& b : d.badges) {
        if (!b.buf[0]) continue;
        const float size = 13.f;
        const ImVec2 ts = font->CalcTextSizeA(size, FLT_MAX, 0.f, b.buf);
        const float tw = ts.x + 12.f;
        const ImU32 bg = ImGui::ColorConvertFloat4ToU32(ImVec4(b.r, b.g, b.b, b.a));
        dl->AddEllipseFilled(ImVec2(b.x, b.y), ImVec2(tw * 0.5f, 8.f), bg);
        dl->AddText(font, size, ImVec2(b.x - ts.x * 0.5f, b.y - 7.f),
                    IM_COL32(10, 12, 16, 255), b.buf);
    }

    for (const auto& t : d.texts) {
        if (!t.buf[0]) continue;
        const float size = t.size > 0.f ? t.size : 12.f;
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(t.r, t.g, t.b, t.a));
        const ImVec2 ts = font->CalcTextSizeA(size, FLT_MAX, 0.f, t.buf);
        float x = t.x;
        if (t.centered) x -= ts.x * 0.5f;
        const float y = t.y;
        if (t.boxed) {
            dl->AddRectFilled(ImVec2(x - 4.f, y - 2.f),
                              ImVec2(x + ts.x + 4.f, y + ts.y + 2.f),
                              IM_COL32(8, 8, 11, 190), 3.f);
            dl->AddRect(ImVec2(x - 4.f, y - 2.f),
                        ImVec2(x + ts.x + 4.f, y + ts.y + 2.f),
                        IM_COL32(44, 40, 48, 190), 3.f, 0, 1.f);
        }
        esp_text(dl, font, t.buf, x, y, size, col, t.outline);
    }
}

// ---------------------------------------------------------------------------
// Aimbot FOV ring
// ---------------------------------------------------------------------------
inline void draw_fov_circle(ImDrawList* dl, int w, int h, const AimbotConfig& aim) {
    if (!aim.enabled || !aim.show_fov) return;
    const float r = std::max(4.f, aim.fov);
    const ImVec2 c(w * 0.5f, h * 0.5f);
    dl->AddCircle(c, r, IM_COL32(225, 228, 236, 255), 128, 1.5f);
}

// ---------------------------------------------------------------------------
// Old rr_draw.c radar: transparent centre over the game's minimap, border
// only, camera-forward projection, no labels or background fill.
// ---------------------------------------------------------------------------
inline void draw_radar(ImDrawList* dl, const std::vector<Entity>& entities,
                       const Vec3& local_pos, const Vec3& cam_fwd,
                       int vw, int vh, float rx, float ry, float rw, float rh,
                       const EspConfig& cfg) {
    if (!dl || rw < 70.f || rh < 70.f || cfg.radar_range <= 0.f) return;

    const Entity* local = nullptr;
    for (const auto& e : entities) {
        if (e.local) { local = &e; break; }
    }
    if (!local) return;

    float fx = cam_fwd.x, fz = cam_fwd.z;
    const float len = std::sqrt(fx * fx + fz * fz);
    if (!(len > 0.01f) || !std::isfinite(len)) { fx = 0.f; fz = 1.f; }
    else { fx /= len; fz /= len; }

    const float range = std::max(1.f, cfg.radar_range);
    const float cx = rx + rw * 0.5f;
    const float cy = ry + rh * 0.5f;
    const float plot_x = rw * 0.5f - 6.f;
    const float plot_y = rh * 0.5f - 6.f;
    const Vec3& lp = local->position;
    (void)local_pos; (void)vw; (void)vh;

    // Transparent centre leaves the game's map and icons visible.
    dl->AddRect(ImVec2(rx, ry), ImVec2(rx + rw, ry + rh),
                IM_COL32(230, 224, 245, 180), 0.f, 0, 1.f);

    const unsigned rel_allowed = (cfg.clan ? kRelClan : 0u) | (cfg.police ? kRelPolice : 0u);
    for (const auto& e : entities) {
        if (e.local) continue;
        if ((e.relationships & ~rel_allowed) != 0u) continue;
        const float dx = e.position.x - lp.x;
        const float dz = e.position.z - lp.z;
        const float lateral = dx * fz - dz * fx;
        const float forward = dx * fx + dz * fz;
        if (!(std::fabs(lateral) <= range && std::fabs(forward) <= range)) continue;
        const float x = cx + lateral * (plot_x / range);
        const float y = cy - forward * (plot_y / range);
        if (!std::isfinite(x) || !std::isfinite(y)) continue;

        float rgb[3];
        rr_player_color(e, rgb);
        const ImU32 col = IM_COL32((int)(std::min(1.f, std::max(0.f, rgb[0])) * 255.f + 0.5f),
                                   (int)(std::min(1.f, std::max(0.f, rgb[1])) * 255.f + 0.5f),
                                   (int)(std::min(1.f, std::max(0.f, rgb[2])) * 255.f + 0.5f), 255);
        if (e.dead) {
            dl->AddEllipse(ImVec2(x, y), ImVec2(3.f, 3.f), col, 0.f, 0, 1.f);
        } else {
            dl->AddEllipseFilled(ImVec2(x, y), ImVec2(4.5f, 4.5f), IM_COL32(16, 11, 25, 255));
            dl->AddEllipseFilled(ImVec2(x, y), ImVec2(3.1f, 3.1f), col);
        }
    }
}
