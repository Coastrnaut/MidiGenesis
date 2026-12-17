#include <QApplication>
#include <QSettings>
#include <QStatusBar>
#include <QStringList>
#include <QTimer>
#include <cstdio>
#include <string>
#include <vector>

#include "experiment_monitor_panel.h"
#include "mainwindow.h"
#include "online_offer_store.h"
#include "studio_shell.h"
#include "midigenesis/ai/online_offer.h"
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
    // MG-585 --smoke-offer-pending: the smoke start with the AI offer pending (nothing accepted). It prints the
    // online-offer policy state line on stdout and stays up 1.5 s so `mg_repo_check offline-probe pre-acceptance` can prove
    // that no outbound connection is opened before the person accepts. The stored choice is read, never written.
    const bool offerPending = QApplication::arguments().contains("--smoke-offer-pending");
    // --smoke-window (package smoke on every platform, owner 2026-12-08): the --smoke-test start, then one line on stdout
    // proving the main window was shown through the native platform plugin, exit 0 (1 when no visible window).
    const bool smokeWindow = QApplication::arguments().contains("--smoke-window");
    const bool smokeTest = offerPending || smokeWindow || QApplication::arguments().contains("--smoke-test");
    // MG-3635 (F26): --monitor <experiment folder> opens the experiment monitor workspace on its own: run queue, title
    // details, revision tree, protected diffs, score explanations, evidence and the two safe controls (cancel, roll
    // back). It reads the folder on worker threads every 5 s and opens no song.
    if (const auto m = QApplication::arguments().indexOf("--monitor"); m >= 0 && m + 1 < QApplication::arguments().size()) {
        auto source = std::make_shared<mg::gui::monitor::FolderMonitorSource>(QApplication::arguments().at(m + 1).toStdWString());
        mg::gui::ExperimentMonitorPanel monitor(source);
        monitor.setWindowTitle(QStringLiteral("MidiGenesis experiment monitor"));
        monitor.resize(1100, 750);
        monitor.show();
        monitor.refresh();
        monitor.setAutoRefresh(5000);
        if (smokeTest) QTimer::singleShot(200, &app, &QApplication::quit);
        return app.exec();
    }
    mg::gui::MainWindow::Options opt;
    // MG-327 migration flag: --workspace <folder> opens (or creates) a song workspace instead of the legacy document.
    const QStringList args = QApplication::arguments();
    if (const auto i = args.indexOf("--workspace"); i >= 0 && i + 1 < args.size()) opt.workspaceDir = args.at(i + 1);
    // MG-406: the shell. Studio 2.0 by default since the parity gate passed (docs/lab/engineering/rounds/round3/performance/measured-results.md);
    // --shell=classic (or --shell classic) starts the classic studio; an unknown name starts the default and says so.
    std::vector<std::string> rest;
    for (int i = 1; i < args.size(); ++i) rest.push_back(args.at(i).toStdString());
    const mg::shell::ShellChoice choice = mg::shell::chooseShell(rest);
    opt.shell = QString::fromStdString(choice.shell);
    auto w = mg::gui::MainWindow::launch(opt, smokeTest);
    if (choice.unknown && w) w->statusBar()->showMessage(QString::fromStdString(mg::shell::unknownShellMessage(choice)));
    mg::gui::StudioShell* studio = w ? w->studioShell() : nullptr;
    if (offerPending) {
        // MG-586: the start screen is shown with the offer pending (never accepted) so the probe covers it.
        if (studio) (void)studio->openStartScreen();
        const QSettings settings;
        const std::string state = studio ? studio->onlineOffer().stateLine()
                                         : mg::ai::OnlineOfferPolicy(mg::gui::loadOfferChoice(settings)).stateLine();
        std::printf("%s\n", state.c_str());
        std::fflush(stdout);
        QTimer::singleShot(1500, &app, &QApplication::quit);
    } else if (smokeWindow) {
        QTimer::singleShot(1000, &app, [&app, w = w.get()] {
            const bool shown = w && w->isVisible();
            std::printf("main window shown: %s title=\"%s\" qpa=%s\n", shown ? "yes" : "no",
                        w ? w->windowTitle().toUtf8().constData() : "", QApplication::platformName().toUtf8().constData());
            std::fflush(stdout);
            app.exit(shown ? 0 : 1);
        });
    } else if (smokeTest) {
        QTimer::singleShot(200, &app, &QApplication::quit);
    } else if (studio) {
        // MG-586: the start screen on launch when no song is open (and "don't show again" is not set). Queued after the
        // recovery offer that launch() queued first, so a restored song suppresses it.
        QTimer::singleShot(0, studio, [studio] { (void)studio->showStartScreenOnLaunch(false); });
    }
    return app.exec();
}
