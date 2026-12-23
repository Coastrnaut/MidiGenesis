#pragma once
// MG-454 approval inbox panel: every plan, candidate and milestone waiting for the person, sorted by stage and musical
// scope, each row described in words (stage, kind, region, role, source, stale state) so nothing depends on colour.
// Approve (Alt+A), Reject (Alt+R) and Compare (Alt+C) act on the selected row; decisions are the durable mode decisions
// of the workspace (person only) and the list is re-read after each one. Compare shows the selected candidate against
// its base, or against a second candidate of the same task chosen with "Compare with". MG-1454: Preview replacement
// (Alt+P) carries a stale candidate onto the newest version, or names why it cannot. MG-2468: in a guided session every
// candidate row shows its offline analysis without a click; Edit candidate (Alt+I) opens the candidate in an "Edit
// candidate" dialog with the piano roll on a copy (Save stores the person's edit on the candidate's own draft branch,
// never on the song); Discard edit (Alt+Y) marks the selected undecided edit rejected. Approve acts on an edit as on any
// candidate. A row whose analysis failed can be rejected but not approved.
// Shown in the composer tabs (Approvals).
#include <functional>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <memory>
#include <optional>
#include <vector>

#include "midigenesis/orchestration/approval_inbox.h"

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTreeWidget;
class QComboBox;

namespace mg::gui {

class ApprovalInboxPanel : public QWidget {
    Q_OBJECT
public:
    ApprovalInboxPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent = nullptr);

    void refresh();
    void refreshKeepingSelection();  // MG-4400: new answers arrived; the item the person looks at stays selected
    // MG-4132 FR-007: stores the person's pending edits before an approval writes the song; returns why they could not
    // be stored, and then nothing is decided. Unset: nothing is pending.
    void setBeforeWrite(std::function<QString()> store) { beforeWrite_ = std::move(store); }
    int itemCount() const;
    QStringList rowTexts() const;   // spoken text of every row, in order
    bool selectRow(int row);
    bool approveSelected();
    bool rejectSelected();
    bool compareSelected();
    // MG-1454: carries the selected stale candidate onto the newest version (Alt+P). True when a replacement now waits
    // (it is then selected); a refusal names its reasons in the status line and stays as lastRefusal().
    bool previewReplacementSelected();
    // MG-2468: opens the edit dialog on the selected guided candidate (Alt+I); true when an edit was saved (it is then
    // selected). Closing the dialog returns focus to the list. editSelectedWith stores `edited` directly (the dialog's Save).
    bool editSelected();
    bool editSelectedWith(const Composition& edited);
    // MG-2468: discards the selected undecided edit (Alt+Y): an MG-509 rejection by the person; the task does not move.
    bool discardEditSelected();
    // MG-1456: candidates recovered after an interruption, listed apart (never approved by themselves). Promote
    // (Alt+O) puts the selected one on a new draft branch "recovered/<task key>" for review.
    int recoveredCount() const;
    QStringList recoveredTexts() const;
    bool selectRecovered(int row);
    bool promoteRecoveredSelected();
    const std::vector<orch::InboxItem>& recovered() const { return recovered_; }
    const std::optional<orch::ReplacementPreview>& lastReplacement() const { return lastReplacement_; }
    QString compareText() const;
    QString statusText() const;
    // Follow-up F4 (MG-555 journey): the reason of the last refused decision, kept in the status line across list
    // refreshes until the person acts (Refresh, a decision, a comparison or taking a result in); "" when none.
    QString lastRefusal() const { return refusal_; }
    const std::vector<orch::InboxItem>& items() const { return items_; }
    // MG-466 follow-up: takes a stored result of a running task in through MG-458 RunPolicyService::stage (the policy
    // version the task keeps decides hold or stage), re-reads the list and states the outcome in words.
    bool stageResult(const ws::SessionId& session, const QString& candidate);
    const std::optional<orch::InboxStaging>& lastStaging() const { return lastStaging_; }

signals:
    // A decision of the person was stored (F6: hosts let the studio show a new version at once).
    void decided(bool approved);
    // MG-2522: a decision of the person was refused; `text` says so, why and what to do next (hosts announce it).
    void refused(const QString& text);

private:
    const orch::InboxItem* selected() const;
    bool decide(orch::DecisionChoice choice);
    void updateButtons();

    std::function<QString()> beforeWrite_;
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    std::unique_ptr<orch::ApprovalInboxActions> actions_;
    std::vector<orch::InboxItem> items_;
    std::optional<orch::InboxStaging> lastStaging_;
    std::optional<orch::ReplacementPreview> lastReplacement_;
    QTreeWidget* list_ = nullptr;
    QLineEdit* rationale_ = nullptr;
    QComboBox* compareWith_ = nullptr;
    QPushButton* approve_ = nullptr;
    QPushButton* reject_ = nullptr;
    QPushButton* compare_ = nullptr;
    QPushButton* replace_ = nullptr;
    QPushButton* promote_ = nullptr;
    QPushButton* edit_ = nullptr;     // MG-2468
    QPushButton* discard_ = nullptr;  // MG-2468
    QTreeWidget* recoveredList_ = nullptr;
    std::vector<orch::InboxItem> recovered_;
    QPushButton* refresh_ = nullptr;
    QPlainTextEdit* compareText_ = nullptr;
    QLabel* status_ = nullptr;
    QString refusal_;
};

}  // namespace mg::gui
