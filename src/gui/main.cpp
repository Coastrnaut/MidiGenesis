#include <QApplication>
#include <QStatusBar>
#include <QStringList>
#include <QTimer>
#include <string>
#include <vector>

#include "mainwindow.h"
#include "midigenesis/core/jobs.h"
#include "midigenesis/shell/integration.h"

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
    // MG-406: the shell. Studio 2.0 by default since the parity gate passed (docs/round3/ux/shell-parity.md);
    // --shell=classic (or --shell classic) starts the classic studio; an unknown name starts the default and says so.
    std::vector<std::string> rest;
    for (int i = 1; i < args.size(); ++i) rest.push_back(args.at(i).toStdString());
    const mg::shell::ShellChoice choice = mg::shell::chooseShell(rest);
    opt.shell = QString::fromStdString(choice.shell);
    auto w = mg::gui::MainWindow::launch(opt, smokeTest);
    if (choice.unknown && w) w->statusBar()->showMessage(QString::fromStdString(mg::shell::unknownShellMessage(choice)));
    if (smokeTest) QTimer::singleShot(200, &app, &QApplication::quit);
    return app.exec();
}
