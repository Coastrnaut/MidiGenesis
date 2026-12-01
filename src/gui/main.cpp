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
    mg::gui::MainWindow::Options opt;
    // MG-327 migration flag: --workspace <folder> opens (or creates) a song workspace instead of the legacy document.
    const QStringList args = QApplication::arguments();
    if (const auto i = args.indexOf("--workspace"); i >= 0 && i + 1 < args.size()) opt.workspaceDir = args.at(i + 1);
    auto w = mg::gui::MainWindow::launch(opt, smokeTest);
    if (smokeTest) QTimer::singleShot(200, &app, &QApplication::quit);
    return app.exec();
}
