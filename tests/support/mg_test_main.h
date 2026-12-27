// Entry points of test and check programs in the consolidated test runners (tests/cmake/MidiGenesisTestRunners.cmake).
//
// A test program does not define main(). It defines its entry point with one of these macros, named after the program
// (its target name), and the runner it is linked into runs it as `<runner> <program> [args...]`:
//
//   MG_TEST_MAIN(foo_check) { ... return 0; }                         // was: int main() { ... }
//   MG_TEST_MAIN_ARGS(foo_tool, int argc, char** argv) { ... }        // was: int main(int argc, char** argv) { ... }
//   MG_QTEST_MAIN(test_foo, TestFoo)                                  // was: QTEST_MAIN(TestFoo)
//   MG_QTEST_GUILESS_MAIN(test_foo, TestFoo)                          // was: QTEST_GUILESS_MAIN(TestFoo)
//   MG_QTEST_APPLESS_MAIN(test_foo, TestFoo)                          // was: QTEST_APPLESS_MAIN(TestFoo)
//
// The program sees argv[0] = runner path and its own arguments after it, as a standalone executable would.
#pragma once

#include <string>
#include <vector>

namespace mg::test {

struct Program {
    const char* name;
    int (*main0)();
    int (*main2)(int, char**);
};

// Registered programs of this runner (filled during static initialization, read by the runner's main()).
std::vector<Program>& programs();

// MG-4426: the unique names (mg-qtest-<random>) of killed runs of this program whose temporary folder this run removed.
std::vector<std::string>& sweptQtNames();

struct Registration {
    Registration(const char* name, int (*fn)());
    Registration(const char* name, int (*fn)(int, char**));
};

}  // namespace mg::test

#define MG_TEST_MAIN(name)                                                                                           \
    static int mg_test_main_##name();                                                                                \
    static const ::mg::test::Registration mg_test_registration_##name{#name, &mg_test_main_##name};                  \
    static int mg_test_main_##name()

#define MG_TEST_MAIN_ARGS(name, ...)                                                                                 \
    static int mg_test_main_##name(__VA_ARGS__);                                                                     \
    static const ::mg::test::Registration mg_test_registration_##name{#name, &mg_test_main_##name};                  \
    static int mg_test_main_##name(__VA_ARGS__)

// QtTest equivalents of QTEST_MAIN / QTEST_GUILESS_MAIN / QTEST_APPLESS_MAIN (same application object and set-up;
// MG_QTEST_MAIN picks QApplication, QGuiApplication or QCoreApplication from the Qt modules the program links).
#if defined(QT_WIDGETS_LIB)
#define MG_QTEST_APP_CLASS QApplication
#elif defined(QT_GUI_LIB)
#define MG_QTEST_APP_CLASS QGuiApplication
#else
#define MG_QTEST_APP_CLASS QCoreApplication
#endif

#define MG_QTEST_APP_SETUP(klass)                                                                                    \
    klass app(argc, argv);                                                                                           \
    app.setAttribute(Qt::AA_Use96Dpi, true);

// MAC-RUN-001 (chore C49, 2026-12-07): every QtTest program runs with QStandardPaths test mode on, set before the
// application object exists, so writable locations (AppLocalDataLocation for audits, transcripts and the key ring
// ledger, AppDataLocation, ...) point at Qt's test folders, never the person's real user folders.
// Test programs that also call it in initTestCase() are unaffected (the call is idempotent). QtTestIsolation below
// turns it on and also gives each test process its own settings store and data folders.
#if defined(QT_TESTLIB_LIB)
#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QTemporaryDir>

namespace mg::test {

// Per-process settings and data folders (gate speed-up, 2026-12-20). Before this, every QtTest program shared one
// settings store (QSettings() with no file: the registry under HKCU on Windows) and one set of QStandardPaths test
// folders (<user data>/qttest/<runner name>), so two GUI tests running at the same time could read each other's
// settings, audits, transcripts or key ring ledger. That is why the GUI tests ran one at a time (RESOURCE_LOCK
// qt-offscreen). Now each test process gets:
//   - its own settings: QSettings() writes an INI file inside a new temporary folder <temp>/mg-qtest-<random>, which
//     is removed when the program ends. QSettings objects given an explicit file, or an explicit registry key (for
//     example the Windows accessibility settings), are not affected;
//   - its own data folders: the organisation name is set to that folder's unique name (mg-qtest-<random>), so the
//     QStandardPaths locations that include it (AppDataLocation, AppLocalDataLocation, AppConfigLocation and
//     CacheLocation) become <user data>/qttest/mg-qtest-<random>/<runner name>. Those folders are removed at the end,
//     and those of a killed run by the next run of the same program (MG-4426, tests/support/mg_temp_root.h).
// The application name is left alone (it stays the runner's name), and no test or product code reads the
// organisation name of a test process. Locations without the organisation name (DocumentsLocation,
// GenericDataLocation, TempLocation) are unchanged and still shared, as before.
class QtTestIsolation {
public:
    QtTestIsolation() : settingsDir_(QDir::tempPath() + QStringLiteral("/mg-qtest-XXXXXX")) {
        QStandardPaths::setTestModeEnabled(true);
        for (const std::string& name : sweptQtNames()) removeUserData(QString::fromStdString(name));
        if (!settingsDir_.isValid()) return;  // cannot make the folder: keep the shared store rather than fail
        org_ = QDir(settingsDir_.path()).dirName();
        QCoreApplication::setOrganizationName(org_);
        QSettings::setDefaultFormat(QSettings::IniFormat);
        const QDir dir(settingsDir_.path());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.filePath(QStringLiteral("user")));
        QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, dir.filePath(QStringLiteral("system")));
    }
    ~QtTestIsolation() {
        if (!org_.isEmpty()) removeUserData(org_);
    }
    QtTestIsolation(const QtTestIsolation&) = delete;
    QtTestIsolation& operator=(const QtTestIsolation&) = delete;

private:
    static void removeUserData(const QString& org) {
        const QString before = QCoreApplication::organizationName();
        QCoreApplication::setOrganizationName(org);  // the locations are made from it
        // Remove <...>/qttest/<org> for each location that holds the organisation name. Only folders inside a Qt test
        // folder ("qttest" on Windows, ".qttest" elsewhere) and named exactly after a test process's unique name are
        // removed. A folder still in use (a child process that is ending) is left behind; nothing fails.
        const QStandardPaths::StandardLocation locations[] = {QStandardPaths::AppDataLocation,
                                                              QStandardPaths::AppLocalDataLocation,
                                                              QStandardPaths::AppConfigLocation,
                                                              QStandardPaths::CacheLocation};
        for (const auto location : locations) {
            const QString path = QDir::fromNativeSeparators(QStandardPaths::writableLocation(location));
            const QString marker = QLatin1Char('/') + org;
            qsizetype at = path.indexOf(marker + QLatin1Char('/'));
            if (at < 0 && path.endsWith(marker)) at = path.size() - marker.size();
            if (at < 0 || !path.left(at).contains(QStringLiteral("qttest"))) continue;
            QDir(path.left(at + marker.size())).removeRecursively();
        }
        QCoreApplication::setOrganizationName(before);
    }

    QTemporaryDir settingsDir_;
    QString org_;
};

}  // namespace mg::test
#endif

// MAC-TEST-026 cause B (fix round F5, 2026-12-07; reversible lead decision): off Windows, the GUI test programs use a
// fixed application font that reproduces the Windows offscreen metrics the layout tests were written against
// (tests/support/mg_test_font.h). Windows defines nothing here: its test runs keep the platform default, byte-identical.
#if defined(QT_GUI_LIB) && !defined(_WIN32)
#include "mg_test_font.h"
#define MG_QTEST_FONT_SETUP ::mg::test::applyFixedTestFont();
#else
#define MG_QTEST_FONT_SETUP
#endif

#define MG_QTEST_MAIN_WRAPPER(name, TestObject, ...)                                                                 \
    MG_TEST_MAIN_ARGS(name, int argc, char** argv) {                                                                 \
        const ::mg::test::QtTestIsolation mg_qtest_isolation;                                                        \
        QT_PREPEND_NAMESPACE(QTest::Internal::callInitMain)<TestObject>();                                           \
        __VA_ARGS__                                                                                                  \
        TestObject tc;                                                                                               \
        QTEST_SET_MAIN_SOURCE_PATH                                                                                   \
        return QTest::qExec(&tc, argc, argv);                                                                        \
    }

#define MG_QTEST_MAIN(name, TestObject) \
    MG_QTEST_MAIN_WRAPPER(name, TestObject, MG_QTEST_APP_SETUP(MG_QTEST_APP_CLASS) MG_QTEST_FONT_SETUP)
#define MG_QTEST_GUILESS_MAIN(name, TestObject) MG_QTEST_MAIN_WRAPPER(name, TestObject, MG_QTEST_APP_SETUP(QCoreApplication))
#define MG_QTEST_APPLESS_MAIN(name, TestObject) MG_QTEST_MAIN_WRAPPER(name, TestObject)
