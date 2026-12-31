#pragma once
// MG-591 AI settings page: one place to replace, test and remove the Claude key (Windows Credential Manager), set,
// detect (MG-589) and remove the local connection, and read "what is sent and to whom", generated from the actual
// payload policy (mg::ai::describeWhatIsSent). The key field is a password field that is cleared after every action;
// the key is never shown, logged or stored outside the credential store. Opening the page counts as the person's
// request to look for a local model (ProbeTrigger::AiSettingsOpened); nothing else is contacted until a button is
// pressed. Every outcome is text (never colour alone) and is also posted to the MG-537 alert center.
// Contract: specs/591-mg-591-key-and-account-management/contracts/ai-account.md.
// MG-3942: the page keeps the notice it shows and checks it against the current choices (MG-2356 noticeStaleIds) when
// shown, every 2 s while visible and on request; a difference is marked (never silently rewritten) until the person
// chooses Refresh notice. Text only: the check contacts nothing (specs/3942-mg-3942-studio-notice-refresh).
#include <QFutureWatcher>
#include <QStringList>
#include <QWidget>
#include <functional>
#include <memory>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/local_detect.h"

class QLabel;
class QTimer;
class QLineEdit;
class QCheckBox;
class QPushButton;
class QSpinBox;
class QPlainTextEdit;

namespace mg::gui {
class CliRouteSettingsPanel;
}

namespace mg::gui {

struct AiSettingsDeps {
    std::shared_ptr<qt::CredentialStore> store;           // null -> Windows Credential Manager
    QString settingsFile;                                 // empty -> the user's QSettings
    qt::KeyTester keyTester;                              // MG-587 seam (runs on a worker thread)
    qt::LocalDetectService::Runner detectRunner;          // empty -> qt::detectLocalModels (tests inject a scripted runner)
    std::function<mg::ai::PrivacyPolicy()> privacyPolicy; // empty -> qt::defaultPrivacyPolicy()
    std::function<void(const QString&, bool)> post;       // MG-537 alert center (text, assertive)
    bool detectOnOpen = true;                             // detect when the page is first shown
    // MG-3588: the studio's Claude Code (subscription) route; null: the page has no Claude Code section (unchanged).
    std::shared_ptr<qt::CliStudioRoute> cliRoute;
    // MG-2576: starts the studio's connect flow (the same as File > Connect AI); empty: no "Connect AI..." button.
    std::function<void()> connectAi;
};

class AiSettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit AiSettingsPage(AiSettingsDeps deps, QWidget* parent = nullptr);
    ~AiSettingsPage() override;

    // Actions (also the buttons). Each returns the status text it showed.
    QString replaceKey(const QString& key);
    QString testKey();  // asynchronous when a tester is set; the result arrives in keyStatus()
    QString removeKey();
    QString useStoredKey();  // MG-1302: the person confirms the stored key after a key that was kept for one session
    QString stopUsingKeyFile();  // MG-4823: forgets the chosen key file and its account; the file stays as it is
    QString saveLocalConnection();
    QString removeLocalConnection();
    bool detectLocalModel();   // starts detection (AiSettingsOpened); false when one is running
    QString useDetectedModel();
    // Fix 2026-12-03: pins a Claude model id for the next Connect (empty = the newest Opus available to the key).
    // Returns the status text it showed; an invalid id is refused and the stored pin is unchanged.
    QString setPinnedModel(const QString& id);
    // MG-1254: "this server accepts a GBNF grammar" and "constrain plans to the MGL grammar", saved at once.
    QString setGrammarOptions(bool serverAccepts, bool constrainPlans);

    QString keyStatus() const;
    QString localStatus() const;
    QString privacyText() const;
    const qt::ProviderSettings& settings() const { return settings_; }
    qt::LocalDetectService* detector() const { return detector_; }
    QPushButton* useDetectedButton() const { return useDetected_; }
    void refreshPrivacy();  // MG-4318: from the stored settings; also after a change in the Models panel
    // MG-3942: runs the check now and returns the changed line ids (core order); empty: the notice is current.
    QStringList checkNotice();
    QString noticeMark() const;  // empty while current
    static QString noticeLineName(const std::string& id);

signals:
    void settingsChanged();
    void keyTested(bool ok);

protected:
    void showEvent(QShowEvent* e) override;
    void hideEvent(QHideEvent* e) override;

private:
    void loadSettings();
    qt::ProviderSettings stored() const;         // MG-4318: every save starts from these, never from settings_
    void save(const qt::ProviderSettings& now);  // MG-4318: stored() with this step's change
    void showLocalConnection();
    void post(const QString& text, bool assertive);
    void refreshKeyState();
    QString keyFileInUse() const;             // MG-4823: its name; empty when requests do not use one
    QString claudeWithoutStoredKey() const;   // MG-4823
    void sayAboutKeys(const QString& text);   // MG-4823
    void onDetected(const qt::LocalDetectResult& r);

    AiSettingsDeps deps_;
    std::shared_ptr<qt::CredentialStore> store_;
    std::unique_ptr<qt::AiAccountService> account_;
    qt::ProviderSettings settings_;  // what the page shows as stored
    bool contextTyped_ = false;      // MG-4318: the person typed in the context length since it was last shown as stored
    int outputLimitRead_ = 0;        // MG-4318: when the page was opened, or as this page last set it
    qt::LocalDetectService* detector_ = nullptr;
    std::optional<qt::LocalModelOffer> offer_;
    void enableUseDetected(bool on);
    QString keyServer_;  // MG-4734: the server that needs its key and has one stored; the "use detected" button picks it
    bool lookForLocalModel(const QString& pickedServer);  // empty: a first look, without any key
    bool detectedOnce_ = false;
    QFutureWatcher<qt::KeyTestResult>* keyTest_ = nullptr;  // FR-010: the destructor waits for a running test

    QLineEdit* key_ = nullptr;
    QLabel* keyState_ = nullptr;
    QLabel* keyStatus_ = nullptr;
    QPushButton* useStored_ = nullptr;  // MG-1302; shown while a stored key waits for the person's yes
    QPushButton* stopFile_ = nullptr;  // MG-4823; shown while a key file is in use
    QString saidAbout_;                // MG-4823: the keys that the message in keyStatus_ speaks of
    QLineEdit* pin_ = nullptr;
    QLabel* pinStatus_ = nullptr;  // MG-4318
    QLineEdit* endpoint_ = nullptr;
    QLineEdit* model_ = nullptr;
    QSpinBox* context_ = nullptr;
    QLabel* localStatus_ = nullptr;
    QPushButton* useDetected_ = nullptr;
    QPlainTextEdit* privacy_ = nullptr;
    mg::ai::PrivacySummary shown_;   // MG-3942: the notice on screen
    QStringList announced_;          // the changed lines last posted to the alert center
    QLabel* noticeMark_ = nullptr;
    QPushButton* refreshNotice_ = nullptr;
    QTimer* noticeTimer_ = nullptr;
    QCheckBox* grammarServer_ = nullptr;   // MG-1254
    QCheckBox* grammarPlans_ = nullptr;    // MG-1254
    void showGrammarOptions();
    CliRouteSettingsPanel* cli_ = nullptr;  // MG-3588; null without deps.cliRoute

public:
    CliRouteSettingsPanel* cliPanel() const { return cli_; }
};

}  // namespace mg::gui
