#pragma once
// MG-461 provider handoff dialog: the person picks the unfinished tasks of a role (or every role) and a target - another
// provider profile or offline work - and sees, before deciding, what would move and what stays (done tasks are never
// sent again; tasks in progress or with an unknown request outcome stay), the exact structured context the new provider
// would work from (durable song state, not an earlier conversation), whether consent is needed and the session budget
// check. "Hand off" runs the host's consent check for a provider target (the MG-486 gate; declining changes nothing),
// then mg::orch::applyHandoff, which rechecks consent and budget and reassigns through MG-494. Nothing is sent and no
// task is restarted by this dialog. No database access here.
#include <QDialog>
#include <functional>
#include <optional>

#include "midigenesis/orchestration/provider_handoff.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class ProviderHandoffDialog : public QDialog {
    Q_OBJECT
public:
    // Called with the target when the person presses Hand off and the target is a provider; returns true only when the
    // consent check for that provider and model succeeded. Default: no consent gate available -> false.
    using ConsentCheck = std::function<bool(const mg::orch::HandoffTarget& target)>;

    ProviderHandoffDialog(mg::ws::WorkspaceService& song, mg::orch::SessionService& sessions, QWidget* parent = nullptr);

    void setSession(const mg::ws::SessionId& session, const QString& budgetLabel);
    // Targets offered (offline is always offered first).
    void setTargets(const std::vector<mg::orch::HandoffTarget>& targets);
    void setConsentCheck(ConsentCheck c) { consent_ = std::move(c); }
    void setReadOnly(bool readOnly, const QString& reason);

    void selectRole(const QString& role);  // "" = every role
    void selectTarget(int index);
    void refreshPreview();
    bool handOff();

    QString contextPreview() const;
    QString budgetText() const;
    QString statusText() const;
    int taskRows() const;
    QString taskText(int row, int column) const;  // columns: task, state, current provider, action
    std::optional<mg::orch::HandoffPreview> preview() const { return preview_; }

private:
    mg::orch::HandoffScope scope() const;
    std::optional<mg::orch::HandoffTarget> target() const;
    void setStatus(const QString& text);

    mg::ws::WorkspaceService& song_;
    mg::orch::SessionService& sessions_;
    std::optional<mg::ws::SessionId> session_;
    QString budgetLabel_;
    std::vector<mg::orch::HandoffTarget> targets_;
    ConsentCheck consent_;
    bool readOnly_ = false;
    QString readOnlyReason_;
    std::optional<mg::orch::HandoffPreview> preview_;

    QComboBox* role_ = nullptr;
    QComboBox* target_ = nullptr;
    QTableWidget* tasks_ = nullptr;
    QPlainTextEdit* context_ = nullptr;
    QLabel* consentNote_ = nullptr;
    QLabel* budget_ = nullptr;
    QPushButton* handOff_ = nullptr;
    QPushButton* close_ = nullptr;
    QLabel* status_ = nullptr;
};

// MG-1289: opens the handoff for one song session from the failure notice: every role, Offline selected (the first
// target; no provider target is offered on this path), preview refreshed. The dialog is non-modal and deleted on close.
ProviderHandoffDialog* openOfflineHandoff(mg::ws::WorkspaceService& song, mg::orch::SessionService& sessions,
                                          const mg::ws::SessionId& session, QWidget* parent);

}  // namespace mg::gui
