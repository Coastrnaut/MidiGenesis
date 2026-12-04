// governance.qt_tests_headless probe of mg_qt_tests (see headless_probe.h).
#include <QGuiApplication>
#include <QWindow>

#include "headless_probe.h"
#include "mg_test_main.h"

MG_TEST_MAIN_ARGS(headless_probe_gui, int argc, char** argv) {
    return mg::test::runHeadlessProbe<QGuiApplication, QWindow>("headless_probe_gui", argc, argv);
}
