// mg_job_run: run one command so that killing the runner also ends every process the command started (chore C6).
//
//   mg_job_run <command> [args...]
//
// The exit code is the command's. cmake/build_token.cmake starts agent builds and tests through it.
//
// Why: CMake's execute_process starts its child in a job object that lets grandchildren break away silently, so a
// `cmd /c start /b ctest ...` started by the token wrapper outlived the wrapper when `timeout` or a stopped agent
// killed it; the orphaned ctest then collided with the next run (governance.r6_premerge_freshness and
// r6_journal_kill_points failed beside an orphan).
//
// Windows: the command runs in a new job object with JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE and no breakaway. A nested job
// that allows silent breakaway (CMake's, CTest's) stops at this job, so the whole tree stays inside it. When the runner
// is killed its job handle closes and the system ends the tree. When the command ends normally the runner clears the
// kill limit before it exits, so long-lived helpers the build started on purpose (the sccache server, mspdbsrv),
// which other slots may be using, live on as they would without the runner.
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
#include <string>

namespace {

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

}  // namespace

int wmain() {
    std::wstring command = commandTail(GetCommandLineW());
    if (command.empty()) {
        std::fprintf(stderr, "usage: mg_job_run <command> [args...]\n");
        return 2;
    }
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (!job) return fail("CreateJobObject");
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof limits))
        return fail("SetInformationJobObject");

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
    if (!AssignProcessToJobObject(job, pi.hProcess)) {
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
    // Normal end: leave helpers the command started on purpose running (see the header).
    limits.BasicLimitInformation.LimitFlags = 0;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof limits);
    CloseHandle(job);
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
