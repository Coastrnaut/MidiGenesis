// Tree-owning command runner of the platform seam, Windows part (MG-987; moved verbatim from tools/job_run/main.cpp,
// chores C6 and C23, see that file's header for the reasons). The command runs, suspended until assigned, in a new
// kill-on-close job object; a console control event ends the whole job; when the command ends, every process left in
// the job is ended except the shared compiler servers (sccache.exe, mspdbsrv.exe) and console hosts (conhost.exe); the
// shared sccache server is pre-started outside the job. The command line is the raw text after this program's name.
//
// Private desktop (chore C26, 2026-12-07): the job tree starts on a private, non-interactive window station and desktop
// with its own desktop heap (MG_JOB_RUN_DESKTOP_HEAP_KB, default 8192 KB), so a parallel test run never draws on the
// interactive desktop's heap. It does not hide error windows (see "No error windows"). user32 and advapi32 are loaded at
// run time, so the runner's static imports stay kernel32 only. A runner already on such a station (a nested mg_job_run) reuses it. When the station or desktop cannot be made,
// or MG_JOB_RUN_DESKTOP=0, the tree runs on the current desktop as before and one line on stderr gives the reason.
//
// Full speed (2026-12-21): while nobody used the screen, Windows ran builds and tests almost only on the slow cores. A
// process can ask not to be slowed (SetProcessInformation, ProcessPowerThrottling), but its children do not inherit that.
// The job therefore reports each new process on a completion port and the runner asks for each one. The compilers of the
// shared sccache server are started outside the job, so one keeper process does the same for that server. No system
// setting changes. MG_JOB_RUN_FULL_SPEED=0 turns both off.
//
// No error windows (2026-12-26): a program that cannot start (0xC0000142) makes Windows show an "Application Error"
// window on the person's screen unless the program's error mode blocks it; the private desktop does not. The runner's own
// mode reaches ctest, but ctest starts every test with the default mode (0), so tests had no protection. The runner
// therefore sets the blocking mode on each new process the job reports, before that process has loaded its libraries.
#include "midigenesis/core/platform.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>

namespace {

HANDLE g_job = nullptr;
constexpr UINT kStoppedExit = 130;  // the tree was ended by a console control event

// The text after argv[0] in the raw command line. argv[0] follows its own rule: quoted up to the next quote, or up to
// the first space or tab, with no backslash escapes.
std::wstring commandTail(const wchar_t* line) {
    const wchar_t* p = line;
    if (*p == L'"') {
        ++p;
        while (*p && *p != L'"') ++p;
        if (*p == L'"') ++p;
    } else {
        while (*p && *p != L' ' && *p != L'\t') ++p;
    }
    while (*p == L' ' || *p == L'\t') ++p;
    return p;
}

int fail(const char* what) {
    std::fprintf(stderr, "mg_job_run: %s failed (Windows error %lu)\n", what, GetLastError());
    return 125;
}

BOOL WINAPI onControl(DWORD) {
    if (g_job) TerminateJobObject(g_job, kStoppedExit);
    return TRUE;  // the runner itself stays to report the command's exit code
}

// The file name of a process image, lower case ("" when it cannot be read).
std::wstring imageName(HANDLE process) {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = static_cast<DWORD>(sizeof buf / sizeof buf[0]);
    if (!QueryFullProcessImageNameW(process, 0, buf, &n)) return L"";
    std::wstring s(buf, n);
    const auto slash = s.find_last_of(L"\\/");
    if (slash != std::wstring::npos) s.erase(0, slash + 1);
    for (auto& c : s) c = static_cast<wchar_t>(std::towlower(c));
    return s;
}

// Starts the shared sccache server outside the job (see the header); silent and best effort, bounded to 30 s.
void startSharedServer() {
    wchar_t value[16];
    if (GetEnvironmentVariableW(L"MG_JOB_RUN_SCCACHE", value, 16) == 1 && value[0] == L'0') return;
    if (GetEnvironmentVariableW(L"SCCACHE_DIR", nullptr, 0) == 0) return;
    wchar_t exe[MAX_PATH * 2];
    if (SearchPathW(nullptr, L"sccache.exe", nullptr, static_cast<DWORD>(sizeof exe / sizeof exe[0]), exe, nullptr) == 0) return;
    std::wstring line = L"\"" + std::wstring(exe) + L"\" --start-server";
    // The child copies this environment at creation; the runner's own value is restored right after.
    wchar_t old[64];
    const DWORD had = GetEnvironmentVariableW(L"SCCACHE_IDLE_TIMEOUT", old, 64);
    SetEnvironmentVariableW(L"SCCACHE_IDLE_TIMEOUT", L"0");
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_BREAKAWAY_FROM_JOB, nullptr,
                             nullptr, &si, &pi);
    if (!ok && GetLastError() == ERROR_ACCESS_DENIED)  // a job above that does not allow breakaway
        ok = CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    const DWORD err = ok ? 0 : GetLastError();
    if (had > 0 && had < 64)
        SetEnvironmentVariableW(L"SCCACHE_IDLE_TIMEOUT", old);
    else
        SetEnvironmentVariableW(L"SCCACHE_IDLE_TIMEOUT", nullptr);
    if (!ok) {
        std::fprintf(stderr, "mg_job_run: could not start the shared sccache server (Windows error %lu)\n", err);
        return;
    }
    CloseHandle(pi.hThread);
    if (WaitForSingleObject(pi.hProcess, 30000) == WAIT_TIMEOUT)
        std::fprintf(stderr, "mg_job_run: sccache --start-server did not finish in 30 s; continuing\n");
    CloseHandle(pi.hProcess);
}

// No error windows (see the header): gives a process the error mode SetErrorMode(0x8003) would give it. Windows has no
// documented call for another process, so this uses the one SetErrorMode itself uses; its lowest bit is stored inverted.
void blockErrorWindows(HANDLE process) {
    using SetFn = LONG(WINAPI*)(HANDLE, int, PVOID, ULONG);
    static const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    static const SetFn set = ntdll ? reinterpret_cast<SetFn>(reinterpret_cast<void*>(GetProcAddress(ntdll, "NtSetInformationProcess"))) : nullptr;
    ULONG mode = (SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX) ^ SEM_FAILCRITICALERRORS;
    if (set) set(process, 12 /* ProcessDefaultHardErrorMode */, &mode, sizeof mode);
}

bool fullSpeedWanted() {
    wchar_t value[8];
    return !(GetEnvironmentVariableW(L"MG_JOB_RUN_FULL_SPEED", value, 8) == 1 && value[0] == L'0');
}

// One new process of the job: no error windows and, when wanted, full speed (see the header): asks Windows for no power
// throttling. Best effort: a process that has already ended is skipped.
void setUpProcess(DWORD pid, bool fullSpeed) {
    HANDLE p = OpenProcess(PROCESS_SET_INFORMATION, FALSE, pid);
    if (!p) return;
    blockErrorWindows(p);
    if (!fullSpeed) {
        CloseHandle(p);
        return;
    }
    PROCESS_POWER_THROTTLING_STATE state{};
    state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;  // StateMask stays 0: this process is never slowed
    SetProcessInformation(p, ProcessPowerThrottling, &state, sizeof state);
    CloseHandle(p);
}

// The system reports every process that joins the job (also through nested jobs) on the returned port. nullptr: failed.
HANDLE watchJob(HANDLE job) {
    HANDLE port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 1);
    if (!port) return nullptr;
    JOBOBJECT_ASSOCIATE_COMPLETION_PORT link{};
    link.CompletionKey = job;
    link.CompletionPort = port;
    if (SetInformationJobObject(job, JobObjectAssociateCompletionPortInformation, &link, sizeof link)) return port;
    const DWORD error = GetLastError();
    CloseHandle(port);
    SetLastError(error);
    return nullptr;
}

constexpr DWORD kStopWatching = 0xFFFFFFFFu;  // posted by the runner; no job message has this number

DWORD WINAPI newProcessLoop(LPVOID port) {
    const bool fullSpeed = fullSpeedWanted();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);  // ahead of the process it was told about
    for (;;) {
        DWORD message = 0;
        ULONG_PTR key = 0;
        LPOVERLAPPED detail = nullptr;
        if (!GetQueuedCompletionStatus(port, &message, &key, &detail, INFINITE) || message == kStopWatching) return 0;
        if (message == JOB_OBJECT_MSG_NEW_PROCESS) setUpProcess(static_cast<DWORD>(reinterpret_cast<ULONG_PTR>(detail)), fullSpeed);
    }
}

// The process that listens on 127.0.0.1:<port> (0: none). iphlpapi is loaded at run time, as user32 is.
DWORD listenerOf(unsigned port) {
    struct Row {  // MIB_TCPROW_OWNER_PID
        DWORD state, localAddress, localPort, remoteAddress, remotePort, pid;
    };
    using TableFn = DWORD(WINAPI*)(PVOID, PDWORD, BOOL, ULONG, int, ULONG);
    HMODULE lib = LoadLibraryW(L"iphlpapi.dll");
    if (!lib) return 0;
    const auto table = reinterpret_cast<TableFn>(reinterpret_cast<void*>(GetProcAddress(lib, "GetExtendedTcpTable")));
    DWORD pid = 0;
    std::vector<DWORD> buf(4096);
    for (int tries = 0; table && tries < 4; ++tries) {
        DWORD bytes = static_cast<DWORD>(buf.size() * sizeof(DWORD));
        const DWORD rc = table(buf.data(), &bytes, FALSE, 2 /* AF_INET */, 3 /* TCP_TABLE_OWNER_PID_LISTENER */, 0);
        if (rc == ERROR_INSUFFICIENT_BUFFER) {
            buf.resize(bytes / sizeof(DWORD) + 1024);
            continue;
        }
        if (rc != NO_ERROR) break;
        const Row* rows = reinterpret_cast<const Row*>(buf.data() + 1);  // buf[0] is the row count
        for (DWORD i = 0; i < buf[0] && pid == 0; ++i) {
            const unsigned local = ((rows[i].localPort & 0xFFu) << 8) | ((rows[i].localPort >> 8) & 0xFFu);  // network order
            if (local == port) pid = rows[i].pid;
        }
        break;
    }
    FreeLibrary(lib);
    return pid;
}

std::wstring keeperName(DWORD server) { return L"Local\\MgJobRunFullSpeed-" + std::to_wstring(server); }

// The keeper (`mg_job_run --keep-server-fast <pid>`, started by keepServerFast): the shared sccache server runs outside
// every runner's job, so the compilers it starts are not seen there. The keeper puts the running server into a job of
// its own, with no limit on it (ending the keeper never ends the server), and ends when the server ends.
int keepServer(DWORD server) {
    HANDLE once = CreateMutexW(nullptr, FALSE, keeperName(server).c_str());
    if (!once) return fail("CreateMutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    HANDLE process = OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, server);
    if (!process) return fail("OpenProcess (sccache server)");
    if (imageName(process) != L"sccache.exe") return 0;  // the number belongs to another program by now
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    HANDLE port = job ? watchJob(job) : nullptr;
    if (!port) return fail("watching the sccache server's job");
    if (!AssignProcessToJobObject(job, process)) return fail("AssignProcessToJobObject (sccache server)");
    HANDLE loop = CreateThread(nullptr, 0, newProcessLoop, port, 0, nullptr);
    if (!loop) return fail("CreateThread");
    WaitForSingleObject(process, INFINITE);
    return 0;
}

// Starts the keeper of the shared sccache server unless it already runs. It runs from a copy beside this program
// (job-run-server.exe), so a later update of this program never finds it in use, and in that folder, so it never holds a
// worktree. An older copy that is still running is kept until its server ends.
void keepServerFast() {
    wchar_t value[16];
    if (GetEnvironmentVariableW(L"MG_JOB_RUN_SCCACHE", value, 16) == 1 && value[0] == L'0') return;
    if (GetEnvironmentVariableW(L"SCCACHE_DIR", nullptr, 0) == 0) return;
    unsigned long port = 4226;  // sccache's default
    const DWORD n = GetEnvironmentVariableW(L"SCCACHE_SERVER_PORT", value, 16);
    if (n > 0 && n < 16) port = std::wcstoul(value, nullptr, 10);
    const DWORD server = port > 0 && port <= 65535 ? listenerOf(static_cast<unsigned>(port)) : 0;
    if (server == 0) return;
    if (HANDLE running = OpenMutexW(SYNCHRONIZE, FALSE, keeperName(server).c_str())) {
        CloseHandle(running);
        return;
    }
    wchar_t self[MAX_PATH * 2];
    const DWORD chars = static_cast<DWORD>(sizeof self / sizeof self[0]);
    const DWORD length = GetModuleFileNameW(nullptr, self, chars);
    if (length == 0 || length >= chars) return;
    std::wstring folder(self, length);
    folder.erase(folder.find_last_of(L"\\/"));
    const std::wstring copy = folder + L"\\job-run-server.exe";
    if (!CopyFileW(self, copy.c_str(), FALSE) && GetFileAttributesW(copy.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::fprintf(stderr, "mg_job_run: could not copy the server keeper (Windows error %lu); compilers may run slowed\n", GetLastError());
        return;
    }
    std::wstring line = L"\"" + copy + L"\" --keep-server-fast " + std::to_wstring(server);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_BREAKAWAY_FROM_JOB, nullptr,
                             folder.c_str(), &si, &pi);
    if (!ok && GetLastError() == ERROR_ACCESS_DENIED)  // a job above that does not allow breakaway
        ok = CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, folder.c_str(), &si, &pi);
    if (!ok) {
        std::fprintf(stderr, "mg_job_run: could not start the server keeper (Windows error %lu); compilers may run slowed\n", GetLastError());
        return;
    }
    CloseHandle(pi.hThread);
    DWORD code = 0;  // a keeper that works is still running after this wait
    if (WaitForSingleObject(pi.hProcess, 500) == WAIT_OBJECT_0 && GetExitCodeProcess(pi.hProcess, &code) && code != 0)
        std::fprintf(stderr, "mg_job_run: the server keeper ended at once (exit %lu); compilers may run slowed\n", code);
    CloseHandle(pi.hProcess);
}

// Ends every process left in the job except the shared compiler servers and console hosts; returns how many were ended.
int endLeftovers(HANDLE job) {
    std::vector<unsigned char> buf(sizeof(JOBOBJECT_BASIC_PROCESS_ID_LIST) + 1024 * sizeof(ULONG_PTR));
    auto* list = reinterpret_cast<JOBOBJECT_BASIC_PROCESS_ID_LIST*>(buf.data());
    if (!QueryInformationJobObject(job, JobObjectBasicProcessIdList, list, static_cast<DWORD>(buf.size()), nullptr))
        return 0;
    int ended = 0;
    for (DWORD i = 0; i < list->NumberOfProcessIdsInList; ++i) {
        const DWORD pid = static_cast<DWORD>(list->ProcessIdList[i]);
        HANDLE p = OpenProcess(PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!p) continue;
        const std::wstring name = imageName(p);
        const bool keep = name == L"sccache.exe" || name == L"mspdbsrv.exe" || name == L"conhost.exe";
        if (!keep && TerminateProcess(p, kStoppedExit)) {
            std::fprintf(stderr, "mg_job_run: ended leftover process %lu (%ls)\n", pid, name.c_str());
            ++ended;
        }
        CloseHandle(p);
    }
    return ended;
}

// The private window station and desktop of chore C26 (see the header). All entry points come from user32/advapi32 at
// run time; any missing piece is a fallback, never an error.
class PrivateDesktop {
public:
    ~PrivateDesktop() { close(); }

    // Prepares the station and desktop; returns the STARTUPINFO lpDesktop text ("" = inherit the current one).
    std::wstring prepare() {
        wchar_t flag[8];
        if (GetEnvironmentVariableW(L"MG_JOB_RUN_DESKTOP", flag, 8) == 1 && flag[0] == L'0')
            return fallback("turned off by MG_JOB_RUN_DESKTOP=0", 0);
        user32_ = LoadLibraryW(L"user32.dll");
        advapi_ = LoadLibraryW(L"advapi32.dll");
        if (!user32_ || !advapi_) return fallback("loading user32/advapi32", GetLastError());
        if (!bind()) return fallback("finding the window station functions", GetLastError());
        if (!visible(getProcessWinsta_())) return L"";  // already on a non-interactive station (nested runner): inherit
        std::wstring sddl;
        if (!stationSddl(sddl)) return fallback("reading the user SID", GetLastError());
        PSECURITY_DESCRIPTOR sd = nullptr;
        if (!toSd_(sddl.c_str(), 1 /* SDDL_REVISION_1 */, &sd, nullptr))
            return fallback("building the security descriptor", GetLastError());
        SECURITY_ATTRIBUTES sa{sizeof sa, sd, FALSE};
        // No name: the system creates (or opens) this logon session's own non-interactive station; a named station
        // needs rights an ordinary user may lack (ERROR_ACCESS_DENIED seen on Windows 11). Each runner gets its own
        // desktop, so each tree still has its own desktop heap.
        station_ = createWinsta_(nullptr, 0, kGenericAll, &sa);
        if (!station_) {
            const DWORD e = GetLastError();
            LocalFree(sd);
            return fallback("CreateWindowStation", e);
        }
        HWINSTA old = getProcessWinsta_();
        if (!setProcessWinsta_(station_)) {
            const DWORD e = GetLastError();
            LocalFree(sd);
            return fallback("SetProcessWindowStation", e);
        }
        const std::wstring desk = std::wstring(kPrefix) + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
        desktop_ = createDesktopEx_(desk.c_str(), nullptr, nullptr, 0, kGenericAll, &sa, heapKb(), nullptr);
        const DWORD e = GetLastError();
        setProcessWinsta_(old);
        LocalFree(sd);
        if (!desktop_) return fallback("CreateDesktopEx", e);
        const std::wstring station = objectName(station_);
        if (station.empty()) return fallback("reading the window station name", GetLastError());
        return station + L"\\" + desk;
    }

    // Closes the handles; processes still attached keep the objects alive until they end.
    void close() {
        if (desktop_ && closeDesktop_) closeDesktop_(desktop_);
        if (station_ && closeWinsta_) closeWinsta_(station_);
        desktop_ = nullptr;
        station_ = nullptr;
    }

private:
    static constexpr const wchar_t* kPrefix = L"MgJobRun-";
    static constexpr ACCESS_MASK kGenericAll = GENERIC_ALL;

    using CreateWinstaFn = HWINSTA(WINAPI*)(LPCWSTR, DWORD, ACCESS_MASK, LPSECURITY_ATTRIBUTES);
    using GetWinstaFn = HWINSTA(WINAPI*)();
    using SetWinstaFn = BOOL(WINAPI*)(HWINSTA);
    using CloseWinstaFn = BOOL(WINAPI*)(HWINSTA);
    using CreateDesktopExFn = HDESK(WINAPI*)(LPCWSTR, LPCWSTR, void*, DWORD, ACCESS_MASK, LPSECURITY_ATTRIBUTES, ULONG, PVOID);
    using CloseDesktopFn = BOOL(WINAPI*)(HDESK);
    using GetObjInfoFn = BOOL(WINAPI*)(HANDLE, int, PVOID, DWORD, LPDWORD);
    using ToSdFn = BOOL(WINAPI*)(LPCWSTR, DWORD, PSECURITY_DESCRIPTOR*, PULONG);
    using SidToStringFn = BOOL(WINAPI*)(PSID, LPWSTR*);
    using OpenTokenFn = BOOL(WINAPI*)(HANDLE, DWORD, PHANDLE);
    using TokenInfoFn = BOOL(WINAPI*)(HANDLE, TOKEN_INFORMATION_CLASS, LPVOID, DWORD, PDWORD);

    template <class F>
    bool load(HMODULE m, const char* name, F& out) {
        out = reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name)));
        return out != nullptr;
    }

    bool bind() {
        return load(user32_, "CreateWindowStationW", createWinsta_) && load(user32_, "GetProcessWindowStation", getProcessWinsta_) &&
               load(user32_, "SetProcessWindowStation", setProcessWinsta_) && load(user32_, "CloseWindowStation", closeWinsta_) &&
               load(user32_, "CreateDesktopExW", createDesktopEx_) && load(user32_, "CloseDesktop", closeDesktop_) &&
               load(user32_, "GetUserObjectInformationW", objInfo_) &&
               load(advapi_, "ConvertStringSecurityDescriptorToSecurityDescriptorW", toSd_) &&
               load(advapi_, "ConvertSidToStringSidW", sidToString_) && load(advapi_, "OpenProcessToken", openToken_) &&
               load(advapi_, "GetTokenInformation", tokenInfo_);
    }

    bool visible(HANDLE station) {
        USEROBJECTFLAGS flags{};
        DWORD needed = 0;
        return station && objInfo_(station, 1 /* UOI_FLAGS */, &flags, sizeof flags, &needed) && (flags.dwFlags & WSF_VISIBLE);
    }

    std::wstring objectName(HANDLE h) {
        wchar_t buf[256] = {};
        DWORD needed = 0;
        if (!h || !objInfo_(h, 2 /* UOI_NAME */, buf, sizeof buf - sizeof buf[0], &needed)) return L"";
        return buf;
    }

    // Full access for SYSTEM, this user and ALL APPLICATION PACKAGES (the AppContainer sandbox of MG-096 attaches to the
    // station like any child), with a low mandatory label so a low-integrity child can open them too.
    bool stationSddl(std::wstring& out) {
        HANDLE token = nullptr;
        if (!openToken_(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
        unsigned char buf[512];
        DWORD n = 0;
        const BOOL ok = tokenInfo_(token, TokenUser, buf, sizeof buf, &n);
        CloseHandle(token);
        if (!ok) return false;
        LPWSTR sid = nullptr;
        if (!sidToString_(reinterpret_cast<TOKEN_USER*>(buf)->User.Sid, &sid)) return false;
        out = L"D:(A;;GA;;;SY)(A;;GA;;;" + std::wstring(sid) + L")(A;;GA;;;AC)S:(ML;;NW;;;LW)";
        LocalFree(sid);
        return true;
    }

    static ULONG heapKb() {
        wchar_t v[16];
        const DWORD n = GetEnvironmentVariableW(L"MG_JOB_RUN_DESKTOP_HEAP_KB", v, 16);
        if (n > 0 && n < 16) {
            const unsigned long kb = std::wcstoul(v, nullptr, 10);
            if (kb >= 512 && kb <= 65536) return static_cast<ULONG>(kb);
        }
        return 8192;
    }

    std::wstring fallback(const char* what, DWORD error) {
        close();
        if (error)
            std::fprintf(stderr,
                         "mg_job_run: no private desktop (%s failed, Windows error %lu); "
                         "the command runs on the current desktop\n",
                         what, error);
        else
            std::fprintf(stderr, "mg_job_run: no private desktop (%s); the command runs on the current desktop\n", what);
        return L"";
    }

    HMODULE user32_ = nullptr, advapi_ = nullptr;
    HWINSTA station_ = nullptr;
    HDESK desktop_ = nullptr;
    CreateWinstaFn createWinsta_ = nullptr;
    GetWinstaFn getProcessWinsta_ = nullptr;
    SetWinstaFn setProcessWinsta_ = nullptr;
    CloseWinstaFn closeWinsta_ = nullptr;
    CreateDesktopExFn createDesktopEx_ = nullptr;
    CloseDesktopFn closeDesktop_ = nullptr;
    GetObjInfoFn objInfo_ = nullptr;
    ToSdFn toSd_ = nullptr;
    SidToStringFn sidToString_ = nullptr;
    OpenTokenFn openToken_ = nullptr;
    TokenInfoFn tokenInfo_ = nullptr;
};

}  // namespace

namespace mg::platform {

int runOwnedTree(int, char**) {
    // First statement (lead, 2026-12-06): no modal error box for this process or, by inheritance, any process it
    // starts. A child that fails during loader init (0xC0000142 under load) never reaches its own SetErrorMode, so only
    // the inherited mode suppresses the "Application Error" dialog. ctest starts its tests with the default mode; the job's
    // watcher repairs that (newProcessLoop).
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    std::wstring command = commandTail(GetCommandLineW());
    if (command.empty()) {
        std::fprintf(stderr, "usage: mg_job_run <command> [args...]\n");
        return 2;
    }
    const std::wstring keep = L"--keep-server-fast ";
    if (command.rfind(keep, 0) == 0) return keepServer(std::wcstoul(command.c_str() + keep.size(), nullptr, 10));
    startSharedServer();  // before the job exists, so the server never starts inside it (chore C23)
    const bool fullSpeed = fullSpeedWanted();
    if (fullSpeed) keepServerFast();
    g_job = CreateJobObjectW(nullptr, nullptr);
    if (!g_job) return fail("CreateJobObject");
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(g_job, JobObjectExtendedLimitInformation, &limits, sizeof limits))
        return fail("SetInformationJobObject");
    SetConsoleCtrlHandler(onControl, TRUE);
    HANDLE port = watchJob(g_job);  // before the command joins the job, so it is reported too
    HANDLE loop = port ? CreateThread(nullptr, 0, newProcessLoop, port, 0, nullptr) : nullptr;
    if (!loop)
        std::fprintf(stderr, "mg_job_run: could not watch the job (Windows error %lu); the command may run slowed and show error windows\n",
                     GetLastError());

    PrivateDesktop desk;  // chore C26: closed when the runner returns (attached leftovers keep it alive)
    std::wstring deskPath = desk.prepare();
    STARTUPINFOW si{};
    si.cb = sizeof si;
    if (!deskPath.empty()) si.lpDesktop = deskPath.data();
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION pi{};
    // Suspended until it is in the job, so it cannot start a process outside the job first.
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED, nullptr, nullptr, &si, &pi))
        return fail("CreateProcess");
    if (!AssignProcessToJobObject(g_job, pi.hProcess)) {
        const int rc = fail("AssignProcessToJobObject");
        TerminateProcess(pi.hProcess, 1);
        return rc;
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    endLeftovers(g_job);
    if (loop) {
        PostQueuedCompletionStatus(port, kStopWatching, 0, nullptr);
        WaitForSingleObject(loop, 5000);
        CloseHandle(loop);
    }
    // Only the shared compiler servers can remain: let them outlive the runner (see the header).
    limits.BasicLimitInformation.LimitFlags = 0;
    SetInformationJobObject(g_job, JobObjectExtendedLimitInformation, &limits, sizeof limits);
    CloseHandle(g_job);
    return static_cast<int>(code);
}

}  // namespace mg::platform
