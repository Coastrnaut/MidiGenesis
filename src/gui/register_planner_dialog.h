#pragma once
// MG-638 register planner dialog: the studio surface of midigenesis/arrange/register_planner.h (research EP-17). Shows,
// for the song on screen, every pitched track's role, whole-mix lane, current and suggested band, the proposed octave
// shift and why, the overlapping parts that collide, and the register collisions before and after. Opening, reviewing
// or closing changes nothing. "Apply proposal" commits exactly the shown shifts as one approval through the document
// (one version / undo step; the song workspace refuses stale or locked changes as for every approval). Locked tracks and
// tracks with locked notes are listed as fixed and never shifted. Keyboard: every control is in the tab order with an
// accessible name; table rows and overlap rows are plain text.
#include <QDialog>
#include <QString>

#include "midigenesis/arrange/register_planner.h"
#include "midigenesis/core/score.h"

class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class StudioDocument;

class RegisterPlannerDialog : public QDialog {
    Q_OBJECT
public:
    explicit RegisterPlannerDialog(StudioDocument* doc, QWidget* parent = nullptr);

    // Test and automation hooks (the same paths the controls use).
    const arrange::ScoreRegisterPlan& plan() const { return plan_; }
    QString summaryText() const;
    QTableWidget* table() const { return table_; }
    QListWidget* overlapList() const { return overlaps_; }
    QPushButton* applyButton() const { return apply_; }
    // Commits the proposal prepared when the dialog opened; false (message in the summary) when refused or unchanged.
    bool applyProposal(QString* error = nullptr);

private:
    void fill();
    StudioDocument* doc_;
    Composition base_;
    QString baseToken_;
    arrange::ScoreRegisterPlan plan_;
    QLabel* summary_ = nullptr;
    QTableWidget* table_ = nullptr;
    QListWidget* overlaps_ = nullptr;
    QPushButton* apply_ = nullptr;
    QPushButton* close_ = nullptr;
};

}  // namespace mg::gui
