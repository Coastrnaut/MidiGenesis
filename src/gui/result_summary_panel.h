#pragma once
// MG-475 result summary panel: per-outcome counts, one table row per stored output of a song session (role, task,
// outcome as a word, the recorded reason, the stored artifact it refers to) and the full plain-text summary. Reasons are
// copied from the records; a result's own summary appears only under its heading. Read only.
// Shown in the Roles dock (Results tab).
#include <QString>
#include <QWidget>

#include "midigenesis/orchestration/result_summaries.h"

class QLabel;
class QPlainTextEdit;
class QTableWidget;

namespace mg::gui {

class ResultSummaryPanel : public QWidget {
    Q_OBJECT
public:
    ResultSummaryPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent = nullptr);
    bool showSession(const QString& sessionId);
    int rowCount() const;
    QString cellText(int row, int column) const;
    QString countsText() const;
    QString summaryText() const;
    QString statusText() const;

private:
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    QLabel* counts_ = nullptr;
    QTableWidget* table_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
