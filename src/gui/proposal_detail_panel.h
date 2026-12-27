#pragma once
// MG-455 proposal detail panel: for one stored candidate, the role, the recorded provider profile and model label, the
// source in plain words (mock, native or provider), the summary supplied with the result (labelled as the result's
// own statement, not the model's reasoning; "no summary was recorded" otherwise), every changed note in a table, the
// exact changed region, base -> candidate symbolic measures (unknown stays unknown) and linked provider audit rows.
// Read only: showing the detail never writes. Shown in the composer tabs (Proposal).
#include <QString>
#include <QWidget>

#include "midigenesis/orchestration/proposal_detail.h"

class QLabel;
class QPlainTextEdit;
class QTableWidget;

namespace mg::gui {

class ProposalDetailPanel : public QWidget {
    Q_OBJECT
public:
    explicit ProposalDetailPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    bool showCandidate(const QString& recordHash);
    QString detailText() const;
    QString headerText() const;
    int changeRows() const;
    int metricRows() const;
    QString statusText() const;

private:
    ws::WorkspaceService* song_;
    QLabel* header_ = nullptr;
    QPlainTextEdit* rationale_ = nullptr;
    QTableWidget* changes_ = nullptr;
    QTableWidget* metrics_ = nullptr;
    QPlainTextEdit* detail_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
