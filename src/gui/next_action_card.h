#pragma once
// MG-460 next action card: shows the next step of a song session (a decision for the person, or the next task the run
// may start) and why the other unfinished tasks wait, derived only from the durable task graph and states through
// mg::orch::nextAction. Counts are actual ("4 of 14 tasks done"); there is never an estimated time or a percentage bar.
// A person's step is labelled "Your step" in text (not by color). Read-only; it starts nothing. No database access.
#include <QWidget>
#include <optional>

#include "midigenesis/orchestration/next_action.h"

class QLabel;
class QListWidget;

namespace mg::gui {

class NextActionCard : public QWidget {
    Q_OBJECT
public:
    NextActionCard(mg::ws::WorkspaceService& song, mg::orch::SessionService& sessions, mg::ws::RequestJournal& journal, QWidget* parent = nullptr);
    void setSession(const mg::ws::SessionId& session);
    void refresh();

    QString headline() const;
    QString countsText() const;
    QStringList blockedTexts() const;
    std::optional<mg::orch::NextActionView> lastView() const { return view_; }

private:
    mg::ws::WorkspaceService& song_;
    mg::orch::SessionService& sessions_;
    mg::ws::RequestJournal& journal_;
    std::optional<mg::ws::SessionId> session_;
    std::optional<mg::orch::NextActionView> view_;
    QLabel* headline_ = nullptr;
    QLabel* counts_ = nullptr;
    QListWidget* blocked_ = nullptr;
};

}  // namespace mg::gui
