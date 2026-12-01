#include <QApplication>
#include <QStringList>
#include <QTimer>

#include "mainwindow.h"
#include "midigenesis/core/jobs.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    mg::jobs::registerUiThread();  // MG-547: the transport refuses and generation is recorded on this thread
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
    // MG-393 migration flag: --shell=studio2 (or --shell studio2) opens the Studio 2.0 shell; classic is the default.
    for (int i = 1; i < args.size(); ++i) {
        if (args.at(i).startsWith(QStringLiteral("--shell="))) opt.shell = args.at(i).mid(8);
        else if (args.at(i) == QStringLiteral("--shell") && i + 1 < args.size()) opt.shell = args.at(i + 1);
    }
    auto w = mg::gui::MainWindow::launch(opt, smokeTest);
    if (smokeTest) QTimer::singleShot(200, &app, &QApplication::quit);
    return app.exec();
}
