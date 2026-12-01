#pragma once
// MG-458 milestone settings: the person chooses guided, collaborative (with milestones) or autonomous (with limits and an
// acceptance policy) for a song session and reads, before applying, the explicit permission statements of that choice
// ("Allowed: ..." / "Not allowed: ..."). Applying stores a numbered policy version through mg::orch::RunPolicyService;
// the status says how many tasks the change applies to and which running tasks keep their earlier policy (a change
// applies to future tasks only). Read-only projects and closed sessions show the current policy with changes disabled
// and the reason. No database access here; nothing is sent, started or composed by this panel.
#include <QWidget>
#include <optional>

#include "midigenesis/orchestration/run_policy.h"

class QButtonGroup;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QTableWidget;

namespace mg::gui {

class RunPolicyPanel : public QWidget {
    Q_OBJECT
public:
    explicit RunPolicyPanel(mg::orch::RunPolicyService& policy, QWidget* parent = nullptr);

    // The session and its plan (for the suggested milestones and plan keys).
    void setSession(const mg::ws::SessionId& session, const mg::orch::TaskGraph& plan);
    void setReadOnly(bool readOnly, const QString& reason);
    void refresh();

    // Actions (also bound to the controls).
    void setMode(mg::ws::SessionMode mode);
    void suggestMilestones();
    bool apply();

    mg::orch::RunPolicy editedPolicy() const;
    QStringList statementTexts() const;  // as shown: "Allowed: ..." / "Not allowed: ..."
    QString currentText() const;
    QString statusText() const;

signals:
    void policyApplied(quint32 version);

private:
    void loadIntoControls(const mg::orch::RunPolicy& p);
    void updatePreview();
    void updateEnabled();
    void setStatus(const QString& text);

    mg::orch::RunPolicyService& policy_;
    std::optional<mg::ws::SessionId> session_;
    mg::orch::TaskGraph plan_;
    bool readOnly_ = false;
    QString readOnlyReason_;

    QButtonGroup* modes_ = nullptr;
    QRadioButton* guided_ = nullptr;
    QRadioButton* collaborative_ = nullptr;
    QRadioButton* autonomous_ = nullptr;
    QTableWidget* milestones_ = nullptr;
    QPushButton* suggest_ = nullptr;
    QSpinBox* maxRequests_ = nullptr;
    QSpinBox* maxMinutes_ = nullptr;
    QSpinBox* maxCost_ = nullptr;
    QComboBox* acceptance_ = nullptr;
    QListWidget* statements_ = nullptr;
    QPushButton* apply_ = nullptr;
    QLabel* current_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
