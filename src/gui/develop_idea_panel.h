#pragma once
// MG-1075 Develop idea panel (Compose workspace): import a MIDI idea, lock the hook track, add bass and drums around it
// as one scoped proposal (shown in words: what changes, what is protected, which strategies), then accept, reject or
// undo it. The window's document is the only writer: Accept goes through StudioDocument::approve with the proposal's
// base token (a moved song is refused, nothing resent or merged); Undo runs the window's Undo command. Offline only.
// MG-1623: a refused Accept also names the bars whose chords or key changed under the proposal (workspace/stale_edit.h).
// Contract: specs/1075-mg-1075-develop-idea-task-path/contracts/develop-idea.md.
#include <QWidget>
#include <optional>

#include "midigenesis/generators/edit.h"

class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

class MainWindow;

class DevelopIdeaPanel : public QWidget {
    Q_OBJECT
public:
    explicit DevelopIdeaPanel(MainWindow* window, QWidget* parent = nullptr);

    QPushButton* importButton() const { return import_; }
    QListWidget* trackList() const { return tracks_; }
    QPushButton* lockHookButton() const { return lock_; }
    QPushButton* accompanyButton() const { return accompany_; }
    QLabel* scopeLabel() const { return scope_; }
    QPushButton* acceptButton() const { return accept_; }
    QPushButton* rejectButton() const { return reject_; }
    QPushButton* undoButton() const { return undo_; }
    QPushButton* reproposeButton() const { return repropose_; }
    QLabel* statusLabel() const { return status_; }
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

private:
    MainWindow* w_;
    QPushButton* import_;
    QListWidget* tracks_;
    QPushButton* lock_;
    QPushButton* accompany_;
    QLabel* scope_;
    QPushButton* accept_;
    QPushButton* reject_;
    QPushButton* undo_;
    QPushButton* repropose_;
    QLabel* status_;
    edit::ProposalSet set_;
    std::optional<edit::ProposalId> current_;
    bool outOfDate_ = false;
    QString acceptedToken_;  // revision token right after the accepted commit (Undo is offered while it is current)
    std::uint64_t seed_ = 1;
    void refuseOutOfDate(const edit::ScopedProposal& p);  // the refusal text with its MG-1623 harmony warning
    void refresh();
    void refreshTracks();
};

}  // namespace mg::gui
