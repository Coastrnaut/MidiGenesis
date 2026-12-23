#pragma once
// MG-476 stage history panel: the seven session stages with their status as a word (completed, current, skipped, not
// reached) and the recorded start and completion times, the timeline of recorded session events and branch checkpoints
// (time, kind, actor, detail), the full history as text and a status line. Recorded times only; nothing is estimated.
// Read only. Shown in the Roles dock (Stages tab).
#include <QString>
#include <QWidget>

#include "midigenesis/orchestration/stage_history.h"

class QLabel;
class QPlainTextEdit;
class QTableWidget;

namespace mg::gui {

class StageHistoryPanel : public QWidget {
    Q_OBJECT
public:
    StageHistoryPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent = nullptr);
    bool showSession(const QString& sessionId);
    int stageRows() const;
    int timelineRows() const;
    QString stageCell(int row, int column) const;
    QString timelineCell(int row, int column) const;
    QString historyText() const;
    QString statusText() const;

private:
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    QTableWidget* stages_ = nullptr;
    QTableWidget* timeline_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
