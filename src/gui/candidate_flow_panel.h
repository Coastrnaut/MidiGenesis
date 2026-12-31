#pragma once
// MG-3590 studio candidate list (T006): every candidate the CandidateFlow keeps for one branch (AI verb replies, used
// variants, tool results, autonomy steps) with its id, source, tool, scope and state in words. Apply first shows what the
// candidate changes (added and removed notes per track) and applies only when the person confirms; Discard drops an open
// candidate; Undo restores the version before an approved one. Every write is the person's (ws::Actor::user()); the panel
// never contacts a provider. Shown in the composer tabs (Kept candidates).
#include <QPointer>
#include <QString>
#include <QWidget>

#include <functional>
#include <memory>
#include <string>

#include "candidate_edit_window.h"  // MG-4145
#include "midigenesis/orchestration/candidate_flow.h"

class QLabel;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class CandidateFlowPanel : public QWidget {
    Q_OBJECT
public:
    CandidateFlowPanel(ws::WorkspaceService& song, std::string branch, QWidget* parent = nullptr);
    // MG-4958: the branch in front (name or id): its candidates are listed. An Apply that was not confirmed is closed; an open
    // edit window goes on with the branch of its candidate.
    void setBranch(std::string branch);
    bool refresh();  // re-reads the saved candidates (none is applied)
    int rowCount() const;
    int damagedCount() const;  // MG-4186: kept records that cannot be read (shown as rows after the others)
    QString rowText(int row) const;
    QString idAt(int row) const;
    void selectRow(int row);
    QString statusText() const;
    QString previewText() const;  // what Apply would change, shown before the confirmation
    bool requestApply();           // shows the preview of the selected candidate; false when nothing can be applied
    bool confirmApply();           // applies the previewed candidate as the person
    bool discardSelected();
    bool undoSelected();
    // MG-4145: opens the candidate edit window for the selected kept candidate (raises it when it is already open for that
    // candidate); false when it cannot be offered or another candidate's window is open (the status says which).
    bool editSelectedAsChild();
    CandidateEditWindow* editWindow() const { return editWindow_.data(); }
    QPushButton* editButton() const { return edit_; }
    orch::CandidateFlow* flow() { return flow_ ? &*flow_ : nullptr; }
    // MG-4132: stores the person's pending edits before Apply or Undo writes the song (as CompareDock::setBeforeWrite);
    // returns why they could not be stored, and then Apply or Undo does not run. Unset: nothing is pending.
    void setBeforeWrite(std::function<QString()> store) { beforeWrite_ = std::move(store); }

signals:
    void songChanged();

private:
    void refill();
    void report(const Status& st, const QString& done);
    const orch::FlowCandidate* selected() const;
    bool editsStored();  // false (status set) when pending edits could not be stored
    std::function<QString()> beforeWrite_;
    const orch::DamagedCandidate* selectedDamaged() const;  // MG-4186
    void followSelection();                                 // MG-4186: buttons and status for the selected row
    QString damageText(const orch::DamagedCandidate& d) const;
    ws::WorkspaceService* song_;
    std::string branch_;
    std::shared_ptr<orch::CandidateFlow> flow_;      // of branch_
    std::shared_ptr<orch::CandidateFlow> editFlow_;  // MG-4958: of the open edit window, which writes through it
    std::string editBranch_;
    QString pending_;  // the id the preview shows
    QTableWidget* table_ = nullptr;
    QLabel* preview_ = nullptr;
    QLabel* status_ = nullptr;
    QPushButton* apply_ = nullptr;
    QPushButton* confirm_ = nullptr;
    QPushButton* discard_ = nullptr;
    QPushButton* undo_ = nullptr;
    QPushButton* edit_ = nullptr;             // MG-4145
    QPointer<CandidateEditWindow> editWindow_;  // MG-4145: one at a time
    QString editRefusal() const;              // MG-4145: why Edit as child is off for the selection (empty: offered)
};

}  // namespace mg::gui
