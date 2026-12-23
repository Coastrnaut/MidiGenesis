#pragma once
// MG-389 storage and cleanup dialog: the studio surface of midigenesis/workspace/storage_budget.h. Shows what the history
// stores (per content kind, versions, candidates, content shared by versions, growth of the latest versions), the storage
// budget with its level (ok, approaching, over - a warning only; nothing is removed automatically) and an editor for the
// budget, and the assistants' candidates with why each can or cannot be removed (rejected ones marked). Removal is
// explicit: Preview shows exactly what would be removed and the space it frees; Remove asks for confirmation (removal
// cannot be undone; earlier backups may still contain the candidates) and removes exactly the previewed plan through the
// workspace service. MG-3813: a read-only list names what uses the space, largest first, the versions that added the most
// and the size of the song file and its backups; a statement above the candidates says that removal is permanent (neither
// Undo nor Restore version brings a candidate back). MG-4263: a draft that was merged only in part names its left-over changes
// and is removed only after a second question about them. Keyboard: every control is in the tab order with an accessible name; list rows are plain text.
#include <QDialog>
#include <QString>
#include <optional>
#include <vector>

#include "midigenesis/workspace/storage_budget.h"

class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class StudioDocument;

class StorageDialog : public QDialog {
    Q_OBJECT
public:
    explicit StorageDialog(StudioDocument* doc, QWidget* parent = nullptr);

    // Test and automation hooks (the same paths the controls use).
    QLabel* reportLabel() const { return report_; }
    QListWidget* useList() const { return use_; }          // MG-3813: what uses the space, largest first
    QLabel* permanentLabel() const { return permanent_; }  // MG-3813: removal cannot be undone
    QLabel* levelLabel() const { return level_; }
    QListWidget* candidateList() const { return list_; }
    QSpinBox* budgetMiB() const { return budgetMiB_; }
    QSpinBox* warnPercent() const { return warn_; }
    bool refresh();
    bool applyBudget();
    bool preview();                     // plan for the checked candidates
    // MG-4263: a plan that would lose changes no branch took needs `loseLeftOver`, or a yes to a second question of its own.
    bool removeNow(bool askConfirmation = true, bool loseLeftOver = false);
    void setChecked(const QString& revision, bool on);
    const std::optional<ws::CleanupPlan>& plan() const { return plan_; }
    QString statusText() const;

private:
    std::vector<ws::RevisionId> checkedRevisions() const;
    void showUse(const ws::StorageReport& report);
    QString lossText() const;  // MG-4263: what the plan would lose, one line per draft; empty when nothing
    StudioDocument* doc_;
    QLabel* report_ = nullptr;
    QListWidget* use_ = nullptr;
    QLabel* permanent_ = nullptr;
    QLabel* level_ = nullptr;
    QSpinBox* budgetMiB_ = nullptr;
    QSpinBox* warn_ = nullptr;
    QPushButton* applyBudget_ = nullptr;
    QListWidget* list_ = nullptr;
    QPushButton* preview_ = nullptr;
    QPushButton* remove_ = nullptr;
    QLabel* status_ = nullptr;
    std::optional<ws::CleanupPlan> plan_;
};

// One line for the status bar when the stored content approaches or exceeds the budget; empty when ok or unknown.
QString storageWarningText(StudioDocument* doc);

}  // namespace mg::gui
