#pragma once
// MG-474 task conflict panel: overlapping task scopes (shared bars and tracks) and pending conflicting proposals with
// their exact overlap, in two tables; for the selected proposal conflict the person may Compare (stores nothing), Rebase
// A or B onto the current version (carried forward only when nothing overlaps; otherwise the conflict is recorded) or
// Reject A or B (the person's recorded decision). There is no merge button: conflicting changes are never combined.
// Result and full view as text, status line. Shown in the Roles dock (Conflicts tab).
#include <QString>
#include <QWidget>

#include "midigenesis/orchestration/task_conflicts.h"

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class TaskConflictPanel : public QWidget {
    Q_OBJECT
public:
    TaskConflictPanel(ws::WorkspaceService& song, orch::SessionService& sessions, ws::IdGenerator& ids, QWidget* parent = nullptr);
    bool showSession(const QString& sessionId);
    int overlapRows() const;
    int conflictRows() const;
    QString overlapCell(int row, int column) const;
    QString conflictCell(int row, int column) const;
    bool selectConflict(int row);
    // Actions on the selected conflict; false when refused (the reason is in the result text).
    bool compareSelected();
    bool rebaseSelected(bool sideA);
    bool rejectSelected(bool sideA, const QString& rationale);
    QString resultText() const;
    QString viewText() const;
    QString statusText() const;

private:
    void refresh();
    void updateButtons();
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    orch::TaskConflictActions actions_;
    ws::SessionId session_;
    bool hasSession_ = false;
    orch::TaskConflictView view_;
    QTableWidget* overlaps_ = nullptr;
    QTableWidget* conflicts_ = nullptr;
    QPushButton* compare_ = nullptr;
    QPushButton* rebaseA_ = nullptr;
    QPushButton* rebaseB_ = nullptr;
    QPushButton* rejectA_ = nullptr;
    QPushButton* rejectB_ = nullptr;
    QPlainTextEdit* result_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
