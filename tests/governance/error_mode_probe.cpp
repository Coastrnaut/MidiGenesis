// mg_error_mode_probe (governance.job_run): a small helper with one job per mode.
//
//   mg_error_mode_probe                prints the error mode it inherited, as "error mode: <n>"
//   mg_error_mode_probe --start-server stands in for `sccache --start-server` (chore C23): appends
//                                      "idle=<SCCACHE_IDLE_TIMEOUT>" to the file named by MG_PROBE_RECORD
//   mg_error_mode_probe --spawn-server <dir>
//                                      stands in for a compiler server (chore C23): starts itself as `--serve <dir>`
//                                      with its own new hidden console (CREATE_NO_WINDOW), as sccache starts its
//                                      server, and exits once the server has written <dir>/ready
//   mg_error_mode_probe --serve <dir>  writes <dir>/ready, waits up to 60 s for <dir>/go, then starts itself as `--child` on its console,
//                                      as the server starts cl.exe, and writes the child's exit code to <dir>/result
//   mg_error_mode_probe --child        exits 0
//   mg_error_mode_probe --desktop      prints the window station and desktop it runs on, as
//                                      "desktop: <station>\<desktop> (interactive|non-interactive)" (chore C26)
//   mg_error_mode_probe --kill-after <ms> <command> [args...]
//                                      starts the command (the raw command-line text after <ms>) as a plain child, in no
//                                      job of its own, and after <ms> milliseconds terminates that one process only, as
//                                      a killed parent or `timeout` would; prints "killed" or "exited <code>" (chore C25)
//
// Kill mode (chore C25): governance.job_run used execute_process TIMEOUT to kill a tree's top process, but CMake 3.29
// up to 3.31.9, 4.0.4 and 4.1.2 do not terminate the child when TIMEOUT is reached (fixed in 3.31.10, 4.0.5 and
// 4.1.3, see their release notes). On such a CMake (the hosted CI runner's) the "killed" runner kept running, its tree
// wrote the orphan marker, and the case failed although nothing had been killed. This mode kills on every version.
//
// Error mode: a process started under mg_job_run (directly or through cmake, which starts processes the way ctest does)
// must have SEM_FAILCRITICALERRORS and SEM_NOGPFAULTERRORBOX set before its own code runs. A test that fails during
// loader init (0xC0000142) never reaches its own SetErrorMode, so only this inherited mode keeps the system from showing
// a modal "Application Error" dialog. The probe itself changes nothing.
//
// Server modes: the test copies the probe to sccache.exe, the image name mg_job_run spares at the end of a command.
// When the runner ended that server's console host (conhost.exe) with the other leftovers, every child the server
// started later failed during loader init with 0xC0000142; the result file then holds c0000142 instead of 0.
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdlib>
#include <string>
#endif

#include <cstdio>
#include <cstring>

#if defined(_WIN32)
namespace {

bool startSelf(const std::wstring& args, DWORD flags, DWORD* exitCode) {
    wchar_t self[MAX_PATH * 2];
    const DWORD n = GetModuleFileNameW(nullptr, self, static_cast<DWORD>(sizeof self / sizeof self[0]));
    if (n == 0) return false;
    std::wstring line = L"\"" + std::wstring(self, n) + L"\" " + args;
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, flags, nullptr, nullptr, &si, &pi)) return false;
    CloseHandle(pi.hThread);
    if (exitCode) {
        WaitForSingleObject(pi.hProcess, 30000);
        if (!GetExitCodeProcess(pi.hProcess, exitCode)) *exitCode = 0xFFFFFFFFu;
    }
    CloseHandle(pi.hProcess);
    return true;
}

// The raw command-line text after the first `skip` arguments (argv[0] included); arguments up to there follow the argv[0]
// rule: quoted up to the next quote, or up to the first space or tab.
std::wstring commandTail(const wchar_t* p, int skip) {
    for (int i = 0; i < skip; ++i) {
        while (*p == L' ' || *p == L'\t') ++p;
        if (*p == L'"') {
            ++p;
            while (*p && *p != L'"') ++p;
            if (*p == L'"') ++p;
        } else {
            while (*p && *p != L' ' && *p != L'\t') ++p;
        }
    }
    while (*p == L' ' || *p == L'\t') ++p;
    return p;
}

int killAfter(DWORD ms) {
    std::wstring command = commandTail(GetCommandLineW(), 3);
    if (command.empty()) return 2;
    STARTUPINFOW si{};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi)) return 3;
    CloseHandle(pi.hThread);
    int rc = 0;
    if (WaitForSingleObject(pi.hProcess, ms) == WAIT_TIMEOUT) {
        TerminateProcess(pi.hProcess, 137);
        WaitForSingleObject(pi.hProcess, 30000);
        std::printf("killed\n");
    } else {
        DWORD code = 0;
        GetExitCodeProcess(pi.hProcess, &code);
        std::printf("exited %lu\n", static_cast<unsigned long>(code));
        rc = 1;  // the command was meant to be still running when the kill came
    }
    CloseHandle(pi.hProcess);
    return rc;
}

// Chore C26: where this process runs; mg_job_run starts its tree on a private non-interactive station "MgJobRun-...".
int printDesktop() {
    wchar_t station[256] = {}, desk[256] = {};
    DWORD n = 0;
    USEROBJECTFLAGS flags{};
    const HWINSTA ws = GetProcessWindowStation();
    if (!ws || !GetUserObjectInformationW(ws, UOI_NAME, station, sizeof station - sizeof station[0], &n)) return 4;
    const HDESK d = GetThreadDesktop(GetCurrentThreadId());
    if (!d || !GetUserObjectInformationW(d, UOI_NAME, desk, sizeof desk - sizeof desk[0], &n)) return 5;
    const bool visible = GetUserObjectInformationW(ws, UOI_FLAGS, &flags, sizeof flags, &n) && (flags.dwFlags & WSF_VISIBLE);
    std::printf("desktop: %ls\\%ls (%s)\n", station, desk, visible ? "interactive" : "non-interactive");
    return 0;
}

std::wstring widen(const char* s) {
    std::wstring w;
    for (; *s; ++s) w.push_back(static_cast<wchar_t>(static_cast<unsigned char>(*s)));
    return w;
}

}  // namespace
#endif

int main(int argc, char** argv) {
#if defined(_WIN32)
    if (argc >= 2 && std::strcmp(argv[1], "--start-server") == 0) {
        const char* record = std::getenv("MG_PROBE_RECORD");
        const char* idle = std::getenv("SCCACHE_IDLE_TIMEOUT");
        if (record && *record) {
            if (FILE* f = std::fopen(record, "a")) {
                std::fprintf(f, "idle=%s\n", idle ? idle : "unset");
                std::fclose(f);
            }
        }
        return 0;
    }
    if (argc >= 3 && std::strcmp(argv[1], "--spawn-server") == 0) {
        const std::wstring dir = widen(argv[2]);
        if (!startSelf(L"--serve \"" + dir + L"\"", CREATE_NO_WINDOW, nullptr)) return 1;
        // Like `sccache --start-server`, return only once the server is up (its console host exists by then).
        const std::string ready = std::string(argv[2]) + "/ready";
        for (int i = 0; i < 300 && GetFileAttributesA(ready.c_str()) == INVALID_FILE_ATTRIBUTES; ++i) Sleep(100);
        return 0;
    }
    if (argc >= 3 && std::strcmp(argv[1], "--serve") == 0) {
        const std::string dir = argv[2];
        const std::string go = dir + "/go";
        if (FILE* f = std::fopen((dir + "/ready").c_str(), "w")) std::fclose(f);
        for (int i = 0; i < 600 && GetFileAttributesA(go.c_str()) == INVALID_FILE_ATTRIBUTES; ++i) Sleep(100);
        DWORD code = 0xFFFFFFFFu;
        if (!startSelf(L"--child", 0, &code)) code = 0xFFFFFFFEu;
        if (FILE* f = std::fopen((dir + "/result").c_str(), "w")) {
            std::fprintf(f, "%lx\n", static_cast<unsigned long>(code));
            std::fclose(f);
        }
        return 0;
    }
    if (argc >= 2 && std::strcmp(argv[1], "--child") == 0) return 0;
    if (argc >= 2 && std::strcmp(argv[1], "--desktop") == 0) return printDesktop();
    if (argc >= 4 && std::strcmp(argv[1], "--kill-after") == 0)
        return killAfter(static_cast<DWORD>(std::strtoul(argv[2], nullptr, 10)));
    std::printf("error mode: %u\n", static_cast<unsigned>(GetErrorMode()));
#else
    (void)argc;
    (void)argv;
    std::printf("error mode: none (not Windows)\n");
#endif
    return 0;
}
