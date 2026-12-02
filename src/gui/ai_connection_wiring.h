#pragma once
// MG-590 wiring of the persistent AI connection status into a studio window (kept out of studio_shell.cpp so the shell
// gains one call): installs the ConnectionStatusIndicator as a permanent status-bar widget, posts its announcements to
// the window's MG-537 alert center, feeds it from the provider factory's outcome observer (every real send reports its
// start and outcome; events are queued to the window's thread) and runs the Retry check of the SAME provider: the
// loopback model list for a local server (nothing leaves the computer), the injected checker for Claude (MG-587 seam;
// without one the next AI request reports the outcome). Never resends a request and never switches provider.
#include <QObject>
#include <QPointer>
#include <QString>
#include <functional>

#include "midigenesis/ai/provider.h"
#include "connection_status_indicator.h"
#include "midigenesis/qt/provider_factory.h"

namespace mg::gui {

class MainWindow;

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

    ConnectionStatusIndicator* indicator() const { return indicator_; }
    // MG-587 seam: the Claude connection check (for example the models list with the stored key).
    void setClaudeChecker(Checker c) { claudeChecker_ = std::move(c); }
    // Test seam: replaces the local check (default: listCompatibleModels on the saved loopback endpoint).
    void setLocalChecker(Checker c) { localChecker_ = std::move(c); }
    // Applies one factory outcome (normally queued from the observer); public for tests.
    void apply(const qt::ChainOutcome& o);
    int checksStarted() const { return checks_; }

private:
    void runCheck(int providerKind);
    CheckResult localCheck() const;

    QPointer<MainWindow> window_;
    QString settingsFile_;
    QPointer<ConnectionStatusIndicator> indicator_;
    Checker claudeChecker_;
    Checker localChecker_;
    int checks_ = 0;
};

// Installs the wiring once per window (parented to it); returns the existing one when already installed.
AiConnectionWiring* installAiConnectionStatus(MainWindow* window, const QString& settingsFile);

}  // namespace mg::gui
