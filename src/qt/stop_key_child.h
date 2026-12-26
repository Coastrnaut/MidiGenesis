#pragma once
// MG-4848: a program that the song factory starts does not get Ctrl+C itself, so the first press can let a paid answer finish.
// Windows: a new process group ignores Ctrl+C. Linux and macOS: a process group of its own is not the terminal's group
// (MG-3668 also ends the started programs by this group). Call it before QProcess::start.
#include <QProcess>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace mg::qt {

inline void keepStopKeyAway(QProcess& p) {
#ifdef _WIN32
    p.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NEW_PROCESS_GROUP; });
#else
    p.setChildProcessModifier([] { ::setpgid(0, 0); });
#endif
}

}  // namespace mg::qt
