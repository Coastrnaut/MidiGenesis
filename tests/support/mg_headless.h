// Headless start of the consolidated test runners (tests/cmake/MidiGenesisTestRunners.cmake).
//
// A test or tool program run straight from a shell (no CTest environment) must never show a window or a dialog on the
// desktop, reach a real model or use the person's stored keys. The runner's main() calls prepareHeadlessStart() before
// any program constructs its Q*Application:
//   - MG_NO_LIVE_CALLS (MG-4742) unset or empty -> 1, first of all and inherited by child processes. CTest sets it too; this
//     covers a direct start. "0" is kept and announced on stderr (for hybrid_run and provider_smoke, docs/guides/
//     ai-composer.md). The product reads every value but "1" as off, so any other value, a misspelling, becomes 1.
//     mg_real_run (consented paid runs) also starts here and asks for LiveCalls::AsGiven: its variable is left alone;
//   - QT_QPA_PLATFORM unset or empty -> offscreen (an explicit value, e.g. "windows" for the native screenshot
//     inventory, is respected);
//   - QT_PLUGIN_PATH unset or empty -> the Qt plugins folder found at configure time (MG_QT_PLUGINS_DIR). The build
//     folder holds a partial Qt runtime (Qt6Core.dll deployed next to midigenesis_ws), whose own plugin lookup does not
//     find the platform plugins;
//   - Qt runners: QT_FORCE_STDERR_LOGGING unset or empty -> 1. Without a console window (CTest started from an agent, a
//     service or a gate worktree) Qt on Windows sends QtTest's plain-text log and qDebug/qWarning to OutputDebugString
//     instead of stdout/stderr, so CTest captured nothing, not even a FAIL! line (chore studio-pages-flake, 2026-12-04:
//     an intermittent test_studio_pages failure exited 1 with no output). With the variable QtTest writes its log to
//     stdout and messages go to stderr whether or not a console exists;
//   - Windows: no critical-error, fault or abort dialogs (SetErrorMode, _set_abort_behavior, WER without UI, CRT debug
//     reports to stderr). Child processes inherit the error mode and these variables;
//   - Qt runners (MG_TEST_RUNNER_QT): a message handler that writes a fatal message (e.g. "no Qt platform plugin could
//     be initialized") to stderr and exits with code 3 before Qt's own fatal path runs (which may show a message box).
//     Non-fatal messages go to the previous handler unchanged; QtTest installs its own handler inside qExec;
//   - Qt runners: a platform plugin preflight. Qt 6 on Windows shows a modal "no Qt platform plugin could be
//     initialized" message box itself before its qFatal when the requested platform plugin is not found (seen by
//     governance.qt_tests_headless: a #32770 dialog, nothing on stderr), so a message handler alone cannot stop it.
//     Before the application exists the runner therefore looks for the requested platform (QT_QPA_PLATFORM or
//     -platform, default offscreen) in the folders Qt searches (QT_QPA_PLATFORM_PLUGIN_PATH, <dir>/platforms for each
//     QT_PLUGIN_PATH entry, Qt's plugins folder and the executable folder), reading each plugin's metadata keys
//     without loading it; when none matches it prints FATAL to stderr and exits with code 3.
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
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QLibraryInfo>
#include <QPluginLoader>
#include <QString>
#include <QStringList>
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

#if defined(MG_TEST_RUNNER_QT)
// Folders Qt searches for platform plugins (before any application object exists).
inline QStringList platformPluginDirs() {
    QStringList dirs;
    const QString direct = qEnvironmentVariable("QT_QPA_PLATFORM_PLUGIN_PATH");
    if (!direct.isEmpty()) dirs << direct;
    for (const QString& base : qEnvironmentVariable("QT_PLUGIN_PATH").split(QDir::listSeparator(), Qt::SkipEmptyParts))
        dirs << base + QStringLiteral("/platforms");
    dirs << QLibraryInfo::path(QLibraryInfo::PluginsPath) + QStringLiteral("/platforms");
#ifdef _WIN32
    wchar_t exe[4096];
    const DWORD n = GetModuleFileNameW(nullptr, exe, 4096);
    if (n > 0 && n < 4096) {
        const QString exeDir = QFileInfo(QString::fromWCharArray(exe, static_cast<int>(n))).absolutePath();
        dirs << exeDir + QStringLiteral("/platforms");
    }
#endif
    return dirs;
}

// True when a platform plugin with key <name> (case-insensitive) and this Qt build's debug/release flavour is found.
inline bool platformPluginExists(const QString& name, const QStringList& dirs) {
    for (const QString& d : dirs) {
        const QDir dir(d);
        if (!dir.exists()) continue;
        for (const QString& file : dir.entryList({QStringLiteral("*.dll"), QStringLiteral("*.so"), QStringLiteral("*.dylib")}, QDir::Files)) {
            const QJsonObject meta = QPluginLoader(dir.absoluteFilePath(file)).metaData();
            if (meta.isEmpty()) continue;
            if (meta.value(QStringLiteral("debug")).toBool() != QLibraryInfo::isDebugBuild()) continue;
            for (const auto& key : meta.value(QStringLiteral("MetaData")).toObject().value(QStringLiteral("Keys")).toArray())
                if (key.toString().compare(name, Qt::CaseInsensitive) == 0) return true;
        }
    }
    return false;
}

// Exits with code 3 (stderr message, no dialog) when no requested platform plugin can be found.
inline void preflightPlatformPlugin(int argc, char** argv) {
    QString spec = qEnvironmentVariable("QT_QPA_PLATFORM");
    for (int i = 1; i + 1 < argc; ++i)
        if (std::strcmp(argv[i], "-platform") == 0 || std::strcmp(argv[i], "--platform") == 0) spec = QString::fromLocal8Bit(argv[i + 1]);
    if (spec.isEmpty()) return;
    const QStringList dirs = platformPluginDirs();
    QStringList names;
    for (const QString& entry : spec.split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        const QString name = entry.section(QLatin1Char(':'), 0, 0).trimmed();
        if (name.isEmpty()) continue;
        names << name;
        if (platformPluginExists(name, dirs)) return;
    }
    if (names.isEmpty()) return;
    std::fprintf(stderr,
                 "FATAL test runner: the Qt platform plugin '%s' was not found in %s; exiting without starting Qt (a "
                 "missing platform plugin would otherwise show a dialog). Unset QT_QPA_PLATFORM for offscreen or fix "
                 "QT_PLUGIN_PATH.\n",
                 names.join(QLatin1Char(';')).toLocal8Bit().constData(), dirs.join(QLatin1Char(';')).toLocal8Bit().constData());
    std::fflush(stderr);
    std::_Exit(3);
}
#endif

// MG-4742: the live-call guard is on unless the person wrote exactly 0.
inline void guardLiveCalls() {
    constexpr const char* kName = "MG_NO_LIVE_CALLS";
    const char* v = std::getenv(kName);
    if (v == nullptr || *v == '\0') {
        setEnv(kName, "1");
    } else if (std::strcmp(v, "0") == 0) {
        std::fprintf(stderr, "test runner: MG_NO_LIVE_CALLS=0: the guard is OFF; real models and stored keys can be reached\n");
    } else if (std::strcmp(v, "1") != 0) {
        std::fprintf(stderr, "test runner: MG_NO_LIVE_CALLS='%s' is not 0 or 1; the guard is ON (use 0 to turn it off)\n", v);
        setEnv(kName, "1");
    }
}

// AsGiven leaves MG_NO_LIVE_CALLS as it is; only mg_real_run, the client of the consented paid runs, asks for it.
enum class LiveCalls { Guarded, AsGiven };

inline void prepareHeadlessStart([[maybe_unused]] int argc, [[maybe_unused]] char** argv, LiveCalls live = LiveCalls::Guarded) {
    if (live == LiveCalls::Guarded) guardLiveCalls();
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
    if (envIsEmpty("QT_FORCE_STDERR_LOGGING")) setEnv("QT_FORCE_STDERR_LOGGING", "1");  // QtTest log on stdout without a console
#if defined(MG_QT_PLUGINS_DIR)
    if (envIsEmpty("QT_PLUGIN_PATH")) setEnv("QT_PLUGIN_PATH", MG_QT_PLUGINS_DIR);
#endif
    previousMessageHandler() = qInstallMessageHandler(headlessMessageHandler);
    // Only for a program run (not --list or usage): the program's own arguments follow the program name.
    if (argc >= 2 && std::strcmp(argv[1], "--list") != 0) preflightPlatformPlugin(argc - 1, argv + 1);
#endif
}

}  // namespace mg::test
