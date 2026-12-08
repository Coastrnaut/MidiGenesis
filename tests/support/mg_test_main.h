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

#include <vector>

namespace mg::test {

struct Program {
    const char* name;
    int (*main0)();
    int (*main2)(int, char**);
};

// Registered programs of this runner (filled during static initialization, read by the runner's main()).
std::vector<Program>& programs();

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
// ledger, AppDataLocation, DocumentsLocation, ...) point at Qt's test folders, never the person's real user folders.
// Test programs that also call it in initTestCase() are unaffected (the call is idempotent).
#if defined(QT_TESTLIB_LIB)
#include <QtCore/QStandardPaths>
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
        QT_PREPEND_NAMESPACE(QStandardPaths)::setTestModeEnabled(true);                                              \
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
