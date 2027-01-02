#include "studio_start.h"

#include <QApplication>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>
#include <cstdio>
#include <string>
#include <vector>

#include "experiment_monitor_panel.h"
#include "mainwindow.h"
#include "online_offer_store.h"
#include "pianoroll_accel.h"
#include "roll_smoke.h"
#include "studio_shell.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/shell/integration.h"

namespace mg::gui {
namespace {
// MG-5234: --profile <folder>, before anything asks for a setting, a folder or a key. False: refused, and said why.
bool useOwnProfile(const QStringList& args, bool smokeTest, const StudioStartHooks& hooks) {
    const auto refuse = [&](const Error& e) {
        const QString text = QStringLiteral("midigenesis_studio: %1 [%2]").arg(QString::fromStdString(e.message), QString::fromStdString(e.code));
        std::fprintf(stderr, "%s\n", text.toUtf8().constData());
        std::fflush(stderr);
        if (hooks.refused) hooks.refused(text, !smokeTest);
        else if (!smokeTest)  // gate 12 list, B4: the box leaves out the program name and the code; the command line keeps them
            QMessageBox::critical(nullptr, QApplication::applicationName(), QString::fromStdString(e.message));
        return false;
    };
    const auto folder = qt::profileFolderFromArguments(args);
    if (!folder) return refuse(folder.error());
    if (!folder.value()) return true;
    const auto profile = qt::openStudioProfile(*folder.value());
    if (!profile) return refuse(profile.error());
    qt::useStudioProfile(profile.value());
    return true;
}
}  // namespace

int runStudio(QApplication& app, const QStringList& args, const StudioStartHooks& hooks) {
    // --smoke-test: start, show the window, exit 0 (used by CTest startup check). It never prompts, so the
    // recovery-journal offer is skipped in that mode only.
    // MG-585 --smoke-offer-pending: the smoke start with the AI offer pending (nothing accepted). It prints the
    // online-offer policy state line on stdout and stays up 1.5 s so `mg_repo_check offline-probe pre-acceptance` can prove
    // that no outbound connection is opened before the person accepts. The stored choice is read, never written.
    const bool offerPending = args.contains("--smoke-offer-pending");
    // --smoke-window (package smoke on every platform, owner 2026-12-08): the --smoke-test start, then one line on stdout
    // proving the main window was shown through the native platform plugin, exit 0 (1 when no visible window).
    const bool smokeWindow = args.contains("--smoke-window");
    // MG-2329 --smoke-roll: the smoke start that opens the piano roll and exits 0 only when it drew in software (roll_smoke.h).
    // --no-gl (for a person with a broken graphics driver too): no OpenGL context for the whole start; nothing is stored.
    const bool smokeRoll = args.contains("--smoke-roll");
    setOpenGlTurnedOff(args.contains("--no-gl"));
    const bool smokeTest = offerPending || smokeWindow || smokeRoll || args.contains("--smoke-test");
    if (!useOwnProfile(args, smokeTest, hooks)) return 2;
    // MG-3635 (F26): --monitor <experiment folder> opens the experiment monitor workspace on its own: run queue, title
    // details, revision tree, protected diffs, score explanations, evidence and the two safe controls (cancel, roll
    // back). It reads the folder on worker threads every 5 s and opens no song.
    if (const auto m = args.indexOf("--monitor"); m >= 0 && m + 1 < args.size()) {
        auto source = std::make_shared<mg::monitor::FolderMonitorSource>(args.at(m + 1).toStdWString());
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
    if (const qt::StudioProfile* own = qt::studioProfile()) {
        opt.settingsFile = own->settingsFile;
        opt.credentialStore = own->keys;
    }
    // MG-327 migration flag: --workspace <folder> opens a song workspace (MG-4856: it never makes one) instead of the legacy document.
    if (const auto i = args.indexOf("--workspace"); i >= 0 && i + 1 < args.size()) opt.workspaceDir = args.at(i + 1);
    // MG-406: the shell. Studio 2.0 by default since the parity gate passed (docs/lab/engineering/rounds/round3/performance/measured-results.md);
    // --shell=classic (or --shell classic) starts the classic studio; an unknown name starts the default and says so.
    std::vector<std::string> rest;
    for (int i = 1; i < args.size(); ++i) rest.push_back(args.at(i).toStdString());
    const mg::shell::ShellChoice choice = mg::shell::chooseShell(rest);
    opt.shell = QString::fromStdString(choice.shell);
    auto w = mg::gui::MainWindow::launch(opt, smokeTest);
    if (choice.unknown && w) w->statusBar()->showMessage(QString::fromStdString(mg::shell::unknownShellMessage(choice)));
    if (hooks.opened && w) hooks.opened(*w);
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
            if (const qt::StudioProfile* own = qt::studioProfile()) std::printf("own profile: %s\n", own->folder.toUtf8().constData());
            std::fflush(stdout);
            app.exit(shown ? 0 : 1);
        });
    } else if (smokeRoll) {
        QTimer::singleShot(200, &app, [&app, w = w.get()] { app.exit(runRollSmoke(w)); });
    } else if (smokeTest) {
        QTimer::singleShot(200, &app, &QApplication::quit);
    } else if (studio) {
        // MG-586: the start screen on launch when no song is open (and "don't show again" is not set). Queued after the
        // recovery offer that launch() queued first, so a restored song suppresses it.
        QTimer::singleShot(0, studio, [studio] { (void)studio->showStartScreenOnLaunch(false); });
    }
    return app.exec();
}

}  // namespace mg::gui
