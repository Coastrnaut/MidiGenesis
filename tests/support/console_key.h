#pragma once
// Ctrl+C and the end of the console, sent to a real program in a console (Windows) or process group (Linux, macOS) of its own, as
// the terminal sends it: to every program there. Used by the tests of MG-4848 and MG-3028.
#include <QProcess>
#include <QThread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <unistd.h>
#endif

namespace testkey {

enum class Key { CtrlC, End };  // End: Ctrl+Break on Windows, the hang-up of the terminal elsewhere
inline constexpr int kApart = 1200;  // presses closer than a second are one press: a key that is held down

// Before the start: a console of its own, not shown.
inline void ownConsole(QProcess& p) {
#ifdef _WIN32
    p.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* a) {
        a->flags = (a->flags & ~static_cast<DWORD>(CREATE_NO_WINDOW)) | CREATE_NEW_CONSOLE;
        a->startupInfo->dwFlags |= STARTF_USESHOWWINDOW;
        a->startupInfo->wShowWindow = SW_HIDE;
    });
#else
    p.setChildProcessModifier([] { ::setpgid(0, 0); });
#endif
}

// False: the key could not be sent.
inline bool send(const QProcess& p, Key key, int times = 1) {
    bool ok = true;
#ifdef _WIN32
    FreeConsole();
    ok = AttachConsole(static_cast<DWORD>(p.processId())) != 0;
    SetConsoleCtrlHandler(nullptr, TRUE);  // not this test
    const auto ignore = [](DWORD) -> BOOL { return TRUE; };
    SetConsoleCtrlHandler(ignore, TRUE);  // Ctrl+Break has no other way to be ignored
    for (int i = 0; i < times; ++i, QThread::msleep(50)) ok = GenerateConsoleCtrlEvent(key == Key::CtrlC ? CTRL_C_EVENT : CTRL_BREAK_EVENT, 0) != 0 && ok;
    QThread::msleep(300);  // it is delivered in a thread of its own
    FreeConsole();
    SetConsoleCtrlHandler(ignore, FALSE);
    SetConsoleCtrlHandler(nullptr, FALSE);
    AttachConsole(ATTACH_PARENT_PROCESS);
#else
    for (int i = 0; i < times; ++i, QThread::msleep(50)) ok = ::kill(-static_cast<pid_t>(p.processId()), key == Key::CtrlC ? SIGINT : SIGHUP) == 0 && ok;
#endif
    return ok;
}

}  // namespace testkey
