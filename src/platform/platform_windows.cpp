// Platform seam, Windows implementation (MG-986). Compiled only when WIN32 (src/CMakeLists.txt). Each function keeps
// the behaviour of the inline Windows code it replaces (campaign.cpp, tools/ledger/process.cpp, mg_job_run).
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <system_error>
#include <thread>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// After windows.h: GetProcessMemoryInfo resolves to K32GetProcessMemoryInfo in kernel32 (PSAPI_VERSION 2), Toolhelp32
// is kernel32 too, so mg_platform still links kernel32 only (chore C47a).
#include <intrin.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <winver.h>

namespace mg::platform {

namespace {

constexpr UINT kErrorModeFlags = SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX;

// UTF-8 with lone surrogates encoded as 3-byte sequences (WTF-8) -> UTF-16. Invalid bytes become U+FFFD.
std::wstring widen(std::string_view s) {
    std::wstring w;
    w.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        char32_t cp = 0xFFFD;
        size_t n = 1;
        if (c < 0x80) {
            cp = c;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
            cp = (static_cast<char32_t>(c & 0x1F) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3F);
            n = 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) {
            cp = (static_cast<char32_t>(c & 0x0F) << 12) | (static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6) |
                 (static_cast<unsigned char>(s[i + 2]) & 0x3F);
            n = 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < s.size()) {
            cp = (static_cast<char32_t>(c & 0x07) << 18) | (static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F) << 12) |
                 (static_cast<char32_t>(static_cast<unsigned char>(s[i + 2]) & 0x3F) << 6) | (static_cast<unsigned char>(s[i + 3]) & 0x3F);
            n = 4;
        }
        i += n;
        if (cp >= 0x10000) {
            cp -= 0x10000;
            w.push_back(static_cast<wchar_t>(0xD800 + (cp >> 10)));
            w.push_back(static_cast<wchar_t>(0xDC00 + (cp & 0x3FF)));
        } else {
            w.push_back(static_cast<wchar_t>(cp));
        }
    }
    return w;
}

// UTF-16 -> UTF-8 (lone surrogates as WTF-8 3-byte sequences).
std::string narrow(std::wstring_view w) {
    std::string out;
    out.reserve(w.size());
    for (size_t i = 0; i < w.size(); ++i) {
        char32_t cp = static_cast<char32_t>(w[i]);
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < w.size() && w[i + 1] >= 0xDC00 && w[i + 1] <= 0xDFFF) {
            cp = 0x10000 + ((cp - 0xD800) << 10) + (static_cast<char32_t>(w[i + 1]) - 0xDC00);
            ++i;
        }
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

}  // namespace

std::optional<std::string> getEnv(std::string_view name) {
    wchar_t* buf = nullptr;
    size_t len = 0;
    if (_wdupenv_s(&buf, &len, widen(name).c_str()) != 0 || buf == nullptr) {
        std::free(buf);
        return std::nullopt;
    }
    std::string v = narrow(buf);
    std::free(buf);
    return v;
}

bool setEnv(std::string_view name, std::string_view value) {
    return _wputenv_s(widen(name).c_str(), widen(value).c_str()) == 0;
}

bool unsetEnv(std::string_view name) {
    return _wputenv_s(widen(name).c_str(), L"") == 0;
}

void suppressErrorDialogs() {
    SetErrorMode(kErrorModeFlags);
}

std::string mathRuntime() {
    for (const wchar_t* name : {L"ucrtbase.dll", L"ucrtbased.dll"}) {
        const HMODULE module = GetModuleHandleW(name);
        if (!module) continue;
        const std::string label = name[7] == L'd' ? "ucrtbased" : "ucrtbase";
        // The version resource of the loaded module itself. GetFileVersionInfoW is not used: for a process without a
        // Windows 10 compatibility manifest it reports system DLLs as 6.2 (the version lie), while Python reports the
        // real file version, and the pins compare the two strings.
        const HRSRC res = FindResourceW(module, MAKEINTRESOURCEW(VS_VERSION_INFO), MAKEINTRESOURCEW(16) /* RT_VERSION */);
        const HGLOBAL loaded = res ? LoadResource(module, res) : nullptr;
        const auto* bytes = loaded ? static_cast<const unsigned char*>(LockResource(loaded)) : nullptr;
        const DWORD size = res ? SizeofResource(module, res) : 0;
        const VS_FIXEDFILEINFO* info = nullptr;
        for (DWORD at = 0; bytes && at + sizeof(VS_FIXEDFILEINFO) <= size; at += 4) {
            DWORD signature = 0;
            std::memcpy(&signature, bytes + at, sizeof signature);
            if (signature == 0xFEEF04BDu) {
                info = reinterpret_cast<const VS_FIXEDFILEINFO*>(bytes + at);
                break;
            }
        }
        if (!info) return label + " unknown";
        return label + " " + std::to_string(HIWORD(info->dwFileVersionMS)) + "." + std::to_string(LOWORD(info->dwFileVersionMS)) + "." +
               std::to_string(HIWORD(info->dwFileVersionLS)) + "." + std::to_string(LOWORD(info->dwFileVersionLS));
    }
    return "ucrtbase unknown";
}

bool errorDialogsSuppressed() {
    return (GetErrorMode() & kErrorModeFlags) == kErrorModeFlags;
}

std::tm utcCalendar(std::time_t t) {
    std::tm tm{};
    gmtime_s(&tm, &t);
    return tm;
}

// Moved from src/cli_ws/ws_cli.cpp isLinkOrJunction (chore C45); file_type::junction is an MSVC extension.
bool isLinkOrReparsePoint(const std::filesystem::file_status& status) {
    return std::filesystem::is_symlink(status) || status.type() == std::filesystem::file_type::junction;
}

std::filesystem::path noFollowTempDirectory(std::error_code& ec) { return std::filesystem::temp_directory_path(ec); }

CpuTimes processCpuTimes() {
    CpuTimes t;
    FILETIME created, exited, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
        auto toSec = [](const FILETIME& f) {
            return static_cast<double>((static_cast<std::uint64_t>(f.dwHighDateTime) << 32) | f.dwLowDateTime) * 1e-7;
        };
        t.userSeconds = toSec(user);
        t.kernelSeconds = toSec(kernel);
        t.source = "GetProcessTimes";
        return t;
    }
    t.source = "GetProcessTimes failed";
    return t;
}

std::optional<std::string> quoteArgument(std::string_view a) {
    // Inside double quotes the shell keeps & | < > ^ literally; % and " cannot be protected (MG-837 plan K1).
    std::string q = "\"";
    size_t bs = 0;
    for (char c : a) {
        if (c == '\0' || c == '\r' || c == '\n' || c == '"' || c == '%') return std::nullopt;
        if (c == '\\') {
            ++bs;
            continue;
        }
        q.append(bs, '\\');
        bs = 0;
        q.push_back(c);
    }
    q.append(bs * 2, '\\');  // backslashes before the closing quote are doubled (C runtime argument rules)
    q.push_back('"');
    return q;
}

PipeResult runShellPipe(const std::string& commandLine) {
    PipeResult res;
    std::FILE* p = _wpopen(widen("\"" + commandLine + "\"").c_str(), L"rb");
    if (!p) return res;
    char buf[65536];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) res.out.append(buf, n);
    res.exitCode = _pclose(p);
    return res;
}

// ---- process end and measurements (chore C47a): the bodies are the inline Windows code of the test tools, moved ----

[[noreturn]] void terminateNow(int code) {
    // Was TerminateProcess(GetCurrentProcess(), code) at each call site (fault children, powerloss child, kill census,
    // task harness, real_validation). TerminateProcess on the current process does not return.
    ::TerminateProcess(::GetCurrentProcess(), static_cast<UINT>(code));
    ::ExitProcess(static_cast<UINT>(code));
}

namespace {
std::uint64_t fileTime(const FILETIME& f) { return (std::uint64_t(f.dwHighDateTime) << 32) | f.dwLowDateTime; }
}  // namespace

std::optional<double> hostCpuLoad(std::chrono::milliseconds window) {
    // Moved from the benches' cpuLoad(): kernel time includes idle time (S751).
    FILETIME i0, k0, u0, i1, k1, u1;
    if (!::GetSystemTimes(&i0, &k0, &u0)) return std::nullopt;
    std::this_thread::sleep_for(window);
    if (!::GetSystemTimes(&i1, &k1, &u1)) return std::nullopt;
    const double idle = double(fileTime(i1) - fileTime(i0));
    const double total = double(fileTime(k1) - fileTime(k0)) + double(fileTime(u1) - fileTime(u0));
    if (!(total > 0)) return std::nullopt;
    return std::clamp(1.0 - idle / total, 0.0, 1.0);
}

ProcessMemory processMemory() {
    // Moved from the benches: PROCESS_MEMORY_COUNTERS_EX of the current process (K32GetProcessMemoryInfo, kernel32).
    ProcessMemory m;
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb = sizeof(pmc);
    if (!::GetProcessMemoryInfo(::GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
        m.source = "GetProcessMemoryInfo failed";
        return m;
    }
    m.privateBytes = static_cast<std::int64_t>(pmc.PrivateUsage);
    m.workingSet = static_cast<std::int64_t>(pmc.WorkingSetSize);
    m.peakWorkingSet = static_cast<std::int64_t>(pmc.PeakWorkingSetSize);
    m.peakPrivateBytes = static_cast<std::int64_t>(pmc.PeakPagefileUsage);
    m.source = "GetProcessMemoryInfo";
    m.ok = true;
    return m;
}

std::optional<std::int64_t> physicalMemoryBytes() {
    // Moved from the benches' metadata (GlobalMemoryStatusEx ullTotalPhys).
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (!::GlobalMemoryStatusEx(&mem)) return std::nullopt;
    return static_cast<std::int64_t>(mem.ullTotalPhys);
}

std::vector<std::filesystem::path> restoreSqliteSidecarWriteAccess(const std::filesystem::path& /*database*/) {
    return {};  // chore F6-3: Windows SQLite does not copy the read-only attribute to its -wal/-shm files
}

bool runWithStack(std::size_t /*stackBytes*/, void (*fn)(void*), void* context) {
    // Chore F6-1: the MSVC regex engine bounds its own work (kRegexBoundsItsComplexity), so no larger stack is needed.
    fn(context);
    return true;
}

std::optional<std::string> cpuBrand() {
    // Moved from frame_budget_bench.cpp cpuName().
    int regs[4] = {};
    char brand[49] = {};
    __cpuid(regs, int(0x80000000));
    if (unsigned(regs[0]) < 0x80000004u) return std::nullopt;
    for (int i = 0; i < 3; ++i) {
        __cpuid(regs, int(0x80000002 + i));
        std::memcpy(brand + 16 * i, regs, 16);
    }
    std::string s = brand;
    s.erase(0, s.find_first_not_of(' '));
    s.erase(s.find_last_not_of(' ') + 1);
    return s;
}

std::vector<std::string> otherProcessExeNames() {
    // Moved from tests/tools/task_harness/main.cpp otherBenchmarks(): a Toolhelp32 snapshot of every process.
    std::vector<std::string> names;
    HANDLE snap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return names;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    const DWORD self = ::GetCurrentProcessId();
    for (BOOL more = ::Process32FirstW(snap, &pe); more; more = ::Process32NextW(snap, &pe)) {
        if (pe.th32ProcessID == self) continue;
        std::wstring exe(pe.szExeFile);
        for (wchar_t& c : exe) c = static_cast<wchar_t>(std::towlower(c));
        names.push_back(narrow(exe));
    }
    ::CloseHandle(snap);
    return names;
}

struct NamedProcessLock::Impl {
    HANDLE mutex = nullptr;
};

NamedProcessLock::NamedProcessLock(std::string name) : name_(std::move(name)), impl_(std::make_unique<Impl>()) {}

NamedProcessLock::~NamedProcessLock() {
    if (impl_->mutex) {
        ::ReleaseMutex(impl_->mutex);
        ::CloseHandle(impl_->mutex);
    }
}

bool NamedProcessLock::acquire(bool wait) {
    // Moved from tests/tools/real_validation.cpp (SpendLock, RingRunLock): a Local\ named mutex; an abandoned mutex
    // (its holder died) counts as acquired.
    if (impl_->mutex) return true;
    HANDLE h = ::CreateMutexW(nullptr, FALSE, widen("Local\\" + name_).c_str());
    if (!h) return false;
    const DWORD w = ::WaitForSingleObject(h, wait ? INFINITE : 0);
    if (w == WAIT_OBJECT_0 || w == WAIT_ABANDONED) {
        impl_->mutex = h;
        return true;
    }
    ::CloseHandle(h);
    return false;
}

bool NamedProcessLock::held() const {
    return impl_->mutex != nullptr;
}

// ---- atomic save (MG-1025) ---------------------------------------------------------------------------------------
namespace detail {

unsigned long currentProcessId() { return static_cast<unsigned long>(GetCurrentProcessId()); }

int writeNewFileDurably(const std::filesystem::path& tmp, std::string_view bytes, SaveStep failAt, std::string& sys) {
    const auto lastError = [&sys]() { sys = std::system_category().message(static_cast<int>(GetLastError())); };
    if (failAt == SaveStep::Create) return 1;
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        lastError();
        return 1;
    }
    std::size_t done = 0;
    while (done < bytes.size()) {
        const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(bytes.size() - done, std::size_t(1) << 30));
        DWORD written = 0;
        if (failAt == SaveStep::Write || !WriteFile(h, bytes.data() + done, chunk, &written, nullptr) || written == 0) {
            if (failAt != SaveStep::Write) lastError();
            CloseHandle(h);
            return 2;
        }
        done += written;
    }
    if (failAt == SaveStep::Write) {  // zero-byte content: the fault still fires
        CloseHandle(h);
        return 2;
    }
    if (failAt == SaveStep::Flush || !FlushFileBuffers(h)) {
        if (failAt != SaveStep::Flush) lastError();
        CloseHandle(h);
        return 3;
    }
    if (!CloseHandle(h)) {
        lastError();
        return 3;
    }
    return 0;
}

int replaceDurably(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys) {
    if (!MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        sys = std::system_category().message(static_cast<int>(GetLastError()));
        return 1;
    }
    return 0;
}

}  // namespace detail

}  // namespace mg::platform
