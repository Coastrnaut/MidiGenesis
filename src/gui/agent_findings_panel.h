#pragma once
// MG-472 agent findings panel: one table row per stored finding of a song session (severity as a word, support (MG-2243),
// role, where, explanation, source), the caveats of the current row (metric registry caveats and measurement basis, or the
// stated-finding label), the full view as text and a status line. Enter or double-click on a row emits
// navigateRequested with the finding's track, tick range and cited notes still present, so an editor can jump straight
// to the note or section; a whole-song finding (MG-2243) emits nothing and says the view stays. Read only: showing findings never writes.
// Shown in the Roles dock (Findings tab).
#include <QList>
#include <QString>
#include <QWidget>

#include "midigenesis/orchestration/agent_findings.h"

class QLabel;
class QPlainTextEdit;
class QTableWidget;

namespace mg::gui {

class AgentFindingsPanel : public QWidget {
    Q_OBJECT
public:
    AgentFindingsPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent = nullptr);
    bool showSession(const QString& sessionId);
    // Emits navigateRequested for row `row` (not for a whole-song finding); false when there is no such row.
    bool activateRow(int row);
    int rowCount() const;
    QString cellText(int row, int column) const;
    QString caveatText() const;
    QString viewText() const;
    QString statusText() const;
    const orch::NavigationTarget* lastTarget() const { return hasTarget_ ? &last_ : nullptr; }

signals:
    void navigateRequested(const QString& track, qint64 fromTick, qint64 toTick, const QList<qint64>& notes);

private:
    void showCaveats(int row);
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    orch::FindingsView view_;
    orch::NavigationTarget last_;
    bool hasTarget_ = false;
    QTableWidget* table_ = nullptr;
    QPlainTextEdit* caveats_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
