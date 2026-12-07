// mg_job_run: run one command so that stopping it also ends every process the command started (chore C6).
//
//   mg_job_run <command> [args...]
//
// The exit code is the command's. cmake/build_token.cmake starts agent builds and tests through it.
//
// Why: agents run `cmd /c "start /belownormal /wait /b ctest ..."` through the token wrapper. A process started with
// `start /b` ignores Ctrl+C, and CMake's own job object lets grandchildren break away, so when `timeout` or a stopped
// agent ended the wrapper, cmd went away and the ctest (or cmake) it started kept running; the orphan then collided
// with the next run (governance.r6_premerge_freshness and r6_journal_kill_points failed beside an orphan).
//
// Windows: the command runs, suspended until assigned, in a new job object with JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE and
// no breakaway. A nested job that allows silent breakaway (CMake's, CTest's) stops at this job, so the whole tree stays
// inside it. Three ways out, none leaves an orphan:
//   - the runner is killed: its job handle closes and the system ends the tree;
//   - a console control event (Ctrl+C, Ctrl+Break, close; what `timeout` and an interrupted shell send) reaches the
//     runner: it ends the whole job at once;
//   - the command's own process ends: every process still in the job is ended, except the shared compiler servers
//     the build starts on purpose and other slots may be using (sccache.exe, mspdbsrv.exe) and console hosts
//     (conhost.exe); then the kill limit is cleared so those live on as they would without the runner.
//
// Console hosts (chore C23): sccache starts its server with a new hidden console of its own, and that console's host
// (conhost.exe) is created in the job beside the server. Ending it left the server attached to a dead console, so
// every cl.exe it started from then on inherited that console and failed during loader init with 0xC0000142
// (STATUS_DLL_INIT_FAILED): 629 failed compiles on 2026-12-06 for the server a build had started, while a server the
// lead started from a shell outside any runner kept working. A console host ends by itself once no process uses its
// console, so it is never ended here.
//
// Shared sccache server (chore C23): before the job exists, when SCCACHE_DIR is set (cmake/msvc_env.cmake sets it)
// and sccache.exe is on PATH, the runner runs `sccache --start-server` with SCCACHE_IDLE_TIMEOUT=0, no inherited
// handles and its own hidden console, breaking away from any job that allows it. A server already listening makes it
// exit at once (about 0.1 s); otherwise the shared server starts outside this job, so neither the end of this command
// nor killing the runner can take it down, and it no longer exits after sccache's default 600 s idle timeout, which
// made the next build start a server inside its own job. MG_JOB_RUN_SCCACHE=0 turns this off (governance tests).
//
// Error mode: the runner sets SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX first, and the
// command and its whole tree inherit it, so a test that fails to start under load (0xC0000142) ends with its status
// instead of a modal dialog that waits for a click (owner rule: fixed in code, never in Windows settings).
//
// Elsewhere the command replaces the runner (execvp): the same exit code and the same process, no tree guarantee.
//
// The command line is passed to the child exactly as the runner received it (Windows: the raw text after the runner's
// own name), so quoting for cmd is unchanged by the runner. Platform rule exception (lead decision, chore C6): a job
// object has no portable equivalent, so this one tool uses Win32 calls behind _WIN32, the only platform branch.
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdio>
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

}  // namespace

int wmain() {
    // First statement (lead, 2026-12-06): no modal error box for this process or, by inheritance, any process it
    // starts. A child that fails during loader init (0xC0000142 under load) never reaches its own SetErrorMode, so only
    // the inherited mode suppresses the "Application Error" dialog. CreateProcessW below never passes
    // CREATE_DEFAULT_ERROR_MODE, so ctest and every test it starts inherit this mode.
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    std::wstring command = commandTail(GetCommandLineW());
    if (command.empty()) {
        std::fprintf(stderr, "usage: mg_job_run <command> [args...]\n");
        return 2;
    }
    startSharedServer();  // before the job exists, so the server never starts inside it (chore C23)
    g_job = CreateJobObjectW(nullptr, nullptr);
    if (!g_job) return fail("CreateJobObject");
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(g_job, JobObjectExtendedLimitInformation, &limits, sizeof limits))
        return fail("SetInformationJobObject");
    SetConsoleCtrlHandler(onControl, TRUE);

    STARTUPINFOW si{};
    si.cb = sizeof si;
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
    // Only the shared compiler servers can remain: let them outlive the runner (see the header).
    limits.BasicLimitInformation.LimitFlags = 0;
    SetInformationJobObject(g_job, JobObjectExtendedLimitInformation, &limits, sizeof limits);
    CloseHandle(g_job);
    return static_cast<int>(code);
}

#else
#include <cstdio>
#include <unistd.h>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg_job_run <command> [args...]\n");
        return 2;
    }
    execvp(argv[1], argv + 1);
    std::perror("mg_job_run: execvp");
    return 127;
}
#endif
