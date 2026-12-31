#pragma once
// MG-587 "Connect Claude": one masked API key field, the consent statement and one Connect button. Connect checks the key
// with the official model list on a worker thread (cancellable), then, on this thread, stores the key in the Windows
// Credential Manager, records the consent, selects the newest Opus and writes the Claude provider profile; the status
// line then reads "Connected: <model>". The key is never echoed, logged or shown again. When the key can use no Opus
// model, the dialog says so and offers the best available model behind a second, explicit button. Connect is not the
// dialog's default button (as in the MG-171 consent dialog, Enter never grants network consent). Entry point for the
// Advanced section (MG-588) shows every derived parameter with its source and lets the person override it. Entry point
// for the Round 4 start screen (MG-585/586): ConnectClaudeDialog::forStudio(parent) or the port constructor (tests).
#include <QDialog>
#include <QFutureWatcher>
#include <QString>
#include <atomic>
#include <memory>

#include "midigenesis/ai/claude_connect.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QToolButton;

namespace mg::qt {
class ProviderParameterStore;
}

namespace mg::gui {

class ProviderParametersPanel;

class ConnectClaudeDialog : public QDialog {
    Q_OBJECT
public:
    ConnectClaudeDialog(std::shared_ptr<mg::ai::ClaudeModelsPort> models, std::shared_ptr<mg::ai::ClaudeConnectCommitPort> commit,
                        QWidget* parent = nullptr);
    ~ConnectClaudeDialog() override;
    // The studio wiring: official API through the guarded transport, Windows Credential Manager, the per-user consent
    // store and provider settings.
    static ConnectClaudeDialog* forStudio(QWidget* parent = nullptr);

    void startConnect();       // = the Connect button
    void acceptOffered();      // = "Use <model>" after a no-Opus result
    void keepForSession();     // MG-1302 = "Keep it for this session only" after the key store did not take the key; sends nothing
    bool isBusy() const { return busy_; }
    QString statusText() const;
    bool isConnected() const { return connected_; }
    const mg::ai::ConnectResult& lastResult() const { return last_; }
    static QString consentStatement();
    // MG-828 (R6-252): the local detection that ran before this step found no usable model. Shows its sentence in the
    // status line and offers "Open AI settings" and "Compose offline" next to the key field (neither contacts anything;
    // the key field and Connect keep working).
    void showLocalDetection(const QString& sentence);
    QPushButton* openAiSettingsButton() const { return openSettings_; }
    QPushButton* composeOfflineButton() const { return composeOffline_; }
    // MG-588: the Advanced section (every derived parameter with its source, overridable). Shown after a connect, or at
    // once when the store already holds a connected Claude model. forStudio() sets the per-user store.
    void setParameterStore(std::shared_ptr<qt::ProviderParameterStore> store);
    ProviderParametersPanel* parametersPanel() const { return panel_; }
    QToolButton* advancedToggle() const { return advanced_; }

public slots:
    void reject() override;  // Cancel/Escape/Stop: cancels a running check first (the dialog stays open)

signals:
    void connected(const QString& modelId, const QString& displayName);
    void attemptFinished(bool connected);  // after every attempt (success or typed failure)
    void openAiSettingsRequested();        // MG-828: "Open AI settings" after a not-ready local detection
    void composeOfflineRequested();        // MG-828: "Compose offline" after a not-ready local detection

private:
    void onChecked();
    void setBusy(bool busy);
    void showResult(const mg::ai::ConnectResult& r);
    void commitChecked(const mg::ai::ValidationOutcome& v, bool acceptAlternative, mg::ai::KeyCustody custody);
    void showCustody(bool shown);
    void leaveFor(void (ConnectClaudeDialog::*asked)());

    std::shared_ptr<mg::ai::ClaudeModelsPort> models_;
    std::shared_ptr<mg::ai::ClaudeConnectCommitPort> commit_;
    std::shared_ptr<std::atomic<bool>> cancel_;
    QFutureWatcher<mg::ai::ValidationOutcome> watcher_;
    mg::ai::ValidationOutcome pending_;  // a no-Opus outcome waiting for the second confirm
    mg::ai::ValidationOutcome refused_;  // MG-1302: the checked outcome whose key the key store did not take
    bool refusedAlternative_ = false;    // and whether the person had accepted another model than Opus for it
    mg::ai::ConnectResult last_;
    bool busy_ = false;
    bool connected_ = false;
    QLineEdit* key_ = nullptr;
    QLabel* consent_ = nullptr;
    QLabel* status_ = nullptr;
    QPushButton* connect_ = nullptr;
    QPushButton* useOffered_ = nullptr;
    QPushButton* close_ = nullptr;
    QPushButton* openSettings_ = nullptr;
    QPushButton* composeOffline_ = nullptr;
    QWidget* custody_ = nullptr;  // MG-1302: the three choices
    QPushButton* sessionOnly_ = nullptr;
    QPushButton* workOffline_ = nullptr;
    QPushButton* useLocal_ = nullptr;
    QToolButton* advanced_ = nullptr;
    ProviderParametersPanel* panel_ = nullptr;
    std::shared_ptr<qt::ProviderParameterStore> params_;
};

}  // namespace mg::gui
