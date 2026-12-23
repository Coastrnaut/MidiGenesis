#pragma once
// MG-498 before/after note diff panel: the base version (or a first candidate) in a read-only layered roll with the
// candidate's added, removed and changed notes drawn over it (MG-427 overlay: pattern, outline and +/x/~ badge cues, not
// colour alone), a legend in words, the summary, and one list row per change with its label ("Added", "Removed",
// "Changed: pitch, velocity"). Arrow keys move through the list; the selected change's note is selected in the roll
// when it exists in the shown version. Nothing can be edited here (the roll has no edit path); showing a diff never
// writes. Shown in the Compare candidates dock (Diff tab).
#include <QString>
#include <QWidget>
#include <memory>

#include "midigenesis/orchestration/candidate_note_diff.h"
#include "midigenesis/pianoroll/scene.h"

class QLabel;
class QListWidget;

namespace mg::gui {

class LayeredRollWidget;

class CandidateDiffPanel : public QWidget {
    Q_OBJECT
public:
    explicit CandidateDiffPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    ~CandidateDiffPanel() override;
    // `before` empty = against the candidate's base version.
    bool showCandidate(const QString& recordHash, const QString& before = {});
    // Two songs directly (tests, legacy).
    bool showSongs(const Composition& before, const Composition& after, const QString& beforeLabel, const QString& afterLabel);
    QString summaryText() const;
    QString legendText() const;
    int changeRows() const;
    QString changeText(int row) const;
    QString statusText() const;
    LayeredRollWidget* roll() const { return roll_; }
    const orch::NoteDiff& diff() const { return diff_; }

private:
    bool present(orch::NoteDiff diff, Composition before);
    void selectChange(int row);
    ws::WorkspaceService* song_;
    Composition before_;
    std::shared_ptr<const roll::Scene> scene_;
    orch::NoteDiff diff_;
    QLabel* summary_ = nullptr;
    QLabel* legend_ = nullptr;
    LayeredRollWidget* roll_ = nullptr;
    QListWidget* list_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
