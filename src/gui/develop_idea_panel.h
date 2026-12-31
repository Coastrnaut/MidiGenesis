#pragma once
// MG-1075 Develop idea panel (Compose workspace): import a MIDI idea, lock the hook track, add bass and drums around it
// as one scoped proposal (shown in words: what changes, what is protected, which strategies), then accept, reject or
// undo it. The window's document is the only writer: Accept goes through StudioDocument::approve with the proposal's
// base token (a moved song is refused, nothing resent or merged); Undo runs the window's Undo command. Offline only.
// MG-1623: a refused Accept also names the bars whose chords or key changed under the proposal (workspace/stale_edit.h).
// MG-1633: when nothing the proposal read changed, "Prepare it on the current song" makes the same notes a new pending
// proposal on the current version. It commits nothing; Accept goes through the same checks as before.
// Contract: specs/1075-mg-1075-develop-idea-task-path/contracts/develop-idea.md.
#include <QWidget>
#include <optional>

#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/stale_edit.h"

class QCheckBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class MainWindow;

class DevelopIdeaPanel : public QWidget {
    Q_OBJECT
public:
    explicit DevelopIdeaPanel(MainWindow* window, QWidget* parent = nullptr);

    QPushButton* importButton() const { return import_; }
    QCheckBox* estimateBox() const { return estimate_; }  // MG-1602
    QListWidget* trackList() const { return tracks_; }
    QPushButton* lockHookButton() const { return lock_; }
    QPushButton* accompanyButton() const { return accompany_; }
    QLabel* scopeLabel() const { return scope_; }
    QPushButton* acceptButton() const { return accept_; }
    QPushButton* rejectButton() const { return reject_; }
    QPushButton* undoButton() const { return undo_; }
    QPushButton* reproposeButton() const { return repropose_; }
    QPushButton* reapplyButton() const { return reapply_; }
    QLabel* statusLabel() const { return status_; }
    QLabel* editReportLabel() const { return editReport_; }  // MG-3022
    // The panel's proposal state: none | pending | accepted | rejected | out_of_date.
    QString proposalState() const;
    const edit::ScopedProposal* proposal() const;

public slots:
    bool importIdea();   // File > Import MIDI through the window
    bool lockHook();     // locks the selected track (the window's track lock)
    bool accompany();    // Add bass and drums: one proposal over the hook bars; nothing committed
    bool acceptProposal();
    bool rejectProposal();
    void undoAccepted();  // the window's Undo command
    bool repropose();     // a new proposal on the current version (new seed)
    bool reapply();       // MG-1633: the same notes as a new proposal on the current version; nothing committed
    // MG-4151: the answer of the chosen bars of the selected track at a later bar, a number of semitones away, as a
    // pending proposal with its relation report (gen::motif::answerProposal); nothing committed.
    bool answerMotif();
    QLabel* answerReportLabel() const { return answerReport_; }

private:
    MainWindow* w_;
    QPushButton* import_;
    QCheckBox* estimate_;
    QListWidget* tracks_;
    QPushButton* lock_;
    QPushButton* accompany_;
    QLabel* scope_;
    QPushButton* accept_;
    QPushButton* reject_;
    QPushButton* undo_;
    QPushButton* repropose_;
    QPushButton* reapply_;
    QLabel* status_;
    QLabel* editReport_ = nullptr;  // MG-3022: what the last accept changed
    std::optional<edit::ProposalId> reported_;  // the proposal that editReport_ speaks of
    QSpinBox* answerFrom_;      // MG-4151, bars 1-based
    QSpinBox* answerTo_;
    QSpinBox* answerAt_;
    QSpinBox* answerInterval_;
    QPushButton* answer_;
    QLabel* answerReport_;
    QString proposalLabel_;     // the history label of the current proposal; empty: Add bass and drums
    edit::ProposalSet set_;
    std::optional<edit::ProposalId> current_;
    bool outOfDate_ = false;
    QString acceptedToken_;  // revision token right after the accepted commit (Undo is offered while it is current)
    std::uint64_t seed_ = 1;
    // MG-1633: what the proposal adds and was made around, and the versions the history text names.
    std::vector<StableId> newTracks_, readTracks_;
    std::optional<edit::RegenScope> source_;  // MG-4968: the bars an answer was made from
    QString madeOn_, placedOn_;  // placedOn_ is empty until the proposal was prepared again
    bool offered_ = false;       // the reapply button is shown
    QString versionName() const;  // "version 12", the number the history list shows (the change counter without a workspace)
    Result<ws::Reapplication> prepareAgain(const std::string& headToken) const;
    void showProposal();  // scope lines of the current proposal
    void refuseOutOfDate(const edit::ScopedProposal& p);  // the refusal text with its MG-1623 harmony warning
    void refresh();
    void refreshTracks();
};

}  // namespace mg::gui
