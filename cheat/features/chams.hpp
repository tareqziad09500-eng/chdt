// ==========================================================================
//  sw3yx // old rr_draw.c mesh_highlight port (shared character chams mesh)
// ==========================================================================

#pragma once

#include <cmath>
#include <cstdint>
#include <limits>
#include <algorithm>
#include <vector>

#include "imgui.h"
#include "esp.hpp"
#include "chams_model.hpp"

struct ChamsStats {
    int players = 0;
    int triangles = 0;
};

// Old rr_game.c cham_matrix_multiply: row-major 3x4 affine multiply a*b.
inline void cham_matrix_multiply(const float a[12], const float b[12], float out[12]) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] +
                             a[r * 4 + 2] * b[8 + c];
        out[r * 4 + 3] = a[r * 4] * b[3] + a[r * 4 + 1] * b[7] +
                         a[r * 4 + 2] * b[11] + a[r * 4 + 3];
    }
}

// Old rr_game.c cham_local_matrix, driven by the HVR world joint TRS.
inline bool cham_local_matrix(const Vec3& p, const float q[4], const float s[3], float m[12]) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float sx = s[0], sy = s[1], sz = s[2];
    const float norm = x * x + y * y + z * z + w * w;
    if (!std::isfinite(norm) || norm < 0.25f || norm > 2.25f ||
        !std::isfinite(sx) || !std::isfinite(sy) || !std::isfinite(sz) ||
        !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
        return false;
    m[0] = (1.f - 2.f * (y * y + z * z)) * sx;
    m[1] = 2.f * (x * y - z * w) * sy;
    m[2] = 2.f * (x * z + y * w) * sz;
    m[3] = p.x;
    m[4] = 2.f * (x * y + z * w) * sx;
    m[5] = (1.f - 2.f * (x * x + z * z)) * sy;
    m[6] = 2.f * (y * z - x * w) * sz;
    m[7] = p.y;
    m[8] = 2.f * (x * z - y * w) * sx;
    m[9] = 2.f * (y * z + x * w) * sy;
    m[10] = (1.f - 2.f * (x * x + y * y)) * sz;
    m[11] = p.z;
    return true;
}

// Source bones 0..17 mapped slots are required in the old rig; only
// L_foot_2 (slot 17) and R_foot_2 (slot 22) are optional toe joints.
inline constexpr uint32_t kChamRequiredSlots =
    ((1u << kChamBoneCount) - 1u) & ~((1u << 17) | (1u << 22));

// Precomputed static mesh data shared by every player/frame:
//  - active skinning influences per vertex (weight > 0.0001, valid bone)
//  - vertices whose weight sum is outside the old [0.9, 1.1] window
//  - vertices actually referenced by at least one valid triangle
//  - source bones referenced by those vertices
struct ChamPrepInfluence {
    uint8_t bone = 0;
    float x = 0.f, y = 0.f, z = 0.f, w = 0.f;
};
struct ChamPrepVertex {
    uint8_t n = 0;
    uint8_t used = 0;
    ChamPrepInfluence inf[4]{};
};
struct ChamPrepData {
    ChamPrepVertex v[kChamVertCount]{};
    uint64_t used_bones[2]{};

    ChamPrepData() {
        for (int i = 0; i < kChamVertCount; ++i) {
            const ChamVertex& cv = kChamVerts[i];
            ChamPrepVertex& pv = v[i];
            float total = 0.f;
            for (int k = 0; k < 4; ++k) {
                const float wt = cv.w[k];
                const int bone = cv.b[k];
                if (wt <= 0.0001f || bone >= kChamSrcBoneCount) continue;
                pv.inf[pv.n].bone = (uint8_t)bone;
                pv.inf[pv.n].x = cv.x;
                pv.inf[pv.n].y = cv.y;
                pv.inf[pv.n].z = cv.z;
                pv.inf[pv.n].w = wt;
                pv.n++;
                total += wt;
            }
            if (total < 0.9f || total > 1.1f) pv.n = 0;
        }
        for (int t = 0; t < kChamTriCount; ++t) {
            const int ia = kChamTris[t * 3], ib = kChamTris[t * 3 + 1], ic = kChamTris[t * 3 + 2];
            if (ia >= kChamVertCount || ib >= kChamVertCount || ic >= kChamVertCount) continue;
            if (ia < kChamVertCount && ib < kChamVertCount && ic < kChamVertCount) {
                v[ia].used = 1;
                v[ib].used = 1;
                v[ic].used = 1;
            }
        }
        for (int i = 0; i < kChamVertCount; ++i) {
            ChamPrepVertex& pv = v[i];
            if (!pv.used || pv.n == 0) { pv.used = 0; pv.n = 0; continue; }
            for (int k = 0; k < pv.n; ++k) {
                const uint8_t b = pv.inf[k].bone;
                used_bones[b >> 6] |= 1ull << (b & 63);
            }
        }
    }
};

// Conservative screen cull: every vertex the old loop can keep lies within a
// 6 m sphere around the player origin (dx*dx+dy*dy+dz*dz <= 36).  If the AABB
// around that sphere projects completely outside the ±4*width/height window
// (or entirely behind w < 0.1), no vertex can pass the old bounds test.
// Affine clip coordinates reach their extremes at the 8 AABB corners.
inline bool cham_box_culled(const Vec3& p, const Matrix4x4& vp, int w, int h) {
    (void)w; (void)h;
    constexpr float R = 6.f;
    float minw = 1e30f, maxw = -1e30f;
    bool right = true, left = true, above = true, below = true;
    for (int c = 0; c < 8; ++c) {
        const float x = p.x + ((c & 1) ? R : -R);
        const float y = p.y + ((c & 2) ? R : -R);
        const float z = p.z + ((c & 4) ? R : -R);
        const float cx = x * vp.m[0][0] + y * vp.m[0][1] + z * vp.m[0][2] + vp.m[0][3];
        const float cy = x * vp.m[1][0] + y * vp.m[1][1] + z * vp.m[1][2] + vp.m[1][3];
        const float cw = x * vp.m[3][0] + y * vp.m[3][1] + z * vp.m[3][2] + vp.m[3][3];
        if (cw < minw) minw = cw;
        if (cw > maxw) maxw = cw;
        if (!(cx - 7.f * cw > 0.f)) right = false;   // screen.x >  4*w
        if (!(cx + 9.f * cw < 0.f)) left  = false;   // screen.x < -4*w
        if (!(cy + 7.f * cw < 0.f)) above = false;   // screen.y >  4*h
        if (!(cy - 9.f * cw > 0.f)) below = false;   // screen.y < -4*h
    }
    if (maxw < 0.1f) return true;
    if (minw >= 0.1f && (right || left || above || below)) return true;
    return false;
}

inline void draw_chams(ImDrawList* dl, const std::vector<Entity>& entities,
                       const Vec3& local_pos, const Matrix4x4& view, int w, int h,
                       const EspConfig& cfg, ChamsStats* stats = nullptr) {
    if (stats) { stats->players = 0; stats->triangles = 0; }
    if (!dl || !cfg.enabled || !cfg.chams_enabled || entities.empty()) return;
    if (w < 16 || h < 16) return;

    static const ChamPrepData prep;
    const float maxd = cfg.max_distance > 1.f ? cfg.max_distance : 600.f;
    const unsigned rel_allowed = (cfg.clan ? kRelClan : 0u) | (cfg.police ? kRelPolice : 0u);
    const float fw = (float)w, fh = (float)h;
    const float opacity = std::min(1.f, std::max(0.f, cfg.chams_opacity));
    const int alpha = (int)(opacity * 255.f + 0.5f);
    if (alpha <= 0) return;

    for (const auto& e : entities) {
        if (e.local && !cfg.draw_local) continue;
        if ((e.relationships & ~rel_allowed) != 0u) continue;
        const float dist = local_pos.distance(e.position);
        if (dist > maxd) continue;
        if (cfg.chams_distance > 0.f && dist > cfg.chams_distance) continue;
        if (!e.sb_ok) continue;
        if ((e.sb_ok & kChamRequiredSlots) != kChamRequiredSlots ||
            (e.sb_q_ok & kChamRequiredSlots) != kChamRequiredSlots)
            continue;

        // Old precheck: skip only when neither the feet nor the head project.
        Vec3 top = e.head;
        if (!std::isfinite(top.x) || !std::isfinite(top.y) || !std::isfinite(top.z))
            top = Vec3{ e.position.x, e.position.y + e.height, e.position.z };
        if (e.in_vehicle && e.sb_ok == 0u)
            top = Vec3{ e.position.x, e.position.y + 1.45f, e.position.z };
        Vec2 feet_s{}, head_s{};
        const bool feet_ok = world_to_screen(e.position, feet_s, view, w, h);
        const bool head_ok = world_to_screen(top, head_s, view, w, h);
        if ((!feet_ok && !head_ok) ||
            !std::isfinite(feet_s.x) || !std::isfinite(feet_s.y) ||
            !std::isfinite(head_s.x) || !std::isfinite(head_s.y))
            continue;

        // Nothing the mesh could emit can land inside the kept screen window.
        if (cham_box_culled(e.position, view, w, h)) continue;

        // Build the 23 world joint matrices from the HVR rig.
        float world_m[kChamBoneCount][12]{};
        bool world_ok[kChamBoneCount]{};
        bool rig_ok = true;
        for (int s = 0; s < kChamBoneCount; ++s) {
            const uint32_t bit = 1u << s;
            bool ok = false;
            if ((e.sb_ok & bit) && (e.sb_q_ok & bit)) {
                float sc[3] = { e.sb_s[s][0], e.sb_s[s][1], e.sb_s[s][2] };
                ok = cham_local_matrix(e.sb[s], e.sb_q[s], sc, world_m[s]);
                if (ok) {
                    const float dx = world_m[s][3] - e.position.x;
                    const float dy = world_m[s][7] - e.position.y;
                    const float dz = world_m[s][11] - e.position.z;
                    if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz) ||
                        dx * dx + dy * dy + dz * dz > 36.f)
                        ok = false;
                }
            }
            world_ok[s] = ok;
            if ((kChamRequiredSlots & bit) && !ok) { rig_ok = false; break; }
        }
        if (!rig_ok) continue;

        // skin[sourceBone] = world[slot] * bind; only used source bones are
        // needed.  Missing/failed bones invalidate any vertex using them.
        float skin[kChamSrcBoneCount][12];
        bool skin_ok[kChamSrcBoneCount]{};
        bool skin_bad = false;
        for (int b = 0; b < kChamSrcBoneCount; ++b) {
            if (!(prep.used_bones[b >> 6] & (1ull << (b & 63)))) continue;
            const int slot = kChamSlot[b];
            if (!world_ok[slot]) continue;
            float tmp[12];
            cham_matrix_multiply(world_m[slot], kChamBind[b], tmp);
            bool ok = true;
            for (int k = 0; k < 12; ++k)
                if (!std::isfinite(tmp[k])) ok = false;
            if (!ok) {
                if (kChamRequiredSlots & (1u << slot)) { skin_bad = true; break; }
                continue;
            }
            for (int k = 0; k < 12; ++k) skin[b][k] = tmp[k];
            skin_ok[b] = true;
        }
        if (skin_bad) continue;

        // Old mesh_highlight vertex loop, restricted to referenced vertices.
        float sx[kChamVertCount], sy[kChamVertCount];
        uint8_t vok[kChamVertCount]{};
        for (int i = 0; i < kChamVertCount; ++i) {
            const ChamPrepVertex& pv = prep.v[i];
            if (!pv.used) continue;
            float wx = 0.f, wy = 0.f, wz = 0.f;
            bool bad = false;
            for (int k = 0; k < pv.n; ++k) {
                const ChamPrepInfluence& in = pv.inf[k];
                if (!skin_ok[in.bone]) { bad = true; break; }
                const float* m = skin[in.bone];
                const float wt = in.w;
                wx += wt * (m[0] * in.x + m[1] * in.y + m[2] * in.z + m[3]);
                wy += wt * (m[4] * in.x + m[5] * in.y + m[6] * in.z + m[7]);
                wz += wt * (m[8] * in.x + m[9] * in.y + m[10] * in.z + m[11]);
            }
            if (bad) continue;
            if (!std::isfinite(wx) || !std::isfinite(wy) || !std::isfinite(wz)) continue;
            const float dx = wx - e.position.x;
            const float dy = wy - e.position.y;
            const float dz = wz - e.position.z;
            if (dx * dx + dy * dy + dz * dz > 36.f) continue;
            Vec2 s{};
            if (!world_to_screen(Vec3{ wx, wy, wz }, s, view, w, h)) continue;
            if (!std::isfinite(s.x) || !std::isfinite(s.y)) continue;
            if (std::fabs(s.x) > fw * 4.f || std::fabs(s.y) > fh * 4.f) continue;
            sx[i] = s.x; sy[i] = s.y; vok[i] = 1;
        }

        // Collect only the old GPU-valid triangles, compacting the vertex
        // buffer to the vertices those triangles actually reference.
        ImDrawIdx idx[kChamTriCount * 3];
        int16_t remap[kChamVertCount];
        int16_t order[kChamVertCount];
        for (int i = 0; i < kChamVertCount; ++i) remap[i] = -1;
        int nidx = 0, nv = 0;
        auto map_v = [&](int v) -> ImDrawIdx {
            int r = remap[v];
            if (r < 0) {
                r = nv++;
                remap[v] = (int16_t)r;
                order[r] = (int16_t)v;
            }
            return (ImDrawIdx)r;
        };
        for (int t = 0; t < kChamTriCount; ++t) {
            const int ia = kChamTris[t * 3], ib = kChamTris[t * 3 + 1], ic = kChamTris[t * 3 + 2];
            if (ia >= kChamVertCount || ib >= kChamVertCount || ic >= kChamVertCount) continue;
            if (!vok[ia] || !vok[ib] || !vok[ic]) continue;
            idx[nidx++] = map_v(ia);
            idx[nidx++] = map_v(ib);
            idx[nidx++] = map_v(ic);
        }
        if (nidx == 0) continue;

        float cr, cg, cb;
        if (cfg.chams_override_color) {
            cr = cfg.chams_color[0]; cg = cfg.chams_color[1]; cb = cfg.chams_color[2];
        } else {
            float rgb[3];
            rr_player_color(e, rgb);
            cr = rgb[0]; cg = rgb[1]; cb = rgb[2];
        }
        const ImU32 col = IM_COL32(
            (int)(std::min(1.f, std::max(0.f, cr)) * 255.f + 0.5f),
            (int)(std::min(1.f, std::max(0.f, cg)) * 255.f + 0.5f),
            (int)(std::min(1.f, std::max(0.f, cb)) * 255.f + 0.5f), alpha);

        dl->PrimReserve(nidx, nv);
        const unsigned int base = dl->_VtxCurrentIdx;
        const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
        for (int j = 0; j < nv; ++j) {
            const int vi = order[j];
            dl->PrimWriteVtx(ImVec2(sx[vi], sy[vi]), uv, col);
        }
        for (int k = 0; k < nidx; ++k)
            dl->PrimWriteIdx((ImDrawIdx)(base + (unsigned int)idx[k]));
        if (stats) {
            stats->players++;
            stats->triangles += nidx / 3;
        }
    }
}
