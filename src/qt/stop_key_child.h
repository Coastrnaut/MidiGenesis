#pragma once
// MG-4848: a program that the song factory starts doesn't get Ctrl+C itself, so the first press can let a paid answer finish, and
// everything it starts ends together. Windows: a console of its own, not shown, so neither a key nor the closing of the window
// reaches it, and a job object that ends the tree, also when this program ends (MG-3668). Linux and macOS: a process group of its
// own, which the stop key ends before it ends this program.
#include <QProcess>

#include "midigenesis/core/platform.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace mg::qt {

// Make it before QProcess::start, call started() right after that, and let it go before the QProcess.
class ChildTree {
public:
    explicit ChildTree(QProcess& p, bool on = true) : p_(p), on_(on) {
        if (!on_) return;
#ifdef _WIN32
        p.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NEW_PROCESS_GROUP | CREATE_NO_WINDOW; });
#else
        p.setChildProcessModifier([] { ::setpgid(0, 0); });
#endif
    }
    ~ChildTree() {
#ifdef _WIN32
        if (job_) CloseHandle(job_);
#else
        platform::StopKey::releaseGroup(pid_);
#endif
    }
    ChildTree(const ChildTree&) = delete;
    ChildTree& operator=(const ChildTree&) = delete;

    // False only on Windows, when the program runs outside the job, so end() can't end what it starts (MG-4698). testFail: a
    // test's failed job step.
    bool started([[maybe_unused]] bool testFail = false) {
        if (!on_ || p_.processId() <= 0) return true;
#ifdef _WIN32
        // Processes that the child starts later join the job, too; one that it starts before this wouldn't.
        job_ = CreateJobObjectW(nullptr, nullptr);
        HANDLE proc = OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE, FALSE, static_cast<DWORD>(p_.processId()));
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (job_ && (testFail || !proc || !SetInformationJobObject(job_, JobObjectExtendedLimitInformation, &limits, sizeof limits) ||
                     !AssignProcessToJobObject(job_, proc))) {
            CloseHandle(job_);
            job_ = nullptr;
        }
        if (proc) CloseHandle(proc);
        return job_ != nullptr;
#else
        pid_ = p_.processId();
        (void)platform::StopKey::holdGroup(pid_);
        return true;
#endif
    }
    void end() {  // the child and everything it started
        if (!on_) return;
#ifdef _WIN32
        if (job_) TerminateJobObject(job_, 0xF291);  // the code of QProcess::kill: QProcess then reports an ended program, no exit code 1
#else
        if (pid_ > 0) ::kill(-static_cast<pid_t>(pid_), SIGKILL);
#endif
    }

private:
    QProcess& p_;
    bool on_;
#ifdef _WIN32
    HANDLE job_ = nullptr;
#else
    long long pid_ = 0;
#endif
};

}  // namespace mg::qt
