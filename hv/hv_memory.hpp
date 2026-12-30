// language: C++, file: hv_memory.hpp, target: Windows 11 x64 + hyper-reV, MSVC
//
// Memory backend for the external. Same public surface as BRSK's driver-based
// Memory, so game/sdk.hpp binds to it unchanged.
//
// What is different: not one handle, thread or module ever touches the game.
// Reads and writes are CPUID hypercalls into hyper-reV, which walks the SLAT
// itself. No NtReadVirtualMemory, no driver in the guest, no shared section
// that an EAC scan can find. The only Windows API used on the target is a
// Toolhelp snapshot for its PID - the same call Task Manager makes.
//
// Kernel facts are resolved at runtime (EPROCESS links/pid/name/dtb offsets,
// PEB, module list), so a Windows build bump does not break the binary.
#pragma once

#include <windows.h>
#include <tlhelp32.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cwchar>

#include "hypercall.hpp"

extern "C" std::uint64_t send_hypercall(const hc::params*);

// ---------------------------------------------------------------------------
// Compatibility surface. game/sdk.hpp was written against the shared-memory
// driver: it batches reads through m_mem->driver()->batchRead(...) and stores
// results in drv::BatchResult. The types and the shm::maxBatch cap are kept
// identical so the game layer compiles untouched; only the implementation
// behind batchRead changes (hypercalls instead of an IOCTL).
// ---------------------------------------------------------------------------
namespace shm
{
	constexpr unsigned int maxBatch = 64u;

#pragma pack(push, 1)
	struct BatchEntry
	{
		unsigned long long address;
		unsigned int size;
		unsigned int pad;
	};
#pragma pack(pop)
}

using BatchReadEntry = shm::BatchEntry;

namespace drv
{
	struct BatchResult
	{
		std::uint64_t address = 0;
		std::vector<std::uint8_t> data;
		bool ok = false;
	};
}

namespace hv
{
	inline bool test() noexcept { return hc::test() == 0x1337; }
	inline std::uint64_t self_cr3() noexcept { return hc::curr_cr3(); }
	inline std::uintptr_t translate(std::uint64_t cr3, std::uintptr_t va) noexcept { return hc::translate_va(cr3, va); }

	inline constexpr std::uint64_t kernel_hi = 0xFFFF800000000000ull;
	inline constexpr std::uint64_t user_hi   = 0x00007FFFFFFF0000ull;
	inline bool is_kernel(std::uint64_t va) noexcept { return va >= kernel_hi; }
	inline bool is_user(std::uint64_t va) noexcept { return va > 0x10000 && va < user_hi; }
}

class Memory
{
public:
	bool hypervisor_ready() const { return hv_ok; }
	const std::string& diag() const { return diag_; }

	// target_pid is resolved inside; returns false while the hypervisor or the
	// game is not reachable, so the caller can retry in a loop.
	bool init(const wchar_t* process_name)
	{
		diag_.clear();
		if (!hv_ok)
		{
			hv_ok = hv::test();
			add("hv", hv_ok ? "up" : "down");
			if (!hv_ok) return false;
			self_cr3_ = hv::self_cr3();
			add("self_cr3", hex(self_cr3_));
			if (!self_cr3_) { hv_ok = false; return false; }
		}

		if (!kernel_ready)
		{
			if (!resolve_kernel()) return false;
			kernel_ready = true;
		}

		process_id = find_pid(process_name);
		if (!process_id) { add("pid", "absent"); return false; }

		// game restarted: every derived pointer belongs to the old process
		if (attached_pid != process_id)
		{
			attached_pid = process_id;
			target_ep = 0;
			cr3 = 0;
			peb = 0;
			base_address = 0;
			modules.clear();
		}

		if (!target_ep)
		{
			if (!resolve_layout()) return false;
			target_ep = find_ep(process_name);
			if (!target_ep) { add("ep", "absent"); return false; }
			cr3 = kread<std::uint64_t>(target_ep + layout.dtb);
			if (!cr3 || !hv::translate(cr3, nt_base))
			{
				add("cr3", "bad " + hex(cr3));
				target_ep = 0;
				return false;
			}
			add("ep_cr3", hex(cr3));
		}

		if (!peb)
		{
			if (!resolve_peb()) return false;
			if (!walk_modules()) return false;
			add("peb", hex(peb));
		}

		return base_address != 0;
	}

	// ---- surface game/sdk.hpp expects ------------------------------------
	// The game layer batches through a driver object; here the Memory itself
	// serves that role, so no second allocation or lifetime to manage.
	const Memory* driver() const { return cr3 ? this : nullptr; }

	bool batchRead(std::uint32_t /*pid*/, const std::vector<shm::BatchEntry>& entries,
	               std::vector<drv::BatchResult>& out) const
	{
		out.assign(entries.size(), drv::BatchResult{});
		if (!cr3 || !self_cr3_) return false;

		// Adjacent entries (the usual case: struct fields requested one by one)
		// are merged into a single hypercall, so a batch costs the number of
		// contiguous blocks, not the number of entries.
		std::size_t i = 0;
		while (i < entries.size())
		{
			const shm::BatchEntry& first = entries[i];
			if (!first.address || !first.size || first.size > 0x1000) { ++i; continue; }

			std::size_t count = 1;
			std::size_t bytes = first.size;
			while (i + count < entries.size() && bytes < 0x7000)
			{
				const shm::BatchEntry& next = entries[i + count];
				if (!next.address || !next.size || next.size > 0x1000) break;
				const shm::BatchEntry& prev = entries[i + count - 1];
				if (next.address != prev.address + prev.size) break;
				bytes += next.size;
				++count;
			}

			std::vector<std::uint8_t> block(bytes);
			if (header(first.address, block.data(), bytes))
			{
				std::size_t cursor = 0;
				for (std::size_t k = 0; k < count; ++k)
				{
					const shm::BatchEntry& e = entries[i + k];
					drv::BatchResult& r = out[i + k];
					r.address = e.address;
					r.data.assign(block.begin() + cursor, block.begin() + cursor + e.size);
					r.ok = true;
					cursor += e.size;
				}
			}
			i += count;
		}
		return true;
	}

	std::uint64_t base() const { return base_address; }
	std::uint32_t pid() const { return process_id; }

	std::uint64_t getModuleBase(const wchar_t* module_name) const
	{
		if (!module_name) return 0;
		std::wstring want = lower(module_name);
		for (const auto& [name, addr] : modules)
			if (name == want) return addr;
		return 0;
	}

	template <typename T>
	T read(std::uint64_t addr, T def = {}) const
	{
		if (!addr || !cr3 || !self_cr3_) return def;
		T value{};
		if (!header(addr, &value, sizeof(T))) return def;
		return value;
	}

	template <typename T>
	bool write(std::uint64_t addr, const T& value) const
	{
		if (!addr || !cr3) return false;
		return hc::virt_copy(self_cr3_, reinterpret_cast<std::uintptr_t>(&value),
		                     cr3, static_cast<std::uintptr_t>(addr), sizeof(T));
	}

	bool readBuf(std::uint64_t addr, void* out, std::size_t size) const
	{
		if (!addr || !out || !size || !cr3) return false;
		return header(addr, out, size);
	}

	bool writeBuf(std::uint64_t addr, const void* in, std::size_t size) const
	{
		if (!addr || !in || !size || !cr3) return false;
		return hc::virt_copy(self_cr3_, reinterpret_cast<std::uintptr_t>(in),
		                     cr3, static_cast<std::uintptr_t>(addr), size);
	}

	bool writable(std::uint64_t addr, std::size_t size) const
	{
		if (!addr || !cr3) return false;
		return hv::translate(cr3, addr) != 0 && hv::translate(cr3, addr + size - 1) != 0;
	}

	std::wstring readWstring(std::uint64_t addr, std::size_t max_chars = 64) const
	{
		std::wstring text;
		if (!addr) return text;
		for (std::size_t i = 0; i < max_chars; ++i)
		{
			const wchar_t c = read<wchar_t>(addr + i * 2);
			if (!c) break;
			text.push_back(c);
		}
		return text;
	}

	// ---- introspection, used by --hv-selftest ---------------------------
	std::uint64_t ntos_base() const { return nt_base; }
	std::uint64_t kernel_cr3() const { return kernel_cr3_; }
	std::uint64_t system_eprocess() const { return system_ep; }
	std::uint64_t eprocess() const { return target_ep; }
	std::uint64_t target_cr3() const { return cr3; }
	std::uint64_t peb_addr() const { return peb; }
	std::uint64_t own_cr3() const { return self_cr3_; }
	std::size_t module_count() const { return modules.size(); }
	const std::unordered_map<std::wstring, std::uint64_t>& module_map() const { return modules; }
	std::uint32_t layout_links() const { return layout.links; }
	std::uint32_t layout_pid() const { return layout.pid; }
	std::uint32_t layout_name() const { return layout.name; }
	std::uint32_t layout_dtb() const { return layout.dtb; }

	// ---- staging dump for --hv-selftest --------------------------------
	std::string report() const
	{
		if (diag_.empty()) return "no stages";
		return diag_;
	}

private:
	struct layout_t
	{
		std::uint32_t links = 0;
		std::uint32_t pid = 0;
		std::uint32_t name = 0;
		std::uint32_t dtb = 0;
	};

	bool hv_ok = false;
	bool kernel_ready = false;
	std::uint64_t self_cr3_ = 0;
	std::uint64_t kernel_cr3_ = 0;
	std::uint64_t nt_base = 0;
	std::uint64_t ps_initial_system = 0;
	std::uint64_t system_ep = 0;
	layout_t layout{};
	std::uint32_t process_id = 0;
	std::uint32_t attached_pid = 0;
	std::uint64_t target_ep = 0;
	std::uint64_t cr3 = 0;
	std::uint64_t peb = 0;
	std::uint64_t base_address = 0;
	std::unordered_map<std::wstring, std::uint64_t> modules;
	mutable std::string diag_;

	// ---- helpers --------------------------------------------------------
	static std::string hex(std::uint64_t v)
	{
		char buf[32];
		std::snprintf(buf, sizeof(buf), "0x%llx", static_cast<unsigned long long>(v));
		return buf;
	}

	static std::wstring lower(const wchar_t* s)
	{
		std::wstring out = s ? s : L"";
		std::transform(out.begin(), out.end(), out.begin(), [](wchar_t c) { return towlower(c); });
		return out;
	}

	void add(const char* key, const std::string& value)
	{
		if (!diag_.empty()) diag_ += " ";
		diag_ += std::string(key) + "=" + value;
	}

	bool header(std::uint64_t va, void* out, std::size_t size) const
	{
		return hc::virt_copy(cr3, static_cast<std::uintptr_t>(va),
		                     self_cr3_, reinterpret_cast<std::uintptr_t>(out), size);
	}

	// Kernel reads: usually our own CR3 maps the kernel half as well. Under
	// KPTI the user CR3 lacks it, so resolve_kernel() recovers the kernel CR3
	// (EPROCESS.DirectoryTableBase) and kread() walks with that instead.
	bool kread(std::uint64_t va, void* out, std::size_t size) const
	{
		const std::uint64_t src = kernel_cr3_ ? kernel_cr3_ : self_cr3_;
		if (!src || !self_cr3_) return false;
		return hc::virt_copy(src, static_cast<std::uintptr_t>(va),
		                     self_cr3_, reinterpret_cast<std::uintptr_t>(out), size);
	}

	bool read_with(std::uint64_t cr3, std::uint64_t va, void* out, std::size_t size) const
	{
		if (!cr3 || !self_cr3_) return false;
		if (size > 0) std::memset(out, 0, size);
		return hc::virt_copy(cr3, static_cast<std::uintptr_t>(va),
		                     self_cr3_, reinterpret_cast<std::uintptr_t>(out), size);
	}

	// ---- kernel image + CR3 discovery from page tables ------------------
	// SIDT from ring 3 is emulated under UMIP (Windows returns a dummy base),
	// so the IDT is NOT a usable KASLR anchor. Instead enumerate the 2 MB
	// kernel pages of a candidate CR3, read them through the hypercall, and
	// look for the ntoskrnl PE image whose export table contains
	// PsInitialSystemProcess. This works for both our own full CR3 (KPTI off)
	// and a kernel CR3 recovered from EPROCESS.DirectoryTableBase (KPTI on).
	struct phys_run { std::uint64_t base_page; std::uint64_t page_count; };

	static std::vector<phys_run> physical_runs()
	{
		using qsi_t = LONG(NTAPI*)(ULONG, PVOID, ULONG, PULONG);
		const auto qsi = reinterpret_cast<qsi_t>(
			GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation"));
		std::vector<phys_run> runs;
		if (!qsi) return runs;

		std::vector<unsigned char> buf(0x4000);
		ULONG ret = 0;
		// SystemMemoryTopologyInformation (138) lists the real RAM runs, so
		// the scan never touches the VGA/PCI MMIO holes.
		if (qsi(138, buf.data(), static_cast<ULONG>(buf.size()), &ret) < 0 || ret < 16) return runs;

		std::uint64_t nruns = 0;
		std::memcpy(&nruns, buf.data(), 8);
		const std::size_t max_runs = (ret - 16) / 32;
		if (nruns > max_runs) nruns = max_runs;
		for (std::uint64_t i = 0; i < nruns; ++i)
		{
			const unsigned char* p = buf.data() + 16 + i * 32;
			phys_run r{};
			std::memcpy(&r.base_page, p + 8, 8);
			std::memcpy(&r.page_count, p + 16, 8);
			if (!r.base_page || !r.page_count) continue;
			runs.push_back(r);
		}
		return runs;
	}

	static std::string own_image_name()
	{
		wchar_t path[MAX_PATH]{};
		const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
		if (!n || n >= MAX_PATH) return {};
		const wchar_t* base = path;
		for (const wchar_t* p = path; *p; ++p)
			if (*p == L'\\' || *p == L'/') base = p + 1;
		char out[64]{};
		if (!WideCharToMultiByte(CP_ACP, 0, base, -1, out, sizeof(out), nullptr, nullptr)) return {};
		return out;
	}

	bool looks_like_nt(std::uint64_t cr3, std::uint64_t base) const
	{
		unsigned char dos[0x40]{};
		if (!read_with(cr3, base, dos, sizeof(dos)) || dos[0] != 'M' || dos[1] != 'Z') return false;
		std::uint32_t lfanew = 0;
		std::memcpy(&lfanew, dos + 0x3C, 4);
		if (lfanew < 0x40 || lfanew > 0x1000) return false;

		unsigned char nt[0x108]{};
		if (!read_with(cr3, base + lfanew, nt, sizeof(nt))) return false;
		std::uint32_t sig = 0;
		std::memcpy(&sig, nt, 4);
		if (sig != IMAGE_NT_SIGNATURE) return false;

		std::uint32_t exp_rva = 0, exp_size = 0;
		std::memcpy(&exp_rva, nt + 0x88, 4);
		std::memcpy(&exp_size, nt + 0x8C, 4);
		if (!exp_rva || exp_size < sizeof(IMAGE_EXPORT_DIRECTORY) || exp_size > 0x400000)
			return false;

		std::vector<unsigned char> exp(exp_size);
		if (!read_with(cr3, base + exp_rva, exp.data(), exp.size())) return false;
		const auto* ed = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(exp.data());
		if (!ed->NumberOfNames || ed->NumberOfNames > 0x20000 || !ed->AddressOfNames)
			return false;

		auto export_bytes = [&](std::uint32_t rva, std::size_t len, void* out) -> bool
		{
			if (rva >= exp_rva &&
			    static_cast<std::uint64_t>(rva) - exp_rva + len <= exp_size)
			{
				std::memcpy(out, exp.data() + (rva - exp_rva), len);
				return true;
			}
			return read_with(cr3, base + rva, out, len);
		};

		std::vector<std::uint32_t> names(ed->NumberOfNames);
		if (!export_bytes(ed->AddressOfNames, names.size() * 4, names.data())) return false;
		for (std::uint32_t i = 0; i < ed->NumberOfNames; ++i)
		{
			char name[64]{};
			if (!export_bytes(names[i], sizeof(name) - 1, name)) continue;
			if (std::strcmp(name, "PsInitialSystemProcess") == 0) return true;
		}
		return false;
	}

	bool find_nt_by_pagetables(std::uint64_t cr3, std::uint64_t& out_nt) const
	{
		if (!cr3 || !self_cr3_) return false;
		void* raw = VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
		if (!raw) return false;
		std::memset(raw, 0, 0x1000); // fault the page in before translating it
		const std::uint64_t stage_pa = self_cr3_
			? hv::translate(self_cr3_, reinterpret_cast<std::uintptr_t>(raw)) : 0;
		if (!stage_pa) { VirtualFree(raw, 0, MEM_RELEASE); return false; }

		auto rd_page = [&](std::uint64_t pa, std::uint64_t out[512]) -> bool
		{
			if (!hc::phys_copy(static_cast<std::uintptr_t>(pa),
			                   static_cast<std::uintptr_t>(stage_pa), 0x1000))
				return false;
			std::memcpy(out, raw, 0x1000);
			return true;
		};

		bool found = false;
		std::uint64_t pml4[512];
		if (rd_page(cr3 & 0x000FFFFFFFFFF000ull, pml4))
		{
			for (int pi = 0x100; pi < 0x200 && !found; ++pi)
			{
				if (!(pml4[pi] & 1)) continue;
				std::uint64_t pdpt[512];
				if (!rd_page(pml4[pi] & 0x000FFFFFFFFFF000ull, pdpt)) continue;
				for (int qi = 0; qi < 512 && !found; ++qi)
				{
					const std::uint64_t e1 = pdpt[qi];
					if (!(e1 & 1)) continue;
					const std::uint64_t va1 = 0xFFFF000000000000ull |
					                          (static_cast<std::uint64_t>(pi) << 39) |
					                          (static_cast<std::uint64_t>(qi) << 30);
					if (e1 & 0x80) // 1 GB page: probe the base only
					{
						if (looks_like_nt(cr3, va1)) { out_nt = va1; found = true; }
						continue;
					}
					std::uint64_t pd[512];
					if (!rd_page(e1 & 0x000FFFFFFFFFF000ull, pd)) continue;
					for (int di = 0; di < 512 && !found; ++di)
					{
						if (!(pd[di] & 1)) continue;
						const std::uint64_t va2 = va1 | (static_cast<std::uint64_t>(di) << 21);
						if (looks_like_nt(cr3, va2)) { out_nt = va2; found = true; }
					}
				}
			}
		}
		VirtualFree(raw, 0, MEM_RELEASE);
		return found;
	}

	// Only needed when our own CR3 is a KPTI user shadow without the kernel
	// half. Scan RAM for our own EPROCESS (ImageFileName + UniqueProcessId),
	// take DirectoryTableBase (EP+0x28), and accept it if ntoskrnl is mapped.
	bool find_kernel_cr3_by_physical_scan(std::uint64_t& out_nt)
	{
		using u64 = std::uint64_t;
		std::string own = own_image_name();
		// EPROCESS.ImageFileName is a fixed 15-byte field (no terminator when
		// the image name is exactly 15 chars, e.g. "sw3yx-cheat.exe").
		if (own.empty() || own.size() > 15) { add("ps_own", "bad"); return false; }
		auto lower_byte = [](unsigned char c) -> unsigned char {
			return (c >= 'A' && c <= 'Z') ? static_cast<unsigned char>(c + 32) : c;
		};
		for (char& c : own) c = static_cast<char>(lower_byte(static_cast<unsigned char>(c)));
		const std::size_t name_len = own.size();

		const auto runs = physical_runs();
		if (runs.empty()) { add("ps_runs", "missing"); return false; }
		u64 total_pages = 0, max_pa = 0;
		for (const phys_run& r : runs)
		{
			total_pages += r.page_count;
			const u64 end = (r.base_page + r.page_count) << 12;
			if (end > max_pa) max_pa = end;
		}

		void* ring = VirtualAlloc(nullptr, 3 * 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
		if (!ring) { add("ps_buf", "alloc"); return false; }
		std::memset(ring, 0, 3 * 0x1000);
		u64 ring_pa[3]{};
		for (int i = 0; i < 3; ++i)
		{
			ring_pa[i] = hv::translate(self_cr3_, reinterpret_cast<std::uintptr_t>(
				static_cast<unsigned char*>(ring) + i * 0x1000));
			if (!ring_pa[i]) { VirtualFree(ring, 0, MEM_RELEASE); add("ps_buf", "no pa"); return false; }
		}

		bool found = false;
		u64 page_idx = 0, name_hits = 0, pid_hits = 0;
		const DWORD self_pid = GetCurrentProcessId();
		std::string log;
		u64 cur_scan_idx = 0, cur_phys_page = 0, cur_run_base_page = 0;
		auto byte_at = [&](u64 abs_pa, unsigned char& out) -> bool
		{
			const u64 page = abs_pa >> 12;
			if (page > cur_phys_page) return false;
			const u64 delta = cur_phys_page - page;
			if (delta > 2 || delta > cur_scan_idx || page < cur_run_base_page) return false;
			const u64 idx_of_page = cur_scan_idx - delta;
			const std::size_t off_in_page = static_cast<std::size_t>(abs_pa & 0xFFF);
			out = static_cast<unsigned char*>(ring)[((idx_of_page % 3) * 0x1000) + off_in_page];
			return true;
		};
		auto rdq = [&](u64 abs, u64& out) -> bool
		{
			unsigned char b[8]{};
			for (std::size_t i = 0; i < 8; ++i)
				if (!byte_at(abs + i, b[i])) return false;
			std::memcpy(&out, b, 8);
			return true;
		};
		auto rdu32 = [&](u64 abs, std::uint32_t& out) -> bool
		{
			unsigned char b[4]{};
			for (std::size_t i = 0; i < 4; ++i)
				if (!byte_at(abs + i, b[i])) return false;
			std::memcpy(&out, b, 4);
			return true;
		};

		for (const phys_run& r : runs)
		{
			for (u64 p = 0; p < r.page_count && !found; ++p)
			{
				const u64 page_pa = (r.base_page + p) << 12;
				const std::size_t slot = static_cast<std::size_t>(page_idx % 3);
				unsigned char* page = static_cast<unsigned char*>(ring) + slot * 0x1000;
				++page_idx;
				cur_scan_idx = page_idx - 1;
				cur_phys_page = r.base_page + p;
				cur_run_base_page = r.base_page;
				if (!hc::phys_copy(static_cast<std::uintptr_t>(page_pa),
				                   static_cast<std::uintptr_t>(ring_pa[slot]), 0x1000))
					continue;

				for (std::size_t off = 0; off + name_len + 1 <= 0x1000; ++off)
				{
					if (static_cast<char>(lower_byte(static_cast<unsigned char>(page[off]))) != own[0])
						continue;
					bool match = true;
					for (std::size_t k = 1; k < name_len; ++k)
					{
						if (static_cast<char>(lower_byte(static_cast<unsigned char>(page[off + k]))) != own[k])
						{ match = false; break; }
					}
					if (!match) continue;
					if (name_len < 15 && page[off + name_len] != 0) continue;

					const u64 hit = page_pa + off;
					++name_hits;
					if (hit < 0x338) continue;
					std::uint32_t pid = 0;
					if (!rdu32(hit - 0x168, pid) || pid != self_pid) continue;
					++pid_hits;

					const u64 ep = hit - 0x338;
					u64 dtb = 0, udtb = 0;
					rdq(ep + 0x28, dtb);
					rdq(ep + 0x158, udtb);
					const u64 cands[2] = {
						dtb & 0x000FFFFFFFFFF000ull,
						udtb & 0x000FFFFFFFFFF000ull
					};
					for (u64 c : cands)
					{
						if (!c || c >= max_pa) continue;
						u64 nt = 0;
						if (find_nt_by_pagetables(c, nt))
						{
							kernel_cr3_ = c;
							out_nt = nt;
							found = true;
							add("ps_ep", hex(ep));
							add("ps_dtb", hex(dtb));
							add("ps_udtb", hex(udtb));
							break;
						}
					}
					if (found) break;
					if (log.size() < 260)
						log += hex(ep) + ":" + hex(dtb) + "/" + hex(udtb) + ";";
				}
			}
			if (found) break;
		}

		VirtualFree(ring, 0, MEM_RELEASE);
		add("ps_pages", std::to_string(page_idx) + "/" + std::to_string(total_pages));
		add("ps_hits", std::to_string(name_hits));
		add("ps_pid", std::to_string(pid_hits));
		if (!log.empty()) add("ps_log", log);
		return found;
	}


	template <typename T>
	T kread(std::uint64_t va) const
	{
		T value{};
		if (!kread(va, &value, sizeof(T))) return T{};
		return value;
	}

	static std::uint32_t find_pid(const wchar_t* name)
	{
		HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		if (snap == INVALID_HANDLE_VALUE) return 0;
		PROCESSENTRY32W entry{};
		entry.dwSize = sizeof(entry);
		std::uint32_t pid = 0;
		if (Process32FirstW(snap, &entry))
		{
			do
			{
				if (_wcsicmp(entry.szExeFile, name) == 0) { pid = entry.th32ProcessID; break; }
			} while (Process32NextW(snap, &entry));
		}
		CloseHandle(snap);
		return pid;
	}

	static void known_pids(std::vector<std::uint32_t>& out)
	{
		out.clear();
		HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		if (snap == INVALID_HANDLE_VALUE) return;
		PROCESSENTRY32W entry{};
		entry.dwSize = sizeof(entry);
		if (Process32FirstW(snap, &entry))
		{
			do { out.push_back(entry.th32ProcessID); } while (Process32NextW(snap, &entry));
		}
		CloseHandle(snap);
	}

	// ---- stage 1: ntoskrnl + PsInitialSystemProcess ----------------------
	bool resolve_kernel()
	{
		nt_base = 0;
		kernel_cr3_ = 0;

		// SIDT is emulated under UMIP (returns a dummy base), so discover
		// ntoskrnl by walking the kernel half of the page tables and matching
		// the PE export table instead. Usually our own CR3 has the kernel half
		// mapped; if KPTI left it out, recover the process's kernel CR3 via
		// the EPROCESS physical scan.
		std::uint64_t nt = 0;
		if (find_nt_by_pagetables(self_cr3_, nt))
		{
			kernel_cr3_ = self_cr3_;
			nt_base = nt;
			add("nt_src", "pagetables");
		}
		else if (find_kernel_cr3_by_physical_scan(nt))
		{
			nt_base = nt;
			add("nt_src", "phys_scan");
		}
		else
		{
			add("nt_base", "missing");
			return false;
		}
		add("nt_base", hex(nt_base));
		add("kernel_cr3", hex(kernel_cr3_));

		std::uint64_t export_va = 0;
		if (!find_export(nt_base, "PsInitialSystemProcess", export_va))
		{
			add("psisp", "no export");
			return false;
		}
		ps_initial_system = export_va;
		system_ep = kread<std::uint64_t>(ps_initial_system);
		if (!hv::is_kernel(system_ep))
		{
			add("system_ep", "unreadable");
			return false;
		}
		add("system_ep", hex(system_ep));
		return true;
	}

	bool find_export(std::uint64_t base, const char* wanted, std::uint64_t& out) const
	{
		IMAGE_DOS_HEADER dos{};
		if (!kread(base, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE) return false;
		IMAGE_NT_HEADERS64 nt{};
		if (!kread(base + dos.e_lfanew, &nt, sizeof(nt)) || nt.Signature != IMAGE_NT_SIGNATURE) return false;

		const auto& dir = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
		if (!dir.VirtualAddress || !dir.Size) return false;

		IMAGE_EXPORT_DIRECTORY exp{};
		if (!kread(base + dir.VirtualAddress, &exp, sizeof(exp))) return false;

		std::vector<std::uint32_t> names(exp.NumberOfNames);
		std::vector<std::uint32_t> funcs(exp.NumberOfFunctions);
		if (!kread(base + exp.AddressOfNames, names.data(), names.size() * 4)) return false;
		if (!kread(base + exp.AddressOfFunctions, funcs.data(), funcs.size() * 4)) return false;

		for (std::uint32_t i = 0; i < exp.NumberOfNames; ++i)
		{
			char name[64]{};
			if (!kread(base + names[i], name, sizeof(name) - 1)) continue;
			if (strcmp(name, wanted) != 0) continue;
			const std::uint16_t ordinal = kread<std::uint16_t>(base + exp.AddressOfNameOrdinals + i * 2);
			if (ordinal >= exp.NumberOfFunctions) return false;
			out = base + funcs[ordinal];
			return true;
		}
		return false;
	}

	// ---- stage 2: EPROCESS field offsets, solved not hardcoded -----------
	bool resolve_layout()
	{
		unsigned char page[0x800]{};
		if (!kread(system_ep, page, sizeof(page))) { add("ep_page", "unreadable"); return false; }

		// ImageFileName of the System process is exactly "System" + NUL.
		for (std::uint32_t i = 0x100; i + 7 < sizeof(page); ++i)
		{
			if (std::memcmp(page + i, "System", 6) == 0 && page[i + 6] == 0)
			{
				layout.name = i;
				break;
			}
		}
		if (!layout.name) { add("name_off", "missing"); return false; }

		std::vector<std::uint32_t> pids;
		known_pids(pids);

		// UniqueProcessId candidates: the System EPROCESS holds pid 4.
		std::vector<std::uint32_t> pid_offsets;
		for (std::uint32_t off = 0x100; off + 4 < sizeof(page); off += 8)
		{
			std::uint32_t v = 0;
			std::memcpy(&v, page + off, 4);
			if (v == 4) pid_offsets.push_back(off);
		}
		if (pid_offsets.empty()) { add("pid_off", "missing"); return false; }

		// ActiveProcessLinks: each candidate is walked eight nodes deep and every
		// node's pid has to exist in the OS process list. Cheap and final.
		for (std::uint32_t links = 0x100; links + 8 < sizeof(page) && !layout.links; links += 8)
		{
			for (std::uint32_t pid_off : pid_offsets)
			{
				std::uint64_t node = system_ep;
				bool ok = true;
				int count = 0;
				for (; count < 8; ++count)
				{
					const std::uint64_t next = kread<std::uint64_t>(node + links);
					if (!hv::is_kernel(next) || next == node) { ok = false; break; }
					node = next - links;
					if (!hv::is_kernel(node)) { ok = false; break; }
					const std::uint32_t pid = kread<std::uint32_t>(node + pid_off);
					if (std::find(pids.begin(), pids.end(), pid) == pids.end()) { ok = false; break; }
				}
				if (!ok || count < 8) continue;
				layout.links = links;
				layout.pid = pid_off;
				break;
			}
		}
		if (!layout.links) { add("links_off", "missing"); return false; }
		add("links_off", hex(layout.links));
		add("pid_off", hex(layout.pid));
		add("name_off", hex(layout.name));

		// DirectoryTableBase: a page aligned physical value that actually
		// translates the kernel we already resolved. That oracle is decisive.
		for (std::uint32_t off = 0; off + 8 <= 0x200; off += 8)
		{
			const std::uint64_t cand = kread<std::uint64_t>(system_ep + off);
			if (!cand || (cand & 0xFFF) || cand > 0x000FFFFFFFFFF000ull) continue;
			if (!hv::translate(cand, nt_base)) continue;
			layout.dtb = off;
			break;
		}
		if (!layout.dtb) { add("dtb_off", "missing"); return false; }
		add("dtb_off", hex(layout.dtb));
		return true;
	}

	// ---- stage 3: find the game EPROCESS --------------------------------
	std::uint64_t find_ep(const wchar_t* name) const
	{
		char want[16]{};
		WideCharToMultiByte(CP_ACP, 0, name, -1, want, sizeof(want), nullptr, nullptr);

		std::uint64_t node = system_ep;
		for (int i = 0; i < 4096; ++i)
		{
			const std::uint64_t next = kread<std::uint64_t>(node + layout.links);
			if (!hv::is_kernel(next)) return 0;
			const std::uint64_t ep = next - layout.links;
			if (!hv::is_kernel(ep)) return 0;
			char image[16]{};
			if (!kread(ep + layout.name, image, sizeof(image))) return 0;
			if (_stricmp(image, want) == 0) return ep;
			if (ep == system_ep) break;
			node = ep;
		}
		return 0;
	}

	// ---- stage 4: PEB, then the module list ------------------------------
	bool resolve_peb()
	{
		unsigned char page[0x700]{};
		if (!kread(target_ep, page, sizeof(page))) return false;

		for (std::uint32_t off = 0x100; off + 8 < sizeof(page); off += 8)
		{
			std::uint64_t cand = 0;
			std::memcpy(&cand, page + off, 8);
			if (!hv::is_user(cand)) continue;
			if (!hv::translate(cr3, cand)) continue;

			std::uint64_t image_base = 0;
			if (!header(cand + 0x10, &image_base, 8) || !hv::is_user(image_base)) continue;

			IMAGE_DOS_HEADER dos{};
			if (!header(image_base, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE) continue;
			IMAGE_NT_HEADERS64 nt{};
			if (!header(image_base + dos.e_lfanew, &nt, sizeof(nt)) || nt.Signature != IMAGE_NT_SIGNATURE) continue;

			peb = cand;
			base_address = image_base;
			return true;
		}
		add("peb", "missing");
		return false;
	}

	bool walk_modules()
	{
		modules.clear();
		std::uint64_t ldr = 0;
		if (!header(peb + 0x18, &ldr, 8) || !hv::is_user(ldr)) { add("ldr", "missing"); return false; }

		std::uint64_t head = 0;
		if (!header(ldr + 0x10, &head, 8) || !hv::is_user(head)) { add("ldr_list", "missing"); return false; }

		std::uint64_t node = head;
		for (int i = 0; i < 512; ++i)
		{
			std::uint64_t flink = 0, dll_base = 0, name_buf = 0;
			if (!header(node, &flink, 8) || !header(node + 0x30, &dll_base, 8)) break;

			std::uint16_t name_len = 0;
			if (header(node + 0x58, &name_len, 2) && header(node + 0x60, &name_buf, 8) &&
			    hv::is_user(name_buf) && name_len >= 4 && name_len < 520)
			{
				std::wstring name(name_len / 2, L'\0');
				if (header(name_buf, name.data(), name_len))
				{
					modules[lower(name.c_str())] = dll_base;
				}
			}

			if (!hv::is_user(flink) || flink == head) break;
			node = flink;
		}

		add("modules", std::to_string(modules.size()));
		return !modules.empty();
	}
};
