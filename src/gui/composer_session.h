#pragma once
// Composer session panel (MG-221): the studio front end of the MG-218 coordinator. Starts a session from a brief (lead
// composer plan first) or from the current MGL plan, runs it off the GUI thread, shows the plan and role order, findings
// with bars and tracks, every proposal with its merge decision, footprint and pending id, the run log and budget usage,
// and lets the user approve or reject each staged change. Approval and rejection go through the MG-202 composition state
// (the coordinator never approves); an approved change replaces the studio composition as one undo step. Cancel stops
// the session before the next role. Offline by default: a provider is used only when the user ticks "Use the selected
// provider" and, for providers that require consent, only after an MG-171 consent grant; without consent the session
// runs offline and says so. Every control has an accessible name. All composition logic stays in mg_core.
#include <QFutureWatcher>
#include <QWidget>
#include <functional>
#include <memory>

#include "document.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/qt/consent.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace mg::gui {

class ComposerSessionPanel : public QWidget {
    Q_OBJECT
public:
    // What the studio offers when the user asks for provider use. `provider` null = unavailable (reason in `unavailable`).
    struct ProviderAccess {
        std::shared_ptr<ai::ModelProvider> provider;
        qt::ConsentRequest request;  // used when the provider requires consent
        QString unavailable;
    };
    using ProviderSupplier = std::function<ProviderAccess()>;
    using ConsentPrompter = std::function<qt::ConsentScope(const qt::ConsentRequest&)>;

    explicit ComposerSessionPanel(StudioDocument* doc, QWidget* parent = nullptr);
    ~ComposerSessionPanel() override;

    void setPlanSupplier(std::function<QString()> f) { planSupplier_ = std::move(f); }
    void setProviderSupplier(ProviderSupplier f) { providerSupplier_ = std::move(f); }
    void setConsent(qt::ConsentStore* store, ConsentPrompter prompter) {
        consentStore_ = store;
        consentPrompter_ = std::move(prompter);
    }

    // Actions (the buttons call these). Return false when refused (reason in statusText()).
    bool startFromBrief();
    bool startFromPlan();
    void cancel();
    bool approveRow(int row);  // proposals table row
    bool rejectRow(int row);
    bool isRunning() const;

    QString statusText() const;
    QString providerModeText() const;  // "offline" or the provider label in use
    const orch::Coordinator* coordinator() const { return coordinator_.get(); }
    const orch::CompositionState* state() const { return state_.get(); }

    // Controls (tests and accessibility checks)
    QComboBox* genreBox() const { return genre_; }
    QSpinBox* durationBox() const { return duration_; }
    QSpinBox* seedBox() const { return seed_; }
    QSpinBox* stepsBox() const { return steps_; }
    QSpinBox* callsBox() const { return calls_; }
    QCheckBox* providerCheck() const { return useProvider_; }
    QPushButton* briefButton() const { return startBrief_; }
    QPushButton* planButton() const { return startPlan_; }
    QPushButton* cancelButton() const { return cancel_; }
    QPushButton* approveButton() const { return approve_; }
    QPushButton* rejectButton() const { return reject_; }
    QTableWidget* proposalsTable() const { return proposals_; }
    QTableWidget* findingsTable() const { return findings_; }
    QPlainTextEdit* logView() const { return log_; }
    QLabel* budgetLabel() const { return budget_; }
    QLabel* planLabel() const { return plan_; }

signals:
    void sessionUpdated();  // after every run, approval, rejection or cancellation

private:
    StudioDocument* doc_;
    std::function<QString()> planSupplier_;
    ProviderSupplier providerSupplier_;
    qt::ConsentStore* consentStore_ = nullptr;
    ConsentPrompter consentPrompter_;

    std::unique_ptr<orch::CompositionState> state_;
    std::unique_ptr<orch::Coordinator> coordinator_;
    std::shared_ptr<ai::ModelProvider> provider_;          // the provider chain in use (null = offline)
    std::shared_ptr<qt::ConsentGatedProvider> gated_;      // consent gate around provider_ when required
    std::shared_ptr<ai::ModelProvider> innerProvider_;
    QFutureWatcher<void>* watcher_;
    QString status_, providerMode_ = "offline";
    QString note_;  // outcome of the last approve/reject, prefixed to the status after the refresh
    QString docBase_;  // MG-327: document revision token the session's approvals are prepared against

    QComboBox* genre_;
    QSpinBox *duration_, *seed_, *steps_, *calls_;
    QCheckBox* useProvider_;
    QPushButton *startBrief_, *startPlan_, *cancel_, *approve_, *reject_;
    QTableWidget *proposals_, *findings_;
    QPlainTextEdit* log_;
    QLabel *budget_, *plan_, *statusLabel_;

    bool start(mgl::Project project, std::optional<orch::CompositionBrief> brief);
    void chooseProvider(orch::SessionConfig& cfg);
    void runAsync();
    void afterDecision();
    void refreshViews();
    void setStatus(const QString& s);
};

}  // namespace mg::gui
