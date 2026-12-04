// Trivial Qt programs for governance.qt_tests_headless (tests/qt_headless.cmake): headless_probe_gui (mg_qt_tests,
// QGuiApplication + QWindow) and headless_probe_widgets (mg_studio_tests, QApplication + QWidget). Each builds its
// application object and shows a top-level window, the way a test or tool does, and prints the platform it got. Run
// directly from a shell it must stay headless (tests/support/mg_headless.h): the offscreen platform never creates a
// native window. The driver (qt_headless_check.cpp) checks the exit, the output and that no visible window appeared.
#pragma once

#include <cstdio>

#include <QByteArray>
#include <QCoreApplication>
#include <QTimer>

namespace mg::test {

template <typename App, typename Window>
int runHeadlessProbe(const char* name, int argc, char** argv) {
    App app(argc, argv);
    Window window;
    window.resize(320, 200);
    window.show();
    QTimer::singleShot(100, &app, &QCoreApplication::quit);
    const int rc = app.exec();
    std::printf("%s: platform=%s QT_PLUGIN_PATH=%s exit=%d\n", name, App::platformName().toLocal8Bit().constData(),
                qgetenv("QT_PLUGIN_PATH").constData(), rc);
    std::fflush(stdout);
    return rc;
}

}  // namespace mg::test
