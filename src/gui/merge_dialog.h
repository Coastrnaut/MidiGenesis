#pragma once
// MG-385 merge dialog: the studio surface of the three-way conflict contract (midigenesis/workspace/merge_conflicts.h).
// The person picks the source (another branch or a named version) and the scope (whole song, the active track, or a bar
// range), prepares the merge into the active branch (nothing written), sees every conflict as a row with base, current
// and incoming text and chooses per row (keep current by default; take incoming, take base where allowed), then merges.
// Keyboard: every control is in the tab order with an accessible name; the table rows are readable text (no colour-only
// cues). Writes happen only through StudioDocument::commitMerge (the person's compare-and-commit).
#include <QDialog>
#include <QString>
#include <optional>
#include <vector>

#include "changed_branch.h"
#include "midigenesis/workspace/merge_conflicts.h"

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace mg::gui {

class StudioDocument;

class MergeDialog : public QDialog {
    Q_OBJECT
public:
    MergeDialog(StudioDocument* doc, StableId activeTrack, QWidget* parent = nullptr);

    // Test and automation hooks (the same paths the buttons use).
    QComboBox* sourceBox() const { return source_; }
    QComboBox* scopeBox() const { return scope_; }
    StableId activeTrack() const { return activeTrack_; }  // MG-4986: the track "Active track only" merges
    QTableWidget* table() const { return table_; }
    QPushButton* prepareButton() const { return prepare_; }
    QPushButton* mergeButton() const { return merge_; }
    bool prepare();                  // stages the merge; fills the table
    bool setChoice(int row, ws::ConflictChoice choice);
    bool mergeNow();                 // asks when the branch changed (MG-5350), resolves (when needed) and commits
    const std::optional<ws::StagedMerge>& staged() const { return staged_; }
    QString statusText() const;

private:
    ws::MergeScope currentScope() const;
    bool prepareFrom(const QString& source, const ws::MergeScope& scope);
    ws::ConflictChoice choiceIn(int row) const;
    bool prepareAgain();      // on the branch as it is now; false: nothing to merge, or the person has to look at it first
    bool askChangedBranch();  // true: unchanged since the person saw it, or a yes to the changes
    StudioDocument* doc_;
    StableId activeTrack_ = 0;
    QComboBox* source_ = nullptr;
    QComboBox* scope_ = nullptr;
    QSpinBox* fromBar_ = nullptr;
    QSpinBox* toBar_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* status_ = nullptr;
    QPushButton* prepare_ = nullptr;
    QPushButton* merge_ = nullptr;
    std::optional<ws::StagedMerge> staged_;
    std::vector<ws::ConflictRow> rows_;
    QString preparedFrom_;             // the source of staged_
    ws::MergeScope preparedScope_;     // as the person chose it
    std::optional<SeenVersion> seen_;  // shown at the first Prepare, then what a yes was about; empty: the version shown at Merge
};

}  // namespace mg::gui
