#pragma once
// MG-590 wiring of the persistent AI connection status into a studio window (kept out of studio_shell.cpp so the shell
// gains one call): installs the ConnectionStatusIndicator as a permanent status-bar widget, posts its announcements to
// the window's MG-537 alert center, feeds it from the provider factory's outcome observer (every real send reports its
// start and outcome; events are queued to the window's thread) and runs the Retry check of the SAME provider: the
// loopback model list for a local server (nothing leaves the computer), the injected checker for Claude (MG-587 seam;
// without one the next AI request reports the outcome). Never resends a request and never switches provider.
// MG-591: an "AI settings" button next to the status opens the AI settings page (one per window, non-modal).
#include <QObject>
#include <QPointer>
#include <QString>
#include <functional>

#include "midigenesis/ai/provider.h"
#include "connection_status_indicator.h"
#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/provider_factory.h"

namespace mg::gui {

class MainWindow;
class AiSettingsPage;

class AiConnectionWiring : public QObject {
    Q_OBJECT
public:
    // Result of a connection check: ok with the model, or the typed failure.
    struct CheckResult {
        bool ok = false;
        std::string model;
        mg::ai::ProviderFailure failure;
    };
    // Runs on a worker thread; must not resend any request.
    using Checker = std::function<CheckResult()>;

    // `settingsFile`: the window's provider settings (INI file; empty = the user's QSettings).
    AiConnectionWiring(MainWindow* window, QString settingsFile);
    ~AiConnectionWiring() override;
    bool eventFilter(QObject* watched, QEvent* event) override;  // MG-2559: notes the editor in use

    ConnectionStatusIndicator* indicator() const { return indicator_; }
    // MG-587 seam: the Claude connection check (for example the models list with the stored key).
    void setClaudeChecker(Checker c) { claudeChecker_ = std::move(c); }
    // MG-4286: used while no checker is set; asked on this thread for a new checker at every Retry, so that the check follows
    // the account chosen by then.
    void setClaudeCheckerSource(std::function<Checker()> s) { claudeCheckerSource_ = std::move(s); }
    // Test seam: replaces the local check (default: listCompatibleModels on the saved loopback endpoint).
    void setLocalChecker(Checker c) { localChecker_ = std::move(c); }
    // Applies one factory outcome (normally queued from the observer); public for tests.
    void apply(const qt::ChainOutcome& o);
    // MG-4866: whether the cost limit of the Claude API had no room for the last request of the AI panel.
    void panelLimitReached(bool reached);
    int checksStarted() const { return checks_; }
    // MG-4558: reads the open song folder's requests with no known outcome (uncertain attempts of every budget period,
    // never resent) and shows their count in the status. Run at folder open, at each connection status change and
    // after the person settles attempts; 0 without a song folder. Reads only; sends nothing.
    void refreshUncertainCount();

    // MG-591: opens (or raises) the AI settings page in a non-modal window; the page uses the window's settings file.
    AiSettingsPage* openAiSettings();
    // MG-601: a new AI settings page with this wiring's seams (key tester, detection runner, settings file, alerts),
    // for the Settings window's AI section. When a Settings window is installed, openAiSettings() opens Settings > AI
    // and returns that page (one AI settings path).
    AiSettingsPage* createAiSettingsPage(QWidget* parent);
    // Seams for the page: the key check (MG-587) and the local detection runner (tests inject a scripted one).
    void setKeyTester(qt::KeyTester t) { keyTester_ = std::move(t); }
    void setDetectRunner(qt::LocalDetectService::Runner r) { detectRunner_ = std::move(r); }
    // MG-2576: what the settings AI section's "Connect AI..." button starts (empty: the page has no such button).
    void setConnectAi(std::function<void()> f) { connectAi_ = std::move(f); }
    // Round 4 integration: the window's credential store for the page (null = Windows Credential Manager).
    void setCredentialStore(std::shared_ptr<qt::CredentialStore> s) { store_ = std::move(s); }
    // MG-3588: the window's Claude Code (subscription) route, created on first use: its settings live beside the
    // provider settings file (claude-cli/cli-route.json; the per-user app data folder when that is empty) and the proof
    // budget in the same folder. Opt-in; announced in the status when chosen and found. Tests may set their own.
    std::shared_ptr<qt::CliStudioRoute> cliRoute();
    // Also installs the verb panel's backend over this route (MG-3589 T016 join).
    void setCliRoute(std::shared_ptr<qt::CliStudioRoute> r);
    // MG-5228: tries the kept call record of the Claude Code route once more; makes no route.
    void saveKeptCliRecord();
    // Announces the route in the status when it is chosen and its program is known; returns the announcement.
    QString announceCliRoute();

signals:
    // The AI settings page changed the provider settings (key, local connection, detected model).
    void providerSettingsChanged();

private:
    void runCheck(int providerKind);
    CheckResult localCheck() const;
    // MG-2559: the piano roll, the arrangement timeline, the track panel or the MGL editor that `w` is or lies in; else null.
    QWidget* editorOf(QWidget* w) const;
    void returnToEditing();
    void tellBackToEditing(const QString& newerMessage);

    QPointer<MainWindow> window_;
    QString settingsFile_;
    QPointer<ConnectionStatusIndicator> indicator_;
    Checker claudeChecker_;
    std::function<Checker()> claudeCheckerSource_;
    Checker localChecker_;
    int checks_ = 0;
    // MG-2559: where the keyboard was in the editor in use. An editor that is only passed with Tab counts when no other was used.
    QPointer<QWidget> usedEditor_, passedEditor_;
    QPointer<QWidget> returnedTo_;  // the focus went back here from Retry and the check has not ended yet
    QString checkingMessage_;       // the status line when the check began
    qt::KeyTester keyTester_;
    qt::LocalDetectService::Runner detectRunner_;
    std::function<void()> connectAi_;
    std::shared_ptr<qt::CredentialStore> store_;
    std::shared_ptr<qt::CliStudioRoute> cliRoute_;
    QPointer<QWidget> settingsWindow_;
    QPointer<AiSettingsPage> settingsPage_;
};

// Installs the wiring once per window (parented to it); returns the existing one when already installed.
AiConnectionWiring* installAiConnectionStatus(MainWindow* window, const QString& settingsFile);

}  // namespace mg::gui
