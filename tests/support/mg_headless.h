// Headless start of the consolidated test runners (tests/cmake/MidiGenesisTestRunners.cmake).
//
// A test or tool program run straight from a shell (no CTest environment) must never show a window or a dialog on the
// desktop. The runner's main() calls prepareHeadlessStart() before any program constructs its Q*Application:
//   - QT_QPA_PLATFORM unset or empty -> offscreen (an explicit value, e.g. "windows" for the native screenshot
//     inventory, is respected);
//   - QT_PLUGIN_PATH unset or empty -> the Qt plugins folder found at configure time (MG_QT_PLUGINS_DIR). The build
//     folder holds a partial Qt runtime (Qt6Core.dll deployed next to midigenesis_ws), whose own plugin lookup does not
//     find the platform plugins;
//   - Windows: no critical-error, fault or abort dialogs (SetErrorMode, _set_abort_behavior, WER without UI, CRT debug
//     reports to stderr). Child processes inherit the error mode and the two variables;
//   - Qt runners (MG_TEST_RUNNER_QT): a message handler that writes a fatal message (e.g. "no Qt platform plugin could
//     be initialized") to stderr and exits with code 3 before Qt's own fatal path runs (which may show a message box).
//     Non-fatal messages go to the previous handler unchanged; QtTest installs its own handler inside qExec.
// governance.qt_tests_headless (tests/qt_headless.cmake) runs the Qt runners with a stripped environment and checks it.
#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <werapi.h>
#include <crtdbg.h>
#endif

#if defined(MG_TEST_RUNNER_QT)
#include <QByteArray>
#include <QString>
#include <QtGlobal>
#endif

namespace mg::test {

inline bool envIsEmpty(const char* name) {
    const char* v = std::getenv(name);
    return v == nullptr || *v == '\0';
}

inline void setEnv(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);  // updates the CRT copies and the process environment block (inherited by children)
#else
    setenv(name, value, 1);
#endif
}

#if defined(MG_TEST_RUNNER_QT)
inline QtMessageHandler& previousMessageHandler() {
    static QtMessageHandler handler = nullptr;
    return handler;
}

inline void headlessMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    if (type == QtFatalMsg) {
        const char* platform = std::getenv("QT_QPA_PLATFORM");
        const char* plugins = std::getenv("QT_PLUGIN_PATH");
        std::fprintf(stderr, "FATAL %s\n", message.toLocal8Bit().constData());
        std::fprintf(stderr, "test runner: fatal Qt error, exiting without a dialog (QT_QPA_PLATFORM=%s, QT_PLUGIN_PATH=%s)\n",
                     platform ? platform : "", plugins ? plugins : "");
        std::fflush(stdout);
        std::fflush(stderr);
        std::_Exit(3);
    }
    if (QtMessageHandler previous = previousMessageHandler()) {
        previous(type, context, message);
        return;
    }
    std::fprintf(stderr, "%s\n", qFormatLogMessage(type, context, message).toLocal8Bit().constData());
}
#endif

inline void prepareHeadlessStart() {
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    WerSetFlags(WER_FAULT_REPORTING_NO_UI);
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
#endif
#if defined(MG_TEST_RUNNER_QT)
    if (envIsEmpty("QT_QPA_PLATFORM")) setEnv("QT_QPA_PLATFORM", "offscreen");
#if defined(MG_QT_PLUGINS_DIR)
    if (envIsEmpty("QT_PLUGIN_PATH")) setEnv("QT_PLUGIN_PATH", MG_QT_PLUGINS_DIR);
#endif
    previousMessageHandler() = qInstallMessageHandler(headlessMessageHandler);
#endif
}

}  // namespace mg::test
