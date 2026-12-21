#pragma once
// MG-3779: audition one located finding before and after its repair, at its location, with the existing A/B audition
// (MG-500/501/1073). The host gives the song and its findings (setSong; the inspector findings of the published song).
// "F&indings" lists them (code, location, message); "Au&dition before and after repair" plans the audition
// (shell::planFindingAudition: the repaired copy with the lock and scope rule of MG-1057) and loads the A/B controller with
// A = the song ("before repair") and B = the repaired copy ("after repair"), both at the finding's bar, looping its bars
// with one bar of lead-in and lead-out. A refusal is stated in words and the controller is left as it was. Nothing is
// committed or sent. The embedded A/B panel plays, switches and stops. Not docked (as the A/B panel, MG-500).
// Contract: specs/3779-mg-3779-finding-audition-before-after/contracts/finding-audition.md.
#include <QString>
#include <QWidget>
#include <vector>

#include "ab_audition_controller.h"
#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/score.h"

class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

class AbAuditionPanel;

class FindingAuditionPanel : public QWidget {
    Q_OBJECT
public:
    explicit FindingAuditionPanel(AbAuditionController* controller, QWidget* parent = nullptr);
    void setSong(const Composition& song, std::vector<analysis::Finding> findings);
    void selectFinding(int index);  // -1 = none
    int selectedFinding() const;
    // Plans and loads the audition of the selected finding. Errors: finding.none (nothing selected), finding.no_location,
    // repair.* (the repair's refusal) - the controller is untouched; transport/render errors of the load.
    Status auditionSelected();
    QString resultText() const;
    QListWidget* findingsList() const { return list_; }
    QPushButton* auditionButton() const { return audition_; }
    AbAuditionPanel* abPanel() const { return abPanel_; }
    int loopFromBar() const { return loopFrom_; }
    int loopToBar() const { return loopTo_; }

private:
    void updateButton();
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
