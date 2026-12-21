#pragma once
// MG-3779: audition one located finding before and after its repair, at its location, with the existing A/B audition
// (MG-500/501/1073). The host gives the song and its findings (setSong; the inspector findings of the published song).
// "F&indings" lists them (code, location, message); "Au&dition before and after repair" plans the audition
// (shell::planFindingAudition: the repaired copy with the lock and scope rule of MG-1057) and loads the A/B controller with
// A = the song ("before repair") and B = the repaired copy ("after repair"), both at the finding's bar, looping its bars
// with one bar of lead-in and lead-out. A refusal is stated in words and the controller is left as it was. Nothing is
// committed or sent. The embedded A/B panel plays, switches and stops.
// MG-3794: docked in the studio window as "dockFindingAudition" (View > Panels > Finding audition, Ctrl+Alt+F).
// followDocument() keeps the panel on the song the studio shows: a new revision marks the loaded pair out of date at once
// and the song and its findings are read again (150 ms after the last change while visible, when shown, and always before
// an audition). A chosen finding stays chosen while the new revision still has it. Contract:
// specs/3794-mg-3794-finding-audition-panel-docked/contracts/docked-panel.md.
// Contract: specs/3779-mg-3779-finding-audition-before-after/contracts/finding-audition.md.
#include <QString>
#include <QWidget>
#include <memory>
#include <string>
#include <vector>

#include "ab_audition_controller.h"
#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/score.h"

class QLabel;
class QListWidget;
class QPushButton;
class QTimer;

namespace mg::midi {
struct ImportReport;
}

namespace mg::gui {

class AbAuditionPanel;
class StudioDocument;

class FindingAuditionPanel : public QWidget {
    Q_OBJECT
public:
    explicit FindingAuditionPanel(AbAuditionController* controller, QWidget* parent = nullptr);
    void setSong(const Composition& song, std::vector<analysis::Finding> findings);
    void followDocument(StudioDocument* doc);
    void refreshNow();     // reads the document's song and findings when it changed
    bool refreshPending() const { return pending_; }
    void selectFinding(int index);  // -1 = none
    int selectedFinding() const;
    // Plans and loads the audition of the selected finding. Errors: finding.none (nothing selected), finding.no_location,
    // repair.* (the repair's refusal) - the controller is untouched; transport/render errors of the load.
    Status auditionSelected();
    // MG-3113: Enter or a double-click on a row opens the finding: openRequested names its place, the host shows it. The
    // audition is not touched. Errors: finding.none, finding.no_location (stated in words; nothing is requested).
    Status openSelected();
    QString resultText() const;
    QListWidget* findingsList() const { return list_; }
    QPushButton* auditionButton() const { return audition_; }
    AbAuditionPanel* abPanel() const { return abPanel_; }
    int loopFromBar() const { return loopFrom_; }
    int loopToBar() const { return loopTo_; }

signals:
    void openRequested(int track, qint64 startTick, int pitch);  // place in Composition::tracks (-1 = none), first tick, pitch or -1

protected:
    void showEvent(QShowEvent* event) override;

private:
    void songChanged();
    void updateButton();
    StudioDocument* doc_ = nullptr;
    QTimer* timer_ = nullptr;
    bool pending_ = false;
    std::string shownHash_;  // the song the list belongs to
    std::string pairHash_;   // the song the loaded pair was made from ("" = none)
    std::shared_ptr<const midi::ImportReport> shownReport_;
    AbAuditionController* ab_;
    Composition song_;
    std::vector<analysis::Finding> findings_;
    QListWidget* list_ = nullptr;
    QPushButton* audition_ = nullptr;
    QLabel* result_ = nullptr;
    AbAuditionPanel* abPanel_ = nullptr;
    int loopFrom_ = 0, loopTo_ = 0;
};

}  // namespace mg::gui
