// governance.qt_tests_headless probe of mg_studio_tests (see headless_probe.h).
#include <QApplication>
#include <QWidget>

#include "headless_probe.h"
#include "mg_test_main.h"

MG_TEST_MAIN_ARGS(headless_probe_widgets, int argc, char** argv) {
    return mg::test::runHeadlessProbe<QApplication, QWidget>("headless_probe_widgets", argc, argv);
}
