#include <QApplication>
#include <QStringList>
#include <QTimer>

#include "mainwindow.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("MidiGenesis Studio");
    QApplication::setOrganizationName("MidiGenesis");
    QApplication::setApplicationVersion(MIDIGENESIS_VERSION);
    // --smoke-test: start, show the window, exit 0 (used by CTest startup check). It never prompts, so the
    // recovery-journal offer is skipped in that mode only.
    const bool smokeTest = QApplication::arguments().contains("--smoke-test");
    auto w = mg::gui::MainWindow::launch(mg::gui::MainWindow::Options{}, smokeTest);
    if (smokeTest) QTimer::singleShot(200, &app, &QApplication::quit);
    return app.exec();
}
