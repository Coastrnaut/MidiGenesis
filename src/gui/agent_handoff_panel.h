#pragma once
// MG-473 agent handoff panel: one table row per task of a song session (task, role, state, base version, outputs and a
// stale column written as words: "stale", "behind the branch"), the selected task's inputs, hand-off history, outputs,
// stored edges and upstream/downstream traces as text, the full view as text and a status line. Structured records
// only: summaries supplied with results appear under their heading and disclaimer; nothing is shown as reasoning.
// Read only. Shown in the Roles dock (Handoffs tab).
#include <QString>
#include <QWidget>

#include "midigenesis/orchestration/agent_handoff.h"

class QLabel;
class QPlainTextEdit;
class QTableWidget;

namespace mg::gui {

class AgentHandoffPanel : public QWidget {
    Q_OBJECT
public:
    AgentHandoffPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent = nullptr);
    bool showSession(const QString& sessionId);
    bool selectTask(const QString& key);
    int rowCount() const;
    QString cellText(int row, int column) const;
    QString detailText() const;
    QString viewText() const;
    QString statusText() const;

private:
    void showDetail(int row);
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    orch::HandoffView view_;
    QTableWidget* table_ = nullptr;
    QPlainTextEdit* detail_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
