// language: C++, file: main.cpp, target: Windows 11 x64, MSVC
// sw3yx launcher - native Win32, Worex split shell, local session, zero phone-home.
//
// Layout: 244px rail (steps 01-03, modules, Discord card, footer) + white/dark
// main pane (topbar, session authorization, launch, readiness, setup, actions,
// activity). Everything is probed locally; the launcher never contacts a server.
#include <windows.h>
#include <tlhelp32.h>
#include <windowsx.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <winternl.h>
#include <intrin.h>
#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>
#include <deque>
#include <algorithm>

#include "../hv/hypercall.hpp"

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

extern "C" std::uint64_t send_hypercall(const hc::params*);

namespace
{
	// ------------------------------------------------------------------ palette
	struct Pal
	{
		COLORREF main_bg, card, card2, line, text, soft, muted, faint;
		COLORREF rail_bg, rail_card, rail_line, rail_text, rail_soft, rail_muted;
		COLORREF accent, accent_h, accent_fg, accent_sub, accent_soft;
		COLORREF ok, ok_bg, bad, bad_bg, warn, warn_bg;
		COLORREF input_bg, input_line, log_bg;
	};

	// mode 0 = split (dark rail + white pane), 1 = dark, 2 = white
	Pal palette(int mode)
	{
		Pal p{};
		if (mode == 1)
		{
			p.main_bg = RGB(9, 9, 11);
			p.card = RGB(14, 14, 17);
			p.card2 = RGB(20, 20, 24);
			p.line = RGB(39, 39, 42);
			p.text = RGB(250, 250, 250);
			p.soft = RGB(212, 212, 216);
			p.muted = RGB(161, 161, 170);
			p.faint = RGB(113, 113, 122);
			p.rail_bg = RGB(5, 5, 7);
			p.rail_card = RGB(17, 17, 19);
			p.rail_line = RGB(39, 39, 42);
			p.rail_text = RGB(250, 250, 250);
			p.rail_soft = RGB(161, 161, 170);
			p.rail_muted = RGB(82, 82, 91);
			p.accent = RGB(250, 250, 250);
			p.accent_h = RGB(228, 228, 231);
			p.accent_fg = RGB(9, 9, 11);
			p.accent_sub = RGB(82, 82, 91);
			p.accent_soft = RGB(24, 24, 27);
			p.ok = RGB(52, 211, 153);
			p.ok_bg = RGB(6, 40, 31);
			p.bad = RGB(248, 113, 113);
			p.bad_bg = RGB(42, 15, 18);
			p.warn = RGB(251, 191, 36);
			p.warn_bg = RGB(42, 33, 16);
			p.input_bg = RGB(10, 10, 13);
			p.input_line = RGB(63, 63, 70);
			p.log_bg = RGB(8, 8, 10);
		}
		else
		{
			const bool white = (mode == 2);
			p.main_bg = RGB(255, 255, 255);
			p.card = RGB(255, 255, 255);
			p.card2 = RGB(250, 250, 250);
			p.line = RGB(228, 228, 231);
			p.text = RGB(9, 9, 11);
			p.soft = RGB(63, 63, 70);
			p.muted = RGB(113, 113, 122);
			p.faint = RGB(161, 161, 170);
			p.rail_bg = white ? RGB(244, 244, 245) : RGB(9, 9, 11);
			p.rail_card = white ? RGB(255, 255, 255) : RGB(17, 17, 19);
			p.rail_line = white ? RGB(228, 228, 231) : RGB(39, 39, 42);
			p.rail_text = white ? RGB(9, 9, 11) : RGB(250, 250, 250);
			p.rail_soft = white ? RGB(82, 82, 91) : RGB(161, 161, 170);
			p.rail_muted = white ? RGB(161, 161, 170) : RGB(82, 82, 91);
			p.accent = RGB(9, 9, 11);
			p.accent_h = RGB(24, 24, 27);
			p.accent_fg = RGB(255, 255, 255);
			p.accent_sub = RGB(161, 161, 170);
			p.accent_soft = RGB(244, 244, 245);
			p.ok = RGB(5, 150, 105);
			p.ok_bg = RGB(236, 253, 245);
			p.bad = RGB(220, 38, 38);
			p.bad_bg = RGB(254, 242, 242);
			p.warn = RGB(180, 83, 9);
			p.warn_bg = RGB(255, 251, 235);
			p.input_bg = RGB(250, 250, 250);
			p.input_line = RGB(212, 212, 216);
			p.log_bg = RGB(250, 250, 250);
		}
		return p;
	}

	// ------------------------------------------------------------------ layout
	constexpr int W = 1120;
	constexpr int H = 720;
	constexpr int RAIL = 244;
	constexpr int MX0 = 276;
	constexpr int MX1 = 1096;
	constexpr int LX0 = 276;
	constexpr int LX1 = 680;
	constexpr int RX0 = 700;
	constexpr int RX1 = 1096;

	constexpr wchar_t kGameProcess[] = L"ROB RUN.exe";
	constexpr wchar_t kCheatExe[]    = L"sw3yx-cheat.exe";
	constexpr wchar_t kSteamUri[]    = L"steam://rungameid/4262460";
	constexpr wchar_t kClass[]       = L"sw3yx.launcher";
	constexpr wchar_t kTitle[]       = L"sw3yx";

	constexpr int kIdTimer = 1;
	constexpr int kIdCaret = 2;

	enum Act
	{
		ACT_NONE = 0,
		ACT_FIRST_ACTION = 100,
		ACT_LAUNCH = 100, ACT_DEBUG_LAUNCH, ACT_STEAM, ACT_STOP, ACT_INSTALL, ACT_UNINSTALL, ACT_BIOS,
		ACT_PROBE, ACT_OPEN_FOLDER, ACT_COPY_DIAG,
		ACT_AUTHORIZE, ACT_LOCK, ACT_SHOW_KEY,
		ACT_THEME_SPLIT, ACT_THEME_DARK, ACT_THEME_WHITE,
	};

	struct Hot { RECT r; int id; bool enabled; };

	// ------------------------------------------------------------------ fonts
	HFONT g_f_brand = nullptr, g_f_h1 = nullptr, g_f_h2 = nullptr, g_f_body = nullptr;
	HFONT g_f_small = nullptr, g_f_tiny = nullptr, g_f_mono = nullptr, g_f_mono_s = nullptr;
	HFONT g_f_btn = nullptr, g_f_big = nullptr;

	// ------------------------------------------------------------------ globals
	HINSTANCE g_inst = nullptr;
	HWND g_wnd = nullptr;
	std::wstring g_exe_dir;
	FILE* g_log_file = nullptr;
	std::deque<std::wstring> g_logs;
	std::vector<Hot> g_hot;
	int g_hover = -1;
	PROCESS_INFORMATION g_child{};
	bool g_child_exited_logged = true;

	struct Session
	{
		std::wstring key;
		bool authorized = false;
		bool show = false;
		bool focused = false;
		bool caret = true;
	};

	Session g_session;
	int g_theme = 0;
	RECT g_input_rect{};

	struct CpuInfo
	{
		bool hv_bit = false;
		bool vmx = false;
		std::string vendor;
		std::wstring brand;
	};

	struct SysState
	{
		bool hv_ok = false;
		std::wstring hv_detail;
		bool game = false;
		std::wstring game_detail;
		bool payload = false;
		std::wstring payload_path;
		bool debug_payload = false;
		std::wstring debug_path;
		bool payload_running = false;
		DWORD payload_pid = 0;
		bool staged = false;
		std::wstring loader_path;
		std::wstring fixboot_path;
		int secure_boot = -1;   // -1 unknown, 0 off, 1 on
		int vbs = 0;
		int hvci = 0;
		std::wstring os;
	};

	SysState g_state;
	CpuInfo g_cpu;
	bool g_have_cpu = false;
	DWORD g_self_pid = 0;

	struct Latch { bool init = false; bool hv = false, game = false, payload = false; };
	Latch g_last;
	bool g_tracking = false;

	// ------------------------------------------------------------------ helpers
	std::wstring path_dir(const std::wstring& p)
	{
		const auto slash = p.find_last_of(L"\\/");
		return slash == std::wstring::npos ? std::wstring() : p.substr(0, slash + 1);
	}

	std::wstring full_path(const std::wstring& p)
	{
		wchar_t buf[MAX_PATH * 2]{};
		const DWORD n = GetFullPathNameW(p.c_str(), _countof(buf), buf, nullptr);
		return n ? std::wstring(buf, n) : p;
	}

	bool file_exists(const std::wstring& p)
	{
		return !p.empty() && GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
	}

	std::wstring find_path(const std::wstring& rel)
	{
		const wchar_t* bases[] = { L"", L"..\\", L"..\\..\\" };
		for (const wchar_t* b : bases)
		{
			std::wstring p = g_exe_dir + b + rel;
			if (file_exists(p)) return full_path(p);
		}
		return {};
	}

	std::wstring fmt(const wchar_t* f, ...)
	{
		wchar_t buf[1024]{};
		va_list ap;
		va_start(ap, f);
		_vsnwprintf_s(buf, _countof(buf), _TRUNCATE, f, ap);
		va_end(ap);
		return buf;
	}

	std::wstring trim(const std::wstring& s)
	{
		const size_t a = s.find_first_not_of(L" \t\r\n");
		if (a == std::wstring::npos) return {};
		const size_t b = s.find_last_not_of(L" \t\r\n");
		return s.substr(a, b - a + 1);
	}

	std::string to_utf8(const std::wstring& s)
	{
		if (s.empty()) return {};
		const int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(),
		                                  nullptr, 0, nullptr, nullptr);
		std::string out(n > 0 ? (size_t)n : 0, '\0');
		if (n > 0)
			WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), out.data(), n, nullptr, nullptr);
		return out;
	}

	std::wstring from_utf8(const std::string& s)
	{
		if (s.empty()) return {};
		const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
		std::wstring out(n > 0 ? (size_t)n : 0, L'\0');
		if (n > 0)
			MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), out.data(), n);
		return out;
	}

	void log_line(const std::wstring& line)
	{
		SYSTEMTIME st{};
		GetLocalTime(&st);
		wchar_t stamp[16]{};
		swprintf_s(stamp, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
		const std::wstring full = std::wstring(L"[") + stamp + L"] [S] " + line;
		g_logs.push_back(full);
		if (g_logs.size() > 200) g_logs.pop_front();
		if (g_log_file)
		{
			const int n = WideCharToMultiByte(CP_UTF8, 0, full.c_str(), (int)full.size(),
			                                  nullptr, 0, nullptr, nullptr);
			if (n > 0)
			{
				std::string u8((size_t)n, '\0');
				WideCharToMultiByte(CP_UTF8, 0, full.c_str(), (int)full.size(),
				                    u8.data(), n, nullptr, nullptr);
				fwrite(u8.data(), 1, u8.size(), g_log_file);
				fwrite("\r\n", 1, 2, g_log_file);
				fflush(g_log_file);
			}
		}
		OutputDebugStringW((std::wstring(L"[sw3yx] ") + line + L"\n").c_str());
	}

	void save_config()
	{
		FILE* f = nullptr;
		if (_wfopen_s(&f, (g_exe_dir + L"sw3yx.ini").c_str(), L"wb") != 0 || !f) return;
		const std::string k = to_utf8(g_session.key);
		fprintf(f, "[session]\r\nkey=%s\r\nauthorized=%d\r\ntheme=%d\r\n",
		        k.c_str(), g_session.authorized ? 1 : 0, g_theme);
		fclose(f);
	}

	void load_config()
	{
		FILE* f = nullptr;
		if (_wfopen_s(&f, (g_exe_dir + L"sw3yx.ini").c_str(), L"rb") != 0 || !f) return;
		std::string all;
		char buf[512];
		size_t n = 0;
		while ((n = fread(buf, 1, sizeof(buf), f)) > 0) all.append(buf, n);
		fclose(f);

		size_t pos = 0;
		while (pos < all.size())
		{
			size_t e = all.find('\n', pos);
			if (e == std::string::npos) e = all.size();
			std::string line = all.substr(pos, e - pos);
			pos = e + 1;
			if (!line.empty() && line.back() == '\r') line.pop_back();
			if (line.rfind("key=", 0) == 0)
				g_session.key = from_utf8(line.substr(4));
			else if (line.rfind("authorized=", 0) == 0)
				g_session.authorized = line.substr(11) == "1";
			else if (line.rfind("theme=", 0) == 0)
			{
				const int t = atoi(line.c_str() + 6);
				g_theme = (t >= 0 && t <= 2) ? t : 0;
			}
		}
		if (g_session.key.size() < 8) g_session.authorized = false;
	}

	void apply_frame_theme()
	{
		if (!g_wnd) return;
		const Pal p = palette(g_theme);
		const BOOL dark = (g_theme == 1) ? TRUE : FALSE;
		DwmSetWindowAttribute(g_wnd, 20, &dark, sizeof(dark)); // immersive dark mode
		DwmSetWindowAttribute(g_wnd, 19, &dark, sizeof(dark));
		const DWORD corner = 2; // DWMWCP_ROUND
		DwmSetWindowAttribute(g_wnd, 33, &corner, sizeof(corner));
		const COLORREF cap = p.main_bg;
		DwmSetWindowAttribute(g_wnd, 35, &cap, sizeof(cap)); // caption color
		const COLORREF cap_text = p.text;
		DwmSetWindowAttribute(g_wnd, 36, &cap_text, sizeof(cap_text)); // text color
	}

	std::uint64_t hc_call(hc::type type, std::uint64_t a0 = 0, std::uint64_t a1 = 0,
	                      std::uint64_t a2 = 0, std::uint64_t a3 = 0, std::uint64_t a4 = 0)
	{
		hc::params p{};
		p.info.key = hc::allowed_key;
		p.info.type = type;
		p.args[0] = a0; p.args[1] = a1; p.args[2] = a2; p.args[3] = a3; p.args[4] = a4;
		return send_hypercall(&p);
	}

	bool reg_dword(HKEY root, const wchar_t* sub, const wchar_t* name, DWORD& out)
	{
		HKEY k = nullptr;
		if (RegOpenKeyExW(root, sub, 0, KEY_READ, &k) != ERROR_SUCCESS) return false;
		DWORD v = 0, sz = sizeof(v), type = 0;
		const bool ok = RegQueryValueExW(k, name, nullptr, &type, reinterpret_cast<BYTE*>(&v), &sz) == ERROR_SUCCESS
		                && type == REG_DWORD;
		RegCloseKey(k);
		if (ok) out = v;
		return ok;
	}

	CpuInfo detect_cpu()
	{
		CpuInfo ci;
		int r[4]{};
		__cpuid(r, 1);
		ci.vmx = (r[2] & (1 << 5)) != 0;
		ci.hv_bit = (r[2] & (1 << 31)) != 0;

		int h[4]{};
		__cpuidex(h, 0x40000000, 0);
		char v[13]{};
		std::memcpy(v, &h[1], 4);
		std::memcpy(v + 4, &h[2], 4);
		std::memcpy(v + 8, &h[3], 4);
		const std::string vs(v);
		const char* known[] = { "Microsoft Hv", "VMwareVMware", "KVMKVMKVM", "XenVMMXenVMM",
		                        "TCGTCGTCGTCG", "VBoxVBoxVBox", "bhyve bhyve ", "QNXQVMBSQG" };
		for (const char* k : known)
			if (vs == k) { ci.vendor = vs; break; }

		char brand_a[52]{};
		char* p = brand_a;
		for (int leaf = 0x80000002; leaf <= 0x80000004; ++leaf)
		{
			int b[4]{};
			__cpuid(b, leaf);
			std::memcpy(p, b, 16);
			p += 16;
		}
		const char* bs = brand_a;
		while (*bs == ' ') ++bs;
		for (const char* q = bs; *q; ++q)
			ci.brand.push_back(static_cast<wchar_t>(static_cast<unsigned char>(*q)));
		while (!ci.brand.empty() && ci.brand.back() == L' ') ci.brand.pop_back();
		return ci;
	}

	bool find_process(const wchar_t* name, DWORD& pid_out, bool exclude_self = false)
	{
		HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		if (snap == INVALID_HANDLE_VALUE) return false;
		PROCESSENTRY32W e{};
		e.dwSize = sizeof(e);
		bool found = false;
		if (Process32FirstW(snap, &e))
		{
			do
			{
				if (_wcsicmp(e.szExeFile, name) == 0)
				{
					if (exclude_self && e.th32ProcessID == g_self_pid) continue;
					pid_out = e.th32ProcessID;
					found = true;
					break;
				}
			} while (Process32NextW(snap, &e));
		}
		CloseHandle(snap);
		return found;
	}

	void refresh_state()
	{
		SysState s{};

		// hyper-reV CPUID channel
		const std::uint64_t r = hc_call(hc::type::test);
		if (r == 0x1337)
		{
			s.hv_ok = true;
			s.hv_detail = L"online (0x1337)";
		}
		else
		{
			s.hv_ok = false;
			s.hv_detail = L"no answer";
		}

		// processes
		DWORD pid = 0;
		if (find_process(kGameProcess, pid))
		{
			s.game = true;
			s.game_detail = fmt(L"pid %lu", pid);
		}
		else s.game_detail = L"not running";

		if (find_process(kCheatExe, pid, true))
		{
			s.payload_running = true;
			s.payload_pid = pid;
		}

		// files
		s.payload_path = full_path(g_exe_dir + kCheatExe);
		s.payload = file_exists(s.payload_path);
		// Debug payload: the Debug build stays in build\Debug next to the
		// Release folder; if it was not built, run the local payload with a
		// diagnostic console instead.
		s.debug_path = full_path(g_exe_dir + L"..\\Debug\\sw3yx-cheat.exe");
		if (!file_exists(s.debug_path)) s.debug_path = s.payload_path;
		s.debug_payload = file_exists(s.debug_path);
		s.loader_path = find_path(L"load-hyper-reV.bat");
		s.fixboot_path = find_path(L"fix-boot.bat");

		std::wstring efi = find_path(L"uefi-boot.efi");
		std::wstring dll = find_path(L"hyperv-attachment.dll");
		if (efi.empty() || dll.empty())
		{
			efi = find_path(L"build\\hv\\uefi-boot.efi");
			dll = find_path(L"build\\hv\\hyperv-attachment.dll");
		}
		s.staged = !efi.empty() && !dll.empty();

		// firmware / VBS registry
		DWORD v = 0;
		if (reg_dword(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\SecureBoot\\State",
		              L"UEFISecureBootEnabled", v))
			s.secure_boot = (int)(v != 0);
		else
			s.secure_boot = -1;

		v = 0;
		s.vbs = reg_dword(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\DeviceGuard",
		                  L"EnableVirtualizationBasedSecurity", v) ? (int)(v != 0) : 0;

		v = 0;
		s.hvci = reg_dword(HKEY_LOCAL_MACHINE,
		                   L"SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity",
		                   L"Enabled", v) ? (int)(v != 0) : 0;

		// OS
		RTL_OSVERSIONINFOW vi{};
		vi.dwOSVersionInfoSize = sizeof(vi);
		using rtl_get_t = LONG(WINAPI*)(PRTL_OSVERSIONINFOW);
		if (const auto rtl = reinterpret_cast<rtl_get_t>(
		        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion")))
			rtl(&vi);
		const unsigned build = vi.dwBuildNumber;
		s.os = fmt(L"Windows %s build %lu", build >= 22000 ? L"11" : L"10", build);

		g_state = s;

		if (!g_have_cpu)
		{
			g_cpu = detect_cpu();
			g_have_cpu = true;
		}
	}

	// ------------------------------------------------------------------ actions
	void exec_payload(bool debug)
	{
		const std::wstring path = debug ? g_state.debug_path : g_state.payload_path;
		if (path.empty() || !file_exists(path))
		{
			log_line(debug ? L"debug launch failed: payload not found"
			               : L"launch failed: " + std::wstring(kCheatExe) + L" not found next to launcher");
			return;
		}
		if (g_child.hProcess)
		{
			DWORD code = 0;
			if (GetExitCodeProcess(g_child.hProcess, &code) && code == STILL_ACTIVE) return;
			CloseHandle(g_child.hProcess); CloseHandle(g_child.hThread);
			g_child = {};
		}

		std::wstring cmd = L"\"" + path + L"\" --from-launcher";
		if (debug) cmd += L" --console";
		std::wstring cwd = path_dir(path);
		STARTUPINFOW si{};
		si.cb = sizeof(si);
		PROCESS_INFORMATION pi{};

		if (!CreateProcessW(path.c_str(), cmd.data(), nullptr, nullptr, FALSE,
		                    debug ? CREATE_NEW_CONSOLE : CREATE_NO_WINDOW, nullptr, cwd.c_str(), &si, &pi))
		{
			log_line(fmt(L"launch failed - error %lu", GetLastError()));
			return;
		}
		g_child = pi;
		g_child_exited_logged = false;
		if (debug)
			log_line(fmt(L"debug payload started - pid %lu (%s)", pi.dwProcessId, path.c_str()));
		else
			log_line(fmt(L"payload started - pid %lu", pi.dwProcessId));
	}

	void exec_cheat() { exec_payload(false); }
	void exec_debug_cheat() { exec_payload(true); }

	void stop_payload()
	{
		if (g_child.hProcess)
		{
			TerminateProcess(g_child.hProcess, 0);
			CloseHandle(g_child.hProcess); CloseHandle(g_child.hThread);
			g_child = {};
			log_line(L"payload stopped");
			return;
		}
		DWORD pid = 0;
		if (find_process(kCheatExe, pid, true))
		{
			HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
			if (h)
			{
				TerminateProcess(h, 0);
				CloseHandle(h);
				log_line(fmt(L"payload stopped - pid %lu", pid));
				return;
			}
		}
		log_line(L"no running payload found");
	}

	std::wstring path_filename(const std::wstring& p)
	{
		const auto slash = p.find_last_of(L"\\/");
		return slash == std::wstring::npos ? p : p.substr(slash + 1);
	}

	bool shell_runas(const std::wstring& file, const std::wstring& params, const std::wstring& cwd)
	{
		if (file.empty() || !file_exists(file))
		{
			log_line(L"file not found for elevated action");
			return false;
		}
		SHELLEXECUTEINFOW sei{};
		sei.cbSize = sizeof(sei);
		sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
		sei.lpVerb = L"runas";
		sei.lpFile = file.c_str();
		sei.lpParameters = params.empty() ? nullptr : params.c_str();
		sei.lpDirectory = cwd.empty() ? nullptr : cwd.c_str();
		sei.nShow = SW_SHOWNORMAL;
		if (!ShellExecuteExW(&sei))
		{
			log_line(fmt(L"elevation failed or cancelled - error %lu", GetLastError()));
			return false;
		}
		if (sei.hProcess)
		{
			log_line(L"elevated task started - " + path_filename(file));
			CloseHandle(sei.hProcess);
		}
		return true;
	}

	void copy_clipboard(const std::wstring& s)
	{
		if (!OpenClipboard(g_wnd)) return;
		EmptyClipboard();
		const size_t bytes = (s.size() + 1) * sizeof(wchar_t);
		HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes);
		if (h)
		{
			if (void* dst = GlobalLock(h))
			{
				std::memcpy(dst, s.c_str(), bytes);
				GlobalUnlock(h);
				SetClipboardData(CF_UNICODETEXT, h);
			}
			else GlobalFree(h);
		}
		CloseClipboard();
	}

	// Under Hyper-V the root partition may not expose CPUID.1:ECX.VMX (Hyper-V
	// masks it), but a present hypervisor or a live hypercall proves VT-x/SVM
	// is enabled in firmware.
	bool vt_ok()
	{
		return g_cpu.vmx || g_cpu.hv_bit || g_state.hv_ok;
	}

	bool step1_ok() { return g_state.secure_boot == 0 && vt_ok(); }
	bool step2_ok() { return g_state.staged && g_state.vbs == 0 && g_state.hvci == 0; }
	bool step3_ok() { return g_state.hv_ok; }

	std::wstring diagnostics_text()
	{
		std::wstring t;
		t += L"sw3yx diagnostics\r\n";
		t += L"host: " + g_state.os + L"\r\n";
		t += L"cpu: " + g_cpu.brand + L"\r\n";
		t += fmt(L"vmx flag: %s   vmx usable: %s   cpuid hypervisor bit: %s\r\n",
		         g_cpu.vmx ? L"on" : L"off", vt_ok() ? L"yes" : L"no", g_cpu.hv_bit ? L"EXPOSED" : L"hidden");
		t += L"hypervisor vendor: " + (g_cpu.vendor.empty() ? std::wstring(L"none") : std::wstring(g_cpu.vendor.begin(), g_cpu.vendor.end())) + L"\r\n";
		t += L"hypercall test: " + g_state.hv_detail + L"\r\n";
		t += fmt(L"secure boot: %s  vbs: %d  hvci: %d  staged: %s\r\n",
		         g_state.secure_boot == 1 ? L"ON" : (g_state.secure_boot == 0 ? L"OFF" : L"unknown"),
		         g_state.vbs, g_state.hvci, g_state.staged ? L"yes" : L"no");
		t += L"game: " + g_state.game_detail + L"\r\n";
		t += L"payload: " + g_state.payload_path + (g_state.payload ? L" (present)" : L" (missing)") + L"\r\n";
	t += L"debug payload: " + g_state.debug_path + (g_state.debug_payload ? L" (present)" : L" (missing)") + L"\r\n";
		t += L"loader: " + (g_state.loader_path.empty() ? std::wstring(L"not found") : g_state.loader_path) + L"\r\n";
		t += L"session: " + (g_session.authorized ? std::wstring(L"authorized (local)") : std::wstring(L"locked")) + L"\r\n";
		t += L"launcher dir: " + g_exe_dir + L"\r\n";
		for (auto it = g_logs.rbegin(); it != g_logs.rend() && it != g_logs.rbegin() + 15; ++it)
			t += *it + L"\r\n";
		return t;
	}

	void authorize_session()
	{
		const std::wstring key = trim(g_session.key);
		if (key.size() < 8)
		{
			g_session.focused = true;
			g_session.caret = true;
			log_line(L"authorization rejected - key needs at least 8 characters");
			return;
		}
		g_session.key = key;
		g_session.authorized = true;
		g_session.focused = false;
		save_config();
		log_line(L"local session authorized - key stored in sw3yx.ini");
	}

	void lock_session()
	{
		g_session.authorized = false;
		g_session.focused = false;
		g_session.key.clear();
		save_config();
		log_line(L"session locked - local key cleared");
	}

	void paste_key()
	{
		if (!OpenClipboard(g_wnd)) return;
		HANDLE h = GetClipboardData(CF_UNICODETEXT);
		if (h)
		{
			if (const wchar_t* src = static_cast<const wchar_t*>(GlobalLock(h)))
			{
				for (const wchar_t* p = src; *p && g_session.key.size() < 64; ++p)
					if (*p >= 32 && *p < 127) g_session.key.push_back(*p);
				GlobalUnlock(h);
			}
		}
		CloseClipboard();
		g_session.caret = true;
	}

	void do_action(int id)
	{
		switch (id)
		{
		case ACT_LAUNCH: exec_cheat(); break;
		case ACT_DEBUG_LAUNCH: exec_debug_cheat(); break;
		case ACT_STEAM:
		{
			const HINSTANCE r = ShellExecuteW(g_wnd, L"open", kSteamUri, nullptr, nullptr, SW_SHOWNORMAL);
			log_line(reinterpret_cast<INT_PTR>(r) > 32 ? L"Steam launch requested (app 4262460)"
			                                           : L"Steam launch failed");
			break;
		}
		case ACT_STOP: stop_payload(); break;
		case ACT_INSTALL:
			if (shell_runas(g_state.loader_path, L"", path_dir(g_state.loader_path)))
				log_line(L"installer launched - reboot required after it finishes");
			break;
		case ACT_UNINSTALL:
			shell_runas(g_state.fixboot_path, L"", path_dir(g_state.fixboot_path));
			break;
		case ACT_BIOS:
			if (shell_runas(L"C:\\Windows\\System32\\shutdown.exe", L"/r /fw /t 1", L""))
				log_line(L"reboot to firmware UI requested");
			break;
		case ACT_PROBE:
			refresh_state();
			log_line(std::wstring(L"state refreshed - hypervisor ") + (g_state.hv_ok ? L"online" : L"offline"));
			break;
		case ACT_OPEN_FOLDER:
			ShellExecuteW(g_wnd, L"open", g_exe_dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
			break;
		case ACT_COPY_DIAG:
			copy_clipboard(diagnostics_text());
			log_line(L"diagnostics copied to clipboard");
			break;
		case ACT_AUTHORIZE: authorize_session(); break;
		case ACT_LOCK: lock_session(); break;
		case ACT_SHOW_KEY: g_session.show = !g_session.show; break;
		case ACT_THEME_SPLIT: g_theme = 0; save_config(); apply_frame_theme(); log_line(L"theme set - split"); break;
		case ACT_THEME_DARK: g_theme = 1; save_config(); apply_frame_theme(); log_line(L"theme set - dark"); break;
		case ACT_THEME_WHITE: g_theme = 2; save_config(); apply_frame_theme(); log_line(L"theme set - white"); break;
		default: break;
		}
		InvalidateRect(g_wnd, nullptr, FALSE);
	}
	// ------------------------------------------------------------------ drawing
	struct Canvas
	{
		HDC dc = nullptr;

		void fill(const RECT& r, COLORREF c) const
		{
			HBRUSH b = CreateSolidBrush(c);
			FillRect(dc, &r, b);
			DeleteObject(b);
		}

		void round(const RECT& r, int rad, COLORREF fillc, COLORREF borderc, int bw = 1) const
		{
			HBRUSH b = CreateSolidBrush(fillc);
			HPEN p = CreatePen(PS_SOLID, bw, borderc);
			HGDIOBJ ob = SelectObject(dc, b);
			HGDIOBJ op = SelectObject(dc, p);
			RoundRect(dc, r.left, r.top, r.right, r.bottom, rad, rad);
			SelectObject(dc, ob);
			SelectObject(dc, op);
			DeleteObject(b);
			DeleteObject(p);
		}

		void fill_round(const RECT& r, int rad, COLORREF c) const
		{
			HBRUSH b = CreateSolidBrush(c);
			HPEN p = CreatePen(PS_SOLID, 1, c);
			HGDIOBJ ob = SelectObject(dc, b);
			HGDIOBJ op = SelectObject(dc, p);
			RoundRect(dc, r.left, r.top, r.right, r.bottom, rad, rad);
			SelectObject(dc, ob);
			SelectObject(dc, op);
			DeleteObject(b);
			DeleteObject(p);
		}

		void hline(int x1, int x2, int y, COLORREF c) const
		{
			RECT r{ x1, y, x2, y + 1 };
			fill(r, c);
		}

		void vline(int x, int y1, int y2, COLORREF c) const
		{
			RECT r{ x, y1, x + 1, y2 };
			fill(r, c);
		}

		void circle(int cx, int cy, int rad, COLORREF c) const
		{
			HBRUSH b = CreateSolidBrush(c);
			HPEN p = CreatePen(PS_SOLID, 1, c);
			HGDIOBJ ob = SelectObject(dc, b);
			HGDIOBJ op = SelectObject(dc, p);
			Ellipse(dc, cx - rad, cy - rad, cx + rad, cy + rad);
			SelectObject(dc, ob);
			SelectObject(dc, op);
			DeleteObject(b);
			DeleteObject(p);
		}
	};

	int text_w(HDC dc, HFONT font, const std::wstring& s)
	{
		HFONT old = (HFONT)SelectObject(dc, font);
		SIZE sz{};
		GetTextExtentPoint32W(dc, s.c_str(), (int)s.size(), &sz);
		SelectObject(dc, old);
		return sz.cx;
	}

	void text_in(HDC dc, HFONT font, COLORREF color, const std::wstring& s, RECT r, UINT flags)
	{
		HFONT old = (HFONT)SelectObject(dc, font);
		SetBkMode(dc, TRANSPARENT);
		SetTextColor(dc, color);
		DrawTextW(dc, s.c_str(), (int)s.size(), &r, flags | DT_NOPREFIX);
		SelectObject(dc, old);
	}

	void text_at(HDC dc, HFONT font, COLORREF color, const std::wstring& s, int x, int y)
	{
		RECT r{ x, y, x + 3000, y + 100 };
		text_in(dc, font, color, s, r, DT_LEFT | DT_TOP | DT_SINGLELINE);
	}

	void text_right(HDC dc, HFONT font, COLORREF color, const std::wstring& s, int right, int y)
	{
		RECT r{ right - 3000, y, right, y + 100 };
		text_in(dc, font, color, s, r, DT_RIGHT | DT_TOP | DT_SINGLELINE);
	}

	void text_center(HDC dc, HFONT font, COLORREF color, const std::wstring& s, const RECT& r)
	{
		text_in(dc, font, color, s, r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	}

	bool hovered(int id) { return g_hover == id; }

	void add_hot(int id, RECT r, bool enabled)
	{
		g_hot.push_back({ r, id, enabled });
	}

	int pill_width(HDC dc, const std::wstring& text) { return 37 + text_w(dc, g_f_small, text); }

	void draw_pill(HDC dc, const Pal& P, int right, int top, const std::wstring& text,
	               COLORREF dot, COLORREF fg, COLORREF bg, COLORREF border)
	{
		const int w = pill_width(dc, text);
		const int h = 28;
		RECT r{ right - w, top, right, top + h };
		Canvas{ dc }.round(r, h, bg, border);
		Canvas{ dc }.circle(r.left + 15, top + h / 2, 3, dot);
		RECT tr{ r.left + 26, top, r.right - 8, top + h };
		text_in(dc, g_f_small, fg, text, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	}

	void draw_badge(HDC dc, int right, int top, const std::wstring& text, COLORREF fg, COLORREF bg)
	{
		const int tw = text_w(dc, g_f_tiny, text);
		RECT r{ right - tw - 18, top, right, top + 20 };
		Canvas{ dc }.round(r, 6, bg, bg);
		text_center(dc, g_f_tiny, fg, text, r);
	}

	void draw_badge_left(HDC dc, int x, int top, const std::wstring& text, COLORREF fg,
	                     COLORREF bg, COLORREF border)
	{
		const int tw = text_w(dc, g_f_tiny, text);
		RECT r{ x, top, x + tw + 18, top + 20 };
		Canvas{ dc }.round(r, 6, bg, border);
		text_center(dc, g_f_tiny, fg, text, r);
	}

	void button(HDC dc, const Pal& P, int id, RECT r, const std::wstring& label,
	            bool primary, bool enabled)
	{
		add_hot(id, r, enabled);
		const bool hov = enabled && hovered(id);
		const COLORREF fill = !enabled ? P.card2
		                    : primary ? (hov ? P.accent_h : P.accent)
		                              : (hov ? P.accent_soft : P.card2);
		const COLORREF border = !enabled ? P.line
		                      : primary ? (hov ? P.accent_h : P.accent)
		                                : (hov ? P.muted : P.line);
		const COLORREF fg = !enabled ? P.faint : (primary ? P.accent_fg : P.soft);
		Canvas{ dc }.round(r, 8, fill, border);
		text_center(dc, g_f_btn, fg, label, r);
	}

	void text_link(HDC dc, const Pal& P, int id, RECT r, const std::wstring& label, bool enabled)
	{
		add_hot(id, r, enabled);
		const COLORREF fg = !enabled ? P.faint : (hovered(id) ? P.text : P.muted);
		text_center(dc, g_f_tiny, fg, label, r);
	}

	// ------------------------------------------------------------------ rail
	void draw_rail(HDC dc, const Pal& P)
	{
		Canvas c{ dc };
		c.fill({ 0, 0, RAIL, H }, P.rail_bg);

		// brand
		c.round({ 28, 30, 62, 64 }, 10, P.rail_text, P.rail_text);
		text_center(dc, g_f_h2, P.rail_bg, L"s", { 28, 30, 62, 64 });
		text_at(dc, g_f_brand, P.rail_text, L"sw3yx", 72, 30);
		text_at(dc, g_f_tiny, P.rail_muted, L"S Y S T E M", 73, 58);

		// steps
		text_at(dc, g_f_tiny, P.rail_muted, L"STEPS", 28, 106);

		const bool s1 = g_session.authorized;
		const bool s2 = s1 && g_state.payload;
		const bool s3 = s2 && g_state.hv_ok;
		const int current = !s1 ? 1 : (!s2 ? 2 : 3);

		struct StepDef { const wchar_t* num; const wchar_t* title; const wchar_t* sub; bool done; };
		const StepDef steps[] = {
			{ L"01", L"Authorization", s1 ? L"Local session active" : L"Local key required", s1 },
			{ L"02", L"Profile & Bind", s2 ? L"Payload bound" : L"Bind sw3yx-cheat.exe", s2 },
			{ L"03", L"System Launch", s3 ? L"Channel armed" : L"Hypervisor not armed", s3 },
		};

		for (int i = 0; i < 3; ++i)
		{
			const int y = 130 + i * 62;
			if (current == i + 1)
			{
				c.round({ 16, y - 8, RAIL - 16, y + 42 }, 10, P.rail_card, P.rail_line);
				c.fill_round({ 16, y + 4, 19, y + 30 }, 2, P.rail_text);
			}
			c.round({ 28, y, 56, y + 28 }, 7, P.rail_card, P.rail_line);
			text_center(dc, g_f_tiny, P.rail_soft, steps[i].num, { 28, y, 56, y + 28 });
			text_at(dc, g_f_btn, current == i + 1 ? P.rail_text : P.rail_soft, steps[i].title, 68, y - 1);
			text_at(dc, g_f_tiny, P.rail_muted, steps[i].sub, 68, y + 19);
			c.circle(RAIL - 30, y + 14, 3, steps[i].done ? P.ok : P.rail_muted);
		}

		// modules (honest: not part of this build)
		text_at(dc, g_f_tiny, P.rail_muted, L"MODULES", 28, 320);
		const wchar_t* mods[] = { L"Internal", L"Spoofer", L"Emulator" };
		for (int i = 0; i < 3; ++i)
		{
			const int y = 344 + i * 28;
			text_at(dc, g_f_small, P.rail_muted, mods[i], 28, y);
			text_right(dc, g_f_tiny, P.rail_muted, L"not available", RAIL - 16, y + 1);
		}

		// discord card
		RECT dc_card{ 16, 436, RAIL - 16, 548 };
		c.round(dc_card, 12, P.rail_card, P.rail_line);
		text_at(dc, g_f_h2, P.rail_text, L"Discord", 32, 452);
		RECT dt{ 32, 478, RAIL - 32, 506 };
		text_in(dc, g_f_small, P.rail_soft, L"Community server is not linked in this local build.",
		        dt, DT_LEFT | DT_TOP | DT_WORDBREAK);
		draw_badge_left(dc, 32, 514, L"LOCAL ONLY", P.rail_muted, P.rail_card, P.rail_line);

		// footer
		c.hline(16, RAIL - 16, 616, P.rail_line);
		text_at(dc, g_f_small, P.rail_soft, L"sw3yx 1.2.1", 28, 628);
		text_at(dc, g_f_tiny, P.rail_muted, L"Local session - no telemetry", 28, 650);
		c.circle(31, 677, 3, g_cpu.hv_bit ? P.warn : P.ok);
		text_at(dc, g_f_tiny, P.rail_muted,
		        g_cpu.hv_bit ? L"CPUID: hypervisor bit exposed" : L"CPUID: cloaked", 42, 670);
	}

	// ------------------------------------------------------------------ topbar
	void theme_capsule(HDC dc, const Pal& P, int l, int t, int r, int b)
	{
		Canvas{ dc }.round({ l, t, r, b }, 15, P.card2, P.line);
		static const wchar_t* names[] = { L"Split", L"Dark", L"White" };
		const int ids[] = { ACT_THEME_SPLIT, ACT_THEME_DARK, ACT_THEME_WHITE };
		const int inner = (r - l) - 4;
		const int seg = inner / 3;
		for (int i = 0; i < 3; ++i)
		{
			RECT s{ l + 2 + i * seg, t + 2, l + 2 + (i + 1) * seg, b - 2 };
			if (i == 2) s.right = r - 2;
			add_hot(ids[i], s, true);
			const bool active = (g_theme == i);
			if (active)
				Canvas{ dc }.round(s, 12, P.accent, P.accent);
			text_center(dc, g_f_tiny, active ? P.accent_fg : P.muted, names[i], s);
		}
	}

	void draw_topbar(HDC dc, const Pal& P)
	{
		text_at(dc, g_f_tiny, P.muted, L"SW3YX / LAUNCHER", MX0, 28);

		std::wstring stat;
		COLORREF dot = P.warn;
		if (g_state.payload_running) { stat = L"SYSTEM RUNNING"; dot = P.ok; }
		else if (g_session.authorized && g_state.payload && g_state.hv_ok) { stat = L"SYSTEM READY"; dot = P.ok; }
		else if (!g_session.authorized) { stat = L"LOCKED"; dot = P.warn; }
		else { stat = L"ACTION REQUIRED"; dot = P.warn; }

		const int pw = pill_width(dc, stat);
		draw_pill(dc, P, MX1, 22, stat, dot, P.soft, P.card2, P.line);
		const int cap_r = MX1 - pw - 10;
		theme_capsule(dc, P, cap_r - 150, 21, cap_r, 51);

		text_at(dc, g_f_h1, P.text, L"Welcome back", MX0, 56);
		text_at(dc, g_f_small, P.muted,
		        g_session.authorized ? L"Local session active. Verify the stack, then launch."
		                             : L"Authorize a local key to unlock the launch controls.",
		        MX0 + 1, 98);
	}

	// ------------------------------------------------------------------ auth card
	void draw_auth_card(HDC dc, const Pal& P)
	{
		Canvas c{ dc };
		c.round({ LX0, 140, LX1, 344 }, 14, P.card, P.line);

		text_at(dc, g_f_tiny, P.muted, L"SESSION AUTHORIZATION", LX0 + 20, 156);
		text_at(dc, g_f_h2, P.text, L"Local access key", LX0 + 20, 174);

		RECT desc{ LX0 + 20, 202, LX1 - 20, 238 };
		text_in(dc, g_f_small, P.muted,
		        L"Enter a local access key. Any key of 8+ characters unlocks this session and stays on this machine.",
		        desc, DT_LEFT | DT_TOP | DT_WORDBREAK);

		// input
		g_input_rect = { LX0 + 20, 244, LX1 - 20, 282 };
		const bool focused = g_session.focused;
		c.round(g_input_rect, 8, P.input_bg, focused ? P.text : P.input_line, 1);

		std::wstring shown;
		if (g_session.key.empty())
			shown = g_session.show ? L"" : L"";
		else
			shown = g_session.show ? g_session.key : std::wstring(g_session.key.size(), L'\u2022');

		const int eye_l = g_input_rect.right - 58;
		const bool empty = g_session.key.empty();
		RECT tr{ g_input_rect.left + 12, g_input_rect.top + 1, eye_l - 6, g_input_rect.bottom - 1 };
		if (empty)
		{
			text_in(dc, g_f_mono, P.faint, L"sw3yx-XXXX-XXXX-XXXX", tr,
			        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
		}
		else
		{
			text_in(dc, g_f_mono, P.text, shown, tr,
			        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
			if (focused && g_session.caret)
			{
				const int maxw = (eye_l - 6) - (g_input_rect.left + 12);
				const int tw = std::min(text_w(dc, g_f_mono, shown), maxw);
				const int cx = g_input_rect.left + 12 + tw + 1;
				c.vline(cx, g_input_rect.top + 8, g_input_rect.bottom - 8, P.text);
			}
		}

		RECT eye{ eye_l, g_input_rect.top + 1, g_input_rect.right - 1, g_input_rect.bottom - 1 };
		add_hot(ACT_SHOW_KEY, eye, true);
		text_center(dc, g_f_tiny, hovered(ACT_SHOW_KEY) ? P.text : P.muted,
		            g_session.show ? L"HIDE" : L"SHOW", eye);

		button(dc, P, ACT_AUTHORIZE, { LX0 + 20, 292, LX0 + 170, 326 },
		       g_session.authorized ? L"RE-AUTHORIZE" : L"AUTHORIZE", true, true);

		if (g_session.authorized)
		{
			RECT lr{ LX1 - 116, 296, LX1 - 20, 322 };
			text_link(dc, P, ACT_LOCK, lr, L"LOCK SESSION", true);
		}

		text_at(dc, g_f_tiny, P.faint, L"No server contact - no telemetry.", LX0 + 20, 330);
	}

	// ------------------------------------------------------------------ launch
	void draw_launch_card(HDC dc, const Pal& P)
	{
		Canvas c{ dc };
		c.round({ LX0, 356, LX1, 508 }, 14, P.card, P.line);

		const bool ready = g_session.authorized && g_state.payload && g_state.hv_ok;
		const bool can_launch = ready && !g_state.payload_running;

		std::wstring label, sub;
		if (!g_session.authorized) { label = L"AUTHORIZE TO LAUNCH"; sub = L"Local session locked"; }
		else if (g_state.payload_running) { label = L"SYSTEM RUNNING"; sub = L"External overlay attached"; }
		else if (!g_state.hv_ok) { label = L"HYPERVISOR OFFLINE"; sub = L"Install hyper-reV and reboot"; }
		else if (!g_state.payload) { label = L"PAYLOAD MISSING"; sub = L"Place sw3yx-cheat.exe next to the launcher"; }
		else { label = L"LAUNCH SYSTEM"; sub = L"Attach the external overlay to ROB RUN"; }

		RECT br{ LX0, 356, LX1, 428 };
		add_hot(ACT_LAUNCH, br, can_launch);
		const bool hov = can_launch && hovered(ACT_LAUNCH);
		const COLORREF fill = can_launch ? (hov ? P.accent_h : P.accent) : P.card2;
		const COLORREF border = can_launch ? (hov ? P.accent_h : P.accent) : P.line;
		const COLORREF fg = can_launch ? P.accent_fg : P.muted;
		c.round(br, 12, fill, border);
		text_center(dc, g_f_big, fg, label, { br.left, br.top + 12, br.right, br.top + 44 });
		text_center(dc, g_f_small, can_launch ? P.accent_sub : P.faint, sub,
		            { br.left, br.top + 42, br.right, br.top + 68 });

		button(dc, P, ACT_STEAM, { LX0, 438, LX0 + 196, 474 },
		       g_state.game ? L"GAME RUNNING" : L"START ROB RUN", false, !g_state.game);
		button(dc, P, ACT_STOP, { LX1 - 196, 438, LX1, 474 }, L"STOP PAYLOAD", false,
		       g_state.payload_running);

		text_at(dc, g_f_tiny, P.faint, L"INSERT / F2 / F9 toggles menu", LX0, 484);

		const bool debug_can = g_session.authorized && g_state.hv_ok &&
		                       g_state.debug_payload && !g_state.payload_running;
		const RECT dr{ LX1 - 132, 478, LX1, 500 };
		add_hot(ACT_DEBUG_LAUNCH, dr, debug_can);
		const bool dhov = debug_can && hovered(ACT_DEBUG_LAUNCH);
		const COLORREF dfill = !debug_can ? P.card2 : (dhov ? P.accent : P.accent_soft);
		const COLORREF dborder = !debug_can ? P.line : (dhov ? P.accent : P.line);
		const COLORREF dfg = !debug_can ? P.faint : (dhov ? P.accent_fg : P.soft);
		c.round(dr, 6, dfill, dborder);
		text_center(dc, g_f_tiny, dfg, L"DEBUG LAUNCH", dr);
	}

	// ------------------------------------------------------------------ readiness
	void readiness_row(HDC dc, const Pal& P, int y, const wchar_t* label,
	                   const std::wstring& value, int state)
	{
		const COLORREF col = state == 1 ? P.ok : (state == 0 ? P.bad : P.warn);
		Canvas{ dc }.circle(LX0 + 26, y + 10, 3, col);
		text_at(dc, g_f_body, P.soft, label, LX0 + 40, y);
		text_right(dc, g_f_mono_s, col, value, LX1 - 20, y + 1);
	}

	void draw_readiness(HDC dc, const Pal& P)
	{
		Canvas{ dc }.round({ LX0, 520, LX1, 692 }, 14, P.card, P.line);
		text_at(dc, g_f_tiny, P.muted, L"READINESS", LX0 + 20, 534);

		const std::wstring hv = g_state.hv_ok ? L"online - 0x1337" : L"offline";
		const std::wstring pay = g_state.payload ? L"sw3yx-cheat.exe ready" : L"missing";
		const std::wstring game = g_state.game ? (L"ROB RUN.exe - " + g_state.game_detail) : L"not running";
		const std::wstring sb = g_state.secure_boot == 1 ? L"on"
		                      : (g_state.secure_boot == 0 ? L"off" : L"unknown");
		const std::wstring cloak = g_state.hv_ok ? (g_cpu.hv_bit ? L"bit exposed" : L"hidden")
		                                         : L"hypervisor offline";

		readiness_row(dc, P, 558, L"Hypervisor channel", hv, g_state.hv_ok ? 1 : 0);
		readiness_row(dc, P, 584, L"Payload", pay, g_state.payload ? 1 : 0);
		readiness_row(dc, P, 610, L"Game", game, g_state.game ? 1 : 2);
		readiness_row(dc, P, 636, L"Secure Boot", sb,
		              g_state.secure_boot == 0 ? 1 : (g_state.secure_boot == 1 ? 0 : 2));
		readiness_row(dc, P, 662, L"CPUID cloak", cloak,
		              !g_state.hv_ok ? 0 : (g_cpu.hv_bit ? 2 : 1));
	}
	// ------------------------------------------------------------------ setup
	void draw_setup_card(HDC dc, const Pal& P)
	{
		Canvas c{ dc };
		c.round({ RX0, 140, RX1, 392 }, 14, P.card, P.line);
		text_at(dc, g_f_tiny, P.muted, L"SETUP STEPS", RX0 + 18, 156);

		RECT rr{ RX1 - 96, 152, RX1 - 18, 176 };
		text_link(dc, P, ACT_PROBE, rr, L"REFRESH", true);

		const bool s1 = g_session.authorized;
		const bool s2 = s1 && g_state.payload;
		const bool s3 = s2 && g_state.hv_ok;

		struct RowDef
		{
			const wchar_t* num;
			const wchar_t* title;
			std::wstring sub;
			bool ok;
			const wchar_t* ok_txt;
			const wchar_t* bad_txt;
		};

		const RowDef rows[] = {
			{ L"01", L"Authorization",
			  s1 ? L"Local key accepted" : L"Enter a local access key",
			  s1, L"ACTIVE", L"REQUIRED" },
			{ L"02", L"Profile & Bind",
			  g_state.payload ? L"sw3yx-cheat.exe located" : L"Payload not found next to launcher",
			  s2, L"BOUND", L"PENDING" },
			{ L"03", L"System Launch",
			  g_state.hv_ok ? L"Hypervisor channel online" : L"Install hyper-reV and reboot",
			  s3, L"READY", g_state.hv_ok ? L"WAITING" : L"OFFLINE" },
		};

		for (int i = 0; i < 3; ++i)
		{
			const int y = 180 + i * 62;
			c.round({ RX0 + 18, y, RX0 + 52, y + 32 }, 8, P.card2, P.line);
			text_center(dc, g_f_tiny, P.soft, rows[i].num, { RX0 + 18, y, RX0 + 52, y + 32 });
			text_at(dc, g_f_h2, P.text, rows[i].title, RX0 + 64, y - 3);
			RECT sr{ RX0 + 64, y + 21, RX1 - 112, y + 40 };
			text_in(dc, g_f_tiny, P.muted, rows[i].sub, sr,
			        DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
			draw_badge(dc, RX1 - 18, y + 4, rows[i].ok ? rows[i].ok_txt : rows[i].bad_txt,
			           rows[i].ok ? P.ok : P.warn,
			           rows[i].ok ? P.ok_bg : P.warn_bg);
		}

		text_at(dc, g_f_tiny, P.faint,
		        L"Internal, Spoofer and Emulator are not available in this build.",
		        RX0 + 18, 368);
	}

	// ------------------------------------------------------------------ actions
	void draw_actions_card(HDC dc, const Pal& P)
	{
		Canvas{ dc }.round({ RX0, 404, RX1, 566 }, 14, P.card, P.line);
		text_at(dc, g_f_tiny, P.muted, L"SYSTEM ACTIONS", RX0 + 18, 420);

		const int w = 112, gap = 12;
		const int x0 = RX0 + 18, x1 = x0 + w + gap, x2 = x0 + 2 * (w + gap);

		button(dc, P, ACT_INSTALL, { x0, 442, x0 + w, 476 }, L"Install", false,
		       !g_state.loader_path.empty());
		button(dc, P, ACT_UNINSTALL, { x1, 442, x1 + w, 476 }, L"Fix boot", false,
		       !g_state.fixboot_path.empty());
		button(dc, P, ACT_BIOS, { x2, 442, x2 + w, 476 }, L"BIOS", false, true);

		button(dc, P, ACT_PROBE, { x0, 484, x0 + w, 518 }, L"Re-probe", false, true);
		button(dc, P, ACT_OPEN_FOLDER, { x1, 484, x1 + w, 518 }, L"Folder", false, true);
		button(dc, P, ACT_COPY_DIAG, { x2, 484, x2 + w, 518 }, L"Diagnostics", false, true);

		text_at(dc, g_f_tiny, P.faint, L"Install and fix boot request elevation.", RX0 + 18, 532);
	}

	// ------------------------------------------------------------------ activity
	void draw_activity_card(HDC dc, const Pal& P)
	{
		Canvas c{ dc };
		c.round({ RX0, 578, RX1, 692 }, 14, P.card, P.line);
		text_at(dc, g_f_tiny, P.muted, L"ACTIVITY", RX0 + 18, 592);
		draw_badge(dc, RX1 - 18, 590, L"LOCAL", P.muted, P.card2);

		RECT box{ RX0 + 18, 610, RX1 - 18, 682 };
		c.round(box, 8, P.log_bg, P.line);

		const int max_lines = 4;
		const int first = (int)g_logs.size() > max_lines ? (int)g_logs.size() - max_lines : 0;
		int ly = box.top + 5;
		for (int i = first; i < (int)g_logs.size(); ++i)
		{
			RECT lr{ box.left + 10, ly, box.right - 10, ly + 16 };
			const bool newest = (i + 1 == (int)g_logs.size());
			text_in(dc, g_f_mono_s, newest ? P.soft : P.faint, g_logs[i], lr,
			        DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
			ly += 17;
		}
		if (g_logs.empty())
			text_at(dc, g_f_mono_s, P.faint, L"no activity yet", box.left + 10, box.top + 5);
	}

	// ------------------------------------------------------------------ paint
	void paint(HDC dc, const RECT& rc)
	{
		g_hot.clear();
		const Pal P = palette(g_theme);
		Canvas{ dc }.fill(rc, P.main_bg);

		draw_rail(dc, P);
		draw_topbar(dc, P);
		draw_auth_card(dc, P);
		draw_launch_card(dc, P);
		draw_readiness(dc, P);
		draw_setup_card(dc, P);
		draw_actions_card(dc, P);
		draw_activity_card(dc, P);
	}

	// ------------------------------------------------------------------ window
	int hit_test(POINT pt, bool& enabled)
	{
		for (auto it = g_hot.rbegin(); it != g_hot.rend(); ++it)
		{
			if (PtInRect(&it->r, pt))
			{
				enabled = it->enabled;
				return it->id;
			}
		}
		enabled = false;
		return ACT_NONE;
	}

	LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
	{
		switch (msg)
		{
		case WM_CREATE:
			SetTimer(hwnd, kIdTimer, 800, nullptr);
			SetTimer(hwnd, kIdCaret, 530, nullptr);
			break;

		case WM_TIMER:
			if (wp == kIdTimer)
			{
				refresh_state();

				if (!g_last.init)
				{
					g_last.init = true;
					g_last.hv = g_state.hv_ok;
					g_last.game = g_state.game;
					g_last.payload = g_state.payload_running;
				}
				if (g_last.hv != g_state.hv_ok)
				{
					g_last.hv = g_state.hv_ok;
					log_line(g_state.hv_ok ? L"hypervisor: channel online (0x1337)"
					                       : L"hypervisor: channel silent");
				}
				if (g_last.game != g_state.game)
				{
					g_last.game = g_state.game;
					log_line(g_state.game ? L"game detected: " + g_state.game_detail
					                      : L"game closed");
				}
				if (g_last.payload != g_state.payload_running)
				{
					g_last.payload = g_state.payload_running;
					log_line(g_state.payload_running
					         ? fmt(L"payload process detected - pid %lu", g_state.payload_pid)
					         : L"payload process not running");
				}

				if (g_child.hProcess)
				{
					DWORD code = 0;
					if (GetExitCodeProcess(g_child.hProcess, &code) && code != STILL_ACTIVE)
					{
						if (!g_child_exited_logged)
						{
							log_line(fmt(L"payload exited - code %lu", code));
							g_child_exited_logged = true;
						}
						CloseHandle(g_child.hProcess);
						CloseHandle(g_child.hThread);
						g_child = {};
					}
				}
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			else if (wp == kIdCaret)
			{
				if (g_session.focused)
				{
					g_session.caret = !g_session.caret;
					InvalidateRect(hwnd, nullptr, FALSE);
				}
			}
			break;

		case WM_MOUSEMOVE:
		{
			if (!g_tracking)
			{
				TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
				TrackMouseEvent(&tme);
				g_tracking = true;
			}
			POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
			bool en = false;
			int id = hit_test(pt, en);
			const int nh = en ? id : -1;
			if (nh != g_hover)
			{
				g_hover = nh;
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			break;
		}

		case WM_MOUSELEAVE:
			g_tracking = false;
			if (g_hover != -1) { g_hover = -1; InvalidateRect(hwnd, nullptr, FALSE); }
			break;

		case WM_SETCURSOR:
			if (LOWORD(lp) == HTCLIENT)
			{
				SetCursor(LoadCursorW(nullptr, g_hover != -1 ? IDC_HAND : IDC_ARROW));
				return TRUE;
			}
			break;

		case WM_LBUTTONDOWN:
		{
			POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
			const bool inside = PtInRect(&g_input_rect, pt) != FALSE;
			if (inside != g_session.focused)
			{
				g_session.focused = inside;
				g_session.caret = true;
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			SetFocus(hwnd);
			break;
		}

		case WM_LBUTTONUP:
		{
			POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
			bool en = false;
			const int id = hit_test(pt, en);
			if (id != ACT_NONE && en) do_action(id);
			break;
		}

		case WM_CHAR:
		{
			if (!g_session.focused) break;
			const wchar_t ch = (wchar_t)wp;
			if (ch == 8)
			{
				if (!g_session.key.empty()) g_session.key.pop_back();
				g_session.caret = true;
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			else if (ch == 13)
			{
				authorize_session();
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			else if (ch >= 32 && ch < 127 && g_session.key.size() < 64)
			{
				g_session.key.push_back(ch);
				g_session.caret = true;
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			break;
		}

		case WM_KEYDOWN:
			if (!g_session.focused) break;
			if (wp == VK_ESCAPE)
			{
				g_session.focused = false;
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			else if (wp == 'V' && (GetKeyState(VK_CONTROL) & 0x8000))
			{
				paste_key();
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			break;

		case WM_ERASEBKGND:
			return 1;

		case WM_PRINTCLIENT:
		{
			HDC dc = reinterpret_cast<HDC>(wp);
			RECT rc{};
			GetClientRect(hwnd, &rc);
			paint(dc, rc);
			return 0;
		}

		case WM_PAINT:
		{
			PAINTSTRUCT ps{};
			HDC dc = BeginPaint(hwnd, &ps);
			RECT rc{};
			GetClientRect(hwnd, &rc);

			HDC mem = CreateCompatibleDC(dc);
			HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
			HGDIOBJ old_bmp = SelectObject(mem, bmp);

			paint(mem, rc);
			BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);

			SelectObject(mem, old_bmp);
			DeleteObject(bmp);
			DeleteDC(mem);
			EndPaint(hwnd, &ps);
			break;
		}

		case WM_DESTROY:
			KillTimer(hwnd, kIdTimer);
			KillTimer(hwnd, kIdCaret);
			if (g_child.hProcess)
			{
				TerminateProcess(g_child.hProcess, 0);
				CloseHandle(g_child.hProcess);
				CloseHandle(g_child.hThread);
				g_child = {};
			}
			if (g_log_file) { fclose(g_log_file); g_log_file = nullptr; }
			PostQuitMessage(0);
			break;

		default:
			return DefWindowProcW(hwnd, msg, wp, lp);
		}
		return 0;
	}
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int)
{
	g_inst = inst;
	g_self_pid = GetCurrentProcessId();
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE_GDISCALED);

	wchar_t exe[MAX_PATH * 2]{};
	GetModuleFileNameW(nullptr, exe, _countof(exe));
	g_exe_dir = path_dir(exe);
	load_config();

	g_f_brand = CreateFontW(-24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
	g_f_h1 = CreateFontW(-28, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                     DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
	g_f_h2 = CreateFontW(-17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                     DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
	g_f_body = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                       DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
	g_f_small = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
	g_f_tiny = CreateFontW(-11, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                       DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
	g_f_mono = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                       FIXED_PITCH | FF_MODERN, L"Consolas");
	g_f_mono_s = CreateFontW(-11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                         FIXED_PITCH | FF_MODERN, L"Consolas");
	g_f_btn = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                      DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
	g_f_big = CreateFontW(-18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
	                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
	                      DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

	WNDCLASSEXW wc{};
	wc.cbSize = sizeof(wc);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = wnd_proc;
	wc.hInstance = inst;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.hbrBackground = CreateSolidBrush(RGB(255, 255, 255));
	wc.lpszClassName = kClass;
	if (!RegisterClassExW(&wc)) return 1;

	RECT rc{ 0, 0, W, H };
	AdjustWindowRectEx(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE,
	                   WS_EX_APPWINDOW);

	g_wnd = CreateWindowExW(WS_EX_APPWINDOW, kClass, kTitle,
	                        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
	                        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
	                        nullptr, nullptr, inst, nullptr);
	if (!g_wnd) return 1;

	// The layout is a fixed logical canvas; grow the frame until the client
	// area matches it exactly at any display scale.
	{
		RECT cr{}, wr{};
		GetClientRect(g_wnd, &cr);
		GetWindowRect(g_wnd, &wr);
		const int dw = W - (cr.right - cr.left);
		const int dh = H - (cr.bottom - cr.top);
		SetWindowPos(g_wnd, nullptr, 0, 0,
		             (wr.right - wr.left) + dw, (wr.bottom - wr.top) + dh,
		             SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	}

	apply_frame_theme();

	refresh_state();
	log_line(L"launcher up");
	log_line(g_session.authorized ? L"local session restored from sw3yx.ini"
	                              : L"local session locked - authorization required");
	log_line(std::wstring(L"hypervisor: ") + (g_state.hv_ok ? L"online (0x1337)"
	                                                       : L"offline - install hyper-reV and reboot"));
	if (g_state.hv_ok && g_cpu.hv_bit)
		log_line(L"warning: CPUID hypervisor bit is visible - rebuild and reinstall the attachment");
	log_line(g_state.staged ? L"hyper-reV files: staged (build\\hv)" : L"hyper-reV files: not staged");
	log_line(g_state.payload ? std::wstring(L"payload: ") + kCheatExe + L" present"
	                         : std::wstring(L"payload: ") + kCheatExe + L" missing");
	if (g_state.debug_payload)
		log_line(L"debug payload: " + g_state.debug_path);

	ShowWindow(g_wnd, SW_SHOW);
	UpdateWindow(g_wnd);

	MSG msg{};
	while (GetMessageW(&msg, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
	return 0;
}
