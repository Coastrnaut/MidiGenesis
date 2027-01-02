// Platform seam, Windows implementation (MG-986). Compiled only when WIN32 (src/CMakeLists.txt). Each function keeps
// the behaviour of the inline Windows code it replaces (campaign.cpp, tools/ledger/process.cpp, mg_job_run).
#include "midigenesis/core/platform.h"
#include "midigenesis/core/checked_replace.h"
#include "midigenesis/core/fs.h"

#include <atomic>
#include <chrono>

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

namespace {
// MG-4721 FR-015: the entries directly in `folder`, or false when one is not a regular file or the folder cannot be read.
bool regularFilesIn(const std::filesystem::path& folder, std::vector<std::filesystem::path>& files, std::string& reason) {
    std::error_code ec;
    std::filesystem::directory_iterator it(folder, ec);
    for (; !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
        std::error_code sec;
        const auto st = std::filesystem::symlink_status(it->path(), sec);
        if (sec || !std::filesystem::is_regular_file(st)) {
            reason = "it holds '" + mg::pathToUtf8(it->path().filename()) + "', which is not a plain file";
            return false;
        }
        files.push_back(it->path());
    }
    if (ec) {
        reason = "it cannot be read: " + ec.message();
        return false;
    }
    std::sort(files.begin(), files.end());
    return true;
}
std::vector<std::string> fileNames(const std::vector<std::filesystem::path>& files) {
    std::vector<std::string> names;
    for (const auto& f : files) names.push_back(mg::pathToUtf8(f.filename()));
    return names;
}
}  // namespace

// MG-4721 FR-015 (research R11): every file is opened for deletion and marked before any is removed; any failure clears the
// marks, so nothing is removed. Closing the handles removes the marked files; then the folder.
FolderRemoval removeFolderWhole(const std::filesystem::path& given) {
    // Mac run at 723199c306 (FR-012): a trailing separator is cut first, so "link/" is refused like "link" and never followed.
    std::filesystem::path folder = given;
    while (!folder.has_filename() && folder.has_relative_path() && folder.parent_path() != folder) folder = folder.parent_path();
    FolderRemoval r;
    // Outside reading finding 2 (FR-012): a folder that is itself a link or junction is never followed. The folder is held
    // open without share-delete while its files are checked and marked, so it cannot be renamed or swapped meanwhile.
    std::error_code sec;
    if (isLinkOrReparsePoint(std::filesystem::symlink_status(folder, sec)) || sec) {
        r.reason = sec ? "it cannot be read: " + sec.message() : "it is a link or junction, which is never followed";
        return r;
    }
    HANDLE dir = ::CreateFileW(folder.c_str(), FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                               FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (dir == INVALID_HANDLE_VALUE) {
        r.reason = "it cannot be opened: " + std::system_category().message(static_cast<int>(::GetLastError()));
        return r;
    }
    FILE_ATTRIBUTE_TAG_INFO tag{};
    if (!::GetFileInformationByHandleEx(dir, FileAttributeTagInfo, &tag, sizeof tag) ||
        ((tag.FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && (tag.ReparseTag == IO_REPARSE_TAG_MOUNT_POINT || tag.ReparseTag == IO_REPARSE_TAG_SYMLINK))) {
        ::CloseHandle(dir);
        r.reason = "it is a link or junction, which is never followed";
        return r;
    }
    struct Held {
        HANDLE& h;
        ~Held() {
            if (h != INVALID_HANDLE_VALUE) ::CloseHandle(h);
        }
    } held{dir};
    std::vector<std::filesystem::path> files;
    if (!regularFilesIn(folder, files, r.reason)) {
        r.kept = fileNames(files);
        return r;
    }
    std::vector<HANDLE> marked;
    bool failed = false;
    for (const auto& f : files) {
        HANDLE h = ::CreateFileW(f.c_str(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                 FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            r.reason = "'" + mg::pathToUtf8(f.filename()) + "' cannot be opened for removal: " +
                       std::system_category().message(static_cast<int>(::GetLastError()));
            failed = true;
            break;
        }
        FILE_DISPOSITION_INFO mark{};
        mark.DeleteFile = TRUE;
        if (!::SetFileInformationByHandle(h, FileDispositionInfo, &mark, sizeof mark)) {
            r.reason = "'" + mg::pathToUtf8(f.filename()) + "' cannot be marked for removal: " +
                       std::system_category().message(static_cast<int>(::GetLastError()));
            ::CloseHandle(h);
            failed = true;
            break;
        }
        marked.push_back(h);
    }
    if (failed) {
        for (HANDLE h : marked) {
            FILE_DISPOSITION_INFO unmark{};
            unmark.DeleteFile = FALSE;
            ::SetFileInformationByHandle(h, FileDispositionInfo, &unmark, sizeof unmark);
            ::CloseHandle(h);
        }
        r.kept = fileNames(files);
        return r;
    }
    for (HANDLE h : marked) ::CloseHandle(h);
    ::CloseHandle(dir);  // RemoveDirectoryW needs it closed; a link put there now is only unlinked, never followed
    dir = INVALID_HANDLE_VALUE;
    // A file another program had open with share-delete goes only when that program closes it: name what is still there.
    for (const auto& f : files) {
        std::error_code ec;
        (std::filesystem::symlink_status(f, ec).type() == std::filesystem::file_type::not_found ? r.removed : r.kept)
            .push_back(mg::pathToUtf8(f.filename()));
    }
    if (::RemoveDirectoryW(folder.c_str())) r.folderGone = true;
    else if (r.reason.empty()) r.reason = std::system_category().message(static_cast<int>(::GetLastError()));
    return r;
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

namespace {
// Takes the named mutex, or waits for it at most `ms`. Null: not taken; `createFailed` says whether it could be made.
HANDLE takeMutex(const std::string& name, DWORD ms, bool& createFailed) {
    // Moved from tests/tools/real_validation.cpp (SpendLock, RingRunLock): a Local\ named mutex; an abandoned mutex
    // (its holder died) counts as acquired.
    HANDLE h = ::CreateMutexW(nullptr, FALSE, widen("Local\\" + name).c_str());
    createFailed = h == nullptr;
    if (!h) return nullptr;
    const DWORD w = ::WaitForSingleObject(h, ms);
    if (w == WAIT_OBJECT_0 || w == WAIT_ABANDONED) return h;
    ::CloseHandle(h);
    return nullptr;
}
}  // namespace

bool NamedProcessLock::acquire(bool wait) {
    if (!impl_->mutex) impl_->mutex = takeMutex(name_, wait ? INFINITE : 0, createFailed_);
    return held();
}

bool NamedProcessLock::acquireWithin(std::chrono::milliseconds limit) {
    constexpr long long kMost = 0x7FFFFFFF;  // INFINITE is above it
    const long long ms = std::clamp<long long>(limit.count(), 0, kMost);
    if (!impl_->mutex) impl_->mutex = takeMutex(name_, static_cast<DWORD>(ms), createFailed_);
    return held();
}

bool NamedProcessLock::held() const {
    return impl_->mutex != nullptr;
}

// ---- atomic save (MG-1025) ---------------------------------------------------------------------------------------
namespace detail {

unsigned long currentProcessId() { return static_cast<unsigned long>(GetCurrentProcessId()); }

// MG-4970: the computer's full DNS name, "" when it cannot be read.
std::string computerName() {
    wchar_t buf[512];
    DWORD n = 512;
    if (!GetComputerNameExW(ComputerNamePhysicalDnsFullyQualified, buf, &n) || n == 0) return {};
    return narrow(std::wstring_view(buf, n));
}

// MG-4970: the id that Windows gave this installation, "" when it cannot be read.
std::string installationId() {
    wchar_t buf[128];
    DWORD bytes = sizeof buf;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Cryptography", L"MachineGuid", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr,
                     buf, &bytes) != ERROR_SUCCESS)
        return {};
    return narrow(std::wstring_view(buf));
}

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

int appendFileDurably(const std::filesystem::path& path, std::string_view bytes, AppendFault failAt, bool flush, std::string& sys, AppendReport& report) {
    DWORD err = 0;
    const auto lastError = [&sys, &err]() {
        err = GetLastError();
        sys = std::system_category().message(static_cast<int>(err));
    };
    const auto full = [&err]() { return err == ERROR_DISK_FULL || err == ERROR_HANDLE_DISK_FULL; };
    if (failAt == AppendFault::Open) return 1;
    // A durable append writes through the cache (FILE_FLAG_WRITE_THROUGH: WriteFile returns once the bytes and the
    // file size are on the device), cheaper than FlushFileBuffers on the whole file (MG-1079 amendment 003, SC-007).
    // MG-4774: append access only (no FILE_WRITE_DATA), so the file system places each write at the end the file has then.
    // With GENERIC_WRITE and a seek, two programs could look up the same end and the second wrote over the first one's line.
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA | SYNCHRONIZE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL | (flush ? FILE_FLAG_WRITE_THROUGH : 0), nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        lastError();
        return 1;
    }
    report.created = GetLastError() != ERROR_ALREADY_EXISTS;  // OPEN_ALWAYS says so when the file was there
    if (failAt == AppendFault::DiskFull || failAt == AppendFault::Write) {
        CloseHandle(h);
        return failAt == AppendFault::DiskFull ? 4 : 2;
    }
    const std::size_t limit = failAt == AppendFault::ShortWrite ? bytes.size() / 2 : bytes.size();
    std::size_t done = 0;
    while (done < limit) {
        const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(limit - done, std::size_t(1) << 30));
        DWORD written = 0;
        if (!WriteFile(h, bytes.data() + done, chunk, &written, nullptr) || written == 0) {
            lastError();
            CloseHandle(h);
            return full() ? 4 : 2;
        }
        done += written;
        report.written = done;
    }
    if (failAt == AppendFault::ShortWrite) {
        FlushFileBuffers(h);
        CloseHandle(h);
        return 2;
    }
    if (failAt == AppendFault::Flush) {  // test fault: the bytes are written, the flush is reported failed
        CloseHandle(h);
        return 3;
    }
    if (!CloseHandle(h)) {
        lastError();
        return 3;
    }
    return 0;
}

int flushFileDurably(const std::filesystem::path& path, std::string& sys) {
    const auto lastError = [&sys]() { sys = std::system_category().message(static_cast<int>(GetLastError())); };
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        lastError();
        return 3;
    }
    if (!FlushFileBuffers(h)) {
        lastError();
        CloseHandle(h);
        return 3;
    }
    if (!CloseHandle(h)) {
        lastError();
        return 3;
    }
    return 0;
}

int flushNaming(const std::filesystem::path& target, std::string& sys) { return flushFileDurably(target, sys) == 0 ? 0 : 2; }

enum class Standing { Missing, Refused, Free, Held };  // as in platform.cpp
Standing standingOf(const std::filesystem::path& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) return Standing::Missing;
    const bool folder = attributes & FILE_ATTRIBUTE_DIRECTORY;
    if (!folder && (attributes & FILE_ATTRIBUTE_READONLY)) return Standing::Refused;
    const HANDLE h = CreateFileW(path.c_str(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                 folder ? FILE_FLAG_BACKUP_SEMANTICS : FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_SHARING_VIOLATION ? Standing::Held : Standing::Refused;
    // A holder that shares everything looks like this, too. So does a folder with a file in it that somebody opened only for its
    // attributes, or with a folder that somebody has open: neither shows when the files are looked at.
    CloseHandle(h);
    return Standing::Held;
}

namespace {
bool explainedByHold(DWORD error) { return error == ERROR_ACCESS_DENIED || error == ERROR_SHARING_VIOLATION; }
std::string reasonFor(DWORD error, const std::filesystem::path& file) {
    return explainedByHold(error) && !heldFile(file).empty() ? std::string(kHeldText)
                                                             : std::system_category().message(static_cast<int>(error));
}
}  // namespace

// MG-5245: the same atomic step again while the old or the new file is held. The old file is never removed first.
int replaceDurably(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys) {
    const DWORD attributes = GetFileAttributesW(target.c_str());
    const bool folder = attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
    DWORD error = 0;
    (void)tryWhileHeld({tmp, target}, [&] {
        error = MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : GetLastError();
        return folder || !explainedByHold(error);
    });
    if (error == 0) return 0;
    sys = folder ? std::system_category().message(static_cast<int>(error)) : reasonFor(error, heldFile(tmp).empty() ? target : tmp);
    return 1;
}

// MG-4859: asks with every sharing right, so that a song that another window of this program has open is not in the way.
FileState fileStateNow(const std::filesystem::path& path, bool forWriting) {
    const HANDLE h = CreateFileW(path.c_str(), forWriting ? GENERIC_READ | GENERIC_WRITE : GENERIC_READ,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD error = h == INVALID_HANDLE_VALUE ? GetLastError() : 0;
    if (h != INVALID_HANDLE_VALUE) {
        char byte = 0;
        DWORD got = 0;
        if (!ReadFile(h, &byte, 1, &got, nullptr)) error = GetLastError();
        CloseHandle(h);
    }
    switch (error) {
        case ERROR_SHARING_VIOLATION:
        case ERROR_LOCK_VIOLATION:
        case 391:  // ERROR_CLOUD_FILE_IN_USE
            return FileState::Held;
        // ERROR_CLOUD_FILE_...: PROVIDER_NOT_RUNNING, NETWORK_UNAVAILABLE, UNSUCCESSFUL, REQUEST_ABORTED, REQUEST_CANCELED,
        // PROVIDER_TERMINATED, REQUEST_TIMEOUT, HYDRATION_NOT_AVAILABLE.
        case 362: case 388: case 389: case 393: case 398: case 404: case 426: case 523:
            return FileState::OnlineOnly;
        default:
            return FileState::Unknown;
    }
}

int renameExclusive(const std::filesystem::path& tmp, const std::filesystem::path& target, std::string& sys) {
    if (MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH)) return 0;  // without REPLACE_EXISTING
    const DWORD e = GetLastError();
    if (e == ERROR_ALREADY_EXISTS || e == ERROR_FILE_EXISTS) return 1;
    sys = std::system_category().message(static_cast<int>(e));
    return e == ERROR_NOT_SUPPORTED || e == ERROR_INVALID_FUNCTION ? 2 : 3;
}

std::shared_ptr<void> holdWithoutWriters(const std::filesystem::path& path, std::string& sys) {
    // MG-4880: read access, read sharing only: no program can open it for writing (or remove it) while this lives
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        sys = std::system_category().message(static_cast<int>(GetLastError()));
        return nullptr;
    }
    return std::shared_ptr<void>(h, [](void* x) { CloseHandle(static_cast<HANDLE>(x)); });
}

}  // namespace detail

std::filesystem::path heldFile(const std::filesystem::path& fileOrFolder) {
    // Opened without sharing: that fails while anybody else has the file open.
    const auto inUse = [](const std::filesystem::path& file) {
        const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_SHARING_VIOLATION;
        CloseHandle(h);
        return false;
    };
    std::error_code ec;
    if (!std::filesystem::is_directory(fileOrFolder, ec)) return inUse(fileOrFolder) ? fileOrFolder : std::filesystem::path();
    for (std::filesystem::recursive_directory_iterator it(fileOrFolder, ec), end; !ec && it != end; it.increment(ec))
        if (std::error_code none; !it->is_directory(none) && inUse(it->path())) return it->path();
    return {};
}

Status checkedReplace(const std::filesystem::path& tmp, const std::filesystem::path& target,
                      const std::function<void()>& check) {
    std::string sys;
    if (detail::flushFileDurably(tmp, sys) != 0) return Status::fail("io.flush", sys);
    // Keep an in-place writer out while we read and hash the old bytes. Windows
    // needs the destination closed for replacement, even with delete sharing.
    {
        struct Target {
            HANDLE handle;
            ~Target() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
        };
        Target held{INVALID_HANDLE_VALUE};
        DWORD error = 0;
        (void)tryWhileHeld({target}, [&] {
            held.handle = CreateFileW(target.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                      nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            error = held.handle == INVALID_HANDLE_VALUE ? GetLastError() : 0;
            return !detail::explainedByHold(error);
        });
        if (error != 0 && error != ERROR_FILE_NOT_FOUND) return Status::fail("io.rename", detail::reasonFor(error, target));
        if (check) check();
    }
    if (detail::replaceDurably(tmp, target, sys) != 0) return Status::fail("io.rename", sys);
    return okStatus();
}

Status checkReplaceable(const std::filesystem::path& target) {
    const DWORD attributes = GetFileAttributesW(target.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) return okStatus();  // no such file
    if (attributes & FILE_ATTRIBUTE_DIRECTORY) return Status::fail("io.rename", "it is a folder");
    if (attributes & FILE_ATTRIBUTE_READONLY) return Status::fail("io.rename", "it is read-only");
    DWORD error = 0;  // the replacing rename needs the right to delete
    (void)tryWhileHeld({target}, [&] {
        const HANDLE h = CreateFileW(target.c_str(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                     FILE_ATTRIBUTE_NORMAL, nullptr);
        error = h == INVALID_HANDLE_VALUE ? GetLastError() : 0;
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        return !detail::explainedByHold(error);
    });
    return error == 0 || error == ERROR_FILE_NOT_FOUND ? okStatus() : Status::fail("io.rename", detail::reasonFor(error, target));
}

// ---- bounded child run (MG-1027) -----------------------------------------------------------------------------------
namespace {

constexpr std::size_t kRunBlock = 64 * 1024;
constexpr DWORD kLoaderFailureA = 0xC0000142u;
constexpr DWORD kLoaderFailureB = 0xC000012Du;

// Quoting by the C runtime's command-line rules (CommandLineToArgvW).
void appendArgument(std::wstring& cmd, const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        cmd += arg;
        return;
    }
    cmd.push_back(L'"');
    for (std::size_t i = 0;; ++i) {
        std::size_t backslashes = 0;
        while (i < arg.size() && arg[i] == L'\\') {
            ++i;
            ++backslashes;
        }
        if (i == arg.size()) {
            cmd.append(backslashes * 2, L'\\');
            break;
        }
        cmd.append(arg[i] == L'"' ? backslashes * 2 + 1 : backslashes, L'\\');
        cmd.push_back(arg[i]);
    }
    cmd.push_back(L'"');
}

std::wstring upperAscii(std::wstring s) {
    for (auto& c : s)
        if (c >= L'a' && c <= L'z') c = static_cast<wchar_t>(c - L'a' + L'A');
    return s;
}

// The inherited environment with `extra` entries added; a same-name entry (case-insensitive) is replaced.
std::wstring boundedEnvironment(const std::vector<std::pair<std::string, std::string>>& extra) {
    std::vector<std::wstring> entries;
    if (wchar_t* base = GetEnvironmentStringsW()) {
        for (const wchar_t* p = base; *p != L'\0';) {
            std::wstring e(p);
            p += e.size() + 1;
            entries.push_back(std::move(e));
        }
        FreeEnvironmentStringsW(base);
    }
    for (const auto& [k, v] : extra) {
        const std::wstring key = upperAscii(widen(k)) + L"=";
        std::vector<std::wstring> kept;
        for (auto& e : entries)
            if (upperAscii(e.substr(0, key.size())) != key) kept.push_back(std::move(e));
        kept.push_back(widen(k) + L"=" + widen(v));
        entries.swap(kept);
    }
    std::wstring block;
    for (const auto& e : entries) {
        block += e;
        block.push_back(L'\0');
    }
    block.push_back(L'\0');
    return block;
}

// Reads one pipe to its end in fixed blocks, keeping at most `limit` bytes.
struct BoundedReader {
    HANDLE pipe = nullptr;
    std::size_t limit = 0;
    std::string kept;
    bool discarded = false;
    std::atomic<bool> done{false};

    void run() {
        std::string block(kRunBlock, '\0');
        for (;;) {
            DWORD got = 0;
            if (!ReadFile(pipe, block.data(), static_cast<DWORD>(block.size()), &got, nullptr) || got == 0) break;
            const std::size_t room = limit > kept.size() ? limit - kept.size() : 0;
            const std::size_t take = std::min<std::size_t>(room, got);
            kept.append(block.data(), take);
            if (take < got) discarded = true;
        }
        done = true;
    }
};

std::string systemMessage(DWORD code) {
    return std::system_category().message(static_cast<int>(code));
}

std::string secondsText(double s) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", s);
    return buf;
}

std::string hexCode(DWORD code) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08lX", static_cast<unsigned long>(code));
    return buf;
}

}  // namespace

BoundedResult runBounded(const std::string& program, const std::vector<std::string>& args,
                         const BoundedOptions& options) {
    BoundedResult r;
    if (options.stdinText && options.stdinFile) {
        r.message = "cannot start " + program + ": both a standard input text and a standard input file were given";
        return r;
    }
    SECURITY_ATTRIBUTES sa{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE outR = nullptr, outW = nullptr, errR = nullptr, errW = nullptr, inR = nullptr, inW = nullptr;
    auto closeAll = [&] {
        for (HANDLE* h : {&outR, &outW, &errR, &errW, &inR, &inW})
            if (*h && *h != INVALID_HANDLE_VALUE) {
                CloseHandle(*h);
                *h = nullptr;
            }
    };
    if (!CreatePipe(&outR, &outW, &sa, 0) || !CreatePipe(&errR, &errW, &sa, 0)) {
        r.message = "cannot start " + program + ": cannot create pipes (" + systemMessage(GetLastError()) + ")";
        closeAll();
        return r;
    }
    if (options.stdinFile) {
        inR = CreateFileW(options.stdinFile->wstring().c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                          OPEN_EXISTING, 0, nullptr);
        if (inR == INVALID_HANDLE_VALUE) {
            inR = nullptr;
            r.message = "cannot open the stdin file";
            closeAll();
            return r;
        }
    } else if (!CreatePipe(&inR, &inW, &sa, 0)) {
        r.message = "cannot start " + program + ": cannot create pipes (" + systemMessage(GetLastError()) + ")";
        closeAll();
        return r;
    }
    SetHandleInformation(outR, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(errR, HANDLE_FLAG_INHERIT, 0);
    if (inW) SetHandleInformation(inW, HANDLE_FLAG_INHERIT, 0);

    // Only this child's three handles are inherited, so concurrent runs never keep each other's pipes open.
    HANDLE inherit[3] = {inR, outW, errW};
    SIZE_T attrSize = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attrSize);
    std::vector<unsigned char> attrBuf(attrSize);
    auto* attrs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attrBuf.data());
    const bool haveList = InitializeProcThreadAttributeList(attrs, 1, 0, &attrSize) &&
                          UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit, sizeof inherit,
                                                    nullptr, nullptr);
    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = inR;
    si.StartupInfo.hStdOutput = outW;
    si.StartupInfo.hStdError = errW;
    if (haveList) si.lpAttributeList = attrs;

    std::wstring cmd;
    appendArgument(cmd, widen(program));
    for (const auto& a : args) {
        cmd.push_back(L' ');
        appendArgument(cmd, widen(a));
    }
    std::wstring env = boundedEnvironment(options.env);
    const std::wstring cwd = options.cwd ? options.cwd->wstring() : std::wstring();
    PROCESS_INFORMATION pi{};
    const DWORD flags = CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | (haveList ? EXTENDED_STARTUPINFO_PRESENT : 0);
    const BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE, flags, env.data(),
                                   cwd.empty() ? nullptr : cwd.c_str(), &si.StartupInfo, &pi);
    const DWORD startError = GetLastError();
    if (haveList) DeleteProcThreadAttributeList(attrs);
    CloseHandle(inR);
    inR = nullptr;
    CloseHandle(outW);
    outW = nullptr;
    CloseHandle(errW);
    errW = nullptr;
    if (!ok) {
        r.message = "cannot start " + program + " (error " + std::to_string(startError) + ")";
        closeAll();
        return r;
    }
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof limits) ||
            !AssignProcessToJobObject(job, pi.hProcess)) {
            CloseHandle(job);
            job = nullptr;
        }
    }
    const auto stopTree = [&] {
        if (job) TerminateJobObject(job, 1);
        else TerminateProcess(pi.hProcess, 1);
    };

    BoundedReader outReader, errReader;
    outReader.pipe = outR;
    outReader.limit = options.maxOut;
    errReader.pipe = errR;
    errReader.limit = options.maxErr;
    std::thread outThread, errThread, inThread;
    try {
        outThread = std::thread([&] { outReader.run(); });
        errThread = std::thread([&] { errReader.run(); });
        if (inW) {
            const std::string text = options.stdinText.value_or(std::string());
            HANDLE w = inW;
            inW = nullptr;
            inThread = std::thread([w, text] {
                std::size_t done = 0;
                while (done < text.size()) {
                    const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(text.size() - done, kRunBlock));
                    DWORD wrote = 0;
                    if (!WriteFile(w, text.data() + done, chunk, &wrote, nullptr)) break;
                    done += wrote;
                }
                CloseHandle(w);
            });
        }
    } catch (...) {  // a thread could not be started: end the tree, the pipes then end the started readers
        ResumeThread(pi.hThread);
        stopTree();
        WaitForSingleObject(pi.hProcess, INFINITE);
        if (outThread.joinable()) outThread.join();
        if (errThread.joinable()) errThread.join();
        if (inThread.joinable()) inThread.join();
        if (job) CloseHandle(job);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        closeAll();
        r.message = "cannot start " + program + ": cannot start a reader thread";
        return r;
    }
    if (options.onStarted) {
        FILETIME created{}, exited{}, kernel{}, user{};
        const std::string start =
            GetProcessTimes(pi.hProcess, &created, &exited, &kernel, &user) ? std::to_string(fileTime(created)) : std::string();
        options.onStarted(static_cast<long long>(pi.dwProcessId), start);
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);

    const double limitS = options.timeoutSeconds < 0 ? 0.0 : options.timeoutSeconds;
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::milliseconds(static_cast<long long>(limitS * 1000.0));
    auto remainingMs = [&]() -> DWORD {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        if (left.count() <= 0) return 0;
        return static_cast<DWORD>(std::min<long long>(left.count(), 0x7FFFFFFF));
    };
    bool timedOut = WaitForSingleObject(pi.hProcess, remainingMs()) != WAIT_OBJECT_0;
    if (!timedOut) {
        // The child exited; its readers end when no other process holds the pipes. Wait for them up to the deadline.
        while (!(outReader.done && errReader.done)) {
            if (remainingMs() == 0) break;
            Sleep(10);
        }
    }
    // Every process left in the tree is stopped now: on timeout the child itself, after an exit the leftovers.
    stopTree();
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    // Without a job a leftover outside the tree may still hold a pipe: cancel the blocked reads after a grace period.
    for (int i = 0; i < 500 && !(outReader.done && errReader.done); ++i) Sleep(10);
    if (!outReader.done) CancelSynchronousIo(outThread.native_handle());
    if (!errReader.done) CancelSynchronousIo(errThread.native_handle());
    outThread.join();
    errThread.join();
    if (inThread.joinable()) inThread.join();
    if (job) CloseHandle(job);
    CloseHandle(pi.hProcess);
    closeAll();

    r.out = std::move(outReader.kept);
    r.err = std::move(errReader.kept);
    r.truncated = outReader.discarded || errReader.discarded;
    if (timedOut) {
        r.kind = RunKind::Timeout;
        r.message = program + " did not finish within " + secondsText(limitS) + " seconds; its process tree was stopped";
        return r;
    }
    r.exitCode = static_cast<int>(code);
    if ((code == kLoaderFailureA || code == kLoaderFailureB) && r.out.empty() && r.err.empty()) {
        r.kind = RunKind::StartFailed;
        r.message = "cannot start " + program + ": the system ended it at start with " + hexCode(code) + " and no output";
        return r;
    }
    if (r.truncated) {
        r.kind = RunKind::OutputCap;
        r.message = program + " wrote more than the output limit; the excess was discarded";
        return r;
    }
    r.kind = RunKind::Exited;
    return r;
}

// MG-1151: own-PID process control (contracts/ne6-restart.md of MG-1151).
std::optional<std::string> processStartTime(long long pid) {
    if (pid <= 0) return std::nullopt;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if (!h) return std::nullopt;
    std::optional<std::string> out;
    DWORD code = 0;
    FILETIME created{}, exited{}, kernel{}, user{};
    if (GetExitCodeProcess(h, &code) && code == STILL_ACTIVE && GetProcessTimes(h, &created, &exited, &kernel, &user))
        out = std::to_string(fileTime(created));
    CloseHandle(h);
    return out;
}

bool processKnownGone(long long pid) {
    if (pid <= 0 || pid > static_cast<long long>(MAXDWORD)) return false;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if (!h) return GetLastError() == ERROR_INVALID_PARAMETER;
    DWORD code = 0;
    const bool gone = GetExitCodeProcess(h, &code) && code != STILL_ACTIVE;
    CloseHandle(h);
    return gone;
}

StopOutcome stopRecordedProcess(long long pid, const std::string& startTime) {
    if (pid <= 0) return StopOutcome::not_alive;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE | SYNCHRONIZE, FALSE, static_cast<DWORD>(pid));
    if (!h) return processStartTime(pid) ? StopOutcome::failed : StopOutcome::not_alive;
    DWORD code = 0;
    FILETIME created{}, exited{}, kernel{}, user{};
    StopOutcome result = StopOutcome::failed;
    if (!GetExitCodeProcess(h, &code) || code != STILL_ACTIVE) {
        result = StopOutcome::not_alive;
    } else if (GetProcessTimes(h, &created, &exited, &kernel, &user)) {
        // The same handle is compared and terminated, so the PID cannot be reused between the two steps.
        if (std::to_string(fileTime(created)) != startTime) result = StopOutcome::pid_reused;
        else if (TerminateProcess(h, 1)) {
            WaitForSingleObject(h, 5000);
            result = StopOutcome::stopped;
        }
    }
    CloseHandle(h);
    return result;
}

// MG-4848: the console calls this in a thread of its own. After the closing of the window the program is ended as soon as this
// returns, so it waits until the work has recorded what happened.
static BOOL WINAPI onConsoleEvent(DWORD event) {
    const bool closing = event == CTRL_CLOSE_EVENT || event == CTRL_LOGOFF_EVENT || event == CTRL_SHUTDOWN_EVENT;
    StopKey::pressed(closing ? StopKey::Press::Close : event == CTRL_BREAK_EVENT ? StopKey::Press::End : StopKey::Press::Key);
    for (int i = 0; closing && i < 80 && StopKey::endNow(); ++i) Sleep(50);
    return TRUE;
}

void StopKey::listen(bool on) {
    if (on) SetConsoleCtrlHandler(nullptr, FALSE);  // a caller that ignores Ctrl+C passes that on
    SetConsoleCtrlHandler(onConsoleEvent, on ? TRUE : FALSE);
}

void StopKey::say(const char* text, std::size_t size) {
    DWORD written = 0;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, static_cast<DWORD>(size), &written, nullptr);
}

void StopKey::quitLater() {
    std::thread([] {
        std::this_thread::sleep_for(std::chrono::seconds(8));
        timeIsUp();
    }).detach();
}

void StopKey::quit() {
    TerminateProcess(GetCurrentProcess(), 5);  // the job objects of the started programs close with it (MG-3668)
    std::abort();                              // not reached
}

}  // namespace mg::platform
