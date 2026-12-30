// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================


#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <mutex>
#include <condition_variable>
#include <ctime>

#include "../hv/hv_memory.hpp"
#include "game/sdk.hpp"
#include "game/offsets.hpp"
#include "features/esp.hpp"
#include "features/chams.hpp"
#include "features/aimbot.hpp"
#include "render/overlay.hpp"
#include "util/proc.hpp"
#include "util/math.hpp"

struct DebugState {
    int entity_count = 0;
    int drawn_count = 0;
    bool menu_open = false;
    bool click_through = true;
    bool have_view = false;
    bool driver_connected = false;
    uint32_t driver_last_status = 0;
    uint64_t local_ptr = 0;
    const char* aim_state = "";
    int aim_target_id = 0;
    int aim_group = -1;
    bool aim_hot = false;
    float aim_err_x = 0.f, aim_err_y = 0.f;
    int aim_sent_x = 0, aim_sent_y = 0;
    int aim_rej_flags = 0, aim_rej_rel = 0, aim_rej_dist = 0;
    int aim_rej_point = 0, aim_rej_ring = 0;
    const char* aim_act = "";
    uint64_t look_writes = 0;
    float frame_ms = 0.f;
    float gap_ms = 0.f;
    float t_refresh = 0.f, t_fov = 0.f, t_view = 0.f, t_aim = 0.f;
    float t_esp = 0.f, t_chams = 0.f, t_draw = 0.f, t_menu = 0.f;
    int overlay_w = 0, overlay_h = 0;
    int cham_players = 0, cham_tris = 0;
    bool fov_on = false, fov_live = false;
    float fov_val = 60.f;
    uint64_t fov_writes = 0, fov_restores = 0;
    std::string fov_diag = "off";
};

DebugState dbg{};

#include "render/menu.cpp"

static void consoleColor(WORD color) {
    static HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out && out != INVALID_HANDLE_VALUE) SetConsoleTextAttribute(out, color);
}

static void consoleRed() { consoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY); }
static void consoleGreen() { consoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY); }
static void consoleReset() { consoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE); }

static std::string narrow(const std::wstring& ws) {
    if (ws.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), s.data(), n, nullptr, nullptr);
    return s;
}

static bool g_crash_log = false;

struct Logger {
    std::mutex mtx;
    std::ofstream file;
    // logs.txt is only written in --console diagnostics mode; a normal launch
    // leaves no runtime log file behind.
    explicit Logger(const char* path, bool to_file) {
        if (to_file) file.open(path, std::ios::out | std::ios::trunc);
    }
    void log(const std::string& line) {
        std::lock_guard<std::mutex> lk(mtx);
        std::time_t t = std::time(nullptr);
        std::tm tm{};
        localtime_s(&tm, &t);
        char ts[32];
        std::strftime(ts, sizeof(ts), "%H:%M:%S", &tm);
        std::string out = std::string("[") + ts + "] [S] " + line;
        std::cout << out << std::endl;
        if (file.is_open()) { file << out << std::endl; file.flush(); }
    }
};

int main() {
    // ESP-only build: the launcher starts this process without a console window.
    // A console is only created/shown when --console is passed explicitly.
    const bool want_console = wcsstr(GetCommandLineW(), L"--console") != nullptr;
    HWND console = GetConsoleWindow();
    if (want_console && !console) {
        AllocConsole();
        console = GetConsoleWindow();
    }
    if (console && want_console) {
        ShowWindow(console, SW_SHOW);
        SetConsoleTitleA("runtime");
    }

    g_crash_log = want_console;
    Logger logger("logs.txt", want_console);
    logger.log("=== runtime start ===");

    // Neutral object name: no brand / "cheat" strings in the kernel object table.
    HANDLE single = CreateMutexW(nullptr, TRUE, L"Global\\runtime-7F3C1A6E-2B4D-4E8A-9C51-6D0F2A8B3E91");
    if (single && GetLastError() == ERROR_ALREADY_EXISTS) {
        logger.log("another runtime instance is already running, exiting");
        return 0;
    }

    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* ep) -> LONG {
        if (!g_crash_log) return EXCEPTION_EXECUTE_HANDLER;
        FILE* f = nullptr;
        if (fopen_s(&f, "logs.txt", "a") == 0 && f) {
            const auto* er = ep ? ep->ExceptionRecord : nullptr;
            const auto* cx = ep ? ep->ContextRecord : nullptr;
            const unsigned long code = er ? (unsigned long)er->ExceptionCode : 0ul;
            const void* addr = er ? er->ExceptionAddress : nullptr;
            const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
            const uintptr_t rva = reinterpret_cast<uintptr_t>(addr) >= base
                                      ? reinterpret_cast<uintptr_t>(addr) - base : 0;
            fprintf(f, "[S] [crash] code=0x%08lX addr=%p base=%p rva=0x%llX\n",
                    code, addr, reinterpret_cast<void*>(base),
                    (unsigned long long)rva);
#ifdef _M_X64
            if (cx) {
                fprintf(f, "[S] [crash] rip=0x%llX rsp=0x%llX rbp=0x%llX "
                           "rax=0x%llX rbx=0x%llX rcx=0x%llX rdx=0x%llX "
                           "rsi=0x%llX rdi=0x%llX r8=0x%llX r9=0x%llX "
                           "r10=0x%llX r11=0x%llX r12=0x%llX r13=0x%llX "
                           "r14=0x%llX r15=0x%llX\n",
                        (unsigned long long)cx->Rip, (unsigned long long)cx->Rsp,
                        (unsigned long long)cx->Rbp, (unsigned long long)cx->Rax,
                        (unsigned long long)cx->Rbx, (unsigned long long)cx->Rcx,
                        (unsigned long long)cx->Rdx, (unsigned long long)cx->Rsi,
                        (unsigned long long)cx->Rdi, (unsigned long long)cx->R8,
                        (unsigned long long)cx->R9, (unsigned long long)cx->R10,
                        (unsigned long long)cx->R11, (unsigned long long)cx->R12,
                        (unsigned long long)cx->R13, (unsigned long long)cx->R14,
                        (unsigned long long)cx->R15);
            }
#endif
            void* frames[48]{};
            const USHORT n = CaptureStackBackTrace(0, 48, frames, nullptr);
            fprintf(f, "[S] [crash] stack(%u):", (unsigned)n);
            for (USHORT i = 0; i < n; ++i) fprintf(f, " %p", frames[i]);
            fprintf(f, "\n");
            fflush(f);
            fclose(f);
        }
        return EXCEPTION_EXECUTE_HANDLER;
    });

    const wchar_t* kProcessName = L"ROB RUN.exe";

    consoleRed();
    std::cout << "[S] waiting for hyper-reV..." << std::endl;
    while (!hv::test()) {
        std::cout << "\r[S] hypervisor silent (hyper-reV not loaded?). retrying...      " << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    consoleGreen();
    logger.log("hyper-reV answering hypercalls");
    std::cout << "\r[S] hyper-reV online (cpuid channel).          " << std::endl;
    consoleReset();

    Memory mem;
    const bool selftest = wcsstr(GetCommandLineW(), L"--hv-selftest") != nullptr;
    int attach_tries = 0;
    consoleRed();
    logger.log(std::string("waiting for game: ") + narrow(kProcessName));
    std::cout << "[S] waiting for game: " << narrow(kProcessName) << std::endl;
    while (!mem.init(kProcessName)) {
        std::cout << "\r[S] " << mem.report() << "          " << std::flush;
        if (selftest && ++attach_tries >= 6) {
            std::cout << "\n[S] selftest: game never became readable. stages: " << mem.report() << std::endl;
            return 4;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
    const uint32_t pid = mem.pid();
    consoleGreen();
    {
        std::ostringstream oss;
        oss << "attached pid " << pid << " base 0x" << std::hex << mem.base() << " | " << mem.report();
        logger.log(oss.str());
        std::cout << "\r[S] attached pid " << pid << " base 0x" << std::hex << mem.base() << std::dec << "        " << std::endl;
    }
    consoleReset();

    // Diagnostics path: proves every stage of the hypercall chain without
    // touching the overlay. Run it on a new game build before trusting offsets.
    if (selftest) {
        std::ostringstream o;
        o << "hypervisor\n"
          << "  test          : 0x" << std::hex << hv::test() << "\n"
          << "  own cr3       : 0x" << mem.own_cr3() << "\n"
          << "  ntoskrnl      : 0x" << mem.ntos_base() << "\n"
          << "  system eproc  : 0x" << mem.system_eprocess() << "\n"
          << "  links/pid/name/dtb: 0x" << mem.layout_links() << "/0x" << mem.layout_pid()
          << "/0x" << mem.layout_name() << "/0x" << mem.layout_dtb() << "\n"
          << "target\n"
          << "  pid           : " << std::dec << pid << "\n"
          << std::hex
          << "  eprocess      : 0x" << mem.eprocess() << "\n"
          << "  dtb (cr3)     : 0x" << mem.target_cr3() << "\n"
          << "  peb           : 0x" << mem.peb_addr() << "\n"
          << "  module base   : 0x" << mem.base() << "\n"
          << std::dec
          << "  modules       : " << mem.module_count() << "\n";

        const uint64_t ga = mem.getModuleBase(L"GameAssembly.dll");
        const uint64_t up = mem.getModuleBase(L"UnityPlayer.dll");
        o << std::hex
          << "  GameAssembly  : 0x" << ga << "\n"
          << "  UnityPlayer   : 0x" << up << "\n";

        // A read through the target CR3 that must succeed for the SDK to work:
        // the DOS header of GameAssembly.dll, plus its PE signature.
        const uint16_t mz = mem.read<uint16_t>(ga, 0);
        uint32_t lfanew = 0;
        mem.readBuf(ga + 0x3C, &lfanew, 4);
        const uint32_t sig = mem.read<uint32_t>(ga + lfanew, 0);
        o << "  ga mz         : 0x" << mz << " (expect 0x5A4D)\n"
          << "  ga pe sig     : 0x" << sig << " (expect 0x4550)\n";

        std::vector<std::wstring> names;
        for (const auto& kv : mem.module_map()) names.push_back(kv.first);
        std::sort(names.begin(), names.end());
        o << "  module list   :\n";
        for (const auto& name : names)
            o << "    " << narrow(name) << " @ 0x" << mem.module_map().at(name) << "\n";

        o << "\nstages: " << mem.report() << "\n";
        std::cout << o.str() << std::flush;
        logger.log(o.str());
        return (mz == 0x5A4D && sig == 0x4550) ? 0 : 3;
    }

    logger.log("waiting for game window...");
    std::cout << "[S] waiting for game window..." << std::endl;
    HWND target_hwnd = nullptr;
    while (!target_hwnd) {
        target_hwnd = findWindowByPid(pid);
        if (!target_hwnd) {
            std::cout << "\r[S] window not found, waiting...        " << std::flush;
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
    }
    logger.log("window found, starting overlay");
    std::cout << "\r[S] window found. starting overlay (INSERT/F2/F9 menu, drag title bar)." << std::endl;

    Overlay overlay;
    if (!overlay.init(target_hwnd)) {
        MessageBoxW(nullptr, L"[S] Display initialization failed.", L"sw3yx", MB_ICONERROR);
        return 5;
    }

    GameSDK sdk;
    sdk.bind(&mem);

    Esp esp;
    Aimbot aimbot;
    aimbot.set_game_window(target_hwnd);
    aimbot.set_look_dir_pusher([&sdk](const Vec3& d) { return sdk.push_look_dir(d); });

    EspConfig esp_cfg;
    AimbotConfig aim_cfg;
    FovConfig fov_cfg;
    bool unload = false;

    auto last_console = std::chrono::steady_clock::now();
    auto last_frame = std::chrono::steady_clock::now();
    int frames = 0;

    std::cout << "[S] overlay running. INSERT/F2/F9 toggles menu, drag its title bar." << std::endl;

    // Resolve runs on a worker thread with its own GameSDK; the render thread
    // only adopts a finished result.  No resolve/revalidate hypercall scan is
    // ever allowed to block a frame.
    GameSDK worker_sdk;
    worker_sdk.bind(&mem);
    worker_sdk.set_progress([&logger](const std::string& msg) { logger.log(msg); });

    std::mutex w_mtx;
    std::condition_variable w_cv;
    bool w_stop = false, w_req = false, w_busy = false, w_done = false, w_ok = false;

    std::thread resolve_worker([&]() {
        std::unique_lock<std::mutex> lk(w_mtx);
        for (;;) {
            w_cv.wait(lk, [&]() { return w_stop || w_req; });
            if (w_stop && !w_req) break;
            w_req = false;
            w_busy = true;
            lk.unlock();
            const bool ok = worker_sdk.resolve(false);
            lk.lock();
            w_busy = false;
            w_ok = ok;
            w_done = true;
            w_cv.notify_all();
        }
    });

    auto request_resolve = [&]() -> bool {
        std::lock_guard<std::mutex> lk(w_mtx);
        if (w_req || w_busy || w_done) return false;
        w_req = true;
        w_cv.notify_one();
        return true;
    };

    bool resolved = false;
    bool had_resolve = false;
    bool resolve_inflight = false;
    int resolve_backoff_s = 2;

    auto log_resolve_ok = [&]() {
        const auto& r = sdk.resolved();
        std::ostringstream oss;
        oss << (had_resolve ? "re-resolved: " : "resolve: ")
            << "game_assembly=0x" << std::hex << r.game_assembly_base
            << " game=0x" << r.game
            << " game_model=0x" << r.game_model
            << " battle_model=0x" << sdk.display_battle_model()
            << " world_entities=0x" << sdk.display_world_entities()
            << " battle_camera=0x" << r.battle_camera
            << " local=0x" << sdk.display_local_character() << std::dec
            << " fov=" << r.fov
            << " ranges=" << sdk.heap_range_count()
            << " heapMB=" << (sdk.heap_bytes() / (1024 * 1024))
            << " (ok=yes)";
        if (!sdk.resolve_diag().empty()) oss << " [" << sdk.resolve_diag() << "]";
        if (!sdk.class_diag().empty()) oss << " [" << sdk.class_diag() << "]";
        if (!sdk.code_diag().empty()) oss << " [" << sdk.code_diag() << "]";
        logger.log(oss.str());
        std::cout << "[S] " << oss.str() << std::endl;
    };

    auto next_resolve = std::chrono::steady_clock::now();
    auto last_mem_retry = std::chrono::steady_clock::now() - std::chrono::seconds(30);

    if (request_resolve()) {
        resolve_inflight = true;
        logger.log("resolve: worker started");
        std::cout << "[S] resolving game on worker thread..." << std::endl;
    }

    EspDraw ed;

    int frame_index = 0;
    auto prev_frame = std::chrono::steady_clock::now();
    auto last_ent_log = std::chrono::steady_clock::now();
    auto last_view_log = std::chrono::steady_clock::now();
    int fps_log_tenths = 0;
    while (overlay.state().running && !unload) {
        auto frame_start = std::chrono::steady_clock::now();
        const float raw_dt = std::chrono::duration<float>(frame_start - prev_frame).count();
        float dt = raw_dt;
        prev_frame = frame_start;
        if (dt <= 0.f || dt > 0.5f) dt = 0.016f;
        dbg.gap_ms = raw_dt * 1000.f;

        if (!overlay.begin_frame()) break;
        auto stage_t = std::chrono::steady_clock::now();
        auto mark_stage = [&](float& slot) {
            const auto t = std::chrono::steady_clock::now();
            slot = std::chrono::duration<float, std::milli>(t - stage_t).count();
            stage_t = t;
        };

        sdk.set_skeleton_enabled(esp_cfg.skeleton);

        auto now = std::chrono::steady_clock::now();

        // Consume a finished worker resolve without blocking.
        {
            bool done = false, wok = false;
            std::string werr, wdiag;
            {
                std::lock_guard<std::mutex> lk(w_mtx);
                if (w_done) {
                    w_done = false;
                    done = true;
                    wok = w_ok;
                    if (wok) sdk.adopt_from(worker_sdk);
                    else { werr = worker_sdk.last_error(); wdiag = worker_sdk.resolve_diag(); }
                }
            }
            if (done) {
                resolve_inflight = false;
                if (wok) {
                    log_resolve_ok();
                    had_resolve = true;
                    resolved = true;
                    resolve_backoff_s = 2;
                    next_resolve = now + std::chrono::seconds(resolve_backoff_s);
                } else {
                    logger.log("resolve error: " + werr);
                    if (!wdiag.empty()) logger.log("resolve diag: " + wdiag);
                    resolve_backoff_s = std::min(resolve_backoff_s * 2, 12);
                    next_resolve = now + std::chrono::seconds(resolve_backoff_s);
                    // A restarted game leaves the cached CR3/module map stale
                    // ("PE headers unreadable").  Re-init the memory backend
                    // on the render thread while the worker is idle.
                    if (now - last_mem_retry >= std::chrono::seconds(10)) {
                        last_mem_retry = now;
                        if (!mem.init(kProcessName))
                            logger.log("mem reattach pending: " + mem.report());
                        else
                            logger.log("mem reattached pid " + std::to_string(mem.pid()) +
                                       " base 0x" + [&]() { std::ostringstream h; h << std::hex << mem.base(); return h.str(); }());
                    }
                }
            }
        }

        bool chain_ok = sdk.refresh();
        if (!chain_ok && !resolve_inflight && now >= next_resolve) {
            if (request_resolve()) {
                resolve_inflight = true;
                logger.log("resolve: worker started (chain lost)");
            }
        }
        mark_stage(dbg.t_refresh);

        const bool world_ready = sdk.world_ready();

        const bool game_focused = [&]() {
            const HWND fg = GetForegroundWindow();
            if (!fg) return false;
            DWORD fpid = 0;
            GetWindowThreadProcessId(fg, &fpid);
            return fpid == pid;
        }();
        // FOV changer hotkey: rising edge while the game is focused and the
        // menu is closed, so typing/UI clicks never toggle it.  Applied through
        // the CinemachineBrain virtual camera lens before the view matrix is
        // built; restored on disable, unload and scene reload.
        {
            static bool fov_prev_down = false;
            const bool fov_down = game_focused && !overlay.state().menu_open &&
                                  fov_cfg.key != 0 &&
                                  (GetAsyncKeyState(fov_cfg.key) & 0x8000) != 0;
            if (fov_down && !fov_prev_down) fov_cfg.enabled = !fov_cfg.enabled;
            fov_prev_down = fov_down;
            sdk.fov_update(fov_cfg.enabled, fov_cfg.fov);
        }
        mark_stage(dbg.t_fov);
        const float cur_fov = sdk.current_fov();

        const int w = overlay.state().width;
        const int h = overlay.state().height;

        Matrix4x4 view{};
        bool have_view = sdk.read_view_matrix(view, w, h);
        mark_stage(dbg.t_view);

        const std::vector<Entity>& entities = sdk.entities();
        Vec3 local_pos = sdk.local_position();

        Vec3 cam_pos{}, cam_right{}, cam_up{}, cam_fwd{};
        const bool aim_cam_valid = have_view && world_ready;
        if (aim_cam_valid) {
            cam_pos = sdk.aim_camera_position();
            sdk.camera_basis(cam_right, cam_up, cam_fwd);
            aimbot.run(entities, cam_pos, cam_fwd, view, w, h, cur_fov,
                       aim_cfg, overlay.state().menu_open, game_focused, aim_cam_valid);
        } else {
            static const std::vector<Entity> no_entities;
            aimbot.run(no_entities, local_pos, Vec3{ 0, 0, 1 }, view, w, h, cur_fov,
                       aim_cfg, overlay.state().menu_open, game_focused, false);
        }
        mark_stage(dbg.t_aim);

        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        const bool esp_ready = have_view && world_ready;
        if (esp_ready) {
            esp.build(ed, entities, local_pos, view, w, h, esp_cfg, &sdk.cars());
            build_arrows(ed, entities, cam_pos, cam_right, cam_up, cam_fwd,
                         view, w, h, esp_cfg);
            mark_stage(dbg.t_esp);
            ChamsStats chams{};
            draw_chams(bg, entities, local_pos, view, w, h, esp_cfg, &chams);
            mark_stage(dbg.t_chams);
            dbg.cham_players = chams.players;
            dbg.cham_tris = chams.triangles;
            draw_esp(bg, ed);
            draw_fov_circle(bg, w, h, aim_cfg);
            {
                const float rw = std::min((float)h * (210.f / 1080.f), (float)w * 0.25f);
                const float rh = std::min((float)h * (180.f / 1080.f), (float)w * 0.25f);
                const float rcx = (float)h * (148.f / 1080.f);
                const float rcy = (float)h * (130.f / 1080.f);
                float rx = esp_cfg.radar_x, ry = esp_cfg.radar_y;
                if (rx < 0.f) {
                    rx = rcx - rw * 0.5f;
                    ry = rcy - rh * 0.5f;
                }
                overlay.sync_radar(esp_cfg.radar_enabled, rx, ry, rw, rh, w, h);
                if (esp_cfg.radar_enabled && rw >= 70.f && rh >= 70.f) {
                    esp_cfg.radar_x = rx;
                    esp_cfg.radar_y = ry;
                    draw_radar(bg, entities, local_pos, cam_fwd, w, h,
                               rx, ry, rw, rh, esp_cfg);
                }
            }

            if (aim_cfg.show_target && aimbot.target() && aimbot.state() != Aimbot::Released) {
                Vec2 sp = aimbot.aim_screen();
                if (sp.x != 0.f || sp.y != 0.f) {
                    bg->AddCircle(ImVec2(sp.x, sp.y), 5.f, IM_COL32(225, 228, 236, 220), 16, 1.6f);
                    bg->AddCircle(ImVec2(sp.x, sp.y), 2.f, IM_COL32(246, 248, 252, 230), 12, 1.0f);
                }
            }
            mark_stage(dbg.t_draw);

            static bool logged_w2s = false;
            if (!logged_w2s && !entities.empty()) {
                const auto& e = entities[0];
                Vec2 feet_s{}, head_s{};
                bool w2s_ok = world_to_screen(e.position, feet_s, view, w, h);
                {
                    std::ostringstream oss;
                    oss << "[w2s_dbg] ent0 id=" << e.id
                        << " pos=(" << e.position.x << "," << e.position.y << "," << e.position.z << ")"
                        << " w2s=" << (w2s_ok ? "ok" : "fail")
                        << " cam=(" << sdk.resolved().battle_camera << ")"
                        << " fov=" << sdk.resolved().fov
                        << " screen=" << w << "x" << h
                        << " dist=" << local_pos.distance(e.position);
                    logger.log(oss.str());
                }
                logged_w2s = true;
            }
        } else {
            ed.boxes.clear();
            ed.texts.clear();
            ed.lines.clear();
            ed.circles.clear();
            ed.imgs.clear();
            ed.badges.clear();
            ed.tris.clear();
            ed.grads.clear();
            dbg.cham_players = 0;
            dbg.cham_tris = 0;
            dbg.t_esp = dbg.t_chams = dbg.t_draw = 0.f;
            stage_t = std::chrono::steady_clock::now();
            bg->AddText(ImVec2(20, 20), IM_COL32(255, 200, 80, 220),
                        !chain_ok ? "resolving game world (see console)..."
                                  : (world_ready ? "waiting for camera..."
                                                 : "waiting for world..."));
        }

        overlay.begin_menu_frame();
        render_menu(overlay.state().menu_open, esp_cfg, aim_cfg, fov_cfg, unload);
        overlay.end_frame();
        mark_stage(dbg.t_menu);

        now = std::chrono::steady_clock::now();

        dbg.frame_ms = std::chrono::duration<float, std::milli>(now - frame_start).count();
        dbg.entity_count = (int)entities.size();
        dbg.drawn_count = (int)(ed.boxes.size() + ed.texts.size() + ed.lines.size() + ed.badges.size());
        dbg.have_view = have_view;
        dbg.menu_open = overlay.state().menu_open;
        dbg.click_through = overlay.state().click_through;
        dbg.aim_state = aimbot.state_name();
        dbg.aim_group = aimbot.locked_bone();
        dbg.aim_hot = aimbot.locked_hot();
        dbg.aim_err_x = aimbot.screen_error().x;
        dbg.aim_err_y = aimbot.screen_error().y;
        dbg.aim_sent_x = aimbot.sent_x();
        dbg.aim_sent_y = aimbot.sent_y();
        dbg.aim_rej_flags = aimbot.rej_flags();
        dbg.aim_rej_rel = aimbot.rej_rel();
        dbg.aim_rej_dist = aimbot.rej_dist();
        dbg.aim_rej_point = aimbot.rej_point();
        dbg.aim_rej_ring = aimbot.rej_ring();
        dbg.aim_act = aimbot.actuator_name();
        dbg.look_writes = sdk.look_writes();
        dbg.aim_target_id = 0;
        if (uint64_t t = aimbot.target()) {
            for (const auto& e : entities) if (e.ptr == t) { dbg.aim_target_id = e.id; break; }
        }
        dbg.local_ptr = sdk.display_local_character();
        dbg.overlay_w = w;
        dbg.overlay_h = h;
        dbg.fov_on = fov_cfg.enabled;
        dbg.fov_live = sdk.fov_active();
        dbg.fov_val = sdk.current_fov();
        dbg.fov_writes = sdk.fov_writes();
        dbg.fov_restores = sdk.fov_restores();
        dbg.fov_diag = sdk.fov_diag();
        dbg.driver_connected = mem.hypervisor_ready();
        dbg.driver_last_status = 0;

        if (now - last_view_log >= std::chrono::seconds(30)) {
            logger.log("view: " + sdk.view_diag() + " [" + sdk.chain_diag() +
                       "] entities=" + std::to_string(entities.size()));
            if (!sdk.names_diag().empty())
                logger.log("names:" + sdk.names_diag());
            if (!sdk.view_dump().empty())
                logger.log("view_dump: " + sdk.view_dump());
            last_view_log = now;
        }

        // Aim diagnostics: selection rejects and steering output, once per
        // second while a lock is held. No runtime log files are created.
        {
            static auto last_probe = std::chrono::steady_clock::now();
            const auto tnow = std::chrono::steady_clock::now();
            const bool held = aimbot.state() != Aimbot::Released &&
                              aimbot.state() != Aimbot::Off;
            if (held && aim_cfg.enabled &&
                std::chrono::duration<float>(tnow - last_probe).count() >= 1.0f) {
                std::ostringstream oss;
                oss << "aimdbg state=" << dbg.aim_state
                    << " act=" << dbg.aim_act
                    << " tgt=" << dbg.aim_target_id
                    << " grp=" << dbg.aim_group
                    << " err=" << std::fixed << std::setprecision(1)
                    << dbg.aim_err_x << "/" << dbg.aim_err_y
                    << " sent=" << dbg.aim_sent_x << "/" << dbg.aim_sent_y
                    << " fov=" << std::setprecision(0) << cur_fov
                    << " rej=[flags=" << dbg.aim_rej_flags
                    << " rel=" << dbg.aim_rej_rel
                    << " dist=" << dbg.aim_rej_dist
                    << " point=" << dbg.aim_rej_point
                    << " ring=" << dbg.aim_rej_ring << "]";
                logger.log(oss.str());
                last_probe = tnow;
            }
        }

        frames++;
        float sec = std::chrono::duration<float>(now - last_console).count();
        if (sec >= 1.0f) {
            std::ostringstream oss;
            oss << "fps=" << std::fixed << std::setprecision(1) << (frames / sec)
                << " frame=" << std::setprecision(2) << dbg.frame_ms << "ms"
                << " gap=" << dbg.gap_ms << "ms"
                << " [ref=" << dbg.t_refresh << " fov=" << dbg.t_fov
                << " view=" << dbg.t_view << " aim=" << dbg.t_aim
                << " esp=" << dbg.t_esp << " chams=" << dbg.t_chams
                << " draw=" << dbg.t_draw << " menu=" << dbg.t_menu << "]"
                << " view=" << (dbg.have_view ? "ok" : "no")
                << " ents=" << dbg.entity_count
                << " drawn=" << dbg.drawn_count
                << " local=0x" << std::hex << dbg.local_ptr << std::dec
                << " battle_model=0x" << std::hex << sdk.display_battle_model()
                << " world=0x" << std::hex << sdk.display_world_entities() << std::dec
                << " overlay=" << dbg.overlay_w << "x" << dbg.overlay_h
                << " drv_st=0x" << std::hex << dbg.driver_last_status << std::dec
                << " menu=" << (dbg.menu_open ? "open" : "closed")
                << " aim=" << dbg.aim_state
                << " tgt=" << dbg.aim_target_id
                << " act=" << dbg.aim_act
                << " err=" << std::setprecision(1) << dbg.aim_err_x << "/" << dbg.aim_err_y
                << " sent=" << dbg.aim_sent_x << "/" << dbg.aim_sent_y
                << " lw=" << dbg.look_writes
                << " rej=" << dbg.aim_rej_flags << "/" << dbg.aim_rej_rel << "/"
                << dbg.aim_rej_dist << "/" << dbg.aim_rej_point << "/" << dbg.aim_rej_ring;
            std::string line = oss.str();
            std::cout << "[S] [dbg] " << line << "          \r" << std::flush;
            if (++fps_log_tenths >= 10) {
                fps_log_tenths = 0;
                logger.log(line);
            }
        }

        frame_index++;

        {
            const auto target = frame_start +
                std::chrono::milliseconds(overlay.state().menu_open ? 4 : 8);
            const auto t2 = std::chrono::steady_clock::now();
            if (target > t2) std::this_thread::sleep_until(target);
        }
    }

    // Restore the original Cinemachine lens FOV before tearing anything down.
    sdk.fov_restore();
    {
        std::lock_guard<std::mutex> lk(w_mtx);
        w_stop = true;
    }
    w_cv.notify_all();
    if (resolve_worker.joinable()) resolve_worker.join();
    overlay.shutdown();
    logger.log("exit");
    return 0;
}
